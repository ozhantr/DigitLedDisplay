#include "DigitLedDisplay.h"
#include <cassert>
#include <cstdio>
#include <vector>

static std::vector<int> bytes;
static bool selected = false;
static int byteCount = 0;

void pinMode(int, int mode) {
    assert(mode == OUTPUT);
}

void digitalWrite(int pin, int level) {
    assert(pin == 6);
    if (level == LOW) {
        assert(!selected);
        byteCount = 0;
    } else if (selected) {
        assert(byteCount == 2);
    }
    selected = level == LOW;
}

void shiftOut(int dataPin, int clockPin, int order, byte value) {
    assert(selected && dataPin == 7 && clockPin == 5 && order == MSBFIRST);
    ++byteCount;
    bytes.push_back(value);
}

static void expect(const std::vector<int>& expected) {
    assert(!selected && bytes == expected);
    bytes.clear();
}

int main() {
    DigitLedDisplay display(7, 6, 5);
    display.setDigitLimit(8);
    expect({15, 0, 11, 7, 9, 0, 1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 6, 0, 7, 0, 8, 0, 12, 1});

    display.setBright(10);
    expect({10, 10});
    display.setBright(-1);
    display.setBright(16);
    expect({});

    display.printDigit(0);
    expect({1, 0x7e});
    display.printDigit(123, 2);
    expect({5, 0x30, 4, 0x6d, 3, 0x79});
    display.printDigit(12345678);
    expect({8, 0x30, 7, 0x6d, 6, 0x79, 5, 0x33, 4, 0x5b, 3, 0x5f, 2, 0x70, 1, 0x7f});

    display.off();
    expect({12, 0});
    display.on();
    expect({12, 1});
    display.clear();
    expect({1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 6, 0, 7, 0, 8, 0});

    display.setDigitLimit(4);
    expect({15, 0, 11, 3, 9, 0, 1, 0, 2, 0, 3, 0, 4, 0, 12, 1});
    display.printDigit(90);
    expect({2, 0x7b, 1, 0x7e});
    std::puts("Display tests passed");
}
