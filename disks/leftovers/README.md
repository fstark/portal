# Leftovers: what the free space and the files' ends hold

Text recovered from the disk images: from the free granules (deleted files and older contents), from the tracks past the volume, and from the slack of the files (after the end record of an O file or the ^Z of an S file, to the end of its last granule). Each run of at least 64 printable characters was kept, once: a run found in another, or in a live file, is listed with it ("also") and not kept again. Lines end in LF here; on the disks, CR LF. The text breaks where the sectors of another file begin.

Most of it is source code: R2E's Z80 assembler sources (MACZ80 syntax; the Portal's 8085 runs the 8080 subset) and BAL programs. A program's slack often holds its own source: R2E assembled the programs on such disks, and the source was what the object file's granules held before **guess**. How each piece was placed: **seen** where its messages are in the program, **guess** where only its comments or its place say so.

"At" is where the text starts on the disk, as track and sector (sectors 1-16); "also" lists the other places holding it.

Object code too: Prologue's object records (software.md section 1) are recognised wherever they are, cut or not, and compared with the programs on the disks. What is not one of them is kept in [binary/](#binary-pieces), as the records found; a whole one in recovered/. Old code survives mostly as ends: a granule reused is overwritten from its start, so in a file's slack only the end of what was there before is left, never its header.

## Recovered files

Files still whole: deleted ones whose granules were not reused, and one in a file's unused granule (the object file from its header to its end record, the text up to its ^Z).

| File | Disk | Entry | Granules | Bytes | What |
|---|---|---|---|---|---|
| [0008-TR-O](recovered/0008-TR-O) | 0008 | `?R-O` | 2-3 6-7 14 | 19220 | TR Vrs 3.6-1, complete (also on 0009) |
| [0015-VERIF-S.txt](recovered/0015-VERIF-S.txt) | 0015 | `?ERIF-S` | 3 7 | 5693 | an older VERIF source, complete |
| [0008-P-S.txt](recovered/0008-P-S.txt) | 0008 | `?EST-S` | 20 | 99 | a small BAL test: ASK "MONTANT =" (also on 0009) |
| [0014-COM-S.txt](recovered/0014-COM-S.txt) | 0014 | `?OM-S` | 28 | 336 | an older TSMG command file, with 0008's line |
| [0005-1-S.txt](recovered/0005-1-S.txt) | 0005 | `?1-S` | 22 | 23 | command file: EX,DUPLIC then ASG,CI,T1 (also on 0019) |
| [0007-OI-S.txt](recovered/0007-OI-S.txt) | 0007 | `?OI-S` | 34 | 58 | command file: EX,DUPLIC with spaces, ASG,CI,TEST |
| [0003-MODENS-O](recovered/0003-MODENS-O) | 0003 | (none) | 25, STATUS-O's second | 166 | MODENS, another build: after the character 8CH (not 18H) it waits 1 (not 5): whole (in STATUS-O's second granule on 0003, 0004, 0006, 0007, 0012, 0014, 0017, 0018, 0022, 0025) |

## Sources of the programs on the disks

### slash/

