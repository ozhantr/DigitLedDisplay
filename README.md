DigitLedDisplay
==========
DigitLedDisplay is an [Arduino](http://arduino.cc) library for MAX7219 and MAX7221 8 bit 7-segment digital LED display module drivers.

Install
-------
[Arduino library install guide](https://www.arduino.cc/en/Guide/Libraries)

Or you can copy DigitLedDisplay library to -> arduino\libraries\

-------
### Signed integers

Call `setDigitLimit(8)` to configure an eight-digit display. The minus sign
uses one digit. The optional offset counts from the right, starting at zero.

```cpp
digitLedDisplay.clear();
digitLedDisplay.printDigit(-125, 2); // Leave the two rightmost digits blank
```

If the number, sign and offset do not fit, `printDigit()` leaves the display
unchanged. It only updates the digits it uses, so call `clear()` before
replacing a longer value with a shorter one.

### Decimal numbers

`printFloat(number, decimalPlaces = 2, startDigit = 0)` rounds the stored
float to 0–7 decimal places. Ties round away from zero. The point shares
a digit, and values below one include a leading zero.

```cpp
digitLedDisplay.clear();
digitLedDisplay.printFloat(-12.5f);       // -12.50
digitLedDisplay.clear();
digitLedDisplay.printFloat(0.125f, 3, 1); // 0.125, shifted left one digit
```

Non-finite values, invalid precision and results that do not fit leave
the display unchanged. A float has about seven significant decimal digits.
For exact integer output, use `printDigit()`.

*Start From Digit: Default Value Zero*\
`digitLedDisplay.printDigit(1234);`\
![digidled0](https://cloud.githubusercontent.com/assets/3593584/26308379/a9b9fd84-3f01-11e7-924b-f0f810f4d22a.jpg)

*Start From Digit 4*\
`digitLedDisplay.printDigit(1234, 4);`\
![digidled4](https://cloud.githubusercontent.com/assets/3593584/26308387/b0f90c7a-3f01-11e7-93a0-2834827b2145.jpg)

## Quickstart

```c
#include <DigitLedDisplay.h>

// initialize with pin numbers for data, cs, and clock
DigitLedDisplay ld = DigitLedDisplay(7, 6, 5);

void setup() {
  ld.setBright(15); // range is 0-15
  ld.setDigitLimit(8);
}

long i = 12345678;

void loop() {
  ld.printDigit(i++);
  delay(10);
}
```

For additional features see [Digit7SegmentDemo.ino](examples/Digit7SegmentDemo/Digit7SegmentDemo.ino)
