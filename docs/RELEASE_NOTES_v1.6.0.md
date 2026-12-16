# Release Notes — OpenWirelessMC v1.6.0

**Data:** 15 de dezembro de 2026
**Autor:** Schickacka
**Versão anterior desta linha:** v1.5.3
**Tipo:** release estável (linha 1.6)

---

## 1. Resumo

A **v1.6.0** fecha a linha iniciada na 1.5.3 com três frentes: (a) atualização do
banco de títulos **pela própria interface web**, com validação e substituição
atômica, sem remover o cartão SD; (b) fim dos nomes de exibição fixos no firmware
e no HTML — tudo passa a vir do `titles.db`; e (c) `titles_version` calculado em
tempo constante (**O(1)**), o que elimina a lentidão do primeiro acesso ao HTML e
ao `/api/status` depois do boot e devolve aproximadamente **1 KB de DRAM**.

O firmware continua sendo um emulador de Memory Card sem fio para PS1 baseado em
ESP32, com foco exclusivo em cartões de 128 KiB, persistência in-place por setor e
SIO baremetal no Core 1. **Nenhuma regra de timing do SIO (D1), da topologia
elétrica (D2), do hot-swap (D3), da persistência in-place (D4) ou do layout de
cartões (D5/D6) foi alterada nesta versão.**

---

## 2. Novidades

### 2.1. Upload de `titles.db` pela Web UI (sem tirar o cartão SD)

- Novo fluxo em **Sistema → Atualizações → Banco de Títulos**: selecione o
  arquivo `.db` e clique em **Enviar titles.db**.
- O firmware grava o arquivo primeiro em uma área de staging
  (`/sdcard/titles.db.tmp`), valida o conteúdo e só então substitui o banco em
  uso (backup + `rename`), removendo o staging ao final.
- Validação aplicada antes da troca:
  - tamanho entre **1 KiB e 2 MiB**;
  - nenhum byte nulo (`0x00`) no conteúdo;
  - ao menos uma linha no formato `CHAVE=VALOR`.
- Falha de validação → **HTTP 400**, arquivo recebido descartado e **banco atual
  preservado** (nenhuma escrita parcial no arquivo em uso).
- Após sucesso, o firmware invalida a versão do catálogo e a interface recarrega
  `GAME_DB` e a tabela de nomes automaticamente.
- Proteções mantidas: `config.txt` e `config.txt.imported` seguem bloqueados em
  upload/rename/delete/listagem/download (403), `titles.db` fora da raiz
  (ex.: `MemoryCards/PS1/titles.db`) continua recusado (403) e renomear/apagar o
  `titles.db` da raiz não é permitido.

### 2.2. Nomes de exibição somente no banco

- `web_assets/footer.html` não contém mais nenhum nome de exibição fixo.
- O cartão de boot resolve pela chave `BOOT` do `titles.db` e a identificação do
  adaptador pela chave `PICO-00001`; se o banco não estiver presente, a interface
  mostra apenas a própria chave.
- O cartão de boot continua sendo criado pelo firmware
  (`MemoryCards/PS1/BOOT/BootCard-1.mcd`); o que mudou é apenas a origem do nome
  exibido.

### 2.3. `titles_version` em O(1)

- `/api/status` deixou de calcular CRC32 lendo o `titles.db` inteiro. A versão
  agora é `stat(size, mtime) ^ (geração_de_upload * 2654435761)`, com fallback
  `1` quando o resultado é zero.
- Efeitos medidos no build:
  - **RAM:** 178.048 B na 1.6.0. A remoção do CRC (comparação beta4 → beta5 no
    mesmo workspace) levou de 179.080 B para 178.048 B → **−1.032 B de DRAM**,
    valor mantido nesta release;
  - **Flash:** 1.098.757 B (beta5: 1.099.061 B) → **−304 B**;
  - primeiro acesso ao HTML e ao `/api/status` após o boot não bloqueia mais o
    servidor web durante a varredura do banco.

### 2.4. Banco de títulos ampliado

