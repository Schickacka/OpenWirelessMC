#ifndef SIO_MEMORY_CARD_H
#define SIO_MEMORY_CARD_H

#include <stdint.h>

namespace openmc
{
    namespace sio
    {
        namespace memory_card
        {

            // Implement actual bit manipulation later
            // Need more info on flag bits.
            enum Flags : uint8_t
            {
                kDirectoryUnread = 0x08, // Initial power on value
                kDirectoryRead = 0x00    // Cleared after good MC Write
                                         // (test write sector 3F = 0x1F80) offset
            };

            enum Commands : uint8_t
            {
                kAccess = 0x81, // Memory Card Select
                kFastRead = 0x42, // 'B' Fast / Long Read Command
                kRead = 0x52,   // Read Command
                kGetID = 0x53,  // Get ID Command
                kWrite = 0x57,  // Write Command
                kNone = 0x00,   // No command, idle state
                kError = 0xFF,  // Bad command

                // https://gitlab.com/chriz2600/ps1-game-id-transmission
                // PS1 Game ID transmisson (MemCard PRO / PS1Digital)
                // To-do: Some commands may require ACK skip behavior?
                // To-do: Consider disabling some commands/implementations as non-applicable
                kPing = 0x20,            // Ping Command
                kGameID = 0x21,          // GAMEID
                // 0x22..0x26 are MMCE channel/card-management commands.
                // They are intentionally NOT accepted by this firmware: answering 0x20
                // ("success") without switching anything made the console believe the
                // card had changed. See CORRECOES-v1.4.md (C6). They now fall through
                // to the unsupported-command path (idle/high-Z), which is honest.
                kPreviousChannel = 0x22, // reserved (not implemented)
                kNextChannel = 0x23,     // reserved (not implemented)
                kPreviousCard = 0x24,    // reserved (not implemented)
                kNextCard = 0x25,        // reserved (not implemented)
                kGetCardName = 0x26,     // reserved (not implemented)
                kReset = 0x27            // MMCE Reset
            };

            enum Responses : uint8_t
            {
                kIdleHighZ = 0xFF,           // High default state
                kDummy = 0x00,               // Filler Data
                kID1 = 0x5A,                 // Memory Card ID1
                kID2 = 0x5D,                 // Memory Card ID2
                kCommandAcknowledge1 = 0x5C, // Command Acknowledge 1
                kCommandAcknowledge2 = 0x5D, // Command Acknowledge 2
                kGoodReadWrite = 0x47,       // Good Read/Write
                kBadChecksum = 0x4E,         // Bad Checksum during Write
                kBadSector = 0xFF,           // Bad Memory Card Sector
                                             // https://gitlab.com/chriz2600/ps1-game-id-transmission
                                             // PS1 Game ID transmisson (MemCard PRO / PS1Digital)
                kSuccess = 0x20,             // Success
                kCardPresent = 0x27,         // Card Present
                kReserved = 0x00,            // Reserved
                kTerminationSignal = 0xFF    // Termination Signal

            };

            extern uint8_t memory_card_ram[131072];

            // Per-sector change counter. Only the SIO core (Commit) writes it; the storage task compares it
            // against the version it last saved to the SD card, so it can write only the sectors that changed
            // and never loses a write that happens while a flush is in progress.
            extern uint16_t sector_version[1024];

            extern uint8_t flag;
            extern uint16_t sector;

            extern uint8_t game_id[256];
            extern uint8_t game_id_length;
            extern volatile bool game_id_updated;
            // Monotonic generation: incremented by Core 1 on every GameID
            // publication, after the buffer and its NUL are fully written.
            // Core 0 snapshots it around the copy so a transmission that
            // lands mid-copy is detected by generation mismatch instead of
            // trusting the boolean flag alone.
            extern volatile uint32_t game_id_generation;
            // Monotonic generation: incremented by Core 1 in Commit() for
            // every sector change, before committed_to_storage is cleared.
            // Lets FlushPending tell "a write landed during the flush" from
            // "still quiet" without a permanent-pending false positive.
            extern volatile uint32_t commit_generation;

            extern uint64_t volatile last_tick;
            extern uint64_t volatile last_write_tick;
            extern bool committed_to_storage;
            extern bool skip_ack;

            struct McTraceEntry
            {
                uint32_t event_tick;
                uint8_t addr;
                uint8_t cmd;
                uint8_t flag_sent;
                uint8_t status;
                uint8_t abort_reason;
                uint16_t ticks;
                uint16_t sector;
                uint8_t chk_in;
                uint8_t chk_out;
            };

            extern McTraceEntry trace_ring[32];
            extern volatile uint32_t trace_write_idx;
            extern volatile uint32_t trace_read_idx;
            extern volatile uint32_t pad_poll_count;
            extern volatile uint32_t abort_byte0_count;

            void Commit();
            void GoIdle();
            uint8_t ProcessEvents(uint8_t);
            uint8_t TickReadCommand(uint8_t &DataIn);
            uint8_t TickWriteCommand(uint8_t &DataIn);

            // https://gitlab.com/chriz2600/ps1-game-id-transmission
            // PS1 Game ID transmisson (MemCard PRO / PS1Digital)
            uint8_t TickGameIDCommand(uint8_t &DataIn);
            uint8_t TickPingCommand(uint8_t &DataIn);
            uint8_t TickGetIDCommand(uint8_t &DataIn);
            uint8_t TickResetCommand(uint8_t &DataIn);
        } // namespace memory_card

    } //namespace sio

} // namespace openmc

#endif //SIO_MEMORY_CARD_H