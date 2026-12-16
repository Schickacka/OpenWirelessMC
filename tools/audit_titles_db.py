#!/usr/bin/env python3
"""OpenWirelessMC titles.db audit and update against the Redump PS1 DAT.

Usage:
  python3 tools/audit_titles_db.py --check              # integrity + coverage report
  python3 tools/audit_titles_db.py --update             # download Redump PS1 DAT, add missing serials
  python3 tools/audit_titles_db.py --update --dat FILE  # (also ensures BOOT/PICO-00001 project keys)
  python3 tools/audit_titles_db.py --update --dat FILE  # use a local DAT (or .zip containing it)

Rules honoured:
  - Existing entries are never deleted or rewritten (PS1 and PS2 alike),
    except a malformed alias whose normalized 5-digit key already exists
    with the same title (e.g. SLUS-0009 == SLUS-00009).
  - One line per SERIAL, uppercase `XXXX-NNNNN=Title`, UTF-8, LF.
  - Keys sorted in the same lexicographic order the file already uses.
  - `PICO-00001=PicoStation` and `BOOT=Boot Card` (project entries) are ensured.
  - Missing Redump serials get a normalized title: region/language
    parentheticals are dropped, `:` becomes ` - `, other parentheticals
    (Disc N, Rev, Demo, Beta, ...) are kept, matching the existing style.
"""

import argparse
import io
import os
import re
import sys
import tempfile
import urllib.request
import xml.etree.ElementTree as ET
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_DB = os.path.join(ROOT, "sdcard_assets", "titles.db")
REDUMP_URL = "https://redump.info/datfile/psx/"
CUSTOM_ENTRIES = {"PICO-00001": "PicoStation", "BOOT": "Boot Card"}
REQUIRED_KEYS = ("SLES-02080", "PICO-00001", "BOOT")
HEADER = "# OpenWirelessMC Global Game Database (PS1 & PS2)"
# Project keys: the standard XXXX-NNNNN serial format plus the BOOT
# pseudo-serial used by the Web UI for the default/boot card.
KEY_RE = re.compile(r"^(?:[A-Z0-9]{4}-[0-9]{5}|BOOT)$")
SERIAL_RE = re.compile(r"([A-Z]{4})[\s-]?(\d{5})")

REGION_TAGS = {
    "usa", "europe", "japan", "japan, asia", "japan, korea", "japan, asia, korea",
    "europe, australia", "europe, asia", "europe, korea", "europe, usa",
    "korea", "asia", "australia", "uk", "germany", "france", "italy", "spain",
    "netherlands", "sweden", "scandinavia", "belgium", "greece", "canada",
    "brazil", "portugal", "china", "taiwan", "hong kong", "russia", "poland",
    "india", "middle east", "south africa", "latin america", "mexico",
    "argentina", "finland", "norway", "denmark", "switzerland", "austria",
    "ireland", "new zealand", "czech republic", "hungary", "turkey",
}
LANG_CODES = {
    "en", "ja", "fr", "de", "es", "it", "nl", "sv", "pt", "ko", "zh", "ru",
    "pl", "da", "no", "fi", "ar", "he", "tr", "cs", "hu", "el", "th", "id",
    "ms", "ro", "sk", "sl", "hr", "sr", "uk", "ca", "eu", "gl", "hi", "vi",
    "zh-tw", "zh-hk", "pt-br", "fa", "bg", "lt", "lv", "et", "is",
}
SERIAL_PAREN_RE = re.compile(r"^[A-Z]{4}-\d{5}$")


def is_region_or_lang(tag):
    t = tag.strip().lower()
    if t in REGION_TAGS:
        return True
    parts = [p.strip() for p in t.split(",")]
    if parts and all(p in LANG_CODES for p in parts):
        return True
    return False


def normalize_title(raw):
    s = (raw or "").replace("\xa0", " ").strip()
    # Drop region/language parentheticals and redundant serial parentheticals.
    def repl(m):
        content = m.group(1).strip()
        if is_region_or_lang(content) or SERIAL_PAREN_RE.match(content.upper()):
            return ""
        return "(" + content + ")"

    s = re.sub(r"\(([^()]*)\)", repl, s)
    s = re.sub(r"\s*:\s*", " - ", s)
    s = re.sub(r"\s+", " ", s).strip()
    s = re.sub(r"\s+([,\)])", r"\1", s)
    return s or (raw or "").strip()


