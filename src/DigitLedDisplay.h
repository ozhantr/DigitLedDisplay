#ifndef DigitLedDisplay_h
#define DigitLedDisplay_h

#if (defined(__AVR__))
#include <avr/pgmspace.h>
#else
#include <pgmspace.h>
#endif

#if (ARDUINO >= 100)
#include <Arduino.h>
#else
#include <WProgram.h>
#endif

const static byte charTable [] PROGMEM = {
    B01111110,B00110000,B01101101,B01111001,B00110011,B01011011,B01011111,B01110000,B01111111,B01111011,
    0x77, 0x1f, 0x4e, 0x3d, 0x4f, 0x47 // A, b, C, d, E, F
};

class DigitLedDisplay
{
	private:
		int DIN_PIN;
		int CS_PIN;
		int CLK_PIN;
		int _digitLimit;
		bool hardwareSPI;
		bool spiReady;
		byte lastSegments[8] = {};
		byte knownDigits = 0;
		byte dotMask = 0;
		void changeDot(byte position, bool enabled, bool& started);
		void renderDigit(byte position, byte data, bool automatic, bool& started);
		void updateDigit(byte address, byte data, bool& started);
		void beginWrite();
		void writeRegister(byte address, byte data);
		void endWrite();
		bool reverseDigits = false;
		byte digitAddress(byte position) const;
		byte table(int val);
		void printMagnitude(unsigned long magnitude, bool negative, byte places, byte startDigit, bool automatic);
	public:
		DigitLedDisplay(int dinPin, int csPin, int clkPin);
		explicit DigitLedDisplay(int csPin);
		void setBright(int brightness);
		void setDigitLimit(int limit);
		void setReverse(bool enabled);
		void setDot(byte position, bool enabled);
		void setAllDots(bool enabled);
		void printDigit(long number, byte startDigit = 0);
		void printHex(uint32_t number, byte startDigit = 0);
		void printFloat(float number, byte decimalPlaces = 2, byte startDigit = 0);
		void write(byte address, byte data);
		void clear();
		void on();
		void off();		
};

#endif	//DigitLedDisplay.h
