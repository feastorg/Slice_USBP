---
title: "Testing"
description: "First power-up and results."
---

# Testing

The board is not built, so nothing has been measured. If a step fails, switch off, do what it says, and
repeat it before you go on. The simulation is in the [README](../README.md#simulation).

- **Sketch:** steps 1 to 4 need none. From step 5 on use the one in [`firmware/`](../firmware/). It has not
  run on a board yet. From the repo's root, `pio run -d firmware -t upload` builds it and loads it. Then
  `pio device monitor -d firmware` shows what it prints, at 115200 baud, and sends each character you type.
  Opening the monitor usually resets the Nano: all ports are then off.
  - Every second, and after each character, it prints one line:

    ```text
    D2=1 D6-9=1 0 0 0 D10-13=1 1 1 1 A0-3=0 0 0 508 A6=520 A7=614
    ```

    D6 to D9 turn port 1 to 4 on. D10 to D13 are their fault pins, 0 = fault. A0 to A3 are their currents,
    port 4 first. A6 is half of 5V_USB, A7 a quarter of the 12 V. All A values are ADC counts, 1023 at the
    Nano's +5V, which reads 4.95 to 5.10 V here with the 12 V on. At the end it adds `STOP` in a stop, and
    `NO 12V` while A7 is outside 520 to 800, which is about 10.2 to 15.6 V.
  - On the desk, with the Nano alone, every input is open, so any values are right: only the line has to
    come. In the board, on USB alone and with nothing connected, it shows D2=0, four zeros after D6-9=, A7
    under 260, and `STOP NO 12V`.
  - `1` to `4` turn that port on, and a second time does nothing. `x` turns all four off, at any time. It is
    the only character that turns a port off.
  - The LED is blue for the first second, then red while D2 is 0, amber while the 12 V is missing, else
    green. Red wins over amber. Without the stop lead red is right.
  - A stop, however short, or a missing 12 V sets D6 to D9 LOW. They stay LOW until a new `1` to `4`: what
    you typed before it was over does not count. A fault turns nothing off: step 9 needs that. A gap in the
    12 V under about 2 ms can pass unseen: a port may then drop and come back by itself.
- **You need** a Nano; a bench supply for 12 V and 2 A; a meter; an oscilloscope; 1 kΩ on two clip leads
  with a switch, the **stop lead**; four 10 Ω, 5 W or more, and two of the Loaf page's 8.2 Ω, 50 W; four
  USB-A plugs with bare leads (cut old cables: red is +, black is −, tape the others); an infrared camera or
  a thermocouple.
- **What can hurt:** **the hardware does not remember a stop: a port that the Nano still asks for comes back
  by itself when the stop is released.** Only a sketch can hold it off. Nothing protects U1 and C1 against
  reversed polarity. The resistors burn fingers: lay them on tile or metal. Never plug a phone or a computer
  into a port on this page. Wear safety glasses.
- **Ground** is J1 pins 1, 5 and 10 and the sockets' shells. The oscilloscope's ground goes only there.
  "+5V" is the Nano's 5V pin, "5V_USB" is the band end of the diode D4, which feeds the ports.
- **"Switch off"** means: type `x`, stop lead open, USB out, then the 12 V off. 5V_USB falls under 1 V.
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
   5 V. Close it once more: **the port comes back by itself,** as the wire still asks for it. The hardware
   does not latch: the sketch has to turn the ports off in a stop. Switch off, and do the same with ports 2,
   3 and 4: D7, D8 and D9 are the 10th, 11th and 12th hole.
   - No voltage: the wire's hole, U3, U4, or that port's switch. **It stays on: go no further.** Check U2,
     R2, U3 and U4.
   - In both cases switch off and take the wire, the stop lead and the 10 Ω out again.

## USB and 12 V together

5. Switch off and put the Nano in, its USB socket over the word "USB", with no stop lead. USB in, 12 V off:
   +5V reads 4.3 to 4.9 V (calculated). Load the sketch: the LED is red, as the stop line is open.
   Oscilloscope on +5V, single shot, trigger at 5.3 V. Switch the 12 V on: the peak stays under 5.5 V.
   Switch it off, wait 10 s, and repeat with the trigger halfway between the two readings of +5V: it must
   fire, or the first result proves nothing.
   - LED dark: check D1.
   - Above 5.5 V: check R63 and R64, and until then never have USB and 12 V on together.
6. **USB alone.** Switch off. Clip the stop lead, closed, from the Nano's 5V pin through its 1 kΩ to J1 pin
   6, and check that it touches no other pin. Ports empty, 12 V off, USB in. The sketch shows D2=1, A7 under
   260 and `NO 12V`, and the LED is amber. The diode D3's band end has about 4 V (under 3.5 V: the bench
   supply pulls it down. USB out, take its plus off J1, and repeat, or the step proves nothing), and
   **5V_USB stays under 1 V.** Every port takes its power from there, so none can come on, whatever its pin
   does. Type `1`: D6 stays 0, as the sketch turns nothing on without the 12 V. If you took the plus off:
   USB out, put it back, USB in. Then switch the 12 V on, limit 0.5 A: 5V_USB comes up. Only that shows that
   the 0 V came from the missing 12 V. The LED is green, and port 1 stays at 0 V until a new `1`. Type `x`.
   - 5V_USB is up without the 12 V: check R65 and R66. The ports would draw on the computer's USB.
   - `NO 12V` stays with the 12 V on: A7 reads 590 to 640 at 12 V (calculated). Check R9 and R10.

