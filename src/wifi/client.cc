#include "wifi/client.h"
#include "wifi/wifi.h"

#include "logging.h"
#include "system/settings.h"

#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/event_groups.h>
#include <esp_system.h>
#include <esp_wifi.h>
#include <esp_event.h>
#include <esp_log.h>
#include <nvs_flash.h>

#include <lwip/err.h>
#include <lwip/sys.h>

// To-do: Save/load this to SD, WiFi AP for configuration mode?
#define EXAMPLE_ESP_MAXIMUM_RETRY 5

/* The event group allows multiple bits for each event, but we only care about two events:
 * - we are connected to the AP with an IP
 * - we failed to connect after the maximum amount of retries */
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT BIT1

namespace openmc
{
    namespace wifi
    {
        namespace client
        {
            // FreeRTOS event group to signal when we are connected
            static EventGroupHandle_t s_wifi_event_group;

            static int s_retry_num = 0;

            static void event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
            {
                wifi_config_t wifi_config;
                if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
                {
                    esp_wifi_connect();
                }
                else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
                {
                    wifi_event_sta_disconnected_t *disconn = (wifi_event_sta_disconnected_t *)event_data;
                    ESP_LOGW(kLogPrefix, "Disconnected from AP, reason=%d (%s)", 
                             disconn ? disconn->reason : -1,
                             disconn ? (disconn->reason == 202 ? "AUTH_FAIL" : (disconn->reason == 201 ? "NO_AP_FOUND" : "DISCONNECT")) : "");
                    if (s_retry_num < EXAMPLE_ESP_MAXIMUM_RETRY)
                    {
                        esp_wifi_connect();
                        s_retry_num++;
                        ESP_LOGI(kLogPrefix, "retry to connect to the AP (%d/%d)", s_retry_num, EXAMPLE_ESP_MAXIMUM_RETRY);
                    }
                    else
                    {
                        if (!wifi::ready)
                        {
                            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
                        }
                        else
                        {
                            ESP_LOGI(kLogPrefix, "Connection blip detected. Auto-reconnecting to AP in background...");
                            esp_wifi_connect();
                        }
                    }
                }
                else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
                {
                    ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
                    ESP_LOGI(kLogPrefix, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
                    sprintf(wifi::ip_address, IPSTR, IP2STR(&event->ip_info.ip));
                    if (esp_wifi_get_config(WIFI_IF_STA, &wifi_config) == ESP_OK)
                    {
                        memset(wifi::ssid, 0, sizeof(wifi::ssid));
                        size_t ssid_len = strnlen((char *)wifi_config.sta.ssid, sizeof(wifi_config.sta.ssid));
                        memcpy(wifi::ssid, wifi_config.sta.ssid, ssid_len);
                    }

                    s_retry_num = 0;
                    xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
                }
            }

            bool Init(void)
            {
                // No ESP_ERROR_CHECK anywhere in Wi-Fi init: a transient
                // NVS/Wi-Fi failure must log and return false so main() can
                // fall back (rescue AP or no network) with the memory card
                // emulation on Core 1 untouched, never abort()/reboot.
                // Initialize NVS
                esp_err_t ret = nvs_flash_init();
                if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
                {
                    ret = nvs_flash_erase();
                    if (ret == ESP_OK)
                    {
                        ret = nvs_flash_init();
                    }
                }
                if (ret != ESP_OK)
                {
                    ESP_LOGE(kLogPrefix, "Wi-Fi STA init: NVS unavailable (0x%x); network disabled, memory card unaffected", ret);
                    return false;
                }

                ESP_LOGI(kLogPrefix, "ESP_WIFI_MODE_STA");

                s_wifi_event_group = xEventGroupCreate();
                if (!s_wifi_event_group)
                {
                    ESP_LOGE(kLogPrefix, "Wi-Fi STA init: event group creation failed; network disabled");
                    return false;
                }

                ret = esp_netif_init();
                if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE)
                {
                    ESP_LOGE(kLogPrefix, "Wi-Fi STA init: esp_netif_init failed (0x%x)", ret);
                    vEventGroupDelete(s_wifi_event_group);
                    return false;
                }

                ret = esp_event_loop_create_default();
                if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE)
                {
                    ESP_LOGE(kLogPrefix, "Wi-Fi STA init: event loop failed (0x%x)", ret);
                    vEventGroupDelete(s_wifi_event_group);
                    return false;
                }

                esp_netif_t *sta_netif = esp_netif_create_default_wifi_sta();
                if (sta_netif)
                {
                    esp_netif_set_hostname(sta_netif, "wirelessmc");
                }

                wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
                ret = esp_wifi_init(&cfg);
                if (ret != ESP_OK)
                {
                    ESP_LOGE(kLogPrefix, "Wi-Fi STA init: esp_wifi_init failed (0x%x)", ret);
                    if (sta_netif) esp_netif_destroy(sta_netif);
                    vEventGroupDelete(s_wifi_event_group);
                    return false;
                }

                esp_event_handler_instance_t instance_any_id = NULL;
                esp_event_handler_instance_t instance_got_ip = NULL;
                ret = esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, &instance_any_id);
                if (ret != ESP_OK)
                {
                    ESP_LOGE(kLogPrefix, "Wi-Fi STA init: handler register (WIFI_EVENT) failed (0x%x)", ret);
                    esp_wifi_deinit();
                    if (sta_netif) esp_netif_destroy(sta_netif);
                    vEventGroupDelete(s_wifi_event_group);
                    return false;
                }
                ret = esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, &instance_got_ip);
                if (ret != ESP_OK)
                {
                    ESP_LOGE(kLogPrefix, "Wi-Fi STA init: handler register (IP_EVENT) failed (0x%x)", ret);
                    esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, instance_any_id);
                    esp_wifi_deinit();
                    if (sta_netif) esp_netif_destroy(sta_netif);
                    vEventGroupDelete(s_wifi_event_group);
                    return false;
                }

                wifi_config_t wifi_config;
                memset(&wifi_config, 0, sizeof(wifi_config));

                // wifi_config.sta.ssid is a fixed 32-byte field: a 32-character
                // SSID has no room for a NUL, and strlcpy would silently cut it
                // to 31 characters (C7). Copy exactly, like esp_wifi expects.
                size_t ssid_len = strnlen((const char *)system::settings.ssid, sizeof(wifi_config.sta.ssid));
                memcpy(wifi_config.sta.ssid, system::settings.ssid, ssid_len);
                strlcpy((char *)wifi_config.sta.password, (const char *)system::settings.password, sizeof(wifi_config.sta.password));
                wifi_config.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
                wifi_config.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
                wifi_config.sta.threshold.authmode = (strlen((const char *)system::settings.password) == 0) ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK;
                wifi_config.sta.pmf_cfg.capable = true;
                wifi_config.sta.pmf_cfg.required = false;

                ret = esp_wifi_set_mode(WIFI_MODE_STA);
                if (ret == ESP_OK) ret = esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
                if (ret == ESP_OK)
                {
                    s_retry_num = 0;
                    ret = esp_wifi_start();
                }
                if (ret != ESP_OK)
                {
                    ESP_LOGE(kLogPrefix, "Wi-Fi STA init: start configuration failed (0x%x)", ret);
                    esp_event_handler_instance_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, instance_got_ip);
                    esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, instance_any_id);
                    esp_wifi_deinit();
                    if (sta_netif) esp_netif_destroy(sta_netif);
                    vEventGroupDelete(s_wifi_event_group);
                    return false;
                }
                esp_wifi_set_ps(WIFI_PS_NONE); // Disable modem sleep: rock-solid web server & instant mDNS

                ESP_LOGI(kLogPrefix, "Init finished. Waiting for connection...");

                // Waiting up to 45 seconds for connection or failure
                EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT, pdFALSE, pdFALSE, pdMS_TO_TICKS(45000));

                bool connected = false;
                if (bits & WIFI_CONNECTED_BIT)
                {
                    ESP_LOGI(kLogPrefix, "Connected to AP SSID:%s", wifi_config.sta.ssid);
                    wifi::ready = true;
                    connected = true;
                }
                else
                {
                    ESP_LOGW(kLogPrefix, "Failed or timed out connecting to SSID:%s", wifi_config.sta.ssid);
                    wifi::ready = false;
                    connected = false;
                }

                if (!connected)
                {
                    // Clean up handlers only when STA completely failed and we fall back to AP
                    esp_err_t unreg_ret = esp_event_handler_instance_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, instance_got_ip);
                    if (unreg_ret != ESP_OK)
                    {
                        ESP_LOGW(kLogPrefix, "Wi-Fi STA cleanup: unregister IP handler failed (0x%x), continuing", unreg_ret);
                    }
                    unreg_ret = esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, instance_any_id);
                    if (unreg_ret != ESP_OK)
                    {
                        ESP_LOGW(kLogPrefix, "Wi-Fi STA cleanup: unregister WIFI handler failed (0x%x), continuing", unreg_ret);
                    }
                    vEventGroupDelete(s_wifi_event_group);

                    ESP_LOGI(kLogPrefix, "Cleaning up STA interface for fallback...");
                    esp_wifi_stop();
                    esp_wifi_deinit();
                    if (sta_netif)
                    {
                        esp_netif_destroy(sta_netif);
                    }
                }

                return connected;
            }
        } // client

    } // wifi
} // openmc