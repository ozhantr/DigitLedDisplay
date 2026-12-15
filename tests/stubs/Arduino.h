#pragma once

#include <cstdlib>
#include <string>

using byte = unsigned char;
enum { LOW, HIGH, OUTPUT, MSBFIRST };

class String : public std::string {
public:
    explicit String(long value) : std::string(std::to_string(value)) {}
};

void pinMode(int pin, int mode);
void digitalWrite(int pin, int level);
void shiftOut(int dataPin, int clockPin, int order, byte value);

#define B01111110 0b01111110
#define B00110000 0b00110000
#define B01101101 0b01101101
#define B01111001 0b01111001
#define B00110011 0b00110011
#define B01011011 0b01011011
#define B01011111 0b01011111
#define B01110000 0b01110000
#define B01111111 0b01111111
#define B01111011 0b01111011
#define B00000000 0b00000000
