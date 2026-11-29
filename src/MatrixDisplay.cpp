#include "MatrixDisplay.h"
#include <cstdint>
#include <fcntl.h>

MatrixDisplay::MatrixDisplay(uint8_t din, uint8_t clk, uint8_t cs)
    : _din(din), _clk(clk), _cs(cs) {
}

void MatrixDisplay::sendByte(uint8_t value) {
    for (int i = 7; i >= 0; i--) {
        digitalWrite(_clk, LOW);
        digitalWrite(_din, (value >> i) & 1);
        digitalWrite(_clk, HIGH);
    }
}

void MatrixDisplay::sendCommand(uint8_t module,
                                uint8_t address,
                                uint8_t data) {
    digitalWrite(_cs, LOW);

    // Modules are chained: module 3 receives the first word.
    for (int i = MODULES - 1; i >= 0; i--) {
        if (i == module) {
            sendByte(address);
            sendByte(data);
        } else {
            sendByte(0);
            sendByte(0);
        }
    }

    digitalWrite(_cs, HIGH);
}

void MatrixDisplay::begin() {
    pinMode(_din, OUTPUT);
    pinMode(_clk, OUTPUT);
    pinMode(_cs, OUTPUT);

    digitalWrite(_cs, HIGH);
    digitalWrite(_clk, LOW);

    // Initialize every module.
    for (int i = 0; i < MODULES; i++) {
        sendCommand(i, 0x0F, 0); // Display test OFF
        sendCommand(i, 0x09, 0); // No BCD decoding
        sendCommand(i, 0x0B, 7); // Scan all 8 rows
        sendCommand(i, 0x0A, 5); // Brightness
        sendCommand(i, 0x0C, 1); // Normal operation
    }

    clear();
}

void MatrixDisplay::clear() {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            buffer[y][x] = 0;
        }
    }

    refresh();
}

void MatrixDisplay::setPixel(int x, int y, bool state) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT)
        return;

    buffer[y][x] = state ? 1 : 0;
}

bool MatrixDisplay::getPixel(int x, int y) {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT)
        return false;

    return buffer[y][x];
}

void MatrixDisplay::refresh() {
    for (int module = 0; module < MODULES; module++) {
        for (int y = 0; y < HEIGHT; y++) {
            uint8_t rowData = 0;

            for (int x = 0; x < 8; x++) {
                int globalX = module * 8 + x;

                if (buffer[y][globalX]) {
                    rowData |= (1 << x);
                }
            }

            sendCommand(module, y + 1, rowData);
        }
    }
}

void MatrixDisplay::drawLine(int x0, int y0, int x1, int y1) {
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);

    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;

    int err = dx - dy;

    while (true) {
        setPixel(x0, y0);

        if (x0 == x1 && y0 == y1)
            break;

        int e2 = 2 * err;

        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }

        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void MatrixDisplay::drawRect(int x, int y, int width, int height) {
    drawLine(x, y, x + width - 1, y);
    drawLine(x, y, x, y + height - 1);
    drawLine(x + width - 1, y,
             x + width - 1, y + height - 1);
    drawLine(x, y + height - 1,
             x + width - 1, y + height - 1);
}

void MatrixDisplay::fillRect(int x, int y, int width, int height) {
    for (int py = y; py < y + height; py++) {
        for (int px = x; px < x + width; px++) {
            setPixel(px, py);
        }
    }
}

void MatrixDisplay::drawCustom(int x, int y, const uint8_t *bitmap, int width, int height) {
    for (int py = 0; py < height; py++) {
        for (int px = 0; px < width; px++) {
            if (pgm_read_byte(&(bitmap[py * width + px]))) {
                setPixel(x + px, y + height - 1 - py);
            }
        }
    }
}


