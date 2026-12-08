"""Assemble 8085 source with asl and load the result into a CPU.

    img = assemble("math/core.asm")
    cpu = CPU(); img.load_into(cpu)
    cpu.call(img.sym["FADD"])

Code comes from asl's .p file, so every ORG block loads at its own address.
Symbols come from the map file (-g map); asl writes names in upper case.
"""
import os
import shutil
import struct
import subprocess
import tempfile
from dataclasses import dataclass, field

# asl, built by build-asl.sh next to itself
ASL = os.path.abspath(os.path.join(os.path.dirname(__file__), "asl", "bin",
                                   "asl"))


@dataclass
class Image:
    blocks: list                      # [(address, bytes)]
    sym: dict = field(default_factory=dict)
    entry: int = None
    listing: str = ""

    def load_into(self, cpu):
        for addr, data in self.blocks:
            cpu.load(addr, data)

    def binary(self, start, end):
        """Flat image of [start, end), unused bytes FFH (for a ROM or a loader)."""
        out = bytearray(b"\xFF" * (end - start))
        for addr, data in self.blocks:
            for i, b in enumerate(data):
                if start <= addr + i < end:
                    out[addr + i - start] = b
        return bytes(out)


def parse_p(raw):
    """Code records of an asl .p file: [(address, bytes)], entry point."""
    if struct.unpack_from("<H", raw, 0)[0] != 0x1489:
        raise ValueError("not an asl .p file")
    pos, blocks, entry = 2, [], None
    while pos < len(raw):
        header = raw[pos]
        pos += 1
        if header == 0x00:                      # end; creator string follows
            break
        if header == 0x80:                      # entry point
            entry = struct.unpack_from("<I", raw, pos)[0]
            pos += 4
            continue
        if header == 0x81:                      # extended: CPU, segment, granularity
            pos += 3
        start, length = struct.unpack_from("<IH", raw, pos)
        pos += 6
        blocks.append((start, bytes(raw[pos:pos + length])))
        pos += length
    return blocks, entry


def parse_map(text):
    sym = {}
    for line in text.splitlines():
        parts = line.split()
        if len(parts) >= 3 and parts[1] == "Int":
            try:
                sym[parts[0]] = int(parts[2], 16)
            except ValueError:
                pass
    return sym


def assemble(src, include_dirs=()):
    if not os.path.exists(ASL):
        raise RuntimeError(f"{ASL} missing: run emulator/i8085/build-asl.sh")
    src = os.path.abspath(src)
    with tempfile.TemporaryDirectory() as tmp:
        # asl writes the map file next to the source, so assemble a copy in
        # tmp; the source's own directory goes first on the include path.
        # Each folder is a short link in tmp: asl keeps the include path
        # in about 255 characters, which a few deep folders overflow.
        base = os.path.join(tmp, "out")
        shutil.copyfile(src, base + ".asm")
        cmd = [ASL, "-q", "-L", "-g", "map", "-olist", base + ".lst"]
        for k, d in enumerate((os.path.dirname(src),) + tuple(include_dirs)):
            os.symlink(os.path.abspath(d), os.path.join(tmp, "i%d" % k))
            cmd += ["-i", "i%d" % k]
        r = subprocess.run(cmd + [base + ".asm"], capture_output=True, text=True, cwd=tmp)
        if r.returncode != 0:
            raise RuntimeError(f"asl failed on {src}:\n{r.stdout}{r.stderr}")
        with open(base + ".p", "rb") as f:
            blocks, entry = parse_p(f.read())
        with open(base + ".map") as f:
            sym = parse_map(f.read())
        with open(base + ".lst", errors="replace") as f:
            listing = f.read()
    return Image(blocks, sym, entry, listing)
