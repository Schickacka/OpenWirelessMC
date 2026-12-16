#include "gui/gui.h"
#include "logging.h"
#include "oled/ssd1306.h"
#include "pins.h"
#include "playstation/sio.h"
#include "playstation/sio_memory_card.h"
#include "playstation/spi.h"
#include "storage/config.h"
#include "storage/storage.h"
#include "system/settings.h"
#include "system/timer.h"
#include "touch_input/touch.h"
#include "web/file_server.h"
#include "wifi/access_point.h"
#include "wifi/client.h"
#include "wifi/wifi.h"

#include "baremetal_core1/core0_stall.h"
#include "baremetal_core1/bare_metal_app_cpu.h"
#include "mdns.h"

#include <driver/gpio.h>
#include <driver/uart.h>
#include <esp_attr.h>
#include <esp_intr_alloc.h>
#include <esp_log.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <sdkconfig.h>
#include <stdio.h>
#include <string.h>

// Task sizes - there should be approximately 5% free space to allow for growth
//#define FILE_WRITE_TASK_SIZE 1760
#define GUI_TASK_SIZE 2048
#define TOUCH_INPUT_TASK_SIZE 2048
#define FILE_WRITE_TASK_SIZE 6144 // FATFS + stdio + ESP_LOG + SwitchToGameID need well over 3 KB of stack

//#define STARTUP_DELAY_MS 500

// rama
// sickle <3
// Nicolas Noble
// danhans42

extern "C"
{
    void app_main(void);
}

namespace openmc
{
    void main(void);
    void SetupInterrupts();

    void SetupInterrupts()
    {
        spi::InstallInterrupt();
    }

