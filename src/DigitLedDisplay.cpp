#include <SPI.h>
#include <math.h>
#include <stdint.h>
#include "DigitLedDisplay.h"

#define DECODEMODE_ADDR 9
#define BRIGHTNESS_ADDR	10
#define SCANLIMIT_ADDR	11
#define SHUTDOWN_ADDR	12
#define DISPLAYTEST_ADDR 15


DigitLedDisplay::DigitLedDisplay(int dinPin, int csPin, int clkPin) {
	DIN_PIN = dinPin;
	CS_PIN = csPin;
	CLK_PIN = clkPin;
	_digitLimit = 8;
	hardwareSPI = false;
	spiReady = false;
	
	pinMode(DIN_PIN, OUTPUT);
	pinMode(CS_PIN, OUTPUT);
	pinMode(CLK_PIN, OUTPUT);
	digitalWrite(CS_PIN, HIGH);
}

// Hardware pins belong to the default SPI bus. Defer I/O until setup().
DigitLedDisplay::DigitLedDisplay(int csPin)
	: DIN_PIN(0), CS_PIN(csPin), CLK_PIN(0), _digitLimit(8),
	  hardwareSPI(true), spiReady(false) {}

void DigitLedDisplay::setBright(int brightness) {
    if (brightness>=0 && brightness<16)	
        write(BRIGHTNESS_ADDR, brightness);
}

void DigitLedDisplay::setDigitLimit(int limit) {
	if (limit < 1 || limit > 8) return;
	_digitLimit = limit;
	knownDigits = 0; // Reinitialize every active digit, including after a display reset.

	write(DISPLAYTEST_ADDR, 0);
	write(SCANLIMIT_ADDR, limit-1);

	// 0: Register Format
	// 255: Code B Font (0xff)
	write(DECODEMODE_ADDR, 0);
	clear();
	write(SHUTDOWN_ADDR, 1);
}

		
void DigitLedDisplay::on() {
	write(SHUTDOWN_ADDR, 0x01);
}

void DigitLedDisplay::off() {
	write(SHUTDOWN_ADDR, 0x00);
}

void DigitLedDisplay::changeDot(byte position, bool enabled, bool& started) {
	const byte bit = 1U << position;
	if (enabled) dotMask |= bit;
	else dotMask &= ~bit;

	const byte address = digitAddress(position + 1);
	const byte segments = lastSegments[address - 1] & 0x7f;
	updateDigit(address, segments | (enabled ? 0x80 : 0), started);
}

void DigitLedDisplay::setDot(byte position, bool enabled) {
	if (position >= _digitLimit) return;
	bool started = false;
	changeDot(position, enabled, started);
	if (started) endWrite();
}

void DigitLedDisplay::setAllDots(bool enabled) {
	bool started = false;
	for (byte i = 0; i < _digitLimit; ++i) changeDot(i, enabled, started);
	if (started) endWrite();
}

// Render a one-based logical digit. Floats own the dots in their field.
void DigitLedDisplay::renderDigit(byte position, byte data, bool automatic, bool& started) {
	const byte bit = 1U << (position - 1);
	if (automatic) dotMask &= ~bit;
	else if (dotMask & bit) data |= 0x80;
	updateDigit(digitAddress(position), data, started);
}

void DigitLedDisplay::clear() {
	dotMask = 0;
	bool started = false;
	for (int i = 1; i <= _digitLimit; i++) {
		updateDigit(i, 0, started);
	}
	if (started) endWrite();
}

byte DigitLedDisplay::table(int val) {
	byte tableValue;
	tableValue = pgm_read_byte_near(charTable + val);
	return tableValue;
}

void DigitLedDisplay::write(volatile byte address, volatile byte data) {
	beginWrite();
	writeRegister(address, data);
	endWrite();
}

void DigitLedDisplay::beginWrite() {
	if (!hardwareSPI) return;
	if (!spiReady) {
		pinMode(CS_PIN, OUTPUT);
		digitalWrite(CS_PIN, HIGH);
		SPI.begin();
		spiReady = true;
	}
	SPI.beginTransaction(SPISettings(10000000, MSBFIRST, SPI_MODE0));
}

