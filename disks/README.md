# Portal disks

The 25 floppies of one box of Portal software, found and dumped by
Jeff/HxC2001. They are the only Portal disks online: other collectors
have some, but have not put them online. This folder is meant to become
the source of all the Portal software there is.

All disks are single sided, 40 tracks, 16 soft sectors, 256 bytes per
sector.

## The disks

Each disk has a page, NNNN.md: its label, the dump's state, its
volume, what it boots to, its files, what is left in its free space.
[software.md](software.md) says what the programs and files are, from
running them in the emulator.

| Disk | Label | Dump | Volume | Boots to | Holds | Same as |
|---|---|---|---|---|---|---|
| [0001](0001.md) | SYST1.9 | OK\* | SYST1.9 | Prologue 1.9 A, the Epson test | Epson test, 1.9 tools; 2 bad sectors | 0020 |
| [0002](0002.md) | Trans. Emission | OK | TELE12FE | Prologue 1.5 B (telecom) | BSC transmission test, sending side | 0016 |
| [0003](0003.md) | Trans. Recepteur | OK | RETOUR | nothing | transmission test data | 0004 0017 0018 |
| [0004](0004.md) | Test Transmission Portal N°2 | OK | RETOUR | nothing | transmission test data | 0003 0017 0018 |
| [0005](0005.md) | Test auto Portal | OK\* | VERIF | Prologue 1.9 C (CCMC), VERIF | the Portal's check, MODENS; 1 bad sector | 0019 |
| [0006](0006.md) | Test endurance floppy | OK | SYSTEM35 | Prologue 1.5 D | floppy endurance tests | 0012 |
| [0007](0007.md) | 2bis | OK | TESTFLOP | Prologue 1.5 D | floppy tests, IMPRIM; CP/M-86 leftovers | 0022 |
| [0008](0008.md) | Test floppy sous TSMG | OK | SAV | Prologue 1.9 E | TSMG; a deleted TR 3.6-1 | 0009 |
| [0009](0009.md) | TSMG.FLOPPY | OK | SAV | Prologue 1.9 E | TSMG | 0008 |
| [0010](0010.md) | Prologue Portal avec S/P IMP-O | OK | SYST | Prologue 1.5 F | IMP and its source, Transpac tests |  |
| [0011](0011.md) | Systeme Prologue avec sortie EPSON | OK | SYSTDV | Prologue 1.9 G (telecom), IMP | 1.9 tools, a printer test | 0023 |
| [0012](0012.md) | Portal Test Mémoire CR | OK\* | SYSTEM35 | the memory test | 0006's files, MPORT over the system; 1 bad sector | 0006 |
| [0013](0013.md) | PORTAL.AZM PATCH 2 | OK | TEST | Prologue 1.5 F | MACZ80, EDL, PATCH; tracks 35-39 lost |  |
| [0014](0014.md) | test disquette | OK | COURS | Prologue 1.9 E | TSMG and its read and write tests |  |
| [0015](0015.md) | essais TSMG | OK | VERIF | Prologue 1.9 C (CCMC), VERIF | 0005's, partly blank; VERIF's source deleted |  |
| [0016](0016.md) | Trans Emetteur | OK | TELE12FE | Prologue 1.5 B (telecom) | BSC transmission test, sending side | 0002 |
| [0017](0017.md) | Test Transmission N°2 reception | OK | RETOUR | nothing | transmission test data | 0003 0004 0018 |
| [0018](0018.md) | Test Transmission N°2 reception | OK | RETOUR | nothing | transmission test data | 0003 0004 0017 |
| [0019](0019.md) | Test Automat. | OK | VERIF | Prologue 1.9 C (CCMC), VERIF | the Portal's check, MODENS | 0005 |
| [0020](0020.md) | Verif Epson Automatique | OK | SYST1.9 | Prologue 1.9 A, the Epson test | Epson test, 1.9 tools | 0001 |
| [0021](0021.md) | Test imprimante Epson | OK | SYST1.9 | Prologue 1.9 A, the Epson test | Epson tests | 0020, mostly |
| [0022](0022.md) | Prologue Portal | OK | TESTFLOP | Prologue 1.5 D | floppy tests, IMPRIM | 0007 |
| [0023](0023.md) | Systeme avec sortie Epson | OK | SYSTDV | Prologue 1.9 G (telecom), IMP | 1.9 tools, a printer test | 0011 |
| [0024](0024.md) | Test memoire Portal | OK | PORTAL | the memory test | MPORT and its source |  |
| [0025](0025.md) | Test V24 Portal CDC Modens | OK | TESTFLOP | Prologue 1.5 D | floppy tests, MODENS |  |

