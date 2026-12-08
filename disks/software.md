# The software on the Portal disks

What the programs and files of the 25 disks are, from running them in
the emulator ([../emulator](../emulator/README.md)), their strings,
their disassembly, and the R2E Prologue manual of December 1979
([r2e_prologue.pdf](../docs/r2e_prologue.pdf)). Each disk has its own
page, NNNN.md, which points here; the files themselves are in files/,
by disk. Sources are marked as in ../emulator/README.md: **seen** (run
in the emulator, or read on the disk), **guess**.

Two families of software are on the disks:

* **1.5**: Prologue 1.5, "Realisations Etudes Electroniques" (R2E),
  1980-81. Utilities with French messages in capitals.
* **1.9**: Prologue 1.9, 1982, some disks branded "C C M C Informatique
  De Gestion". Utilities with French and English messages, in mixed
  case, and version strings.

A disk mostly holds one family; 0014 mixes them.

## 1. Files on a disk

The catalog is [docs/filesystem.md](../docs/filesystem.md)'s. A file is NAME-T, T
its type: **O** a program (object file), **S** a text, **T** a compiled
BAL program, blank for data. Files take whole granules of 16 sectors
(4 KB), so most end in leftovers of what was there before.

An object file is a list of records, `[length] [type] [address high]
[address low] [segment] data...` (the length counts the bytes after
it); segment 1 is relocatable, 0 absolute **seen**:

| Type | Record |
|---|---|
| D0 | the header: the program's size in memory (2 bytes) |
| C5 | a symbol: 6 characters, its address, its segment |
| C2 | code or data, loaded at the address |
| D2 | relocation of the code at the address: 2 bits a byte, 01 adds the load address to the word starting there |
| C6 | the entry point |
| 00 | the end |

The system files are absolute (C5 records first: the services' names);
the commands are relocatable, loaded at the start of the user space.
The sizes given in the disk pages are those up to the end record (O) or
the ^Z (S).

A text (S) is lines ending in CR LF, then ^Z (1AH).

## 2. Prologue

The system is the catalog's first file, at granule 8 (sector 128),
where the boot ROM loads it from. Its banner goes to the printer; a
DC3 (13H) comes first, and again every 80 characters or so under 1.9:
the printer's initialisation code (MPORT-S calls 13H "parametre
d'initialisation du printer" and sends it every 80 characters) **seen**.
The NULs in the 1.5 banners pad the date's day and month, it seems.

The versions keep the letters A to H that copies of the system files
had in this repository's former software/system/ (A.O to H.O: the
system files of 0001, 0002, 0005, 0006, 0008, 0010, 0011 and 0012, in
files/). H, disk 0012's, is not a system: section 3.15.

| | Family | Disks | File | Bytes | Banner (printer) | User space | At boot |
|---|---|---|---|---|---|---|---|
| B | 1.5 | 0002 0016 | SYSPOT-O | 14794 | R.E.E., Version 1.5 Date 2/2/80 | 3F49-FF60 | prompt |
| D | 1.5 | 0006 0007 0022 0025 | SYSTPOR-O | 9690 | R.E.E., Version 1.5 Date 16/1/81 | 287C-FF60 | prompt |
| F | 1.5 | 0010 0013 | SYSTPOT-O, SYSTPOR-O | 13640 | R.E.E., Version 1.5 Date 9/3/81 | 44C4-FF60 | prompt |
| E | 1.9 | 0008 0009 0014 | SY/PO-O | 10099 | R.E.E., Version 1.9 -- 12/05/82 | 2888-FF60 | prompt |
| G | 1.9 | 0011 0023 | TELECOM-O | 15036 | R.E.E., Version 1.9 -- 15/04/82 | 4134-FF60 | `ASG,FL0.LAAUTO` |
| C | 1.9 | 0005 0015 0019 | PORTAL-O | 9428 | C C M C Informatique De Gestion, Version 1.9 -- 14/12/82, "Systeme Exploitation" | 25DA-FF60 | `EX,VERIF` |
| A | 1.9 | 0001 0020 0021 | PORTAL-O | 9428 | "Version 1.9 -- ", the rest NULs | 25DA-FF60 | `ASG,CI,LAAUTO` |

