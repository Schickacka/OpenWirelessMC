# TINSEL_HANDOFF_LOG.md — Registro de Sincronização Bidirecional (OpenWirelessMC)

> Registro cronológico inverso (entradas mais recentes no topo) compartilhado entre **Antigravity (Gemini)** e agentes executores (**OpenCode/Tinsel** ou equivalentes).
> Leia sempre `../AGENTS.md` e a entrada mais recente deste arquivo antes de qualquer alteração.

---

## Histórico de Sessões

### [2026-12-15 22:41] — Preparação da publicação `v1.6.0` (README, release notes, pacote por linha, hashes) — OpenCode/Tinsel

- **Autor:** OpenCode (Tinsel) — execução; publicação (push/tag) **não** executada.
- **Base:** árvore da raiz pós-`1.6.0` (firmware já gravado via OTA no aparelho de teste). `tinsel/`, `arquivos-antigos/`, `sdkconfig.esp32dev` e os arquivos publicados da `v1.5` em `releases/` intocados (conferido por `sha256sum -c` antes/depois); D1–D13 preservados.

#### 1. Checklist numerado da rodada (estado provado)

1. **README atualizado — PROVADO:** contagem corrigida para **24.411 entradas** (24.412 linhas contando o cabeçalho `# OpenWirelessMC Global Game Database`; `titles.db` termina com LF) nos três pontos que citavam 23.465 (§1 “Catálogo Global”, tabela §2 e §4.4); `titles_version` descrito como **O(1)** (`stat` tamanho/data + contador de geração de upload) em vez de `size ^ mtime`; upload atômico/validado de `titles.db` pela Web UI documentado (§1, §6 e §7.4); instruções de instalação/OTA migradas para `releases/v1.6.0_package/`, `firmware_v1.6.0.bin` e card “Atualizações”; changelog com **v1.6.0 (Atual)** e **v1.5.3** no topo (v1.5.2 deixou de ser “Atual”), sem nomes de jogos comerciais nas entradas novas.
2. **`docs/RELEASE_NOTES_v1.6.0.md` — PROVADO:** criado com resumo, novidades (upload de `titles.db`, nomes só no banco, `titles_version` O(1), banco 24.411, UI reorganizada), correções/estabilidade, instruções de atualização v1.5.3 → v1.6.0 (Web OTA, serial, cartão SD, migração da 1.4), tabela de artefatos com **SHA-256 reais**, verificações executadas e limitações conhecidas.
3. **`tools/package_release.py` — PROVADO (antes/depois):** a versão original escrevia **sempre** em `releases/v1.5_package/`, `releases/firmware_v1.5.bin`, `releases/SHA256SUMS-v1.5.txt` e `releases/OpenWirelessMC_v1.5_Complete_Package.zip`, ou seja, **sobrescreveria a v1.5 publicada** — por isso não foi executado no estado original. Foi adicionado `--release-version` (padrão `1.5`, comportamento antigo preservado) que parametriza diretório do pacote, nome do firmware, arquivo de somas e zip completo; `project_version()` passou a ler `PROJECT_VER` (app descriptor) com fallback para `project() VERSION`.
4. **Pacote `v1.6.0` gerado sem tocar na `v1.5` — PROVADO:** `python3 tools/package_release.py --release-version 1.6.0 --build-dir /tmp/opencode/owmc-build/.pio/build/esp32dev` criou `releases/v1.6.0_package/` (`bootloader.bin`, `partitions.bin`, `ota_data_initial.bin`, `firmware_v1.6.0.bin`, `README.txt`, `flash_windows.bat`, `sdcard_assets.zip`), `releases/firmware_v1.6.0.bin`, `releases/OpenWirelessMC_v1.6.0_Complete_Package.zip` e `releases/SHA256SUMS-v1.6.0.txt`. `sha256sum -c` dos 10 arquivos da `v1.5` (capturados antes da geração) retornou **SUCESSO** em todos. `--check --release-version 1.6.0` → exit 0; `--check` (padrão v1.5) → exit 0.
5. **Banco de títulos novo dentro do pacote — PROVADO:** `sdcard_assets.zip` (324.657 B) contém `default.mc` (131.072 B) e `titles.db` cujo sha256 **dentro do zip** é `00ca7cb0…` (idêntico ao do repositório, 1.077.344 B, 24.411 entradas); `sdcard_assets.zip` do pacote e o copiado dentro do zip completo têm o mesmo sha256.
6. **Verificações finais — PROVADO:** `bash tests/host/run.sh` → **exit 0** (suíte completa, ASan/UBSan, inclui `test_45`–`test_47`); `python3 tools/test_migrate_sd.py` → **20/20**; `python3 tools/make_parent_db.py --check` → **475 pares OK**; `python3 tools/audit_titles_db.py --check --require-full-catalog` → exit 0 (24.411 entradas, 0 malformadas/duplicadas, ordenado, `SLES-02080`/`PICO-00001`/`BOOT`, 11.071/11.071 Redump PS1).
7. **Hashes finais — PROVADO:** `firmware_v1.6.0.bin` `5819c50a…` (1.104.528 B, idêntico a `build_beta/openmc_1.6.0.bin`, ≤ 1.966.080 B); `bootloader.bin` `32c964c0…`; `partitions.bin` `dbbebb5e…`; `ota_data_initial.bin` `7d2c7ac4…`; `sdcard_assets.zip` `d6d02970…`; `OpenWirelessMC_v1.6.0_Complete_Package.zip` `851b253d…` (916.003 B); `SHA256SUMS-v1.6.0.txt` `6c63650f…`; `titles.db` `00ca7cb0…`; `default.mc` `044c6dcc…`.

#### 2. Arquivos/símbolos alterados

- `README.md` (§1 catálogo, tabela §2, §4.4 cache/títulos, §6 árvore do SD, §7.2/7.3/7.4 instalação/OTA, §8 changelog).
- `CHANGELOG.md` (nova seção `[1.6.0] - 2026-12-15`, sem nomes de jogos).
- `docs/RELEASE_NOTES_v1.6.0.md` (novo).
- `tools/package_release.py` (`--release-version`, `pkg_dir/firmware_name/complete_zip_name/sums_name`, `check_only(ver)`, `project_version()` lendo `PROJECT_VER`).
- `releases/v1.6.0_package/` (novo, inclui `README.txt` e `flash_windows.bat` da linha 1.6), `releases/firmware_v1.6.0.bin`, `releases/OpenWirelessMC_v1.6.0_Complete_Package.zip`, `releases/SHA256SUMS-v1.6.0.txt`.
- `docs/TINSEL_HANDOFF_LOG.md`, `HANDOFF.md`.

#### 3. Pendências (nada disto foi executado)

1. **Publicação no GitHub:** `git add/commit`, tag `v1.6.0` e `git push` **não** foram executados (aguardando autorização explícita do usuário, conforme AGENTS §2.4/D12/D13).
2. **Bancada PS1 real** com a matriz pendente (boot, saves, troca a quente, queda de energia durante flush, SD removível, GameID multi-disco, Wi-Fi/OTA/config) e `heap_min` no `/api/status`.
3. **Revisão visual** da aba Sistema no navegador após OTA (`Atualizações` unificado, linha Rede | Atualizações | Logs).
4. **Publicação dos assets:** anexar os artefatos listados na release do GitHub e conferir os hashes publicados contra `releases/SHA256SUMS-v1.6.0.txt`.

### [2026-12-15 22:33] — Rodada `1.6.0` final (UI: firmware + `titles.db` unificados em “Atualizações”, textos enxutos) — OpenCode/Tinsel

- **Autor:** OpenCode (Tinsel) — execução; validação final pendente no Antigravity/Gemini.
- **Base:** árvore da raiz pós-`1.5.4-beta5`. `tinsel/`, `arquivos-antigos/`, `releases/` publicadas e `sdkconfig.esp32dev` intocados; D1–D13 preservados; sem commit/tag/push; versão final sem sufixo `-beta` (`1.6.0`).

#### 1. Checklist numerado da rodada (estado provado)

