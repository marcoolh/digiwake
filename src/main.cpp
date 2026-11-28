#include <NeuroBoardS3.h>
#include "MatrixDisplay.h"

#define MATRIX_CLK 2
#define MATRIX_CS 20
#define MATRIX_DIN 21

MatrixDisplay display(
    MATRIX_DIN,
    MATRIX_CLK,
    MATRIX_CS
);

void setup() {
    display.begin();
    display.clear();

    display.drawCustom(1, 1, MatrixDisplay::digitBitmaps[0], 4, 6);
    display.drawCustom(6, 1, MatrixDisplay::digitBitmaps[1], 4, 6);
    display.drawCustom(11, 1, MatrixDisplay::digitBitmaps[2], 4, 6);
    display.drawCustom(16, 1, MatrixDisplay::digitBitmaps[3], 4, 6);
    display.drawCustom(21, 1, MatrixDisplay::digitBitmaps[4], 4, 6);

    display.refresh();
}

void loop() {

}