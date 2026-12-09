# USB Passthrough (USBP)

A BREAD Slice with two USB-A sockets behind an FSUSB42 USB 2.0 switch and an
FT232RL USB-to-serial bridge wired to the Nano's UART. The current design
(rev A) cannot do what the 2023 HardwareX paper describes: see Status.
Rev B, decided in [#2](https://github.com/feastorg/Slice_USBP/issues/2),
replaces it with switched, current-limited, metered USB power ports.

**Board:** S, 70 × 100 mm, 2 layers · **MCU:** Arduino Nano ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_USBP/)

## Connections

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J3 | USB1 | USB-A socket: D+/D− to the FSUSB42's port 1; VBUS on the slice's +5V through FB1 |
| J4 | USB2 | USB-A socket: D+/D− to the FSUSB42's port 2; VBUS on the slice's +5V through FB2 |
| J1 | 5V I2C Connector (back silk) | Qwiic-style socket at 5 V: pin 1 GND, pin 2 +5V, pin 3 I2C_DAT, pin 4 I2C_CLK, straight from the bus |

J2 is the bus socket.

**J1 is not a 3.3 V Qwiic port.** It carries +5V and the bus I2C lines with
no level shifter, so a 3.3 V-only Qwiic device on it sees 5 V
([#8](https://github.com/feastorg/Slice_USBP/issues/8)).

VBUS on J3 and J4 has no current limit or TVS: a short on either port loads
the slice's +5V rail directly.

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D0 | RT | FT232RL RXD (U3.5) |
| D1 | TR | FT232RL TXD (U3.1) |
| D2 | E_STOP_IN | E-stop input, LOW = stop; bus pin 6 through R3 (1k), R4 (100k) to GND |
| D3 | INT | bus pin 7 |
| D4 | SYNC | bus pin 8 |
| D5 | LED | WS2812B-4020 status LED (D1) |
| D7 | PWREN | FT232RL CBUS3 (U3.14), 10k pull-up (R2) to +5V |
| D13 | SEL | FSUSB42 SEL (U2.2): picks J3 or J4 |
| RESET | RESET | FT232RL DTR through C8, auto-reset |
| A4 | I2C_DAT | bus pin 4 and J1 pin 3 |
| A5 | I2C_CLK | bus pin 3 and J1 pin 4 |

## Status

- Built: no build of rev A is recorded. The silkscreen title ends
  "rev.A [09-2024]". [docs/history.md](docs/history.md) covers the boards
  published from 2021 to 2023.
- Tested: no bench records. The 2023 paper's test claims and why they cannot
  be reproduced from the published files are in
  [docs/history.md](docs/history.md).
- Known issues:
  [#2](https://github.com/feastorg/Slice_USBP/issues/2) (rev A does not work;
  rev B scope):
  - Nano D1/TX meets the FT232RL's TXD and D0/RX its RXD, so the UART is not
    crossed and no data passes. The FT232RL also shares D0/D1 with the
    Nano's own USB-serial.
  - Nothing on the board is a USB host, so a device plugged into J3 or J4
    cannot enumerate.
  - The FSUSB42 runs from +5V, above its 4.4 V maximum operating voltage.

  [#8](https://github.com/feastorg/Slice_USBP/issues/8) (leftovers after the
  core v1 round: buck values, input parts, FT232 decoupling, part numbers,
  connector placement, J1 at 5 V, the silkscreen title).

## Use

Firmware: `firmware/USB_Test_Device.ino`, carried over from the published
design. It opens the serial port at 9600 baud, lights the Nano's LED if the
first character is `r`, and does nothing else: no I2C, no mux control and no
e-stop. Firmware for this board must read the e-stop (D2) with no internal
pull-up, as
[Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input)
requires of a G3 board.

Tag `rev-a-2024` keeps the 2024 rev A design in KiCad 10 form.