Z80 source of `/`, the catalog lister: directory reading, the `LIS=LO` option, its error codes. The portal repo's software/slash has three of these. **seen** (its messages)

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0001-SLASH-O-slack.txt](slash/0001-SLASH-O-slack.txt) | 0001 | /-O slack (1.9 (the portal repo's software/slash/A.partial.asm)) | T12 S14 | 4864 | 0005 /-O slack, 0008 /-O slack, 0009 /-O slack, 0011 /-O slack, 0015 /-O slack, 0019 /-O slack, 0020 /-O slack, 0021 /-O slack, 0023 /-O slack |
| [0002-LIST-O-slack.txt](slash/0002-LIST-O-slack.txt) | 0002 | LIST-O slack (1.5 (software/slash/B.partial.asm)) | T14 S12 | 5376 | 0006 /-O slack, 0007 /-O slack, 0010 /-O slack, 0012 /-O slack, 0014 /-O slack, 0016 LIST-O slack, 0022 /-O slack, 0025 /-O slack |
| [0005-SLASH-O-slack.txt](slash/0005-SLASH-O-slack.txt) | 0005 | /-O slack (1.9) | T13 S1 | 1016 |  |
| [0013-SLASH-O-slack.txt](slash/0013-SLASH-O-slack.txt) | 0013 | /-O slack (1.5, 0013's (software/slash/C.partial.asm)) | T24 S12 | 5376 |  |

### asg/

Z80 source of ASG: parameters, table of branches and mnemonics, printing a file. **guess** (comments; found in ASG-O's slack)

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0001-ASG-O-slack.txt](asg/0001-ASG-O-slack.txt) | 0001 | ASG-O slack | T15 S10 | 1792 | 0005 ASG-O slack, 0011 ASG-O slack, 0019 ASG-O slack, 0020 ASG-O slack, 0021 ASG-O slack, 0023 ASG-O slack |
| [0006-ASG-O-slack.txt](asg/0006-ASG-O-slack.txt) | 0006 | ASG-O slack | T24 S6 | 6912 | 0007 ASG-O slack, 0012 ASG-O slack, 0013 ASG-O slack, 0014 free g25, 0022 ASG-O slack, 0025 ASG-O slack |

### cps/

Z80 source of CPS, the sector copy: "OK COPIE POSSIBLE", "REGARDER LE NOM DU VOLUME DEST.", descriptors, its messages ("SUPPORTS DIFFERENTS", "(O/N) :"). **seen** (its messages)

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0006-CPS-O-slack.txt](cps/0006-CPS-O-slack.txt) | 0006 | CPS-O slack | T18 S11 | 4220 | 0007 CPS-O slack, 0012 CPS-O slack, 0013 CPS-O slack, 0014 CPS-O slack, 0022 CPS-O slack, 0025 CPS-O slack |
| [0006-CPS-O-slack-2.txt](cps/0006-CPS-O-slack-2.txt) | 0006 | CPS-O slack | T19 S11 | 1411 | 0007 CPS-O slack, 0012 CPS-O slack, 0013 CPS-O slack, 0014 CPS-O slack, 0022 CPS-O slack, 0025 CPS-O slack |
| [0006-FM-O-slack.txt](cps/0006-FM-O-slack.txt) | 0006 | FM-O slack (in FM-O's slack) | T14 S4 | 4983 | 0007 FM-O slack, 0010 FM-O slack, 0012 FM-O slack, 0013 FM-O slack, 0014 FM-O slack, 0022 FM-O slack, 0025 FM-O slack |

### ed/

Z80 source of ED (EDMIC): opening with or without creation, its messages. **seen** (its messages)

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0006-ED-O-slack.txt](ed/0006-ED-O-slack.txt) | 0006 | ED-O slack | T28 S16 | 4352 | 0007 ED-O slack, 0010 TRANSP-S slack, 0012 ED-O slack, 0014 free g28-29, 0022 ED-O slack, 0025 ED-O slack |

### ex/

Z80 source of EX, BAL's runtime: CONV, BCD and string conversions. **guess**

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0002-EX-O-slack.txt](ex/0002-EX-O-slack.txt) | 0002 | EX-O slack | T23 S14 | 768 | 0006 EX-O slack, 0007 EX-O slack, 0010 EX-O slack, 0012 EX-O slack, 0014 free g4-7, 0016 EX-O slack, 0022 EX-O slack, 0025 EX-O slack |

### fm/

Z80 source of FM: its error codes, the command's syntax. **guess** (found in FM-O's slack)

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0006-FM-O-slack.txt](fm/0006-FM-O-slack.txt) | 0006 | FM-O slack | T14 S3 | 491 | 0007 FM-O slack, 0010 FM-O slack, 0012 FM-O slack, 0013 FM-O slack, 0014 FM-O slack, 0022 FM-O slack, 0025 FM-O slack |
| [0006-FM-O-slack-2.txt](fm/0006-FM-O-slack-2.txt) | 0006 | FM-O slack | T15 S8 | 397 | 0007 FM-O slack, 0010 FM-O slack, 0012 FM-O slack, 0013 FM-O slack, 0014 FM-O slack, 0022 FM-O slack, 0025 FM-O slack |

### imp/

IMP-S, other versions of it (the live one is on 0010).

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0010-IMP-S-slack.txt](imp/0010-IMP-S-slack.txt) | 0010 | IMP-S slack | T21 S7 | 511 | 0010 free g32 |
| [0010-free-g32.txt](imp/0010-free-g32.txt) | 0010 | free g32 | T32 S2 | 1245 | 0001 IMP-O slack (nearly all) |

### loext/

Z80 source of LOEXT: "RELAIS SYSTEME", "RELAIS PROLOGUE", "RELAIS PHYSIQUE VOIE ASYNCHRONE", ENTRY LO? and TPLO?. **seen**

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0010-LOEXT-O-slack.txt](loext/0010-LOEXT-O-slack.txt) | 0010 | LOEXT-O slack | T4 S2 | 1520 |  |

### mac/

