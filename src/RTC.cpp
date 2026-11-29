#include "RTC.h"
// #include "esp32-hal-gpio.h"
#include "esp32-hal.h"
#include <cstdint>

RTC::RTC(uint8_t rst, uint8_t dat, uint8_t clk)
    : _rst(rst), _dat(dat), _clk(clk) {
}

void RTC::write(uint8_t b) {
    pinMode(_dat, OUTPUT);
    for (int i = 0; i < 8; i++) {
        digitalWrite(_dat, (b >> i) & 1);
        digitalWrite(_clk, HIGH);
        delayMicroseconds(2);
        digitalWrite(_clk, LOW);
        delayMicroseconds(2);
    }
}

uint8_t RTC::read() {
    uint8_t b = 0;
    pinMode(_dat, INPUT);
    for (int i = 0; i < 8; i++) {
        if (digitalRead(_dat)) b |= 1 << i;
        digitalWrite(_clk, HIGH);
        delayMicroseconds(2);
        digitalWrite(_clk, LOW);
        delayMicroseconds(2);
    }
    return b;
}

void RTC::writeReg(uint8_t r, uint8_t v) {
    digitalWrite(_rst, HIGH);
    write(0x80 | (r << 1));
    write(v);
    digitalWrite(_rst, LOW);
}

uint8_t RTC::readReg(uint8_t r) {
    digitalWrite(_rst, HIGH);
    write(0x81 | (r << 1));
    uint8_t v = read();
    digitalWrite(_rst, LOW);
    return v;
}

uint8_t RTC::fromBcd(uint8_t v) {
    return (v >> 4) * 10 + (v & 0x0F);
}