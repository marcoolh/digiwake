#include <NeuroBoardS3.h>
#include "MatrixDisplay.h"

#define MATRIX_CLK 2
#define MATRIX_CS 10
#define MATRIX_DIN 11

MatrixDisplay display(
    MATRIX_DIN,
    MATRIX_CLK,
    MATRIX_CS
);

void drawTime(int hours, int minutes, int seconds, bool is24hF) {
  if (!is24hF) {
    display.drawAMPM(25, 4, hours / 12);
    hours = (hours - 1) % 12 + 1; //reste avec 12 au lieu de 0
  }
  display.drawDigit(1, 1, hours / 10);
  display.drawDigit(6, 1, hours % 10);
  display.drawDigit(13, 1, minutes / 10);
  display.drawDigit(18, 1, minutes % 10);
  display.drawMicroDigit(25, 0, seconds / 10);
  display.drawMicroDigit(29, 0, seconds % 10);
}

void setup() {
  display.begin();

  for (int h=12; h<24; h++) {
    for (int m=0; m<60; m++) {
      for (int s=0; s<60; s++) {
        display.clear();
        drawTime(h, m, s, 0);
        display.refresh();
      }
    }
  }
}

void loop() {

}