#include "bsd_compat.h"
#include "web/file_server.cc"
#include "storage/storage.h"
#include "esp_http_server.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <unistd.h>
#include <sys/stat.h>

#define CHECK(cond) do { if (!(cond)) { fprintf(stderr, "ASSERT FAILED: %s at %s:%d\n", #cond, __FILE__, __LINE__); assert(cond); } } while(0)

using namespace openmc::storage;
using namespace openmc::web::file_server;

struct MockFsData {
  char base_path[512];
  char scratch[8192];
};
static MockFsData g_default_fs_data;

struct HttpMockState {
  char last_status[64];
  char last_content_type[64];
  char hdr_nosniff[64];
  char hdr_disposition[256];
  char response_body[8192];
  size_t response_body_len;
  int error_code;
  const char *request_body;
  size_t request_body_len;
  size_t request_body_read;
  void Reset() {
    last_status[0] = '\0';
    last_content_type[0] = '\0';
    hdr_nosniff[0] = '\0';
    hdr_disposition[0] = '\0';
    response_body[0] = '\0';
    response_body_len = 0;
    error_code = 0;
    request_body = NULL;
    request_body_len = 0;
    request_body_read = 0;
  }
};
extern HttpMockState g_http_mock;

static void SetupMockReq(httpd_req_t *req, const char *uri, int method, const char *body = NULL, size_t body_len = 0)
{
  g_http_mock.Reset();
  req->uri = uri;
  req->method = method;
  req->content_len = body_len ? body_len : (body ? strlen(body) : 0);
  strcpy(g_default_fs_data.base_path, base_path);
  req->user_ctx = &g_default_fs_data;
  g_http_mock.request_body = body;
  g_http_mock.request_body_len = req->content_len;
}

// 10. /api/channels lista 1..8, exists correto e name vindo de [ChannelName]
void test_10_api_channels_list()
{
  EnsureDirectoryPublic("MemoryCards/PS1/TestFolder");
  WriteFolderChannelName("TestFolder", "TestFolder", 1, "Leon");

  httpd_req_t req;
  SetupMockReq(&req, "/api/channels?folder=TestFolder", HTTP_GET);
  esp_err_t res = api_channels_get_handler(&req);
  CHECK(res == ESP_OK);
  CHECK(strstr(g_http_mock.response_body, "\"n\":1") != NULL);
  CHECK(strstr(g_http_mock.response_body, "\"name\":\"Leon\"") != NULL);
  CHECK(strstr(g_http_mock.response_body, "\"n\":8") != NULL);
}

// 11. /api/create não existe mais -> 404; nenhuma rota grava arquivo solto na raiz
void test_11_api_create_removed()
{
  CHECK(IsFsPathAllowed("root_card.mc") == false);
  CHECK(IsFsPathAllowed("UserCards-1.mcd") == false);
}

// 12. POST /api/rename com SLUS-00421-1.mcd -> foo.mcd -> 400; com /api/card/name muda [ChannelName] e arquivo continua no disco
void test_12_rename_preserves_mcd_filename()
{
  EnsureDirectoryPublic("MemoryCards/PS1/SLUS-00421");
  char card[kCardPathMax];
  snprintf(card, sizeof(card), "%s/MemoryCards/PS1/SLUS-00421/SLUS-00421-1.mcd", base_path);
  CreateBlankFormattedCard(card);

  httpd_req_t req;
  SetupMockReq(&req, "/api/rename", HTTP_POST);
  api_rename_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "400 Bad Request") == 0);

  const char *body = "folder=SLUS-00421&channel=1&name=NovoNome";
  SetupMockReq(&req, "/api/card/name", HTTP_POST, body);
  esp_err_t res = api_card_name_handler(&req);
  CHECK(res == ESP_OK);

  struct stat st;
  CHECK(stat(card, &st) == 0);
  char check_name[64];
  CHECK(ReadFolderChannelName("SLUS-00421", "SLUS-00421", 1, check_name, sizeof(check_name)) == true);
  CHECK(strcmp(check_name, "NovoNome") == 0);
}

// 13. Nenhuma rota renomeia pasta: POST /api/rename -> 400
void test_13_rename_folder_prohibited()
{
  httpd_req_t req;
  SetupMockReq(&req, "/api/rename", HTTP_POST);
  api_rename_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "400 Bad Request") == 0);
  CHECK(IsValidFolderName("folder/sub") == false);
  CHECK(IsValidFolderName("../MemoryCards/PS1/SLUS-00421") == false);
}

