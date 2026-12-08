# R2E/CCMC Portal

**Try an emulated Portal in your browser: https://fstark.github.io/portal/**
(boot ROM, Prologue, and a [PC-1211](https://github.com/fstark/pc1211-portal)
written for it; the emulator is in [emulator](emulator))

The Portal is a computer co-designed by CCMC and R2E, released in 1980 to the French market.

Why spend valuable time on a weird French luggable computer designed for accountants?

Excellent question! Well, I have bought one, and it doesn't work, so it is important to understand its details to restore the machine is an good state.

Also, I intend to write code for the portal (like a debug ROM) and interoperate with it, so understanding its hardware is a must.

## Structure

* [debug](debug): Custom debug ROM, and probe.asm, a probe of the machine
* [disks](disks): The 25 floppies of the box Jeff found, the only Portal
  disks online: dumps, images, their files, a page per disk, what the
  software is ([software](disks/software.md)), and reading and writing
  real disks
* [docs](docs): Some marketing documents, datasheets and reverse-engineering.
  * [filesystem](docs/filesystem.md): Anatomy of the floppy disks & Prologue filesystem
  * [findings](docs/findings.md): Software reverse-engineering and some history
  * [hardware](docs/hardware.md): Hardware specs, details and datasheets
  * [machines](docs/machines.md): List of known machines and their revisions
  * [ports](docs/ports.md): The I/O ports, as the emulator implements them
* [emulator](emulator): The Portal emulator, headless, its 8085
  ([i8085](emulator/i8085)), and its SDL front end, native and web
  ([README](emulator/README.md))
* [ext/retro-re](https://github.com/fstark/retro-re): the assembler (asl)
  and the reverse-engineering tools, shared with other projects (a git
  submodule: clone with `--recursive`)
* [images](images): Pictures
* [roms](roms): ROM dumps and disassembly

## Pictures

![The Portal](images/portal.jpg)

![After re-cap and a custom ROM](images/boot1.jpg)
