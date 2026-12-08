# Portal ROMs

Here are the original dumps of my Portal, made to reverse engineer it to be able to bring it back into a bootable state.

Anyone with a broken portal will need those ROMs to be able to fix it.

All the ROMs were written on 2716 EPROMs.

## Dumps

Dump list:
* [1160110: boot ROM](portal.bin)
* [1160110: boot ROM (variant)](portal_variant.bin): this comes from another machine. It is a bad read of the same ROM: the 173 bytes where it differs from portal.bin only lose bits, mostly 6 and 7, and it does not boot in the emulator ([emulator/README.md](../emulator/README.md), section 7, question 7)
* [2021310: keyboard ROM](keyboard.bin)

See [hardware docs](../docs/hardware.md) for more information.

## The boot ROM

[portal.asm](portal.asm) is its disassembly, annotated: assembled with
asl, it gives portal.bin byte for byte (`make check` verifies it). It
comes from micral-p2's portal/disasm (May 2026, in Z80 syntax),
translated to 8085 mnemonics. Its comments are that work's, every one
checked against the code (2026-12-08): about 50 were wrong and are
corrected, the ones that cannot be settled from the code say so.

Sources are marked as in [ports.md](../docs/ports.md): **known** (the
code), **seen** (in the emulator, which boots the archive's disks with
this ROM), **guess**.

### Layout

| ROM | Runs at | What |
|---|---|---|
| 0000H-0016H | 0000H | the bootstrap: copies the monitor to RAM, jumps to it |
| 0017H-0431H | F800H-FC1AH | the monitor, 1051 bytes |
| 0432H-07FFH | | zeros (the bootstrap copies 1052 bytes: the first zero goes along, to FC1BH) |

1074 bytes are used. At reset the ROM is at 0000H-07FFH, over the RAM,
while the 8085's SOD output is low; the monitor's first instructions set
SOD (`sim`), and RAM is there from then on **known**.

### What it does

1. The bootstrap disables interrupts, copies the monitor to F800H and
   jumps there.
2. `init` (F800H) sets SOD and the stack (FD5DH), writes 0 to port 11H
   (the motor off, probably: [ports.md](../docs/ports.md)), writes
   `JMP FA7AH` at F7F8H, the vector of the 8259's IR6 (the
   floppy controller), and sets up the 8259: 8085 mode, vectors at
   F7xxH, only IR6 unmasked.
3. `main_loop` (F824H) clears the display, shows ` PORTAL..` and waits
   for a command, the relocation base at 0110H and the first sector at
   128 **known**; the prompt and the echo of typed keys are **seen**.
4. Booting: the motor on (30H to port 11H, probably), a wait, the
   765's Specify (53H, 30H: step rate 11 ms, head load 48 ms, head
   unload 48 ms if the 765's clock is 8 MHz; twice that at 4 MHz, which
   a 5.25" drive suggests: not known), the drives' tracks set unknown, Sense Drive Status, then the MOS records read sector
   by sector through DMA channel 0 and loaded **known**. An empty
   drive: the read is retried for ever **seen**.

The double-sided test is dead code: Sense Drive Status's two-side bit is
rotated into A, which the next instruction overwrites (`mvi a,040h`), so
every drive is read as single-sided, 40 tracks of 16 sectors of 256
bytes **known**.

### Commands

| Key | Does |
|---|---|
| Return | boots drive 0 from sector 128 (track 8, sector 1) |
| `B`*drive*`:`*sector* | boots drive 0-3 from that sector (any non-hex key may stand for `:`) |
| `G`*address* | jumps to the address |
| `&`*address* | sets the relocation base for the MOS records |
| `*` | echoes the keys on the display, for ever (only a reset leaves) |

Numbers are hexadecimal, `0`-`9` and `A`-`F` (not lowercase), up to 8
digits, ended by any other key; no digit is 0 (`G` and Return jumps to
0000H). Esc gives up, and so does a key that is no command: `#`, and
the prompt again **known**; the prompt comes back at once **seen**.

A 9th digit is a bug: the hex parser returns without restoring the
stack, to the address its caller had in BC, in low RAM **known**. In the
emulator, whose RAM starts as zeros (`nop`s), the CPU slides up to
F800H and the monitor starts again **seen**; on the real machine, RAM
holds whatever it held: a crash, probably **guess**.

[portal_findings.md](portal_findings.md): what else the code shows, and
what the real machine has to settle (the CPU's and the floppy
controller's clocks among them).

### MOS records

What the boot reads from the first sector on, as one stream across
sectors **known**. A record is a length (not 0, an error), a type, then,
when the length is 3 or more, an address (high, low) and a flags byte,
then its data; bit 0 of the flags makes the address relative to the
relocation base (`&`).

| Type | Does |
|---|---|
| C2H | data: its bytes to memory from the address, each read back and checked (a mismatch is an error) |
| D2H | relocation: each byte holds four 2-bit codes, for four byte addresses in a row from the record's address: 00 leaves it, 01 adds the relocation base to the 16-bit word starting there, 1x is an error |
| C6H | execute: jumps to the address |
| C1H-DAH, the others | skipped |
| below C1H, above DAH | an error |

An error shows `#` and the prompt again. The emulator's disks use C2H
and C6H ([mkboot.py](../disks/mkboot.py)); Prologue's system files,
which the ROM boots, are MOS records too **seen**.

### Its RAM

| Address | What |
|---|---|
| F7F8H-F7FAH | `JMP FA7AH`, the floppy's interrupt |
| F800H-FC1AH | the monitor |
| FC1BH-FC3EH | variables: each drive's track, the 765's command and results, the sector, geometry, the stream's pointer and count, the relocation base |
| FC3FH-FD3EH | the sector buffer (DMA) |
| FD3FH-FD5CH | the stack, from FD5DH down |
| FD5DH-FD5EH | the display's cursor |
| FD5FH-FD7EH | the display's 32 characters |

### Notes

* The display is refreshed by self-modifying code: one `out` whose port
  byte the loop rewrites, from 9FH (the leftmost cell) down to 80H.
* The stream reader returns to the record parser itself when a record's
  bytes run out: it drops its caller, coroutine-like.
* There is no power-on test: the prompt comes at once.
* The CPU's clock: the D8085AC is a 3 MHz part, and the emulator runs at
  3 MHz **guess** (micral-p2's notes said 5).