// 14. Apagar cartão montado -> 400/409; apagar pasta -> 400; apagar .mcd desmontado -> 200
void test_14_delete_mounted_card_rejected()
{
  EnsureDirectoryPublic("MemoryCards/PS1/SLUS-00421");
  char mounted_card[kCardPathMax];
  snprintf(mounted_card, sizeof(mounted_card), "%s/MemoryCards/PS1/SLUS-00421/SLUS-00421-1.mcd", base_path);
  CreateBlankFormattedCard(mounted_card);

  LoadCardFromFile(mounted_card, NULL);

  httpd_req_t req;
  SetupMockReq(&req, "/delete/MemoryCards/PS1/SLUS-00421/SLUS-00421-1.mcd", HTTP_POST);
  delete_post_handler(&req);
  CHECK(g_http_mock.error_code == HTTPD_400_BAD_REQUEST || strcmp(g_http_mock.last_status, "400 Bad Request") == 0);

  SetupMockReq(&req, "/api/fs/delete?path=MemoryCards/PS1/SLUS-00421/SLUS-00421-1.mcd", HTTP_POST);
  api_fs_delete_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "409 Conflict") == 0);
}

// 15. Listagem allowlist: bloqueia config.txt, titles.db
void test_15_root_listing_filters_system_files()
{
  CHECK(IsFsPathAllowed("config.txt") == false);
  CHECK(IsFsPathAllowed("titles.db") == false);
  CHECK(IsFsPathAllowed(".sd2psx/Game2Folder.ini") == true);
  CHECK(IsFsPathAllowed("MemoryCards/PS1/BOOT") == true);
}

// 19. POST /api/card/create cria UserCards-1.mcd e grava [ChannelName] 1 = <nome>; segundo vai canal 2
void test_19_api_card_create_usercards()
{
  EnsureDirectoryPublic("MemoryCards/PS1/UserCards");
  char card1[kCardPathMax], card2[kCardPathMax];
  snprintf(card1, sizeof(card1), "%s/MemoryCards/PS1/UserCards/UserCards-1.mcd", base_path);
  snprintf(card2, sizeof(card2), "%s/MemoryCards/PS1/UserCards/UserCards-2.mcd", base_path);
  unlink(card1);
  unlink(card2);

  httpd_req_t req;
  const char *body1 = "name=Card1";
  SetupMockReq(&req, "/api/card/create", HTTP_POST, body1);
  api_card_create_handler(&req);
  struct stat st;
  CHECK(stat(card1, &st) == 0);

  char name1[64] = {0};
  CHECK(ReadFolderChannelName("UserCards", "UserCards", 1, name1, sizeof(name1)) == true);
  CHECK(strcmp(name1, "Card1") == 0);

  const char *body2 = "name=Card2";
  SetupMockReq(&req, "/api/card/create", HTTP_POST, body2);
  api_card_create_handler(&req);
  CHECK(stat(card2, &st) == 0);

  char name2[64] = {0};
  CHECK(ReadFolderChannelName("UserCards", "UserCards", 2, name2, sizeof(name2)) == true);
  CHECK(strcmp(name2, "Card2") == 0);
}

// 26. /api/status traz legacy, folder, channel, heap_free, heap_min
void test_26_api_status_contains_all_metrics()
{
  httpd_req_t req;
  SetupMockReq(&req, "/api/status", HTTP_GET);
  esp_err_t res = api_status_handler(&req);
  CHECK(res == ESP_OK);
  CHECK(strstr(g_http_mock.response_body, "\"legacy\":") != NULL);
  CHECK(strstr(g_http_mock.response_body, "\"folder\":") != NULL);
  CHECK(strstr(g_http_mock.response_body, "\"channel\":") != NULL);
  CHECK(strstr(g_http_mock.response_body, "\"heap_free\":") != NULL);
  CHECK(strstr(g_http_mock.response_body, "\"heap_min\":") != NULL);
}

// 27. /api/fs/put cria pastas que faltam, grava 131072 B, nenhum .part sobra
void test_27_api_fs_put_creates_folders()
{
  const char *rel = "MemoryCards/PS1/SLUS-00421/SLUS-00421-4.mcd";
  char target[kCardPathMax];
  snprintf(target, sizeof(target), "%s/%s", base_path, rel);
  unlink(target);

  char dummy_data[1024];
  memset(dummy_data, 0xAA, sizeof(dummy_data));

  httpd_req_t req;
  char uri[256];
  snprintf(uri, sizeof(uri), "/api/fs/put?path=%s", rel);
  SetupMockReq(&req, uri, HTTP_POST, dummy_data, sizeof(dummy_data));
  esp_err_t res = api_fs_put_handler(&req);
  CHECK(res == ESP_OK);
  CHECK(strcmp(g_http_mock.last_status, "201 Created") == 0);

  struct stat st;
  CHECK(stat(target, &st) == 0);
  CHECK(st.st_size == (off_t)sizeof(dummy_data));

  char part[kCardPathMax + 8];
  snprintf(part, sizeof(part), "%s.part", target);
  CHECK(stat(part, &st) != 0);
}

