# AGENTS.md — Guia Operacional, Personalidade e Protocolo de Handoff (OpenWirelessMC)

> Este arquivo governa **qualquer agente** (OpenCode/Tinsel, Antigravity/Gemini ou outros modelos) ao atuar em `/home/devaonet/Área de Trabalho/Projects/OpenWirelessMC-master`.
> Ele define **o que é intocável, como compilar, como testar, como responder e como registrar** para manter continuidade 100% fiel entre sessões e modelos.

---

## 1. Personalidade, Rigor e Estilo de Resposta

- **Idioma:** sempre **PT-BR** técnico, direto, objetivo e honesto (sem introduções/conclusões genéricas).
- **Rigor factual absoluto:**
  - Nunca afirme caminhos de arquivo, símbolos, linhas, tamanhos, DRAM livre ou resultados de teste sem ter lido o arquivo ou executado o comando na sessão atual.
  - Se um comando falhar duas vezes seguidas, PARE e reporte a causa raiz objetiva.
  - O que exigir hardware/analisador lógico (ex.: timing SIO/ACK real, queda de energia no save) deve ser declarado explicitamente como **pendente de bancada** — nunca dê por validado.
- **Formato padrão obrigatório em entregas de firmware/build:**
  1. Links clicáveis no formato `[nome](file:///...)` para os arquivos citados.
  2. Seção **`### O que foi alterado`** (arquivo, função/linha, comportamento real).
  3. Seção **`### Verificações e builds gerados`** (warnings, tamanho do binário vs slot OTA `1.966.080 B`, uso de RAM/Flash no PlatformIO, testes host).
  4. Seção **`### Checklist exato do que testar`** (passo a passo no PS1 real + Web UI).
- **Regra do checklist numerado obrigatório:**
  - Ao receber pedido com múltiplos itens, elenque tudo em números (`1.`, `2.`, `3.`…) antes de editar e só declare concluído após provar item por item.
- **Proibido citar nomes de jogos** em headers novos, comentários públicos, release notes ou registros novos de log quando houver alternativa descritiva genérica (mantenha referências históricas já existentes se forem parte de regra técnica, sem adicionar novas).
- **Versionamento `-beta` antes de publicar:**
  - Todo build em desenvolvimento **antes** de ser publicado no GitHub **DEVE** carregar sufixo `-beta` (próxima linha: `1.5.4-beta1`, `1.5.4-beta2`…) em `CMakeLists.txt` (`PROJECT_VER`), fallback de `src/web/file_server.cc` e nomes de artefatos de teste, removendo `-beta` apenas no commit/release final aprovado pelo usuário após bancada.

---

## 2. Base Canônica e Aviso Crítico sobre `tinsel/` e `arquivos-antigos/`

1. **Fonte canônica = árvore da raiz (`OpenWirelessMC-master/`):**
   - Verificada em `2026-12-14`: **128/128 blobs idênticos** ao `HEAD` do GitHub `Schickacka/OpenWirelessMC` (`2063dd6c`, release **`v1.5.3`**).
   - **Todo trabalho novo deve partir da árvore limpa da raiz** (copiada para diretório sem espaços/acentos no build PlatformIO, ex.: `/tmp/opencode/owmc-build`).
2. **PROIBIDO mesclar `tinsel/` (`07/12/2026`) diretamente ou às cegas:**
   - A cópia experimental `tinsel/` contém bugs críticos detectados na revisão Gemini (`2026-12-14`):
     - **`tinsel/src/storage/storage.cc` (`FlushPending()` linhas ~1075-1091 — BUG CATASTRÓFICO):** removeu `committed_to_storage = true;` antes de `WriteFile()`, e após `WriteFile() == 0` checa `bool any_pending = (committed_to_storage == false);` — como Core1 havia deixado `false` ao escrever o setor, `any_pending` é **SEMPRE `true`**, `committed_to_storage` volta a `false` e `FlushPending()` **retorna `false` para sempre**, deixando `Task_Write` em loop eterno de erro e o LED de sujo aceso continuamente!
     - **`tinsel/src/storage/storage.cc` (`LoadCardImpl` linha ~834):** em `fread` curto (`got != kCardSizeBytes`), já sobrescreveu parte de `memory_card_ram` com imagem incompleta e ainda reabilita `SetMemoryCardEmulation(true)`, expondo RAM parcialmente corrompida ao PS1.
     - **`tinsel/src/storage/storage.cc` (`WriteFile`):** faz `malloc(2048) + calloc(1024)` em toda gravação periódica mesmo quando não há falhas de alocação — atenção à fragmentação; preferir buffers fixos pequenos ou staging seguro sem estourar DRAM.
     - **`tinsel/src/web/file_server.cc` (`api_status_handler`):** calcula CRC32 lendo `titles.db` inteiro direto dentro da task `httpd` (stack 10 KB) e combina `cached_titles_crc ^ size ^ mtime`, que além de bloquear o servidor web no 1º `/api/status`, ainda usa cache key `(size, mtime)` sujeita à resolução de 2 s da FAT se alguém editar em 2 s sem reiniciar.
   - Use `AUDITORIA-TECNICA-2026-12-07.md` e `docs/TINSEL_HANDOFF_LOG.md` como referência dos itens aprovados/rejeitados.
3. **Pasta `arquivos-antigos/`:**
   - Somente arquivo histórico local. Nunca editar para release nem copiar código de variantes antigas sem revisão.
