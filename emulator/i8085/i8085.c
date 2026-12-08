/* Intel 8085 CPU core. See i8085.h. */
#include "i8085.h"

/* ---- memory and register-pair helpers ---------------------------------- */

#define RD(a)      (cpu->mem[(uint16_t)(a)])
#define WR(a, v)   (cpu->mem[(uint16_t)(a)] = (uint8_t)(v))
#define BC         ((uint16_t)(cpu->b << 8 | cpu->c))
#define DE         ((uint16_t)(cpu->d << 8 | cpu->e))
#define HL         ((uint16_t)(cpu->h << 8 | cpu->l))
#define SET_BC(v)  (cpu->b = (uint8_t)((v) >> 8), cpu->c = (uint8_t)(v))
#define SET_DE(v)  (cpu->d = (uint8_t)((v) >> 8), cpu->e = (uint8_t)(v))
#define SET_HL(v)  (cpu->h = (uint8_t)((v) >> 8), cpu->l = (uint8_t)(v))

static uint8_t fetch8(i8085 *cpu) { return RD(cpu->pc++); }

static uint16_t fetch16(i8085 *cpu)
{
    uint16_t lo = RD(cpu->pc++);
    return (uint16_t)(lo | RD(cpu->pc++) << 8);
}

static uint16_t rd16(i8085 *cpu, uint16_t a)
{
    return (uint16_t)(RD(a) | RD(a + 1) << 8);
}

static void wr16(i8085 *cpu, uint16_t a, uint16_t v)
{
    WR(a, v & 0xFF);
    WR(a + 1, v >> 8);
}

static void push(i8085 *cpu, uint16_t v)
{
    cpu->sp -= 2;
    wr16(cpu, cpu->sp, v);
}

static uint16_t pop(i8085 *cpu)
{
    uint16_t v = rd16(cpu, cpu->sp);
    cpu->sp += 2;
    return v;
}

/* Register by 3-bit code: B C D E H L M A. */
static uint8_t get_r(i8085 *cpu, int r)
{
    switch (r) {
    case 0: return cpu->b;
    case 1: return cpu->c;
    case 2: return cpu->d;
    case 3: return cpu->e;
    case 4: return cpu->h;
    case 5: return cpu->l;
    case 6: return RD(HL);
    default: return cpu->a;
    }
}

static void set_r(i8085 *cpu, int r, uint8_t v)
{
    switch (r) {
    case 0: cpu->b = v; break;
    case 1: cpu->c = v; break;
    case 2: cpu->d = v; break;
    case 3: cpu->e = v; break;
    case 4: cpu->h = v; break;
    case 5: cpu->l = v; break;
    case 6: WR(HL, v); break;
    default: cpu->a = v; break;
    }
}

/* ---- flags ------------------------------------------------------------- */

static uint8_t szp(uint8_t r)
{
    uint8_t f = r & F_S;
    if (r == 0) f |= F_Z;
    if (!__builtin_parity(r)) f |= F_P;
    return f;
}

/* V: signed overflow. K: S xor V, i.e. "signed result below zero" (best
 * effort, see i8085.h). */
static uint8_t vk(uint8_t f, int overflow)
{
    if (overflow) f |= F_V;
    if (!!(f & F_S) != !!overflow) f |= F_K;
    return f;
}

static uint8_t alu_add(i8085 *cpu, uint8_t a, uint8_t v, int cin)
{
    unsigned r = a + v + cin;
    uint8_t f = szp((uint8_t)r);
    if (r > 0xFF) f |= F_CY;
    if ((a & 0xF) + (v & 0xF) + cin > 0xF) f |= F_AC;
    cpu->f = vk(f, (~(a ^ v) & (a ^ r) & 0x80) != 0);
    return (uint8_t)r;
}

/* Subtract as the 8080/8085 does: A + ~v + !borrow, with CY inverted
 * (CY = borrow) and AC the uninverted carry out of bit 3. */
static uint8_t alu_sub(i8085 *cpu, uint8_t a, uint8_t v, int bin)
{
    unsigned r = (unsigned)a - v - bin;
    uint8_t f = szp((uint8_t)r);
    if (r > 0xFF) f |= F_CY;
    if ((a & 0xF) + (~v & 0xF) + !bin > 0xF) f |= F_AC;
    cpu->f = vk(f, ((a ^ v) & (a ^ r) & 0x80) != 0);
    return (uint8_t)r;
}