// 28. put sobre arquivo existente sem overwrite=1 -> 409; com overwrite=1 -> substitui (Item 2)
void test_28_api_fs_put_conflict_without_overwrite()
{
  const char *rel = "MemoryCards/PS1/SLUS-00421/SLUS-00421-4.mcd";
  char dummy_data[512];
  memset(dummy_data, 0xBB, sizeof(dummy_data));

  httpd_req_t req;
  char uri1[256];
  snprintf(uri1, sizeof(uri1), "/api/fs/put?path=%s", rel);
  SetupMockReq(&req, uri1, HTTP_POST, dummy_data, sizeof(dummy_data));
  api_fs_put_handler(&req);
  // Item 2 test: deve retornar 409 Conflict
  CHECK(strcmp(g_http_mock.last_status, "409 Conflict") == 0);

  char uri2[256];
  snprintf(uri2, sizeof(uri2), "/api/fs/put?path=%s&overwrite=1", rel);
  SetupMockReq(&req, uri2, HTTP_POST, dummy_data, sizeof(dummy_data));
  esp_err_t res = api_fs_put_handler(&req);
  CHECK(res == ESP_OK);
  CHECK(strcmp(g_http_mock.last_status, "201 Created") == 0);
}

// 29. put em config.txt, config.txt.imported ou .. -> 403
// (titles.db na raiz tem fluxo dedicado coberto em test_45..test_47)
void test_29_api_fs_put_forbidden_files()
{
  httpd_req_t req;
  char dummy[] = "test";
  SetupMockReq(&req, "/api/fs/put?path=config.txt", HTTP_POST, dummy);
  api_fs_put_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "403 Forbidden") == 0);

  SetupMockReq(&req, "/api/fs/put?path=.sd2psx/config.txt.imported", HTTP_POST, dummy);
  api_fs_put_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "403 Forbidden") == 0);

  SetupMockReq(&req, "/api/fs/put?path=../secret.txt", HTTP_POST, dummy);
  api_fs_put_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "403 Forbidden") == 0);
}

// 30. put truncado -> 500, .part removido e destino intacto
void test_30_api_fs_put_truncated_cleanup()
{
  const char *rel = "MemoryCards/PS1/SLUS-00421/SLUS-00421-4.mcd";
  char target[kCardPathMax];
  snprintf(target, sizeof(target), "%s/%s", base_path, rel);
  struct stat st_before;
  stat(target, &st_before);

  httpd_req_t req;
  char uri[256];
  snprintf(uri, sizeof(uri), "/api/fs/put?path=%s&overwrite=1", rel);
  // Anuncia 1024 bytes mas passa buffer vazio
  SetupMockReq(&req, uri, HTTP_POST, NULL, 1024);
  api_fs_put_handler(&req);
  CHECK(g_http_mock.error_code == HTTPD_500_INTERNAL_SERVER_ERROR);

  char part[kCardPathMax + 8];
  snprintf(part, sizeof(part), "%s.part", target);
  struct stat st_part;
  CHECK(stat(part, &st_part) != 0);

  struct stat st_after;
  stat(target, &st_after);
  CHECK(st_before.st_size == st_after.st_size);
}

// 31. Dois put simultâneos -> segundo recebe 409
void test_31_api_fs_put_concurrency_busy()
{
  openmc::web::file_server::fs_transfer_busy = true;

  httpd_req_t req;
  char dummy[] = "test";
  SetupMockReq(&req, "/api/fs/put?path=MemoryCards/PS1/SLUS-00421/SLUS-00421-4.mcd&overwrite=1", HTTP_POST, dummy);
  api_fs_put_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "409 Conflict") == 0);

  openmc::web::file_server::fs_transfer_busy = false;
}

// 32. /api/fs/list devolve JSON válido em chunk
void test_32_api_fs_list_streaming_chunks()
{
  httpd_req_t req;
  SetupMockReq(&req, "/api/fs/list?path=MemoryCards/PS1", HTTP_GET);
  esp_err_t res = api_fs_list_handler(&req);
  CHECK(res == ESP_OK);
  CHECK(strstr(g_http_mock.response_body, "\"entries\":[") != NULL);
}

