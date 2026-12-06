# Prologue on the Portal: the basics

Prologue is R2E's disk operating system for the Micral machines; the
Portal runs a version of it. This page is drawn from the R2E manual
([r2e_prologue.pdf](r2e_prologue.pdf), December 1979, written for the
Z80 Micrals) and checked on disk 0010 (Prologue 1.5) in the emulator
(pc1211 repo, `machine/portal`). Where the Portal differs from the
manual, it says so.

## Booting

The boot ROM's Return reads the disk from sector 128 (byte 8000h): the
system, always the first file of the catalog (`SYSTPOT.O` on disk
0010), lives there. Prologue prints its banner on the printer and shows
its prompt:

```
-> _
```

Some disks run a command at boot, such as `EX,VERIF` or `EX,TESTIMP`.

## Commands

A command is a program file loaded from the disk, run, and left when it
ends; Prologue then closes any open file and shows `->` again.

```
-> [&ADR,] PROGRAM [,param1, param2 ...]
```

* `PROGRAM` is a file of type O. `CP` runs `CP.O`, `/` runs `/.O`.
* `&ADR,` loads it at another address (hex). Rarely needed.
* Parameters are separated by commas; spaces around them are allowed.
  Numbers are decimal, or hex after a slash: `/F` is 15.
* The name alone (`CP` then Return) loads the program and shows a comma
  for the rest of the command (`-> CP,_`), so the disks can be changed
  first. That is how a single-drive machine copies disks.

## File names

```
[SUPPORT.]NAME[-TYPE][:KEYS]
```

* `NAME`: 1 to 7 characters.
* `TYPE`: one letter. `S` a text (source) file, `O` a program. The
  listings write the separator as a dash: `CP-O`, `TEST-S`.
* `SUPPORT`: the drive. `FL0` and `FL1` are floppy drives 0 and 1, `DS0`
  a hard disk. Programs come from the system support by default, files
  from the user support.
* `KEYS`: 1 to 4 characters of access keys.
* `LO` is the printer, `CO` the console.

## Listing the disk: `/`

| Command | Does (checked on disk 0010) |
|---|---|
| `/` | the catalog, scrolled through the display |
| `/,LIS=LO` | the catalog on the printer |
| `/,GR` | every file with its granules: `TR-O : 4: (3, 3) (7, 7) ...` |
| `/,GR,LIS=LO` | the same on the printer |
| `/,SYSTPOT-O` | one file's granules |
| `/,FL0` | the catalog of floppy drive 0 |

The manual's `/,LO` for the printer does not work on the Portal: `LO`
is taken for a file name (`.ER.40`). `GR` is not in the manual.

The catalog's header:

```
VOL: SYST        NBFIC = 63   LG.GR: 16   OCCUP: 35/34
```

* `VOL`: the disk's name.
* `NBFIC`: nombre de fichiers, the catalog's size.
* `LG.GR`: the granule's length in sectors. Files are allocated in
  granules: 16 sectors, 4 KB.
* `OCCUP`: granules on the disk / granules in use.

The display is one line: long output scrolls through it. Sending it to
the printer is easier to read.

## The other base programs (from the manual, not tried)

| Command | Does |
|---|---|
| `ED,FILE` | the text editor, for S files; creates FILE if missing |
| `CP,CV,NAME[,LGGR][,NBFIC][,P]` | creates a volume (P: formats it first, after a Q/N question) |
| `CP,CF,FILE` | creates a file |
| `CP,SF,FILE` | deletes a file |
| `CP,RF,FILE1,FILE2` | renames a file |
| `CP,DF,FILE1,FILE2` | copies a file |
| `CP,DV,FL0,FL1[,I]` | copies every file of a disk to another |
| `EDL,...` | the linker |
| `MM` | MOMIC, the debug monitor |

The manual's assembler, `AZM`, is not on the Portal disks; `TR`, a
compiler for R2E's BAL language, is. `EX`, `ASG`, `IMP`, `TELECOM`,
`STATUS` are not in the manual ([software](../software/README.md)).

## Errors

An error shows `.ER.nn #` and beeps (nn in decimal). `.ER.40` is
"Fichier inexistant": a mistyped command looks for a program of that
name.

| Code | Error |
|---|---|
| 01 | unité non prête |
| 02 | erreur lecture ou écriture |
| 03 | erreur recherche piste |
| 04 | paramètre incorrect dans un descripteur d'E/S (secteur inexistant) |
| 05 | protection écriture |
| 06 | erreur contrôleur périphérique |
| 07 | erreur de synchronisation sur le secteur adressé |
| 10-15 | secteurs de remplacement, secteurs invalides, formatage détruit |
| 30 | syntaxe nom de support ou fichier incorrecte |
| 31 | numéro de périphérique inconnu |
| 32 | unité non gérée par le système |
| 33 | fichier de type incorrect |
| 34 | syntaxe adresse de chargement incorrecte |
| 35 | externe non résolu au chargement |
| 36 | enregistrement incorrect dans un fichier objet |
| 37 | défaut mémoire au chargement |
| 40 | fichier inexistant |
| 41 | fichier déjà existant |
| 42 | fichier fermé |
| 43 | fichier déjà ouvert |
| 45 | fichier comportant trop de blocs d'extension |
| 46 | débordement du volume |
| 47 | clés d'accès incorrectes |
| 48 | fin de fichier |
| 49 | catalogue saturé |
| 50 | numéro logique incorrect |
| 51 | table des numéros logiques saturée |
| 53 | adresse disque inconnue dans un fichier |
| 54 | volume non créé par le système de fichiers |
