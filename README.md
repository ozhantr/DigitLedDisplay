# DigitLedDisplay

[![Display tests](https://github.com/ozhantr/DigitLedDisplay/actions/workflows/display.yml/badge.svg?branch=master)](https://github.com/ozhantr/DigitLedDisplay/actions/workflows/display.yml)
[![Latest Git tag](https://img.shields.io/github/v/tag/ozhantr/DigitLedDisplay?label=latest%20tag)](https://github.com/ozhantr/DigitLedDisplay/tags)
[![License](https://img.shields.io/badge/license-LGPL--2.1--or--later-blue)](LICENSE)

Drive a single MAX7219 or MAX7221 seven-segment display from Arduino. Show a counter, a signed temperature or a decimal reading on up to eight digits.

## Installation

1. Open **Library Manager** in the Arduino IDE.
2. Search for **DigitLedDisplay**.
3. Select **Install**. Choose **1.2.0 or later** for signed numbers, decimal output and hardware SPI.

For all examples in this README, install **1.5.0 or later**. Reversed wiring (`setReverse`) requires 1.3.0, hexadecimal output (`printHex`) requires 1.4.0, and manual dots (`setDot` and `setAllDots`) require 1.5.0.
1.4.0, and manual dots (`setDot` and `setAllDots`) require 1.5.0.
3. Select **Install**. Choose **1.2.0 or later** for signed numbers, decimal output and hardware SPI.

If Library Manager only lists older versions, download the [master ZIP](https://github.com/ozhantr/DigitLedDisplay/archive/refs/heads/master.zip) and select **Sketch → Include Library → Add .ZIP Library…**.

See the [official Arduino installation guide](https://support.arduino.cc/hc/en-us/articles/5145457742236-Install-libraries-in-the-Arduino-IDE).

## Quick start

Connect DIN to pin 7, CS to pin 6 and CLK to pin 5 on an Arduino Uno. See [wiring](#wiring) for power and hardware SPI connections.

```cpp
#include <DigitLedDisplay.h>

DigitLedDisplay display(7, 6, 5);  // DIN, CS, CLK

void setup() {
  display.setDigitLimit(8);
  display.setBright(5);
  display.printDigit(1234);
}

void loop() {}
```

## Optional Hardware SPI

To use hardware SPI on an Uno or Mega, replace the display declaration in the quick start with this line.

```cpp
DigitLedDisplay display(10);  // CS
```

Connect CS to D10, DIN to MOSI and CLK to SCK. See the [wiring diagrams](#wiring) for the pin numbers. The rest of the sketch stays the same.

## Features

- Print signed integers and rounded decimals with a selectable starting position.
- Use three digital outputs or the board’s default hardware SPI bus.
- Adjust brightness, blank the display or write custom segment patterns.
- Keep the previous reading when a new number cannot fit.

## Wiring

Connect module GND to board GND and VCC to a supply rated for the module. Check logic-level compatibility before connecting a 3.3 V board. Use the module’s input connector.

### Software output

The three-pin constructor uses `shiftOut()`. Choose any three suitable digital outputs and pass them in DIN, CS, CLK order.

```mermaid
flowchart LR
    A[Arduino Uno] -->|D7| D[DIN]
    A -->|D6| C[CS / LOAD]
    A -->|D5| K[CLK]
```

### Hardware SPI

Only CS is configurable. Connect DIN and CLK to the board’s default SPI pins. MISO is unused.

```mermaid
flowchart LR
    A[Arduino Uno] -->|D11 MOSI| D[DIN]
    A -->|D10| C[CS / LOAD]
    A -->|D13 SCK| K[CLK]
```

| Hardware SPI signal | Uno R3 | Mega 2560 |
| --- | --- | --- |
| DIN (MOSI / COPI) | D11 | D51 |
| CS / LOAD (example) | D10 | D10 |
| CLK (SCK) | D13 | D52 |

Call display methods from `setup()` or later. The first hardware write initializes SPI. Each call to `clear()`, `printDigit()`, `printHex()` or `printFloat()` that writes digits uses one SPI transaction (10 MHz requested, mode 0, MSB first). Each digit still has its own LOAD/CS pulse. A raw `write()` uses its own transaction. The actual clock depends on the board.

## Examples

### Position a number

`startDigit` counts from the right, starting at zero. On a cleared eight-digit display, an offset of four moves the same number to the left half.

| `display.printDigit(1234);` | `display.printDigit(1234, 4);` |
| --- | --- |
| ![1234 on the right four digits](https://cloud.githubusercontent.com/assets/3593584/26308379/a9b9fd84-3f01-11e7-924b-f0f810f4d22a.jpg) | ![1234 on the left four digits](https://cloud.githubusercontent.com/assets/3593584/26308387/b0f90c7a-3f01-11e7-93a0-2834827b2145.jpg) |

### Reversed digit wiring

If printing `12345678` shows `87654321`, enable reversed order in `setup()` before printing.

```cpp
display.setDigitLimit(8);
display.setReverse(true);
display.printDigit(12345678);
```

This mirrors the active digit positions for both constructors. Offsets still count from the logical right. Changing the setting does not redraw the display. Clear and reprint when switching at runtime.

### Show two readings

Place these lines in `setup()` after configuring eight digits. Each reading occupies four digits. The decimal point shares a digit.

```cpp
display.clear();
display.printDigit(-125, 4);   // Left half
display.printFloat(3.125f, 3); // Right half
```

Only the occupied digits change. Clear the display before replacing a longer reading with a shorter one to avoid leftover digits. If the number, sign and offset do not fit, the print call leaves the display unchanged.

See the [software demo](examples/Digit7SegmentDemo/Digit7SegmentDemo.ino) and the [hardware SPI demo](examples/HardwareSPI/HardwareSPI.ino).

### Control individual dots

Positions start at zero on the logical right, even with reversed wiring.
With four active digits:

```cpp
display.printDigit(1234);
display.setDot(2, true);    // 12.34
display.printDigit(5678);   // 56.78
display.setAllDots(true);   // 5.6.7.8.
display.setAllDots(false);  // 5678
```

Manual dots persist through integer and hexadecimal updates and power switching
with `off()` and `on()`. A successful `printFloat()` replaces the dots only in
the positions it writes. Raw `write()` sends the exact byte without changing
manual settings. Both `clear()` and a valid `setDigitLimit()` reset all dots.

See [BlinkingDots](examples/BlinkingDots/BlinkingDots.ino) for non-blocking blinking with `millis()`.

### Show a hexadecimal value

With eight digits configured, this example shows `AbCd  FF` on a blank display.
The offset counts from the logical right, starting at zero.

```cpp
display.clear();
display.printHex(0xABCD, 4);
display.printHex(255); // FF
```

### Updating a counter

Both output modes remember the last segment pattern sent to each physical digit.
After setup, these calls send eight digits, then one, then none.

```cpp
display.printDigit(12345678);
display.printDigit(12345679);
display.printDigit(12345679);
```

No flush is needed. An unchanged value starts no SPI transaction. Calling
`clear()` skips blank digits. Raw `write()` calls always send data and keep
the cache in sync. The cache uses nine bytes per display, plus one byte for manual dot settings.

Use one instance per module. If the module loses power or another writer
changes its registers, call `setDigitLimit()` again to reinitialize and clear
the display, then redraw the reading.

## API Reference

| Constructor or method | Behavior |
| --- | --- |
| `DigitLedDisplay(dinPin, csPin, clkPin)` | Use software output on the given pins. |
| `DigitLedDisplay(csPin)` | Use the default hardware SPI bus. |
| `setDigitLimit(limit)` | Configure 1–8 active digits, clear them and turn on the display. Call this first. |
| `setReverse(enabled)` | Reverse digit order for `printDigit()`, `printHex()` and `printFloat()`. Defaults to `false`. Raw `write()` addresses stay unchanged. |
| `setBright(brightness)` | Set intensity from 0 to 15. Other values are ignored. |
| `printDigit(number, startDigit = 0)` | Print a signed `long`. The minus sign occupies one digit. |
| `printHex(number, startDigit = 0)` | Print a `uint32_t` as 1–8 hexadecimal digits without a prefix or leading zeros. If the value does not fit, the display stays unchanged. |
| `printFloat(number, decimalPlaces = 2, startDigit = 0)` | Print a `float` with 0–7 decimal places, including trailing zeros. |
| `setDot(position, enabled)` | Switch one dot immediately. Out-of-range positions are ignored. |
| `setAllDots(enabled)` | Switch all active dots, including blank positions, in at most one SPI transaction. |
| `clear()` | Blank all active digits and reset manual dots. |
| `off()` | Enter shutdown mode without clearing the digits. |
| `on()` | Resume display output. |
| `write(address, data)` | Write one raw register byte. Digit addresses are 1–8. For example, `display.write(1, 0x01);` shows a minus sign at physical address 1. |

**Precision.** Decimal output rounds the stored float, with ties away from zero. Values below one include a leading zero. Non-finite values and precision above seven leave the display unchanged. A float has about seven significant decimal digits. Use `printDigit()` for exact eight-digit integers.

## Supported Boards

[GitHub Actions](.github/workflows/display.yml) compiles the example sketches for these targets. Compilation checks do not verify physical wiring or display timing.

| Board | Arduino CLI target |
| --- | --- |
| Arduino Uno R3 | `arduino:avr:uno` |
| Arduino Mega 2560 | `arduino:avr:mega` |
| Generic ESP8266 | `esp8266:esp8266:generic` |
| ESP32 Dev Module | `esp32:esp32:esp32` |

Run `sh tests/run.sh` with a C++17 compiler to check register output and SPI transactions without a board. See the [test guide](tests/README.md).

## Contributors

Maintained by [@ozhantr](https://github.com/ozhantr).

Thanks to [all contributors](https://github.com/ozhantr/DigitLedDisplay/graphs/contributors), including [Hermann-SW](https://github.com/ozhantr/DigitLedDisplay/pull/10) for proposing signed output, [MacGoever](https://github.com/ozhantr/DigitLedDisplay/pull/18) for decimal rendering and [ericfont](https://github.com/ozhantr/DigitLedDisplay/pull/13) for hardware SPI and [proposing hexadecimal output](https://github.com/ozhantr/DigitLedDisplay/issues/12).

Thanks to [nvb13](https://github.com/ozhantr/DigitLedDisplay/issues/7) for suggesting per-digit dots.

## License

[GNU Lesser General Public License, version 2.1 or later](LICENSE).