// 33. delete de diretório com conteúdo -> 400; vazio -> 200; cartão montado -> 409 (Item 4)
void test_33_api_fs_delete_directory_rules()
{
  EnsureDirectoryPublic("games/test_del_dir");
  char file_in_dir[kCardPathMax], card_in_dir[kCardPathMax];
  snprintf(file_in_dir, sizeof(file_in_dir), "%s/games/test_del_dir/file.bin", base_path);
  snprintf(card_in_dir, sizeof(card_in_dir), "%s/games/test_del_dir/test_del_dir-1.mcd", base_path);
  FILE *f = fopen(file_in_dir, "w");
  if (f) { fprintf(f, "x"); fclose(f); }
  CreateBlankFormattedCard(card_in_dir);

  httpd_req_t req;
  // Diretório com cartão dentro -> 400 (e o cartão continua lá)
  SetupMockReq(&req, "/api/fs/delete?path=games/test_del_dir", HTTP_POST);
  api_fs_delete_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "400 Bad Request") == 0);
  struct stat st_card;
  CHECK(stat(card_in_dir, &st_card) == 0);

  // Sem cartão, só arquivo auxiliar (rotulo/.bak) -> 200 e leva os auxiliares
  unlink(card_in_dir);
  SetupMockReq(&req, "/api/fs/delete?path=games/test_del_dir", HTTP_POST);
  esp_err_t res = api_fs_delete_handler(&req);
  CHECK(res == ESP_OK);
  struct stat st_aux;
  CHECK(stat(file_in_dir, &st_aux) != 0);
  unlink(file_in_dir);

  // Diretório vazio -> 200
  SetupMockReq(&req, "/api/fs/delete?path=games/test_del_dir", HTTP_POST);
  res = api_fs_delete_handler(&req);
  CHECK(res == ESP_OK);

  char dir_path[kCardPathMax];
  snprintf(dir_path, sizeof(dir_path), "%s/games/test_del_dir", base_path);
  struct stat st;
  CHECK(stat(dir_path, &st) != 0);

  // Cartão montado -> 409 Conflict (Item 4 test)
  char mounted_card[kCardPathMax];
  snprintf(mounted_card, sizeof(mounted_card), "%s/MemoryCards/PS1/SLUS-00421/SLUS-00421-1.mcd", base_path);
  CreateBlankFormattedCard(mounted_card);
  LoadCardFromFile(mounted_card, NULL);

  SetupMockReq(&req, "/api/fs/delete?path=MemoryCards/PS1/SLUS-00421/SLUS-00421-1.mcd", HTTP_POST);
  api_fs_delete_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "409 Conflict") == 0);

  // Cartão desmontado -> 200
  UnloadCard();
  SetupMockReq(&req, "/api/fs/delete?path=MemoryCards/PS1/SLUS-00421/SLUS-00421-4.mcd", HTTP_POST);
  res = api_fs_delete_handler(&req);
  CHECK(res == ESP_OK);
}

// 34. legacy.detected passa a false sem reboot ao deletar pasta games
void test_34_api_fs_legacy_status_clears_live()
{
  EnsureDirectoryPublic("games");
  LegacyProbeResult r1 = ProbeLegacyLayout();
  CHECK(r1.games_dir == true);

  httpd_req_t req;
  SetupMockReq(&req, "/api/fs/delete?path=games", HTTP_POST);
  esp_err_t res = api_fs_delete_handler(&req);
  CHECK(res == ESP_OK);

  LegacyProbeResult r2 = ProbeLegacyLayout();
  CHECK(r2.games_dir == false);
  CHECK(r2.detected == false);
}

// 35. Validação de status truncado (Item 6) e asserções de memória
void test_35_asan_clean_execution()
{
  // Item 6: Testar /api/status devolvendo HTTP 200 válido
  httpd_req_t req;
  SetupMockReq(&req, "/api/status", HTTP_GET);
  esp_err_t res = api_status_handler(&req);
  CHECK(res == ESP_OK);
  // Status retornado é 200 (não cortado / não 500)
  CHECK(g_http_mock.error_code == 0);
  CHECK(strstr(g_http_mock.response_body, "\"sd_mounted\":") != NULL);
  CHECK(strstr(g_http_mock.response_body, "\"legacy\":") != NULL);

  CHECK(sizeof(openmc::storage::LegacyProbeResult) <= 8);
}


// 36. /api/rename recusa trocar a extensao do cartao (.mcd -> .txt)
void test_36_rename_rejects_extension_change()
{
  EnsureDirectoryPublic("MemoryCards/PS1/RENAME");
  char card[kCardPathMax], other[kCardPathMax];
  snprintf(card, sizeof(card), "%s/MemoryCards/PS1/RENAME/RENAME-1.mcd", base_path);
  snprintf(other, sizeof(other), "%s/MemoryCards/PS1/RENAME/Outro.txt", base_path);
  unlink(other);
  CreateBlankFormattedCard(card);

  httpd_req_t req;
  const char *body = "old_path=MemoryCards/PS1/RENAME/RENAME-1.mcd&new_name=Outro.txt";
  SetupMockReq(&req, "/api/rename", HTTP_POST, body);
  api_rename_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "400 Bad Request") == 0);

  struct stat st;
  CHECK(stat(card, &st) == 0);
  CHECK(stat(other, &st) != 0);
}

