/*
 *  DIGIWAKE - programme principal (main.cpp)
 *  Réveil ESP32-S3 Neuroboard - ING1 ECE
 *
 *  Ce fichier remplace votre ancien main. Il garde vos classes
 *  MatrixDisplay et RTC telles quelles et ajoute :
 *    - 4 boutons (MENU, +, -, OK) lus SANS interruption, avec anti-rebond
 *    - un menu sur l'écran OLED (heure, réveil, ON/OFF, 12/24 h,
 *      durée du snooze, choix de la mélodie)
 *    - l'alarme : mélodie jouée avec ledcWriteTone(), stockée en Flash
 *    - le snooze (bouton + ou -, ou la main devant le capteur ultrason)
 *    - l'arrêt immédiat (bouton OK ou MENU)
 *    - la sauvegarde des réglages en mémoire non volatile (Preferences)
 *
 *  Aucun delay() dans la boucle : tout est cadencé avec millis(),
 *  donc aucun état n'est bloquant.
 * =====================================================================
 */

#include <Arduino.h>
#include <esp_arduino_version.h>
#include "MatrixDisplay.h"
#include "RTC.h"
#include <NeuroBoardS3.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>

// ------------------------------------------------------------------
//  Broches
// ------------------------------------------------------------------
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

#define OLED_SDA 8
#define OLED_SCL 9
#define OLED_ADDR 0x3C

#define BUZZER_PIN 42    // A VERIFIER sur votre montage
#define BUZZER_CANAL 0   // canal LEDC (utilisé seulement avec le core ESP32 2.x)
#define US_TRIG 5        // A VERIFIER : TRIG du HC-SR04
#define US_ECHO 4        // A VERIFIER : ECHO du HC-SR04

// ------------------------------------------------------------------
//  Paramètres
// ------------------------------------------------------------------
#define UTILISER_ULTRASON 1        // mettre 0 si le HC-SR04 n'est pas branché
#define SEUIL_SNOOZE_CM 10         // main à moins de 10 cm = snooze
#define ARRET_AUTO_MS 0            // 0 = la mélodie boucle jusqu'à l'arrêt
                                   // 10000 = arrêt automatique au bout de 10 s
#define TIMEOUT_MENU_MS 30000      // retour à l'accueil après 30 s sans appui
#define ANTI_REBOND_MS 30          // anti-rebond des boutons
#define REPET_DEBUT_MS 600         // appui long sur +/- : défilement rapide
#define REPET_PERIODE_MS 120

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// ------------------------------------------------------------------
//  Objets
// ------------------------------------------------------------------
MatrixDisplay display(MATRIX_DIN, MATRIX_CLK, MATRIX_CS);
RTC rtc(RTC_RST, RTC_DAT, RTC_CLK);
Adafruit_SSD1306 oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Preferences prefs;
bool oledOk = false;

// ------------------------------------------------------------------
//  Réglages (sauvegardés en Flash, gardés après un reset)
// ------------------------------------------------------------------
struct Reglages {
  uint8_t alH = 7;        // heure du réveil
  uint8_t alM = 0;        // minutes du réveil
  bool alOn = false;      // réveil activé ?
  bool fmt24 = true;      // true = 24 h, false = 12 h AM/PM
  uint8_t snoozeMin = 5;  // durée du snooze en minutes (1 à 30)
  uint8_t melodie = 0;    // 0 = mélodie 1, 1 = mélodie 2
} reg;

// ------------------------------------------------------------------
//  Machine à états de l'interface
// ------------------------------------------------------------------
enum Ecran { ACCUEIL, MENU_LISTE, EDIT_HEURE, EDIT_ALARME, EDIT_FORMAT, EDIT_SNOOZE, SONNERIE };
Ecran ecran = ACCUEIL;

enum { ITEM_HEURE, ITEM_ALARME, ITEM_ONOFF, ITEM_FORMAT, ITEM_SNOOZE, ITEM_MELODIE, ITEM_RETOUR, NB_ITEMS };
const char *const NOMS_ITEMS[NB_ITEMS] = {
  "Regler heure", "Regler reveil", "Reveil", "Format", "Snooze", "Melodie", "Retour"
};
int itemSel = 0;

