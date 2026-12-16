#include <DigitLedDisplay.h>

DigitLedDisplay display(7, 6, 5); // DIN, CS, CLK

void setup() {
  display.setDigitLimit(6);
  display.printDigit(143527);
}

void loop() {
  // Alternate between 143527 and 14.35.27 without blocking.
  const bool visible = (millis() / 500UL) % 2;
  display.setDot(2, visible); // after 5
  display.setDot(4, visible); // after 4
}