Z80 source of MACZ80: symbol table handling (EQU, ENTRY, EXTRN). **guess** (found in MAC-O's slack)

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0013-MAC-O-slack.txt](mac/0013-MAC-O-slack.txt) | 0013 | MAC-O slack | T20 S5 | 7168 |  |

### mem/

The source of MEM-O: "PARAM CONTIENT LA VALEUR A TESTER (00 A FF)", "ASSEMBLAGE EN RELOGEABLE PAS DE ORG". **seen**

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0005-MEM-O-slack.txt](mem/0005-MEM-O-slack.txt) | 0005 | MEM-O slack | T25 S2 | 820 | 0015 MEM-O slack, 0019 MEM-O slack |

### mm/

Z80 source of MOMIC: choosing the output device, page feed on the printer. **guess** (found in MM-O's slack)

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0002-MM-O-slack.txt](mm/0002-MM-O-slack.txt) | 0002 | MM-O slack | T17 S6 | 2816 | 0006 MM-O slack, 0007 MM-O slack, 0010 MM-O slack, 0012 MM-O slack, 0013 MM-O slack, 0014 free g23, 0016 MM-O slack, 0022 MM-O slack, 0025 MM-O slack |

### modimp/

Z80 source of MODIMP or MODENS: "TEST DE PRESENCE CARACTERE", ENTRY LO?. **seen**

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0013-MODIMP-O-slack.txt](modimp/0013-MODIMP-O-slack.txt) | 0013 | MODIMP-O slack | T34 S4 | 1116 |  |
| [0013-MODIMP-O-slack-2.txt](modimp/0013-MODIMP-O-slack-2.txt) | 0013 | MODIMP-O slack | T34 S2 | 639 |  |

### mport/

MPORT-S, other versions of it (the live one is on 0024).

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0012-SYSTPOR-O-slack.txt](mport/0012-SYSTPOR-O-slack.txt) | 0012 | SYSTPOR-O slack | T8 S5 | 3073 | 0024 MPORT-O slack |
| [0024-MPORT-S-slack.txt](mport/0024-MPORT-S-slack.txt) | 0024 | MPORT-S slack | T17 S12 | 322 |  |

### patch/

Z80 source of PATCH: unit, file, sector, the disk address. **guess** (its prompts)

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0006-TEXT-S-slack.txt](patch/0006-TEXT-S-slack.txt) | 0006 | TEXT-S slack | T19 S10 | 1792 | 0012 TEXT-S slack, 0013 PATCH-O slack, 0025 TEXT-S slack |

### status/

Z80 source of STATUS: its messages and start. The portal repo's software/status/A.partial.asm. **seen**

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0003-STATUS-O-slack.txt](status/0003-STATUS-O-slack.txt) | 0003 | STATUS-O slack (software/status/A.partial.asm) | T24 S7 | 2560 | 0004 STATUS-O slack, 0006 STATUS-O slack, 0007 STATUS-O slack, 0012 STATUS-O slack, 0014 STATUS-O slack, 0017 STATUS-O slack, 0018 STATUS-O slack, 0022 STATUS-O slack, 0025 STATUS-O slack |

## Pieces of Prologue and of drivers

### ngf/

Z80 source of the NGF, Prologue's file system ("noyau de gestion de fichiers"): `*TITLE 'CREATION + OUVERTURE'`, the table of the functions (AGFC: grow a file, rename...), the error codes (46 DEBORDEMENT VOLUME, 47 ERREUR CLE, 48 FIN DE FICHIER), memory allocation, initialisation.

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0008-free-g12-14.txt](ngf/0008-free-g12-14.txt) | 0008 | free g12-14 | T12 S14 | 4864 | 0009 free g12-14 |
| [0008-free-g12-14-2.txt](ngf/0008-free-g12-14-2.txt) | 0008 | free g12-14 | T12 S4 | 1280 | 0009 free g12-14 |
| [0008-free-g12-14-3.txt](ngf/0008-free-g12-14-3.txt) | 0008 | free g12-14 | T12 S10 | 768 | 0009 free g12-14 |
| [0008-free-g16-20.txt](ngf/0008-free-g16-20.txt) | 0008 | free g16-20 | T20 S9 | 2048 | 0009 free g16-20 |
| [0008-free-g25-34.txt](ngf/0008-free-g25-34.txt) | 0008 | free g25-34 | T25 S16 | 256 | 0009 free g25-34 |

### disk-io/

The documentation of an I/O descriptor: function 00H characteristics, 40H read, 80H write with check, 82H without, 49H status; units 0-3; then the error descriptions.

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0010-TEST-S-slack.txt](disk-io/0010-TEST-S-slack.txt) | 0010 | TEST-S slack | T20 S7 | 2560 |  |

