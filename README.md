# R2E/CCMC Portal

**Try an emulated Portal in your browser: https://fstark.github.io/pc1211/portal/**
(boot ROM, Prologue and a PC-1211 written for it; the emulator lives in the
[pc1211](https://github.com/fstark/pc1211) repo for now)

The Portal is a computer co-designed by CCMC and R2E, released in 1980 to the French market.

Why spend valuable time on a weird French luggable computer designed for accountants?

Excellent question! Well, I have bought one, and it doesn't work, so it is important to understand its details to restore the machine is an good state.

Also, I intend to write code for the portal (like a debug ROM) and interoperate with it, so understanding its hardware is a must.

## Structure

* [debug](debug): Custom debug ROM
* [disks](disks): Floppy disk dumps
* [docs](docs): Some marketing documents, datasheets and reverse-engineering.
  * [filesystem](docs/filesystem.md): Anatomy of the floppy disks & Prologue filesystem
  * [findings](docs/findings.md): Software reverse-engineering and some history
  * [hardware](docs/hardware.md): Hardware specs, details and datasheets
  * [machines](docs/machines.md): List of known machines and their revisions
* [images](images): Pictures
* [roms](roms): ROM dumps and disassembly
* [software](software): Extracted software

## Pictures

![The Portal](images/portal.jpg)

![After re-cap and a custom ROM](images/boot1.jpg)
