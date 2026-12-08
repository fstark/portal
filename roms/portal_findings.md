# The boot ROM: findings

What reading [portal.asm](portal.asm) found (2026-12-08), beyond what
[README.md](README.md) describes: first what the real machine has to
settle, then what the code settles alone. Marks as in
[ports.md](../docs/ports.md): **known** (the code), **seen** (in the
emulator), **guess**.

## To check on the hardware

All but the last can be read at once with a logic analyzer on the
floppy cable (34 pins: 16 MOTOR ON, 20 STEP, 2 HEAD LOAD on this drive,
[hardware.md](../docs/hardware.md)) while booting a good disk with
Return at ` PORTAL..`.

### The CPU's clock: 3 or 5 MHz

micral-p2's notes said 5 MHz; the D8085AC is a 3 MHz part, and the
emulator runs at 3 **guess**. The boot's spin-up wait decides it: after
writing 30H to port 11H, the ROM loops 84C6H = 33990 times at 56
T-states (`xthl` twice, `dcx`, `mov`, `ora`, `jnz`), about 1.9 million
T-states, before it talks to the floppy controller **known**:

| Clock | The wait |
|---|---|
| 3 MHz | 0.63 s |
| 5 MHz | 0.38 s |

To measure: from MOTOR ON going active (if port 11H's 30H is the motor,
next section) to the first STEP pulse, less the few milliseconds of
Specify and Sense Drive Status. Or the 8085's CLK OUT (pin 37) on a
scope, half the crystal's frequency.

### The floppy controller's clock: 4 or 8 MHz

The ROM's Specify sends 53H, 30H: SRT=5, HUT=3, HLT=24 **known**. The
µPD765's times depend on its clock **known** (the datasheet):

| | 8 MHz | 4 MHz |
|---|---|---|
| Step rate (16 - SRT) | 11 ms | 22 ms |
| Head load (HLT × 2) | 48 ms | 96 ms |
| Head unload (HUT × 16) | 48 ms | 96 ms |

A 5.25" drive at 250 kbit/s suggests 4 MHz **guess**. hardware.md's
"Step time: 11ms (according to µPD765 parameters)" assumes 8.

To measure: the spacing of STEP pulses while the ROM seeks to track 8
(the boot's first sector is track 8, sector 1; before it, a recalibrate
steps back to track 0 from wherever the head was). Or the 765's CLK
input (pin 19) on a scope.

### Port 11H, bits 4-5: the floppy's motor

The ROM writes 00H to port 11H at reset and 30H before booting; under
Prologue it is 08H and 38H **seen**. That bits 4-5 are the motor is a
**guess** ([ports.md](../docs/ports.md)). To check:
MOTOR ON (pin 16) going active at the ROM's 30H, that is at Return, and
not before.

### Nine digits

Numbers take up to 8 hex digits; a 9th makes the parser return without
restoring the stack, to the address the caller had in BC **known**: for
`&`, 0026H (B is 0, C the key); for `G`, 473AH (B the command's letter,
C the `:` it echoes); for `B`'s drive 423AH, for its sector 0d3AH (d the
drive). In the emulator,
whose RAM starts as zeros (`nop`s), the CPU slides up to F800H and the
monitor starts again **seen** (for `&` and `G`). On the real machine
the RAM holds whatever it held: a crash, probably **guess**. To check:
`G123456789` at the prompt, after power on.

## Found in the code

* **The monitor's length.** 1051 bytes, ROM 0017H-0431H; the bootstrap
  copies 1052, the first zero after it going along to FC1BH; 1074 bytes
  of the ROM are used **known**.
* **The 8259's setup.** ICW1 F6H: edge-triggered, single, no ICW4,
  interval 4; the vectors' page (F7xxH) comes from ICW2. The handler's
  end of interrupt, 66H, is the specific one for IR6 **known**.
* **Double-sided drives** are read as single-sided: Sense Drive
  Status's two-side bit is overwritten before it is tested **known**.
* **Read errors are retried without end**: a bad sector in the boot
  records hangs the boot. After End of Cylinder or No Data the drive's
  track is marked unknown first, so the retry recalibrates **known**.
* **The record stream's first length relies on C**, left at 1 by the
  controller's status read (`fdc_read_result`'s rotated MSR) before
  `parse_record` runs **known**. It works on the real machine, which
  boots, so the status reads as the code needs there **seen**.
* **The `*` mode's lines.** After a Return a line holds 31 characters,
  the 32nd wrapping to a new line; after a wrap it holds 32: the column
  counter is one behind after Return **seen**.
* **Bytes nothing reads.** 32H at FB04H, before `parse_hex`, and the 00H
  after ` PORTAL..` (`print_str` takes the length before it) **known**.
* **Lowercase hex digits are not numbers**: `a`-`f` end a number like
  any other key **known**.