1. **Unificação dos cards Firmware + `titles.db` em `web_assets/footer.html` — PROVADO:** os dois cards anteriores (`Atualização de Firmware (Web OTA)` e `Banco de Títulos (titles.db)`) foram substituídos por **um único** card `🚀 Atualizações` com duas seções rotuladas (`Firmware` e `Banco de Títulos`) separadas por `<hr style="border:none; border-top:1px solid var(--border); margin:16px 0;">`. A aba Sistema passa a ter **6 cards** (SD, Wi-Fi, OWMC Hardware, Configurações de Rede, Atualizações, Logs em Tempo Real), fechando a segunda linha em 3 colunas (Rede | Atualizações | Logs) sem buraco no grid `repeat(auto-fit, minmax(320px,1fr))`.
2. **Textos enxutos — PROVADO:** firmware → `Atualize o firmware (.bin) via Wi-Fi.`; banco de títulos → `Atualize a lista de nomes dos jogos (titles.db) no cartão SD.`; rede → `Salvo na memória interna (NVS). Reinicie para aplicar.` e dica de senha → `No modo Cliente, use a senha da sua rede.` Nenhuma menção a `titles.db.tmp`/`CHAVE=VALOR`/bytes nulos permanece na UI (a string `titles.db.tmp` que sobra no `.bin` é apenas mensagem interna de erro do backend, não copy exibida).
3. **IDs e lógica JS intactos — PROVADO:** `ota-file`, `btn-ota-upload`, `ota-progress-container`, `ota-status-text`, `ota-percent`, `ota-bar`, `titles-file`, `btn-titles-upload`, `titles-upload-progress`, `titles-upload-status`, `titles-upload-percent`, `titles-upload-bar`, `cfg-keep-pass`, `config-form` seguem existindo **1×** cada; `uploadOTA()`, `uploadTitlesDb()`, `syncGameDatabase()`, validação 1 KB–2 MB e renderização por `textContent`/`createElement` não foram tocados (nenhum `innerHTML` com dados).
4. **Versão `1.6.0` (sem `-beta`) — PROVADO:** `CMakeLists.txt` (`PROJECT_VER "1.6.0"`) e fallback de `src/web/file_server.cc` (`: "1.6.0";`); string `1.6.0` presente no `.bin` e `1.5.4-beta5` ausente.
5. **Testes obrigatórios — PROVADO:** `bash tests/host/run.sh` → **exit 0** (`test_16`/`17`/`18` + `test_36` + `test_45`–`47`, ASan/UBSan); `python3 tools/test_migrate_sd.py` → **20/20 PASS**; `python3 tools/make_parent_db.py --check` → **475 pares OK**; `python3 tools/audit_titles_db.py --check --require-full-catalog` → exit 0 (24.411 entradas, 0 malformadas/duplicadas, ordenado, `SLES-02080`/`PICO-00001`/`BOOT` presentes, 11.071/11.071 Redump PS1).
6. **Build limpo e comparação de memória — PROVADO:** cópia limpa `/tmp/opencode/owmc-build` (sem `tinsel/`/`arquivos-antigos/`), `/tmp/opencode/pio-venv/bin/pio run`: **0 warnings**; RAM **178.048 B** (54,3%) — igual à `1.5.4-beta5`; Flash **1.098.757 B** vs **1.099.061 B** → **−304 B**; `.bin` **1.104.528 B ≤ 1.966.080 B** (margem 861.552 B); artefato `build_beta/openmc_1.6.0.bin` (sha256 `5819c50ab152b31c069b180a63f73a36c84199d753f597be31bafa5a7b2a3b8d`).

#### 2. Arquivos/símbolos alterados

- `web_assets/footer.html` (cards de Firmware e `titles.db` fundidos em `🚀 Atualizações` com `<hr>`; textos de rede enxutos; nenhum ID/classe/JS removido).
- `CMakeLists.txt` (`PROJECT_VER "1.6.0"`), `src/web/file_server.cc` (fallback `1.6.0`), `docs/TINSEL_HANDOFF_LOG.md`, `HANDOFF.md`.

#### 3. Pendências / checklist de bancada (NADA disto foi validado em hardware)

1. Gravar `build_beta/openmc_1.6.0.bin` via OTA/Web: confirmar `version: "1.6.0"` em `/api/status`, `sio_online: true`, `heap_min` saudável e abrir a aba Sistema para validar visualmente a bubble “Atualizações” (firmware + banco de títulos divididos por `<hr>`) e a linha Rede | Atualizações | Logs.
2. Enviar firmware `.bin` e `titles.db` pela mesma bubble: confirmar 201/200, `titles_version` mudando em `/api/status` e reload automático de `GAME_DB`/`populateGameTitles()`.
3. Confirmar rejeição 400 de `titles.db` inválido (pequeno/NUL/sem `CHAVE=VALOR`) preservando o banco atual e sem sobras `.tmp`/`.bak`; `config.txt`/`config.txt.imported` seguindo 403.
4. Bancada PS1 real (matriz pendente das betas anteriores: boot, saves, troca a quente, queda de energia durante flush, SD removível, GameID multi-disco, Wi-Fi/OTA/config) e `heap_min` no `/api/status`.
5. Após validação visual/bancada: decidir com o usuário sobre `tools/package_release.py`, commit/tag/push e publicação da `1.6.0` (nada disso foi executado).

### [2026-12-15 22:11] — Rodada `1.5.4-beta5` (`titles_version` O(1) por stat + geração de upload, sem CRC no `/api/status`) — OpenCode/Tinsel

- **Autor:** OpenCode (Tinsel) — execução; validação final pendente no Antigravity/Gemini.
- **Base:** árvore da raiz pós-`1.5.4-beta4`. `tinsel/`, `arquivos-antigos/`, `releases/` e `sdkconfig.esp32dev` intocados; D1–D13 preservados; sem commit/tag/push; sufixo `-beta5` mantido.

#### 1. Checklist numerado da rodada (estado provado)

1. **Remoção do CRC por leitura de `titles.db` em `api_status_handler` — PROVADO (código + build + host):** removidos `g_titles_crc_table[256]`, `g_titles_crc_table_ready`, `g_titles_cached_size`, `g_titles_cached_mtime`, `g_titles_cached_crc`, `InvalidateTitlesVersionCache()` e o `malloc(1024)`/loop `fread` de `src/web/file_server.cc`; nenhum `fopen`/`fread`/`malloc` de `titles.db` resta no caminho de `/api/status`.
2. **Cálculo O(1) do `titles_version` — PROVADO:** `static uint32_t g_titles_upload_gen = 0;` incrementado (`g_titles_upload_gen++;`) no sucesso da substituição atômica de `titles.db` em `api_fs_put_handler`; `api_status_handler` faz só `stat(titles_path,&t_stat)` e calcula `((uint32_t)t_stat.st_size ^ (uint32_t)t_stat.st_mtime) ^ (g_titles_upload_gen * 2654435761u)`, com fallback `1u` se resultar `0`.
3. **Testes `titles_version` — PROVADO (`test_45`/`test_46`):** `test_45` confirma `titles_version != 0` com `titles.db` presente, upload válido substitui o arquivo e muda `titles_version` imediatamente mesmo em substituição de mesmo tamanho (gen bump), e `.tmp` não sobra; `test_46` confirma que upload muito pequeno, binário com byte NUL e texto sem `CHAVE=VALOR` retornam 400 preservando `titles.db` e mantendo `titles_version` inalterado, e que upload válido seguinte funciona e muda a versão.
4. **Versão `1.5.4-beta5` — PROVADO:** `CMakeLists.txt` (`PROJECT_VER "1.5.4-beta5"`) + fallback `src/web/file_server.cc`; string `1.5.4-beta5` verificada no `.bin`.
5. **Testes obrigatórios — PROVADO:** `bash tests/host/run.sh` → **exit 0** (`test_16`/`17`/`18` + `test_36` + `test_45`–`47`, ASan/UBSan); `python3 tools/test_migrate_sd.py` → **20/20 PASS**; `python3 tools/make_parent_db.py --check` → **475 pares OK**; `python3 tools/audit_titles_db.py --check --require-full-catalog` → exit 0 (24.411 entradas, 0 malformadas/duplicadas, ordenado, `SLES-02080`/`PICO-00001`/`BOOT` presentes, 11.071/11.071 Redump PS1).
6. **Build limpo e RAM antes/depois — PROVADO:** cópia limpa `/tmp/opencode/owmc-build` (sem `tinsel/`/`arquivos-antigos/`), `/tmp/opencode/pio-venv/bin/pio run`: **0 warnings**; RAM **178.048 B** (54,3%) vs **179.080 B** na `1.5.4-beta4` → **−1.032 B de DRAM**; Flash **1.099.061 B** vs **1.099.381 B** → **−320 B**; `.bin` **1.104.832 B ≤ 1.966.080 B** (margem 861.248 B); artefato `build_beta/openmc_1.5.4-beta5.bin` (sha256 `6806d2a0df6a20a7249c8e8f7a2645b34a9951b73ef1b3056ceeefdcdd8cf4fe`).