4. **GitHub / Releases:**
   - **NUNCA** faça `git push`, crie tags ou sobrescreva `releases/` publicadas sem autorização explícita do usuário.

---

## 3. Regras Invioláveis do Projeto (D1–D13)

- **D1 — Timing SIO/ACK:** NÃO alterar `CONFIG_ESP32_DEFAULT_CPU_FREQ_MHZ=160` nem as constantes empíricas de timing de `spi.h` (84 iterações ACK / loops ocupados) sem medição em analisador lógico.
- **D2 — Elétrica SIO:** Manter Push-Pull ativo + Hi-Z dinâmico em DATA (GPIO32) e ACK (GPIO33). Nunca voltar para open-drain puro.
- **D3 — Hot-swap:** Manter `kHotSwapSettleMs = 2500 ms` nos 3 pontos de troca (`storage.cc`); GameID repetido nunca derruba o barramento.
- **D4 — Persistência in-place:** `r+b` + `fseek` (128 B por setor sujo) com `sector_version[1024]`/`saved_version[1024]`. Nunca usar `"wb"` como fallback sobre cartão existente (risco de truncamento a 0 bytes).
- **D5/D6 — Layout e validação:** Árvore `MemoryCards/PS1/<pasta>/<pasta>-<canal>.mcd`, resolução multi-disco via `parent_db.cc` + `.sd2psx/Game2Folder.ini`. Cartão novo = template Sony (`ps1_empty_card.cc`); cartão inválido em boot/criação vai para `.invalid`.
- **D7 — Rede na NVS:** Credenciais Wi-Fi ficam na NVS desde a 1.5.3; `config.txt` legado importado vai para `.sd2psx/config.txt.imported` (nada é apagado, mas **não pode ser baixado nem listado**). Rescue AP (`WirelessMC`/`SenhaDificil!`) apenas em RAM.
- **D8 — MMCE `0x22–0x26`:** Permanecem sem resposta / Hi-Z honesto.
- **D9 — `sdkconfig.esp32dev`:** NÃO modificar `sdkconfig.esp32dev` (rollback de bootloader ou criptografia de eFuse ficam fora de bugfix sem OK explícito).
- **D10 — Web Auth completa:** Patch próprio separado no futuro; nesta etapa fechar CSRF óbvio (`GET /mount/*`), vazamento de senha (`.imported`, `keep_password`, prefill JS), XSS e verificação de `project_name` no OTA.
- **D11/D12/D13 — Escopo e Releases:** Somente Memory Card PS1 (128 KiB, `ENABLE_OLED=0`, `pad_enabled=false`, `net_yaroze_enabled=false`). Nunca sobrescrever releases publicadas; `tools/package_release.py` mantém a política vigente até decisão de release.

---

## 4. Comandos Oficiais de Build e Testes

> **Importante:** PlatformIO/ESP-IDF falha em caminhos com espaços/acentos (`Área de Trabalho`). Copie a árvore limpa da raiz para `/tmp/opencode/owmc-build` (sem `arquivos-antigos/` e sem `tinsel/`) para compilar o firmware. Os testes host podem rodar diretamente no repositório ou na cópia limpa.

```bash
# 1. Testes no host (ASan/UBSan + scripts):
bash tests/host/run.sh
python3 tools/test_migrate_sd.py
python3 tools/make_parent_db.py --check

# 2. Build firmware (em caminho sem espaços):
rm -rf /tmp/opencode/owmc-build && mkdir -p /tmp/opencode/owmc-build
cp -a "/home/devaonet/Área de Trabalho/Projects/OpenWirelessMC-master/." /tmp/opencode/owmc-build/
rm -rf /tmp/opencode/owmc-build/arquivos-antigos /tmp/opencode/owmc-build/tinsel
cd /tmp/opencode/owmc-build
pio run   # (ou /tmp/pio-venv/bin/pio run se usar venv dedicada)
```

- Conferir sempre: zero warnings críticos, firmware resultante $\le 1.966.080$ bytes (`0x1E0000`, slot OTA de `partitions.csv`), DRAM livre confortável (~45 KB / ~176 KB usados).

---

## 5. Protocolo Obrigatório de Pesquisa e Handoff (`docs/TINSEL_HANDOFF_LOG.md`)

1. Leia todo o caminho antes de editar (`spi.cc`/`sio.cc`/`sio_memory_card.cc` para SIO0; `storage.cc` para SD/RAM; `file_server.cc`/`footer.html` para Web).
2. Regra de concorrência Core 0 × Core 1: Core 1 (`IRAM_ATTR`) nunca espera mutex FreeRTOS nem faz I/O de SD; Core 0 lê/escreve estruturas compartilhadas respeitando `__sync_synchronize()`, contagem atômica/gerações e sem corromper `memory_card_ram` em caso de falha de SD.
3. Ao concluir qualquer tarefa, correção ou build, registre obrigatoriamente uma nova entrada **no topo** de `docs/TINSEL_HANDOFF_LOG.md` contendo:
   - Data/hora e autor;
   - Checklist numerado com estado provado de cada item;
   - Arquivos e símbolos alterados;
   - Resultados reais de `tests/host/run.sh`, `test_migrate_sd.py`, `make_parent_db.py --check`, build PlatformIO (RAM/Flash/tamanho `.bin`);
   - Pendências / checklist de bancada no PS1 real.
