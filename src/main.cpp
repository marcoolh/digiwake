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
  Serial.begin(115200);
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
  Serial.printf("%02d:%02d:%02d\n",
    rtc.fromBcd(rtc.readReg(2)),
    rtc.fromBcd(rtc.readReg(1)),
    rtc.fromBcd(rtc.readReg(0) & 0x7F)
  );
  delay(1000);
}