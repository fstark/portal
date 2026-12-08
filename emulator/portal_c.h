/* A C interface to the Portal machine (portal.hpp), for the Python tests
 * (ctypes) and anything else that is not C++. */
#ifndef PORTAL_C_H
#define PORTAL_C_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct portal_t portal_t;

portal_t *portal_new(const uint8_t *rom, size_t size);
void portal_free(portal_t *p);
void portal_reset(portal_t *p);
/* A raw single-sided image (16 sectors of 256 bytes a track, 40 tracks at
 * most) in drive 0-3; NULL takes the disk out. -1 for a bad drive or size. */
int portal_insert(portal_t *p, int drive, const uint8_t *data, size_t size, int write_protected);
/* The disk's bytes as they are now (written sectors included). */
const uint8_t *portal_disk(portal_t *p, int drive, size_t *size);
void portal_run(portal_t *p, uint64_t cycles);
void portal_key(portal_t *p, uint8_t ascii);
/* A key held down (1) or none (0): port 10H bit 1. */
void portal_hold(portal_t *p, int held);
/* The 32 characters shown, NUL-terminated, into out[33]. */
void portal_display(portal_t *p, char *out);
/* What was logged since the last call (unknown ports, ...); valid until the next call. */
const char *portal_log(portal_t *p);
uint64_t portal_cycles(portal_t *p);
/* The bytes printed since the last call, NULs included: *size of them;
 * valid until the next call. */
const char *portal_printed(portal_t *p, size_t *size);
/* The bytes sent on port 00H (the serial line) since the last call: *size
 * of them; valid until the next call. */
const char *portal_serial(portal_t *p, size_t *size);
/* The CPU: registers, memory (emulator/i8085/i8085.h). */
void *portal_cpu(portal_t *p);

#ifdef __cplusplus
}
#endif
#endif