// Valeurs en cours de modification (on ne sauve qu'au "OK" final)
uint8_t editH = 0, editM = 0, editVal = 0;
uint8_t editChamp = 0;  // 0 = heures, 1 = minutes
bool editFmt24 = true;

// ------------------------------------------------------------------
//  Heure courante (lue dans le DS1302)
// ------------------------------------------------------------------
uint8_t heureH = 0, heureM = 0, heureS = 0;
uint32_t dernierRTC = 0;

// Matrice : synchronisation des deux points sur les secondes du RTC
uint8_t lastSec = 0xFF;
uint32_t tickMs = 0;
uint32_t derniereCleMatrice = 0xFFFFFFFF;

// OLED : on ne redessine que quand quelque chose a changé
bool oledSale = true;
uint32_t finSplash = 0;

// Boutons
uint32_t dernierAppui = 0;

// Alarme / snooze / mélodie
bool snoozeActif = false;
uint32_t snoozeDebut = 0;
uint8_t snoozeFinH = 0, snoozeFinM = 0;
int16_t derniereMinuteDeclenchee = -1;
uint32_t sonnerieDebut = 0;
uint8_t noteIndex = 0;
uint32_t noteDebut = 0;
uint32_t dernierUS = 0;

// ------------------------------------------------------------------
//  Mélodies : tableaux "const" => rangés en mémoire Flash (non volatile)
//  freq = 0 => silence. Chaque mélodie dure moins de 10 s et boucle.
// ------------------------------------------------------------------
struct Note {
  uint16_t freq;     // Hz
  uint16_t dureeMs;  // ms
};

// Mélodie 1 : bip-bip classique de réveil (~1,3 s)
const Note MELODIE_1[] = {
  {2000, 150}, {0, 100}, {2000, 150}, {0, 100}, {2000, 150}, {0, 100}, {2000, 150}, {0, 450}
};
// Mélodie 2 : petit arpège montant puis descendant (~3 s)
const Note MELODIE_2[] = {
  {523, 200}, {659, 200}, {784, 200}, {1047, 400}, {0, 100},
  {784, 200}, {659, 200}, {523, 400}, {0, 100},
  {587, 200}, {698, 200}, {880, 400}, {0, 400}
};
const Note *const MELODIES[] = { MELODIE_1, MELODIE_2 };
const uint8_t TAILLES_MELODIES[] = {
  sizeof(MELODIE_1) / sizeof(Note), sizeof(MELODIE_2) / sizeof(Note)
};
const uint8_t NB_MELODIES = 2;

// ------------------------------------------------------------------
//  Boutons : lecture par scrutation (polling) + anti-rebond
//  Câblage : bouton entre la broche et GND, INPUT_PULLUP
//  => appuyé = LOW
// ------------------------------------------------------------------
enum { B_MENU, B_PLUS, B_MOINS, B_OK };

struct Bouton {
  uint8_t pin;
  bool etatStable;     // true = appuyé (état validé après anti-rebond)
  bool dernierLu;      // dernière lecture brute
  uint32_t tChangement;
  uint32_t tAppui;
  uint32_t tRepet;
};
Bouton boutons[4] = {
  { BTN_MENU, false, false, 0, 0, 0 },
  { BTN_PLUS, false, false, 0, 0, 0 },
  { BTN_MOINS, false, false, 0, 0, 0 },
  { BTN_OK, false, false, 0, 0, 0 }
};

// Prototypes
void buzzerTon(uint16_t f);
void demarrerSonnerie();
void arreterSonnerie();
void lancerSnooze();
void sauverReglages();

