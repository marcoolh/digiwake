#pragma once

#include <Arduino.h>
#include <cstdint>

class MatrixDisplay {
public:
    static constexpr uint8_t WIDTH = 32;
    static constexpr uint8_t HEIGHT = 8;
    static constexpr uint8_t MODULES = 4;

    MatrixDisplay(uint8_t din, uint8_t clk, uint8_t cs);

    void begin();
    void clear();

    void setPixel(int x, int y, bool state = true);
    bool getPixel(int x, int y);

    void drawLine(int x0, int y0, int x1, int y1);
    void drawRect(int x, int y, int width, int height);
    void fillRect(int x, int y, int width, int height);

    void drawCustom(int x, int y, const uint8_t *bitmap, int width, int height);
    void drawDigit(int x, int y, int digit);

    void drawTime(int hours, int minutes, int seconds, bool is24hF);
    void drawMicroDigit(int x, int y, int digit);
    void drawAMPM(int x, int y, int isAfternoon);

    void refresh();

    static const uint8_t digitBitmaps[10][24];              // 10 digits, each 4x6 pixels
    static const uint8_t microDigitBitmaps[10][9];          // 3x3 pixel digits
    static const uint8_t AMPMBitmaps[2][28]; // 7x4 pixel indicator
    static const uint8_t timeDotsBitmap[4]; // blinking dots in the middle of the clock

private:
    uint8_t _din, _clk, _cs;

    uint8_t buffer[HEIGHT][WIDTH];

    void sendByte(uint8_t value);
    void sendCommand(uint8_t module, uint8_t address, uint8_t data);
};