#### 2. Arquivos/símbolos alterados

- `src/web/file_server.cc` (remove cache CRC/`g_titles_crc_table*`/`g_titles_cached_*`/`InvalidateTitlesVersionCache`; adiciona `g_titles_upload_gen`; `api_status_handler` O(1) via `stat`; `api_fs_put_handler` incrementa geração no sucesso; fallback `1.5.4-beta5`).
- `tests/host/test_web.cc` (`test_45`/`test_46` com checagens de `titles_version != 0`, mudança em upload válido e constância em upload rejeitado).
- `CMakeLists.txt` (`PROJECT_VER "1.5.4-beta5"`), `docs/TINSEL_HANDOFF_LOG.md`, `HANDOFF.md`.

#### 3. Pendências / checklist de bancada (NADA disto foi validado em hardware)

1. Gravar `build_beta/openmc_1.5.4-beta5.bin` via OTA/Web e medir no navegador o primeiro acesso ao HTML e a `/api/status` logo após o boot (deve responder sem varredura de `titles.db`), conferindo `version: "1.5.4-beta5"`, `sio_online: true` e `heap_min` via `/api/status` (RAM caiu ~1 KB no build).
2. Enviar `sdcard_assets/titles.db` pelo card “Banco de Títulos (titles.db)” da aba Sistema: confirmar 201, `titles_version` alterado em `/api/status` (inclusive em reenvio do mesmo arquivo, pois a geração incrementa), e reload automático de `GAME_DB`/`populateGameTitles()`.
3. Confirmar que upload inválido de `titles.db` (pequeno/NUL/sem `CHAVE=VALOR`) retorna 400 e mantém `titles_version` e o banco atual inalterados; `config.txt`/`config.txt.imported` continuam 403.
4. Bancada PS1 real (matriz pendente das betas anteriores: boot, saves, troca a quente, queda de energia durante flush, SD removível, GameID multi-disco, Wi-Fi/OTA/config) e `heap_min` no `/api/status`.
5. Só após aprovação em bancada: remover `-beta`, gerar release oficial e fazer commit/tag/push (não autorizados).

### [2026-12-15 21:53] — Rodada `1.5.4-beta4` (nomes só via `titles.db` + upload seguro/atômico de `titles.db` pela Web UI) — OpenCode/Tinsel

- **Autor:** OpenCode (Tinsel) — execução; validação final pendente no Antigravity/Gemini.
- **Base:** árvore da raiz pós-`1.5.4-beta3`. `tinsel/`, `arquivos-antigos/`, `releases/` e `sdkconfig.esp32dev` intocados; D1–D13 preservados; sem commit/tag/push; sufixo `-beta4` mantido (pré-release).

#### 1. Checklist numerado da rodada (estado provado)

1. **`BOOT=Boot Card` em `titles.db` — PROVADO (script `--check`):** adicionado `BOOT=Boot Card` via `tools/audit_titles_db.py --update`; total **24.411** entradas, 0 malformadas, 0 duplicadas, ordenação estrita, UTF-8/LF, nenhuma entrada existente alterada (somente +1 linha `BOOT`), sha256 `00ca7cb029e1ef45fd216fe41da7cd43bf20167c1b27b78ce74ba91789c02b1e`; `PICO-00001=PicoStation` mantido.
2. **`tools/audit_titles_db.py` — PROVADO:** `KEY_RE` aceita `BOOT` além de `XXXX-NNNNN`; `CUSTOM_ENTRIES` inclui `BOOT=Boot Card` e `PICO-00001=PicoStation`; `REQUIRED_KEYS` exige `SLES-02080`, `PICO-00001` e `BOOT`; `--check --require-full-catalog` → exit 0.
3. **`web_assets/footer.html` sem nomes chumbados — PROVADO (código + build; grep 0 ocorrências de `"Boot Card"`/`"PicoStation"` no arquivo):** removido o bloco especial de `PICO` (agora `PICO-00001` casa no regex padrão e busca `GAME_DB["PICO-00001"]`, com região via `getRegionFromPrefix("PICO")` = `BR 🇧🇷`); `default.mc`/`BOOT`/`BootCard*` apenas normalizam para a chave `BOOT` e retornam `{ title: GAME_DB["BOOT"] || "BOOT", region: getRegionFromPrefix("BOOT"), code: "BOOT" }` (sem chumbar `"Boot Card"`); `getRegionFromPrefix` mantém `BOOT`/`PICO` → `BR 🇧🇷`; renderização continua por `textContent`/`createElement` (nenhum `innerHTML` com dados); texto da FAQ reescrito sem marca.
4. **Upload `titles.db` no backend — PROVADO (host `test_45`–`test_47` + build):** em `src/web/file_server.cc` `api_fs_put_handler` aceita somente `rel_path == "titles.db"` (raiz; `MemoryCards/PS1/titles.db` continua 403), grava em `/sdcard/titles.db.tmp` (nunca abre o atual para escrita), valida com `ValidateTitlesDbFile`: tamanho 1 KiB–2 MiB, nenhum byte `0x00`, pelo menos uma linha válida `CHAVE=VALOR`; em falha remove `.tmp`, libera `fs_transfer_busy` e responde HTTP 400 vazio de efeito sobre o `titles.db` atual; em sucesso faz backup + `rename` do `.tmp` sobre `/sdcard/titles.db`, remove `.bak` e chama `InvalidateTitlesVersionCache()` (cache de CRC em `g_titles_cached_*` movido para escopo de arquivo) — `/api/status` reflete o novo CRC imediatamente mesmo com mesmo tamanho/mtime no FAT; `config.txt` e `config.txt.imported` seguem bloqueados (403) em upload/rename/delete/listagem/download; `IsFsPathAllowed` continua negando `titles.db` para rename/delete/duplicar.
5. **Upload `titles.db` na Web UI — PROVADO (código + build; interação no navegador = bancada):** card “Banco de Títulos (titles.db)” na aba Sistema (input `.db`, botão `Enviar titles.db`, barra de progresso/status via `textContent`) e `uploadTitlesDb()` via XHR `POST /api/fs/put?path=titles.db&overwrite=1`; após sucesso limpa cache `localStorage`, consulta `/api/status` e chama `syncGameDatabase(version, true)` (busca `/titles.db?v=...` com `cache: 'no-store'`, refaz `parseTitlesDb` em `GAME_DB` e chama `populateGameTitles()`/`sortTable`).
6. **Testes host — PROVADO:** `test_45` (upload válido substitui arquivo, sem `.tmp`, `titles_version` muda em substituição de mesmo tamanho), `test_46` (muito pequeno, NUL, sem `CHAVE=VALOR` → 400, `titles.db` antigo preservado, `.tmp` ausente, upload válido seguinte funciona), `test_47` (`config.txt`, `.sd2psx/config.txt.imported`, `MemoryCards/PS1/titles.db` → 403), `test_29` atualizado para o novo contrato.
7. **Versão/build `1.5.4-beta4` — PROVADO:** `CMakeLists.txt` (`PROJECT_VER "1.5.4-beta4"`) + fallback `src/web/file_server.cc`; cópia limpa `/tmp/opencode/owmc-build` (sem `tinsel/`/`arquivos-antigos/`) com `/tmp/opencode/pio-venv/bin/pio run`: **0 warnings**, RAM **179.080 B**, Flash **1.099.381 B**, `.bin` **1.105.152 B ≤ 1.966.080 B** (margem 861.928 B), string `1.5.4-beta4` no binário; artefato `build_beta/openmc_1.5.4-beta4.bin` (sha256 `cdad7bf19f26ad443d9017035734398718786a76e9e54ee5d95e8d429ed7ee27`).
8. **Bateria final — PROVADO:** `bash tests/host/run.sh` → **exit 0** (`test_16`/`17`/`18` + `test_36` + `test_45`–`47`, ASan/UBSan); `python3 tools/test_migrate_sd.py` → **20/20 PASS**; `python3 tools/make_parent_db.py --check` → **475 pares OK**; `python3 tools/audit_titles_db.py --check --require-full-catalog` → exit 0 (24.411 entradas, 0 malformadas/duplicadas, ordenado, `SLES-02080`/`PICO-00001`/`BOOT` presentes, 11.071/11.071 Redump PS1).

