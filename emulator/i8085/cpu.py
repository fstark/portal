"""Python access to the C 8085 core (i8085.c) through ctypes.

    cpu = CPU()
    cpu.load(0x100, code)
    t = cpu.call(0x100)          # run a subroutine until it returns
    cpu.a, cpu.hl, cpu.flags     # inspect state

The shared library is rebuilt with make when the C source is newer.
"""
import ctypes
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
LIB = os.path.join(HERE, "libi8085.dylib" if sys.platform == "darwin" else "libi8085.so")

F_CY, F_V, F_P, F_AC, F_K, F_Z, F_S = 0x01, 0x02, 0x04, 0x10, 0x20, 0x40, 0x80
STOP_PC, STOP_HALT, STOP_CYCLES = 0, 1, 2

# The address call() pushes as return address; execution stops on reaching it.
RETURN_TRAP = 0xFFFE

InFn = ctypes.CFUNCTYPE(ctypes.c_uint8, ctypes.c_void_p, ctypes.c_uint8)
OutFn = ctypes.CFUNCTYPE(None, ctypes.c_void_p, ctypes.c_uint8, ctypes.c_uint8)
IntaFn = ctypes.CFUNCTYPE(ctypes.c_uint16, ctypes.c_void_p)

# The interrupt lines of `rst` (i8085.h).
RST55, RST65, RST75, TRAP = 0x01, 0x02, 0x04, 0x08


class _I8085(ctypes.Structure):
    # Mirrors struct i8085 in i8085.h.
    _fields_ = [
        ("mem", ctypes.c_uint8 * 65536),
        ("pc", ctypes.c_uint16), ("sp", ctypes.c_uint16),
        ("a", ctypes.c_uint8), ("f", ctypes.c_uint8),
        ("b", ctypes.c_uint8), ("c", ctypes.c_uint8),
        ("d", ctypes.c_uint8), ("e", ctypes.c_uint8),
        ("h", ctypes.c_uint8), ("l", ctypes.c_uint8),
        ("ie", ctypes.c_uint8), ("mask", ctypes.c_uint8),
        ("sod", ctypes.c_uint8), ("halted", ctypes.c_uint8),
        ("cycles", ctypes.c_uint64),
        ("in_fn", InFn), ("out_fn", OutFn),
        ("ctx", ctypes.c_void_p),
        ("intr", ctypes.c_uint8), ("rst", ctypes.c_uint8), ("ei_delay", ctypes.c_uint8),
        ("inta", IntaFn),
    ]


def _load_lib():
    src = [os.path.join(HERE, n) for n in ("i8085.c", "i8085.h")]
    if not os.path.exists(LIB) or any(os.path.getmtime(s) > os.path.getmtime(LIB) for s in src):
        subprocess.run(["make", "-s", "-C", HERE], check=True)
    lib = ctypes.CDLL(LIB)
    p = ctypes.POINTER(_I8085)
    lib.i8085_reset.argtypes = [p]
    lib.i8085_reset.restype = None
    lib.i8085_step.argtypes = [p]
    lib.i8085_step.restype = ctypes.c_int
    lib.i8085_run.argtypes = [p, ctypes.c_uint64, ctypes.c_int32]
    lib.i8085_run.restype = ctypes.c_int
    return lib


_lib = _load_lib()


class CPU:
    def __init__(self, in_port=None, out_port=None, inta=None):
        self._s = _I8085()
        self._ref = ctypes.byref(self._s)
        # Keep the callback objects alive as long as the CPU.
        self._in = InFn(lambda _ctx, port: in_port(port) & 0xFF) if in_port else InFn()
        self._out = OutFn(lambda _ctx, port, v: out_port(port, v)) if out_port else OutFn()
        self._s.in_fn = self._in
        self._s.out_fn = self._out
        # inta(): the address an acknowledged INTR calls.
        self._inta = IntaFn(lambda _ctx: inta() & 0xFFFF) if inta else IntaFn()
        self._s.inta = self._inta
        self.reset()

    # -- control --

    def reset(self):
        _lib.i8085_reset(self._ref)

    def step(self):
        return _lib.i8085_step(self._ref)

    def run(self, max_cycles=10**9, stop_pc=-1):
        return _lib.i8085_run(self._ref, max_cycles, stop_pc)

    def call(self, addr, max_cycles=10**9, sp=None):
        """Run the subroutine at addr until it returns; return the T-states used."""
        if sp is not None:
            self.sp = sp
        elif self.sp == 0:
            self.sp = RETURN_TRAP
        self.sp -= 2
        self.write16(self.sp, RETURN_TRAP)
        self.pc = addr
        start = self.cycles
        why = self.run(max_cycles, RETURN_TRAP)
        if why != STOP_PC:
            raise RuntimeError(
                f"call {addr:04X}: {'HLT' if why == STOP_HALT else 'cycle budget exhausted'}"
                f" at PC={self.pc:04X}")
        return self.cycles - start

    # -- memory --

    @property
    def mem(self):
        return self._s.mem

    def load(self, addr, data):
        ctypes.memmove(ctypes.addressof(self._s.mem) + addr, bytes(data), len(data))

    def read(self, addr, n):
        return bytes(self._s.mem[addr:addr + n])

    def read16(self, addr):
        return self._s.mem[addr] | self._s.mem[(addr + 1) & 0xFFFF] << 8

    def write16(self, addr, v):
        self._s.mem[addr] = v & 0xFF
        self._s.mem[(addr + 1) & 0xFFFF] = (v >> 8) & 0xFF

    # -- registers --

    def __getattr__(self, name):
        if name in ("pc", "sp", "a", "f", "b", "c", "d", "e", "h", "l",
                    "ie", "mask", "sod", "halted", "cycles",
                    "intr", "rst", "ei_delay"):
            return getattr(self._s, name)
        if name in ("bc", "de", "hl"):
            return getattr(self._s, name[0]) << 8 | getattr(self._s, name[1])
        raise AttributeError(name)

    def __setattr__(self, name, v):
        if name in ("pc", "sp", "a", "f", "b", "c", "d", "e", "h", "l",
                    "ie", "mask", "sod", "halted", "cycles",
                    "intr", "rst", "ei_delay"):
            setattr(self._s, name, v)
        elif name in ("bc", "de", "hl"):
            setattr(self._s, name[0], (v >> 8) & 0xFF)
            setattr(self._s, name[1], v & 0xFF)
        else:
            object.__setattr__(self, name, v)

    def flag(self, mask):
        return bool(self._s.f & mask)