void DigitLedDisplay::writeRegister(byte address, byte data) {
	// Each register needs its own LOAD/CS edge, even in a shared transaction.
	digitalWrite(CS_PIN, LOW);
	if (hardwareSPI) {
		SPI.transfer16((static_cast<uint16_t>(address) << 8) | data);
	} else {
		shiftOut(DIN_PIN, CLK_PIN, MSBFIRST, address);
		shiftOut(DIN_PIN, CLK_PIN, MSBFIRST, data);
	}
	digitalWrite(CS_PIN, HIGH);

	// Only the low four address bits select a MAX7219/MAX7221 register.
	const byte reg = address & 0x0f;
	if (reg >= 1 && reg <= 8) {
		lastSegments[reg - 1] = data;
		knownDigits |= 1U << (reg - 1);
	}
}

void DigitLedDisplay::updateDigit(byte address, byte data, bool& started) {
	const byte index = address - 1;
	if ((knownDigits & (1U << index)) && lastSegments[index] == data) return;
	if (!started) {
		beginWrite();
		started = true;
	}
	writeRegister(address, data);
}

void DigitLedDisplay::endWrite() {
	if (hardwareSPI) SPI.endTransaction();
}

void DigitLedDisplay::setReverse(bool enabled) {
	reverseDigits = enabled;
}

byte DigitLedDisplay::digitAddress(byte position) const {
	return reverseDigits ? _digitLimit + 1 - position : position;
}

void DigitLedDisplay::printDigit(long number, byte startDigit) {
	if (startDigit >= _digitLimit || startDigit >= 8) return;

	// Work in unsigned arithmetic so LONG_MIN is safe to negate.
	const bool negative = number < 0;
	unsigned long magnitude = static_cast<unsigned long>(number);
	if (negative) magnitude = 0UL - magnitude;

	printMagnitude(magnitude, negative, 0, startDigit, false);
}

void DigitLedDisplay::printHex(uint32_t number, byte startDigit) {
	byte count = 1;
	for (uint32_t remaining = number >> 4; remaining; remaining >>= 4) ++count;
	if (_digitLimit > 8 || startDigit + count > _digitLimit) return;

	bool started = false;
	for (byte i = count; i > 0; --i) {
		const byte digit = (number >> (4 * (i - 1))) & 0x0f;
		renderDigit(startDigit + i, table(digit), false, started);
	}
	if (started) endWrite();
}

void DigitLedDisplay::printFloat(float number, byte decimalPlaces, byte startDigit) {
	if (decimalPlaces > 7 || startDigit >= 8 || startDigit >= _digitLimit) return;
	if (!(number > -100000000.0f && number < 100000000.0f)) return; // Also rejects NaN.

	// Scale the binary significand exactly, even on AVR where double is float.
	// 24 bits times 10^7 fits in 48 bits. Round once, ties away from zero.
	int exponent = 0;
	const float fraction = frexp(fabs(number), &exponent);
	uint64_t scaled = static_cast<uint32_t>(fraction * 16777216.0f);
	for (byte i = 0; i < decimalPlaces; ++i) scaled *= 10;

	const int shift = 24 - exponent;
	if (shift >= 64) scaled = 0;
	else if (shift > 0) scaled = (scaled + (uint64_t(1) << (shift - 1))) >> shift;
	else scaled <<= -shift;

	if (scaled > 99999999UL) return;
	printMagnitude(static_cast<unsigned long>(scaled), number < 0 && scaled != 0,
	               decimalPlaces, startDigit, true);
}

void DigitLedDisplay::printMagnitude(unsigned long magnitude, bool negative, byte places, byte startDigit, bool automatic) {
	// Check the complete value before writing any display registers.
	byte digits[8];
	byte count = 0;
	do {
		if (count == sizeof(digits)) return;
		digits[count++] = magnitude % 10;
		magnitude /= 10;
	} while (magnitude || count <= places);

	const int leftmost = startDigit + count + (negative ? 1 : 0);
	if (_digitLimit > 8 || leftmost > _digitLimit) return;

	bool started = false;
	if (negative) renderDigit(leftmost, 0x01, automatic, started); // Middle segment
	const int figureLength = count;
	const int dotpos = figureLength - places;
	for (int i = 0; i < figureLength; ++i) {
		byte tableValue = table(digits[figureLength - i - 1]);
		if (i + 1 == dotpos && places > 0) {
			tableValue |= 0x80;
		}
		renderDigit(figureLength - i + startDigit, tableValue, automatic, started);
	}
	if (started) endWrite();
}