#### 2. Arquivos/símbolos alterados

- `sdcard_assets/titles.db` (+`BOOT=Boot Card`; 24.411 entradas).
- `tools/audit_titles_db.py` (`KEY_RE`, `CUSTOM_ENTRIES`, `REQUIRED_KEYS`).
- `web_assets/footer.html` (`resolveGameInfo`, `syncGameDatabase(forceReload)`, `uploadTitlesDb`, card de upload na aba Sistema, remoção dos nomes chumbados).
- `src/web/file_server.cc` (`ValidateTitlesDbFile`, `IsTitlesDbUploadPath`, `InvalidateTitlesVersionCache`, `g_titles_*`, `api_fs_put_handler`, uso do cache global em `api_status_handler`).
- `tests/host/test_web.cc` (`test_29`, `test_45`, `test_46`, `test_47`, helpers `MakeValidTitlesDb`/`GetStatusTitlesVersion`/`ReadWholeFile`).
- `CMakeLists.txt`, `docs/TINSEL_HANDOFF_LOG.md`, `HANDOFF.md`.

#### 3. Pendências / checklist de bancada (NADA disto foi validado em hardware)

1. Gravar `build_beta/openmc_1.5.4-beta4.bin` via OTA/Web e confirmar `/api/status` com `version: "1.5.4-beta4"`, `sio_online: true`.
2. Na aba Sistema da Web UI, usar o card “Banco de Títulos (titles.db)” para enviar `sdcard_assets/titles.db` (não é mais necessário copiar manualmente para a raiz do SD): confirmar progresso, HTTP 201, `titles_version` mudando em `/api/status`, reload automático de `GAME_DB`/`populateGameTitles()` e exibição de `Boot Card (BR 🇧🇷)`, `PicoStation (BR 🇧🇷)` e `SLES-02080` (série multi-disco, região EU).
3. Testar rejeição pela UI: arquivo pequeno/aleatório/binário deve mostrar erro 400 e manter o `titles.db` atual funcionando; confirmar que não sobra `titles.db.tmp`/`.bak` na raiz do SD.
4. Confirmar que `/api/fs/put?path=config.txt` e `path=.sd2psx/config.txt.imported` continuam 403 e que `titles.db` fora da raiz (`MemoryCards/PS1/titles.db`) também é recusado.
5. Bancada PS1 real (matriz pendente das rodadas beta1–beta3: boot, saves, troca a quente, queda de energia durante flush, SD removível, GameID multi-disco, Wi-Fi/OTA/config) e `heap_min` via `/api/status`.
6. Só após aprovação em bancada: remover `-beta`, gerar release oficial e fazer commit/tag/push (não autorizados).

### [2026-12-15 21:34] — Rodada `1.5.4-beta3` (Boot/PICO na Web UI + auditoria Redump PS1 do `titles.db`) — OpenCode/Tinsel

- **Autor:** OpenCode (Tinsel) — execução; validação final pendente no Antigravity/Gemini.
- **Base:** árvore da raiz pós-`1.5.4-beta2`. `tinsel/`, `arquivos-antigos/`, `releases/` e `sdkconfig.esp32dev` intocados; D1–D13 preservados; sem commit/tag/push; sufixo `-beta3` mantido (pré-release).

#### 1. Checklist numerado da rodada (estado provado)

1. **Web UI — BOOT/`BootCard*`/`default.mc` como `Boot Card (BR 🇧🇷)` — PROVADO (código + build; render no navegador = bancada):** `web_assets/footer.html` `getRegionFromPrefix()` (`:399`) mapeia `BOOT`/`PICO` → `"BR 🇧🇷"`; `resolveGameInfo()` (`:418`) trata `default.mc`, pasta `boot` e prefixo `bootcard` retornando `{title:"Boot Card", region:"BR 🇧🇷", code:"BOOT"}`; `populateGameTitles()` continua renderizando `textContent`/`createElement` (nenhum `innerHTML` com dados) → exibe `Boot Card (BR 🇧🇷)` inclusive na coluna Título de pasta vazia.
2. **Web UI — prefixo `PICO` (`PICO-00001`, `PICO-00001-1.mcd`, pasta `PICO`) como `PicoStation (BR 🇧🇷)` — PROVADO (código + build):** `resolveGameInfo()` (`:430-437`) valida prefixo `pico` (case-insensitive), normaliza `PICO-N` → `PICO-0000N` e usa `GAME_DB[picoCode] || GAME_DB["PICO-00001"] || "PicoStation"` com região `BR 🇧🇷` e fallback `PicoStation` mesmo com `titles.db` antigo no SD.
3. **`PICO-00001=PicoStation` em `titles.db` — PROVADO:** entrada adicionada; `game_lookup.cc` faz varredura linear (`fopen`+`fgets` em `LookupGameByName`, `:299-518`) — não há busca binária, mas a ordenação estrita foi mantida; `tests/host/test_main.cc` copia `sdcard_assets/titles.db` para `tests_sdcard/titles.db` (`:556`) antes dos testes; novo `test_36` valida lookup direto por `SLES-02080`, `SLES-32080` e `PICO-00001`→`PicoStation` (confidence 100, sem citar nomes de jogos).
4. **Auditoria completa `titles.db` × Redump PS1 — PROVADO:** baixado DAT oficial `https://redump.info/datfile/psx/` (10.989 jogos, **11.071 seriais PS1 únicos**); antes: 10.126 seriais PS1 presentes, **945 faltando**; adicionados todos os 945 com título normalizado (remove tags de região/idioma, `:`→` - `, mantém `(Disc N)`, `(Rev N)`, `(Demo)`, `(Beta)`, etc.); exemplos: `SLES-02080/12080/22080/32080` (discos 1–4 da série europeia), `SLUS-80594`, `SCUS-94200`, `SCED-00816`, `SLED-01093`, `PAPX-90001`, `SIPS-60010`, `SLKA-02004`; cobertura final **11.071/11.071 (0 faltando)**.
5. **Regras de não-regressão do `titles.db` — PROVADO:** todas as 23.464 entradas válidas antigas (PS1+PS2) preservadas **byte a byte** (diff programático: 0 valores alterados); único removido: alias malformado `SLUS-0009=...`, idêntico ao já existente `SLUS-00009=...` (chave 4 dígitos não segue convenção `XXXX-NNNNN`); **+945 Redump +1 `PICO-00001`** → total **24.410** entradas, 0 malformadas, 0 duplicadas, estritamente ordenadas, 0 CRLF, UTF-8/LF, linha máxima 182 B (< `kTitlesLineMax` 512).
6. **Script reproduzível criado — PROVADO:** `tools/audit_titles_db.py` com `--check` (integridade + cobertura Redump, `--dat` local opcional) e `--update` (baixa/usa DAT, insere só faltantes, protege existentes, relata antes/depois/exemplos); `--check --require-full-catalog` → **exit 0**.
7. **Validação/build `1.5.4-beta3` — PROVADO:** bump `CMakeLists.txt:6` (`PROJECT_VER "1.5.4-beta3"`) + fallback `src/web/file_server.cc:2643`; cópia limpa `/tmp/opencode/owmc-build` (sem `tinsel/`/`arquivos-antigos/`) com `/tmp/opencode/pio-venv/bin/pio run`: **0 warnings**, RAM **179.080 B**, Flash **1.092.845 B**, `.bin` **1.098.624 B ≤ 1.966.080 B** (margem 867.456 B), artefato `build_beta/openmc_1.5.4-beta3.bin` (sha256 `38e9406de6fb77040f2c55bb74391cdfbeb8aff54b942dbb71dd1de19391d555`), string `1.5.4-beta3` no binário.
8. **Testes host — PROVADO:** `bash tests/host/run.sh` → **exit 0** (`test_16`, `test_17`, `test_18` de `game_lookup` verdes sob ASan/UBSan + `test_36`); `python3 tools/test_migrate_sd.py` → **20/20 PASS**; `python3 tools/make_parent_db.py --check` → **475 pares OK**.

