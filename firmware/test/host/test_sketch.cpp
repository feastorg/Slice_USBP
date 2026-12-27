// The bench sketch against a model of the board: U3 and U4 let a port on only while its pin
// is HIGH and there is no stop.
#include <Arduino.h>
#include <string.h>
#include "check.h"
#include "../../src/main.cpp"

static const int STOP = 2;
static const int OUT[4] = {6, 7, 8, 9};

static bool on(int i) { return hostMode[OUT[i]] == OUTPUT && hostLevel[OUT[i]] == HIGH && hostLevel[STOP] == HIGH; }
static bool pinsAre(const char *levels)
{
    for (int i = 0; i < 4; i++)
        if (hostLevel[OUT[i]] != levels[i] - '0')
            return false;
    return true;
}
static bool sawOn; // a port was on
static void onPin(uint8_t)
{
    for (int i = 0; i < 4; i++)
        sawOn |= on(i);
}
static void run(int ms)
{
    while (ms--)
    {
        hostMs++;
        loop();
    }
}
static void send(const char *s)
{
    Serial.in += s;
    run((int)strlen(s));
}
static bool staysOff(int ms) // nothing comes on by itself
{
    sawOn = false;
    onPin(0);
    run(ms);
    return !sawOn && pinsAre("0000");
}
static bool printed(const char *s) { return Serial.out.find(s) != std::string::npos; }
static void press() { hostLevel[STOP] = LOW; hostEdge(); }
static void release() { hostLevel[STOP] = HIGH; hostEdge(); }
static void blip() // a stop that is over before the sketch can look
{
    press();
    release();
}
static void allOn()
{
    send("1234");
    CHECK(pinsAre("1111"));
}
static bool led(int r, int g, int b)
{
    const uint8_t *f = bsc_host_led_frame; // green, red, blue
    return f[0] == g && f[1] == r && f[2] == b;
}
static bool ledBlue() { return led(0, 0, 50); }
static bool ledRed() { return led(50, 0, 0); }
static bool ledGreen() { return led(0, 25, 0); }
static bool ledAmber() { return led(50, 16, 0); }

static void start()
{
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
}


// The Nano's own ADC, with its sampling capacitor.
static int analogIn[8] = {0, 0, 0, 0, -1, -1, 520, 614};
static bool a7Open = false; // the joint at A7
static int a7After = 0;     // so many conversions of A7 still show the charge of another pin
static int charge;
static bool adcBad;
static uint16_t convertStub(uint8_t admux)
{
    adcBad |= (admux & 0xF0) != _BV(REFS0);
    const int mux = admux & 0x0F;
    if (mux == 0x0F)
        return charge = 0;
    adcBad |= mux > 7 || mux == 4 || mux == 5;
    if (mux == 7 && a7After)
    {
        a7After--;
        return charge = 614;
    }
    if (mux == 7 && a7Open)
        return charge;
    return charge = analogIn[mux & 7];
}

static bool stray; // another pin was written: that would switch its pull-up on
static void beforePin(uint8_t pin, int) { stray |= pin < 6 || pin > 9; }

