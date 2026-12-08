// The R2E/CCMC Micral Portal, headless: the 8085 (portal/emu), the boot ROM
// banked by SOD, 64 KB of RAM, the 8259 interrupt controller, the 8257 DMA
// controller, the µPD765 floppy controller and its drives, the KR3600
// keyboard and the 32-character DL1416T display. What is known of the
// hardware is in ../docs/ports.md; ports nobody answers are logged.
#pragma once

#include <array>
#include <cstdint>
#include <deque>
#include <map>
#include <span>
#include <string>
#include <vector>

extern "C" {
#include "i8085.h"
}

namespace portal {

inline constexpr uint64_t kCpuHz = 3'000'000;  // a choice: ../docs/ports.md
inline constexpr uint64_t kPitHz = 1'000'000;  // the 8253's clock: a guess

// The 8259A, single, in 8085 mode: it answers INTA with a CALL.
class Pic {
public:
    void write(int a0, uint8_t v);
    uint8_t read(int a0) const;
    void line(int ir, bool level);      // an IR input
    bool intr() const;                  // the INT output
    uint16_t inta();                    // acknowledge: the address called
    uint8_t mask() const { return imr_; }
    int acked() const { return acked_; }    // the IR the last INTA took

private:
    int highest(uint8_t bits) const;
    uint8_t icw1_ = 0, icw2_ = 0, icw4_ = 0, imr_ = 0xFF, irr_ = 0, isr_ = 0;
    uint8_t lines_ = 0;
    int init_ = 0;                      // ICW bytes still expected
    bool read_isr_ = false;
    int acked_ = 7;
};

// The 8253: three counters, as rates. Counter 0 counts a clock of
// kPitHz, counter 1 counts counter 0's output, and counter 1's output
// interrupts on IR7 (../docs/ports.md: a guess). Counter 2 is not wired.
class Pit {
public:
    void write(int reg, uint8_t v);
    uint8_t read(int reg);
    // T-states between two IR7 requests at a CPU clock of cpu_hz; 0 off.
    uint64_t period(uint64_t cpu_hz) const;
    bool changed = false;               // a counter was loaded

private:
    struct Counter {
        uint16_t count = 0, latch = 0;
        uint8_t rl = 3, mode = 0;
        bool loaded = false, high = false, latched = false;
    };
    std::array<Counter, 3> c_{};
};

// The 8257: four channels, the mode register, the status register.
class Dma {
public:
    void write(int reg, uint8_t v);
    uint8_t read(int reg);
    bool enabled(int ch) const { return mode_ & (1 << ch); }
    int kind(int ch) const { return ch_[ch].count >> 14; }   // 1 write memory, 2 read
    // One transfer on a channel; true when it was the last (TC).
    bool step(int ch, uint16_t& addr);

private:
    struct Channel { uint16_t addr = 0, count = 0; };
    std::array<Channel, 4> ch_{};
    uint8_t mode_ = 0, status_ = 0;
    bool high_ = false;                 // the first/last flip-flop
};

// A drive's disk: raw sectors, single sided, in track and sector order,
// as hxcfe's RAW_LOADER writes them: only the tracks the disk has, so a
// sector past the end of the data is not found, as on an unformatted track.
struct Disk {
    // Whether an image of this size can be a Portal disk: whole sectors,
    // 40 tracks at most.
    static bool fits(size_t bytes) { return bytes > 0 && bytes % 256 == 0 && bytes <= 40 * 16 * 256; }
    std::vector<uint8_t> data;
    int tracks = 40, sectors = 16, size = 256;
    bool write_protected = false;
    bool dirty = false;
    uint8_t* sector(int track, int r) {
        if (track < 0 || track >= tracks || r < 1 || r > sectors) return nullptr;
        size_t at = (size_t(track) * sectors + (r - 1)) * size;
        return at + size <= data.size() ? &data[at] : nullptr;
    }
};

class Machine;

// The µPD765 with four drives. Commands complete after a short delay;
// data moves through DMA channel 0.
class Fdc {
public:
    explicit Fdc(Machine& m) : m_(m) {}
    uint8_t status() const;
    uint8_t read_data();
    void write_data(uint8_t v);
    void tick(uint64_t now);
    void reset();
    bool intr() const { return int_ || !seeks_.empty(); }
    std::array<Disk, 4> drives;
    std::array<bool, 4> present{};

private:
    void execute();
    void finish();
    void rw_sectors(bool write);
    void format();
    void result(std::initializer_list<uint8_t> bytes);
    uint8_t st0(int ic) const { return uint8_t(ic << 6 | head_ << 2 | unit_); }

    Machine& m_;
    enum class Phase { Command, Execution, Result } phase_ = Phase::Command;
    std::vector<uint8_t> cmd_;
    std::deque<uint8_t> res_;
    std::deque<std::pair<uint8_t, uint8_t>> seeks_;   // ST0, PCN for Sense Interrupt
    std::array<uint8_t, 4> pcn_{};
    struct Seek { uint8_t target = 0; uint64_t at = 0; uint8_t unit_head = 0; };
    std::array<Seek, 4> seek_{};
    uint8_t busy_ = 0;                  // drives seeking (MSR bits 0-3)
    uint64_t done_at_ = 0;
    int unit_ = 0, head_ = 0;
    bool int_ = false;
    bool nondma_ = false;
};

class Machine {
public:
    explicit Machine(std::span<const uint8_t> rom);
    Machine(const Machine&) = delete;       // the CPU and the FDC point back at it
    Machine& operator=(const Machine&) = delete;
    void reset();
    void run(uint64_t cycles);          // at least this many T-states
    void key(uint8_t ascii);            // a key typed on the keyboard
    std::string display() const;        // the 32 characters, ? for the undefined
    const std::array<char, 32>& cells() const { return disp_; }  // as written
    std::string take_log();             // what was logged since last time
    uint64_t cycles() const { return cpu.cycles; }
    void log(const std::string& line);
    void write_mem(uint16_t a, uint8_t v);  // as a DMA write: RAM, even under the ROM

    i8085 cpu{};
    Pic pic;
    Dma dma;
    Fdc fdc{*this};
    Pit pit;
    uint8_t kbd_out = 0;                // last OUT 11h
    bool held = false;                  // a key is down (port 10H bit 1 clear)
    std::string printed;                // what the printer received
    std::string serial;                 // what was sent on port 00H (the serial line)

    static constexpr int kFdcIr = 6;
    static constexpr int kTimerIr = 7;

private:
    static uint8_t in_port(void* ctx, uint8_t port);
    static void out_port(void* ctx, uint8_t port, uint8_t v);
    static uint16_t inta(void* ctx);
    void bank(bool rom_in);

    std::vector<uint8_t> rom_;
    std::array<uint8_t, 0x800> under_{};    // the RAM the ROM hides
    bool rom_in_ = false;
    std::array<char, 32> disp_{};
    std::deque<uint8_t> keys_;
    bool key_ready_ = false;
    uint8_t printer_out_ = 0;           // last OUT 10h
    bool printer_took_ = false;         // port 10H bit 7
    uint8_t key_ = 0;
    std::map<int, int> unknown_;        // port (IN: +256) -> times seen
    std::string log_;
    uint8_t last_mask_ = 0xFF;
    uint64_t tick_period_ = 0, next_tick_ = 0;
    bool tick_ = false;                 // the timer's request, until acknowledged
};

}  // namespace portal