#### 2. Arquivos/símbolos alterados

- `web_assets/footer.html` (`getRegionFromPrefix`, `resolveGameInfo` — BOOT/PICO; XSS preservado).
- `sdcard_assets/titles.db` (+945 seriais Redump PS1, +`PICO-00001`, −alias `SLUS-0009`; 24.410 linhas, sha256 `519c09a58c569ae799baaba586751893a2303a46e3f1b244783b50cceef80f05`).
- `tools/audit_titles_db.py` (novo: `load_db`, `read_catalog`, `normalize_title`, `update`, `integrity_report`).
- `tests/host/test_main.cc` (`test_36_titles_db_required_serials_lookup`).
- `CMakeLists.txt`, `src/web/file_server.cc` (versão `1.5.4-beta3`), `docs/TINSEL_HANDOFF_LOG.md`, `HANDOFF.md`.

#### 3. Pendências / checklist de bancada (NADA disto foi validado em hardware)

1. **Copiar `sdcard_assets/titles.db` para a raiz do SD** (substituindo o arquivo atual; após copiar, o `/api/status` `titles_version` muda e a Web UI recarrega o banco) — sem isso o firmware novo até mostra Boot Card/PicoStation por fallback, mas seriais novos como `SLES-02080` não resolvem nome.
2. Web UI no navegador: conferir `BOOT` e `BootCard-1.mcd` exibindo `Boot Card (BR 🇧🇷)`; `PICO-00001` (pasta e arquivo `.mcd`) exibindo `PicoStation (BR 🇧🇷)`; nenhum título/pasta com markup executa (XSS permanece em `textContent`).
3. Gravar `build_beta/openmc_1.5.4-beta3.bin` via OTA/Web e confirmar `/api/status` com `version: "1.5.4-beta3"`, `sio_online: true`, `heap_min` saudável.
4. Bancada PS1 real com a matriz já pendente da `1.5.4-beta1/beta2` (boot, saves, troca a quente, queda de energia durante flush, SD removível, GameID multi-disco, Wi-Fi/OTA/config).
5. Conferir no SD real que cartões/pastas antigos com prefixo `PICO` ou pasta `BOOT` continuam montando normalmente (mudança é apenas de exibição na UI).

### [2026-12-14 11:42] — Rodada `1.5.4-beta2` (4 ajustes pós-revisão + build limpo)

- **Autor:** Antigravity
- **Base:** Árvore da raiz após `1.5.4-beta1`. `tinsel/`, `arquivos-antigos/`, `releases/` e `sdkconfig.esp32dev` intocados; D1–D13 preservados; sem commit/tag/push.

#### 1. Checklist numerado da rodada (estado provado)
1. **`web_assets/footer.html` + `tests/host/test_web.cc` — PROVADO (código + build + host):** `saveConfig` agora aplica `keepPassword` somente com `(pass.length === 0) && !!keepPassBox && keepPassBox.checked && configPasswordSet`; listener `input` em `#cfg-pass` (registrado no `DOMContentLoaded`) desmarca `#cfg-keep-pass` ao digitar nova senha. `test_44_keep_password_and_status_flag` ampliado cobrindo troca efetiva de senha sem `keep_password=1`. Execução interativa no navegador permanece no checklist de bancada.
2. **`src/storage/storage.cc`/`.h` + `tests/host/test_main.cc` — PROVADO (host ASan/UBSan + build):** `RememberPendingGameID` zera `pending_retry_count` e `pending_next_retry_ms` quando `strcasecmp(pending_game_id, game_id_str) != 0`; retry periódico extraído para `TickPendingGameIDRetry(uint32_t now_ms)` com comparação wrap-safe `(int32_t)(now_ms - pending_next_retry_ms) >= 0`. `test_35_pending_game_id_retry_reset_on_new_id` prova esgotamento de 24 retries com wrap-around (`0xFFFFF000u`), recusa na 25ª tentativa e retomada imediata ao falhar novo GameID diferente (`SLUS-55552`).
3. **`src/playstation/sio_memory_card.cc` — CÓDIGO + BUILD (comportamento SIO = bancada/LA):** `TickReadCommand` case 7 define `skip_ack = true;` junto com `current_command = Commands::kError;` quando `sector >= 1024`, encerrando após o segundo `0xFF`.
4. **`.gitignore` + versão `1.5.4-beta2` — PROVADO:** `build_beta/` adicionado ao `.gitignore`; `CMakeLists.txt` (`PROJECT_VER "1.5.4-beta2"`) e fallback em `src/web/file_server.cc` atualizados (string `1.5.4-beta2` verificada no `.bin`).

#### 2. Arquivos/símbolos alterados e resultados reais
- Arquivos alterados: `web_assets/footer.html` (`saveConfig`, `DOMContentLoaded`), `src/storage/storage.h`/`.cc` (`RememberPendingGameID`, `TickPendingGameIDRetry`, `Task_Write`), `src/playstation/sio_memory_card.cc` (`TickReadCommand` case 7), `.gitignore`, `CMakeLists.txt`, `src/web/file_server.cc`, `tests/host/test_main.cc` (`test_35_pending_game_id_retry_reset_on_new_id`), `tests/host/test_web.cc` (`test_44_keep_password_and_status_flag`).
- Testes host: `bash tests/host/run.sh` → **exit 0** (`test_main` incl. `test_35`, `test_ram`, `test_web` incl. `test_44`, com ASan/UBSan); `python3 tools/test_migrate_sd.py` → **20/20 PASS**; `python3 tools/make_parent_db.py --check` → **475 pares OK**.
- Build PlatformIO (`/tmp/opencode/owmc-build`, sem `tinsel/` e `arquivos-antigos/`): **0 warnings** (`ZERO_WARNINGS`), `RAM 179.080 B` (54,7% de 327.680 B), `Flash 1.092.109 B` (55,5% de 1.966.080 B), `build_beta/openmc_1.5.4-beta2.bin` **1.097.888 B ≤ 1.966.080 B** (margem `868.192 B`).

#### 3. Pendências / checklist de bancada (NADA disto foi validado em hardware)
- Mesma bateria de bancada da `1.5.4-beta1` (PS1 real, queda de energia durante save, SD removível, Web UI/XSS/config senha/OTA/Wi-Fi, `heap_min` via `/api/status`, LA se sintoma de ACK ocorrer), acrescida de:
  1. Digitar nova senha em `#cfg-pass` na Web UI estando `#cfg-keep-pass` marcado: verificar que o checkbox desmarca ao digitar e a nova senha é gravada na NVS após salvar e reiniciar.
  2. Leitura de setor `>= 1024` no barramento SIO (se testado via homebrew/LA): confirmar ausência de ACK após o segundo `0xFF`.

### [2026-12-14] — Revisão Pente Fino Gemini da entrega `1.5.4-beta1` (Antigravity / Gemini)

- **Autor:** Antigravity / Gemini
- **Escopo:** Revisão linha a linha do diff completo de `1.5.4-beta1` contra `HEAD 2063dd6c` (`3.070` linhas de código excluindo `tests_sdcard`, `15` arquivos de código/web + `4` arquivos de teste), verificação do build PlatformIO (`0` warnings, RAM `179.080 B`, Flash `1.091.681 B`, `openmc_1.5.4-beta1.bin` `1.097.456 B`) e dos testes host (`tests/host/run.sh`, `test_migrate_sd.py` `20/20`, `make_parent_db.py --check` `475` pares). **Nenhum código-fonte de firmware foi alterado nesta revisão.**

