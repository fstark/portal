# The Portal's ports

What each I/O port does, as the emulator (emulator/README.md) has it:
what the ROM's code and the chips' datasheets say, what Prologue and the
probes on the real machine show, and what is still a guess.

Sources are marked: **known** (the ROM's code, the chips' datasheets,
these docs), **seen** (what Prologue or a probe on the real machine
does with it), **guess** (not known; picked so that the software works,
to check on the real machine).

| Part | Emulated |
|---|---|
| CPU | 8085 at 3 MHz: **guess** (the NEC D8085AC is a 3 MHz part; the ROM's notes say 5) |
| Memory | 64 KB of RAM; the 2 KB ROM over 0000H-07FFH while SOD is low **known** (the ROM sets SOD before running from F800H). Writes there while the ROM is in are lost: **guess** |
| 10H in | 42H at rest **seen** (probe.asm, on the real machine). Bit 0 a key is ready **known**; bit 1 clear while a key is down **seen**; bit 6 the printer ready: Prologue waits for it before every character, with no timeout, so a printer that stays busy stops Prologue at its banner, the display still on the ROM's ` PORTAL..` **seen** (0010 at 3B0FH; 0001, 0005). Bit 7: Prologue waits for it only after sending DC3 (13H), which 1.5 sends after 255 characters and then every 80, 1.9 first and then every 80 **seen** (0010 at 3AFEH); what it means is not known. The emulator sets 7 at a strobe until it is read once **guess** |
| 10H out | the printer: a character, bit 7 its strobe; it is taken on the strobe's fall **seen** (disk 0010's printer routine) |
| 11H in | the key (7 bits), which reading takes **known** |
| 11H out | logged: 00 at reset, 30 before booting, 08 and 38 under Prologue. TRANSP-S (disk 0010) calls 11H the serial line's port and sets its low nibble to 0DH for 300 baud; LOEXT-O ORs 0DH into it **seen**. Bits 4-5 the floppy's motor: the ROM writes 30H, then waits 0.6 s (at 3 MHz) before its first read (F895H-F8A2H in its RAM copy); Prologue writes 38H before reading the catalog **guess** |
| 00H out | the serial line's data: kept in `serial` (machine.serial, portal_serial). IMP-O, MODIMP-O, MODENS-O and TELECOM-O send to it **seen** |
| 01H | the serial line's command and status: reads FFH (ready). TRANSP-S: out 04H DTR, 06H DTR and RTS; in bit 0 a character received, 2 DSR, 4 CTS, 7 sent; a driver's source in the disks' leftovers adds 1 error, 3 carrier detect, and out bit 3 the baud rate's selection, "no use". IMP-S waits for bit 7 and bits 3 and 5 (`AND 40`, "CTS") **seen** |
| 40H-48H | the 8257 DMA: channel 0 for the floppy **known**; autoload, TC stop |
| 50H, 51H | the µPD765: status, data **known**; DMA mode only; four drives |
| 60H, 61H | the 8259, single, 8085 mode **known**; IR6 the floppy **known** |
| 70H-73H | the 8253 **seen** (Prologue loads counters 0 and 1 with 100, mode 2) |
| IR7 | counter 1's output, counter 1 counting counter 0's, counter 0 a 1 MHz clock: 100 interrupts a second **guess**, which makes Prologue's delays run |
| 80H-9FH | the 32 DL1416T cells, 9FH the leftmost **known**. Only codes 20H-5FH show a character; the others a blank **known** (the datasheet; seen with probe.asm). The chip's own cursor (all segments lit) cannot be loaded: its CU input is not on A5, A6 or D7 **seen**, probably tied high (Prologue draws `_`) |
| others | logged (IN reads FFH) |
