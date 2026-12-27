---
title: "Testing"
description: "First power-up and results."
---

# Testing

The board is not built, so nothing has been measured. If a step fails, switch off, do what it says, and
repeat it before you go on. The simulation is in the [README](../README.md#simulation).

- **You need** a Nano with a test sketch, as there is no firmware: D6 to D9 are outputs, LOW at the start;
  typing 1 to 4 over USB turns that port's pin HIGH or LOW, and 0 turns all LOW. Once a second it prints D2,
  D6 to D13, and A0 to A3 and A6 in volts. D2 and D10 to D13 are plain inputs with no pull-up, and the
  sketch changes no port by itself. A bench supply for 12 V and 2 A; a meter; an oscilloscope; 1 kΩ on two
  clip leads with a switch, the **stop lead**; four 10 Ω, 5 W or more, and two of the Loaf page's 8.2 Ω,
  50 W; four USB-A plugs with bare leads (cut old cables: red is +, black is −, tape the others); an
  infrared camera or a thermocouple.
- **What can hurt:** **a port that was on comes back by itself when the stop is released.** Nothing protects
  U1 and C1 against reversed polarity. The resistors burn fingers: lay them on tile or metal. Never plug a
  phone or a computer into a port on this page. Wear safety glasses.
- **Ground** is J1 pins 1, 5 and 10 and the sockets' shells. The oscilloscope's ground goes only there.
  "+5V" is the Nano's 5V pin, "5V_USB" is the band end of the diode D4, which feeds the ports.
- **"Switch off"** means: type 0, stop lead open, USB out, then the 12 V off. 5V_USB falls under 1 V.
- **If something smokes or gets hot: the 12 V first, at the supply's output switch, then USB.**

## Before power

1. **Look.** Lay the board on something that does not conduct, Nano out. C23, C33, C43 and C53: the "+" side
   as on the silkscreen. The diodes D3 and D4: bands as on the silkscreen. JP5 ("BENCH") is open and stays
   open.
2. **Measure,** meter on ohms. A climbing reading can take a minute.

   | Red lead | Black lead | Good | If not |
   | --- | --- | --- | --- |
   | J1 pin 2 (12V) | GND | climbs above 10 kΩ | near 0: a short |
   | The diode D3's band end | GND | climbs above 1 kΩ | near 0: a short, or D3 reversed |
   | 5V_USB | GND | climbs above 1 kΩ | near 0: a short, or D4 reversed |
   | +5V (socket, 5V) | GND | climbs above 1 kΩ | near 0: a short near U1, L1 or D1 |
   | U1 pin 1 (back, at `*`), on the pin itself | +5V | under 1 Ω | open: solder it. Without it +5V follows the 12 V |
   | Each port's +: the "+" side of C23, C33, C43, C53 | GND | climbs above 1 kΩ | near 0: a short |
   | 5V_USB | each port's + | above 1 kΩ | near 0: U5 to U8 shorted. That port could not be turned off |

## First power

Supply minus to J1 pin 1 ("GND", the end toward F1), plus to J1 pin 2 ("12V"), **limit 0.2 A**. Check the
polarity at the wire ends first. Pin 3, beside the plus, is the bus clock: 12 V must not touch it. The
sockets are empty.

3. Nano out, stop lead not connected. Set 6 V and switch on: +5V stays near 0 V. Raise it slowly to 12 V:
   +5V comes at 7.1 to 8.1 V and reads 4.95 to 5.10 V, under 0.05 A flows, and the ports read 0 V. 5V_USB
   comes at 7.0 to 8.5 V and reads 4.86 to 5.30 V. Lower it: 5V_USB goes at about 7.4 V (all calculated),
   +5V at 6.1 to 7.4 V.
   - +5V above 5.2 V: off at once, then check U1's pin 1. +5V missing, or at other voltages: R63, R64, U1
     and L1.
   - 5V_USB missing: F1, Q1, U9, L2. It comes at 3.8 to 4.4 V already: R65 or R66. Above 5.4 V: R5 and R6,
     and nothing goes into a socket. A port not at 0 V: U3, U4.
4. **The hardware stop, without firmware.** Switch off. A 10 Ω on a USB plug in port 1. Put a wire in the
   Nano's socket from D6, the 9th hole from the end away from "USB" on J1's side, to 5V, the 4th hole on the
   other side, counted from the same end. Clip the stop lead, open, on that wire's 5V end, and through its
   1 kΩ to J1 pin 6 ("ESTOP"), and check that it touches no other pin. Limit 0.5 A, 12 V on: port 1 reads
   0 V. **Close the stop lead: 4.73 to 5.25 V. Open it: 0 V at once.** The 0 V proves nothing without the
   5 V. Switch off, and do the same with ports 2, 3 and 4: D7, D8 and D9 are the 10th, 11th and 12th hole.
   - No voltage: the wire's hole, U3, U4, or that port's switch. **It stays on: go no further.** Check U2,
     R2, U3 and U4.
   - In both cases switch off and take the wire, the stop lead and the 10 Ω out again.

## USB and 12 V together

5. Switch off and put the Nano in, its USB socket over the word "USB", with no stop lead. USB in, 12 V off:
   +5V reads 4.3 to 4.9 V (calculated). Oscilloscope on +5V, single shot, trigger at 5.3 V. Switch the 12 V
   on: the peak stays under 5.5 V. Switch it off, wait 10 s, and repeat with the trigger halfway between the
   two readings of +5V: it must fire, or the first result proves nothing.
   - Above 5.5 V: check R63 and R64, and until then never have USB and 12 V on together.
6. **USB alone.** Switch off. Clip the stop lead, closed, from the Nano's 5V pin through its 1 kΩ to J1 pin
   6, and check that it touches no other pin. Ports empty, 12 V off, USB in, type 1. The sketch shows D2 = 1
   and D6 = 1, the diode D3's band end has about 4 V (under 3.5 V: the bench supply pulls it down. USB out,
   take its plus off J1, and repeat, or the step proves nothing), and **5V_USB and port 1 stay under 1 V.**
   If you took the plus off: USB out, put it back, USB in, type 1 again. Then switch the 12 V on, limit 0.5
   A: port 1 comes on by itself. Only that shows that the 0 V came from the missing 12 V. Type 0.
   - 5V_USB is up without the 12 V: check R65 and R66. The ports would draw on the computer's USB.

