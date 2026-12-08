# Hardware

## Motherboard

P/N 07010

Manufacturer | Part Number   | Description | Board Marking | Pictures | Documentation
------------ | ------------- | ----------- | ------------- | -------- | -------------
INTEL        | P8253-5       | Programmable Interval Timer | 8253-5 | [1](../images/motherboard_1.jpg),[2](../images/motherboard_2.jpg) | [Datasheet](datasheets/P8253-5.pdf)
INTEL        | D8202         | DRAM Controller | 8202 | [1](../images/motherboard_1.jpg),[2](../images/motherboard_2.jpg) | [Datasheet](datasheets/8202.pdf)
NEC          | D765AC        | Floppy Controller | uPD 765c | [2](../images/motherboard_2.jpg) | [Datasheet](datasheets/UPD765.pdf)
INTERSIL     | IM6402AIPL    | UART | 6402 | [3](../images/motherboard_3.jpg),[4](../images/motherboard_4.jpg) | [Datasheet](datasheets/IM6402-IM6403.pdf)
SIGNETICS    | SCN2652ACIN40 | MPCC(*) | 2652 | [3](../images/motherboard_3.jpg),[4](../images/motherboard_4.jpg) | [Datasheet](datasheets/SCN2652.pdf)
MITSUBISHI   | M5L8257P-5    | DMA | 8257-5 | [3](../images/motherboard_3.jpg),[4](../images/motherboard_4.jpg) | [Datasheet](datasheets/M5L8257P-5.pdf)
NEC          | D8259C-5      | PIC(**) | 8259c | [3](../images/motherboard_3.jpg),[4](../images/motherboard_4.jpg) | [Datasheet](datasheets/D8259C.pdf)
NEC          | D8085AC       | CPU | 8085 | [4](../images/motherboard_4.jpg) | [Datasheet](datasheets/NEC_uPD8085AH.pdf)
SMC          | KR3600-017    | Keyboard Encoder | 3600 | [4](../images/motherboard_4.jpg) | [Datasheet](datasheets/KR3600.pdf)

(*)  MPCC = Multi-Protocol Communications Controller
(**) PIC = Programmable Interrupt Controller


### Connectors

Marking | Location | Pins | Connector   | Role
------- | -------- | ---- | ---------   | -------------------------
P1      | D10      | 20   | 0.1" header | Display
P2      | E15      | 34   | 0.1" header | Printer
P3      | J13      | 26   | 0.1" header | -> Asynchrone V.24 DB25
P4      | J13      | 26   | 0.1" header | -> Teletransmission DB25
P5      | J13      | 34   | 0.1" header | -> Teletransmission DB37
P5      | J1       | 34   | 0.1" header | Floppy data / control
P6      | J2       | 4    | Molex .062" | Floppy power out
P7      | J11      | 6    | Molex .062" | Motherboard power in
P8      | A15      | 34   | 0.1" header | Keyboard
P9      | J16      | 2    | 0.1" header | Reset button
P11     | D16      | 40   | 0.1" header | Expansion?
P12     | E7       | 8    | 0.1" header | ?
P13     | E8       | 8    | 0.1" header | ?
P14     | E8       | 8    | 0.1" header | ?
P15     | C8       | 8    | 0.1" header | ?

P10 doesn't exist on this PCB

#### P7: Power connector

Male connector on motherboard:
```
  1 2 3
╭───────╮     1:   16V (unregulated 12V)
│ o o o │     2,5: GND
│ o o o │     3,4: 5V
└──^─^──┘     6:   -12V
  6 5 4
```

The connector is a male 3.68mm pitch PCB mount connector. One matching connector is Amp 770356-1.

#### Back panel

[Photo](../images/back_ports.jpg). Three serial connectors, female, and the power:

Connector | Label            | Header | Role
--------- | ---------------- | ------ | ----
DB37, top | (none)           | P5     | Synchronous line (the SCN2652, ports 20H-27H, used by TELECOM and SYSPOT), probably RS-449 / V.36, the standard that uses a DB37
DB25, middle | TELETRANSMISSION | P4  | The same synchronous line, V.24
DB25, bottom | ASYNCHRONE V24   | P3  | Asynchronous line (the 6402, ports 00H and 01H); the Epson printer of disks 0001, 0020 and 0021 plugs in here
Toggle    | (none)           | P9?    | Reset button, probably
Rocker, IEC inlet, two fuses | | P7 (through the power supply) | Power

There is no parallel port and no expansion connector on the outside: P11, the only candidate for a bus, stays inside.

## Printer

Thermal printer manufactured by Telpar, inc. Specifications match the PS-48 described in Radio Electrnics from March 1979.

Specs:
* Mostek MK3870/20 (F8) based control board (IB-13, PN:300015)
* 5x7 matrix print head.
* 48 columns
* 28 characters per second (according to Portal brochure)

When resetted, it moves the head back to the first column and feeds one line.

Connectors and adjustments:
* VR1: 100K potentiometer that adjusts the contrast. Turn to the left for darker print.
* SW1: 8 position dip switch, purpose unknown. Default configuration has 4 set to ON, the rest off.
* P1: 34 pin connector, goes to motherboard
* P3: 9 pin connector, purpose unknown
* P4: 9 pin, power in
* P5: 2 * 9 pins,to stepper motors

Uses two stepper motors for paper advance and print head lateral movement. Two solenoids for "loading" the head. 

We had issues with a line not working, which were fixed by carefully cleaning the contacts between the PCB and the flex ribbon, as well as changing the rubber strip used to press down on that ribbon.

## Display

The display module is made by R2E (P/N 07040), and comprised of 8 Litronix/Siemens DL1416T displays ([datasheet](datasheets/DL1416T.pdf)).

As stated in the findings, they're directly mapped on I/O ports ([ports](ports.md) lists them all).

## Floppy

The floppy drive is an Olivetti FD501.

Specs:
* Single-sided (although the control board supports 2 heads)
* 75% height (61mm)
* 300 RPM
* 48 TPI
* 40 tracks
* Head load mechanism
* Step time: 11ms (according to µPD765 parameters)

Jumpers (guesswork):
* HS: ?
* DS0-3: Drive select
* HL: Enables head loading when motor spins and pin 2 is low
* HM: Load head when motor spins 
* MS: Motor spin when drive is selected

Pin assignment:
* 2: Head Load if HL jumper is set. Active low
* 4: Unused
* 34: Unused

Default jumper configuration: `DS0 / HL`. A 150 Ohm terminator resistor pack is installed.

On the model we tested, the belt (labelled Megadyne MF40) and stepper were both still fine.
It was likely manufactured on the 25th week of 1984. There's a 2584 sticker on the side, and the most recent datecode on the control board is 8409.

When using it with a greaseweazle, you will need to :
* Set a bigger step delay: `gw delays --step 20000`
* Remove the `HL` jumper and set it on `HM` OR use `gw pin set 2 L`