#### 1. Aprovado na revisão
- Todos os bugs do `tinsel/` foram evitados: `FlushPending` marca `committed_to_storage=true` antes de `WriteFile` com `commit_generation` + `AnySectorDirty`, `LoadCardImpl` valida header antes de desmontar e em short-read mantém emulação desabilitada com `FillWithSafeTemplate`, `WriteFile` sem fallback `"wb"` e sem `malloc` por flush, e `titles_version` com CRC32 em heap de `1 KB` + cache `(size, mtime)`.
- `#58` XSS corrigido (`footer.html` sem `innerHTML` com dados, `deleteEmptyFolder` com `decodeURIComponent`, `.html` como `attachment` + `X-Content-Type-Options: nosniff`); `#69` zero `ESP_ERROR_CHECK` no Wi-Fi; `#8/#9/#24` arming ordenado + `desired_memory_card_enabled` + stack Core 1 `2048 B` + `sio_online`.
- D1–D13 preservados (`sdkconfig.esp32dev` idêntico, timing `84`/`20` intacto, `ActiveMode` HIGH-antes-de-enable).

#### 2. Pendências encontradas na revisão (corrigir em `1.5.4-beta2` antes da bancada)
1. **[MÉDIA] `web_assets/footer.html` (`saveConfig`):** O checkbox `#cfg-keep-pass` vem `checked` por padrão; se o usuário digitar uma nova senha em `#cfg-pass` sem desmarcar manualmente, `if (keepPassword) { pass = ""; }` descarta a nova senha silenciosamente. Corrigir para `var keepPassword = (pass.length === 0) && !!keepPassBox && keepPassBox.checked && configPasswordSet;` (e desmarcar automaticamente em `oninput` de `#cfg-pass`).
2. **[BAIXA/MÉDIA] `src/storage/storage.cc` (`RememberPendingGameID` / `Task_Write`):** Se um GameID anterior esgotou `pending_retry_count == 24`, um novo GameID diferente que falhe transientemente não é retentado porque `RememberPendingGameID` não zera `pending_retry_count`/`pending_next_retry_ms`. Zerar o orçamento de retry quando `strcasecmp(pending_game_id, game_id_str) != 0` e usar comparação wrap-safe `(int32_t)(now_ms - pending_next_retry_ms) >= 0`.
3. **[BAIXA] `src/playstation/sio_memory_card.cc` (`TickReadCommand` case 7):** Para `sector >= 1024`, definir também `skip_ack = true;` ao marcar `Commands::kError`, encerrando após o segundo `0xFF` como no hardware Sony.
4. **[HIGIENE] `.gitignore`:** Adicionar `build_beta/` ao `.gitignore`.

### [2026-12-14 11:15] — Rodada `1.5.4-beta1` executada a partir da árvore limpa v1.5.3 (OpenCode/Tinsel)

- **Autor:** OpenCode (Tinsel) — execução; validação final pendente no Antigravity/Gemini.
- **Base:** árvore limpa da raiz (v1.5.3). Nenhum arquivo de `tinsel/` ou `arquivos-antigos/` foi mesclado ou editado. D1–D13 preservados (timing 84/20 e 160 MHz intactos, push-pull/Hi-Z intactos, `kHotSwapSettleMs=2500`, MMCE `0x22–0x26` sem resposta, `sdkconfig.esp32dev` e `releases/` intocados, sem push/tag).

#### 1. Checklist numerado da rodada (estado provado)

1. **`#26` — PROVADO (host+build):** `WriteFile()` sem fallback `"wb"`: valida `stat==131072` B, abre `"r+b"`, erro preserva dirty para retry. Host: `test_main` verde.
2. **`#29`/`#31` — PROVADO (host+build):** snapshot estável (8 tentativas; instável → pula o setor mantendo dirty); bitmap `written_bits[32]` + versões pendentes em BSS (sem `malloc` por flush); `saved_version` só promovido após `fflush==0 && fsync==0 && fclose==0`. `fsync` checado também em `CreateBlankFormattedCard`, INIs de canal, upload legado, `/api/fs/put` e duplicate.
3. **`#30` SEM o bug do `tinsel/` — PROVADO (host `test_31`):** sem cartão/SD e com sujeira → `false` sem marcar limpo; `committed_to_storage=true` **antes** de `WriteFile()` + `commit_generation`/`AnySectorDirty()` depois → escrita do Core 1 durante o flush é detectada, flush limpo nunca fica pendente para sempre. Descarte só explícito e logado em `LoadCardImpl` quando nada está montado.
4. **`#27` SEM o bug do `tinsel/` — PROVADO (host `test_32` com truncamento real durante o settle):** header `MC`+checksum validados do handle aberto **antes** de desabilitar; leitura em loop; short-read → `loaded_file_path` limpo, slot **permanece desabilitado**, RAM re-preenchida com o template seguro (nunca serve imagem rasgada) + log explícito. `test_32` trunca o arquivo ao detectar a desabilitação e confere template/DISABLED/recuperação por novo mount.
5. **`#32` — PROVADO (host `test_33`):** `CreateGameCardForID` com tamanho errado → `.invalid` + cartão novo (nunca `"wb"` sobre existente).
6. **`#28` — CÓDIGO (build; revisão):** rename e delete legado rechecando cartão montado **sob `StorageLock`**, imediatamente antes de `rename()`/`unlink()`.
7. **`#38` — CÓDIGO:** `max_files` 5→8 em `sdcard.cc` (+ inicializadores `data4..7=-1` para zerar warnings pré-existentes do struct).
8. **`#42` — PROVADO PARCIAL (host `test_34` + código):** toda falha de `SwitchToGameID` (exceto ID inválido) lembra `pending_game_id`; `Task_Write` retenta a cada 5 s até 24 tentativas; sucesso limpa pendência e só então publica `last_game_id`. Host cobre falha→`ApplyPendingGameID()` (mesma entrada do remount); o timer da `Task_Write` exige bancada.
9. **`#48` — PROVADO (host `test_30`, incl. buffers exatos sob ASan):** `NormalizeGameID` sem leitura OOB, token ancorado `4 letras + separador opcional + exatamente 5 dígitos` (ponto intra-serial removido), fronteiras alfanuméricas antes/depois.
10. **`#3`/`#24` — CÓDIGO (build):** `APP_CPU_STACK_SIZE` 512→2048 B com NULL → `false`; `main.cc` checa `start_app_cpu()`, loga falha explícita, expõe `sio_online` em `/api/status`.
11. **`#8`/`#9` — CÓDIGO (build; timing = bancada/LA):** ordem de arming pins mascarados → stall → hooks mascarados → Core 1 → arm final; `desired_memory_card_enabled` Core0→Core1 com barreiras; cauda do handler em `spi.cc` não reabilita SPI se a emulação foi desabilitada; `SetMemoryCardEmulation(true)` só arma IRQ após `interrupt_installed`.
12. **`#15`/`#6`/`#5`/`#14`/`#10` — CÓDIGO (build; semântica = bancada):** `ActiveMode()` nível HIGH antes do enable; leitura **não** limpa FLAG (nem setor 0); setor ≥1024 confirma `FF FF` e aborta (`kError`); `FastRead` satura em 1024 sem wrap; `Commit()` guarda `sector<1024` (local renomeado `offset_bytes`).
13. **`#11` — CÓDIGO (host não cobre `sio_memory_card.cc`; bancada obrigatória):** `game_id_generation` monotônico na publicação; consumo em `Task_Write` por geração (copia → confere geração → limpa flag); `GoIdle` publica apenas completo ou completo-sem-NUL (`chars==declared-1` imprimível), descartando parcial — sem quebrar loaders que omitam NUL ou variem `length`.
14. **`#58` XSS — PROVADO PARCIAL (host `test_43` + grep):** `footer.html` sem `innerHTML` com dados (só a palavra em comentário): tabela/banner/filtros/badge/botão SD/alertas por `textContent`/`createElement`; `deleteEmptyFolder` por `decodeURIComponent` dos dois args percent-encoded; `.html` do SD como `application/octet-stream` + `Content-Disposition: attachment`; `X-Content-Type-Options: nosniff` em listagem/download/índice/logs. Execução no navegador = checklist de bancada.
15. **`#36`/`#37`/`#55a` — CÓDIGO (build; host cobre `recv_exact` feliz):** `recv_exact()` (loop + teto de timeouts) nos 8 handlers de formulário + fallback do fs/delete; OTA aborta após 30 timeouts consecutivos (408) e recusa imagem com `project_name != "openmc"` antes de `esp_ota_set_boot_partition`.
16. **`#56`/`#57`/`#59`/`#60`/`#61`/`#67` — PROVADO PARCIAL (host `test_42`/`test_44`):** `keep_password=1` + checkbox na UI + `config_password_set` no status (sem enviar senha; sem pré-preencher senha padrão no JS); `config.txt.imported` protegido em download/listagens/`IsFsPathAllowed` (rename/delete/put)/delete legado; rota `GET /mount/*` **removida** (só POST); `json_escape_string` em channels/fs-list/sugestão do upload/status (`folder`, chip, versão)/responses de create/place/channel/create_game/duplicate; `IsValidFolderName` em `/api/channels`; check morto duplicado do download removido.
17. **`titles_version` — CÓDIGO (build; host `test_26`):** CRC32 por conteúdo com cache `(size,mtime)` (recalcula só quando o stat muda), tabela CRC e chunk em heap de 1 KB (nunca a stack do httpd, nunca arquivo inteiro a cada status).
18. **`#69` — CÓDIGO (build):** zero `ESP_ERROR_CHECK` executável em `src/wifi/client.cc`/`access_point.cc` (só menções em comentário): log + retorno `false`/limpeza; `access_point::Init()` agora retorna `bool`. Falha de rede não aborta nem reinicia.
19. **`#43`/`#51` (textos) — CÓDIGO:** UI diz NVS (não mais `/sdcard/config.txt`); FAQ/tag/contagem tratam >128 KB como apenas armazenamento (`ps2_count` agora conta >128 KiB de verdade).
20. **Versão/build/testes — PROVADO:** `PROJECT_VER "1.5.4-beta1"` (`project(... VERSION 1.5.4)` numérico) + fallback `"1.5.4-beta1"` em `file_server.cc` (string conferida no `.bin`). Ver §2 abaixo.