// Renvoie un masque des boutons qui viennent d'être appuyés (front descendant)
// + répétition automatique quand on reste appuyé sur + ou -
uint8_t lireBoutons() {
  uint8_t ev = 0;
  uint32_t now = millis();
  for (int i = 0; i < 4; i++) {
    Bouton &b = boutons[i];
    bool lu = (digitalRead(b.pin) == LOW);
    if (lu != b.dernierLu) {      // la broche bouge : on relance le chrono
      b.dernierLu = lu;
      b.tChangement = now;
    }
    // état stable depuis ANTI_REBOND_MS et différent de l'état validé
    if ((now - b.tChangement) >= ANTI_REBOND_MS && lu != b.etatStable) {
      b.etatStable = lu;
      if (lu) {                   // nouvel appui
        ev |= (1 << i);
        b.tAppui = now;
        b.tRepet = now;
      }
    }
    // appui long sur + ou - : répétition
    if (b.etatStable && (i == B_PLUS || i == B_MOINS)) {
      if (now - b.tAppui >= REPET_DEBUT_MS && now - b.tRepet >= REPET_PERIODE_MS) {
        b.tRepet = now;
        ev |= (1 << i);
      }
    }
  }
  return ev;
}

bool appui(uint8_t ev, int b) { return ev & (1 << b); }

// ------------------------------------------------------------------
//  RTC DS1302
// ------------------------------------------------------------------
uint8_t toBcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

void lireRTC() {
  uint8_t s1 = rtc.fromBcd(rtc.readReg(0) & 0x7F);
  uint8_t m = rtc.fromBcd(rtc.readReg(1) & 0x7F);
  uint8_t h = rtc.fromBcd(rtc.readReg(2) & 0x3F);  // mode 24 h
  uint8_t s2 = rtc.fromBcd(rtc.readReg(0) & 0x7F);
  if (s2 < s1) {  // passage de minute pendant la lecture : on relit
    m = rtc.fromBcd(rtc.readReg(1) & 0x7F);
    h = rtc.fromBcd(rtc.readReg(2) & 0x3F);
  }
  if (h > 23 || m > 59 || s2 > 59) return;  // lecture incohérente, on l'ignore
  if (m != heureM || h != heureH) oledSale = true;  // l'OLED affiche HH:MM
  heureH = h;
  heureM = m;
  heureS = s2;
}

void ecrireHeureRTC(uint8_t h, uint8_t m) {
  rtc.writeReg(7, 0x00);       // enlève la protection en écriture (WP)
  rtc.writeReg(0, 0x80);       // arrête l'horloge pendant l'écriture (CH = 1)
  rtc.writeReg(2, toBcd(h));   // heures, mode 24 h (bit 7 = 0)
  rtc.writeReg(1, toBcd(m));   // minutes
  rtc.writeReg(0, toBcd(0));   // secondes = 0 et CH = 0 : l'horloge repart
  lireRTC();
}

// ------------------------------------------------------------------
//  Réglages en mémoire non volatile
// ------------------------------------------------------------------
void chargerReglages() {
  prefs.begin("digiwake", true);
  reg.alH = prefs.getUChar("alH", 7);
  reg.alM = prefs.getUChar("alM", 0);
  reg.alOn = prefs.getBool("alOn", false);
  reg.fmt24 = prefs.getBool("fmt24", true);
  reg.snoozeMin = prefs.getUChar("snooze", 5);
  reg.melodie = prefs.getUChar("melodie", 0);
  prefs.end();
  if (reg.alH > 23) reg.alH = 7;
  if (reg.alM > 59) reg.alM = 0;
  if (reg.snoozeMin < 1 || reg.snoozeMin > 30) reg.snoozeMin = 5;
  if (reg.melodie >= NB_MELODIES) reg.melodie = 0;
}

void sauverReglages() {
  prefs.begin("digiwake", false);
  prefs.putUChar("alH", reg.alH);
  prefs.putUChar("alM", reg.alM);
  prefs.putBool("alOn", reg.alOn);
  prefs.putBool("fmt24", reg.fmt24);
  prefs.putUChar("snooze", reg.snoozeMin);
  prefs.putUChar("melodie", reg.melodie);
  prefs.end();
}

// ------------------------------------------------------------------
//  Buzzer (LEDC) : compatible core ESP32 2.x et 3.x
// ------------------------------------------------------------------
void buzzerInit() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(BUZZER_PIN, 2000, 8);
#else
  ledcSetup(BUZZER_CANAL, 2000, 8);
  ledcAttachPin(BUZZER_PIN, BUZZER_CANAL);
#endif
  buzzerTon(0);
}