/* The ALU group 80H-BFH and the immediate group C6H-FEH. */
static void alu_op(i8085 *cpu, int op, uint8_t v)
{
    int cy = cpu->f & F_CY;
    switch (op) {
    case 0: cpu->a = alu_add(cpu, cpu->a, v, 0); break;            /* ADD */
    case 1: cpu->a = alu_add(cpu, cpu->a, v, cy); break;           /* ADC */
    case 2: cpu->a = alu_sub(cpu, cpu->a, v, 0); break;            /* SUB */
    case 3: cpu->a = alu_sub(cpu, cpu->a, v, cy); break;           /* SBB */
    case 4: cpu->a &= v; cpu->f = szp(cpu->a) | F_AC; break;       /* ANA */
    case 5: cpu->a ^= v; cpu->f = szp(cpu->a); break;              /* XRA */
    case 6: cpu->a |= v; cpu->f = szp(cpu->a); break;              /* ORA */
    default: (void)alu_sub(cpu, cpu->a, v, 0); break;              /* CMP */
    }
}

/* INR/DCR: CY unaffected. */
static uint8_t inr(i8085 *cpu, uint8_t v)
{
    uint8_t r = (uint8_t)(v + 1);
    uint8_t f = szp(r) | (cpu->f & F_CY);
    if ((r & 0xF) == 0) f |= F_AC;
    cpu->f = vk(f, r == 0x80);
    return r;
}

static uint8_t dcr(i8085 *cpu, uint8_t v)
{
    uint8_t r = (uint8_t)(v - 1);
    uint8_t f = szp(r) | (cpu->f & F_CY);
    if ((v & 0xF) != 0) f |= F_AC;
    cpu->f = vk(f, r == 0x7F);
    return r;
}

static void daa(i8085 *cpu)
{
    uint8_t a = cpu->a, corr = 0;
    int cy = cpu->f & F_CY;
    if ((a & 0xF) > 9 || (cpu->f & F_AC)) corr |= 0x06;
    if (a > 0x99 || cy) { corr |= 0x60; cy = 1; }
    cpu->a = alu_add(cpu, a, corr, 0);
    cpu->f = (uint8_t)((cpu->f & ~F_CY) | (cy ? F_CY : 0));
}

static int cond(i8085 *cpu, int cc)
{
    switch (cc) {
    case 0: return !(cpu->f & F_Z);     /* NZ */
    case 1: return cpu->f & F_Z;        /* Z  */
    case 2: return !(cpu->f & F_CY);    /* NC */
    case 3: return cpu->f & F_CY;       /* C  */
    case 4: return !(cpu->f & F_P);     /* PO */
    case 5: return cpu->f & F_P;        /* PE */
    case 6: return !(cpu->f & F_S);     /* P  */
    default: return cpu->f & F_S;       /* M  */
    }
}

/* ---- execution --------------------------------------------------------- */

void i8085_reset(i8085 *cpu)
{
    cpu->pc = 0;
    cpu->sp = 0;
    cpu->a = cpu->f = cpu->b = cpu->c = cpu->d = cpu->e = cpu->h = cpu->l = 0;
    cpu->ie = 0;
    cpu->mask = 0x07;
    cpu->sod = 0;
    cpu->halted = 0;
    cpu->cycles = 0;
    cpu->rst &= (uint8_t)~(I8085_RST75 | I8085_TRAP);
    cpu->ei_delay = 0;
}

/* Take a pending interrupt, if one may be taken now: its T-states, or 0. */
static int interrupt(i8085 *cpu)
{
    uint16_t vector;
    int t;
    if (cpu->rst & I8085_TRAP) {
        cpu->rst &= (uint8_t)~I8085_TRAP;
        vector = 0x24; t = 12;
    } else if (!cpu->ie) {
        return 0;
    } else if ((cpu->rst & I8085_RST75) && !(cpu->mask & 4)) {
        cpu->rst &= (uint8_t)~I8085_RST75;
        vector = 0x3C; t = 12;
    } else if ((cpu->rst & I8085_RST65) && !(cpu->mask & 2)) {
        vector = 0x34; t = 12;
    } else if ((cpu->rst & I8085_RST55) && !(cpu->mask & 1)) {
        vector = 0x2C; t = 12;
    } else if (cpu->intr && cpu->inta) {
        vector = cpu->inta(cpu->ctx); t = 18;               /* a CALL */
    } else {
        return 0;
    }
    cpu->halted = 0;
    cpu->ie = 0;
    push(cpu, cpu->pc);
    cpu->pc = vector;
    cpu->cycles += (uint64_t)t;
    return t;
}

