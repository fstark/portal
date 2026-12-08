"""asl to CPU round trip. Run: python3 emulator/i8085/test_asm.py"""
import os
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', 'ext', 'retro-re', 'py'))
from asm import assemble                    # noqa: E402
from cpu import CPU                         # noqa: E402

SRC = """
        cpu     8085undoc
        org     100h
start:  lxi     h,1000h
        lxi     b,1
        dsub                    ; HL = 0FFFh
        shlx                    ; [DE] = HL
        lhlx
        ret
        org     2000h
table:  db      12h, 34h
"""


class AsmRoundTrip(unittest.TestCase):
    def test_assemble_and_call(self):
        with tempfile.NamedTemporaryFile("w", suffix=".asm", delete=False) as f:
            f.write(SRC)
        try:
            img = assemble(f.name)
        finally:
            os.unlink(f.name)
        self.assertEqual(img.sym["START"], 0x100)
        self.assertEqual(img.sym["TABLE"], 0x2000)
        self.assertEqual([a for a, _ in img.blocks], [0x100, 0x2000])
        self.assertEqual(img.blocks[0][1][6], 0x08)         # DSUB opcode

        cpu = CPU()
        img.load_into(cpu)
        cpu.de = 0x3000
        t = cpu.call(img.sym["START"])
        self.assertEqual(cpu.hl, 0x0FFF)
        self.assertEqual(cpu.read(0x3000, 2), b"\xFF\x0F")
        self.assertEqual(cpu.read(0x2000, 2), b"\x12\x34")
        self.assertEqual(t, 10 + 10 + 10 + 10 + 10 + 10)


if __name__ == "__main__":
    unittest.main()