def load_db(path):
    with open(path, "r", encoding="utf-8") as f:
        raw = f.read()
    lines = raw.splitlines()
    entries = {}
    order = []
    malformed = []
    duplicates = []
    malformed_pairs = []
    if not lines or lines[0].strip() != HEADER:
        malformed.append("missing/incorrect header line")
    for n, line in enumerate(lines[1:], start=2):
        if line == "" or line.startswith("#"):
            continue
        if "=" not in line:
            malformed.append(f"line {n}: no '=': {line!r}")
            continue
        key, value = line.split("=", 1)
        if not KEY_RE.match(key) or not value.strip():
            malformed.append(f"line {n}: malformed key/value: {line!r}")
            malformed_pairs.append((key, value))
            continue
        if key in entries:
            duplicates.append(key)
            continue
        # Value kept byte-for-byte: existing entries must never be rewritten.
        entries[key] = value
        order.append(key)
    sorted_ok = order == sorted(order)
    return entries, order, malformed, duplicates, sorted_ok, malformed_pairs


def read_catalog(path):
    """Returns dict serial -> list of candidate names (dedup, deterministic order)."""
    if path is None:
        req = urllib.request.Request(REDUMP_URL, headers={"User-Agent": "Mozilla/5.0"})
        data = urllib.request.urlopen(req, timeout=120).read()
        zp = zipfile.ZipFile(io.BytesIO(data))
        dat_names = [n for n in zp.namelist() if n.lower().endswith(".dat")]
        if not dat_names:
            raise RuntimeError("no .dat inside Redump zip")
        xml_bytes = zp.read(dat_names[0])
    elif path.lower().endswith(".zip"):
        zp = zipfile.ZipFile(path)
        dat_names = [n for n in zp.namelist() if n.lower().endswith(".dat")]
        xml_bytes = zp.read(dat_names[0])
    else:
        with open(path, "rb") as f:
            xml_bytes = f.read()
    root = ET.fromstring(xml_bytes)
    catalog = {}
    for game in root.iter("game"):
        name = (game.get("name") or "").strip()
        serial_field = (game.findtext("serial") or "").strip()
        desc = (game.findtext("description") or "").strip()
        title_src = name or desc
        for chunk in serial_field.split(","):
            m = SERIAL_RE.search(chunk.strip())
            if not m:
                continue
            serial = f"{m.group(1)}-{m.group(2)}"
            idx = chunk.find(m.group(0))
            suffix = chunk[idx + len(m.group(0)):].strip()
            # Redump revision aliases like "SLES-02086#" share the serial; the
            # '#' marker is not part of the key.
            if suffix.startswith("#"):
                suffix = suffix[1:].strip()
            cand = catalog.setdefault(serial, [])
            if title_src not in cand:
                cand.append(title_src)
    return catalog


def choose_title(candidates):
    # Prefer the base revision (no "(Rev N)") then lexicographically smallest.
    def has_rev(s):
        return bool(re.search(r"\(Rev\s+\d+\)", s))

    ordered = sorted(candidates, key=lambda s: (has_rev(s), s))
    return normalize_title(ordered[0])


def integrity_report(db_path, catalog=None, require_catalog=False):
    entries, order, malformed, duplicates, sorted_ok, _ = load_db(db_path)
    print(f"titles.db: {db_path}")
    print(f"  entries total: {len(entries)}")
    print(f"  malformed lines: {len(malformed)}")
    for m in malformed[:10]:
        print(f"    - {m}")
    print(f"  duplicate keys: {len(duplicates)}" + (f" -> {duplicates[:10]}" if duplicates else ""))
    print(f"  strictly sorted: {sorted_ok}")
    missing_required = [k for k in REQUIRED_KEYS if k not in entries]
    req_status = ", ".join(k + "=" + ("yes" if k in entries else "NO") for k in REQUIRED_KEYS)
    print(f"  required keys present: {req_status}")
    ok = not malformed and not duplicates and sorted_ok and not missing_required
    if catalog is not None:
        ps1_total = len(catalog)
        present = sum(1 for k in catalog if k in entries)
        missing = [k for k in catalog if k not in entries]
        print(f"  Redump PS1 serials: {ps1_total}; present in db: {present}; missing: {len(missing)}")
        if missing:
            print(f"    examples missing: {', '.join(missing[:10])}")
        if require_catalog and missing:
            ok = False
    return ok