int main()
{
    hostBeforePin = beforePin;
    hostConvert = convertStub;
    // The start: each output LOW before it is one, plain inputs, blue all through the wait.
    hostOnPin = onPin;
    hostLevel[STOP] = HIGH;
    for (int pin : OUT)
        hostLevel[pin] = HIGH; // they float
    Serial.in = "1234";
    static bool blue = true;
    static int reads = 0;
    hostOnRead = [] {
        blue &= ledBlue();
        reads++;
    };
    start();
    hostOnRead = nullptr;
    CHECK(blue && reads > 100 && ledBlue() && hostMs >= 1000);
    CHECK(!sawOn && pinsAre("0000"));
    for (int pin = 0; pin < 14; pin++) // D5 is set in the LED's own header; D3 and D4 stay alone
        CHECK(hostMode[pin] == (pin == 2 || pin >= 10 ? INPUT : pin >= 6 ? OUTPUT : -1));
    CHECK(hostIsrPin == STOP && hostIsrMode == CHANGE);
    CHECK(Serial.baud == 115200);
    CHECK(hostWdtWentOff && hostWdtOn);
    // Nothing comes on by itself, nor from what was sent before the start.
    CHECK(staysOff(5000) && ledGreen());
    CHECK(hostWdtResets == 5000);

    // One line a second, each pin in its own place.
    const std::string idle = "D2=1 D6-9=0 0 0 0 D10-13=1 1 1 1 A0-3=0 0 0 0 A6=520 A7=614\r\n";
    for (int pin = 10; pin <= 13; pin++)
        hostLevel[pin] = HIGH;
    run(1000);
    for (int i = 0; i < 4; i++)
    {
        hostLevel[10 + i] = LOW;
        analogIn[i] = 5;
        Serial.out.clear();
        run(1000);
        std::string want = idle;
        want[want.find("D10-13=") + 7 + 2 * i] = '0';
        want[want.find("A0-3=") + 5 + 2 * i] = '5';
        CHECK(Serial.out == want);
        hostLevel[10 + i] = HIGH;
        analogIn[i] = 0;
    }
    Serial.out.clear();
    run(5000);
    CHECK(Serial.out == idle + idle + idle + idle + idle);
    // The longest fits.
    for (int i : {0, 1, 2, 3, 6, 7})
        analogIn[i] = 1023;
    press();
    Serial.out.clear();
    run(2000);
    CHECK(printed("D2=0 D6-9=0 0 0 0 D10-13=1 1 1 1 A0-3=1023 1023 1023 1023 A6=1023 A7=1023 STOP NO 12V\r\n"));
    release();
    for (int i : {0, 1, 2, 3})
        analogIn[i] = 0;
    analogIn[6] = 520;
    analogIn[7] = 614;
    run(100);

    // Each character on its own output, with no toggle; and the line at once.
    const char *const after[4] = {"1000", "0100", "0010", "0001"};
    for (int i = 0; i < 4; i++)
    {
        const char c[2] = {(char)('1' + i), 0};
        for (int again = 0; again < 3; again++)
        {
            send(c);
            CHECK(pinsAre(after[i]));
        }
        send("x");
        CHECK(pinsAre("0000"));
    }
    analogIn[3] = 508;
    Serial.out.clear();
    send("1");
    run(5);
    CHECK(Serial.out == "D2=1 D6-9=1 0 0 0 D10-13=1 1 1 1 A0-3=0 0 0 508 A6=520 A7=614\r\n"); // the page's example
    analogIn[3] = 0;
    send("3");
    run(5);
    CHECK(printed(" D6-9=1 0 1 0 "));
    // A fault switches nothing off: step 9 needs that.
    for (int pin = 10; pin <= 13; pin++)
        hostLevel[pin] = LOW;
    run(100000);
    CHECK(pinsAre("1010"));
    // Line ends and other characters do nothing.
    send("\r\n");
    send("0X5/ ab\xff");
    CHECK(pinsAre("1010") && !stray);
    // x behind what is still unread: off in the end.
    Serial.in = "1234x";
    run(5);
    CHECK(pinsAre("0000") && staysOff(100));

    // A stop: off at once, before any pass; red; and off for good after it.
    for (int ms : {0, 1, 5, 24, 100, 3000})
    {
        allOn();
        press();
        CHECK(pinsAre("0000"));
        run(ms);
        CHECK(ms == 0 || ledRed());
        release();
        run(1);
        CHECK(ledRed()); // also when only the interrupt has seen it
        CHECK(staysOff(5000) && ledGreen());
    }
    // At its end the interrupt switches off again.
    allOn();
    hostLevel[STOP] = LOW;
    release();
    CHECK(pinsAre("0000"));
    run(100);
    // The main loop does so too, without the interrupt.
    allOn();
    hostLevel[STOP] = LOW;
    run(1);
    CHECK(pinsAre("0000"));
    hostLevel[STOP] = HIGH;
    CHECK(staysOff(1000));
    // A character that waits as the stop comes.
    Serial.in = "1";
    press();
    run(1);
    CHECK(pinsAre("0000"));
    release();
    CHECK(staysOff(1000));
    // Green only when the line has been HIGH for 25 ms, and a new character then counts.
    press();
    run(10);
    release();
    run(25);
    CHECK(ledRed());
    run(2);
    CHECK(ledGreen());
    send("2");
    CHECK(pinsAre("0100"));
    Serial.out.clear();
    press();
    run(1100);
    CHECK(printed("D2=0 D6-9=0 0 0 0 ") && printed(" A7=614 STOP\r\n") && !printed("NO 12V"));
    release();
    run(100);

    // A stop just before the pin is set, or while it is set, in a command.
    static bool armed;
    for (int before = 0; before < 2; before++)
        for (const char *c : {"1", "2", "3", "4"})
        {
            armed = true;
            static bool isBefore;
            isBefore = before;
            hostBeforePin = [](uint8_t, int level) {
                if (armed && level == HIGH && isBefore)
                {
                    armed = false;
                    blip();
                }
            };
            hostOnPin = [](uint8_t pin) {
                if (armed && hostLevel[pin] == HIGH)
                {
                    armed = false;
                    blip();
                }
            };
            send(c);
            hostBeforePin = beforePin;
            hostOnPin = onPin;
            CHECK(!armed && staysOff(1000));
        }
    // One that comes and goes as the pass has just looked at the line, or prints: from then
    // on nothing is on, not even for a pass.
    static int readsLeft;
    for (int at = 1; at <= 3; at++)
    {
        allOn();
        readsLeft = at;
        hostOnRead = [] {
            if (--readsLeft == 0)
            {
                hostOnRead = nullptr;
                blip();
                sawOn = false;
            }
        };
        send("1");
        CHECK(readsLeft == 0 && !sawOn && staysOff(2000));
    }

    // The 12 V: 520 to 800 counts are good. One reading outside is enough.
    for (int edge : {520, 800})
    {
        analogIn[7] = edge;
        run(5);
        allOn();
        run(1000);
        CHECK(pinsAre("1111") && ledGreen());
        analogIn[7] = edge == 520 ? 519 : 801;
        Serial.out.clear();
        run(1);
        CHECK(pinsAre("0000") && ledAmber());
        analogIn[7] = 614;
        CHECK(staysOff(1000) && ledGreen());
        analogIn[7] = edge == 520 ? 519 : 801;
        send("1234"); // refused
        CHECK(staysOff(1000));
        CHECK(printed(edge == 520 ? " A7=519 NO 12V\r\n" : " A7=801 NO 12V\r\n") && !printed("STOP"));
        // A stop on top: red, and amber again after it.
        press();
        run(1);
        CHECK(ledRed());
        release();
        run(30);
        CHECK(ledAmber());
        analogIn[7] = 614;
        CHECK(staysOff(1000));
    }
    // The charge of another pin in the first conversions does not count, and an open joint
    // reads 0.
    allOn();
    analogIn[7] = 200;
    a7After = 3;
    run(1);
    CHECK(pinsAre("0000"));
    analogIn[7] = 614;
    run(5);
    allOn();
    a7Open = true;
    run(1);
    CHECK(pinsAre("0000"));
    a7Open = false;
    run(5);
    CHECK(!adcBad);

    // What was sent before the end of a stop or of a gap in the 12 V switches nothing on,
    // read or still unread.
    for (int hold = 0; hold < 2; hold++)
        for (const char *old : {"1", "2", "3", "4", "1234"})
            for (int unread = 0; unread < 2; unread++)
            {
                hold ? void(analogIn[7] = 200) : press();
                run(100);
                if (!unread)
                    send(old);
                hold ? void(analogIn[7] = 614) : release();
                do // the last of these passes is the first after the end
                {
                    if (unread)
                        Serial.in = old;
                    run(1);
                } while (estop.asserted());
                CHECK(Serial.in.empty() && staysOff(200));
                send("1");
                CHECK(pinsAre("1000")); // a new one counts
                send("x");
            }

    // A full receive buffer: off, and nothing on until it has been quiet for 100 ms.
    allOn();
    Serial.in = std::string(62, 'b');
    run(1);
    CHECK(pinsAre("1111"));
    Serial.in = std::string(59, 'b') + "1234";
    run(1);
    CHECK(pinsAre("0000") && Serial.in.empty());
    for (int i = 0; i < 10; i++)
    {
        Serial.in = "1234";
        run(99);
    }
    CHECK(pinsAre("0000"));
    run(2);
    send("4");
    CHECK(pinsAre("0001"));

    // Printing never waits, nor holds anything up, and no line is cut short.
    run(100);
    Serial.room = 0;
    Serial.out.clear();
    run(3000);
    CHECK(Serial.out.empty());
    press();
    run(1);
    CHECK(pinsAre("0000") && ledRed());
    Serial.room = 5;
    run(1);
    CHECK(Serial.out.size() == 5);
    Serial.room = 0;
    run(3000);
    Serial.room = SERIAL_TX_BUFFER_SIZE - 1;
    run(1010);
    CHECK(Serial.out.find("D2=", 1) == Serial.out.find('\n') + 1 && printed("STOP\r\n"));

    // The stop held at power-up: red with the first pass, nothing on, also after the release.
    start();
    run(1);
    CHECK(ledRed());
    send("1234");
    release();
    CHECK(staysOff(3000) && ledGreen());
    return checkReport("test_sketch");
}