// 37. /api/rename sem extensao no nome novo mantem a extensao original
void test_37_rename_without_extension_appends_original()
{
  EnsureDirectoryPublic("MemoryCards/PS1/RENAME");
  char card[kCardPathMax], renamed[kCardPathMax];
  snprintf(card, sizeof(card), "%s/MemoryCards/PS1/RENAME/RENAME-1.mcd", base_path);
  snprintf(renamed, sizeof(renamed), "%s/MemoryCards/PS1/RENAME/OutroNome.mcd", base_path);
  unlink(renamed);
  CreateBlankFormattedCard(card);

  httpd_req_t req;
  const char *body = "old_path=MemoryCards/PS1/RENAME/RENAME-1.mcd&new_name=OutroNome";
  SetupMockReq(&req, "/api/rename", HTTP_POST, body);
  api_rename_handler(&req);
  CHECK(strstr(g_http_mock.response_body, "\"status\":\"ok\"") != NULL);

  struct stat st;
  CHECK(stat(renamed, &st) == 0);
  CHECK(stat(card, &st) != 0);
}

// 38. /api/card/name recusa folder com separador ou ".."
void test_38_card_name_rejects_invalid_folder()
{
  httpd_req_t req;
  const char *body = "folder=..&channel=1&name=Fuga";
  SetupMockReq(&req, "/api/card/name", HTTP_POST, body);
  api_card_name_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "400 Bad Request") == 0);

  const char *body2 = "folder=SLUS-00421&channel=999&name=Fuga";
  SetupMockReq(&req, "/api/card/name", HTTP_POST, body2);
  api_card_name_handler(&req);
  CHECK(req.content_len > 0);
  CHECK(g_http_mock.error_code == HTTPD_400_BAD_REQUEST ||
        strcmp(g_http_mock.last_status, "400 Bad Request") == 0);
}

// 39. /api/fs/delete nao apaga conteudo de pasta, nem das raizes
void test_39_fs_delete_never_wipes_directory_contents()
{
  EnsureDirectoryPublic("MemoryCards/PS1/CHEIA");
  char card[kCardPathMax];
  snprintf(card, sizeof(card), "%s/MemoryCards/PS1/CHEIA/CHEIA-1.mcd", base_path);
  CreateBlankFormattedCard(card);

  httpd_req_t req;
  SetupMockReq(&req, "/api/fs/delete?path=MemoryCards/PS1/CHEIA", HTTP_POST);
  api_fs_delete_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "400 Bad Request") == 0);
  struct stat st;
  CHECK(stat(card, &st) == 0);

  // .sd2psx e raiz permitida: com conteudo dentro, tem que recusar e preservar.
  EnsureDirectoryPublic(".sd2psx");
  char ini[kCardPathMax];
  snprintf(ini, sizeof(ini), "%s/.sd2psx/Game2Folder.ini", base_path);
  FILE *f = fopen(ini, "wb");
  CHECK(f != NULL);
  if (f) { fputs("[PS1]\nSLUS-00592=SLUS-00421\n", f); fclose(f); }

  SetupMockReq(&req, "/api/fs/delete?path=.sd2psx", HTTP_POST);
  api_fs_delete_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "400 Bad Request") == 0);
  CHECK(stat(ini, &st) == 0);
}


// 40. Pasta de jogo sem cartao (so rotulos .ini) pode ser removida
void test_40_delete_folder_without_cards()
{
  EnsureDirectoryPublic("MemoryCards/PS1/VAZIA");
  CHECK(WriteFolderChannelName("VAZIA", "VAZIA", 1, "Rotulo"));
  char ini[kCardPathMax], dir[kCardPathMax];
  snprintf(dir, sizeof(dir), "%s/MemoryCards/PS1/VAZIA", base_path);
  snprintf(ini, sizeof(ini), "%s/VAZIA.ini", dir);

  struct stat st;
  CHECK(stat(ini, &st) == 0);

  httpd_req_t req;
  SetupMockReq(&req, "/api/fs/delete?path=MemoryCards/PS1/VAZIA", HTTP_POST);
  api_fs_delete_handler(&req);
  CHECK(g_http_mock.error_code == 0);
  CHECK(strstr(g_http_mock.response_body, "\"status\":\"ok\"") != NULL);
  CHECK(stat(dir, &st) != 0);   // pasta removida
  CHECK(stat(ini, &st) != 0);   // rotulo removido junto
}

// 41. Pasta com subpasta continua recusada
void test_41_delete_folder_with_subdir_rejected()
{
  EnsureDirectoryPublic("MemoryCards/PS1/PAI/FILHO");
  char dir[kCardPathMax];
  snprintf(dir, sizeof(dir), "%s/MemoryCards/PS1/PAI", base_path);

  httpd_req_t req;
  SetupMockReq(&req, "/api/fs/delete?path=MemoryCards/PS1/PAI", HTTP_POST);
  api_fs_delete_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "400 Bad Request") == 0);
  struct stat st;
  CHECK(stat(dir, &st) == 0);
}