#### 2. Arquivos/símbolos alterados e resultados reais

- `src/storage/storage.cc` (`WriteFile`, `FlushPending`, `LoadCardImpl`, `FillWithSafeTemplate`, `AnySectorDirty`, pendência/retry, consumo por geração em `Task_Write`, `NormalizeGameID`, `CreateGameCardForID`, `SwitchToGameID`, `UnloadCard`, fsync nos INIs/`CreateBlankFormattedCard`), `src/storage/sdcard.cc` (`max_files=8`, `data4..7`), `src/storage/storage.h` (`ApplyPendingGameID` público).
- `src/playstation/sio_memory_card.cc/.h` (`Commit` guarda+`commit_generation`, `GoIdle`/`TickGameIDCommand`+`game_id_generation`, `TickReadCommand` FF FF/kError + FLAG, `FastRead` saturado), `src/playstation/sio.cc/.h` (`desired_memory_card_enabled`, `core1_online`, arming), `src/playstation/spi.cc/.h` (`ActiveMode`, `interrupt_installed`, cauda respeitando desired), `src/baremetal_core1/bare_metal_app_cpu.c` (stack 2048 + NULL), `src/main.cc` (ordem de arming + checagem de `start_app_cpu`).
- `src/web/file_server.cc` (`recv_exact`, headers de segurança, `.html` attachment, `is_protected_config_file`+.imported, rename/delete sob lock, JSON escapado, channels validado, status com `sio_online`/`config_password_set`/CRC cacheado/ps2 real, config `keep_password`, OTA 408+`project_name`, sem GET `/mount/*`), `web_assets/footer.html` (XSS, textos NVS/PS2, checkbox keep), `src/wifi/client.cc`, `src/wifi/access_point.cc/.h` (sem `ESP_ERROR_CHECK`).
- Testes: `tests/host/test_main.cc` (`test_30`–`test_34`), `tests/host/test_web.cc` (`test_42`–`test_44`), `tests/host/common_stubs.cc` + `tests/host/stubs/esp_http_server.h` (gerações, `sio_online`/`desired`, headers do mock, `HTTPD_408_REQ_TIMEOUT` — nome real do IDF 4.4, não `..._REQUEST_TIMEOUT`).
- Resultados reais (2026-12-14, esta sessão): `bash tests/host/run.sh` → **exit 0** (test_main+test_ram+test_web, ASan/UBSan, incl. casos novos); `python3 tools/test_migrate_sd.py` → **20/20**; `python3 tools/make_parent_db.py --check` → **475 pares OK**. PlatformIO em cópia limpa `/tmp/opencode/owmc-build` (sem `tinsel/`/`arquivos-antigos/`), rebuild limpo: **0 warnings**, `RAM 179080 B`, Flash `1091681 B`, `firmware.bin` **1097456 B ≤ 1.966.080 B** (margem 868624 B). Artefato de teste (fora de `releases/`): `build_beta/openmc_1.5.4-beta1.bin`. Nota: +2048 B de `written_version` (BSS) +1024 B de tabela CRC explicam o delta vs. ~176 KB da 1.5.3; o `heap_min` (~45 KB) deve ser confirmado em bancada via `/api/status`.

#### 3. Pendências / checklist de bancada (NADA disto foi validado em hardware)

1. PS1 real: boot frio com SD, menu de cartões, salvar em jogo da matriz (sem citar títulos aqui), troca a quente/web, desmontar/montar, GameID multi-disco via ODE/loader disponível, loaders que omitam NUL ou variem `length` no GameID (confirmar que só IDs completos são publicados e nenhum parcial monta cartão errado).
2. Queda de energia/remoção de SD **durante** flush com save pendente: reler o cartão e conferir setor 0/diretório íntegros; repetir save→desligar na hora→religar.
3. SD removível/falho durante load e durante `WriteFile`: slot nunca serve RAM rasgada; LED de sujo apaga após retry bem-sucedido; `FlushPending` nunca trava em loop de erro (bug do `tinsel/`).
4. Web UI no navegador: título com markup no `titles.db` não executa; nome de pasta com apóstrofo/aspas não quebra "Excluir"; `.html` plantado baixa como anexo; config sem tocar a senha mantém a senha customizada (sem voltar à padrão); `/api/status` traz `sio_online:true`, `config_password_set`, `titles_version` muda ao trocar o arquivo; OTA de imagem de outro projeto é recusado (400) e OTA válida completa com reboot.
5. Wi-Fi: AP/STA com NVS corrompida/falha de init não reinicia o aparelho e o memory card continua; `GET /mount/*` retorna 404 (só POST monta).
6. Analisador lógico/timing SIO (D1): **não alterado** — nenhuma constante de ACK/clock foi tocada; se o sintoma de reconhecimento voltar, medir ACK/DATA antes de qualquer ajuste.
7. Conferir `heap_min` no `/api/status` após a matriz (esperado ≈42–45 KB) e o boot time online no log serial.

### [2026-12-14] — Auditoria Pente Fino + Revisão de `tinsel/` (Antigravity / Gemini)

- **Autor:** Antigravity / Gemini
- **Base verificada:** `/home/devaonet/Área de Trabalho/Projects/OpenWirelessMC-master` está **100% sincronizado** com `Schickacka/OpenWirelessMC` (`HEAD 2063dd6c`, release `v1.5.3`) — **128/128 blobs idênticos**, sem arquivos faltando ou modificados.
- **Estado:** Somente auditoria + criação de governança (`AGENTS.md` e este log). **Nenhum código-fonte do firmware foi modificado ainda.**