    void main(void)
    {
        logging_init_ringbuffer();
        ESP_LOGI(kLogPrefix, "=== OpenWirelessMC Starting ===");
        sio::memory_card_enabled = true;
        sio::pad_enabled = false;
        sio::net_yaroze_enabled = false;

        // Turn off LED
        // To-do: Illuminate when card image is uncommitted to storage
        gpio_set_direction(kPin_LED, GPIO_MODE_OUTPUT);
        gpio_set_level(kPin_LED, 0);

        system::timer::Init();

#ifndef ENABLE_OLED
#define ENABLE_OLED 0
#endif

#if ENABLE_OLED
        gpio_set_direction(kOLEDPin_Backlight, GPIO_MODE_OUTPUT);
        gpio_set_level(kOLEDPin_Backlight, 0);

        oled::Init(); // Init oled screen
        xTaskCreatePinnedToCore(gui::Task_UpdateScreen, "screen_update_task_core_0", GUI_TASK_SIZE, NULL, 0, NULL, 0);

        touch_input::SetCallback_LeftPressed(gui::Callback_Left);
        touch_input::SetCallback_ConfirmPressed(gui::Callback_Confirm);
        touch_input::SetCallback_RightPressed(gui::Callback_Right);
        xTaskCreatePinnedToCore(touch_input::Task_TouchInput, "touch_pad_input_task_core_0", TOUCH_INPUT_TASK_SIZE, NULL, 0, NULL, 0);
#endif

        // Load default settings first (AP mode, SSID=openmc)
        system::LoadDefaultSettings();

        // Initialize SD card storage (needed by the SIO and by the config import)
        storage::Init();

        // =========================================================================
        // SIO & EMULAÇÃO DO MEMORY CARD INICIA IMEDIATAMENTE (ANTES DO WI-FI)!
        // Isso garante que o PS1 encontre o Memory Card pronto em ~250ms de boot,
        // muito antes da animação da Sony terminar (~5-6s).
        // =========================================================================
        // Arming order: state machine and pins first (IRQ still masked),
        // then stall + interrupt hook/routing (pin IRQ still masked), then
        // Core 1, and only then the final IRQ arm. Arming the pin earlier
        // could fire a SEL edge into a handler that does not exist yet.
        sio::Init();       // Init the SIO state machine to a default state.
        spi::Init();       // Setup the pins for bitbanged SPI (SEL IRQ masked)

        core0_stall_init();
        SetupInterrupts(); // Install Core 1 hook + routing; pin IRQ stays masked

        sio::core1_online = start_app_cpu(); // Inicia o Core 1 baremetal para responder ao PS1
        if (sio::core1_online)
        {
            // Final arm: honor whatever storage::Init() left mounted (or
            // disabled it when the SD was unavailable at boot).
            sio::SetMemoryCardEmulation(sio::memory_card_enabled);

            int64_t sio_ready_time_ms = esp_timer_get_time() / 1000LL;
            ESP_LOGI(kLogPrefix, ">>> PS1 MEMORY CARD ONLINE & READY! Boot time: %lld ms <<<", sio_ready_time_ms);
        }
        else
        {
            ESP_LOGE(kLogPrefix, "FAILED to start Core 1 baremetal CPU: SIO memory card emulation is OFFLINE (see /api/status sio_online=false). The console will not see a memory card.");
            sio::SetMemoryCardEmulation(false);
        }

        // Auto-write task
        xTaskCreatePinnedToCore(storage::Task_Write, "write_task_core_0", FILE_WRITE_TASK_SIZE, NULL, 0, NULL, 0);

        gpio_set_direction(kSDPin_Detect, GPIO_MODE_INPUT);
        gpio_set_pull_mode(kSDPin_Detect, GPIO_PULLUP_ONLY);

        // Config de rede: NVS (ou import unico do /sdcard/config.txt antigo).
        // Carregada AQUI, depois que o memory card ja esta online: a NVS le a
        // flash e nao pode atrasar o boot do SIO.
        if (storage::config::LoadConfig())
        {
            ESP_LOGI(kLogPrefix, "Settings loaded (source=%s, mode=%d, ssid='%s')",
                     storage::config::SourceName(), system::settings.wifi_mode, system::settings.ssid);
        }
        else
        {
            ESP_LOGI(kLogPrefix, "No stored settings found. Using default AP mode.");
        }

        // Now start Wi-Fi according to config (either client or AP)
        if (system::settings.wifi_mode == wifi::Mode::kAcessPoint)
        {
            ESP_LOGI(kLogPrefix, "Starting Wi-Fi Access Point (SSID: %s)...", system::settings.ssid);
            wifi::access_point::Init();
        }
        else if (system::settings.wifi_mode == wifi::Mode::kClient)
        {
            ESP_LOGI(kLogPrefix, "Connecting to Wi-Fi client (SSID: %s)...", system::settings.ssid);
            if (!wifi::client::Init())
            {
                ESP_LOGW(kLogPrefix, "Wi-Fi client connection failed! Falling back to Rescue AP Mode ('WirelessMC')...");
                system::settings.wifi_mode = wifi::Mode::kAcessPoint;
                strncpy((char *)system::settings.ssid, "WirelessMC", sizeof(system::settings.ssid));
                strncpy((char *)system::settings.password, "SenhaDificil!", sizeof(system::settings.password));
                wifi::access_point::Init();
            }
        }

        if (system::settings.wifi_mode == wifi::Mode::kClient || system::settings.wifi_mode == wifi::Mode::kAcessPoint)
        {
            int sd_wait_count = 0;
            int total_wait_count = 0;
            while ((wifi::ready == false || (storage::ready == false && sd_wait_count < 3)) && total_wait_count < 15)
            {
                ESP_LOGI(kLogPrefix, "Waiting for network & storage ready... (wifi=%d, storage=%d)", wifi::ready, storage::ready);
                vTaskDelay(2000 / portTICK_PERIOD_MS);
                sd_wait_count++;
                total_wait_count++;
            }

            // A web server failure must never take the memory card down with it
            // (ESP_ERROR_CHECK would abort() and reboot the ESP32 in the middle of a game).
            esp_err_t server_err = ESP_FAIL;
            if (wifi::ready)
            {
                server_err = web::file_server::start_file_server(storage::base_path);
            }
            if (server_err == ESP_OK)
            {
                ESP_LOGI(kLogPrefix, "Web File Server started at http://%s !", wifi::ip_address);
            }
            else
            {
                ESP_LOGE(kLogPrefix, "Web File Server NOT started (wifi ready=%d, err=0x%x). The memory card keeps working.", wifi::ready, server_err);
            }

            // Initialize mDNS service (wirelessmc.local)
            esp_err_t mdns_err = mdns_init();
            if (mdns_err == ESP_OK)
            {
                mdns_hostname_set("wirelessmc");
                mdns_instance_name_set("OpenWirelessMC Server");
                mdns_service_add("OpenWirelessMC-Web", "_http", "_tcp", 80, NULL, 0);
                ESP_LOGI(kLogPrefix, "mDNS responder started: http://wirelessmc.local/");
            }
            else
            {
                ESP_LOGW(kLogPrefix, "Failed to start mDNS responder: %d", mdns_err);
            }
        }

        ESP_LOGI(kLogPrefix, "Minimum Free Heap = %i\n", esp_get_minimum_free_heap_size());
    }
}

extern "C" void app_main(void)
{
    printf("\n\n>>> OpenWirelessMC app_main entered successfully! <<<\n\n");
    openmc::main();
}