## Functions

From here on: 12 V on first, then USB. The status LED stays dark, as the test sketch does not drive it. I2C
is not tested.

7. **Stop lead open,** a 10 Ω in port 1, limit 0.5 A: D2 = 0. Type 1: port 1 stays at 0 V. Close the stop
   lead: D2 = 1, port 1 comes on by itself, D10 = 1, A3 reads 2.2 to 2.8 V (5 V per A, about 0.5 A), and A6
   half of 5V_USB. Type 0: port 1 falls to 0 V.
   - D10 = 0 with the port on: U5, R11, R14. A3 wrong: U11 and R12.
8. **Every port,** one at a time, with the 10 Ω moved over at 0 V: type 2, 3, 4. The current reads on A2, A1
   and A0, **in reverse order,** and the fault pins are D11, D12 and D13. All fault pins stay 1.
9. **Overload.** Two 8.2 Ω side by side instead of the 10 Ω, on port 1: type 1 for 5 s at most. The port
   holds 2.0 to 2.9 V, A3 reads 2.6 to 3.4 V, and D10 = 0. It does not turn off by itself. Type 0, and
   repeat on the other ports.
   - The port stays at 5 V: its switch does not limit. Check R11, R21, R31, R41. Do not use that port.

## E-stop

10. **Pressed and released,** 10 Ω in port 1, on: open the stop lead: 0 V at once. Close it: **the port
    comes back by itself,** as its pin is still HIGH. The hardware does not latch: the real firmware has to
    turn the ports off in a stop.
    - It stays on when the lead opens: 12 V off. Check U2, U3 and U4.
11. **On a Loaf** with its e-stop wired and no other Slice in it. Switch off, take the supply wires and the
    stop lead off. JP5 is open. Seat the Slice with the Loaf off and its stop pressed. Loaf on, then USB: D2
    = 0, type 1: 0 V. Release: 5 V. Press: 0 V. Type 0, USB out **first**, then the Loaf off.

## At its limits

12. **Heat, 2 A.** Back on the bench, everything off, the stop lead clipped on again as in step 6. A 10 Ω in
    each port, limit 1.5 A. 12 V on, USB in, type 1, 2, 3 and 4, one after the other: the supply shows about
    1.0 A, each port reads 4.73 V or more at its plug, and A0 to A3 read 2.2 to 2.8 V. 30 minutes, or until
    nothing rises by more than 1 °C in 5 minutes. Stay beside it. **Stop lead open at 90 °C on U9, L2, Q1 or
    U5 to U8,** which is my limit. L2 carries the switching voltage: insulate a thermocouple with tape.
    - A port under 4.73 V: thin leads, or the joints of its switch and shunt.
    - In both cases switch off, let the resistors cool, and take them and the stop lead off.

**If you have an electronic load,** it can replace the resistor on one port at a time, in constant current:
0.5 A in steps 7, 8 and 12, 1 A in step 9. 10 W is enough. Connect it with everything off, plus to the
plug's +, minus to its −. Set 0 A before a port comes on, and after every stop or overload, as the port
returns by itself. At 1 A the port's voltage falls to near 0 V, not to 2.5 V.

**A board that passes this page is still not ready for** a phone or another real device, a dead short, a
Loaf that is plugged in live, the hub option, or running without firmware that turns the ports off in a
stop.

## Results

| What | Expected | Read | Date |
| --- | --- | --- | --- |
| Board number, sketch, instruments | | | |
| 3: +5V comes, reads, goes | 7.1 to 8.1 V, 4.95 to 5.10 V, 6.1 to 7.4 V | | |
| 3: 5V_USB comes, reads, goes | 7.0 to 8.5 V, 4.86 to 5.30 V, about 7.4 V | | |
| 5: peak on +5V | under 5.5 V | | |
| 6: 5V_USB and port 1 on USB alone | under 1 V | | |
| 9: overload, ports 1 to 4 | 2.0 to 2.9 V | | |
| 12: ports at 0.5 A each | 4.73 V or more | | |
| 12: U9, L2, Q1, U5 to U8 | under 90 °C | | |
| 4, 7, 8, 10 and 11: as written | yes | | |
