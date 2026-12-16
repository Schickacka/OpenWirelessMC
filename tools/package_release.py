#!/usr/bin/env python3
"""Monta o pacote de release do OpenWirelessMC a partir do build do PlatformIO.

Uso:
    python tools/package_release.py                 # linha 1.5 (.pio/build/esp32dev)
    python tools/package_release.py --check         # so confere o que ja existe
    python tools/package_release.py --build-dir DIR
    python tools/package_release.py --release-version 1.6.0

O que faz:
  * copia firmware.bin, bootloader.bin e partitions.bin do build para
    releases/v<VER>_package/ (e para releases/firmware_v<VER>.bin);
  * gera o ota_data_initial.bin (0x2000 bytes 0xFF) se faltar;
  * monta sdcard_assets.zip com default.mc e titles.db
    (multidisc.txt NAO entra: o firmware nao o le e, na raiz do SD, ele
    apenas acende o aviso de layout antigo);
  * monta OpenWirelessMC_v<VER>_Complete_Package.zip com o conteudo do pacote;
  * grava releases/SHA256SUMS-v<VER>.txt e imprime tamanho + sha256.

Sem dependencias externas. Os nomes dos arquivos de release seguem a linha
informada em --release-version (padrao: 1.5), de modo que gerar uma linha
nova (ex.: 1.6.0) NAO toca nos arquivos ja publicados de outra linha
(releases/v1.5_package/, releases/firmware_v1.5.bin etc.). A versao real do
firmware vem do app descriptor (PROJECT_VER do CMakeLists).
"""

import argparse
import hashlib
import os
import re
import sys
import zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REL_DIR = os.path.join(ROOT, "releases")
ASSETS = os.path.join(ROOT, "sdcard_assets")
OTA_BLANK = 0x2000
SDCARD_FILES = ["default.mc", "titles.db"]
BUILD_FILES = ["firmware.bin", "bootloader.bin", "partitions.bin"]


def pkg_dir(ver):
    return os.path.join(REL_DIR, "v%s_package" % ver)


def firmware_name(ver):
    return "firmware_v%s.bin" % ver


def complete_zip_name(ver):
    return "OpenWirelessMC_v%s_Complete_Package.zip" % ver


def sums_name(ver):
    return "SHA256SUMS-v%s.txt" % ver


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def project_version():
    """Versao real do firmware: PROJECT_VER (app descriptor) com fallback
    para o project() do CMakeLists."""
    cmake = os.path.join(ROOT, "CMakeLists.txt")
    try:
        with open(cmake, "r", encoding="utf-8") as f:
            text = f.read()
        m = re.search(r'set\s*\(\s*PROJECT_VER\s+"([^"]+)"', text)
        if m:
            return m.group(1)
        m = re.search(r"project\s*\(\s*openmc\s+VERSION\s+([0-9.]+)", text)
        if m:
            return m.group(1)
    except OSError:
        pass
    return "desconhecida"