- `sdcard_assets/titles.db` agora tem **24.411 entradas** (24.412 linhas, uma
  delas o cabeçalho), ordenadas, sem duplicatas e sem linhas malformadas.
- Cobertura completa dos seriais da base Redump de PlayStation 1 (**11.071** de
  11.071) e das chaves de projeto usadas pela interface.
- `tools/audit_titles_db.py` passou a aceitar a chave `BOOT` e exige
  `SLES-02080`, `PICO-00001` e `BOOT` na checagem de integridade.

### 2.5. Aba Sistema reorganizada

- Firmware (Web OTA) e banco de títulos ficam no **mesmo card “Atualizações”**,
  separados por uma divisória, com textos curtos.
- A aba fica com 6 cards e a segunda linha fecha em 3 colunas
  (Rede | Atualizações | Logs), sem buraco no grid.
- Nenhum ID de input/botão foi alterado; toda a lógica JS de upload, validação,
  `keep_password` e renderização por `textContent`/`createElement` (sem XSS) é a
  mesma.

---

## 3. Correções e estabilidade

- **Primeiro acesso após o boot:** o `/api/status` não lê mais o banco de
  títulos inteiro, então a primeira carga da interface não trava o servidor HTTP.
- **Upload inválido de catálogo:** erro 400 devolve o fluxo sem deixar
  `.tmp`/`.bak` na raiz e sem alterar o banco em uso nem o `titles_version`
  reportado.
- **Substituição de mesmo tamanho:** mesmo quando o FAT mantém tamanho e data de
  modificação, o contador de geração garante que o navegador perceba a troca e
  recarregue os nomes.
- **Erros de ajuste de versão do app descriptor:** `version` em `/api/status`
  continua vindo do descritor da aplicação, agora `1.6.0`.

Nenhuma alteração de timing SIO/ACK, topologia elétrica, hot-swap, layout de SD
ou `sdkconfig.esp32dev` foi feita nesta release.

---

## 4. Compatibilidade e atualização

### 4.1. De v1.5.3 para v1.6.0 (recomendado: Web OTA)

1. Baixe `firmware_v1.6.0.bin` (ou use `build_beta/openmc_1.6.0.bin`).
2. Acesse `http://wirelessmc.local/` → aba **Sistema** → card **Atualizações** →
   seção **Firmware** → selecione o `.bin` → **Instalar Firmware (.bin)**.
3. O aparelho valida o cabeçalho da imagem, grava e reinicia sozinho. A
   configuração de rede (NVS) e os cartões no SD são preservados.
4. Depois do boot, envie o `titles.db` novo pelo card **Atualizações** → seção
   **Banco de Títulos** (ou copie para a raiz do SD com o aparelho desligado).

### 4.2. Gravação serial completa

```cmd
cd releases\v1.6.0_package
flash_windows.bat
```

Ou manualmente:

```bash
python -m esptool --chip esp32 --port COMx --baud 921600 --before default_reset --after hard_reset write_flash -z --flash_mode dio --flash_freq 40m --flash_size 4MB 0x1000 bootloader.bin 0x8000 partitions.bin 0xd000 ota_data_initial.bin 0x10000 firmware_v1.6.0.bin
```

### 4.3. Cartão SD

- Layout inalterado em relação à 1.5.x:
  `MemoryCards/PS1/<pasta>/<pasta>-<canal>.mcd`, com `BOOT/` criado pelo firmware.
- Rede continua na NVS (não há `config.txt` na raiz); um `config.txt` legado é
  importado uma única vez e movido para `.sd2psx/config.txt.imported`.
- Vindo da v1.4 (layout antigo): use `tools/migrate_sd.py` (dry-run, `--apply
  --yes`, `--verify`), inclusive por Wi-Fi com `--root http://<ip>`.

---

## 5. Artefatos e hashes SHA-256

