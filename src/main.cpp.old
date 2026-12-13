#include "MatrixDisplay.h"
#include "RTC.h"
#include "esp32-hal-gpio.h"
#include "esp32-hal.h"
#include <NeuroBoardS3.h>
#include <cstdint>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define MATRIX_CLK 2
#define MATRIX_CS 10
#define MATRIX_DIN 11
#define RTC_RST 39
#define RTC_DAT 40
#define RTC_CLK 1

#define BTN_MENU 15
#define BTN_PLUS 16
#define BTN_MOINS 17
#define BTN_OK 18

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64 

uint8_t lastSec = 0xFF;
uint32_t tickMs = 0; // current half second. used only to toggle the dots
uint32_t btnMs = 0; //debouncing
bool midDone = true; // done the opoeration between 2 seconds
bool menu_open = false;

MatrixDisplay display(MATRIX_DIN, MATRIX_CLK, MATRIX_CS);
RTC rtc(RTC_RST, RTC_DAT, RTC_CLK);
Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void IRAM_ATTR menu() {
  if (millis() - btnMs > 10) { // Software debouncing buton
    oled.clearDisplay();
    oled.setTextSize(2);
    oled.setTextColor(WHITE);
    oled.setCursor(20, 30);
    oled.println("Menu");
    oled.display();
  }
  btnMs = millis();
}

void setup() {
  Serial.begin(115200);
  display.begin();
  pinMode(RTC_CLK, OUTPUT);
  pinMode(RTC_RST, OUTPUT);
  digitalWrite(RTC_CLK, LOW);
  digitalWrite(RTC_RST, LOW);

  pinMode(BTN_MENU, INPUT_PULLUP);
  pinMode(BTN_MENU, INPUT_PULLUP);
  pinMode(BTN_MENU, INPUT_PULLUP);
  pinMode(BTN_MENU, INPUT_PULLUP);

  attachInterrupt(BTN_MENU, menu, RISING);
  attachInterrupt(BTN_MENU, menu, RISING);
  attachInterrupt(BTN_MENU, menu, RISING);
  attachInterrupt(BTN_MENU, menu, RISING);

  if(!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  delay(100);

  oled.clearDisplay();
  oled.setTextSize(2);
  oled.setTextColor(WHITE);
  oled.setCursor(20, 30);
  oled.println("DIGIWAKE");
  oled.display(); 
}

void render(bool dots) {
  display.clear();
  display.drawTime(rtc.fromBcd(rtc.readReg(2)), rtc.fromBcd(rtc.readReg(1)),
                   rtc.fromBcd(rtc.readReg(0) & 0x7F), 1);
  if (dots)
    display.drawCustom(11, 2, display.timeDotsBitmap, 1, 4);
  display.refresh();
}

void loop() {
  uint8_t secReg = rtc.readReg(0) & 0x7F;

  if (secReg != lastSec) { // the second just changed
    lastSec = secReg;
    tickMs = millis();
    midDone = false;
    render(true); // dots on
  } else if (!midDone && millis() - tickMs >= 500) {
    midDone = true;
    render(false); // dots off
  }

  delay(20);
}