# The Portal emulator

A headless emulator of the R2E/CCMC Micral Portal (1980): enough of it
to run its boot ROM, Prologue from the original disks, and programs
booted from a disk (../disks/mkboot.py), such as pc1211-portal's PC-1211.
What is known of the hardware is in ../docs (hardware.md, ports.md,
findings.md, filesystem.md; Prologue's basics in prologue.md), the
ROM's disassembly in ../roms (portal.asm, README.md).

Sources are marked: **known** (the ROM's code, the chips' datasheets,
the docs), **seen** (what Prologue does with it), **guess** (not
known; picked so that the software works, to check on the real machine).

    python3 emulator/test_portal.py                 the tests
    disks/convert.sh                                the disk images, by hxcfe
    python3 disks/mkboot.py OUT.img debug/probe.asm a probe of the real machine (section 4)

## 1. Files

| File | Is |
|---|---|
| portal.hpp, portal.cpp | the machine, C++23: CPU, memory, devices |
| portal_c.h, portal_c.cpp | a C interface, for Python (ctypes) and others |
| portal.py | the Python wrapper (`Portal`); builds libportal with the Makefile |
| test_portal.py | the tests |
| sdl/ | the front end: the display drawn, the keyboard typed (section 6) |
| i8085/ | the 8085 (i8085.c), its Python binding (cpu.py) |
| ../ext/retro-re/ | asl, its Python wrapper (py/asm.py), the round trip, a disassembler: retro-re, a submodule |
| ../disks/mkboot.py | a disk the boot ROM starts, from any program |
| ../disks/ | the images of the original disks, made by hxcfe (README.md) |

The 8085 is i8085/'s (i8085.c), which takes interrupts: INTR
through an acknowledge callback (the 8259 answers with a CALL), RST 5.5,
6.5, 7.5 and TRAP, masked by SIM.

## 2. Machine

The ports, and what the emulator does with each, are in ../docs/ports.md.

Floppy commands: Specify, Sense Drive Status, Recalibrate, Seek, Sense
Interrupt Status, Read Data (and Deleted, Track), Write Data (and
Deleted), Read ID, Format Track. A seek takes a few thousand T-states, a
command a few thousand more: no rotation, no real timing ("the clock
does not matter yet"). The images are single sided, 40 tracks of 16
sectors of 256 bytes, the IDs C = the track, H = 0, R = 1-16, N = 1.

## 3. Disks

../disks/images/ holds the images of the 25 dumps of ../disks/dumps,
made by hxcfe (../disks/convert.sh). hxcfe writes the tracks a disk has: most
were formatted for 35 tracks (140 KB images), 0016 for 38; 0007, 0010,
0012 and 0024 have 40. A sector past the end of an image is not found,
as on an unformatted track. Where a sector's CRC fails (0001, 0005 and
0012, one sector or a few each) hxcfe keeps the data read, which the
emulator reads as good. 0001's track 34 has a sector ID read as sector
0, and its image is a sector short: its end is off by one sector. Disk
0010's image matches the files extracted in ../disks/files.

## 4. What runs

* The boot ROM: ` PORTAL.._`, its commands, booting from a drive
  (Return: drive 0, sector 128).
* Prologue 1.5, from disk 0010: the prompt `-> _`, `/` lists the files;
  its banner goes to the printer: "Realisations Etudes Electroniques",
  "P R O L O G U E Version 1.5 Date 9`\0`/3`\0`/81", "Espace
  Utilisateur [ 44C4 , FF60 ]". The NULs are sent to the printer too
  (seen): the date's fields padded with them, it seems. Prologue 1.9
  (0001) sends DC3 (13H), then NULs where its banner's text would be.
* The PC-1211, from the disk pc1211-portal makes: section 5.

Each dump booted from drive 0, five seconds (2026-12-06):

| Disks | Boots to |
|---|---|
| 0002 0006 0007 0010 0013 0016 0022 0025 | Prologue (R.E.E. banner), `-> _` |
| 0008 0009 0014 | the same, Prologue E (SY/PO.O) |
| 0011 0023 | the same, Prologue G (TELECOM.O), touching ports 00H and 01H |
| 0005 0015 0019 | Prologue C (CCMC banner) running `EX,VERIF` |
| 0001 0020 0021 | Prologue A running `EX,TESTIMP`, touching ports 00H and 01H |
| 0012 0024 | `TEST MEMOIRE BANC 1 ...`, the memory test |
| 0003 0004 0017 0018 | ` PORTAL..` again: data disks (RETOUR, SAISIE, STATUS.O), no system at sector 128 |

Ports 00H and 01H (IN 01H, OUT 00H = 1AH) come with the Epson printer and
transmission disks: the serial line (docs/ports.md), the UART or the
2652, it seems. What each disk holds: ../disks/NNNN.md.

probe.asm (../debug/; `disks/mkboot.py OUT.img debug/probe.asm`) is a
disk to find out what the real machine does: candidate cursors, the
codes the datasheet leaves undefined, and the keys' codes with port
10H, live.

A disk the boot ROM starts (../disks/mkboot.py) is the MOS records it
reads from sector 128: data records (C2H) at absolute addresses, then
an execute record (C6H) at ENTRY; the rest E5.

## 5. The PC-1211

pc1211-portal (github.com/fstark/pc1211-portal) makes a disk that boots a
PC-1211 on the Portal; its portal/Portal.md says how it uses the
hardware. The front end has it built in (section 6).

## 6. The front end

sdl/ draws the 32 cells as red 16-segment characters (the DL1416T's 64,
upper case; `.` a dot), types the computer's keyboard as the Portal's
and shows the printer's paper below; SDL3 and Dear ImGui,
C++23. The boot ROM (PORTAL_ROM) and three disks are built in
(sdl/make_assets.py): the PC-1211 (sdl/disks/pc1211.img, made by
pc1211-portal), 0010 (Prologue 1.5) and 0022 (Prologue Portal). The
`web` preset builds it for the browser.

    cd emulator/sdl
    cmake --preset native && cmake --build --preset native
    ./build/native/portal                   drive 0: the PC-1211; Return boots it
    ./build/native/portal ../../disks/images/0010.img Prologue

The paper shows what the printer receives, but only line feeds and
the characters from 20H on: NUL, CR and the other control codes print
nothing (a guess about the Telpar printer; machine.printed keeps every
byte). The machine runs at 3 MHz in real time, in steps of a
millisecond: a segment glows as long as it was lit over the frame, as
the eye sees the cells (the cursors flip characters every 10 ms). The
computer's keys give what the Portal's keyboard gives (section 5, and
the keyboard ROM, ../roms/keyboard.bin):
Return CR, Esc ESC, Tab LINE FEED, Backspace and ← the ← key (08H), →
60H, ↑ 7EH (ANN←), ↓ 7DH (]-ANN), Insert 7BH (INS), Delete 7FH,
Ctrl+letter the keyboard ROM's control codes; a key held down clears
port 10H bit 1. Lock
(on at start) types letters as capitals, as the keyboard's lock does:
the ROM takes only `B` and `G`. Clicking a drive offers the built-in
disks (a fresh copy: what was written is lost) and Eject; a file
dropped on the window goes in drive 0, in the browser too (SDL puts it
in the page's memory file system). Beside the paper (48 columns, the
printer's) is the cheat sheet of the disk last inserted (sdl/sheets/, a
text file per built-in disk; a file loaded that is a built-in disk gets
its sheet). PORTAL_KEYS (typed at start, `|`
for Return) and PORTAL_SHOT (a BMP of the window after four seconds) are
for checking the drawing. The SDL and ImGui sources can come from
another build instead of the network:
`-DFETCHCONTENT_SOURCE_DIR_SDL3=.../build/native/_deps/sdl3-src` (and
`_IMGUI`, `imgui-src`) at the first configure.

## 7. Open questions

1. The 8253's clock and wiring, the interrupt lines of the keyboard,
   the UART (IM6402) and the 2652; ports 00H and 01H (section 4).
2. Port 11H's output bits: 4-5 the motor (docs/ports.md), the others;
   port 10H's bits 6 and 7.
3. The CPU clock.
4. The keyboard (seen, keyboard.bin): AZERTY, tables for Shift (40H),
   Ctrl (80H, a guess) and the lock (200H: capitals, digits
   unshifted). Is the lock on after a reset?
5. Does the ROM mirror elsewhere while SOD is low; do writes reach the
   RAM under it?
6. Writing on the real drive: pc1211-portal's fdtest.asm.
7. ../roms/portal_variant.bin, "from another machine", is not
   another ROM: its 173 bytes that differ from portal.bin all lose bits
   (mostly 7 and 6: the JMP F800H at 0014H reads 43H 00H F8H), all in
   the 432H bytes used. A bad read of the same ROM, it seems; it does
   not boot here.
