#pragma once
#include <stdint.h>

enum { SPI_MODE0 = 0 };
struct SPISettings {
    uint32_t clock;
    int order, mode;
    SPISettings(uint32_t hz, int bits, int m) : clock(hz), order(bits), mode(m) {}
};

struct SPIClass {
    void begin();
    void beginTransaction(SPISettings settings);
    void transfer16(uint16_t word);
    void endTransaction();
};

extern SPIClass SPI;