#### 1. Avaliação de `AUDITORIA-TECNICA-2026-12-07.md` e `tinsel/README-TINSEL.md`
- A auditoria `AUDITORIA-TECNICA-2026-12-07.md` (99 itens) está correta e respeitou D1–D13, **porém** a implementação experimental em `tinsel/` (`07/12/2026`) tem **erros graves** e **NÃO pode ser mesclada diretamente**:
  1. **`tinsel/src/storage/storage.cc` (`FlushPending()` ~1075-1091 — BUG CATASTRÓFICO):** Omitiu `sio::memory_card::committed_to_storage = true;` antes de chamar `WriteFile()`. Como o Core 1 coloca `committed_to_storage = false` em toda escrita, após `WriteFile() == 0` a expressão `bool any_pending = (sio::memory_card::committed_to_storage == false);` avalia sempre como `true`! O código seta `committed_to_storage = false` e retorna `false` eternamente — `Task_Write` entra em loop infinito de erro e o LED fica preso em erro/dirty!
     *Forma correta:* (a) limpar um snapshot ou salvar `dirty_seen = false`, ou setar `committed_to_storage = true` **imediatamente antes** de ler os `sector_version[s]` em `WriteFile()` (ou usar contador monotônico de commits em `sio_memory_card.cc`), conferindo ao fim apenas se nenhum setor ficou com `sector_version[i] != saved_version[i]` e nenhuma escrita nova ocorreu depois do snapshot.
  2. **`tinsel/src/storage/storage.cc` (`LoadCardImpl` ~825-835):** Quando `fread` termina curto (`got != kCardSizeBytes`), a função já escreveu metade do arquivo novo por cima de `memory_card_ram` e, mesmo assim, chama `SetMemoryCardEmulation(true)` expondo RAM parcialmente corrompida ao PS1!
     *Forma correta:* ler primeiro para buffer temporário/staging (ou manter um buffer de verificação; se ler direto para `memory_card_ram`, em short read NÃO deixar imagem meio carregada montada como válida — marcar descarregado/inválido ou carregar antes de desmontar caso haja buffer; se ler direto sem 128 KB extras na heap, ao falhar **zerar/invalidar `loaded_file_path`**, manter emulação desabilitada ou recarregar o cartão anterior/BootCard para nunca servir 128 KB metade-velho-metade-novo!).
  3. **`tinsel/src/web/file_server.cc` (`api_status_handler` — Risco de stack/bloqueio):** Ler `titles.db` inteiro e calcular CRC32 bit-a-bit dentro do handler HTTP (`httpd` stack 10 KB) bloqueia respostas web no 1º hit e o cache key `(size, mtime)` ainda depende da granularidade de 2 s do FAT. Em vez disso, calcular/cachear `titles_version` apenas quando `titles.db` muda de fato (ou na criação/upload de `titles.db`), ou fora da stack crítica.
  4. **`tinsel/src/storage/storage.cc` (`WriteFile` ~947):** `malloc(2048) + calloc(1024)` a cada flush periódico adiciona pressão de fragmentação de heap no ESP32; um bitmap `uint32_t written_bits[32]` (`128 bytes`) + apenas `written_version` ou atualização direta por setor estável após `fflush+fsync` evita alocação dinâmica repetida. *(Obs.: na verdade, se só atualizamos `saved_version[s]` depois de `fflush+fsync` com um array pequeno de índices/versões ou static/member em DRAM/heap única — medir link RAM antes!)*
  5. **`tinsel/src/playstation/sio_memory_card.cc` (`GoIdle`):** A condição `chars_received >= game_id_length` descarta GameID válido se o host enviar NUL antes ou `length` incluir/excluir NUL de forma ligeiramente diferente; validar `len >= 4` / formato padrão antes de descartar, evitando regressão com versões diferentes de ODEs/loaders.

#### 2. Itens do Pente Fino Gemini que Faltaram ou Precisam Entrar na `1.5.4-beta1`
Além dos itens válidos da auditoria (`#3`, `#5`, `#6`, `#10`, `#11`, `#14`, `#15`, `#26`, `#27` corrigido, `#28`, `#29` sem bug, `#30` corrigido, `#31`, `#32`, `#36`, `#37`, `#38`, `#42`, `#43`, `#48`, `#51`, `#55a`, `#56`, `#57`, `#59`, `#60`, `#61`, `#67`):
1. **`#58` XSS na UI Web (`web_assets/footer.html` e `src/web/file_server.cc`) — NÃO estava no `tinsel/`:**
   - `web_assets/footer.html:443,449,460` usa `innerHTML` diretamente com `info.title`, `info.region` e `fullPath` vindos de `titles.db`/SD. Trocar para `textContent` / criação segura de elementos DOM (`createElement` + `appendChild`).
   - `src/web/file_server.cc:406-411`: `onclick="deleteEmptyFolder('...', '...')"` injeta `send_html_escaped(req, entry->d_name)` dentro de literal JS em atributo HTML (`&#39;` é decodificado antes da execução do JS → XSS!). Usar `data-name` / `decodeURIComponent` ou handler seguro via atributos `data-*` sem interpolar strings arbitrárias em JS.
   - `src/web/file_server.cc:519-522`: arquivos `.html` no SD servidos com `text/html` inline. Forçar `Content-Disposition: attachment` + `X-Content-Type-Options: nosniff` (ou `text/plain` / `application/octet-stream` para uploads de usuário no SD) e adicionar header `X-Content-Type-Options: nosniff` nas respostas.
2. **`#69` Remoção de `ESP_ERROR_CHECK` no Wi-Fi (`src/wifi/client.cc:95-174` e `src/wifi/access_point.cc:56-123`) — NÃO estava no `tinsel/`:**
   - Hoje qualquer erro transitório de NVS/Wi-Fi dentro de `client.cc` ou `access_point.cc` chama `ESP_ERROR_CHECK(...)` → `abort()` → **reinicia o ESP32 no meio do jogo**, contradizendo `main.cc:167-181` ("o Memory Card continua funcionando mesmo sem rede"). Trocar por tratamento com log + retorno `false` / fallback seguro mantendo o Core 1 (SIO0) ativo!
3. **`#8` e `#9` Ordem de arming no boot + corrida `SetMemoryCardEmulation` (`src/main.cc:106-112`, `src/playstation/sio.cc:137-159`, `src/playstation/spi.cc:124-125`) — NÃO estavam no `tinsel/`:**
   - `main.cc` chama `spi::Enable()` antes de `SetupInterrupts()` e `start_app_cpu()`. Além disso, `spi.cc:125` chama `Enable()` na cauda mesmo se Core 0 acabou de chamar `SetMemoryCardEmulation(false)`, e `SetMemoryCardEmulation(true)` deve limpar `GPIO_STATUS1_W1TC_REG` corretamente (ok em `146`, mas precisa coordenar `desired_enabled` entre Core 0 e Core 1 com `__sync_synchronize()` e verificar retorno de `start_app_cpu()` — `#24`).
4. **Corrigir `LoadCardImpl` e `FlushPending()` com segurança absoluta (sem os bugs do `tinsel/`).**
5. **Não mexer em D1/D2/D3/D8/D9:** nunca alterar timing SIO/ACK (`84`/`20`), nunca mudar push-pull/Hi-Z, nunca alterar `2500 ms` hot-swap, nunca tocar `sdkconfig.esp32dev`.

#### 3. Itens Aprovados para Execução (`1.5.4-beta1` — `PENDENTE EXECUÇÃO`)
1. Integridade de saves & storage (`#26`, `#27` com recuperação segura sem servir RAM parcial, `#28`, `#29` sem alocação recorrente perigosa, `#30` corrigido sem bug `any_pending`, `#31`, `#32`, `#38`, `#42`, `#48`).
2. Segurança SIO/Protocolo & Boot (`#3`, `#5`, `#6`, `#8`, `#9`, `#10`, `#11` mantendo compatibilidade `0x21`, `#14`, `#15`, `#24`).
3. Web / XSS / Config / OTA / Wi-Fi (`#36`, `#37`, `#43`, `#51`, `#55a`, `#56`, `#57`, `#58` completo, `#59`, `#60`, `#61`, `#67`, `#69` remover `ESP_ERROR_CHECK` no Wi-Fi).
4. Bump para `1.5.4-beta1` (`CMakeLists.txt` + fallback em `file_server.cc`), testes host (`tests/host/run.sh`, `test_migrate_sd.py`, `make_parent_db.py --check`) + testes novos para `FlushPending`/`XSS`/`NormalizeGameID`, build PlatformIO em caminho sem espaços e registro completo no topo deste log.