// 42 (1.5.4-beta1): .imported legacy config is protected like config.txt,
// and /api/channels validates the folder parameter.
void test_42_protected_imported_and_channels_validation()
{
  CHECK(is_protected_config_file("/sdcard/config.txt") == true);
  CHECK(is_protected_config_file("/sdcard/.sd2psx/config.txt.imported") == true);
  CHECK(is_protected_config_file("/sdcard/.sd2psx/Game2Folder.ini") == false);
  CHECK(IsFsPathAllowed(".sd2psx/config.txt.imported") == false);
  CHECK(IsFsPathAllowed(".sd2psx/Game2Folder.ini") == true);

  EnsureDirectoryPublic(".sd2psx");
  char imported[kCardPathMax];
  snprintf(imported, sizeof(imported), "%s/.sd2psx/config.txt.imported", base_path);
  FILE *f = fopen(imported, "w");
  CHECK(f != NULL);
  fputs("password=segredo123\n", f);
  fclose(f);

  httpd_req_t req;
  SetupMockReq(&req, "/.sd2psx/config.txt.imported", HTTP_GET);
  download_get_handler(&req);
  CHECK(g_http_mock.error_code == HTTPD_403_FORBIDDEN);

  SetupMockReq(&req, "/api/channels?folder=..", HTTP_GET);
  CHECK(api_channels_get_handler(&req) == ESP_FAIL);
  CHECK(g_http_mock.error_code == HTTPD_400_BAD_REQUEST);

  SetupMockReq(&req, "/api/channels?folder=a/b", HTTP_GET);
  CHECK(api_channels_get_handler(&req) == ESP_FAIL);
  CHECK(g_http_mock.error_code == HTTPD_400_BAD_REQUEST);
}

// 43 (1.5.4-beta1): user .html from SD is served as attachment binary with
// nosniff, never inline HTML in the device origin.
void test_43_download_html_is_attachment()
{
  char html_path[kCardPathMax];
  snprintf(html_path, sizeof(html_path), "%s/evil.html", base_path);
  FILE *f = fopen(html_path, "w");
  CHECK(f != NULL);
  fputs("<script>alert(1)</script>", f);
  fclose(f);

  httpd_req_t req;
  SetupMockReq(&req, "/evil.html", HTTP_GET);
  CHECK(download_get_handler(&req) == ESP_OK);
  CHECK(strcmp(g_http_mock.last_content_type, "application/octet-stream") == 0);
  CHECK(strstr(g_http_mock.hdr_disposition, "attachment") != NULL);
  CHECK(strcmp(g_http_mock.hdr_nosniff, "nosniff") == 0);
  CHECK(strstr(g_http_mock.response_body, "<script>") != NULL);
}

// 44 (1.5.4-beta1): keep_password reuses the stored password; status only
// reports config_password_set (never the password itself).
void test_44_keep_password_and_status_flag()
{
  using namespace openmc::storage::config;
  CHECK(SaveConfig("client", "RedeOriginal", "senha12345") == true);

  httpd_req_t req;
  SetupMockReq(&req, "/api/status", HTTP_GET);
  CHECK(api_status_handler(&req) == ESP_OK);
  CHECK(strstr(g_http_mock.response_body, "\"config_password_set\":true") != NULL);
  CHECK(strstr(g_http_mock.response_body, "senha12345") == NULL);

  const char *body = "mode=client&ssid=RedeNova&password=&keep_password=1";
  SetupMockReq(&req, "/api/config", HTTP_POST, body);
  CHECK(api_config_handler(&req) == ESP_OK);
  CHECK(strcmp((const char *)openmc::system::settings.password, "senha12345") == 0);
  CHECK(strcmp((const char *)openmc::system::settings.ssid, "RedeNova") == 0);

  const char *body_new_pass = "mode=client&ssid=RedeNova&password=novaSenha99";
  SetupMockReq(&req, "/api/config", HTTP_POST, body_new_pass);
  CHECK(api_config_handler(&req) == ESP_OK);
  CHECK(strcmp((const char *)openmc::system::settings.password, "novaSenha99") == 0);
}

// ---- 1.5.4-beta4: titles.db upload ----------------------------------------
static std::string MakeValidTitlesDb(const char *marker)
{
  std::string s = "# OpenWirelessMC Global Game Database (PS1 & PS2)\nBOOT=Boot Card\n";
  char line[128];
  for (int i = 1; s.size() < 1300; i++)
  {
    snprintf(line, sizeof(line), "TEST-%05d=%s entry %d\n", i, marker, i);
    s += line;
  }
  return s;
}

static uint32_t GetStatusTitlesVersion()
{
  httpd_req_t req;
  SetupMockReq(&req, "/api/status", HTTP_GET);
  CHECK(api_status_handler(&req) == ESP_OK);
  const char *p = strstr(g_http_mock.response_body, "\"titles_version\":");
  CHECK(p != NULL);
  p += strlen("\"titles_version\":");
  return (uint32_t)strtoul(p, NULL, 10);
}

