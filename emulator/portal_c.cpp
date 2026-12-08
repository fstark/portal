// The C interface (portal_c.h).
#include "portal_c.h"

#include <cstring>
#include <string>

#include "portal.hpp"

struct portal_t {
    portal::Machine m;
    std::string log;
    std::string printed;
    std::string serial;
};

extern "C" {

portal_t *portal_new(const uint8_t *rom, size_t size) {
    return new portal_t{portal::Machine({rom, size}), {}, {}, {}};
}

void portal_free(portal_t *p) { delete p; }

void portal_reset(portal_t *p) { p->m.reset(); }

int portal_insert(portal_t *p, int drive, const uint8_t *data, size_t size, int write_protected) {
    if (drive < 0 || drive > 3) return -1;
    auto &fdc = p->m.fdc;
    if (!data) {
        fdc.present[size_t(drive)] = false;
        fdc.drives[size_t(drive)] = {};
        return 0;
    }
    if (!portal::Disk::fits(size)) return -1;
    portal::Disk d;
    d.data.assign(data, data + size);
    d.write_protected = write_protected != 0;
    fdc.drives[size_t(drive)] = std::move(d);
    fdc.present[size_t(drive)] = true;
    return 0;
}

const uint8_t *portal_disk(portal_t *p, int drive, size_t *size) {
    if (drive < 0 || drive > 3 || !p->m.fdc.present[size_t(drive)]) {
        *size = 0;
        return nullptr;
    }
    const auto &d = p->m.fdc.drives[size_t(drive)];
    *size = d.data.size();
    return d.data.data();
}

void portal_run(portal_t *p, uint64_t cycles) { p->m.run(cycles); }

void portal_key(portal_t *p, uint8_t ascii) { p->m.key(ascii); }
void portal_hold(portal_t *p, int held) { p->m.held = held != 0; }

void portal_display(portal_t *p, char *out) {
    std::string s = p->m.display();
    std::memcpy(out, s.data(), 32);
    out[32] = 0;
}

const char *portal_log(portal_t *p) {
    p->log = p->m.take_log();
    return p->log.c_str();
}

uint64_t portal_cycles(portal_t *p) { return p->m.cycles(); }

const char *portal_printed(portal_t *p, size_t *size) {
    p->printed.swap(p->m.printed);
    p->m.printed.clear();
    *size = p->printed.size();
    return p->printed.data();
}

const char *portal_serial(portal_t *p, size_t *size) {
    p->serial.swap(p->m.serial);
    p->m.serial.clear();
    *size = p->serial.size();
    return p->serial.data();
}

void *portal_cpu(portal_t *p) { return &p->m.cpu; }

}  // extern "C"