| Arquivo | Tamanho | SHA-256 |
| :--- | ---: | :--- |
| `releases/firmware_v1.6.0.bin` | 1.104.528 B | `5819c50ab152b31c069b180a63f73a36c84199d753f597be31bafa5a7b2a3b8d` |
| `releases/v1.6.0_package/firmware_v1.6.0.bin` | 1.104.528 B | `5819c50ab152b31c069b180a63f73a36c84199d753f597be31bafa5a7b2a3b8d` |
| `releases/v1.6.0_package/bootloader.bin` | 24.320 B | `32c964c09946499af7951d827355c5aca3e3f5eed702102a234979692ccd2cdb` |
| `releases/v1.6.0_package/partitions.bin` | 3.072 B | `dbbebb5ee220599f4b12fb5c43c01c38b59b2720b5df0d14f7d1b857f6524c92` |
| `releases/v1.6.0_package/ota_data_initial.bin` | 8.192 B | `7d2c7ac4888bfd75cd5f56e8d61f69595121183afc81556c876732fd3782c62f` |
| `releases/v1.6.0_package/sdcard_assets.zip` | 324.657 B | `d6d0297013553cbef30d86c8ec84ee56db9dab81c75094a04f9d1df4b06937f4` |
| `releases/OpenWirelessMC_v1.6.0_Complete_Package.zip` | 916.003 B | `851b253d20a083e2588345ef739cc02d03ba712e6531f47c0e5e94ad57f24c6c` |
| `releases/SHA256SUMS-v1.6.0.txt` | 395 B | `6c63650fdfa670260d6d95757720b53293bfc855d3f65afc54e3080fab4dc0e1` |
| `sdcard_assets/titles.db` | 1.077.344 B | `00ca7cb029e1ef45fd216fe41da7cd43bf20167c1b27b78ce74ba91789c02b1e` |
| `sdcard_assets/default.mc` | 131.072 B | `044c6dccc795929e969f2b3cf91a58e23b6fa4eaa7ee641baf645b2d078563fb` |

- `firmware_v1.6.0.bin` = 1.104.528 B, dentro do slot OTA de 1.966.080 B
  (margem de 861.552 B).
- O `titles.db` distribuído em `sdcard_assets.zip` é byte a byte o mesmo do
  repositório (mesmo SHA-256 acima) e contém 24.411 entradas.
- `firmware_v1.6.0.bin` é idêntico ao artefato de teste
  `build_beta/openmc_1.6.0.bin`.

---

## 6. Verificações executadas antes da publicação

- `bash tests/host/run.sh` → exit 0 (suíte completa com ASan/UBSan, incluindo os
  testes de upload e de `titles_version`).
- `python3 tools/test_migrate_sd.py` → 20/20.
- `python3 tools/make_parent_db.py --check` → 475 pares OK.
- `python3 tools/audit_titles_db.py --check --require-full-catalog` → exit 0
  (24.411 entradas, 0 malformadas, 0 duplicadas, ordenação estrita, cobertura
  Redump completa).
- Build limpo em cópia sem `tinsel/`/`arquivos-antigos/` com PlatformIO:
  **0 warnings**, RAM 178.048 B, Flash 1.098.757 B.

Itens **não** validados nesta release (dependem de bancada com PS1 real):
timing fino de SIO/ACK sob osciloscópio/analisador lógico, queda de energia
durante flush de setor, comportamento de troca a quente com jogos específicos e
durabilidade do cartão SD em ciclos prolongados.

---

## 7. Limitações conhecidas

- Sem autenticação na interface web: use o aparelho apenas em rede confiável.
- Sem configuração salva, o aparelho sobe em modo AP
  (`SSID: WirelessMC` / `Senha: SenhaDificil!`) — troque a senha.
- Falha de conexão no modo cliente após 5 tentativas ativa o AP de recuperação em
  RAM, sem apagar a configuração da NVS.
- O cartão em uso no console não pode ser apagado, sobrescrito ou renomeado pela
  interface; desmonte antes.
- Escopo do firmware: Memory Card PS1 de 128 KiB (`ENABLE_OLED=0`,
  `pad_enabled=false`, `net_yaroze_enabled=false`).