### async/

A driver for the serial line (Transpac, LOEXT's family): the interface's bits. Output: bit 2 DTR, bit 3 "SDB selection debit binaire (no use)" (bits 0-1 cut off; RTS among them, it seems). Input: bit 0 ready in, 1 error, 2 DSR, 3 CD (carrier), 4 CTS, 7 ready out. Then the line's error codes (54H CONNECTION DEJA ETABLIE, 51H MODEM NON PRET...).

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0010-LOEXT-O-slack.txt](async/0010-LOEXT-O-slack.txt) | 0010 | LOEXT-O slack | T4 S7 | 6415 |  |
| [0010-TRANSP-S-slack.txt](async/0010-TRANSP-S-slack.txt) | 0010 | TRANSP-S slack | T26 S13 | 305 |  |

### bsc/

A BSC line driver: "RECEPTION BUFFER", "EMISSION DU BUFFER", "SEQUENCES COMMUNES EMISSION RECEPTION". In the slack of many command files: it was edited on these disks.

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0006-TEST-S-slack.txt](bsc/0006-TEST-S-slack.txt) | 0006 | TEST-S slack | T33 S1 | 4009 | 0012 TEST-S slack, 0025 COPIE-S slack (nearly all) |
| [0006-TESTV-S-slack.txt](bsc/0006-TESTV-S-slack.txt) | 0006 | TESTV-S slack | T32 S10 | 1792 | 0012 TESTV-S slack |
| [0007-TEST-S-slack.txt](bsc/0007-TEST-S-slack.txt) | 0007 | TEST-S slack | T33 S1 | 4044 |  |
| [0011-TESTIMP-S-slack.txt](bsc/0011-TESTIMP-S-slack.txt) | 0011 | TESTIMP-S slack | T5 S1 | 3862 | 0023 TESTIMP-S slack |
| [0022-TEST-S-slack.txt](bsc/0022-TEST-S-slack.txt) | 0022 | TEST-S slack | T33 S1 | 4026 | 0025 TEST-S slack |

### tm/

A driver for a resource "TM" (telecom): "S-P EMISSION (APPEL A TRANS)", "AIGUILLAGE PASSIF -- ACTIF", "TRAITEMENT D'INITIALISATION MACHINE ACTIVE", and its messages: "Attention la machine dispose maintenant d'une nouvelle ressource : 'TM' et l'adresse de chargement des overlay a ete modifiee", "The computer becomes now passive . freeing by hitting escape".

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0001-free-g27.txt](tm/0001-free-g27.txt) | 0001 | free g27 | T27 S12 | 1280 | 0011 TELECOM-O slack, 0020 free g27, 0021 free g27, 0023 TELECOM-O slack |
| [0001-free-g33-34.txt](tm/0001-free-g33-34.txt) | 0001 | free g33-34 | T34 S4 | 2817 |  |
| [0006-TESTV-S-slack.txt](tm/0006-TESTV-S-slack.txt) | 0006 | TESTV-S slack (messages) | T32 S5 | 182 | 0012 TESTV-S slack |
| [0006-TESTV-S-slack-2.txt](tm/0006-TESTV-S-slack-2.txt) | 0006 | TESTV-S slack (messages) | T32 S6 | 179 | 0012 TESTV-S slack |
| [0006-TESTV-S-slack-3.txt](tm/0006-TESTV-S-slack-3.txt) | 0006 | TESTV-S slack (messages) | T32 S7 | 64 | 0012 TESTV-S slack |
| [0011-LAAUTO-S-slack.txt](tm/0011-LAAUTO-S-slack.txt) | 0011 | LAAUTO-S slack | T13 S1 | 4090 | 0001 free g33-34, 0020 free g33-34, 0021 free g33-34, 0023 LAAUTO-S slack |

### console/

A screen driver (cursor, roll-up, attributes) with Z80-only instructions (CPIR, JR): not for the Portal's 8085; another R2E machine's.

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0008-free-g16-20.txt](console/0008-free-g16-20.txt) | 0008 | free g16-20 | T17 S2 | 3844 | 0001 FM-O slack, 0009 free g16-20, 0011 FM-O slack, 0020 FM-O slack, 0021 FM-O slack, 0023 FM-O slack |

### qume/