int i8085_step(i8085 *cpu)
{
    if (cpu->ei_delay) {
        cpu->ei_delay = 0;                  /* the instruction after EI runs */
    } else {
        int t = interrupt(cpu);
        if (t) return t;
    }
    if (cpu->halted) {
        cpu->cycles += 4;
        return 4;
    }

    uint8_t op = fetch8(cpu);
    int t;

    /* MOV r,r' and HLT */
    if (op >= 0x40 && op <= 0x7F) {
        if (op == 0x76) {
            cpu->halted = 1;
            t = 5;
        } else {
            int dst = (op >> 3) & 7, src = op & 7;
            set_r(cpu, dst, get_r(cpu, src));
            t = (dst == 6 || src == 6) ? 7 : 4;
        }
        cpu->cycles += t;
        return t;
    }

    /* ALU A,r */
    if (op >= 0x80 && op <= 0xBF) {
        alu_op(cpu, (op >> 3) & 7, get_r(cpu, op & 7));
        t = (op & 7) == 6 ? 7 : 4;
        cpu->cycles += t;
        return t;
    }

    switch (op) {
    case 0x00: t = 4; break;                                    /* NOP */

    /* LXI rp,d16 */
    case 0x01: { uint16_t v = fetch16(cpu); SET_BC(v); t = 10; break; }
    case 0x11: { uint16_t v = fetch16(cpu); SET_DE(v); t = 10; break; }
    case 0x21: { uint16_t v = fetch16(cpu); SET_HL(v); t = 10; break; }
    case 0x31: cpu->sp = fetch16(cpu); t = 10; break;

    /* STAX / LDAX */
    case 0x02: WR(BC, cpu->a); t = 7; break;
    case 0x12: WR(DE, cpu->a); t = 7; break;
    case 0x0A: cpu->a = RD(BC); t = 7; break;
    case 0x1A: cpu->a = RD(DE); t = 7; break;

    /* INX / DCX: no documented flags; K set on carry/borrow out of bit 15 */
    case 0x03: case 0x13: case 0x23: case 0x33:
    case 0x0B: case 0x1B: case 0x2B: case 0x3B: {
        int rp = (op >> 4) & 3, dec = op & 8;
        uint16_t v = rp == 0 ? BC : rp == 1 ? DE : rp == 2 ? HL : cpu->sp;
        uint16_t r = dec ? (uint16_t)(v - 1) : (uint16_t)(v + 1);
        if (rp == 0) SET_BC(r); else if (rp == 1) SET_DE(r);
        else if (rp == 2) SET_HL(r); else cpu->sp = r;
        cpu->f &= (uint8_t)~F_K;
        if (dec ? r == 0xFFFF : r == 0) cpu->f |= F_K;
        t = 6;
        break;
    }

    /* INR / DCR / MVI */
    case 0x04: case 0x0C: case 0x14: case 0x1C:
    case 0x24: case 0x2C: case 0x34: case 0x3C: {
        int r = (op >> 3) & 7;
        set_r(cpu, r, inr(cpu, get_r(cpu, r)));
        t = r == 6 ? 10 : 4;
        break;
    }
    case 0x05: case 0x0D: case 0x15: case 0x1D:
    case 0x25: case 0x2D: case 0x35: case 0x3D: {
        int r = (op >> 3) & 7;
        set_r(cpu, r, dcr(cpu, get_r(cpu, r)));
        t = r == 6 ? 10 : 4;
        break;
    }
    case 0x06: case 0x0E: case 0x16: case 0x1E:
    case 0x26: case 0x2E: case 0x36: case 0x3E: {
        int r = (op >> 3) & 7;
        set_r(cpu, r, fetch8(cpu));
        t = r == 6 ? 10 : 7;
        break;
    }

    /* Rotates: CY only */
    case 0x07: {                                                /* RLC */
        int c = cpu->a >> 7;
        cpu->a = (uint8_t)(cpu->a << 1 | c);
        cpu->f = (uint8_t)((cpu->f & ~F_CY) | c);
        t = 4; break;
    }
    case 0x0F: {                                                /* RRC */
        int c = cpu->a & 1;
        cpu->a = (uint8_t)(cpu->a >> 1 | c << 7);
        cpu->f = (uint8_t)((cpu->f & ~F_CY) | c);
        t = 4; break;
    }
    case 0x17: {                                                /* RAL */
        int c = cpu->a >> 7;
        cpu->a = (uint8_t)(cpu->a << 1 | (cpu->f & F_CY));
        cpu->f = (uint8_t)((cpu->f & ~F_CY) | c);
        t = 4; break;
    }
    case 0x1F: {                                                /* RAR */
        int c = cpu->a & 1;
        cpu->a = (uint8_t)(cpu->a >> 1 | (cpu->f & F_CY) << 7);
        cpu->f = (uint8_t)((cpu->f & ~F_CY) | c);
        t = 4; break;
    }

    /* DAD rp: CY only */
    case 0x09: case 0x19: case 0x29: case 0x39: {
        int rp = (op >> 4) & 3;
        uint32_t r = (uint32_t)HL + (rp == 0 ? BC : rp == 1 ? DE :
                                     rp == 2 ? HL : cpu->sp);
        SET_HL(r);
        cpu->f = (uint8_t)((cpu->f & ~F_CY) | (r > 0xFFFF ? F_CY : 0));
        t = 10; break;
    }

    case 0x22: wr16(cpu, fetch16(cpu), HL); t = 16; break;     /* SHLD */
    case 0x2A: { uint16_t v = rd16(cpu, fetch16(cpu)); SET_HL(v); t = 16; break; }
    case 0x32: WR(fetch16(cpu), cpu->a); t = 13; break;        /* STA */
    case 0x3A: cpu->a = RD(fetch16(cpu)); t = 13; break;       /* LDA */

    case 0x27: daa(cpu); t = 4; break;
    case 0x2F: cpu->a = (uint8_t)~cpu->a; t = 4; break;         /* CMA */
    case 0x37: cpu->f |= F_CY; t = 4; break;                    /* STC */
    case 0x3F: cpu->f ^= F_CY; t = 4; break;                    /* CMC */

    /* RIM / SIM: pending RST lines in bits 6-4, IE, the masks; SID reads 0 */
    case 0x20:
        cpu->a = (uint8_t)(((cpu->rst & 7) << 4) | (cpu->ie ? 0x08 : 0) | (cpu->mask & 0x07));
        t = 4; break;
    case 0x30:
        if (cpu->a & 0x08) cpu->mask = cpu->a & 0x07;
        if (cpu->a & 0x10) cpu->rst &= (uint8_t)~I8085_RST75;
        if (cpu->a & 0x40) cpu->sod = cpu->a >> 7;
        t = 4; break;

    /* Undocumented */
    case 0x08: {                                                /* DSUB */
        uint16_t hl = HL, bc = BC;
        uint32_t r = (uint32_t)hl - bc;
        uint16_t r16 = (uint16_t)r;
        uint8_t f = (uint8_t)((r16 >> 8) & F_S);
        if (r16 == 0) f |= F_Z;
        if (!__builtin_parity(r16 & 0xFF)) f |= F_P;
        if (r > 0xFFFF) f |= F_CY;
        if ((hl & 0xFFF) < (bc & 0xFFF)) f |= F_AC;  /* uncertain */
        cpu->f = vk(f, ((hl ^ bc) & (hl ^ r16) & 0x8000) != 0);
        SET_HL(r16);
        t = 10; break;
    }
    case 0x10: {                                                /* ARHL */
        uint16_t hl = HL;
        cpu->f = (uint8_t)((cpu->f & ~F_CY) | (hl & 1));
        SET_HL((hl >> 1) | (hl & 0x8000));
        t = 7; break;
    }
    case 0x18: {                                                /* RDEL */
        uint16_t de = DE;
        uint8_t f = cpu->f & (uint8_t)~(F_CY | F_V);
        if (de & 0x8000) f |= F_CY;
        if (((de >> 15) ^ (de >> 14)) & 1) f |= F_V;
        SET_DE((uint16_t)(de << 1 | (cpu->f & F_CY)));
        cpu->f = f;
        t = 10; break;
    }
    case 0x28: { uint16_t v = (uint16_t)(HL + fetch8(cpu)); SET_DE(v); t = 10; break; }   /* LDHI */
    case 0x38: { uint16_t v = (uint16_t)(cpu->sp + fetch8(cpu)); SET_DE(v); t = 10; break; } /* LDSI */
    case 0xCB:                                                  /* RSTV */
        if (cpu->f & F_V) { push(cpu, cpu->pc); cpu->pc = 0x40; t = 12; }
        else t = 6;
        break;
    case 0xD9: wr16(cpu, DE, HL); t = 10; break;                /* SHLX */
    case 0xED: { uint16_t v = rd16(cpu, DE); SET_HL(v); t = 10; break; } /* LHLX */
    case 0xDD: case 0xFD: {                                     /* JNK / JK */
        uint16_t a = fetch16(cpu);
        int k = (cpu->f & F_K) != 0;
        if ((op == 0xFD) == k) { cpu->pc = a; t = 10; } else t = 7;
        break;
    }

    /* Rcc / Jcc / Ccc / RST */
    case 0xC0: case 0xC8: case 0xD0: case 0xD8:
    case 0xE0: case 0xE8: case 0xF0: case 0xF8:
        if (cond(cpu, (op >> 3) & 7)) { cpu->pc = pop(cpu); t = 12; }
        else t = 6;
        break;
    case 0xC2: case 0xCA: case 0xD2: case 0xDA:
    case 0xE2: case 0xEA: case 0xF2: case 0xFA: {
        uint16_t a = fetch16(cpu);
        if (cond(cpu, (op >> 3) & 7)) { cpu->pc = a; t = 10; } else t = 7;
        break;
    }
    case 0xC4: case 0xCC: case 0xD4: case 0xDC:
    case 0xE4: case 0xEC: case 0xF4: case 0xFC: {
        uint16_t a = fetch16(cpu);
        if (cond(cpu, (op >> 3) & 7)) { push(cpu, cpu->pc); cpu->pc = a; t = 18; }
        else t = 9;
        break;
    }
    case 0xC7: case 0xCF: case 0xD7: case 0xDF:
    case 0xE7: case 0xEF: case 0xF7: case 0xFF:
        push(cpu, cpu->pc);
        cpu->pc = op & 0x38;
        t = 12; break;

    case 0xC3: cpu->pc = fetch16(cpu); t = 10; break;           /* JMP */
    case 0xCD: { uint16_t a = fetch16(cpu); push(cpu, cpu->pc); cpu->pc = a; t = 18; break; }
    case 0xC9: cpu->pc = pop(cpu); t = 10; break;               /* RET */

    /* PUSH / POP */
    case 0xC5: push(cpu, BC); t = 12; break;
    case 0xD5: push(cpu, DE); t = 12; break;
    case 0xE5: push(cpu, HL); t = 12; break;
    case 0xF5: push(cpu, (uint16_t)(cpu->a << 8 | cpu->f)); t = 12; break;
    case 0xC1: { uint16_t v = pop(cpu); SET_BC(v); t = 10; break; }
    case 0xD1: { uint16_t v = pop(cpu); SET_DE(v); t = 10; break; }
    case 0xE1: { uint16_t v = pop(cpu); SET_HL(v); t = 10; break; }
    case 0xF1: {                                                /* POP PSW */
        uint16_t v = pop(cpu);
        cpu->a = (uint8_t)(v >> 8);
        cpu->f = (uint8_t)(v & 0xF7);   /* bit 3 always reads 0 */
        t = 10; break;
    }

    /* ALU A,d8 */
    case 0xC6: case 0xCE: case 0xD6: case 0xDE:
    case 0xE6: case 0xEE: case 0xF6: case 0xFE:
        alu_op(cpu, (op >> 3) & 7, fetch8(cpu));
        t = 7; break;

    case 0xD3: {                                                /* OUT */
        uint8_t port = fetch8(cpu);
        if (cpu->out) cpu->out(cpu->ctx, port, cpu->a);
        t = 10; break;
    }
    case 0xDB: {                                                /* IN */
        uint8_t port = fetch8(cpu);
        cpu->a = cpu->in ? cpu->in(cpu->ctx, port) : 0xFF;
        t = 10; break;
    }

    case 0xE3: {                                                /* XTHL */
        uint16_t v = rd16(cpu, cpu->sp);
        wr16(cpu, cpu->sp, HL);
        SET_HL(v);
        t = 16; break;
    }
    case 0xE9: cpu->pc = HL; t = 6; break;                      /* PCHL */
    case 0xEB: {                                                /* XCHG */
        uint8_t d = cpu->d, e = cpu->e;
        cpu->d = cpu->h; cpu->e = cpu->l;
        cpu->h = d; cpu->l = e;
        t = 4; break;
    }
    case 0xF9: cpu->sp = HL; t = 6; break;                      /* SPHL */
    case 0xF3: cpu->ie = 0; t = 4; break;                       /* DI */
    case 0xFB: cpu->ie = 1; cpu->ei_delay = 1; t = 4; break;   /* EI */

    default: t = 4; break;  /* unreachable: all 256 opcodes are covered */
    }

    cpu->cycles += t;
    return t;
}

int i8085_run(i8085 *cpu, uint64_t max_cycles, int32_t stop_pc)
{
    uint64_t end = cpu->cycles + max_cycles;
    while (cpu->cycles < end) {
        if (stop_pc >= 0 && cpu->pc == (uint16_t)stop_pc)
            return I8085_STOP_PC;
        if (cpu->halted && !(cpu->rst & I8085_TRAP) &&
            !(cpu->ie && ((cpu->rst & ~cpu->mask & 7) || (cpu->intr && cpu->inta))))
            return I8085_STOP_HALT;                 /* nothing can wake it */
        i8085_step(cpu);
    }
    return I8085_STOP_CYCLES;
}