void buzzerTon(uint16_t f) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(BUZZER_PIN, f);
#else
  ledcWriteTone(BUZZER_CANAL, f);
#endif
}

// ------------------------------------------------------------------
//  Alarme, mélodie, snooze
// ------------------------------------------------------------------
void demarrerSonnerie() {
  ecran = SONNERIE;
  snoozeActif = false;
  sonnerieDebut = millis();
  noteIndex = 0;
  noteDebut = millis();
  buzzerTon(MELODIES[reg.melodie][0].freq);
  oledSale = true;
  Serial.println("ALARME : ca sonne !");
}

void arreterSonnerie() {
  buzzerTon(0);
  ecran = ACCUEIL;
  oledSale = true;
}

void lancerSnooze() {
  arreterSonnerie();
  snoozeActif = true;
  snoozeDebut = millis();
  uint16_t fin = (heureH * 60 + heureM + reg.snoozeMin) % 1440;
  snoozeFinH = fin / 60;
  snoozeFinM = fin % 60;
  Serial.printf("Snooze %u min\n", reg.snoozeMin);
}

// Joue la note suivante quand la précédente est finie (non bloquant)
void majMelodie() {
  if (ecran != SONNERIE) return;
  uint32_t now = millis();
#if ARRET_AUTO_MS > 0
  if (now - sonnerieDebut >= (uint32_t)ARRET_AUTO_MS) {
    arreterSonnerie();
    return;
  }
#endif
  const Note *mel = MELODIES[reg.melodie];
  if (now - noteDebut >= mel[noteIndex].dureeMs) {
    noteIndex = (noteIndex + 1) % TAILLES_MELODIES[reg.melodie];  // boucle
    noteDebut = now;
    buzzerTon(mel[noteIndex].freq);
  }
}

void verifierAlarme() {
  int16_t minuteJour = heureH * 60 + heureM;
  int16_t minuteAlarme = reg.alH * 60 + reg.alM;

  if (minuteJour != minuteAlarme) derniereMinuteDeclenchee = -1;

  // Déclenchement à l'heure du réveil (une seule fois par minute)
  if (reg.alOn && ecran != SONNERIE && minuteJour == minuteAlarme
      && derniereMinuteDeclenchee != minuteJour) {
    derniereMinuteDeclenchee = minuteJour;
    demarrerSonnerie();
  }
  // Fin du snooze : ça resonne
  if (snoozeActif && millis() - snoozeDebut >= (uint32_t)reg.snoozeMin * 60000UL) {
    demarrerSonnerie();
  }
}