A listing by "MACZ80-V2.6" (a later version than 0013's 2.2) of a driver for a Qume 80-30 printer ("OCTETS D'ENTREE - SORTIE (80-30)", "LIENS AVEC PROLOGUE"), headed "PROLOGUE -- V 1.6".

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0001-TR-O-slack.txt](qume/0001-TR-O-slack.txt) | 0001 | TR-O slack | T32 S13 | 933 | 0005 free g26, 0008 free g12-14, 0009 free g12-14, 0011 TR-O slack, 0015 free g26, 0019 free g26, 0020 TR-O slack, 0021 TR-O slack, 0023 TR-O slack |
| [0001-TR-O-slack-2.txt](qume/0001-TR-O-slack-2.txt) | 0001 | TR-O slack | T32 S12 | 346 | 0005 free g26, 0008 free g12-14, 0009 free g12-14, 0011 TR-O slack, 0015 free g26, 0019 free g26, 0020 TR-O slack, 0021 TR-O slack, 0023 TR-O slack |

## BAL programs

### bal-telecom-v2/

Versions of "***UTIL TEST TELECOM PORTAL V2**", the BSC transmission test's next version (TRANS-S is V1): 500 records, "MODE ESCLAVE ? (O/N)", "TRANSPARENT ? (O/N)", "LONG ENREG (1=80, 2=128)".

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0001-TESTIMP-S-slack.txt](bal-telecom-v2/0001-TESTIMP-S-slack.txt) | 0001 | TESTIMP-S slack | T1 S6 | 2812 | 0020 TESTIMP-S slack, 0021 TESTIMP-S slack |
| [0001-free-g11.txt](bal-telecom-v2/0001-free-g11.txt) | 0001 | free g11 | T11 S5 | 2725 | 0020 free g11 |
| [0001-free-g29.txt](bal-telecom-v2/0001-free-g29.txt) | 0001 | free g29 | T29 S3 | 2816 | 0020 free g29 |
| [0001-free-g29-2.txt](bal-telecom-v2/0001-free-g29-2.txt) | 0001 | free g29 | T29 S1 | 240 | 0020 free g29 |
| [0001-free-g33-34.txt](bal-telecom-v2/0001-free-g33-34.txt) | 0001 | free g33-34 | T33 S16 | 110 | 0020 free g33-34, 0021 free g33-34 |
| [0002-TRANS-S-slack.txt](bal-telecom-v2/0002-TRANS-S-slack.txt) | 0002 | TRANS-S slack | T33 S15 | 289 | 0001 free g11, 0011 free g23, 0011 free g26-27, 0016 TRANS-S slack, 0020 free g11, 0023 free g23, 0023 free g26-27 |
| [0011-free-g26-27.txt](bal-telecom-v2/0011-free-g26-27.txt) | 0011 | free g26-27 | T26 S2 | 4222 | 0011 free g33-34, 0023 free g26-27, 0023 free g33-34 |
| [0011-free-g26-27-2.txt](bal-telecom-v2/0011-free-g26-27-2.txt) | 0011 | free g26-27 | T27 S2 | 3607 | 0001 free g33-34, 0011 free g23, 0020 free g33-34, 0021 free g33-34, 0023 free g23, 0023 free g26-27 |
| [0011-free-g33-34.txt](bal-telecom-v2/0011-free-g33-34.txt) | 0011 | free g33-34 | T33 S2 | 3005 | 0023 free g33-34 |
| [0021-EPSON-S-slack.txt](bal-telecom-v2/0021-EPSON-S-slack.txt) | 0021 | EPSON-S slack | T29 S3 | 2613 |  |

### bal-verif/

Versions of VERIF's source: "CONTROLE MANUEL OU AUTOMATIQUE ?", "MONTER DKT 'MEM'", the report.

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0005-LAAUTO-S-slack.txt](bal-verif/0005-LAAUTO-S-slack.txt) | 0005 | LAAUTO-S slack | T11 S1 | 1551 | 0015 LAAUTO-S slack, 0019 LAAUTO-S slack |
| [0005-LAAUTO-S-slack-2.txt](bal-verif/0005-LAAUTO-S-slack-2.txt) | 0005 | LAAUTO-S slack | T11 S7 | 462 | 0015 LAAUTO-S slack, 0019 LAAUTO-S slack |
| [0005-free-g3.txt](bal-verif/0005-free-g3.txt) | 0005 | free g3 | T3 S1 | 4096 | 0015 free g3, 0019 free g3 |
| [0005-free-g30-34.txt](bal-verif/0005-free-g30-34.txt) | 0005 | free g30-34 | T32 S3 | 2002 | 0019 free g30-34 |
| [0005-free-g30-34-2.txt](bal-verif/0005-free-g30-34-2.txt) | 0005 | free g30-34 | T31 S9 | 451 | 0005 free g30-34, 0019 free g30-34 |
| [0005-free-g30-34-3.txt](bal-verif/0005-free-g30-34-3.txt) | 0005 | free g30-34 | T33 S8 | 316 | 0019 free g30-34 |
| [0005-free-g30-34-4.txt](bal-verif/0005-free-g30-34-4.txt) | 0005 | free g30-34 | T32 S1 | 256 | 0019 free g30-34 |
| [0005-free-g30-34-5.txt](bal-verif/0005-free-g30-34-5.txt) | 0005 | free g30-34 | T31 S1 | 171 | 0019 free g30-34 |
| [0005-free-g7.txt](bal-verif/0005-free-g7.txt) | 0005 | free g7 | T7 S7 | 2499 | 0015 free g7, 0019 free g7 |
| [0005-free-g7-2.txt](bal-verif/0005-free-g7-2.txt) | 0005 | free g7 | T7 S1 | 1596 | 0015 free g7, 0019 free g7 |

