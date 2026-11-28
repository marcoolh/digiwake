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

    display.drawDigit(0, 0, 1);
    display.drawDigit(8, 0, 2);
    display.drawDigit(16, 0, 3);
    display.drawDigit(24, 0, 4);

    display.refresh();
}

void loop() {

}