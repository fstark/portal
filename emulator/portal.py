"""The Portal machine (portal.hpp) from Python, through libportal (portal_c.h).

    from portal import Portal
    p = Portal()                    # the boot ROM, ../roms/portal.bin (PORTAL_ROM)
    p.run_ms(100); print(p.display())
"""
import ctypes
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'i8085'))
from cpu import _I8085                      # noqa: E402

LIB = os.path.join(HERE, 'libportal.dylib' if sys.platform == 'darwin' else 'libportal.so')
# The boot ROM: this repository's roms/, or PORTAL_ROM.
ROM = os.environ.get('PORTAL_ROM', os.path.normpath(
    os.path.join(HERE, '..', 'roms', 'portal.bin')))

CLOCK_HZ = 3_000_000                        # a choice: see ../docs/ports.md


def _load():
    src = ['portal.cpp', 'portal.hpp', 'portal_c.cpp', 'portal_c.h',
           'i8085/i8085.c', 'i8085/i8085.h']
    if not os.path.exists(LIB) or any(
            os.path.getmtime(os.path.join(HERE, s)) > os.path.getmtime(LIB) for s in src):
        subprocess.run(['make', '-s', '-C', HERE], check=True)
    lib = ctypes.CDLL(LIB)
    vp, u8p = ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint8)
    sig = {
        'portal_new': (vp, [u8p, ctypes.c_size_t]),
        'portal_free': (None, [vp]),
        'portal_reset': (None, [vp]),
        'portal_insert': (ctypes.c_int, [vp, ctypes.c_int, u8p, ctypes.c_size_t, ctypes.c_int]),
        'portal_disk': (u8p, [vp, ctypes.c_int, ctypes.POINTER(ctypes.c_size_t)]),
        'portal_run': (None, [vp, ctypes.c_uint64]),
        'portal_key': (None, [vp, ctypes.c_uint8]),
        'portal_hold': (None, [vp, ctypes.c_int]),
        'portal_display': (None, [vp, ctypes.c_char_p]),
        'portal_log': (ctypes.c_char_p, [vp]),
        'portal_cycles': (ctypes.c_uint64, [vp]),
        'portal_printed': (ctypes.c_void_p, [vp, ctypes.POINTER(ctypes.c_size_t)]),
        'portal_serial': (ctypes.c_void_p, [vp, ctypes.POINTER(ctypes.c_size_t)]),
        'portal_cpu': (ctypes.POINTER(_I8085), [vp]),
    }
    for name, (res, args) in sig.items():
        f = getattr(lib, name)
        f.restype, f.argtypes = res, args
    return lib


_lib = _load()


def _buf(data):
    return (ctypes.c_uint8 * len(data)).from_buffer_copy(data)


class Portal:
    def __init__(self, rom=None):
        if rom is None:
            with open(ROM, 'rb') as f:
                rom = f.read()
        self._p = _lib.portal_new(_buf(rom), len(rom))
        self.cpu = _lib.portal_cpu(self._p).contents
        self.log = []
        self.printed = ''
        self.serial = ''                    # port 00H: the serial line

    def __del__(self):
        if getattr(self, '_p', None):
            _lib.portal_free(self._p)

    def reset(self):
        _lib.portal_reset(self._p)

    def insert(self, drive, data, write_protected=False):
        if data is None:
            _lib.portal_insert(self._p, drive, None, 0, 0)
        else:
            if _lib.portal_insert(self._p, drive, _buf(data), len(data), int(write_protected)):
                raise ValueError(f'not a Portal disk image: {len(data)} bytes')

    def disk(self, drive):
        n = ctypes.c_size_t()
        p = _lib.portal_disk(self._p, drive, ctypes.byref(n))
        return ctypes.string_at(p, n.value) if p else None

    @property
    def cycles(self):
        return _lib.portal_cycles(self._p)

    def run(self, cycles):
        _lib.portal_run(self._p, cycles)
        self.log += _lib.portal_log(self._p).decode('latin-1').splitlines()
        n = ctypes.c_size_t()
        at = _lib.portal_printed(self._p, ctypes.byref(n))
        self.printed += ctypes.string_at(at, n.value).decode('latin-1') if n.value else ''
        at = _lib.portal_serial(self._p, ctypes.byref(n))
        self.serial += ctypes.string_at(at, n.value).decode('latin-1') if n.value else ''

    def run_ms(self, ms):
        self.run(CLOCK_HZ * ms // 1000)

    def type(self, text, ms_per_key=20):
        """Type text, a key at a time, letting the machine take each."""
        for ch in text:
            _lib.portal_key(self._p, ord(ch))
            self.run_ms(ms_per_key)

    def hold(self, held):
        """A key down (True) or none: port 10H bit 1, which HHELD reads."""
        _lib.portal_hold(self._p, int(held))

    def display(self):
        out = ctypes.create_string_buffer(33)
        _lib.portal_display(self._p, out)
        return out.value.decode('latin-1')

    def mem(self, addr, n):
        return bytes(self.cpu.mem[addr:addr + n])