### bal-duplic/

Versions of DUPLIC's source, one with "RETOUR A COPIE (CR) FIN (ESC)", "AUTRE UTILITAIRE ???? (O,N)".

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0005-free-g30-34.txt](bal-duplic/0005-free-g30-34.txt) | 0005 | free g30-34 | T31 S1 | 1936 | 0019 free g30-34 |
| [0005-free-g30-34-2.txt](bal-duplic/0005-free-g30-34-2.txt) | 0005 | free g30-34 | T32 S11 | 562 | 0019 free g30-34 |

### bal-testimp/

Versions of the Epson printer tests (TESTIMP, EPSON).

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0001-LAAUTO-S-slack.txt](bal-testimp/0001-LAAUTO-S-slack.txt) | 0001 | LAAUTO-S slack | T26 S1 | 711 | 0020 LAAUTO-S slack, 0021 LAAUTO-S slack |
| [0001-LAAUTO-S-slack-2.txt](bal-testimp/0001-LAAUTO-S-slack-2.txt) | 0001 | LAAUTO-S slack | T26 S3 | 295 | 0020 LAAUTO-S slack, 0021 LAAUTO-S slack |
| [0001-free-g11.txt](bal-testimp/0001-free-g11.txt) | 0001 | free g11 | T11 S2 | 1008 | 0020 free g11 |
| [0021-free-g27.txt](bal-testimp/0021-free-g27.txt) | 0021 | free g27 | T27 S2 | 336 |  |

### bal-transpac/

The end of TEST-S's Transpac test, another version.

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0010-TEST-S-slack.txt](bal-transpac/0010-TEST-S-slack.txt) | 0010 | TEST-S slack | T20 S3 | 304 |  |

## Other

### commands/

Command files: `CP,DF,ASGDIAG-S,LO`, CPS loops, STATUS of both drives.

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0012-free-g34-39.txt](commands/0012-free-g34-39.txt) | 0012 | free g34-39 | T34 S1 | 370 |  |
| [0012-free-g34-39-2.txt](commands/0012-free-g34-39-2.txt) | 0012 | free g34-39 | T34 S1 | 141 |  |
| [0013-free-g26.txt](commands/0013-free-g26.txt) | 0013 | free g26 | T26 S1 | 235 |  |

### tsmg-commands/

TSMG command lines, like COM-S's.

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0008-COM-S-slack.txt](tsmg-commands/0008-COM-S-slack.txt) | 0008 | COM-S slack | T24 S1 | 197 | 0009 COM-S slack |
| [0008-free-g16-20.txt](tsmg-commands/0008-free-g16-20.txt) | 0008 | free g16-20 | T16 S1 | 417 | 0009 free g16-20 |
| [0008-free-g16-20-2.txt](tsmg-commands/0008-free-g16-20-2.txt) | 0008 | free g16-20 | T16 S1 | 94 | 0009 free g16-20 |
| [0014-free-g28-29.txt](tsmg-commands/0014-free-g28-29.txt) | 0014 | free g28-29 | T28 S2 | 432 |  |
| [0014-free-g28-29-2.txt](tsmg-commands/0014-free-g28-29-2.txt) | 0014 | free g28-29 | T28 S1 | 335 |  |

### pascal-mt86/

Text of the Pascal/MT+86 Release 3.0 documentation (Installation Guide, Utility Program Operation, Manual Errata, Information Notes), March 1982: disk 0007 was a CP/M-86 disk before.

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0007-free-g34-39.txt](pascal-mt86/0007-free-g34-39.txt) | 0007 | free g34-39 | T36 S1 | 3449 |  |
| [0007-free-g34-39-2.txt](pascal-mt86/0007-free-g34-39-2.txt) | 0007 | free g34-39 | T36 S14 | 2551 |  |
| [0007-free-g34-39-3.txt](pascal-mt86/0007-free-g34-39-3.txt) | 0007 | free g34-39 | T37 S8 | 2190 |  |