* A and C are the same code (same size, same services): A has its
  banner's texts blanked (NULs) and another boot command. The boot
  command is in the system, not in a file: C runs `EX,VERIF` whatever
  LAAUTO-S says **seen**.
* B and G have the BSC (binary synchronous) line driver: the services
  BSC, NBSC, ITR0, RITP and the multitasking ones (ACTI, EVAT, EVPR,
  EXCH, SUPR, ...); BAL's REMOTE uses them (TRANS-S). B is the 1.5
  telecom system, G the 1.9 one **seen** (symbols).
* The 1.9 systems add RAZH, NIVS, NBMA, TNLOG, LO?? and TPLO?? (a
  second printer?) to F's services; A, C and G lack PROLOG, TRANS,
  WAITRY, INIT and TM?, E only PROLOG **seen** (symbols).
* Under 1.5 the user space starts at the system's entry point (its
  initialisation code, given up once run **guess**); under 1.9, 400H
  after it **seen**.

The services are at fixed addresses from 0110H, as the manual says:
INTR 110H (back to the command interpreter), ES 113H (I/O on a device),
CI 149H, CO 14CH, LO 14FH (console in, out, printer), HORL 164H (the
clock), ABQT 173H... IMP-S and TRANSP-S use them by these addresses.

The command line: `-> [&ADR,] PROGRAM [,param...]`, the program loaded
from the system disk ([docs/prologue.md](../docs/prologue.md)). `FL1.PROG`
loads it from drive 1.

## 3. Programs

### 3.1 / and LIST: the catalog

`/` lists the user disk's files, `/,GR` with their granules, `,LIS=LO`
on the printer, `/,FL1` drive 1's **seen**.

| Version | Disks | Bytes | Notes |
|---|---|---|---|
| 1.9 | 0001 0008 0009 0011 0015 0019 0020 0021 0023 | 3309 | sorts the names; shows "VERSION : 3.x" first; header `Vol: … Nbfic: 31/15 Lg.Gr: 16 Occup: 35/30` (catalog size/used) |
| 1.9, a byte off | 0005 | 3309 | the 1.9 one with byte 2226 (in T12S9, whose CRC is good) 46H instead of 23H: not known why. Another byte differs in its leftovers (T13S1) |
| 1.5 | 0006 0007 0010 0012 0014 0022 0025; as LIST-O on 0002 0016 | 2722 | catalog order; header `VOL: … NBFIC = 63 LG.GR: 16 OCCUP: 35/34` |
| 1.5 variant | 0013 | 2722 | a few bytes from 1.5 |

Both contain leftovers of their source code (extracted/slash/'s
partial sources, section 8).

### 3.2 ASG: assign, command files

`ASG,CI,FILE` takes the console's input from FILE (an S file): each line
is typed as a command, or as the answer a program waits for. The
autostarts and the test scripts (section 5) use it **seen**.

| Version | Disks | Bytes | Strings |
|---|---|---|---|
| Vrs 1.7 | 0001 0005 0011 0019 0020 0021 0023 | 1214 | "Trop de parametres", "Systeme non complet" (and English) |
| 1.5 | 0006 0007 0012 0013 0022 0025 | 1154 | "ASSIGNATION DEJA FAITE", "IMPRIMANTE NON LIBRE" |

On 0015 ASG-O is blank (E5): never written.

### 3.3 CP: volumes and files

The manual's CP **seen**:

* `CP,CF,F` creates F, `CP,SF,F` deletes it, `CP,RF,F1,F2` renames,
  `CP,DF,F1,F2` copies (`CP,DF,TEXT-S,LO` prints it: the test scripts).
* `CP,CV,FL1,NAME[,LGGR][,NBFIC][,,,P]` creates a volume named NAME on
  drive 1 (P: formats it first, after `PREMARQUAGE (O-N) :`). On a disk
  already a volume it asks `NAME (O-N) :` first. The 1.5 CP makes a
  40-track disk a 40-granule volume; the 1.9 one makes 35 granules, as
  on all the 1.9 disks.
* `CP,DV,FL0,FL1` copies every file of a volume to another.

