# USB Power (USBP)

USBP gives a BREAD system four 5 V USB-A power ports that the Nano can switch,
limit and meter one by one. Each port has a TPS2553 current-limited switch, a
50 mΩ shunt with an INA180A3 amplifier into a Nano ADC, a 150 µF capacitor and
ESD protection. A TPS54302 buck makes the ports' 5 V from the 12 V bus. The
Nano has its own 5 V supply, so a shorted port cannot reset it. The bus E-stop
turns all four ports off in hardware.

The ports only supply power: no data passes. A USB hub option has a footprint
and is not fitted (see [Hub option](#hub-option)).

**Board:** S, 70 × 100 mm, 4 layers · **MCU:** Arduino Nano ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_USBP/)

## Connections

The four sockets are on the front edge, port 4 nearest the LED.

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J2 | PORT 1, 5V 500 mA | USB-A: pin 1 VBUS, 2 D−, 3 D+, 4 GND, shell to GND |
| J3 | PORT 2, 5V 500 mA | as J2 |
| J4 | PORT 3, 5V 500 mA | as J2 |
| J5 | PORT 4, 5V 500 mA | as J2 |
| J6 | USB HUB OPTION, NOT FITTED | USB-C to a PC or Pi, hub option only |

J1 is the bus socket. The ports take their power from its 12 V pins.

## Ratings

- **Each port:** 5 V, 500 mA. The switch limits at 532 / 591 / 659 mA (minimum /
  nominal / maximum, R_ILIM 44.2 kΩ 1 %). In an overload it holds that current and
  the voltage falls; it does not latch off. A lasting short makes the switch
  cycle on its own thermal limit until firmware turns the port off.
- **All four ports:** 2.0 A at 500 mA each, 2.64 A with every switch at its
  highest limit. U9 is a 3 A buck with a valley limit of at least 3.1 A.
- **From the 12 V bus:** about 1.0 A at 4 × 500 mA and 1.3 A at worst. F1 is a
  2 A one-shot fuse. Q1 blocks a reversed bus and D3 (SMBJ15A) clamps surges,
  both for the port supply only. Q1's gate has no zener: a bus held above 20 V
  is not covered.
- **Without the 12 V the ports are off.** R65 and R66 on U9's enable start the port supply at
  about 8.0 V on the bus (8.5 V at most) and stop it at about 7.4 V. USB in the Nano puts only
  about 4 V there, so the ports cannot draw on the computer's USB. U9 alone would start at 3.8
  to 4.4 V. When the 12 V comes back, a port whose pin is still HIGH comes on again.
- **If U9's upper switch fails shorted,** 12 V reaches the port supply. D4 (SMCJ5.0A) then
  conducts until F1 opens. By calculation it holds 7.3 V at 20 A, against 7 V absolute maximum
  for the port switches (TPS2553). So it limits the damage and does not rule it out: do not
  reuse the board, and check what was plugged in.
- **Port voltage:** 5.08 V at U9, about 4.97 V at a socket at 500 mA. With every
  tolerance at its worst it runs from 4.73 V at 500 mA to 5.30 V unloaded; USB
  asks for 4.75-5.25 V.
- **Charging:** D+ and D− of each port are joined through a 0 Ω link (R16, R26,
  R36, R46), the USB dedicated-charging-port signature. A phone may then ask for
  up to 1.5 A: it reaches the limit, FAULT goes low, and it settles at about
  0.55 A or stops.
- **Do not connect a computer to a port**, with an A-to-A cable for example. The
  ports are power outputs.
- **Plugs:** the sockets are 17.17 mm apart, so plugs side by side can be at most
  17 mm wide. The case's panel opens to about 8.2 mm above the board over the
  sockets (0.5 mm over the socket's 3D model), which takes a plug body about
  9 mm high. Neither is measured on a printed case.

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | ESTOP_SNS | E-stop input (buffered bus E-stop), LOW = stop |
| D3 | INT_D3 | bus INT, through JP3 |
| D4 | SYNC_D4 | bus SYNC, through JP4 |
| D5 | LED | WS2812B-4020 status LED (D1) |
| D6, D7, D8, D9 | PORT1_ON - PORT4_ON | port 1-4 on, HIGH = on (100 kΩ pull-downs: off in reset) |
| D10, D11, D12 | FAULT1 - FAULT3 | port 1-3 fault, LOW after 7.5 ms (3-11 ms) in current limit |
| D13 | FAULT4_D13 | port 4 fault, LOW = fault, through a buffer (U10) and 430 Ω |
| A0 | I4_ADC | port 4 current, 5 V/A |
| A1 | I3_ADC | port 3 current, 5 V/A |
| A2 | I2_ADC | port 2 current, 5 V/A |
| A3 | I1_ADC | port 1 current, 5 V/A |
| A4, A5 | I2C_DAT_A4, I2C_CLK_A5 | bus I2C, through JP2 and JP1 |
| A6 | V5USB_ADC | port supply / 2 |
| A7 | V12_ADC | 12 V bus / 4 |

The port currents are in reverse order: port 1 is A3, port 4 is A0. One count of
the 10-bit ADC is about 1 mA; 659 mA reads 3.30 V. The amplifier's offset is up
to ±10 mA (500 µV on 50 mΩ). Do not take the zero with the port off: the
amplifier then sees 0 V, where its offset is different (±150 µV). Calibrate with
a known load on the port. The port on with nothing plugged in also works, but
only for a positive offset: a negative one reads 0, not its size.

## E-stop

A port is on only while the bus E-stop (J1 pin 6) is high and the Nano drives
that port's pin high. The gate is hardware: R1 and R2, a 74LVC1G17 (U2) and two
SN74LVC2G08 (U3, U4).

| Bus E-stop | Nano | Ports |
| --- | --- | --- |
| high | port pin high | on |
| low | any | all off |
| unwired | any | all off (R2, 100 kΩ, pulls the line low) |
| any | in reset or not fitted | all off (R15, R25, R35, R45) |
| any | logic 5 V lost | all off (R19, R29, R39, R49 hold the enables low) |

**A port comes back by itself when the stop is released,** as long as its Nano pin is high: the
hardware does not latch, so the firmware must turn the ports off in a stop.

The stop removes power from the sockets; it does not discharge them. With
nothing drawing current, a port's 150 µF capacitor takes about 5 s to run down.
When power-cycling a hung device, leave the port off for at least 10 s.

JP5 (BENCH, open by default, marked OPEN IN LOAF) pulls the line high through
R51 (10 kΩ) for use off the Loaf. With it closed a driven-low line still stops
the ports, but an unwired one no longer does. Leave it open in a Loaf.

## Hub option

The board also has the footprints of a CH334F USB 2.0 hub, so that devices could
keep their data path to a PC or Pi. The first build leaves it out. To build it:

- fit U30, U31, J6, Y1, R61, R62, C61, C62, C63 and the eight 0 Ω links R17,
  R18, R27, R28, R37, R38, R47, R48;
- remove the four charge links R16, R26, R36 and R46;
- fit Y1, the 12 MHz crystal: the crystal-free CH334F is a factory option.

J6's VBUS feeds nothing but the ESD array, so the computer does not power the
ports and the ports do not power the computer. U30 has no VBUS-detect pin: its
D+ pull-up stays on while the Slice is powered, also with the computer off.
The four port pairs run on the back over the +5V plane, the upstream pair mainly
on the front over ground, all 0.3 mm wide with a 0.2 mm gap where they run
together (about 89 Ω on JLC04161H-7628). The port pairs' two lines differ by
1.6-3.0 mm, the upstream pair's by 3.6 mm. No hub has been built or tested on this layout.

## Status

- Built: not built yet. The silkscreen title reads
  `BREAD Slice / USB Power / SLC_USBP / G3 r1 12-2026`.
- Assembly: snap the JLC panel's rails off and sand the edge before soldering the
  hand parts; a break-off tab sits partly in front of D1.
- Hand parts: the Nano (A1), the bus socket (J1), the four USB-A sockets (J2-J5,
  Molex 67643-3911) and the LED (D1). JLC places the other 101 fitted parts, on
  both sides.
- Ordering: 4 layers, 1.6 mm, inner copper 0.5 oz. If JLC's form offers a choice
  of stackup, pick JLC04161H-7628: the hub option's USB pairs are sized for it.
  The first build, without the hub, does not depend on it.
- Tested: no bench records. One port is checked in simulation, below.
- To check on the bench, after the [first power-up](docs/testing.md), which covers most of it:
  - U9's temperature with all four ports at 500 mA (first), and the port voltage
    at that load;
  - the peak on the port supply's input (V12P) when the 12 V bus is hot-plugged:
    U9's absolute maximum is 30 V;
  - with USB into the Nano only and no 12 V, all ports stay off, also with their pins
    HIGH (the page checks that the ports' supply stays off; its sketch keeps the pins LOW);
  - a shorted port, a start into a 500 mA load, and the E-stop table above.
- Earlier design: rev A, the FT232 board, could not do what its 2023 paper
  describes. [docs/history.md](docs/history.md) has the evidence, and tag
  `rev-a-2024` the files.

## Use

The 5 V buck starts at about 7.6 V on the bus (8.1 V at most) and stops at about 6.7 V (7.4 V at most), so it
stays off while only USB feeds the Slice. USB still puts about 4 V on the bus of an unpowered Loaf: do not plug
USB into a Slice there. Unplug it before you switch the Loaf off: other Slices may lack this protection.

Firmware: `firmware/` holds a sketch for the bench, not a product. It prints the
pins and the currents once a second, and turns the ports on with single characters
from the serial monitor (`x`: all four off), for steps 5 to 12 of
[Testing](docs/testing.md). It has not run on hardware, and it does not act on a FAULT.

Any other sketch must read the e-stop (D2) with no internal pull-up, as
[Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input)
requires of a G3 board, and D10-D13 as inputs. It should turn the ports on one
at a time, and turn a port off when its FAULT stays low. **Turn a port on only while
A7 shows 10 V or more on the 12 V bus, and all ports off below that:** otherwise they come
back by themselves when the 12 V returns.

**Ignore a port's FAULT for 50 ms after turning it on.** A device that draws
500 mA from the start leaves only the rest of the limit to charge the 150 µF, so
FAULT can go low about 9 ms after the enable although nothing is wrong. At worst
(532 mA limit, capacitor +20 %) charging takes about 23 ms, the switch's turn-on
up to 3 ms and FAULT's release up to 11 ms: 37 ms.

JP1-JP4 are bridged by default; cut one to isolate that bus line from the Nano.

### Simulation

`python3 hardware/sim/check.py`, with `kicad-cli` and `ngspice` on the PATH,
compares all four ports, the buck's feedback, the input and the Nano's port
pins with
the schematic, and simulates port 1 from the E-stop line to the socket. With the
datasheets' typical values:

- with nothing plugged in, the port reaches 4.75 V 2.7 ms after its pin goes
  high, with no FAULT;
- with 0.5 A drawn from the start it takes 8.2 ms, 17 ms at the switch's minimum
  limit, and 23 ms with the resistor's 1 % and a capacitor at +20 % as well. In
  the last two FAULT goes low at 8.9 ms and is high again within 50 ms;
- the ADC reads 2.50 V at 0.5 A, and 2.69 / 2.96 / 3.27 V at the switch's
  minimum / nominal / maximum limit;
- a short pulls FAULT low after 7.2 ms;
- the port stays off with the E-stop low or unwired, the Nano in reset, or the
  logic 5 V lost. Without R19 the last case turns the port on.

The models are behavioural. The buck U9, the switch's thermal cycling and its
fast short-circuit response are not in them.