### misc/

The rest: BAL's keyword tables (TR, EX), the system's character table, printer test patterns, CP's and Prologue's messages, pieces too small to place.

| File | Disk | Where | At | Bytes | Also |
|---|---|---|---|---|---|
| [0001-CPS-O-slack.txt](misc/0001-CPS-O-slack.txt) | 0001 | CPS-O slack | T20 S14 | 768 | 0011 CPS-O slack, 0020 CPS-O slack, 0021 CPS-O slack, 0023 CPS-O slack |
| [0001-IMP-O-slack.txt](misc/0001-IMP-O-slack.txt) | 0001 | IMP-O slack | T16 S6 | 104 | 0010 IMP-O slack, 0011 IMP-O slack, 0020 IMP-O slack, 0021 IMP-O slack, 0023 IMP-O slack |
| [0002-CP-O-slack.txt](misc/0002-CP-O-slack.txt) | 0002 | CP-O slack | T2 S16 | 256 | 0010 CP-O slack, 0010 free g32, 0013 CP-O slack, 0016 CP-O slack |
| [0002-CP-O-slack-2.txt](misc/0002-CP-O-slack-2.txt) | 0002 | CP-O slack | T3 S1 | 95 | 0002 CP-O slack, 0006 CP-O slack, 0007 CP-O slack, 0010 CP-O slack, 0012 CP-O slack, 0013 CP-O slack, 0014 CP-O slack, 0016 CP-O slack, 0022 CP-O slack, 0025 CP-O slack |
| [0005-free-g26.txt](misc/0005-free-g26.txt) | 0005 | free g26 | T26 S9 | 252 | 0015 free g26, 0019 free g26 |
| [0005-free-g26-2.txt](misc/0005-free-g26-2.txt) | 0005 | free g26 | T26 S7 | 251 | 0015 free g26, 0019 free g26 |
| [0005-free-g26-3.txt](misc/0005-free-g26-3.txt) | 0005 | free g26 | T26 S7 | 133 | 0015 free g26, 0019 free g26 |
| [0005-free-g26-4.txt](misc/0005-free-g26-4.txt) | 0005 | free g26 | T26 S10 | 87 | 0015 free g26, 0019 free g26 |
| [0006-TEXT-S-slack.txt](misc/0006-TEXT-S-slack.txt) | 0006 | TEXT-S slack | T19 S1 | 229 | 0012 TEXT-S slack, 0025 TEXT-S slack |
| [0008-COM-S-slack.txt](misc/0008-COM-S-slack.txt) | 0008 | COM-S slack | T24 S3 | 77 | 0009 COM-S slack |
| [0008-free-g12-14.txt](misc/0008-free-g12-14.txt) | 0008 | free g12-14 | T14 S8 | 251 | 0009 free g12-14 |
| [0008-free-g12-14-2.txt](misc/0008-free-g12-14-2.txt) | 0008 | free g12-14 | T14 S10 | 251 | 0009 free g12-14 |
| [0008-free-g12-14-3.txt](misc/0008-free-g12-14-3.txt) | 0008 | free g12-14 | T14 S11 | 195 | 0009 free g12-14 |
| [0008-free-g12-14-4.txt](misc/0008-free-g12-14-4.txt) | 0008 | free g12-14 | T14 S7 | 96 | 0009 free g12-14 |
| [0008-free-g16-20.txt](misc/0008-free-g16-20.txt) | 0008 | free g16-20 | T20 S1 | 492 | 0009 free g16-20 |
| [0008-free-g16-20-2.txt](misc/0008-free-g16-20-2.txt) | 0008 | free g16-20 | T20 S1 | 98 | 0009 free g16-20 |
| [0008-free-g16-20-3.txt](misc/0008-free-g16-20-3.txt) | 0008 | free g16-20 | T20 S7 | 66 | 0009 free g16-20 |
| [0021-free-g27.txt](misc/0021-free-g27.txt) | 0021 | free g27 | T27 S5 | 277 | 0001 FM-O slack, 0005 FM-O slack, 0008 free g16-20, 0009 free g16-20, 0011 FM-O slack, 0015 FM-O slack, 0019 FM-O slack, 0020 FM-O slack, 0021 FM-O slack, 0023 FM-O slack |

## Binary pieces

