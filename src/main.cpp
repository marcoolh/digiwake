#include <NeuroBoardS3.h>
#include <cstdint>
#include "HardwareSerial.h"
#include "MatrixDisplay.h"
#include "RTC.h"
#include "esp32-hal-gpio.h"
#include "esp32-hal.h"

#define MATRIX_CLK 2
#define MATRIX_CS 10
#define MATRIX_DIN 11
#define RTC_RST 39
#define RTC_DAT 40
#define RTC_CLK 1

uint8_t lastSec = 0xFF;
uint32_t tickMs = 0;  // current half second. used only to toggle the dots
bool midDone = true;  // done the opoeration between 2 seconds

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

  // rtc.writeReg(7, 0x00);
  // rtc.writeReg(0, 0x00);
  // rtc.writeReg(1, 0x30);
  // rtc.writeReg(2, 0x12);
}

void render(bool dots) {
  display.clear();
  display.drawTime(
    rtc.fromBcd(rtc.readReg(2)),
    rtc.fromBcd(rtc.readReg(1)),
    rtc.fromBcd(rtc.readReg(0) & 0x7F),
    0
  );
  if (dots) display.drawCustom(11, 2, display.timeDotsBitmap, 1, 4);
  display.refresh();
}

void loop() {
  uint8_t secReg = rtc.readReg(0) & 0x7F;

  if (secReg != lastSec) {                       // the second just changed
    lastSec = secReg;
    tickMs = millis();
    midDone = false;
    render(true);                                // dots on
  } else if (!midDone && millis() - tickMs >= 500) {
    midDone = true;
    render(false);                               // dots off
  }

  delay(20);
}