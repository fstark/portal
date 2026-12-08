/* Intel 8085 CPU core with 64 KB of flat RAM.
 *
 * Executes every 8085 opcode, including the undocumented ones (DSUB, ARHL,
 * RDEL, LDHI, LDSI, RSTV, SHLX, LHLX, JNK, JK), and counts T-states.
 * Driven from Python through ctypes (emulator/i8085/cpu.py), so the struct
 * layout below is mirrored there: change both together.
 *
 * Flag register: S Z K AC 0 P V CY (bit 7 to bit 0). S, Z, AC, P and CY are
 * documented by Intel and implemented exactly. V and K are not documented;
 * they follow the reverse-engineered descriptions and are best effort. The
 * PC-1211 code does not branch on them (no JK, JNK, RSTV).
 *
 * Interrupts: TRAP, RST 7.5, 6.5, 5.5 (masked by SIM) and INTR (through
 * `inta`), in that priority, taken between instructions when enabled;
 * taking one disables interrupts and wakes a HLT.
 */
#ifndef I8085_H
#define I8085_H

#include <stdint.h>

enum {
    F_CY = 0x01, F_V = 0x02, F_P = 0x04, F_AC = 0x10,
    F_K = 0x20, F_Z = 0x40, F_S = 0x80
};

/* Why i8085_run returned. */
enum {
    I8085_STOP_PC = 0,      /* reached stop_pc (before executing it) */
    I8085_STOP_HALT = 1,    /* executed HLT */
    I8085_STOP_CYCLES = 2   /* cycle budget exhausted */
};

typedef uint8_t (*i8085_in_fn)(void *ctx, uint8_t port);
typedef void (*i8085_out_fn)(void *ctx, uint8_t port, uint8_t value);
/* INTR acknowledged: the address the interrupting device has the CPU call
 * (an 8259 in 8085 mode supplies CALL and its two address bytes). */
typedef uint16_t (*i8085_inta_fn)(void *ctx);

/* The interrupt lines in `rst`: levels the host sets and clears, except
 * RST 7.5 and TRAP, edges the core latches (it clears them when taken). */
enum { I8085_RST55 = 0x01, I8085_RST65 = 0x02, I8085_RST75 = 0x04, I8085_TRAP = 0x08 };

typedef struct i8085 {
    uint8_t mem[65536];
    uint16_t pc, sp;
    uint8_t a, f, b, c, d, e, h, l;
    uint8_t ie;             /* interrupt enable flip-flop */
    uint8_t mask;           /* SIM mask bits: M5.5 M6.5 M7.5 in bits 0-2 */
    uint8_t sod;            /* serial output latch */
    uint8_t halted;
    uint64_t cycles;        /* T-states since reset */
    i8085_in_fn in;         /* NULL: IN reads FFH */
    i8085_out_fn out;       /* NULL: OUT is ignored */
    void *ctx;
    uint8_t intr;           /* INTR line, a level */
    uint8_t rst;            /* RST 5.5 6.5 7.5 and TRAP (I8085_RST55 ...) */
    uint8_t ei_delay;       /* EI: interrupts accepted after the next instruction */
    i8085_inta_fn inta;     /* NULL: INTR is never taken */
} i8085;

void i8085_reset(i8085 *cpu);          /* registers only; memory is kept */
int i8085_step(i8085 *cpu);            /* one instruction; returns T-states */
int i8085_run(i8085 *cpu, uint64_t max_cycles, int32_t stop_pc);
                                        /* stop_pc < 0: no stop address */
#endif
