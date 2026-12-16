#ifndef SIO_H
#define SIO_H

#include <stdint.h>

namespace openmc
{
    namespace sio
    {
        enum PS1_SIOCommands : uint8_t
        {
            Idle = 0x00,
            PAD_Access = 0x01,
            TTY_Access = 0x09,
            NY_Access = 0x21,
            MC_Access = 0x81,
            Wait = 0xFE,  // Piggy back SIO command/variable
            Ignore = 0xFF // To ignore or wait for incoming commands
        };

        extern uint8_t current_command;
        extern uint64_t event_ticks;

        extern bool memory_card_enabled;
        // Core 0's intent, mirrored for Core 1: the SPI handler tail must
        // not re-enable SPI when emulation was just disabled, even if the
        // disable landed while a transaction was in flight.
        extern volatile bool desired_memory_card_enabled;
        // Set by main() from start_app_cpu()'s return value; exposed in
        // /api/status so a failed Core 1 start is never reported as online.
        extern bool core1_online;
        extern bool pad_enabled;
        extern bool net_yaroze_enabled;

        void GoIdle();
        void Init();
        void ProcessEvents();
        void TickEventCounter();
        void SetMemoryCardEmulation(bool enable);
    } // namespace sio
} // namespace openmc

#endif // SIO_H