\*: 1 corrupted sector, as dumped (the disk's page counts the sectors
whose CRC is bad).

## What is here

* `dumps/`: the HxC dumps (`.afi`), their flux pictures and the
  sleeves' photos.
* `images/`: the disks as raw sector images, which the emulator takes.
* `files/NNNN/`: each disk's files, extracted.
* `NNNN.md`, [software.md](software.md): a page per disk; the programs.
* [leftovers/](leftovers/README.md): the text recovered from the disks'
  free space and from the ends of their files, mostly R2E's sources.
* `extracted/`: versions of `/` and STATUS kept apart (software.md
  section 8).
* `mkboot.py`: a disk the boot ROM starts, from any 8085 program
  (`python3 disks/mkboot.py OUT.img SOURCE.asm`).
* `convert.sh`, `write.sh`, `portal.cfg`: images from the dumps, and
  real disks (below).

## Dumps and images

The dumps use the .AFI file format, which is readable in
[HxC2001_FloppyEmulator](https://github.com/jfdelnero/HxCFloppyEmulator).
Either drag and drop the file in the GUI, or use `hxcfe` to convert it:

```bash
# AFI -> IMD
hxcfe -finput:0022.afi -conv:IMD_IMG -foutput:0022.imd

# AFI -> Raw sectors
hxcfe -finput:0022.afi -conv:RAW_LOADER -foutput:0022.img
```

The images in `images/` are raw sectors, no header: track 0 sectors 1
to 16, then track 1, and so on. A disk formatted for 40 tracks gives
163840 bytes, one formatted for 35 gives 143360. The emulator refuses
any file that is not a whole number of sectors, or is over 40 tracks.

`convert.sh` makes `images/` from `dumps/`, every disk. It takes hxcfe
built from [HxCFloppyEmulator](https://github.com/jfdelnero/HxCFloppyEmulator)'s
sources (`cd build && make HxCFloppyEmulator_cmdline`), by default in
`~/Development/HxCFloppyEmulator/build` (`HXC` to change it).

[emulator/README.md](../emulator/README.md) section 3 says what the images
lack, section 4 what each disk boots to. The PC-1211's disk is not kept
here: [pc1211-portal](https://github.com/fstark/pc1211-portal) makes it,
and the emulator has it built in (`emulator/sdl/disks/`).

## Real disks

A [Greaseweazle](https://github.com/keirf/greaseweazle) (V4.1) reads
and writes real disks, on a 40-track 5.25" drive. `gw`, its tool, is in
a venv at the repository's root (`venv/`, not kept):

    python3 -m venv venv
    venv/bin/pip install git+https://github.com/keirf/greaseweazle@latest
    venv/bin/gw info                  the board, its firmware

To write any 35 or 40 track image, then read it back and compare:

    disks/write.sh IMAGE

(pc1211-portal's `portal/write.sh` writes the PC-1211's disk, built
afresh, through it.)

[portal.cfg](portal.cfg) is the format for gw (`--diskdefs portal.cfg
--format ss40` or `ss35`): side 0 only, 250 kbps MFM, 16 sectors of 256
bytes numbered 1 to 16 in order, as read from 0022. Side 1 is not
touched; old disks often have PC data there.

To read a disk, keep the flux first and decode it after (hxcfe, or `gw
convert --diskdefs disks/portal.cfg --format ss35`):

    venv/bin/gw read --drive 0 --tracks c=0-39 --revs 3 disk.scp

What the setup needs, and what went wrong with it:

- `--drive 0` on every command: the drive answers as Shugart unit 0.
  gw's default, A, gives `No Index`; so does an empty drive.
- `--tracks c=0-39`: past 39 the drive's head is at its stop and gw
  reads junk.
- `venv/bin/gw delays --step 30000`: 30 ms a step, for the drive's slow
  stepper (gw's default is 10 ms). The board keeps it until it is
  unplugged; `gw delays` shows it. write.sh sets it.
- A dirty head reads as an empty side: random flux, no sectors. To
  check, read side 0 of a disk known good (0022 reads in full) with
  `--tracks c=0-4:h=0`. To clean: a cleaning disk and `venv/bin/gw
  clean --drive 0 --cyls 40`.
- Hard-sectored disks (10 holes plus the index: a plain read shows
  revolutions of 20 ms instead of 200, `--hard-sectors` reads them)
  are not for the Portal: the drive gives 11 index pulses a turn, where
  the Portal's disks have one.
- gw's own decoders (`ibm.360`, `ibm.scan`) gave up on a copy-protected
  PC disk (French Word); hxcfe read it.
