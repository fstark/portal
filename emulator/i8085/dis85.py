#!/usr/bin/env python3
"""A small 8085 disassembler (Intel mnemonics, the undocumented ones too).

    from dis85 import dis
    for addr, size, text in dis(mem, start, count): ...

    python3 emulator/i8085/dis85.py FILE [ORG [START [COUNT]]]   (hex numbers)
"""
import sys

R = ['B', 'C', 'D', 'E', 'H', 'L', 'M', 'A']
RP = ['B', 'D', 'H', 'SP']
ALU = ['ADD', 'ADC', 'SUB', 'SBB', 'ANA', 'XRA', 'ORA', 'CMP']
ALUI = ['ADI', 'ACI', 'SUI', 'SBI', 'ANI', 'XRI', 'ORI', 'CPI']
CC = ['NZ', 'Z', 'NC', 'C', 'PO', 'PE', 'P', 'M']


def _table():
    t = {}
    for op in range(0x40, 0x80):
        t[op] = ('MOV %s,%s' % (R[(op >> 3) & 7], R[op & 7]), 1)
    t[0x76] = ('HLT', 1)
    for op in range(0x80, 0xC0):
        t[op] = ('%s %s' % (ALU[(op >> 3) & 7], R[op & 7]), 1)
    for i in range(8):
        t[0x04 | i << 3] = ('INR ' + R[i], 1)
        t[0x05 | i << 3] = ('DCR ' + R[i], 1)
        t[0x06 | i << 3] = ('MVI %s,{b}' % R[i], 2)
        t[0xC6 | i << 3] = (ALUI[i] + ' {b}', 2)
        t[0xC0 | i << 3] = ('R' + CC[i], 1)
        t[0xC2 | i << 3] = ('J%s {w}' % CC[i], 3)
        t[0xC4 | i << 3] = ('C%s {w}' % CC[i], 3)
        t[0xC7 | i << 3] = ('RST %d' % i, 1)
    for i in range(4):
        t[0x01 | i << 4] = ('LXI %s,{w}' % RP[i], 3)
        t[0x03 | i << 4] = ('INX ' + RP[i], 1)
        t[0x09 | i << 4] = ('DAD ' + RP[i], 1)
        t[0x0B | i << 4] = ('DCX ' + RP[i], 1)
    for i, rp in enumerate(['B', 'D', 'H', 'PSW']):
        t[0xC1 | i << 4] = ('POP ' + rp, 1)
        t[0xC5 | i << 4] = ('PUSH ' + rp, 1)
    t.update({
        0x00: ('NOP', 1), 0x02: ('STAX B', 1), 0x0A: ('LDAX B', 1),
        0x12: ('STAX D', 1), 0x1A: ('LDAX D', 1),
        0x07: ('RLC', 1), 0x0F: ('RRC', 1), 0x17: ('RAL', 1), 0x1F: ('RAR', 1),
        0x22: ('SHLD {w}', 3), 0x2A: ('LHLD {w}', 3), 0x32: ('STA {w}', 3),
        0x3A: ('LDA {w}', 3), 0x27: ('DAA', 1), 0x2F: ('CMA', 1),
        0x37: ('STC', 1), 0x3F: ('CMC', 1), 0x20: ('RIM', 1), 0x30: ('SIM', 1),
        0xC3: ('JMP {w}', 3), 0xC9: ('RET', 1), 0xCD: ('CALL {w}', 3),
        0xD3: ('OUT {b}', 2), 0xDB: ('IN {b}', 2), 0xE3: ('XTHL', 1),
        0xE9: ('PCHL', 1), 0xEB: ('XCHG', 1), 0xF3: ('DI', 1), 0xF9: ('SPHL', 1),
        0xFB: ('EI', 1),
        # undocumented
        0x08: ('DSUB', 1), 0x10: ('ARHL', 1), 0x18: ('RDEL', 1),
        0x28: ('LDHI {b}', 2), 0x38: ('LDSI {b}', 2), 0xCB: ('RSTV', 1),
        0xD9: ('SHLX', 1), 0xDD: ('JNK {w}', 3), 0xED: ('LHLX', 1),
        0xFD: ('JK {w}', 3),
    })
    return t


TABLE = _table()


def dis(mem, start, count):
    """Yield (address, size, text) for count instructions from start."""
    a = start
    for _ in range(count):
        op = mem[a & 0xFFFF]
        text, size = TABLE[op]
        b = mem[(a + 1) & 0xFFFF]
        w = b | mem[(a + 2) & 0xFFFF] << 8
        yield a, size, text.format(b='%02XH' % b, w='%04XH' % w)
        a = (a + size) & 0xFFFF


def main(argv):
    data = open(argv[1], 'rb').read()
    org = int(argv[2], 16) if len(argv) > 2 else 0
    start = int(argv[3], 16) if len(argv) > 3 else org
    count = int(argv[4], 16) if len(argv) > 4 else 0x40
    mem = bytearray(65536)
    mem[org:org + len(data)] = data
    for a, size, text in dis(mem, start, count):
        raw = ' '.join('%02X' % mem[(a + k) & 0xFFFF] for k in range(size))
        print('%04X  %-9s %s' % (a, raw, text))


if __name__ == '__main__':
    main(sys.argv)
