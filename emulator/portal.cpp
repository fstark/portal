// The Portal machine: see portal.hpp and README.md.
#include "portal.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>

namespace portal {

// ---------------------------------------------------------------- 8259 ----

int Pic::highest(uint8_t bits) const {
    for (int i = 0; i < 8; ++i)
        if (bits & (1 << i)) return i;      // fixed priority, IR0 first
    return 8;
}

void Pic::write(int a0, uint8_t v) {
    if (!a0) {
        if (v & 0x10) {                     // ICW1
            icw1_ = v;
            icw4_ = 0;
            imr_ = 0;
            isr_ = 0;
            irr_ = (v & 0x08) ? lines_ : 0;
            read_isr_ = false;
            init_ = 2;
        } else if (v & 0x08) {              // OCW3
            if (v & 0x02) read_isr_ = v & 0x01;
        } else {                            // OCW2
            switch (v >> 5) {
            case 1: case 5: {               // non-specific EOI
                int i = highest(isr_);
                if (i < 8) isr_ &= uint8_t(~(1 << i));
                break;
            }
            case 3: case 7:                 // specific EOI
                isr_ &= uint8_t(~(1 << (v & 7)));
                break;
            default: break;
            }
        }
        return;
    }
    switch (init_) {
    case 2:                                 // ICW2
        icw2_ = v;
        init_ = !(icw1_ & 0x02) ? 3 : (icw1_ & 0x01) ? 4 : 0;
        break;
    case 3:                                 // ICW3 (cascade: not on the Portal)
        init_ = (icw1_ & 0x01) ? 4 : 0;
        break;
    case 4:                                 // ICW4
        icw4_ = v;
        init_ = 0;
        break;
    default:                                // OCW1
        imr_ = v;
    }
}

uint8_t Pic::read(int a0) const {
    return a0 ? imr_ : read_isr_ ? isr_ : irr_;
}

void Pic::line(int ir, bool level) {
    uint8_t bit = uint8_t(1 << ir);
    bool was = lines_ & bit;
    lines_ = level ? (lines_ | bit) : (lines_ & ~bit);
    if (icw1_ & 0x08) irr_ = level ? (irr_ | bit) : (irr_ & ~bit);
    else if (level && !was) irr_ |= bit;
}

bool Pic::intr() const {
    if (init_) return false;
    return highest(irr_ & ~imr_) < highest(isr_);
}

uint16_t Pic::inta() {
    int ir = highest(irr_ & ~imr_);
    if (ir == 8) {
        ir = 7;                             // spurious: IR7, nothing in service
    } else {
        uint8_t bit = uint8_t(1 << ir);
        acked_ = ir;
        if (!(icw1_ & 0x08) || !(lines_ & bit)) irr_ &= ~bit;
        if (!(icw4_ & 0x02)) isr_ |= bit;   // unless automatic EOI
    }
    uint8_t low = (icw1_ & 0x04) ? uint8_t((icw1_ & 0xE0) | ir << 2)
                                 : uint8_t((icw1_ & 0xC0) | ir << 3);
    return uint16_t(icw2_ << 8 | low);
}

// ---------------------------------------------------------------- 8257 ----

void Dma::write(int reg, uint8_t v) {
    if (reg >= 8) {
        mode_ = v;
        high_ = false;
        return;
    }
    auto set = [&](Channel& c) {
        uint16_t& r = (reg & 1) ? c.count : c.addr;
        r = high_ ? uint16_t((r & 0x00FF) | v << 8) : uint16_t((r & 0xFF00) | v);
    };
    set(ch_[reg >> 1]);
    if ((mode_ & 0x80) && (reg >> 1) == 2) set(ch_[3]);   // autoload copy
    high_ = !high_;
}

uint8_t Dma::read(int reg) {
    if (reg >= 8) {
        uint8_t s = status_;
        status_ &= 0x10;
        return s;
    }
    const Channel& c = ch_[reg >> 1];
    uint16_t r = (reg & 1) ? c.count : c.addr;
    uint8_t v = high_ ? uint8_t(r >> 8) : uint8_t(r);
    high_ = !high_;
    return v;
}

bool Dma::step(int ch, uint16_t& addr) {
    Channel& c = ch_[ch];
    addr = c.addr++;
    if (c.count & 0x3FFF) {
        --c.count;
        return false;
    }
    status_ |= uint8_t(1 << ch);
    if (ch == 2 && (mode_ & 0x80)) {
        c = ch_[3];
        status_ |= 0x10;
    } else if (mode_ & 0x40) {
        mode_ &= uint8_t(~(1 << ch));
    }
    return true;
}

// ---------------------------------------------------------------- 8253 ----

void Pit::write(int reg, uint8_t v) {
    if (reg == 3) {
        if ((v >> 6) == 3) return;          // no read-back command on the 8253
        Counter& c = c_[v >> 6];
        uint8_t rl = (v >> 4) & 3;
        if (rl == 0) {                      // latch
            c.latch = c.count;
            c.latched = true;
            return;
        }
        c.rl = rl;
        c.mode = (v >> 1) & 7;
        c.high = false;
        c.loaded = false;
        return;
    }
    Counter& c = c_[reg];
    if (c.rl == 1) {
        c.count = v;
    } else if (c.rl == 2) {
        c.count = uint16_t(v << 8);
    } else if (!c.high) {
        c.count = (c.count & 0xFF00) | v;
        c.high = true;
        return;
    } else {
        c.count = uint16_t((c.count & 0x00FF) | v << 8);
        c.high = false;
    }
    c.loaded = true;
    changed = true;
}

uint8_t Pit::read(int reg) {
    if (reg == 3) return 0xFF;
    Counter& c = c_[reg];
    uint16_t v = c.latched ? c.latch : c.count;
    uint8_t out;
    if (c.rl == 1) out = uint8_t(v);
    else if (c.rl == 2) out = uint8_t(v >> 8);
    else {
        out = c.high ? uint8_t(v >> 8) : uint8_t(v);
        c.high = !c.high;
        if (c.high) return out;
    }
    c.latched = false;
    return out;
}

uint64_t Pit::period(uint64_t cpu_hz) const {
    if (!c_[0].loaded || !c_[1].loaded) return 0;
    auto n = [](const Counter& c) { return c.count ? uint64_t(c.count) : 65536u; };
    return cpu_hz * n(c_[0]) * n(c_[1]) / kPitHz;
}

// ---------------------------------------------------------------- µPD765 --

namespace {
// Command bytes by command code (bits 4-0); 0 for an invalid command.
constexpr std::array<uint8_t, 32> kLength = {
    0, 0, 9, 3, 2, 9, 9, 2, 1, 9, 2, 0, 9, 6, 0, 3,
    0, 9, 0, 0, 0, 0, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0};
constexpr uint64_t kSeekCycles = 3000;      // fast: the clock does not matter yet
constexpr uint64_t kStepCycles = 300;
constexpr uint64_t kSectorCycles = 3000;
}  // namespace

uint8_t Fdc::status() const {
    switch (phase_) {
    case Phase::Command: return uint8_t(0x80 | (cmd_.empty() ? 0 : 0x10) | busy_);
    case Phase::Execution: return uint8_t(0x10 | busy_);
    case Phase::Result: return uint8_t(0xD0 | busy_);
    }
    return 0;
}

uint8_t Fdc::read_data() {
    if (phase_ != Phase::Result || res_.empty()) {
        m_.log("FDC: data read outside the result phase");
        return 0xFF;
    }
    int_ = false;
    uint8_t v = res_.front();
    res_.pop_front();
    if (res_.empty()) phase_ = Phase::Command;
    return v;
}

void Fdc::write_data(uint8_t v) {
    if (phase_ != Phase::Command) {
        m_.log(std::format("FDC: {:02X} written outside the command phase", v));
        return;
    }
    cmd_.push_back(v);
    uint8_t len = kLength[cmd_[0] & 0x1F];
    if (cmd_.size() >= std::max<uint8_t>(len, 1)) execute();
}

void Fdc::result(std::initializer_list<uint8_t> bytes) {
    res_.assign(bytes);
    phase_ = Phase::Result;
}

void Fdc::execute() {
    uint8_t code = cmd_[0] & 0x1F;
    if (cmd_.size() > 1) {
        unit_ = cmd_[1] & 3;
        head_ = (cmd_[1] >> 2) & 1;
    }
    switch (code) {
    case 0x03:                              // Specify
        nondma_ = cmd_[2] & 1;
        if (nondma_) m_.log("FDC: non-DMA mode asked, not emulated");
        cmd_.clear();
        return;
    case 0x04: {                            // Sense Drive Status
        const Disk& d = drives[unit_];
        uint8_t st3 = uint8_t(head_ << 2 | unit_);
        if (present[unit_]) st3 |= 0x20 | (d.write_protected ? 0x40 : 0);
        if (pcn_[unit_] == 0) st3 |= 0x10;
        cmd_.clear();
        result({st3});
        return;
    }
    case 0x07: case 0x0F: {                 // Recalibrate, Seek
        uint8_t target = code == 0x07 ? 0 : cmd_[2];
        int steps = std::abs(int(target) - int(pcn_[unit_]));
        seek_[unit_] = {target, m_.cycles() + kSeekCycles + uint64_t(steps) * kStepCycles,
                        uint8_t(head_ << 2 | unit_)};
        busy_ |= uint8_t(1 << unit_);
        cmd_.clear();
        return;
    }
    case 0x08:                              // Sense Interrupt Status
        cmd_.clear();
        if (seeks_.empty()) {
            result({0x80});
        } else {
            auto [st0, pcn] = seeks_.front();
            seeks_.pop_front();
            result({st0, pcn});
        }
        return;
    case 0x02: case 0x05: case 0x06: case 0x09: case 0x0A: case 0x0C: case 0x0D:
        phase_ = Phase::Execution;
        done_at_ = m_.cycles() + kSectorCycles;
        return;
    default:
        m_.log(std::format("FDC: command {:02X} not emulated", cmd_[0]));
        cmd_.clear();
        result({0x80});
    }
}

void Fdc::tick(uint64_t now) {
    if (busy_) {
        for (int u = 0; u < 4; ++u) {
            if (!(busy_ & (1 << u)) || now < seek_[u].at) continue;
            busy_ &= uint8_t(~(1 << u));
            pcn_[u] = seek_[u].target;
            uint8_t st0 = uint8_t(0x20 | seek_[u].unit_head);
            if (!present[u]) st0 |= 0x48;   // abnormal, not ready
            seeks_.emplace_back(st0, pcn_[u]);
        }
    }
    if (phase_ == Phase::Execution && now >= done_at_) finish();
}

void Fdc::finish() {
    uint8_t code = cmd_[0] & 0x1F;
    switch (code) {
    case 0x05: case 0x09: rw_sectors(true); break;
    case 0x02: case 0x06: case 0x0C: rw_sectors(false); break;
    case 0x0A:                              // Read ID
        if (present[unit_]) result({st0(0), 0, 0, pcn_[unit_], uint8_t(head_), 1, 1});
        else result({uint8_t(st0(1) | 0x08), 0, 0, 0, 0, 0, 0});
        break;
    case 0x0D: format(); break;
    }
    cmd_.clear();
    int_ = true;
}

void Fdc::rw_sectors(bool write) {
    uint8_t c = cmd_[2], h = cmd_[3], r = cmd_[4], n = cmd_[5], eot = cmd_[6];
    if (!present[unit_]) {
        result({uint8_t(st0(1) | 0x08), 0, 0, c, h, r, n});
        return;
    }
    Disk& d = drives[unit_];
    if (write && d.write_protected) {
        result({st0(1), 0x02, 0, c, h, r, n});
        return;
    }
    int track = pcn_[unit_];
    for (;;) {
        uint8_t* s = (c == track && head_ == 0 && h == 0 && n == 1) ? d.sector(track, r)
                                                                    : nullptr;
        if (!s) {
            result({st0(1), 0x04, uint8_t(c != track ? 0x10 : 0), c, h, r, n});
            return;
        }
        if (!m_.dma.enabled(0)) {
            result({st0(1), 0x10, 0, c, h, r, n});    // overrun
            return;
        }
        bool tc = false;
        int kind = m_.dma.kind(0);
        for (int i = 0; i < d.size && !tc; ++i) {
            uint16_t a;
            tc = m_.dma.step(0, a);
            if (write) {
                if (kind == 2) s[i] = m_.cpu.mem[a];
            } else if (kind == 1) {
                m_.write_mem(a, s[i]);
            }
        }
        if (write) d.dirty = true;
        if (tc) {
            if (r == eot) { ++c; r = 1; } else { ++r; }
            result({st0(0), 0, 0, c, h, r, n});
            return;
        }
        if (r == eot) {
            result({st0(1), 0x80, 0, uint8_t(c + 1), h, 1, n});   // end of cylinder
            return;
        }
        ++r;
    }
}

void Fdc::format() {
    uint8_t n = cmd_[2], sc = cmd_[3], fill = cmd_[5];
    if (!present[unit_] || drives[unit_].write_protected) {
        result({uint8_t(st0(1) | (present[unit_] ? 0 : 0x08)), 0x02, 0, 0, 0, 0, n});
        return;
    }
    Disk& d = drives[unit_];
    std::array<uint8_t, 4> id{};
    for (int k = 0; k < sc; ++k) {
        bool tc = false;
        for (auto& b : id) {
            uint16_t a;
            tc = m_.dma.step(0, a);
            b = m_.cpu.mem[a];
        }
        if (uint8_t* s = d.sector(pcn_[unit_], id[2]); s && id[3] == 1 && head_ == 0)
            std::memset(s, fill, size_t(d.size));
        if (tc) break;
    }
    d.dirty = true;
    result({st0(0), 0, 0, id[0], id[1], id[2], id[3]});
}

void Fdc::reset() {
    phase_ = Phase::Command;
    cmd_.clear();
    res_.clear();
    seeks_.clear();
    busy_ = 0;
    int_ = false;
    nondma_ = false;
}

// ---------------------------------------------------------------- machine --

Machine::Machine(std::span<const uint8_t> rom) : rom_(rom.begin(), rom.end()) {
    rom_.resize(0x800, 0xFF);
    cpu.in = in_port;
    cpu.out = out_port;
    cpu.inta = inta;
    cpu.ctx = this;
    reset();
}

void Machine::reset() {
    std::memset(cpu.mem, 0, sizeof cpu.mem);
    under_.fill(0);
    rom_in_ = false;
    i8085_reset(&cpu);
    cpu.intr = 0;
    cpu.rst = 0;
    bank(true);
    pic = Pic{};
    dma = Dma{};
    pit = Pit{};
    tick_period_ = 0;
    tick_ = false;
    fdc.reset();
    disp_.fill(' ');
    keys_.clear();
    key_ready_ = false;
    printer_out_ = 0;
    printer_took_ = false;
    held = false;
    printed.clear();
    serial.clear();
    last_mask_ = cpu.mask;
}

// SOD low maps the ROM at 0000h-07FFh, over the RAM; high, RAM only.
// Writes while the ROM is in go to the ROM's copy and are lost.
void Machine::bank(bool rom_in) {
    if (rom_in == rom_in_) return;
    if (rom_in) {
        std::memcpy(under_.data(), cpu.mem, under_.size());
        std::memcpy(cpu.mem, rom_.data(), 0x800);
    } else {
        std::memcpy(cpu.mem, under_.data(), under_.size());
    }
    rom_in_ = rom_in;
}

void Machine::write_mem(uint16_t a, uint8_t v) {
    if (rom_in_ && a < 0x800) under_[a] = v;
    else cpu.mem[a] = v;
}

void Machine::run(uint64_t cycles) {
    uint64_t end = cpu.cycles + cycles;
    while (cpu.cycles < end) {
        if (pit.changed) {
            pit.changed = false;
            tick_period_ = pit.period(kCpuHz);
            next_tick_ = cpu.cycles + tick_period_;
        }
        if (tick_period_ && cpu.cycles >= next_tick_) {
            tick_ = true;
            next_tick_ += tick_period_;
        }
        fdc.tick(cpu.cycles);
        pic.line(kFdcIr, fdc.intr());
        pic.line(kTimerIr, tick_);
        cpu.intr = pic.intr();
        i8085_step(&cpu);
        if (bool(cpu.sod) == rom_in_) bank(!cpu.sod);
        if (cpu.mask != last_mask_) {
            log(std::format("SIM: RST masks {:X} at {:04X}", cpu.mask, cpu.pc));
            last_mask_ = cpu.mask;
        }
    }
}

void Machine::key(uint8_t ascii) { keys_.push_back(ascii); }

std::string Machine::display() const {
    std::string s(disp_.begin(), disp_.end());
    for (char& ch : s)
        if (uint8_t(ch) < 0x20 || uint8_t(ch) > 0x7E) ch = '?';
    return s;
}

void Machine::log(const std::string& line) {
    log_ += std::format("{:>12} {}\n", cpu.cycles, line);
}

std::string Machine::take_log() {
    std::string s;
    s.swap(log_);
    return s;
}

uint8_t Machine::in_port(void* ctx, uint8_t port) {
    auto& m = *static_cast<Machine*>(ctx);
    switch (port) {
    case 0x10: {                            // the status: 42H at rest (probe.asm)
        if (!m.key_ready_ && !m.keys_.empty()) {
            m.key_ = m.keys_.front();
            m.keys_.pop_front();
            m.key_ready_ = true;
        }
        // bit 0 a key is there; 1 no key down; 6 the printer ready; 7
        // the printer took the character strobed, until read once (a guess)
        uint8_t v = uint8_t(0x40 | (m.printer_took_ ? 0x80 : 0) | (m.held ? 0 : 0x02) |
                            (m.key_ready_ ? 1 : 0));
        m.printer_took_ = false;
        return v;
    }
    case 0x11:                              // its code; reading takes it
        m.key_ready_ = false;
        return m.key_;
    case 0x50: return m.fdc.status();
    case 0x51: return m.fdc.read_data();
    case 0x60: case 0x61: return m.pic.read(port & 1);
    case 0x70: case 0x71: case 0x72: case 0x73: return m.pit.read(port & 3);
    default:
        if (port >= 0x40 && port <= 0x48) return m.dma.read(port - 0x40);
    }
    int& seen = m.unknown_[port + 256];
    if (seen++ < 3) m.log(std::format("IN {:02X} at {:04X}", port, uint16_t(m.cpu.pc - 2)));
    return 0xFF;
}

void Machine::out_port(void* ctx, uint8_t port, uint8_t v) {
    auto& m = *static_cast<Machine*>(ctx);
    if (port >= 0x80 && port <= 0x9F) {
        m.disp_[size_t(0x9F - port)] = char(v);
        return;
    }
    switch (port) {
    case 0x10:                              // the printer: a character, bit 7 its strobe
        if ((m.printer_out_ & 0x80) && !(v & 0x80)) {
            m.printed += char(v & 0x7F);
            m.printer_took_ = true;
        }
        m.printer_out_ = v;
        return;
    case 0x00:                              // the serial line's data (IMP.O, TELECOM.O): seen
        m.serial += char(v);
        return;
    case 0x11:
        if (v != m.kbd_out) m.log(std::format("OUT 11 = {:02X}", v));
        m.kbd_out = v;
        return;
    case 0x51: m.fdc.write_data(v); return;
    case 0x70: case 0x71: case 0x72: case 0x73: m.pit.write(port & 3, v); return;
    case 0x60: case 0x61: {
        uint8_t was = m.pic.mask();
        m.pic.write(port & 1, v);
        if (m.pic.mask() != was) m.log(std::format("8259: mask {:02X}", m.pic.mask()));
        return;
    }
    default:
        if (port >= 0x40 && port <= 0x48) {
            m.dma.write(port - 0x40, v);
            return;
        }
    }
    int& seen = m.unknown_[port];
    if (seen++ < 3)
        m.log(std::format("OUT {:02X} = {:02X} at {:04X}", port, v, uint16_t(m.cpu.pc - 2)));
}

uint16_t Machine::inta(void* ctx) {
    auto& m = *static_cast<Machine*>(ctx);
    uint16_t a = m.pic.inta();
    if (m.pic.acked() == kTimerIr) m.tick_ = false;
    return a;
}

}  // namespace portal
