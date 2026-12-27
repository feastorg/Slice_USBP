// Slice_USBP: a sketch for the bench, for steps 5 to 12 of docs/testing.md.
//
// Serial, 115200 baud, single characters:
//   1, 2, 3, 4  port 1 to 4 on
//   x           all four off, at any time, and the only way off
// Every second, and after each of these, it prints the pins, and STOP or NO 12V while that
// keeps the ports off:
//   D2=1 D6-9=1 0 0 0 D10-13=1 1 1 1 A0-3=0 0 0 508 A6=520 A7=614
// D6-9 are the ports 1 to 4, D10-13 their faults (0 = fault), and A0-3 their currents, port
// 4 first. A0 to A7 are ADC counts, 1023 at the Nano's +5V. A fault switches nothing off:
// step 9 measures the current limit.
#include <Arduino.h>
#include <avr/wdt.h>
#include <bread_slice_core.h>
#include <bsc_status_led.h>

static const uint8_t ESTOP_PIN = 2;
static const uint8_t PORT_PINS[] = {6, 7, 8, 9};
static const uint8_t FAULT_PINS[] = {10, 11, 12, 13};

// A7 is a quarter of the 12 V bus, about 614 counts at 12 V. 520 are 10.0 to 10.4 V. Over
// 800, about 15.6 V, the lower half of the divider is open.
static const int BUS_MIN = 520, BUS_MAX = 800;
static const unsigned long PRINT_MS = 1000;
static const unsigned long RX_IDLE_MS = 100;

static bsc::EStop estop(ESTOP_PIN, bsc::EStop::NoPullUp);
static bsc::StatusLed statusLed;
static volatile bool stopEdge = false; // D2 has changed since the last pass

static void allOff()
{
    for (uint8_t pin : PORT_PINS)
        digitalWrite(pin, LOW);
}

// The hardware holds the ports off only as long as the stop lasts, and that can be shorter
// than a pass. So both of its ends switch them off here, not in loop().
static void onStopChange()
{
    stopEdge = true;
    allOff();
}

static int convert(uint8_t mux)
{
    ADMUX = _BV(REFS0) | mux; // against +5V
    ADCSRA |= _BV(ADSC);
    while (ADCSRA & _BV(ADSC))
    {
    }
    return ADC;
}

// The 0 V channel before each reading takes the charge out of the sampling capacitor, so
// that a pin with an open joint does not read as a good bus.
static int readBus()
{
    int counts = 0;
    for (uint8_t i = 0; i < 4; i++)
    {
        convert(0x0F);
        counts = convert(7);
    }
    return counts;
}

// Not if a stop has come since the pass began. One that comes later is seen by
// onStopChange() as soon as interrupts are on again.
static void switchOn(uint8_t pin)
{
    noInterrupts();
    if (!stopEdge)
        digitalWrite(pin, HIGH);
    interrupts();
}

// The line that goes out, as far as the transmit buffer has room, so printing never waits.
static struct Line : Print
{
    char text[96];
    uint8_t len = 0, sent = 0;
    using Print::write;
    size_t write(uint8_t c) override
    {
        if (len == sizeof text)
            return 0;
        text[len++] = c;
        return 1;
    }
} line;

static void formatState(int bus, bool stopped, bool busOk)
{
    line.len = line.sent = 0;
    line.print(F("D2="));
    line.print(digitalRead(ESTOP_PIN));
    line.print(F(" D6-9="));
    for (uint8_t pin : PORT_PINS)
    {
        line.print(digitalRead(pin));
        line.print(' ');
    }
    line.print(F("D10-13="));
    for (uint8_t pin : FAULT_PINS)
    {
        line.print(digitalRead(pin));
        line.print(' ');
    }
    line.print(F("A0-3="));
    for (uint8_t mux = 0; mux < 4; mux++)
    {
        line.print(convert(mux));
        line.print(' ');
    }
    line.print(F("A6="));
    line.print(convert(6));
    line.print(F(" A7="));
    line.print(bus);
    if (stopped)
        line.print(F(" STOP"));
    if (!busOk)
        line.print(F(" NO 12V"));
    line.println();
}

void setup()
{
    // The flag of a watchdog reset keeps the watchdog on, at 16 ms, whatever
    // wdt_disable() does. Without a bootloader nothing else clears it.
    MCUSR = 0;
    wdt_disable();
    allOff(); // the level before the pin is an output
    for (uint8_t pin : PORT_PINS)
        pinMode(pin, OUTPUT);
    // The old bootloader leaves D13 an output, against the buffer of port 4's fault.
    for (uint8_t pin : FAULT_PINS)
        pinMode(pin, INPUT);
    estop.begin();
    statusLed.begin();
    statusLed.set(bsc::StatusLed::Boot);
    Serial.begin(115200);
    bsc::bootWait(estop, 1000, nullptr); // nothing is on yet
    attachInterrupt(digitalPinToInterrupt(ESTOP_PIN), onStopChange, CHANGE);
    wdt_enable(WDTO_1S);
}

void loop()
{
    wdt_reset();
    const unsigned long now = millis();

    noInterrupts();
    const bool edge = stopEdge;
    stopEdge = false;
    interrupts();
    estop.update(edge || digitalRead(ESTOP_PIN) == LOW, now);
    const bool stopped = estop.asserted();
    const int bus = readBus();
    const bool busOk = bus >= BUS_MIN && bus <= BUS_MAX;
    const bool held = stopped || !busOk;
    if (held)
        allOff();
    statusLed.set(bsc::StatusLed::stateFor(stopped, !busOk));

    static unsigned long lastPrint = 0, lastRx = 0;
    static bool wasHeld = true; // so that nothing sent before the start counts
    static bool flood = false;
    int n = Serial.available();
    // A full buffer may have lost an x.
    if (n >= SERIAL_RX_BUFFER_SIZE - 1)
    {
        allOff();
        flood = true;
    }
    if (n)
        lastRx = now;
    else if (now - lastRx >= RX_IDLE_MS)
        flood = false;
    // What came before the end of a stop, of a gap in the 12 V or of a flood switches
    // nothing on, whether it has been read or not. All four are off in that time, so an x
    // may be dropped too.
    if (held || wasHeld || flood)
    {
        while (n--)
            Serial.read();
    }
    else if (n)
    {
        const char c = Serial.read(); // one a pass
        if (c >= '1' && c <= '4')
            switchOn(PORT_PINS[c - '1']);
        else if (c == 'x')
            allOff();
        if (c != '\r' && c != '\n')
            lastPrint = now - PRINT_MS;
    }
    wasHeld = held;

    if (line.sent == line.len && now - lastPrint >= PRINT_MS)
    {
        lastPrint = now;
        formatState(bus, stopped, busOk);
    }
    for (int room = Serial.availableForWrite(); room > 0 && line.sent < line.len; room--)
        Serial.write(line.text[line.sent++]);
}
