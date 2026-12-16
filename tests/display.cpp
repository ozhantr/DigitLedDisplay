#include <SPI.h>
#include <cmath>
#include <climits>
#include "DigitLedDisplay.h"
#include <iostream>
#include <set>
#include <string>
#include <vector>

using Bytes = std::vector<int>;

struct Pins {
    int data, select, clock;
};

static Pins pins;
static std::set<int> outputs;
static Bytes bytes;
static int level;
static int count;
static bool transaction;
static int begins;
static int transactions;
static int latches;
SPIClass SPI;
static std::string scenario;

[[noreturn]] static void fail(const std::string& reason) {
    std::cerr << "FAILED: " << scenario << ": " << reason << '\n';
    std::exit(1);
}

static void check(const char* label, int expected, int actual) {
    if (expected != actual)
        fail(std::string(label) + " expected " + std::to_string(expected)
             + ", got " + std::to_string(actual));
}

void pinMode(int pin, int mode) {
    check("pin mode", OUTPUT, mode);
    outputs.insert(pin);
}

void digitalWrite(int pin, int value) {
    check("chip select pin", pins.select, pin);
    if (value == LOW) {
        check("chip select before transfer", HIGH, level);
        count = 0;
    } else {
        check("chip select level", HIGH, value);
        if (level == LOW) {
            check("bytes per transfer", 2, count);
            if (transaction) ++latches;
        }
    }
    level = value;
}

void shiftOut(int dataPin, int clockPin, int order, byte value) {
    check("chip select during transfer", LOW, level);
    if (transaction) fail("unexpected software transfer");
    check("data pin", pins.data, dataPin);
    check("clock pin", pins.clock, clockPin);
    check("bit order", MSBFIRST, order);
    ++count;
    bytes.push_back(value);
}

static void expect(const Bytes& expected) {
    check("idle chip select", HIGH, level);
    if (bytes != expected) {
        std::cerr << "Expected bytes:";
        for (int b : expected) std::cerr << ' ' << b;
        std::cerr << "\nActual bytes:";
        for (int b : bytes) std::cerr << ' ' << b;
        std::cerr << '\n';
        fail("unexpected register writes");
    }
    bytes.clear();
}

static DigitLedDisplay setupDisplay(const char* name, Pins wiring = {7, 6, 5}) {
    scenario = name;
    pins = wiring;
    outputs.clear();
    level = -1;
    DigitLedDisplay display(pins.data, pins.select, pins.clock);
    for (int pin : {pins.data, pins.select, pins.clock})
        if (!outputs.count(pin))
            fail("missing OUTPUT for pin " + std::to_string(pin));
    check("output pin count", 3, outputs.size());
    expect({});
    return display;
}

static void testInitialization() {
    auto display = setupDisplay("alternative wiring", {2, 4, 8});
    display.write(3, 0x7e);
    expect({3, 0x7e});
}

static void testBrightness() {
    auto display = setupDisplay("brightness");
    for (int value : {-1, 0, 1, 10, 14, 15, 16}) {
        scenario = "brightness " + std::to_string(value);
        display.setBright(value);
        expect(value == -1 || value == 16 ? Bytes{} : Bytes{10, value});
    }
}

static Bytes blankDigits(int limit) {
    Bytes result;
    for (int i = 1; i <= limit; ++i)
        result.insert(result.end(), {i, 0});
    return result;
}

static void configure(DigitLedDisplay& display, int limit) {
    Bytes expected{15, 0, 11, limit - 1, 9, 0};
    auto blank = blankDigits(limit);
    expected.insert(expected.end(), blank.begin(), blank.end());
    expected.insert(expected.end(), {12, 1});
    display.setDigitLimit(limit);
    expect(expected);
}

static void testDigitLimitsAndClear() {
    auto display = setupDisplay("digit limits");
    for (int limit = 1; limit <= 8; ++limit) {
        scenario = "digit limit " + std::to_string(limit);
        configure(display, limit);
        display.clear();
        expect({});
    }
}

