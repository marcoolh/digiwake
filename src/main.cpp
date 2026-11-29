#include <NeuroBoardS3.h>
#include "MatrixDisplay.h"
#include "RTC.h"
#include "esp32-hal-gpio.h"

#define MATRIX_CLK 2
#define MATRIX_CS 10
#define MATRIX_DIN 11
#define RTC_RST 39
#define RTC_DAT 40
#define RTC_CLK 1

uint8_t lastSec = 0xFF;

MatrixDisplay display(
    MATRIX_DIN,
    MATRIX_CLK,
    MATRIX_CS
);

RTC rtc(
  RTC_RST,
  RTC_DAT,
  RTC_CLK
);

void setup() {
  display.begin();
  pinMode(RTC_CLK, OUTPUT);
  pinMode(RTC_RST, OUTPUT);
  digitalWrite(RTC_CLK, LOW);
  digitalWrite(RTC_RST, LOW);

  rtc.writeReg(7, 0x00);
  rtc.writeReg(0, 0x00);
  rtc.writeReg(1, 0x30);
  rtc.writeReg(2, 0x12);
}

void loop() {
  uint8_t secReg = rtc.readReg(0) & 0x7F;

  if (secReg != lastSec) {
    lastSec = secReg;
    display.clear();
    display.drawTime(
      rtc.fromBcd(rtc.readReg(2)),
      rtc.fromBcd(rtc.readReg(1)),
      rtc.fromBcd(rtc.readReg(0) & 0x7F),
      0 // 12h format by default, settings will be added later
    );
    display.drawCustom(11, 2, display.timeDotsBitmap, 1, 4);
    display.refresh();
}
  delay(20); // check every 20ms if the second have changed
}