const uint8_t MatrixDisplay::digitBitmaps[10][24] = {
    {
        0, 1, 1, 0,
        1, 0, 0, 1,
        1, 0, 1, 1, 
        1, 1, 0, 1,
        1, 0, 0, 1,
        0, 1, 1, 0
    },
    {
        0, 0, 1, 0,
        0, 1, 1, 0,
        0, 0, 1, 0,
        0, 0, 1, 0,
        0, 0, 1, 0,
        0, 1, 1, 1
    },
    {
        0, 1, 1, 0,
        1, 0, 0, 1,
        0, 0, 0, 1,
        0, 1, 1, 0,
        1, 0, 0, 0,
        1, 1, 1, 1
    },
    {
        0, 1, 1, 0,
        1, 0, 0, 1,
        0, 0, 1, 0,
        0, 0, 0, 1,
        1, 0, 0, 1,
        0, 1, 1, 0
    },
    {
        0, 0, 1, 0,
        0, 1, 1, 0,
        1, 0, 1, 0,
        1, 1, 1, 1,
        0, 0, 1, 0,
        0, 0, 1, 0
    },
    {
        1, 1, 1, 1,
        1, 0, 0, 0,
        0, 1, 1, 0,
        0, 0, 0, 1,
        1, 0, 0, 1,
        0, 1, 1, 0
    },
    {
        0, 1, 1, 0,
        1, 0, 0, 1,
        1, 0, 0, 0,
        1, 1, 1, 0,
        1, 0, 0, 1,
        0, 1, 1, 0
    },
    {
        1, 1, 1, 1,
        0, 0, 0, 1,
        0, 0, 1, 0,
        0, 1, 0, 0,
        0, 1, 0, 0,
        0, 1, 0, 0
    },
    {
        0, 1, 1, 0,
        1, 0, 0, 1,
        0, 1, 1, 0,
        1, 0, 0, 1,
        1, 0, 0, 1,
        0, 1, 1, 0
    },
    {
        0, 1, 1, 0,
        1, 0, 0, 1,
        1, 0, 0, 1,
        0, 1, 1, 1,
        0, 0, 0, 1,
        0, 1, 1, 0
    }
};

void MatrixDisplay::drawDigit(int x, int y, int digit) {
    drawCustom(x, y, digitBitmaps[digit], 4, 6);
}

const uint8_t MatrixDisplay::microDigitBitmaps[10][9] = {
    {
        0, 0, 0,
        0, 0, 0,
        0, 0, 0
    },
    {
        0, 0, 0,
        0, 1, 0,
        0, 0, 0
    },
    {
        1, 0, 0,
        0, 0, 0,
        0, 0, 1
    },
    {
        1, 0, 0,
        0, 1, 0,
        0, 0, 1
    },
    {
        1, 0, 1,
        0, 0, 0,
        1, 0, 1
    },
    {
        1, 0, 1,
        0, 1, 0,
        1, 0, 1
    },
    {
        1, 0, 1,
        1, 0, 1,
        1, 0, 1
    },
    {
        1, 0, 1,
        1, 1, 1,
        1, 0, 1
    },
    {
        1, 1, 1,
        1, 0, 1,
        1, 1, 1
    },
    {
        1, 1, 1,
        1, 1, 1,
        1, 1, 1
    }
};

void MatrixDisplay::drawMicroDigit(int x, int y, int digit) {
    drawCustom(x, y, microDigitBitmaps[digit], 3, 3);
}

const uint8_t MatrixDisplay::AMPMBitmaps[2][28] = {
    {
        0, 1, 0, 0, 1, 0, 1,
        1, 0, 1, 0, 1, 1, 1,
        1, 1, 1, 0, 1, 0, 1,
        1, 0, 1, 0, 1, 0, 1
    },
    {
        1, 1, 0, 0, 1, 0, 1,
        1, 0, 1, 0, 1, 1, 1,
        1, 1, 0, 0, 1, 0, 1,
        1, 0, 0, 0, 1, 0, 1
    }
};

void MatrixDisplay::drawAMPM(int x, int y, int isAfternoon) {
    drawCustom(x, y, AMPMBitmaps[isAfternoon], 7, 4);
}

void MatrixDisplay::drawTime(int hours, int minutes, int seconds, bool is24hF) {
    if (!is24hF) {
    drawAMPM(25, 4, hours / 12);
    hours = (hours - 1) % 12 + 1; //reste avec 12 au lieu de 0
  }
  drawDigit(1, 1, hours / 10);
  drawDigit(6, 1, hours % 10);
  drawDigit(13, 1, minutes / 10);
  drawDigit(18, 1, minutes % 10);
  drawMicroDigit(25, 0, seconds / 10);
  drawMicroDigit(29, 0, seconds % 10);
}

const uint8_t MatrixDisplay::timeDotsBitmap[4] = {1, 0, 0, 1};