| Version | Disks | Bytes | Notes |
|---|---|---|---|
| 1.9 | 0001 0011 0020 0021 0023 | 8108 | French and English messages; shows "Version:" |
| 1.9, damaged | 0005 0015 0019 | 4099 of 8108 | its first granule is the 1.9 CP's; its second is not the rest of it (the records break at byte 4099) and matches nothing on the disks. Prologue refuses it: `FL1.CP,CF,ESSAI` gives `.ER.36` (bad record) **seen** |
| 1.5 a | 0002 0010 0013 0016 | 3791 | "COMMD. INVALIDE" |
| 1.5 b | 0006 0007 0012 0014 0022 0025 | 4422 | more messages ("REAJUSTEMENT DU NB. DE GRANULES") |

### 3.4 CPS: copying a disk sector by sector

`CPS,FL0,FL1` copies drive 0's 35 tracks to drive 1, counting the tracks
down on the display; `CPS,FL0,FL0` copies a disk onto itself (TS-S's
endurance loop). The 1.5 one asks `SYSTEM35 (O/N) :` (the target's
volume name) first **seen**. Messages: "Origine", "Destination", "Nb. de
pistes", "Premarquage du reste".

| Version | Disks | Bytes |
|---|---|---|
| 1.9 | 0001 0011 0020 0021 0023 | 3144 |
| 1.5 | 0006 0007 0012 0013 0014 0022 0025 | 2404 |

### 3.5 ED: the text editor