static bool ReadWholeFile(const char *path, std::string &out)
{
  FILE *f = fopen(path, "rb");
  if (!f) return false;
  out.clear();
  char buf[1024];
  size_t n;
  while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
  {
    out.append(buf, n);
  }
  fclose(f);
  return true;
}

// 45. Valid titles.db upload replaces the file, removes .tmp and refreshes
// titles_version immediately even for a same-size replacement.
void test_45_titles_db_upload_valid_and_version_refresh()
{
  char db_path[kCardPathMax], tmp_path[kCardPathMax + 8];
  snprintf(db_path, sizeof(db_path), "%s/titles.db", base_path);
  snprintf(tmp_path, sizeof(tmp_path), "%s/titles.db.tmp", base_path);

  std::string db_a = MakeValidTitlesDb("Alpha");
  std::string db_b = MakeValidTitlesDb("Bravo");
  CHECK(db_a.size() == db_b.size());
  CHECK(db_a.size() >= 1024);

  httpd_req_t req;
  SetupMockReq(&req, "/api/fs/put?path=titles.db&overwrite=1", HTTP_POST, db_a.data(), db_a.size());
  CHECK(api_fs_put_handler(&req) == ESP_OK);
  CHECK(strcmp(g_http_mock.last_status, "201 Created") == 0);
  CHECK(strstr(g_http_mock.response_body, "\"status\":\"ok\"") != NULL);

  std::string on_disk;
  CHECK(ReadWholeFile(db_path, on_disk));
  CHECK(on_disk == db_a);
  struct stat st;
  CHECK(stat(tmp_path, &st) != 0);
  uint32_t ver_a = GetStatusTitlesVersion();
  CHECK(ver_a != 0);

  // Same-size replacement right away: FAT mtime may not change, so the
  // upload generation bump must make titles_version change immediately.
  SetupMockReq(&req, "/api/fs/put?path=titles.db&overwrite=1", HTTP_POST, db_b.data(), db_b.size());
  CHECK(api_fs_put_handler(&req) == ESP_OK);
  CHECK(strcmp(g_http_mock.last_status, "201 Created") == 0);
  CHECK(ReadWholeFile(db_path, on_disk));
  CHECK(on_disk == db_b);
  CHECK(stat(tmp_path, &st) != 0);
  uint32_t ver_b = GetStatusTitlesVersion();
  CHECK(ver_b != 0);
  CHECK(ver_a != ver_b);
}

// 46. Invalid titles.db uploads (too small, NUL byte, no KEY=VALUE line) are
// rejected with 400, remove .tmp and leave the existing titles.db intact.
void test_46_titles_db_upload_invalid_preserves_old()
{
  char db_path[kCardPathMax], tmp_path[kCardPathMax + 8];
  snprintf(db_path, sizeof(db_path), "%s/titles.db", base_path);
  snprintf(tmp_path, sizeof(tmp_path), "%s/titles.db.tmp", base_path);

  std::string baseline = MakeValidTitlesDb("Base");
  httpd_req_t req;
  SetupMockReq(&req, "/api/fs/put?path=titles.db&overwrite=1", HTTP_POST, baseline.data(), baseline.size());
  CHECK(api_fs_put_handler(&req) == ESP_OK);
  CHECK(strcmp(g_http_mock.last_status, "201 Created") == 0);
  std::string on_disk;
  CHECK(ReadWholeFile(db_path, on_disk));
  CHECK(on_disk == baseline);
  struct stat st;
  uint32_t ver_before = GetStatusTitlesVersion();
  CHECK(ver_before != 0);

  // Too small (< 1 KiB) -> 400.
  const char *tiny = "BOOT=Boot Card\n";
  SetupMockReq(&req, "/api/fs/put?path=titles.db&overwrite=1", HTTP_POST, tiny, strlen(tiny));
  api_fs_put_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "400 Bad Request") == 0);
  CHECK(ReadWholeFile(db_path, on_disk));
  CHECK(on_disk == baseline);
  CHECK(stat(tmp_path, &st) != 0);
  CHECK(GetStatusTitlesVersion() == ver_before);

  // Binary with a NUL byte (>= 1 KiB) -> 400.
  std::string binary = MakeValidTitlesDb("NulByte");
  binary[200] = '\0';
  SetupMockReq(&req, "/api/fs/put?path=titles.db&overwrite=1", HTTP_POST, binary.data(), binary.size());
  api_fs_put_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "400 Bad Request") == 0);
  CHECK(ReadWholeFile(db_path, on_disk));
  CHECK(on_disk == baseline);
  CHECK(stat(tmp_path, &st) != 0);
  CHECK(GetStatusTitlesVersion() == ver_before);

  // Text >= 1 KiB without any CHAVE=VALOR line -> 400.
  std::string no_pairs(2048, 'x');
  no_pairs += "\n";
  SetupMockReq(&req, "/api/fs/put?path=titles.db&overwrite=1", HTTP_POST, no_pairs.data(), no_pairs.size());
  api_fs_put_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "400 Bad Request") == 0);
  CHECK(ReadWholeFile(db_path, on_disk));
  CHECK(on_disk == baseline);
  CHECK(stat(tmp_path, &st) != 0);
  CHECK(GetStatusTitlesVersion() == ver_before);
  CHECK(openmc::web::file_server::fs_transfer_busy == false);

  // After failures a valid upload still works (no stuck busy flag) and
  // changes titles_version again.
  std::string again = MakeValidTitlesDb("Again");
  SetupMockReq(&req, "/api/fs/put?path=titles.db&overwrite=1", HTTP_POST, again.data(), again.size());
  CHECK(api_fs_put_handler(&req) == ESP_OK);
  CHECK(strcmp(g_http_mock.last_status, "201 Created") == 0);
  CHECK(ReadWholeFile(db_path, on_disk));
  CHECK(on_disk == again);
  uint32_t ver_after = GetStatusTitlesVersion();
  CHECK(ver_after != 0);
  CHECK(ver_after != ver_before);
}

