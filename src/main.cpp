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

void setup() {
  display.begin();

  for (int h=12; h<24; h++) {
    for (int m=0; m<60; m++) {
      for (int s=0; s<60; s++) {
        display.clear();
        display.drawTime(h, m, s, 0);
        display.refresh();
      }
    }
  }
}

void loop() {

}