def update(db_path, dat_path):
    catalog = read_catalog(dat_path)
    entries, order, malformed, duplicates, sorted_ok, malformed_pairs = load_db(db_path)

    # Back up the original in memory for stats.
    before_total = len(entries) + len(malformed_pairs)
    ps1_before = sum(1 for k in catalog if k in entries)
    ps1_missing = sorted(k for k in catalog if k not in entries)

    changed = len(malformed_pairs) > 0 or len(duplicates) > 0 or not sorted_ok
    removed_noise = []
    added_catalog = []
    added_custom = []

    # Normalize malformed 4-digit aliases only when the canonical 5-digit key
    # already exists with the exact same title (never drop a unique entry).
    for key, value in malformed_pairs:
        m = re.match(r"^([A-Z]{4})-(\d{4})$", key)
        if m:
            canonical = f"{m.group(1)}-0{m.group(2)}"
            if canonical in entries and entries[canonical] == value:
                removed_noise.append((key, canonical))
                continue
        raise SystemExit(f"refusing to drop malformed entry with no canonical match: {key}={value!r}")

    for serial in ps1_missing:
        if serial in entries:
            continue
        title = choose_title(catalog[serial])
        entries[serial] = title
        added_catalog.append((serial, title))
        changed = True

    for serial, title in CUSTOM_ENTRIES.items():
        if serial not in entries:
            entries[serial] = title
            added_custom.append((serial, title))
            changed = True
        elif entries[serial] != title:
            print(f"warning: {serial} already exists with different title: {entries[serial]!r}")

    if not changed and not malformed and not duplicates and sorted_ok:
        print("titles.db already up to date; nothing to write.")
        return integrity_report(db_path, catalog, require_catalog=True)

    out_tmp = db_path + ".tmp"
    with open(out_tmp, "w", encoding="utf-8", newline="\n") as f:
        f.write(HEADER + "\n")
        for key in sorted(entries.keys()):
            value = entries[key]
            if "\n" in value or "\r" in value:
                value = value.replace("\r", " ").replace("\n", " ")
            line = f"{key}={value}"
            if len(line) > 510:
                print(f"warning: line for {key} is very long ({len(line)} chars)")
            f.write(line + "\n")
    os.replace(out_tmp, db_path)

    print("== titles.db update report ==")
    print(f"Redump PS1 serials in catalog: {len(catalog)}")
    print(f"DB entries before: {before_total}")
    print(f"PS1 (Redump) serials present before: {ps1_before}")
    print(f"PS1 (Redump) serials missing before: {len(ps1_missing)}")
    print(f"PS1 (Redump) serials added: {len(added_catalog)}")
    print(f"Custom entries added: {len(added_custom)} -> {added_custom}")
    print(f"Malformed aliases removed: {len(removed_noise)} -> {removed_noise}")
    print("Examples of added serials:")
    for serial, title in added_catalog[:15]:
        print(f"  {serial}={title}")
    if "SLES-02080" in entries:
        print(f"SLES-02080 confirmed: {entries['SLES-02080']}")
    for s in ("SLES-12080", "SLES-22080", "SLES-32080"):
        print(f"{s} confirmed: {entries.get(s, 'MISSING')}")
    print(f"Total DB entries after: {len(entries)}")
    return integrity_report(db_path, catalog, require_catalog=True)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    g = ap.add_mutually_exclusive_group(required=True)
    g.add_argument("--check", action="store_true", help="integrity + coverage report")
    g.add_argument("--update", action="store_true", help="add missing Redump PS1 serials")
    ap.add_argument("--db", default=DEFAULT_DB, help="path to titles.db")
    ap.add_argument("--dat", default=None, help="local Redump .dat or .zip (default: download)")
    ap.add_argument("--require-full-catalog", action="store_true", help="fail --check if Redump misses remain")
    args = ap.parse_args()

    if args.update:
        ok = update(args.db, args.dat)
    else:
        catalog = None
        if args.dat is not None:
            catalog = read_catalog(args.dat)
        else:
            try:
                catalog = read_catalog(None)
            except Exception as e:  # offline check still validates local integrity
                print(f"warning: could not fetch Redump DAT for coverage ({e}); checking local integrity only")
        ok = integrity_report(args.db, catalog, require_catalog=args.require_full_catalog)
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