// Capteur ultrason : main devant => snooze. Mesure toutes les 100 ms
// seulement pendant la sonnerie (pulseIn limité à 6 ms ≈ 1 m).
void verifierUltrason() {
#if UTILISER_ULTRASON
  if (ecran != SONNERIE) return;
  if (millis() - dernierUS < 100) return;
  dernierUS = millis();
  digitalWrite(US_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(US_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(US_TRIG, LOW);
  uint32_t duree = pulseIn(US_ECHO, HIGH, 6000);
  if (duree > 0) {
    float distanceCm = duree / 58.0;
    if (distanceCm < SEUIL_SNOOZE_CM) {
      Serial.printf("Main detectee a %.1f cm -> snooze\n", distanceCm);
      lancerSnooze();
    }
  }
#endif
}

// ------------------------------------------------------------------
//  Traitement des boutons selon l'écran courant (machine à états)
// ------------------------------------------------------------------
void ouvrirItem() {
  switch (itemSel) {
    case ITEM_HEURE:
      editH = heureH; editM = heureM; editChamp = 0;
      ecran = EDIT_HEURE;
      break;
    case ITEM_ALARME:
      editH = reg.alH; editM = reg.alM; editChamp = 0;
      ecran = EDIT_ALARME;
      break;
    case ITEM_ONOFF:
      reg.alOn = !reg.alOn;
      if (!reg.alOn) snoozeActif = false;
      sauverReglages();
      break;
    case ITEM_FORMAT:
      editFmt24 = reg.fmt24;
      ecran = EDIT_FORMAT;
      break;
    case ITEM_SNOOZE:
      editVal = reg.snoozeMin;
      ecran = EDIT_SNOOZE;
      break;
    case ITEM_MELODIE:
      reg.melodie = (reg.melodie + 1) % NB_MELODIES;
      sauverReglages();
      break;
    case ITEM_RETOUR:
      ecran = ACCUEIL;
      break;
  }
}

void traiterBoutons(uint8_t ev) {
  switch (ecran) {
    case ACCUEIL:
      if (appui(ev, B_MENU)) {
        ecran = MENU_LISTE;
        itemSel = 0;
      } else if (appui(ev, B_OK)) {
        if (snoozeActif) {
          snoozeActif = false;           // OK annule le snooze en cours
        } else {
          reg.alOn = !reg.alOn;          // raccourci : OK = réveil ON/OFF
          sauverReglages();
        }
      }
      break;

    case MENU_LISTE:
      if (appui(ev, B_MENU)) ecran = ACCUEIL;
      else if (appui(ev, B_PLUS)) itemSel = (itemSel + NB_ITEMS - 1) % NB_ITEMS;  // monter
      else if (appui(ev, B_MOINS)) itemSel = (itemSel + 1) % NB_ITEMS;            // descendre
      else if (appui(ev, B_OK)) ouvrirItem();
      break;

    case EDIT_HEURE:
    case EDIT_ALARME:
      if (appui(ev, B_MENU)) {
        ecran = MENU_LISTE;  // annuler
      } else if (appui(ev, B_PLUS) || appui(ev, B_MOINS)) {
        int d = appui(ev, B_PLUS) ? 1 : -1;
        if (editChamp == 0) editH = (editH + 24 + d) % 24;
        else editM = (editM + 60 + d) % 60;
      } else if (appui(ev, B_OK)) {
        if (editChamp == 0) {
          editChamp = 1;     // heures -> minutes
        } else {
          if (ecran == EDIT_HEURE) {
            ecrireHeureRTC(editH, editM);
          } else {
            reg.alH = editH;
            reg.alM = editM;
            reg.alOn = true;   // régler le réveil l'active
            snoozeActif = false;
            derniereMinuteDeclenchee = -1;
            sauverReglages();
          }
          ecran = MENU_LISTE;
        }
      }
      break;

    case EDIT_SNOOZE:
      if (appui(ev, B_MENU)) ecran = MENU_LISTE;
      else if (appui(ev, B_PLUS)) editVal = (editVal >= 30) ? 1 : editVal + 1;
      else if (appui(ev, B_MOINS)) editVal = (editVal <= 1) ? 30 : editVal - 1;
      else if (appui(ev, B_OK)) {
        reg.snoozeMin = editVal;
        sauverReglages();
        ecran = MENU_LISTE;
      }
      break;

    case EDIT_FORMAT:
      if (appui(ev, B_MENU)) ecran = MENU_LISTE;
      else if (appui(ev, B_PLUS) || appui(ev, B_MOINS)) editFmt24 = !editFmt24;
      else if (appui(ev, B_OK)) {
        reg.fmt24 = editFmt24;
        sauverReglages();
        ecran = MENU_LISTE;
      }
      break;

    case SONNERIE:
      if (appui(ev, B_OK) || appui(ev, B_MENU)) {
        arreterSonnerie();               // arrêt immédiat
        snoozeActif = false;
      } else if (appui(ev, B_PLUS) || appui(ev, B_MOINS)) {
        lancerSnooze();
      }
      break;
  }
}

void verifierTimeoutMenu() {
  if (ecran == ACCUEIL || ecran == SONNERIE) return;
  if (millis() - dernierAppui >= TIMEOUT_MENU_MS) {
    ecran = ACCUEIL;   // les modifications non validées sont abandonnées
    oledSale = true;
  }
}

// ------------------------------------------------------------------
//  Matrice LED
// ------------------------------------------------------------------
void effacerBufferMatrice() {
  // efface sans rafraîchir (évite un écran noir entre deux images)
  for (int y = 0; y < 8; y++)
    for (int x = 0; x < 32; x++)
      display.setPixel(x, y, false);
}

void effacerZoneMatrice(int x0, int x1) {
  for (int y = 0; y < 8; y++)
    for (int x = x0; x <= x1; x++)
      display.setPixel(x, y, false);
}

void majMatrice() {
  if (heureS != lastSec) {   // nouvelle seconde : points allumés 500 ms
    lastSec = heureS;
    tickMs = millis();
  }
  bool points = (millis() - tickMs) < 500;
  bool enEdition = (ecran == EDIT_HEURE);
  bool clign = (millis() / 250) % 2;

  // Clé = tout ce qui est affiché. On ne redessine que si elle change.
  uint32_t cle;
  if (enEdition)
    cle = 0x80000000UL | ((uint32_t)editH << 16) | ((uint32_t)editM << 8)
          | (editChamp << 3) | (clign << 2) | (reg.alOn << 1) | reg.fmt24;
  else
    cle = ((uint32_t)heureH << 24) | ((uint32_t)heureM << 16) | ((uint32_t)heureS << 8)
          | (points << 3) | (reg.alOn << 1) | reg.fmt24;
  if (cle == derniereCleMatrice) return;
  derniereCleMatrice = cle;

  effacerBufferMatrice();
  if (enEdition) {
    // l'heure réglée s'affiche sur la matrice, le champ modifié clignote
    display.drawTime(editH, editM, 0, reg.fmt24);
    display.drawCustom(11, 2, display.timeDotsBitmap, 1, 4);
    if (clign) {
      if (editChamp == 0) effacerZoneMatrice(1, 9);
      else effacerZoneMatrice(13, 21);
    }
  } else {
    display.drawTime(heureH, heureM, heureS, reg.fmt24);
    if (points) display.drawCustom(11, 2, display.timeDotsBitmap, 1, 4);
  }
  if (reg.alOn) display.setPixel(0, 0, true);  // point dans le coin = réveil activé
  display.refresh();
}

// ------------------------------------------------------------------
//  Écran OLED
// ------------------------------------------------------------------
// "HH:MM" en 24 h, ou " h:MM" en 12 h (AM/PM affiché à part)
void texteHeure(char *buf, size_t n, uint8_t h, uint8_t m) {
  if (reg.fmt24) {
    snprintf(buf, n, "%02u:%02u", h, m);
  } else {
    uint8_t h12 = h % 12;
    if (h12 == 0) h12 = 12;
    snprintf(buf, n, "%2u:%02u", h12, m);
  }
}

const char *texteAmPm(uint8_t h) { return h < 12 ? "AM" : "PM"; }

void texteHeureCourt(char *buf, size_t n, uint8_t h, uint8_t m) {
  texteHeure(buf, n, h, m);
  if (!reg.fmt24) {
    size_t l = strlen(buf);
    snprintf(buf + l, n - l, "%s", texteAmPm(h));
  }
}

void dessinerAccueil() {
  char buf[16];
  oled.setTextSize(1);
  oled.setCursor(0, 1);
  oled.print("DIGIWAKE");

  // État du réveil toujours visible en haut à droite
  if (reg.alOn) {
    oled.fillRoundRect(78, 0, 50, 11, 2, SSD1306_WHITE);
    oled.setTextColor(SSD1306_BLACK);
    oled.setCursor(83, 2);
    oled.print("ALM ON");
    oled.setTextColor(SSD1306_WHITE);
  } else {
    oled.drawRoundRect(78, 0, 50, 11, 2, SSD1306_WHITE);
    oled.setCursor(83, 2);
    oled.print("ALM OFF");
  }

  // Heure en grand
  texteHeure(buf, sizeof(buf), heureH, heureM);
  oled.setTextSize(3);
  oled.setCursor(4, 16);
  oled.print(buf);
  if (!reg.fmt24) {
    oled.setTextSize(1);
    oled.setCursor(100, 18);
    oled.print(texteAmPm(heureH));
  }

  // Heure du réveil
  oled.setTextSize(1);
  oled.setCursor(0, 45);
  texteHeureCourt(buf, sizeof(buf), reg.alH, reg.alM);
  oled.print("Reveil ");
  oled.print(buf);
  oled.print(reg.alOn ? " (ON)" : " (OFF)");

  // Ligne d'aide ou état du snooze
  oled.setCursor(0, 56);
  if (snoozeActif) {
    texteHeureCourt(buf, sizeof(buf), snoozeFinH, snoozeFinM);
    oled.print("Snooze -> ");
    oled.print(buf);
  } else {
    oled.print("MENU:menu OK:on/off");
  }
}

void valeurItem(int i, char *buf, size_t n) {
  buf[0] = 0;
  switch (i) {
    case ITEM_ALARME: texteHeureCourt(buf, n, reg.alH, reg.alM); break;
    case ITEM_ONOFF: snprintf(buf, n, "%s", reg.alOn ? "ON" : "OFF"); break;
    case ITEM_FORMAT: snprintf(buf, n, "%s", reg.fmt24 ? "24h" : "12h"); break;
    case ITEM_SNOOZE: snprintf(buf, n, "%u min", reg.snoozeMin); break;
    case ITEM_MELODIE: snprintf(buf, n, "%u", reg.melodie + 1); break;
  }
}

void dessinerMenu() {
  char buf[16];
  // Bandeau titre
  oled.fillRect(0, 0, 128, 11, SSD1306_WHITE);
  oled.setTextColor(SSD1306_BLACK);
  oled.setTextSize(1);
  oled.setCursor(2, 2);
  oled.print("MENU");
  oled.setCursor(56, 2);
  oled.print(reg.alOn ? "reveil ON" : "reveil OFF");
  oled.setTextColor(SSD1306_WHITE);

  // 5 lignes visibles, la liste défile
  const int VISIBLES = 5;
  int debut = itemSel - 2;
  if (debut < 0) debut = 0;
  if (debut > NB_ITEMS - VISIBLES) debut = NB_ITEMS - VISIBLES;

  for (int k = 0; k < VISIBLES; k++) {
    int i = debut + k;
    int y = 13 + k * 10;
    bool sel = (i == itemSel);
    if (sel) {
      oled.fillRect(0, y - 1, 128, 10, SSD1306_WHITE);
      oled.setTextColor(SSD1306_BLACK);
    }
    oled.setCursor(2, y);
    oled.print(NOMS_ITEMS[i]);
    valeurItem(i, buf, sizeof(buf));
    oled.setCursor(126 - 6 * strlen(buf), y);
    oled.print(buf);
    oled.setTextColor(SSD1306_WHITE);
  }
}

void dessinerEditionHeure() {
  char buf[16];
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.print(ecran == EDIT_HEURE ? "REGLER L'HEURE" : "REGLER LE REVEIL");

  texteHeure(buf, sizeof(buf), editH, editM);
  oled.setTextSize(3);
  oled.setCursor(4, 14);
  oled.print(buf);
  if (!reg.fmt24) {
    oled.setTextSize(1);
    oled.setCursor(100, 16);
    oled.print(texteAmPm(editH));
  }
  // Soulignement du champ modifié
  if (editChamp == 0) oled.fillRect(4, 39, 34, 3, SSD1306_WHITE);
  else oled.fillRect(58, 39, 34, 3, SSD1306_WHITE);

  oled.setTextSize(1);
  oled.setCursor(0, 46);
  oled.print(editChamp == 0 ? "+/- : heures" : "+/- : minutes");
  oled.setCursor(0, 56);
  oled.print(editChamp == 0 ? "OK:suivant MENU:annul" : "OK:valider MENU:annul");
}

void dessinerEditionSnooze() {
  char buf[16];
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.print("DUREE DU SNOOZE");
  snprintf(buf, sizeof(buf), "%2u min", editVal);
  oled.setTextSize(3);
  oled.setCursor(4, 14);
  oled.print(buf);
  oled.setTextSize(1);
  oled.setCursor(0, 46);
  oled.print("+/- : 1 a 30 min");
  oled.setCursor(0, 56);
  oled.print("OK:valider MENU:annul");
}

void dessinerEditionFormat() {
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.print("FORMAT DE L'HEURE");
  oled.setTextSize(3);
  oled.setCursor(28, 16);
  oled.print(editFmt24 ? "24h" : "12h");
  oled.setTextSize(1);
  oled.setCursor(0, 46);
  oled.print("+/- : changer format");
  oled.setCursor(0, 56);
  oled.print("OK:valider MENU:annul");
}

void dessinerSonnerie() {
  char buf[16];
  oled.fillRect(0, 0, 128, 64, SSD1306_WHITE);
  oled.setTextColor(SSD1306_BLACK);
  oled.setTextSize(2);
  oled.setCursor(16, 4);
  oled.print("REVEIL !");
  texteHeureCourt(buf, sizeof(buf), heureH, heureM);
  oled.setCursor((128 - 12 * strlen(buf)) / 2, 24);
  oled.print(buf);
  oled.setTextSize(1);
  oled.setCursor(2, 45);
  oled.print("OK/MENU : arreter");
  oled.setCursor(2, 55);
  oled.print("+/- ou main: snooze");
  oled.setTextColor(SSD1306_WHITE);
}

void majOled() {
  if (!oledOk || !oledSale) return;
  if (millis() < finSplash) return;
  oledSale = false;
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  switch (ecran) {
    case ACCUEIL: dessinerAccueil(); break;
    case MENU_LISTE: dessinerMenu(); break;
    case EDIT_HEURE:
    case EDIT_ALARME: dessinerEditionHeure(); break;
    case EDIT_SNOOZE: dessinerEditionSnooze(); break;
    case EDIT_FORMAT: dessinerEditionFormat(); break;
    case SONNERIE: dessinerSonnerie(); break;
  }
  oled.display();
}

// ------------------------------------------------------------------
//  setup / loop
// ------------------------------------------------------------------
void setup() {
  Serial.begin(115200);

  display.begin();

  pinMode(RTC_CLK, OUTPUT);
  pinMode(RTC_RST, OUTPUT);
  digitalWrite(RTC_CLK, LOW);
  digitalWrite(RTC_RST, LOW);

  // Les 4 boutons, chacun sur SA broche (bouton -> GND)
  pinMode(BTN_MENU, INPUT_PULLUP);
  pinMode(BTN_PLUS, INPUT_PULLUP);
  pinMode(BTN_MOINS, INPUT_PULLUP);
  pinMode(BTN_OK, INPUT_PULLUP);

  pinMode(US_TRIG, OUTPUT);
  digitalWrite(US_TRIG, LOW);
  pinMode(US_ECHO, INPUT);

  buzzerInit();
  chargerReglages();

  // Si l'horloge du DS1302 est arrêtée (bit CH = 1, ex. pile retirée), on la relance
  uint8_t s0 = rtc.readReg(0);
  if (s0 & 0x80) {
    rtc.writeReg(7, 0x00);
    rtc.writeReg(0, s0 & 0x7F);
  }
  lireRTC();

  // OLED en I2C sur SDA IO8 / SCL IO9
  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setClock(100000);
  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false);
  if (!oledOk) {
    // pas de for(;;) : le réveil continue de marcher même sans OLED
    Serial.println(F("OLED SSD1306 introuvable (verifier cablage / adresse 0x3C)"));
  } else {
    oled.setTextWrap(false);
    oled.clearDisplay();
    oled.setTextSize(2);
    oled.setTextColor(SSD1306_WHITE);
    oled.setCursor(16, 24);
    oled.print("DIGIWAKE");
    oled.display();
    finSplash = millis() + 1500;  // écran d'accueil 1,5 s, sans delay()
  }
  oledSale = true;
  Serial.println("Digiwake pret");
}

void loop() {
  uint32_t now = millis();

  // 1. Lire l'heure dans le RTC toutes les 20 ms
  if (now - dernierRTC >= 20) {
    dernierRTC = now;
    lireRTC();
  }

  // 2. Boutons
  uint8_t ev = lireBoutons();
  if (ev) {
    dernierAppui = now;
    traiterBoutons(ev);
    oledSale = true;
  }

  // 3. Alarme, mélodie, snooze
  verifierAlarme();
  majMelodie();
  verifierUltrason();

  // 4. Sortie automatique du menu
  verifierTimeoutMenu();

  // 5. Affichages
  majMatrice();
  majOled();
}