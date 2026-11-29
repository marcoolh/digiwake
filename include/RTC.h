#include <cstdint>
class RTC {
public:
    RTC(uint8_t rst, uint8_t dat, uint8_t clk);
;
    void writeReg(uint8_t r, uint8_t v);
    uint8_t readReg(uint8_t r);
    uint8_t fromBcd(uint8_t v);
private:
    uint8_t _rst, _dat, _clk;
    void write(uint8_t b);
    uint8_t read();
};