#include "spi.h"

#include "logging.h"
#include "playstation/sio.h"
#include "playstation/sio_memory_card.h"

#include "baremetal_core1/core0_stall.h"

#include <stdint.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

extern volatile void *_xt_intexc_hooks[];

namespace openmc
{
    namespace spi
    {
        uint8_t DRAM_ATTR SPDR = 0xFF;
        bool DRAM_ATTR selected = false;
        bool DRAM_ATTR enabled = false; // AVR artifact(SPSR), contemplate the existance of this
        volatile bool DRAM_ATTR interrupt_installed = false;
        uint8_t DRAM_ATTR last_abort_reason = 0;
        volatile uint32_t DRAM_ATTR sel_glitch_count = 0;

        void IRAM_ATTR ActiveMode()
        {
            // Set the level HIGH first, then enable the push-pull drivers.
            // Enabling first briefly drives the pins at whatever level the
            // output latch still holds (ACK low = a false ACK glitch).
            REG_WRITE(GPIO_OUT1_W1TS_REG, (kMISO_Bitmask | kACK_Bitmask));
            // Enable MISO and ACK pins (Push-Pull 3.3V)
            REG_WRITE(GPIO_ENABLE1_W1TS_REG, (kMISO_Bitmask | kACK_Bitmask));
        }

        void IRAM_ATTR Disable()
        {
            // Set both variables to false so code aborts in whichever order happens to be reached first
            enabled = false;
            selected = false;
            PassiveMode();
        }

        void IRAM_ATTR Enable()
        {
            enabled = true;
        }

        void IRAM_ATTR Init()
        {
            gpio_config_t io_conf;

            int allpins[] = {kACK_Pin, kCLK_Pin, kSEL_Pin, kMOSI_Pin, kMISO_Pin};

            for (int i = 0; i < 5; i++)
            {
                io_conf.intr_type = GPIO_INTR_DISABLE;
                io_conf.pin_bit_mask = 1ULL << allpins[i];
                io_conf.mode = GPIO_MODE_INPUT;
                io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
                io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
                gpio_config(&io_conf);
            }

            // SEL IRQ must stay masked until InstallInterrupt()+arming.
            GPIO.pin[kSEL_Pin].int_ena = 0;
            PassiveMode();
        }

        void IRAM_ATTR PassiveMode()
        {
            // Disable MISO and ACK pins (Hi-Z)
            REG_WRITE(GPIO_ENABLE1_W1TC_REG, (kMISO_Bitmask | kACK_Bitmask));
        }

        uint32_t IRAM_ATTR InterruptHandler(uint32_t cause)
        {
            // Clear falling-edge interrupt status immediately upon entry
            REG_WRITE(GPIO_STATUS1_W1TC_REG, kSEL_Bitmask);

            // Fast filter: if SEL is already confirmed HIGH upon entry, ignore phantom edge
            if ((GPIO_REG_READ(GPIO_IN1_REG) & kSEL_Bitmask) && ConfirmUnselected())
            {
                sio::memory_card::abort_byte0_count++;
                (void)REG_READ(GPIO_STATUS1_REG);
                return 0;
            }

            // Stall core0 to prevent interruptions
            core0_stall_start();

            // Storage for outgoing byte, start hi-Z
            uint8_t last_byte = 0xFF;
            last_abort_reason = 0;

            // Interrupt triggered on falling edge, assume we're going in hot
            selected = true;

            // Do SPI loop
            while (selected)
            {
                // Send a byte, receive a byte
                SPDR = Transceive(last_byte);
                if (!selected)
                {
                    // Transceive function detected select signal HIGH, abort
                    break;
                }
                sio::ProcessEvents(); // Received byte is processed by state machine
                last_byte = SPDR;
            }

            if (sio::current_command == openmc::sio::PS1_SIOCommands::Idle)
            {
                sio::memory_card::abort_byte0_count++;
            }

            // Clear last command
            sio::current_command = openmc::sio::PS1_SIOCommands::Idle;
            sio::TickEventCounter();

            // Reset emulated device commands/variables
            sio::GoIdle();

            // Quietly listen on SPI
            PassiveMode();

            // Re-enable SPI if previously set to Disable(ignore mode), but
            // never resurrect it after Core 0 disabled emulation: the
            // desired flag is Core 0's intent, written before the state.
            __sync_synchronize();
            if (sio::desired_memory_card_enabled && sio::memory_card_enabled)
            {
                Enable();
            }
            else
            {
                enabled = false;
            }

            // If we exited early (e.g. Controller poll 0x01) while SEL is still LOW,
            // wait for the transaction to finish and SEL to go HIGH so crosstalk on SEL
            // during the remaining controller bytes does not re-trigger InterruptHandler mid-frame
            uint32_t wait_sel_ticks = 0;
            while (!((GPIO_REG_READ(GPIO_IN1_REG) & kSEL_Bitmask) && ConfirmUnselected()))
            {
                wait_sel_ticks++;
                if (wait_sel_ticks >= 20000)
                {
                    break;
                }
            }

            // Clear any edge glitches latched while SEL was low, and read back to flush APB write buffer
            REG_WRITE(GPIO_STATUS1_W1TC_REG, REG_READ(GPIO_ACPU_INT1_REG));
            (void)REG_READ(GPIO_STATUS1_REG);

            // Resume core0
            core0_stall_end();
            return 0;
        }

        // sickle the man!
        void InstallInterrupt()
        { 
            gpio_config_t io_conf;

            io_conf.intr_type = GPIO_INTR_NEGEDGE;
            io_conf.pin_bit_mask = 1ULL << kSEL_Pin;
            io_conf.mode = GPIO_MODE_INPUT;
            io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
            io_conf.pull_up_en = GPIO_PULLUP_DISABLE; // GPIO35 is input-only: it has no internal pull-up (the console drives SEL)
            gpio_config(&io_conf);
            // Hook and routing only: the pin IRQ stays masked until main()
            // arms it after the stall and Core 1 are up (final step of the
            // boot sequence, via SetMemoryCardEmulation()).
            GPIO.pin[kSEL_Pin].int_ena = 0;

            _xt_intexc_hooks[2] = (void *)&InterruptHandler;
            intr_matrix_set(1, ETS_GPIO_INTR_SOURCE, 19);
            __sync_synchronize();
            interrupt_installed = true;
            __sync_synchronize();
        }
    } // spi
} // openmc