`ED,FILE` edits an S file: the first line is shown after ` :`, space
goes to the next one, `:Z` ends (the manual's commands) **seen**.

| Version | Disks | Bytes | Banner |
|---|---|---|---|
| V1.9 | 0001 0011 0014 0020 0021 0023 | 3953 | "Editeur R2E - V1.9" (its English banner says V1.7) |
| V1.6 | 0002 0010 0016 | 3890 | "Editeur R2E - V1.6" |
| EDMIC V1.3 | 0006 0007 0012 0022 0025 | 3600 | "R2E  EDMIC -   V1.3", capitals |
| EDMIC V1.3 b | 0013 | 3577 | the same banner, a few bytes off |

### 3.6 EDL: the linker (0013)

"R2E  EDL/Z80 - V1.0", the manual's linker: joins object files, lists
the ENTRY and EXTRN symbols. With no file it shows its banner, then
`.ER.30` **seen**. 5841 bytes.

### 3.7 EX and TR: BAL

BAL ("MICRAL BAL") is R2E's business language: PROGRAM, FIELD, DCL,
SEGMENT, numbered lines, PRINT=1 (display) and =2 (printer), ASK, IO,
REMOTE (the line), GENER, CALL (a machine code routine), ESEG, END. TR
compiles an S file to a T file, EX runs it: `TR,NAME[,LIS=LO]` then
`EX,NAME` **seen**.

* TR prints a listing headed `MICRAL BAL  Seg 0 … 1- 1- 1981  Vrs
  3.5-1` (the date is the system's, never set) and ends with the
  program's and the data's lengths **seen**.
* On 0011, `TR,TESTIMP` makes a TESTIMP-T identical, all its 4096
  bytes, to the disk's **seen**: TESTIMP-S is its source.
* TR works in two files, NAME-Y and NAME-Z, and deletes them at the
  end **seen**: the deleted `?…-Y` and `?…-Z` entries on many disks
  are TR's.
* A T file starts with TR's version in ASCII: `351` for 3.5-1, `371`
  for 3.7-1 (VERIF-T); the 1.5 TR's files have no such mark.

| Program | Version | Disks | Bytes |
|---|---|---|---|
| TR | Vrs 3.5-1 | 0011 0020 0021 0023 (0001: damaged by the bad sectors) | 18968 |
| TR | 1.5 | 0002 0006 0007 0010 0012 0014 0016 0022 | 15395 |
| TR | Vrs 3.6-1, deleted | 0008 0009 (`?R-O`, complete) | 19220 |
| EX | Vrs 4.1-1 | 0001 0005 0011 0015 0019 0020 0021 0023 | 17523 |
| EX | 1.5 | 0002 0006 0007 0010 0012 0016 0022 0025 | 15586 |
| EX | deleted | 0008 0009 (`?X-O`, header 3980H, incomplete) | |

EX's errors: `.ER.100 # (BAL)` (T2-T), `.ER.48 #` (end of file:
CLAVIER-T, which is a source).

### 3.8 FM: formatting

`FM,FL1` asks `FORMATAGE (O/N) ? :` and formats drive 1 (1.9: O then
Return) **seen**.

| Version | Disks | Bytes |
|---|---|---|
| 1.9 | 0001 0005 0011 0015 0019 0020 0021 0023 | 464 |
| 1.5 | 0006 0007 0010 0013 0014 0022 0025; 0012 (its bad sector, T14S7, is in FM's granules, after the end record) | 247 |

### 3.9 IMP, MODIMP, LOEXT: the serial printer

The Epson printer is on the serial line: data on port 00H, status on
01H (../docs/ports.md).

* **IMP-O** (0001 0010 0011 0020 0021 0023; 80 bytes): patches the
  printer service (the JMP at the address in 150H) to its own routine,
  which waits for port 01H's bit 7 and bits 3 and 5, then outputs the
  character on 00H; sets the printer's page at 84H to 66 lines of 80
  columns; goes back to the interpreter, staying resident. Its source
  is IMP-S (0010): "CONTROLEUR IMPRIMANTE LIGNE ASYNCHRONE". MACZ80
  (0013) assembles IMP-S into a file identical to IMP-O **seen**. After
  `IMP`, everything for LO goes to port 00H: `/,LIS=LO` comes out
  there **seen**.
* **MODIMP-O** (0013; 71 bytes): the same, waiting for bit 7 only.
* **LOEXT-O** (0010; 223 bytes): not a command (no entry: running it
  jumps to 0); a module to link with EDL, exporting LO? and TPLO?: the
  same printer, with DTR and RTS set (06H to port 01H), CTS (bit 4) and
  the transmitter (bit 7) waited for with a timeout on the clock (HORL,
  ABQT), and 0DH ORed into port 11H (the baud rate, TRANSP-S) **seen**
  (disassembly).

### 3.10 MODENS: the console on the serial line

MODENS-O (0005 0010 0013 0015 0019 0025; 166 bytes) patches the console
services (CI, the key test, CO) to the serial line, and sets the
console's size at 82H to 25 lines of 80 columns and, at 86H, a
terminal's control codes (1B 15 08 1A 0A 18 19 09 03) **seen**
(disassembly). After it, the prompt goes to port 00H and keys come from
it: a terminal replaces the keyboard and display ("TEST V24 PORTAL
MODENS", disk 0025's label). LAAUTO-S on 0005 runs it after VERIF and
STATUS. Another build survives whole in STATUS-O's unused granule on
ten disks (leftovers/recovered/0003-MODENS-O): after the character 8CH,
not CAN (18H), it waits a count of 1, not 5.

### 3.11 MEM: VERIF's memory test (0005 0015 0019)

A routine for BAL's CALL, not a command (63 bytes): fills C000H-EF00H
with the byte HL points to, reads it back, returns 0 there or the byte
found **seen** (disassembly; VERIF's source).

### 3.12 MM: MOMIC, the monitor

`MM` loads MOMIC, prompt `-`: `D100,13F` dumps memory, a wrong command
says `SYN.INC.` **seen**; its other commands are the manual's (chapter
MOMIC/Z).

| Version | Disks | Bytes |
|---|---|---|
| 1.9 | 0001 0005 0011 0019 0020 0021 0023 | 4183 |
| 1.5 | 0002 0006 0007 0010 0012 0013 0016 0022 0025 | 5231 |

On 0015 its second half is blank (E5).

### 3.13 MAC: the Z80 assembler (0013)

"R2E  MACZ80-V2.2", 15268 bytes: Z80 mnemonics (the Portal's 8085 runs
the 8080 subset). `MAC,FL1.IMP` assembles drive 1's IMP-S, listing on
the display, and writes IMP-O (`LONGUEUR DE IMP-O: 1 SECTEUR(S)`);
`MAC,FL1.MPORT` does MPORT-S. Both results are byte for byte the
disks' IMP-O and MPORT-O **seen**. The manual's AZM options (`,LO`,
`,NO`) are refused: `COMMANDE INVALIDE` **seen**.

### 3.14 PATCH: sectors

Shows and changes a sector: "Unite", "Fichier", "Secteur", "Piste".
`PATCH` with no parameter shows its version and returns **seen**.

| Version | Disks | Bytes |
|---|---|---|
| 2.6 | 0005 0014 0015 0019 | 2398 |
| older | 0013 | 2176 (French only; `.ER.40` without a parameter) |

### 3.15 MPORT: the memory test (0024; 0012's system)

"TEST MEMOIRE PORTAL *** 01/12/80 ***", the source MPORT-S on 0024.
It loads at 3C00H as a system (the boot ROM loads it) and tests four
banks: 1 (4000H-7FFFH), 2 (8000H-BFFFH), 3 (C000H-FFFFH), 0
(0000H-3BFFH, its own 1 KB at 3C00H assumed good), with the MOSTEK
pattern (address XOR modifier, modifier 00 to FF, up then down). The
display shows `TEST MEMOIRE BANC 1     0000 +01`: bank, loops, phase
and modifier. Errors go to the printer. After bank 0, `TEST
AUTOMATIQUE ? (OUI=0)`: 0 loops for ever, anything else puts the ROM
back (SIM with 40H, JP 0): ` PORTAL..` **seen**. A pass takes 21
minutes at 3 MHz **seen**.

### 3.16 STATUS: the floppy counters

`STATUS[,FL0][,LIS=LO]` prints, for a drive, the counters kept since
boot: transfers, read, write and seek errors, invalid sectors **seen**:

```
SUPPORT FL.0

ECHANGES  ERR LEC.  ERR ECR.  ERR POSIT.  SECT. INV.
--------  --------  --------  ----------  ----------
      18      0         0         0            0
```

| Version | Disks | Bytes |
|---|---|---|
| A | 0003 0004 0006 0007 0012 0014 0017 0018 0022 0025 | 1378 |
| B | 0005 0015 0019 | 1774, adds "LAST ERR" and English |

### 3.17 STT (0013)

Its first granule is past the end of 0013's image (section 3 of
0013.md): unknown. What is left holds character test patterns (`
!"#$%&'()*+…` runs).

### 3.18 TSMG: the peripheral tester (0008 0009 0014)

"TEST PERIPHERIQUES R2E V 1…", 11206 bytes. `TSMG,FILE` reads a command
file (COM-S), asks `MODE :`, then runs a line of it **seen**:

* mode 1: `NO DE COMMANDE :`, then `NOMBRE DE REPETITIONS EN CAS
  D'ERREUR :`, then the command; mode 0: random (`NO ALEATOIRE`); mode
  D: shows the commands, then `EXEC :` (disk 0007's sleeve: "taper D…
  jusqu'à obtention de EXEC: répondre A").
* A command: a device (`FL0`) then `+`-separated instructions: I=n
  (repeat), AL(a;b) (random sectors between a and b), LC (read all), EL
  (write and read), ED"text" (print), PA (pause: space to continue), IM,
  ST (print the counters), NO… (also MX, VS, IV, PM, RZ, PP, LU, LT,
  EC, EP, LP).
* It prints `Arret COP : ST  Peri + Un : 00` and the counters (I/O,
  input, output, track errors, invalid sectors) **seen**.
* COM-S's command 1 on 0008 writes all over the disk in FL0 (in the
  emulator it zeroed 536 sectors, catalog included): TSMG is loaded,
  then a scratch disk is put in **seen**.

## 4. BAL programs (T) and their sources

| File | Disks | What |
|---|---|---|
| VERIF-T | 0005 0014 0015 0019 | the Portal's check, TR 3.7-1: section 4.1 |
| DUPLIC-T | 0002 0006 0007 0012 0016 0022 0025 (1.5); 0005 0019 (TR 3.5-1); 0015 blank | copies a disk with one drive: reads 9 tracks (36 KB) into memory, `MONTER DISKETTE RESULTAT...`, writes them, four times; each step waits for a key, which TEST-S's lines 1 to 9 give **seen** |
| CLAVIER-T | 0002 0016 | not compiled: the BAL source of DUPLIC (`PROGRAM "DUPLIC"`). `EX,CLAVIER`: `.ER.48` **seen** |
| TESTIMP-S, -T | 0001 0020 0021 | "PROGRAMME DE TEST DE L'IMPRIMANTE EXTERNE PORTAL, NECESSITE LE CHARGEMENT PREALABLE DE IMP-O, VERSION 1.9 D.VOISIN SEPT82": on the Epson, lines of A to J and 0 to 9, overprinting, condensed (0FH), a 2 KB buffer test; `RECOMMENCER ? O/N` **seen** |
| TESTIMP-S, -T | 0011 0023 | `PROGRAM "IMPRIM"`: prints the characters 32 to 124 forever, one line each; TR rebuilds the T file exactly **seen** |
| EPSON-S, -T | 0021 | "TEST EPSON": characters 33 to 127, overprinting, condensed, `RECOMENCER ? O/N` **seen** |
| T2-T | 0021 | a BAL program compiled by TR 3.5-1, with TESTIMP's source in its leftovers; `EX,T2`: `.ER.100 # (BAL)` **seen** |
| IMPRIM-T | 0007 0022; 0025 (another) | prints each character 32-127 on a line of the printer, its code on the display **seen** |
| TRANS-S, -T | 0002 0016 | `PROGRAM "BSCPORT"`, "PROG TELECOM PORTAL V1", "TEST PROCEDURE BSC-3740": sends FL0.SAISIE's 100 records of 128 bytes over the BSC line, or receives into FL0.RETOUR; emission, reception, both (TELES), options **seen** (run up to the line) |
| TEST-S, -T | 0010 | "RACCORDEMENT PORTAL A TRANSPAC VIA PAD": asks the speed and code (ASCII or EBCDIC), then sends typed lines through REMOTE until FIN **seen** (up to the line) |

### 4.1 VERIF

"PROGRAMME DE VERIFICATION SYSTEME PORTAL": `POUR CONTROLE MANUEL :
<ESC> ...`, then by itself **seen**:

1. memory: MEM-O called with 00, 11H, … FFH;
2. floppy: reads the 35 tracks, reads and rewrites 7 times 5 tracks,
   rereads the 560 sectors; prints the counters (`NBR.ACCES 11318`);
3. printer: lines of each character, patterns, then `IMPRESSION
   CORRECTE ? O/N`;
4. display: lines of O, *, ., = until A is typed, `AFFICHEURS CORRECTS ?
   O/N`;
5. keyboard: `TAPER SUR LES TOUCHES 'AZERT'`.

Then (from its source) the Portal's number, the tester's name and the
date, and a report on the printer: `RESULTATS : MEM= FLO= IMP= AFF=`.
Escape in the first 5 seconds gives a menu: `(M)EM,(F)LO,(I)MP,(A)FF,
(C)LA` and `TEST EN CONTINU (O/N)`.

In the emulator the keyboard step fails: after the first key it says
`ERREUR ! RECOMMENCER (O/N)` whatever is typed, fast or slow, in
capitals or not. Not known whether VERIF reads the keys another way
than ASK (the emulator, the keyboard's codes?): open.

An older source, VERIF-S, is deleted on 0015 (5693 bytes, whole): its
keyboard test is empty (`5000 WAIT 0`), and its header gives the memory
map under 1.9: "0000 A 6000: SYSTEM ET EX, 60 A B0: BUFFERS DU PROG,
B0 A C0: CODING DU PROG".

### 4.2 Assembler sources

* **IMP-S** (0010): IMP-O's source (section 3.9), Z80 mnemonics.
* **MPORT-S** (0024): MPORT-O's source (section 3.15).
* **TRANSP-S** (0010): "TEST RACCORDEMENT PORTAL AU RESEAU TRANSPAC PAR
  PAD, MARS 1981", 11471 bytes, no object on the disks. It drives the
  serial line itself: port 11H "port E/S voie asynchrone" (low nibble
  0DH: 300 baud), 01H command and status (04H DTR, 06H DTR and RTS; in:
  04H DSR, 10H CTS, 80H sent, 01H received), 00H data. ../docs/ports.md
  has these.

## 5. Command files (S)

Typed by ASG,CI or by the system at boot (LAAUTO).

| File | Disks | Lines |
|---|---|---|
| LAAUTO-S | 0001 0020 0021 | `IMP`, `EX,TESTIMP` |
| LAAUTO-S | 0005 0015 0019 | `EX,VERIF`, `STATUS,LIS=LO`, `MODENS` |
| LAAUTO-S | 0011 0023 | `imp` |
| TEST-S | 0006 0012 | `CP,DF,TEXT-S,LO`, `EX,DUPLIC` and 1 to 9 (the keys DUPLIC waits for), `STATUS,LIS=LO`, `ASG,CI,TEST`: for ever |
| TEST-S | 0025 | the same, with `EX,IMPRIM` |
| TEST-S | 0007 | `EX,DUPLIC`, 1 to 9, `ASG,CI,TEST` |
| TEST-S | 0022 | `EX,DUPLIC`, nine spaces, `STATUS,LIS=LO`, `ASG,CI,TEST` |
| TESTV-S | 0006 0012 | TEST-S without the printer |
| TEXT-S | 0006 0012 0025 | the banner TEST-S prints: "TEST SYSTEME PORTAL : TEST DU FLOPPY / DUPLICATION DISKETTE SUR ELLE-MEME ET STATUS" |
| TS-S | 0006 | `CPS,FL0,FL0`, `O`, `STATUS,FL0,LIS=LO`, `ASG,CI,TS-S`: the disk copied onto itself for ever **seen** |
| DUP-S | 0007 0022 | `FL1.FM,FL0`, `O`, `FL1.CPS,FL1,FL0`, `ASG,CI,DUP`: format drive 0 and copy drive 1 to it, for ever |
| COPIE-S | 0025 | `FM,FL1`, `O`, `CPS,FL0,FL1`, then STATUS of both drives |
| COM-S | 0008 0009 | TSMG: `FL0,+IM+ST+I=100,AL(0;MAX)+NO+I=100,AL(0;MAX)+EL++NO+IM+ST++` |
| COM-S | 0014 | TSMG: "LECTURE COMPLETE DE LA DISQUETTE A TESTER" (560 reads), "TEST ECRITURE - LECTURE" (500 random) |

## 6. Data

RETOUR, SAISIE and LABEL (no type) are the transmission test's files
(TRANS-S): SAISIE holds a pay slip's layout ("B U L L E T I N  D E
P A I E", "etab. sec. s-sec.") on 0002 and 0016, and runs of `e` and
records like `DV9999AC91 … R9999  AC- 81` on 0003, 0004, 0017, 0018;
RETOUR is binary; LABEL has records like `0055000 … 00228527 ASSURANCE
R7125`. Test data, with no confidential company data.

## 7. Leftovers

The free granules and the ends of the files hold about 180 KB of text
besides the files: [leftovers/](leftovers/README.md) has it, by what
it is. Mostly R2E's own sources: of `/`, ASG, CPS, ED, EX, FM, LOEXT,
MACZ80, MEM, MM, MODIMP, PATCH, STATUS (a program's slack often holds
its own source), of Prologue's file system (the NGF), of line drivers
(BSC, asynchronous, "TM"), of another machine's screen driver; and BAL
programs, among them a version 2 of the transmission test. Six deleted
files are still whole, TR 3.6-1 and the older VERIF-S among them, and
another build of MODENS (leftovers/recovered/). Object code of programs
not on the disks survives in pieces (leftovers/binary/): up to three Prologue
builds, a CP 1.9 build, MACZ80, the "TM" program, a telecom module.

The asynchronous driver's source documents port 01H's bits: in, bit 0
character received, 1 error, 2 DSR, 3 carrier detect, 4 CTS, 7 ready
to send; out, bit 2 DTR, bit 3 the baud rate's selection, "no use".

## 8. Extracted

extracted/ holds programs kept in this repository's former software/
(December 2024): three versions of `/`
(slash/A.O 3328 bytes, B.O and C.O 2816) and two of STATUS (status/A.O
4352, B.O 1792), with partial disassemblies (`*.partial.asm`). None is
any file of files/, nor the start of one: where they come from is not
known.