static void testPrintDigit() {
    auto display = setupDisplay("digits");
    configure(display, 8);
    const int segments[] = {0x7e, 0x30, 0x6d, 0x79, 0x33, 0x5b, 0x5f, 0x70, 0x7f, 0x7b};
    for (int digit = 0; digit < 10; ++digit) {
        scenario = "digit " + std::to_string(digit);
        display.printDigit(digit);
        expect({1, segments[digit]});
    }

    scenario = "eight digits";
    display.printDigit(12345678);
    expect({8, 0x30, 7, 0x6d, 6, 0x79, 5, 0x33, 4, 0x5b, 3, 0x5f, 2, 0x70, 1, 0x7f});
    scenario = "maximum eight-digit number";
    display.printDigit(99999999L);
    expect({8, 0x7b, 7, 0x7b, 6, 0x7b, 5, 0x7b, 4, 0x7b, 3, 0x7b, 2, 0x7b, 1, 0x7b});
    scenario = "repeated writes";
    display.printDigit(90);
    expect({1, 0x7e});
    display.printDigit(90);
    expect({});
}

static void testOffset() {
    auto display = setupDisplay("offset");
    configure(display, 8);
    display.printDigit(123, 2);
    expect({5, 0x30, 4, 0x6d, 3, 0x79});
    display.printDigit(0, 7);
    expect({8, 0x7e});
}

static void testSignedAndBounds() {
    auto display = setupDisplay("signed integers");
    configure(display, 8);
    display.printDigit(-125);
    expect({4, 0x01, 3, 0x30, 2, 0x6d, 1, 0x5b});
    display.printDigit(-1, 6);
    expect({8, 0x01, 7, 0x30});
    display.printDigit(-1234567L);
    expect({6, 0x6d, 5, 0x79, 4, 0x33, 3, 0x5b, 2, 0x5f, 1, 0x70});

    scenario = "overflow leaves the entire display unchanged";
    for (long value : {100000000L, -12345678L, LONG_MIN, LONG_MAX}) {
        display.printDigit(value);
        expect({});
    }
    display.printDigit(-1, 7);
    expect({});
    display.printDigit(0, 255);
    expect({});

    configure(display, 4);
    display.printDigit(-12, 1);
    expect({4, 0x01, 3, 0x30, 2, 0x6d});
    display.printDigit(-12, 2);
    expect({});
    display.printDigit(12345);
    expect({});
}

static void testFloat() {
    auto display = setupDisplay("decimal placement and sign");
    configure(display, 8);
    display.printFloat(-12.5f);
    expect({5, 1, 4, 0x30, 3, 0xed, 2, 0x5b, 1, 0x7e});
    display.printFloat(0.125f, 3, 1);
    expect({5, 0xfe, 3, 0x6d});
    display.printFloat(0, 7);
    expect({8, 0xfe, 7, 126, 6, 126, 5, 126, 4, 126, 3, 126, 2, 126});

    scenario = "rounding and carry";
    display.printFloat(9.999f);
    expect({4, 0x30, 3, 0xfe});
    display.printFloat(-1.25f, 1);
    expect({3, 1, 2, 0xb0, 1, 0x79});
    display.printFloat(3.5f, 0);
    expect({1, 0x33});
    display.printFloat(-0.001f);
    expect({3, 0xfe, 2, 126, 1, 126});
    display.printFloat(655555.32f);
    expect({8, 95, 7, 91, 6, 91, 5, 91, 4, 91, 3, 219, 2, 121, 1, 48});

    scenario = "reject invalid and oversized decimal output";
    for (float value : {NAN, INFINITY, -INFINITY, 100000000.0f, -999999.0f}) {
        display.printFloat(value);
        expect({});
    }
    display.printFloat(0, 8);
    display.printFloat(1, 2, 255);
    expect({});
    configure(display, 3);
    display.printFloat(9.999f);
    display.printFloat(-1.0f);
    display.printFloat(1.0f, 2, 1);
    expect({});
    display.printFloat(1.0f);
    expect({3, 0xb0, 2, 126, 1, 126});
}

void SPIClass::begin() {
    check("CS output", 1, outputs.count(pins.select));
    check("CS idle", HIGH, level);
    ++begins;
}

void SPIClass::beginTransaction(SPISettings settings) {
    check("SPI initialized", 1, begins);
    check("nested transaction", false, transaction);
    check("clock", 10000000, settings.clock);
    check("bit order", MSBFIRST, settings.order);
    check("mode", SPI_MODE0, settings.mode);
    check("CS before transaction", HIGH, level);
    ++transactions;
    transaction = true;
}