## Functions

From here on: 12 V on first, then USB. I2C is not tested.

7. **Stop lead open,** a 10 Ω in port 1, limit 0.5 A: D2 = 0, and the LED is red. Type `1`: port 1 stays at
   0 V. Close the stop lead: D2 = 1, the LED is green, and port 1 still stays at 0 V. Type `1` again: port 1
   comes on, D10 = 1, A3 reads 440 to 580 (2.2 to 2.8 V, 5 V per A, about 0.5 A), and A6 485 to 550, half of
   5V_USB. Type `x`: port 1 falls to 0 V.
   - It comes on when the lead closes: correct the sketch before you go on.
   - D10 = 0 with the port on: U5, R11, R14. A3 wrong: U11 and R12.
8. **Every port,** one at a time, with the 10 Ω moved over at 0 V: type `2`, `3`, `4`, and `x` after each.
   The current reads on A2, A1 and A0, **in reverse order,** and the fault pins are D11, D12 and D13. All
   fault pins stay 1.
9. **Overload.** Two 8.2 Ω side by side instead of the 10 Ω, on port 1: type `1`, and `x` after 5 s at most.
   The port holds 2.0 to 2.9 V, A3 reads 520 to 705 (2.6 to 3.4 V), and D10 = 0. It does not turn off by
   itself. Repeat on the other ports.
   - The port stays at 5 V: its switch does not limit. Check R11, R21, R31, R41. Do not use that port.

## E-stop

10. **Pressed and released,** 10 Ω in port 1, on: open the stop lead: 0 V at once, LED red. Here the sketch
    switches off too: only step 4 shows the hardware alone. Close it: green, and **the port stays at 0 V**
    until a new `1`. If it comes back by itself, correct the sketch before you go on.
    - It stays on when the lead opens: 12 V off. Check U2, U3 and U4.
    - `1` again, then press the Nano's reset button: 0 V, and it stays there.
    - **The 12 V fails.** `1`, then the 12 V off, USB still in: `NO 12V`, the LED is amber, and port 1 falls
      to 0 V. The 12 V on again: green, and the port stays at 0 V until a new `1`.
11. **On a Loaf** with its e-stop wired and no other Slice in it. Switch off, take the supply wires and the
    stop lead off. JP5 is open. Seat the Slice with the Loaf off and its stop pressed. Loaf on, then USB: D2
    = 0, type `1`: 0 V. Release: still 0 V. `1`: 5 V. Press: 0 V. Release: it stays at 0 V. USB out
    **first**, then the Loaf off.

## At its limits

12. **Heat, 2 A.** Back on the bench, everything off, the stop lead clipped on again as in step 6. A 10 Ω in
    each port, limit 1.5 A. 12 V on, USB in, type `1`, `2`, `3` and `4`, one after the other: the supply
    shows about 1.0 A, each port reads 4.73 V or more at its plug, and A0 to A3 read 440 to 580. 30 minutes,
    or until nothing rises by more than 1 °C in 5 minutes. Stay beside it. **Stop lead open at 90 °C on U9,
    L2, Q1 or U5 to U8,** which is my limit. L2 carries the switching voltage: insulate a thermocouple with
    tape.
    - A port under 4.73 V: thin leads, or the joints of its switch and shunt.
    - All four off by themselves: a dip in the 12 V or on the stop line that was too short to see. Turn them
      on again. If it comes back, check the 12 V supply and the stop lead.
    - In both cases switch off, let the resistors cool, and take them and the stop lead off.

**If you have an electronic load,** it can replace the resistor on one port at a time, in constant current:
0.5 A in steps 7, 8 and 12, 1 A in step 9. 10 W is enough. Connect it with everything off, plus to the
plug's +, minus to its −. Set 0 A before a port comes on, and after every stop or overload: after an
overload the port returns by itself. At 1 A the port's voltage falls to near 0 V, not to 2.5 V.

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
| 6: 5V_USB on USB alone | under 1 V | | |
| 9: overload, ports 1 to 4 | 2.0 to 2.9 V | | |
| 12: ports at 0.5 A each | 4.73 V or more | | |
| 12: U9, L2, Q1, U5 to U8 | under 90 °C | | |
| 4, 7, 8, 10 and 11: as written | yes | | |
