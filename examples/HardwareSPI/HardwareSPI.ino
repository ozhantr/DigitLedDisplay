#include <DigitLedDisplay.h>

// Connect DIN to MOSI, CLK to SCK and CS to pin 10 (Uno or Mega).
DigitLedDisplay display(10);

void setup() {
  display.setDigitLimit(8);
  display.setBright(5);
  display.printFloat(-12.5f, 1);
}

void loop() {}