void SPIClass::transfer16(uint16_t word) {
    check("transaction", true, transaction);
    check("CS during SPI", LOW, level);
    count += 2;
    bytes.push_back(word >> 8);
    bytes.push_back(word & 255);
}

void SPIClass::endTransaction() {
    check("transaction active", true, transaction);
    check("CS after SPI", HIGH, level);
    transaction = false;
}

static void checkDots(DigitLedDisplay& display, bool spi) {
    scenario = "manual dots";
    configure(display, 4);
    display.printDigit(1234);
    expect({4, 0x30, 3, 0x6d, 2, 0x79, 1, 0x33});
    transactions = latches = 0;
    display.setDot(2, true);
    expect({3, 0xed});
    display.setDot(2, true);
    display.setDot(4, true);
    display.setDot(255, true);
    display.printDigit(1234);
    expect({});
    display.setAllDots(true);
    expect({1, 0xb3, 2, 0xf9, 4, 0xb0});
    display.setAllDots(true);
    expect({});
    check("dot transactions", spi ? 2 : 0, transactions);
    check("dot latches", spi ? 4 : 0, latches);
    display.printHex(0xAB);
    expect({2, 0xf7, 1, 0x9f});
    display.printFloat(1.2f, 1);
    expect({2, 0xb0, 1, 0x6d});
    display.printDigit(1234);
    expect({2, 0x79, 1, 0x33});
    display.setAllDots(false);
    expect({3, 0x6d, 4, 0x30});
    display.setReverse(true);
    display.setDot(0, true);
    expect({4, 0xb0});
    display.printDigit(5);
    expect({4, 0xdb});
    display.setDot(0, false);
    expect({4, 0x5b});
    display.setAllDots(true);
    expect({4, 0xdb, 3, 0xed, 2, 0xf9, 1, 0xb3});
    display.clear();
    expect(blankDigits(4));
    display.printDigit(5);
    expect({4, 0x5b});
    display.setReverse(false);

    configure(display, 4);
    display.setDot(0, true);
    expect({1, 0x80});
    display.off();
    display.on();
    expect({12, 0, 12, 1});
    display.write(1, 0x01);
    expect({1, 0x01});
    display.printFloat(1234.5f, 1);
    expect({});
    display.printDigit(1);
    expect({1, 0xb0});
    display.printFloat(1, 0);
    expect({1, 0x30});
    display.printDigit(2);
    expect({1, 0x6d});
    display.setDot(0, true);
    expect({1, 0xed});
    configure(display, 4);
    display.printDigit(1);
    expect({1, 0x30});
}

static void checkChangedDigits(DigitLedDisplay& display, bool spi) {
    scenario = "hexadecimal output";
    configure(display, 8);
    transactions = latches = 0;
    display.printHex(0x10ABCDEFUL);
    expect({8, 0x30, 7, 0x7e, 6, 0x77, 5, 0x1f, 4, 0x4e, 3, 0x3d, 2, 0x4f, 1, 0x47});
    display.printHex(0x10ABCDEFUL);
    expect({});
    display.printHex(0x10ABCDE0UL);
    expect({1, 0x7e});
    display.printHex(0x10ABCDEFUL, 1);
    expect({});
    check("hex transactions", spi ? 2 : 0, transactions);
    check("hex latches", spi ? 9 : 0, latches);
    configure(display, 4);
    display.printHex(0);
    expect({1, 0x7e});
    display.printHex(0xAB, 3);
    display.printHex(1, 255);
    expect({});
    display.setReverse(true);
    display.printHex(0xFF, 1);
    expect({2, 0x47, 3, 0x47});
    display.setReverse(false);

    scenario = "only changed physical digits";
    configure(display, 8);
    transactions = latches = 0;
    display.printDigit(12345678);
    expect({8, 0x30, 7, 0x6d, 6, 0x79, 5, 0x33, 4, 0x5b, 3, 0x5f, 2, 0x70, 1, 0x7f});
    display.printDigit(12345679);
    expect({1, 0x7b});
    display.printDigit(12345679);
    expect({});
    check("no transaction for identical output", spi ? 2 : 0, transactions);
    check("eight plus one digit", spi ? 9 : 0, latches);
    display.write(1, 0x7b);
    expect({1, 0x7b});
    display.write(1, 0);
    expect({1, 0});
    display.printDigit(12345679);
    expect({1, 0x7b});
    display.printDigit(12345680);
    expect({2, 0x7f, 1, 0x7e});
    display.clear();
    expect(blankDigits(8));
    display.clear();
    expect({});
    display.printDigit(125);
    expect({3, 0x30, 2, 0x6d, 1, 0x5b});
    display.printFloat(-12.5f, 1);
    expect({4, 1, 2, 0xed});
    display.printFloat(-12.5f, 1);
    expect({});
    display.setReverse(true);
    display.printDigit(5);
    expect({8, 0x5b});
    display.printDigit(5, 7);
    expect({});
    display.clear();
    expect({1, 0, 2, 0, 3, 0, 4, 0, 8, 0});
    display.setReverse(false);
    display.printDigit(5);
    expect({1, 0x5b});
    configure(display, 8);
    display.printDigit(5);
    expect({1, 0x5b});
}