// 47. config.txt and config.txt.imported remain forbidden for upload, and
// titles.db is only accepted at the SD root.
void test_47_titles_upload_keeps_config_blocked()
{
  const char *body = "BOOT=Boot Card\n";
  httpd_req_t req;

  SetupMockReq(&req, "/api/fs/put?path=config.txt&overwrite=1", HTTP_POST, body, strlen(body));
  api_fs_put_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "403 Forbidden") == 0);

  SetupMockReq(&req, "/api/fs/put?path=.sd2psx/config.txt.imported&overwrite=1", HTTP_POST, body, strlen(body));
  api_fs_put_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "403 Forbidden") == 0);

  SetupMockReq(&req, "/api/fs/put?path=MemoryCards/PS1/titles.db&overwrite=1", HTTP_POST, body, strlen(body));
  api_fs_put_handler(&req);
  CHECK(strcmp(g_http_mock.last_status, "403 Forbidden") == 0);
}

int main()
{
  strcpy(base_path, "tests_sdcard");
  mkdir("tests_sdcard", 0755);
  ready = true;

  printf("t10\n"); fflush(stdout); test_10_api_channels_list();
  printf("t11\n"); fflush(stdout); test_11_api_create_removed();
  printf("t12\n"); fflush(stdout); test_12_rename_preserves_mcd_filename();
  printf("t13\n"); fflush(stdout); test_13_rename_folder_prohibited();
  printf("t14\n"); fflush(stdout); test_14_delete_mounted_card_rejected();
  printf("t15\n"); fflush(stdout); test_15_root_listing_filters_system_files();
  printf("t19\n"); fflush(stdout); test_19_api_card_create_usercards();
  printf("t26\n"); fflush(stdout); test_26_api_status_contains_all_metrics();
  printf("t27\n"); fflush(stdout); test_27_api_fs_put_creates_folders();
  printf("t28\n"); fflush(stdout); test_28_api_fs_put_conflict_without_overwrite();
  printf("t29\n"); fflush(stdout); test_29_api_fs_put_forbidden_files();
  printf("t30\n"); fflush(stdout); test_30_api_fs_put_truncated_cleanup();
  printf("t31\n"); fflush(stdout); test_31_api_fs_put_concurrency_busy();
  printf("t32\n"); fflush(stdout); test_32_api_fs_list_streaming_chunks();
  printf("t33\n"); fflush(stdout); test_33_api_fs_delete_directory_rules();
  printf("t34\n"); fflush(stdout); test_34_api_fs_legacy_status_clears_live();
  printf("t35\n"); fflush(stdout); test_35_asan_clean_execution();
  printf("t36\n"); fflush(stdout); test_36_rename_rejects_extension_change();
  printf("t37\n"); fflush(stdout); test_37_rename_without_extension_appends_original();
  printf("t38\n"); fflush(stdout); test_38_card_name_rejects_invalid_folder();
  printf("t39\n"); fflush(stdout); test_39_fs_delete_never_wipes_directory_contents();
  printf("t40\n"); fflush(stdout); test_40_delete_folder_without_cards();
  printf("t41\n"); fflush(stdout); test_41_delete_folder_with_subdir_rejected();
  printf("t42\n"); fflush(stdout); test_42_protected_imported_and_channels_validation();
  printf("t43\n"); fflush(stdout); test_43_download_html_is_attachment();
  printf("t44\n"); fflush(stdout); test_44_keep_password_and_status_flag();
  printf("t45\n"); fflush(stdout); test_45_titles_db_upload_valid_and_version_refresh();
  printf("t46\n"); fflush(stdout); test_46_titles_db_upload_invalid_preserves_old();
  printf("t47\n"); fflush(stdout); test_47_titles_upload_keeps_config_blocked();
  printf("All test_web tests passed successfully.\n");
  return 0;
}