Object records of programs not on the disks, cut (from the header or not, to the end record or not), in [binary/](binary/). "Code" is the addresses the C2 records load (relocatable ones from the program's start). What each is, from the code it shares with the programs on the disks (runs of 16 bytes) and its strings.

| File | Disk | Where | At | Bytes | Records | Code | Start, end | What | Also |
|---|---|---|---|---|---|---|---|---|---|
| [0001-ASG-O-slack.bin](binary/0001-ASG-O-slack.bin) | 0001 | ASG-O slack | T15 S6 | 1014 | 6 | 03EC-06FE relocatable | cut, end record | unknown: relocatable code that shares nothing with the programs on the disks | 0005 ASG-O slack, 0011 ASG-O slack, 0019 ASG-O slack, 0020 ASG-O slack, 0021 ASG-O slack, 0023 ASG-O slack |
| [0001-FM-O-slack.bin](binary/0001-FM-O-slack.bin) | 0001 | FM-O slack | T17 S3 | 3769 | 17 | 01F6-0D13 relocatable | cut, end record | relocatable code sharing routines and the character table with the telecom systems: a telecom module? **guess** | 0008 free g16-20, 0009 free g16-20, 0011 FM-O slack, 0020 FM-O slack, 0021 FM-O slack, 0023 FM-O slack |
| [0001-IMP-O-slack.bin](binary/0001-IMP-O-slack.bin) | 0001 | IMP-O slack | T16 S5 | 2458 | 14 | 0099-3A8B absolute | cut, end record | Prologue, a build not on the disks: absolute, with the character table of the telecom systems (B, G), closest to B | 0010 IMP-O slack, 0011 IMP-O slack, 0020 IMP-O slack, 0021 IMP-O slack, 0023 IMP-O slack |
| [0001-PORTAL-O-slack.bin](binary/0001-PORTAL-O-slack.bin) | 0001 | PORTAL-O slack | T10 S6 | 1921 | 14 | 0099-2375 both | cut, end record | Prologue 1.9, a build not on the disks: A's boot command (`ASG,CI,LAAUTO`) with the R.E.E. banner (A has it blanked); absolute and relocatable records | 0020 PORTAL-O slack, 0021 PORTAL-O slack |
| [0005-FM-O-slack.bin](binary/0005-FM-O-slack.bin) | 0005 | FM-O slack | T24 S3 | 3325 | 13 | 01F6-0BC1 relocatable | cut, cut | the same family as 0001's FM-O slack, another build | 0015 FM-O slack, 0019 FM-O slack |
| [0005-PATCH-O-slack.bin](binary/0005-PATCH-O-slack.bin) | 0005 | PATCH-O slack | T21 S11 | 1279 | 5 | 07D7-0BC2 relocatable | cut, cut | code sharing a fifth of its runs with MACZ80: another build of it, or of a module it shares | 0014 PATCH-O slack, 0015 PATCH-O slack, 0019 PATCH-O slack |
| [0006-TESTV-S-slack.bin](binary/0006-TESTV-S-slack.bin) | 0006 | TESTV-S slack | T32 S3 | 1343 | 8 | 0256-064B relocatable | cut, end record | the "TM" program: its messages ("Attention la machine dispose maintenant d'une nouvelle ressource : 'TM'"); see tm/ among the texts | 0012 TESTV-S slack |
| [0008-COM-S-slack.bin](binary/0008-COM-S-slack.bin) | 0008 | COM-S slack | T24 S2 | 3584 | 14 | 00FB-0BC4 relocatable | cut, cut | CP 1.9, another build: the first half (its messages), probably the same as free g25-34's | 0009 COM-S slack |
| [0008-free-g16-20.bin](binary/0008-free-g16-20.bin) | 0008 | free g16-20 | T20 S3 | 1248 | 9 | 0099-528D absolute | cut, end record | Prologue 1.9, a build not on the disks: absolute, the R.E.E. banner, closest to G (TELECOM-O) | 0009 free g16-20 |
| [0008-free-g25-34.bin](binary/0008-free-g25-34.bin) | 0008 | free g25-34 | T25 S1 | 3816 | 19 | 0CBF-18FA relocatable | cut, end record | CP 1.9, another build: the second half (volume overflow messages) | 0009 free g25-34 |
| [0013-MAC-O-slack.bin](binary/0013-MAC-O-slack.bin) | 0013 | MAC-O slack | T19 S13 | 1842 | 10 | 26F8-2D59 relocatable | cut, end record | MACZ80, another build: the macro expansion and the Z80 operand tables ("TROP D'EXPANSIONS DE MACRO EMBOITES") |  |