static void checkReverse(DigitLedDisplay& display) {
    scenario = "reversed digit order";
    display.setReverse(true);
    expect({});
    display.printDigit(12345678);
    expect({1, 0x30, 2, 0x6d, 3, 0x79, 4, 0x33, 5, 0x5b, 6, 0x5f, 7, 0x70, 8, 0x7f});
    display.printFloat(-12.5f, 1, 2);
    expect({3, 1, 4, 0x30, 5, 0xed, 6, 0x5b});
    display.printDigit(-1, 7);
    expect({});
    display.write(1, 0x01);
    expect({1, 0x01});
    display.setBright(5);
    expect({10, 5});
    for (int limit = 1; limit <= 8; ++limit) {
        configure(display, limit);
        display.printDigit(0);
        expect({limit, 0x7e});
        display.printDigit(1, limit - 1);
        expect({1, 0x30});
    }
    display.setReverse(false);
    display.printDigit(-1);
    expect({2, 1});
}

static void testHardwareSPI() {
    scenario = "hardware SPI";
    pins = {-1, 10, -1};
    outputs.clear();
    level = -1;
    DigitLedDisplay display(10);
    check("deferred SPI", 0, begins);
    check("deferred pin setup", 0, outputs.size());
    configure(display, 8);
    check("only CS configured", 1, outputs.size());
    display.printDigit(12345678);
    expect({8, 0x30, 7, 0x6d, 6, 0x79, 5, 0x33, 4, 0x5b, 3, 0x5f, 2, 0x70, 1, 0x7f});
    transactions = latches = 0;
    display.clear();
    expect(blankDigits(8));
    check("clear transactions", 1, transactions);
    check("clear latches", 8, latches);
    display.printDigit(12345678);
    expect({8, 0x30, 7, 0x6d, 6, 0x79, 5, 0x33, 4, 0x5b, 3, 0x5f, 2, 0x70, 1, 0x7f});
    check("integer transactions", 2, transactions);
    check("integer latches", 16, latches);
    display.printDigit(100000000L);
    expect({});
    check("overflow starts no transaction", 2, transactions);
    display.printFloat(-12.5f, 1);
    expect({4, 1, 3, 0x30, 2, 0xed, 1, 0x5b});
    check("decimal transactions", 3, transactions);
    check("decimal latches", 20, latches);
    checkDots(display, true);
    checkChangedDigits(display, true);
    configure(display, 8);
    checkReverse(display);
    transactions = latches = 0;
    display.write(0x81, 0xa5);
    expect({0x81, 0xa5});
    check("raw transactions", 1, transactions);
    check("raw latches", 1, latches);
    display.printDigit(1);
    expect({1, 0x30});
    check("SPI initialized once", 1, begins);
    check("transaction ended", false, transaction);
}

static void testPower() {
    auto display = setupDisplay("power");
    display.off();
    expect({12, 0});
    display.on();
    expect({12, 1});
}

int main() {
    testInitialization();
    testBrightness();
    testDigitLimitsAndClear();
    testPrintDigit();
    testOffset();
    testSignedAndBounds();
    testFloat();
    testPower();
    auto display = setupDisplay("reversed software output");
    configure(display, 8);
    checkDots(display, false);
    checkChangedDigits(display, false);
    configure(display, 8);
    checkReverse(display);
    testHardwareSPI();
    std::cout << "Display tests passed\n";
}
