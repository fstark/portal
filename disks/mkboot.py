#!/usr/bin/env python3
"""A disk the Portal's boot ROM starts: any 8085 program with an ENTRY.

    python3 disks/mkboot.py OUT.img SOURCE.asm [INCLUDE ...]

SOURCE is assembled with asl (retro-re's py/asm.py, ../ext/retro-re), INCLUDE the folders its
includes are searched in. The boot ROM reads MOS records from sector
128 on (emulator/README.md): data records (C2H) load the program at its
addresses, an execute record (C6H) jumps to ENTRY. The rest of the disk
is E5H, as formatted: 40 tracks of 16 sectors of 256 bytes, single
sided (README.md).
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'ext', 'retro-re', 'py'))
from asm import assemble                    # noqa: E402

TRACKS, SECTORS, SIZE = 40, 16, 256
BOOT_SECTOR = 128
CHUNK = 240


def records(img):
    """The MOS records loading img and jumping to its ENTRY."""
    out = bytearray()
    for addr, data in img.blocks:
        for k in range(0, len(data), CHUNK):
            part = data[k:k + CHUNK]
            a = addr + k
            if a + len(part) > 0xF800:
                raise ValueError('the program reaches the boot ROM\'s RAM at F800H')
            out += bytes([4 + len(part), 0xC2, a >> 8, a & 0xFF, 0]) + part
    entry = img.sym['ENTRY']
    out += bytes([4, 0xC6, entry >> 8, entry & 0xFF, 0])
    return bytes(out)


def disk(img):
    """A blank disk with img's records from the boot sector."""
    d = bytearray(b'\xE5' * (TRACKS * SECTORS * SIZE))
    r = records(img)
    at = BOOT_SECTOR * SIZE
    if at + len(r) > len(d):
        raise ValueError('the program does not fit on the disk')
    d[at:at + len(r)] = r
    return bytes(d)


def main(argv):
    if len(argv) < 3:
        sys.exit(__doc__)
    img = assemble(argv[2], argv[3:])
    with open(argv[1], 'wb') as f:
        f.write(disk(img))
    size = sum(len(b) for _, b in img.blocks)
    print(f'{argv[1]}: {size} bytes of program, entry {img.sym["ENTRY"]:04X}H')


if __name__ == '__main__':
    main(sys.argv)