def zip_dir_to(path, sources, base):
    """Zip deterministico: ordem fixa, data fixa (o conteudo e que importa)."""
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        for rel in sources:
            full = os.path.join(base, rel)
            info = zipfile.ZipInfo(rel, date_time=(2026, 10, 28, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            with open(full, "rb") as f:
                z.writestr(info, f.read())


def check_only(ver):
    ok = True
    pkg = pkg_dir(ver)
    fw_name = firmware_name(ver)
    print("versao do projeto: %s" % project_version())
    print("linha de release:  v%s" % ver)
    for path in (os.path.join(REL_DIR, fw_name),
                 os.path.join(pkg, fw_name),
                 os.path.join(REL_DIR, sums_name(ver))):
        if not os.path.isfile(path):
            print("FALTA: %s" % os.path.relpath(path, ROOT))
            ok = False
    for name in SDCARD_FILES:
        if not os.path.isfile(os.path.join(ASSETS, name)):
            print("FALTA: sdcard_assets/%s" % name)
            ok = False
    if os.path.isfile(os.path.join(pkg, "sdcard_assets.zip")):
        with zipfile.ZipFile(os.path.join(pkg, "sdcard_assets.zip")) as z:
            names = z.namelist()
            if "multidisc.txt" in names:
                print("AVISO: sdcard_assets.zip ainda distribui multidisc.txt")
                ok = False
            faltando = [n for n in SDCARD_FILES if n not in names]
            if faltando:
                print("AVISO: sdcard_assets.zip sem %s" % ", ".join(faltando))
                ok = False
    return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--build-dir", default=os.path.join(ROOT, ".pio", "build", "esp32dev"))
    ap.add_argument("--release-version", default="1.5",
                    help="linha de release, ex.: 1.5 ou 1.6.0 (padrao: 1.5)")
    ap.add_argument("--check", action="store_true", help="nao escreve nada; so confere o pacote")
    args = ap.parse_args()

    ver = args.release_version.strip()
    if not re.fullmatch(r"[0-9]+(\.[0-9]+)+", ver):
        sys.exit("--release-version invalido: %r (use algo como 1.5 ou 1.6.0)" % ver)
    pkg = pkg_dir(ver)
    fw_name = firmware_name(ver)
    zip_name = complete_zip_name(ver)

    if args.check:
        sys.exit(check_only(ver))

    for name in BUILD_FILES:
        if not os.path.isfile(os.path.join(args.build_dir, name)):
            sys.exit("build ausente: %s (rode 'pio run' antes)" % os.path.join(args.build_dir, name))
    for name in SDCARD_FILES:
        if not os.path.isfile(os.path.join(ASSETS, name)):
            sys.exit("asset ausente: sdcard_assets/%s" % name)

    os.makedirs(pkg, exist_ok=True)

    # Binarios do build.
    for name in BUILD_FILES:
        src = os.path.join(args.build_dir, name)
        with open(src, "rb") as f:
            data = f.read()
        with open(os.path.join(pkg, name), "wb") as f:
            f.write(data)
        if name == "firmware.bin":
            with open(os.path.join(pkg, fw_name), "wb") as f:
                f.write(data)
            with open(os.path.join(REL_DIR, fw_name), "wb") as f:
                f.write(data)
    os.unlink(os.path.join(pkg, "firmware.bin"))

    # Seletor OTA em branco (0x2000 bytes 0xFF) se nao existir.
    ota = os.path.join(pkg, "ota_data_initial.bin")
    if not os.path.isfile(ota) or os.path.getsize(ota) != OTA_BLANK:
        with open(ota, "wb") as f:
            f.write(b"\xFF" * OTA_BLANK)

    # assets do SD (sem multidisc.txt) - inclui o titles.db atual do repo.
    zip_dir_to(os.path.join(pkg, "sdcard_assets.zip"), SDCARD_FILES, ASSETS)

    # pacote completo.
    package_names = sorted(
        n for n in os.listdir(pkg)
        if n not in ("sdcard_assets.zip",) and os.path.isfile(os.path.join(pkg, n))
    ) + ["sdcard_assets.zip"]
    zip_dir_to(os.path.join(REL_DIR, zip_name), package_names, pkg)

    # soma de verificacao.
    sums = [
        (zip_name, os.path.join(REL_DIR, zip_name)),
        (fw_name, os.path.join(REL_DIR, fw_name)),
        ("v%s_package/%s" % (ver, fw_name), os.path.join(pkg, fw_name)),
        ("v%s_package/sdcard_assets.zip" % ver, os.path.join(pkg, "sdcard_assets.zip")),
    ]
    with open(os.path.join(REL_DIR, sums_name(ver)), "w", encoding="utf-8") as f:
        for label, path in sums:
            f.write("%s  %s\n" % (sha256(path), label))

    fw = os.path.join(pkg, fw_name)
    print("versao do projeto: %s" % project_version())
    print("linha de release:  v%s" % ver)
    print("%s: %d bytes" % (fw_name, os.path.getsize(fw)))
    print("sha256:            %s" % sha256(fw))
    print("sdcard_assets.zip: %d bytes (default.mc, titles.db)" %
          os.path.getsize(os.path.join(pkg, "sdcard_assets.zip")))
    print("sha256:            %s" % sha256(os.path.join(REL_DIR, zip_name)))
    print("pacote completo:   %s" % os.path.join(REL_DIR, zip_name))


if __name__ == "__main__":
    main()
