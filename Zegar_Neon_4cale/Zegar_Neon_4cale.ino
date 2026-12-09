/*
  Zegar_Neon_4cale - "fajny" zegar na ESP32 D1 mini + ekran 4,0" ST7796 (LAFVIN)

  Trzy tarcze - dotknij ekranu, zeby zmienic:
    1. PIERSCIENIE - kolorowe pierscienie godzin / minut / sekund (jak w smartwatchu)
    2. OBRAZ       - tarcza z obrazka (data/tarcza.jpg), wskazowki rysuje program
                     (bez obrazka: swiecaca tarcza NEON)
    3. LAMPY       - wielkie swiecace cyfry jak w starych zegarach lampowych (VFD)
    4. POGODA      - caly ekran z obrazka (data/pogoda.jpg 480x320), zegar wskazowkowy,
                     temperatura, wilgotnosc, cisnienie i UV z wlasnej stacji na balkonie
                     (http://IP/data), ikonka pogody z internetu (Open-Meteo, Zell),
                     podswietlona ikonka aktualnej pogody na dole

  Obrazek tarczy:
   - JPG 320x320, BEZ wskazowek, zwykly (nie "progresywny")
   - wgranie: folder data + "ESP32 Sketch Data Upload" (SPIFFS albo LittleFS - oba dzialaja)
     albo prosciej: na stronie zegara "Wgraj tarcze"
   - przy pierwszym starcie zegar sam przerabia JPG na plik tarcza.raw (chwile trwa)

  Przytrzymaj palec ok. 3 s  -> informacja: adres IP, siec WiFi.

  Czas z internetu (NTP), automatyczna zmiana czasu lato/zima.
  Noca ekran sam sie przyciemnia (godziny i jasnosc na stronie).

  WiFi jak w Krokomierzu - przez strone:
   - 2 sieci (dom + hotspot w telefonie), zapisane w pamieci ESP
   - bez WiFi: siec "Zegar-4cale", strona http://192.168.4.1
     (tam tez przycisk "Ustaw czas z telefonu", gdy nie ma internetu)

  Piny (tak samo jak w D1mini_TFT4_Test):
   Ekran:  SCK 18, MOSI 23, CS 5, DC 16, RST 17, podswietlenie 22
   Dotyk:  T_CLK 18, T_DIN 23, T_DO 19, T_CS 21, T_IRQ 36
   (karta SD nie jest potrzebna)

  Kalibracja dotyku jest brana z programu testowego (ta sama pamiec).

  Biblioteka: LovyanGFX
  Plytka w Arduino IDE: "ESP32 Dev Module"

  autor Adam Bryks 2026
*/

#define LGFX_USE_V1
#include <LittleFS.h>
#include <SPIFFS.h>
#include <LovyanGFX.hpp>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <time.h>
#include <sys/time.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#define SPI_EKRAN 10000000   // 10 MHz - dluzsze kabelki, wyzej obraz sie psul
#define OBROT 1              // poziomo 480x320
#define NAZWA_AP "Zegar-4cale"
#define STREFA_CZASU "CET-1CEST,M3.5.0,M10.5.0/3"   // Niemcy, lato/zima automatycznie

// ---------------------------------------------------------------
class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7796  _panel;
  lgfx::Bus_SPI       _bus;
  lgfx::Light_PWM     _light;
  lgfx::Touch_XPT2046 _touch;
public:
  LGFX() {
    { auto cfg = _bus.config();
      cfg.spi_host    = VSPI_HOST;
      cfg.spi_mode    = 0;
      cfg.freq_write  = SPI_EKRAN;
      cfg.freq_read   = 16000000;
      cfg.spi_3wire   = false;
      cfg.use_lock    = true;
      cfg.dma_channel = 1;
      cfg.pin_sclk = 18; cfg.pin_mosi = 23; cfg.pin_miso = 19; cfg.pin_dc = 16;
      _bus.config(cfg); _panel.setBus(&_bus); }
    { auto cfg = _panel.config();
      cfg.pin_cs = 5; cfg.pin_rst = 17; cfg.pin_busy = -1;
      cfg.panel_width = 320; cfg.panel_height = 480;
      cfg.offset_x = 0; cfg.offset_y = 0;
      cfg.offset_rotation = 2;
      cfg.readable = false;
      cfg.invert = false;
      cfg.rgb_order = false;
      cfg.dlen_16bit = false;
      cfg.bus_shared = true;
      _panel.config(cfg); }
    { auto cfg = _light.config();
      cfg.pin_bl = 22; cfg.invert = false; cfg.freq = 44100; cfg.pwm_channel = 7;
      _light.config(cfg); _panel.setLight(&_light); }
    { auto cfg = _touch.config();
      cfg.x_min = 0; cfg.x_max = 319; cfg.y_min = 0; cfg.y_max = 479;
      cfg.pin_int = 36;
      cfg.bus_shared = true;
      cfg.offset_rotation = 0;
      cfg.spi_host = VSPI_HOST;
      cfg.freq = 1000000;
      cfg.pin_sclk = 18; cfg.pin_mosi = 23; cfg.pin_miso = 19; cfg.pin_cs = 21;
      _touch.config(cfg); _panel.setTouch(&_touch); }
    setPanel(&_panel);
  }
};

LGFX tft;
LGFX_Sprite sprCentrum(&tft);   // tarcza 1 - srodek z godzina
LGFX_Sprite sprTarcza(&tft);    // tarcza 2 - zegar analogowy
LGFX_Sprite sprCyfra(&tft);     // tarcza 3 - jedna cyfra lampowa
LGFX_Sprite sprPasek(&tft);     // tarcza 2 - pasek obrazka tarczy (320x40), tarcza 4 - pasek 480x40
LGFX_Sprite sprDial(&tft);      // tarcza 4 - pasek srodka z zegarem (232x40)
WebServer server(80);
Preferences prefs;

// ---------------- ustawienia (zapisane w pamieci) ----------------
String ssid1, pass1, ssid2, pass2;
int tarcza   = 0;     // 0 pierscienie, 1 neon, 2 lampy
int motyw    = 0;     // kolor: 0 turkus, 1 zielony, 2 bursztyn, 3 rozowy, 4 czerwony
int jasDzien = 200;
int jasNoc   = 25;
int nocOd    = 22;
int nocDo    = 6;
String balkonIP = "192.168.178.87";   // stacja pogody na balkonie

String stanWifi = "";
bool trybAP = false;

const char* DNI[]    = { "niedziela", "poniedzialek", "wtorek", "sroda", "czwartek", "piatek", "sobota" };
const char* MIESIAC[] = { "stycznia", "lutego", "marca", "kwietnia", "maja", "czerwca", "lipca",
                          "sierpnia", "wrzesnia", "pazdziernika", "listopada", "grudnia" };
const char* NAZWY_TARCZ[] = { "Pierscienie", "Obraz", "Lampy", "Pogoda" };
const char* NAZWY_MOTYWOW[] = { "Turkus", "Zielony", "Bursztyn", "Rozowy", "Czerwony" };

// kolory motywu: jasny, poswiata, zgaszony
uint16_t kJasny, kPoswiata, kZgaszony;

const uint16_t CZARNY = 0x0000;

// ---------------------------------------------------------------
uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return tft.color565(r, g, b); }

// kolor z teczy (h w stopniach 0..360)
uint16_t tecza(float h) {
  while (h < 0) h += 360;
  while (h >= 360) h -= 360;
  float c = 1.0, x = c * (1 - fabs(fmod(h / 60.0, 2) - 1));
  float r = 0, g = 0, b = 0;
  if (h < 60)       { r = c; g = x; }
  else if (h < 120) { r = x; g = c; }
  else if (h < 180) { g = c; b = x; }
  else if (h < 240) { g = x; b = c; }
  else if (h < 300) { r = x; b = c; }
  else              { r = c; b = x; }
  return rgb(r * 255, g * 255, b * 255);
}

void ustawMotyw() {
  switch (motyw) {
    case 1:  kJasny = rgb(120, 255, 140); kPoswiata = rgb(20, 110, 40);  kZgaszony = rgb(8, 28, 12);  break;
    case 2:  kJasny = rgb(255, 190, 60);  kPoswiata = rgb(130, 70, 0);   kZgaszony = rgb(30, 18, 4);  break;
    case 3:  kJasny = rgb(255, 120, 220); kPoswiata = rgb(120, 20, 90);  kZgaszony = rgb(30, 8, 24);  break;
    case 4:  kJasny = rgb(255, 80, 60);   kPoswiata = rgb(120, 10, 0);   kZgaszony = rgb(32, 6, 4);   break;
    default: kJasny = rgb(90, 240, 255);  kPoswiata = rgb(0, 90, 120);   kZgaszony = rgb(6, 26, 32);  break;
  }
}

void wczytajUstawienia() {
  prefs.begin("zegar", true);
  ssid1 = prefs.getString("ssid1", "");  pass1 = prefs.getString("pass1", "");
  ssid2 = prefs.getString("ssid2", "");  pass2 = prefs.getString("pass2", "");
  tarcza   = prefs.getInt("tarcza", 0);
  motyw    = prefs.getInt("motyw", 0);
  jasDzien = prefs.getInt("jasD", 200);
  jasNoc   = prefs.getInt("jasN", 25);
  nocOd    = prefs.getInt("nocOd", 22);
  nocDo    = prefs.getInt("nocDo", 6);
  balkonIP = prefs.getString("balkonIP", "192.168.178.87");
  prefs.end();
  if (tarcza < 0 || tarcza > 3) tarcza = 0;
  if (motyw < 0 || motyw > 4) motyw = 0;
}

void zapiszUstawienia() {
  prefs.begin("zegar", false);
  prefs.putInt("tarcza", tarcza);
  prefs.putInt("motyw", motyw);
  prefs.putInt("jasD", jasDzien);
  prefs.putInt("jasN", jasNoc);
  prefs.putInt("nocOd", nocOd);
  prefs.putInt("nocDo", nocDo);
  prefs.putString("balkonIP", balkonIP);
  prefs.end();
}

// ---------------------------------------------------------------
bool czasOk() { return time(nullptr) > 1700000000; }   // czas po 2023 = ustawiony

String dataTekst(const struct tm &t) {
  return String(DNI[t.tm_wday]) + ", " + String(t.tm_mday) + " " + MIESIAC[t.tm_mon] + " " + String(t.tm_year + 1900);
}

String dwieCyfry(int v) { return (v < 10 ? "0" : "") + String(v); }

// =================================================================
//  TARCZA 1 - PIERSCIENIE
// =================================================================
#define PX 240
#define PY 160
int pokS = -1, pokM = -1, pokH = -1;
int dzienNarysowany = -1;

// pierscien: 0 sekundy, 1 minuty, 2 godziny
void segment(int pierscien, int i, uint16_t kolor) {
  int rz, rw, ile;
  if (pierscien == 0)      { rz = 156; rw = 144; ile = 60; }
  else if (pierscien == 1) { rz = 138; rw = 124; ile = 60; }
  else                     { rz = 118; rw = 102; ile = 12; }
  float krok = 360.0 / ile;
  float przerwa = (ile == 12) ? 4.0 : 1.6;
  float a0 = 270 + i * krok + przerwa / 2;
  if (a0 >= 360) a0 -= 360;
  float a1 = a0 + krok - przerwa;
  tft.fillArc(PX, PY, rw, rz, a0, a1, kolor);
}

uint16_t kolorSegmentu(int pierscien, int i) {
  if (pierscien == 0) return tecza(180 + 120.0 * i / 59);   // turkus -> fiolet
  if (pierscien == 1) return tecza(90 + 90.0 * i / 59);     // zielony -> turkus
  return tecza(40 - 75.0 * i / 11);                         // pomaranczowy -> rozowy
}

void rysujPierscien(int pierscien, int nowe, int &stare) {
  int ile = (pierscien == 2) ? 12 : 60;
  uint16_t zgaszony = rgb(28, 28, 44);
  if (stare < 0 || nowe < stare) {
    for (int i = 0; i < ile; i++) segment(pierscien, i, i < nowe ? kolorSegmentu(pierscien, i) : zgaszony);
  } else {
    for (int i = stare; i < nowe; i++) segment(pierscien, i, kolorSegmentu(pierscien, i));
  }
  if (pierscien == 0) {   // biala "glowka" na najnowszej sekundzie
    if (stare > 0 && stare <= nowe && stare - 1 != nowe - 1) segment(0, stare - 1, kolorSegmentu(0, stare - 1));
    if (nowe > 0) segment(0, nowe - 1, rgb(255, 255, 255));
  }
  stare = nowe;
}

void rogiPierscieni(const struct tm &t) {
  tft.fillRect(0, 0, 150, 50, CZARNY);
  tft.setTextDatum(textdatum_t::top_left);
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.setTextColor(rgb(255, 170, 60), CZARNY);
  tft.drawString(DNI[t.tm_wday], 8, 6);
  tft.setFont(&fonts::FreeSans9pt7b);
  tft.setTextColor(rgb(200, 200, 220), CZARNY);
  tft.drawString((String(t.tm_mday) + " " + MIESIAC[t.tm_mon]).c_str(), 8, 32);
  tft.fillRect(400, 0, 80, 30, CZARNY);
  tft.setTextDatum(textdatum_t::top_right);
  tft.setTextColor(rgb(120, 120, 150), CZARNY);
  tft.drawString(String(t.tm_year + 1900).c_str(), 472, 8);
  tft.setTextDatum(textdatum_t::bottom_left);
  tft.setFont(&fonts::Font0);
  tft.setTextColor(rgb(80, 80, 100), CZARNY);
  tft.drawString("autor Adam Bryks 2026", 6, 314);
  dzienNarysowany = t.tm_yday;
}

void tarczaPierscienie(const struct tm &t, bool calosc) {
  if (calosc) {
    tft.fillScreen(CZARNY);
    pokS = pokM = pokH = -1;
    rogiPierscieni(t);
  }
  if (t.tm_yday != dzienNarysowany) rogiPierscieni(t);
  int h12 = t.tm_hour % 12; if (h12 == 0) h12 = 12;
  rysujPierscien(2, h12, pokH);
  rysujPierscien(1, t.tm_min, pokM);
  rysujPierscien(0, t.tm_sec, pokS);

  // srodek
  if (sprCentrum.getBuffer()) {
    sprCentrum.fillScreen(CZARNY);
    sprCentrum.setTextDatum(textdatum_t::middle_center);
    sprCentrum.setFont(&fonts::Font7);
    sprCentrum.setTextColor(rgb(235, 245, 255));
    sprCentrum.drawString((dwieCyfry(t.tm_hour) + ":" + dwieCyfry(t.tm_min)).c_str(), 80, 44);
    sprCentrum.setFont(&fonts::Orbitron_Light_24);
    sprCentrum.setTextColor(tecza(180 + 2 * t.tm_sec));
    sprCentrum.drawString(dwieCyfry(t.tm_sec).c_str(), 80, 98);
    sprCentrum.pushSprite(PX - 80, PY - 60);
  }
}

// =================================================================
//  TARCZA 2 - NEON (analogowa)
// =================================================================
int rozmTarczy = 0;
int panelX = 395;   // srodek prawego panelu z godzina i data

void grubaLinia(LGFX_Sprite &s, float x0, float y0, float x1, float y1, float w, uint16_t kolor) {
  float dx = x1 - x0, dy = y1 - y0;
  float d = sqrt(dx * dx + dy * dy);
  if (d < 0.5) return;
  float nx = -dy / d * w / 2, ny = dx / d * w / 2;
  s.fillTriangle(x0 + nx, y0 + ny, x0 - nx, y0 - ny, x1 + nx, y1 + ny, kolor);
  s.fillTriangle(x0 - nx, y0 - ny, x1 - nx, y1 - ny, x1 + nx, y1 + ny, kolor);
  s.fillCircle(x0, y0, w / 2, kolor);
  s.fillCircle(x1, y1, w / 2, kolor);
}

void wskazowkaXY(LGFX_Sprite &s, float cx, float cy, float kat, float dl, float ogon, float w,
                 uint16_t poswiata, uint16_t kolor) {
  float r = kat * PI / 180.0;
  float sx = sin(r), sy = -cos(r);
  float x0 = cx - sx * ogon, y0 = cy - sy * ogon;
  float x1 = cx + sx * dl,   y1 = cy + sy * dl;
  grubaLinia(s, x0, y0, x1, y1, w + 6, poswiata);
  grubaLinia(s, x0, y0, x1, y1, w, kolor);
}

void wskazowka(LGFX_Sprite &s, float c, float kat, float dl, float ogon, float w,
               uint16_t poswiata, uint16_t kolor) {
  wskazowkaXY(s, c, c, kat, dl, ogon, w, poswiata, kolor);
}

void panelNeon(const struct tm &t, bool calosc) {
  int x = panelX;
  tft.setTextDatum(textdatum_t::middle_center);
  if (calosc || t.tm_sec == 0) {
    tft.setFont(&fonts::Orbitron_Light_32);
    tft.setTextColor(kJasny, CZARNY);
    tft.setTextPadding(150);
    tft.drawString((dwieCyfry(t.tm_hour) + ":" + dwieCyfry(t.tm_min)).c_str(), x, 90);
    tft.setFont(&fonts::FreeSansBold12pt7b);
    tft.setTextColor(rgb(255, 255, 255), CZARNY);
    tft.drawString(DNI[t.tm_wday], x, 160);
    tft.setFont(&fonts::FreeSans9pt7b);
    tft.setTextColor(rgb(180, 180, 200), CZARNY);
    tft.drawString((String(t.tm_mday) + " " + MIESIAC[t.tm_mon]).c_str(), x, 190);
    tft.drawString(String(t.tm_year + 1900).c_str(), x, 212);
  }
  tft.setFont(&fonts::Orbitron_Light_24);
  tft.setTextColor(rgb(255, 80, 160), CZARNY);
  tft.setTextPadding(60);
  tft.drawString(dwieCyfry(t.tm_sec).c_str(), x, 125);
  tft.setTextPadding(0);
}

void tarczaNeon(const struct tm &t, bool calosc) {
  panelX = 395;
  if (calosc) {
    tft.fillScreen(CZARNY);
    tft.setTextDatum(textdatum_t::bottom_right);
    tft.setFont(&fonts::Font0);
    tft.setTextColor(rgb(80, 80, 100), CZARNY);
    tft.drawString("autor Adam Bryks 2026", 474, 314);
  }
  panelNeon(t, calosc);
  if (!sprTarcza.getBuffer()) return;

  LGFX_Sprite &s = sprTarcza;
  float c = rozmTarczy / 2.0;
  float R = c - 8;
  s.fillScreen(CZARNY);

  // swiecacy pierscien
  s.drawCircle(c, c, R + 3, kZgaszony);
  s.drawCircle(c, c, R + 2, kPoswiata);
  s.drawCircle(c, c, R + 1, kJasny);
  s.drawCircle(c, c, R,     kJasny);
  s.drawCircle(c, c, R - 1, kPoswiata);
  s.drawCircle(c, c, R - 2, kZgaszony);

  // podzialka
  uint16_t rozowy = rgb(255, 60, 170), rozPos = rgb(90, 10, 60);
  for (int i = 0; i < 60; i++) {
    float r = i * 6 * PI / 180.0;
    float sx = sin(r), sy = -cos(r);
    if (i % 5 == 0) {
      grubaLinia(s, c + sx * (R - 24), c + sy * (R - 24), c + sx * (R - 10), c + sy * (R - 10), 8, rozPos);
      grubaLinia(s, c + sx * (R - 24), c + sy * (R - 24), c + sx * (R - 10), c + sy * (R - 10), 4, rozowy);
    } else {
      s.fillCircle(c + sx * (R - 12), c + sy * (R - 12), 1, rgb(110, 110, 140));
    }
  }
  // cyfry 12 3 6 9
  s.setFont(&fonts::Orbitron_Light_24);
  s.setTextDatum(textdatum_t::middle_center);
  s.setTextColor(rgb(220, 220, 240));
  float rc = R - 44;
  s.drawString("12", (int)c, (int)(c - rc));
  s.drawString("3",  (int)(c + rc), (int)c);
  s.drawString("6",  (int)c, (int)(c + rc));
  s.drawString("9",  (int)(c - rc), (int)c);

  // wskazowki
  float katH = (t.tm_hour % 12 + t.tm_min / 60.0) * 30;
  float katM = (t.tm_min + t.tm_sec / 60.0) * 6;
  float katS = t.tm_sec * 6;
  wskazowka(s, c, katH, R * 0.52, 12, 8, rgb(110, 50, 0), rgb(255, 160, 40));
  wskazowka(s, c, katM, R * 0.78, 14, 5, kPoswiata, kJasny);
  wskazowka(s, c, katS, R * 0.90, 24, 2, rgb(100, 0, 40), rgb(255, 50, 120));
  s.fillCircle(c, c, 8, rgb(255, 50, 120));
  s.fillCircle(c, c, 4, rgb(255, 255, 255));

  s.pushSprite(160 - rozmTarczy / 2, 160 - rozmTarczy / 2);
}

// =================================================================
//  TARCZA 2 - OBRAZ (tarcza z obrazka, wskazowki rysuje program)
// =================================================================
#define OBR 320     // obrazek tarczy 320x320
#define PAS 40      // rysowany paskami po 40 linii (malo pamieci)
bool obrazJest = false;
bool trzebaKonwertowac = false;
fs::FS *dysk = &LittleFS;
String nazwaDysku = "-";

// obrazek moze byc wgrany jako LittleFS albo SPIFFS - program sprawdza oba
void startDysku() {
  if (LittleFS.begin(false))     { dysk = &LittleFS; nazwaDysku = "LittleFS"; }
  else if (SPIFFS.begin(false))  { dysk = &SPIFFS;   nazwaDysku = "SPIFFS"; }
  else if (LittleFS.begin(true)) { dysk = &LittleFS; nazwaDysku = "LittleFS (nowy)"; }
  Serial.println("Pamiec plikow: " + nazwaDysku);
}
File plikRaw;
int boxY0 = 0, boxY1 = OBR - 1;   // gdzie byly wskazowki poprzednio

// JPG -> tarcza.raw (gotowe piksele, szybkie czytanie co sekunde)
void konwertujObraz() {
  obrazJest = false;
  if (plikRaw) plikRaw.close();
  if (!dysk->exists("/tarcza.jpg")) { trzebaKonwertowac = false; return; }
  File jpg = dysk->open("/tarcza.jpg", "r");
  uint32_t rozm = jpg.size();
  jpg.close();
  prefs.begin("zegar", true);
  uint32_t zapisany = prefs.getUInt("jpgRozm", 0);
  prefs.end();
  bool rawOk = false;
  if (dysk->exists("/tarcza.raw")) {
    File r = dysk->open("/tarcza.raw", "r");
    rawOk = (r.size() == OBR * OBR * 2);
    r.close();
  }
  if (!rawOk || zapisany != rozm || trzebaKonwertowac) {
    komunikatStartowy("Przygotowuje tarcze z obrazka...", rgb(255, 220, 80));
    LGFX_Sprite tmp(&tft);
    tmp.setColorDepth(16);
    if (!tmp.createSprite(OBR, PAS)) { trzebaKonwertowac = false; return; }
    File raw = dysk->open("/tarcza.raw", "w");
    if (!raw) { tmp.deleteSprite(); trzebaKonwertowac = false; return; }
    for (int k = 0; k < OBR / PAS; k++) {
      tmp.fillScreen(CZARNY);
      tmp.drawJpgFile(*dysk, "/tarcza.jpg", 0, 0, OBR, PAS, 0, k * PAS);
      raw.write((uint8_t*)tmp.getBuffer(), OBR * PAS * 2);
    }
    raw.close();
    tmp.deleteSprite();
    prefs.begin("zegar", false);
    prefs.putUInt("jpgRozm", rozm);
    prefs.end();
    Serial.println("Tarcza z obrazka przygotowana");
  }
  plikRaw = dysk->open("/tarcza.raw", "r");
  obrazJest = plikRaw && plikRaw.size() == OBR * OBR * 2;
  trzebaKonwertowac = false;
}

// wskazowki (dlugosc, ogon, grubosc) dopasowane do obrazka
#define DL_H 78
#define DL_M 116
#define DL_S 128

void zakresWskazowek(float katH, float katM, float katS, int &y0, int &y1) {
  float c = OBR / 2.0;
  float kat[3]  = { katH, katM, katS };
  float dl[3]   = { DL_H, DL_M, DL_S };
  float ogon[3] = { 12, 14, 26 };
  float mn = c, mx = c;
  for (int i = 0; i < 3; i++) {
    float cy = cos(kat[i] * PI / 180.0);
    float ya = c - cy * dl[i], yb = c + cy * ogon[i];
    mn = min(mn, min(ya, yb));
    mx = max(mx, max(ya, yb));
  }
  y0 = constrain((int)mn - 14, 0, OBR - 1);
  y1 = constrain((int)mx + 14, 0, OBR - 1);
}

void tarczaObraz(const struct tm &t, bool calosc) {
  panelX = 400;
  if (calosc) {
    tft.fillScreen(CZARNY);
    tft.setTextDatum(textdatum_t::bottom_right);
    tft.setFont(&fonts::Font0);
    tft.setTextColor(rgb(80, 80, 100), CZARNY);
    tft.drawString("autor Adam Bryks 2026", 474, 314);
  }
  panelNeon(t, calosc);
  if (!sprPasek.getBuffer() || !plikRaw) return;

  float katH = (t.tm_hour % 12 + t.tm_min / 60.0) * 30;
  float katM = (t.tm_min + t.tm_sec / 60.0) * 6;
  float katS = t.tm_sec * 6;
  int y0, y1;
  zakresWskazowek(katH, katM, katS, y0, y1);
  int a0 = min(y0, boxY0), a1 = max(y1, boxY1);   // stare + nowe wskazowki
  if (calosc) { a0 = 0; a1 = OBR - 1; }
  boxY0 = y0; boxY1 = y1;

  float c = OBR / 2.0;
  uint16_t posw = rgb(15, 45, 140), bialy = rgb(255, 255, 255);
  uint16_t pom = rgb(255, 150, 30), pomPosw = rgb(110, 30, 0);
  for (int k = a0 / PAS; k <= a1 / PAS && k < OBR / PAS; k++) {
    int py = k * PAS;
    plikRaw.seek((uint32_t)py * OBR * 2);
    plikRaw.read((uint8_t*)sprPasek.getBuffer(), OBR * PAS * 2);
    float cy = c - py;
    wskazowkaXY(sprPasek, c, cy, katH, DL_H, 12, 9, posw, bialy);
    wskazowkaXY(sprPasek, c, cy, katM, DL_M, 14, 6, posw, bialy);
    wskazowkaXY(sprPasek, c, cy, katS, DL_S, 26, 3, pomPosw, pom);
    sprPasek.fillCircle(c, cy, 10, rgb(60, 140, 255));
    sprPasek.fillCircle(c, cy, 6, bialy);
    sprPasek.fillCircle(c, cy, 3, pom);
    sprPasek.pushSprite(0, py);
  }
}

// =================================================================
//  TARCZA 4 - POGODA (caly ekran z obrazka 480x320 + dane z internetu)
// =================================================================
// pozycje na obrazku pogoda.jpg (480x320) - zmierzone na obrazku
#define P_CX 240        // srodek zegara
#define P_CY 130
#define P_DL_H 52       // dlugosci wskazowek
#define P_DL_M 78
#define P_DL_S 90
#define D_X 124         // wyciety srodek z zegarem (tylko to sie zmienia co sekunde)
#define D_Y 10
#define D_W 232
#define D_H 240
const int IKONA_X[5] = { 137, 190, 240, 290, 342 };   // ikonki na dole: slonce, chmurka ze sloncem, chmura, deszcz, snieg

bool pogodaJest = false;
bool trzebaPogode = false;
File plikPog, plikPogD;
int pBoxY0 = 0, pBoxY1 = 319;

float pTemp = NAN, pCisn = NAN, pUV = NAN;
int pWilg = -1, pKod = -1;
unsigned long ostPobranie = 0;
bool pogodaOk = false;

// temperatura z wlasnej stacji na balkonie
float bTemp = NAN, bWilg = NAN, bCisn = NAN, bUV = NAN;
unsigned long balkonCzas = 0, ostBalkon = 0;
float pokazanaTemp = NAN;
String pokazaneInne = "";

void konwertujPogode() {
  pogodaJest = false;
  if (plikPog) plikPog.close();
  if (plikPogD) plikPogD.close();
  if (!dysk->exists("/pogoda.jpg")) { trzebaPogode = false; return; }
  File jpg = dysk->open("/pogoda.jpg", "r");
  uint32_t rozm = jpg.size();
  jpg.close();
  prefs.begin("zegar", true);
  uint32_t zapisany = prefs.getUInt("jpgPog", 0);
  prefs.end();
  bool ok = false;
  if (dysk->exists("/pogoda.raw") && dysk->exists("/pogodad.raw")) {
    File r = dysk->open("/pogoda.raw", "r");  ok = (r.size() == 480 * 320 * 2); r.close();
    File d = dysk->open("/pogodad.raw", "r"); ok = ok && (d.size() == D_W * D_H * 2); d.close();
  }
  if (!ok || zapisany != rozm || trzebaPogode) {
    komunikatStartowy("Przygotowuje obrazek pogody...", rgb(255, 220, 80));
    LGFX_Sprite tmp(&tft);
    tmp.setColorDepth(16);
    if (!tmp.createSprite(480, 40)) { trzebaPogode = false; return; }
    File raw = dysk->open("/pogoda.raw", "w");
    if (!raw) { tmp.deleteSprite(); trzebaPogode = false; return; }
    for (int k = 0; k < 8; k++) {
      tmp.fillScreen(CZARNY);
      tmp.drawJpgFile(*dysk, "/pogoda.jpg", 0, 0, 480, 40, 0, k * 40);
      raw.write((uint8_t*)tmp.getBuffer(), 480 * 40 * 2);
    }
    raw.close();
    tmp.deleteSprite();
    // wyciety srodek z zegarem - osobny plik, zeby co sekunde czytac malo
    File zrodlo = dysk->open("/pogoda.raw", "r");
    File cel = dysk->open("/pogodad.raw", "w");
    static uint8_t linia[D_W * 2];
    for (int y = D_Y; y < D_Y + D_H; y++) {
      zrodlo.seek((uint32_t)(y * 480 + D_X) * 2);
      zrodlo.read(linia, sizeof(linia));
      cel.write(linia, sizeof(linia));
    }
    zrodlo.close();
    cel.close();
    prefs.begin("zegar", false);
    prefs.putUInt("jpgPog", rozm);
    prefs.end();
    Serial.println("Obrazek pogody przygotowany");
  }
  plikPog  = dysk->open("/pogoda.raw", "r");
  plikPogD = dysk->open("/pogodad.raw", "r");
  pogodaJest = plikPog && plikPogD;
  trzebaPogode = false;
}

// ---- pogoda z internetu (Open-Meteo, tak samo jak strona Pogoda Zell) ----
float liczbaZJson(const String &s, const char *klucz) {
  String k = String("\"") + klucz + "\":";
  int i = s.indexOf(k);
  if (i < 0) return NAN;
  String r = s.substring(i + k.length(), i + k.length() + 12);
  if (r.startsWith("null")) return NAN;
  return r.toFloat();
}

bool pobierzPogode() {
  if (trybAP || WiFi.status() != WL_CONNECTED) return false;
  WiFiClientSecure klient;
  klient.setInsecure();
  HTTPClient http;
  String url = "https://api.open-meteo.com/v1/forecast?latitude=48.3486&longitude=8.0636"
               "&current=temperature_2m,relative_humidity_2m,pressure_msl,weather_code,is_day,uv_index"
               "&timezone=Europe%2FBerlin";
  if (!http.begin(klient, url)) return false;
  http.setTimeout(8000);
  int kod = http.GET();
  if (kod != 200) { http.end(); Serial.printf("Pogoda - blad %d\n", kod); return false; }
  String s = http.getString();
  http.end();
  int i = s.indexOf("\"current\":{");
  if (i < 0) return false;
  s = s.substring(i);
  pTemp = liczbaZJson(s, "temperature_2m");
  float w = liczbaZJson(s, "relative_humidity_2m");
  pWilg = isnan(w) ? -1 : (int)lround(w);
  pCisn = liczbaZJson(s, "pressure_msl");
  float k = liczbaZJson(s, "weather_code");
  pKod = isnan(k) ? -1 : (int)k;
  pUV = liczbaZJson(s, "uv_index");
  Serial.printf("Pogoda: %.1f C, %d %%, %.0f hPa, kod %d, UV %.1f\n", pTemp, pWilg, pCisn, pKod, pUV);
  return true;
}

bool pobierzBalkon() {
  if (trybAP || WiFi.status() != WL_CONNECTED || balkonIP.length() == 0) return false;
  WiFiClient klient;
  HTTPClient http;
  if (!http.begin(klient, "http://" + balkonIP + "/data")) return false;
  http.setTimeout(3000);
  int kod = http.GET();
  if (kod != 200) { http.end(); return false; }
  String s = http.getString();
  http.end();
  float t = liczbaZJson(s, "ds_temp_c");     // sonda DS18B20 - jak na Twoim termometrze
  if (isnan(t) || t < -50 || t > 70) return false;
  bTemp = t;
  bWilg = liczbaZJson(s, "sht_hum_pct");     // SHT31-D
  bCisn = liczbaZJson(s, "bmp_press_hpa");   // BMP280 (poziom morza)
  bUV   = liczbaZJson(s, "uv_index");        // GUVA-S12SD
  if (!isnan(bCisn) && (bCisn < 900 || bCisn > 1100)) bCisn = NAN;   // odskok czujnika
  balkonCzas = millis();
  return true;
}

// wartosci do pokazania: z balkonu, a gdy balkon nie odpowiada od 15 minut - z internetu
bool balkonSwiezy() { return !isnan(bTemp) && millis() - balkonCzas < 900000UL; }
float temperaturaTeraz() { return balkonSwiezy() ? bTemp : pTemp; }
float wilgotnoscTeraz()  { return (balkonSwiezy() && !isnan(bWilg)) ? bWilg : (pWilg < 0 ? NAN : (float)pWilg); }
float cisnienieTeraz()   { return (balkonSwiezy() && !isnan(bCisn)) ? bCisn : pCisn; }
float uvTeraz()          { return (balkonSwiezy() && !isnan(bUV)) ? bUV : pUV; }

int ikonaPogody(int kod) {
  if (kod < 0) return -1;
  if (kod <= 1) return 0;                                   // slonce
  if (kod == 2) return 1;                                   // slonce z chmurka
  if (kod == 3 || kod == 45 || kod == 48) return 2;         // chmury, mgla
  if ((kod >= 71 && kod <= 77) || kod == 85 || kod == 86) return 4;   // snieg
  return 3;                                                 // deszcz, mzawka, burza
}

String liczbaPL(float v, int miejsc) {
  String s = String(v, miejsc);
  s.replace('.', ',');
  return s;
}

// tekst wysrodkowany, mniejsza czcionka gdy sie nie miesci
void tekstWPolu(LGFX_Sprite &s, const String &t, int x, int y, int maxW, uint16_t kolor) {
  s.setTextDatum(textdatum_t::middle_center);
  s.setFont(&fonts::FreeSansBold18pt7b);
  if (s.textWidth(t.c_str()) > maxW) s.setFont(&fonts::FreeSansBold12pt7b);
  if (s.textWidth(t.c_str()) > maxW) s.setFont(&fonts::FreeSansBold9pt7b);
  s.setTextColor(rgb(0, 0, 0));
  s.drawString(t.c_str(), x + 2, y + 2);     // cien
  s.setTextColor(kolor);
  s.drawString(t.c_str(), x, y);
}

void nakladkiPogody(LGFX_Sprite &s, int py) {
  float tt = temperaturaTeraz();
  pokazanaTemp = tt;
  String t = isnan(tt) ? "--" : liczbaPL(tt, 1);
  tekstWPolu(s, t, 89, 40 - py, 66, tt < 0 ? rgb(150, 210, 255) : rgb(255, 255, 255));
  float c = cisnienieTeraz(), w = wilgotnoscTeraz(), u = uvTeraz();
  pokazaneInne = String(c, 0) + "/" + String(w, 0) + "/" + String(u, 1);
  tekstWPolu(s, isnan(c) ? "--" : String((int)lround(c)), 426, 36 - py, 62, rgb(255, 255, 255));
  tekstWPolu(s, isnan(w) ? "--" : String((int)lround(w)), 93, 229 - py, 74, rgb(150, 220, 255));
  tekstWPolu(s, isnan(u) ? "--" : liczbaPL(u, 1), 424, 224 - py, 58, rgb(255, 220, 80));
  int ik = ikonaPogody(pKod);
  if (ik >= 0) {   // swiecaca ramka wokol aktualnej pogody
    int x = IKONA_X[ik] - 25, y = 266 - py;
    s.drawRoundRect(x - 2, y - 2, 54, 43, 8, rgb(0, 80, 140));
    s.drawRoundRect(x - 1, y - 1, 52, 41, 8, rgb(0, 160, 255));
    s.drawRoundRect(x,     y,     50, 39, 7, rgb(120, 230, 255));
    s.drawRoundRect(x + 1, y + 1, 48, 37, 6, rgb(120, 230, 255));
  }
}

void wskazowkiPogody(LGFX_Sprite &s, float cx, float cy, float katH, float katM, float katS) {
  uint16_t posw = rgb(10, 30, 90), bialy = rgb(255, 255, 255);
  uint16_t pom = rgb(255, 150, 30), pomPosw = rgb(110, 30, 0);
  wskazowkaXY(s, cx, cy, katH, P_DL_H, 10, 7, posw, bialy);
  wskazowkaXY(s, cx, cy, katM, P_DL_M, 12, 5, posw, bialy);
  wskazowkaXY(s, cx, cy, katS, P_DL_S, 20, 2, pomPosw, pom);
  s.fillCircle(cx, cy, 7, rgb(60, 140, 255));
  s.fillCircle(cx, cy, 4, bialy);
  s.fillCircle(cx, cy, 2, pom);
}

void tarczaPogoda(const struct tm &t, bool calosc) {
  float katH = (t.tm_hour % 12 + t.tm_min / 60.0) * 30;
  float katM = (t.tm_min + t.tm_sec / 60.0) * 6;
  float katS = t.tm_sec * 6;

  if (!pogodaJest || !sprPasek.getBuffer() || !sprDial.getBuffer()) {   // brak obrazka - same liczby
    if (calosc || t.tm_sec == 0) {
      tft.fillScreen(CZARNY);
      tft.setTextDatum(textdatum_t::middle_center);
      tft.setFont(&fonts::FreeSans12pt7b);
      tft.setTextColor(rgb(255, 180, 60), CZARNY);
      tft.drawString("Brak obrazka pogody (pogoda.jpg 480x320)", 240, 60);
      tft.setTextColor(rgb(230, 230, 240), CZARNY);
      tft.drawString((dwieCyfry(t.tm_hour) + ":" + dwieCyfry(t.tm_min)).c_str(), 240, 120);
      tft.drawString(("Temperatura: " + (isnan(temperaturaTeraz()) ? String("--") : liczbaPL(temperaturaTeraz(), 1)) + " C").c_str(), 240, 170);
      tft.drawString(("Wilgotnosc: " + String(pWilg) + " %   Cisnienie: " + String((int)lround(pCisn)) + " hPa").c_str(), 240, 205);
      tft.drawString(("UV: " + (isnan(pUV) ? String("--") : liczbaPL(pUV, 1))).c_str(), 240, 240);
    }
    return;
  }

  // gdzie sa wskazowki (od gory do dolu)
  float kat[3] = { katH, katM, katS }, dl[3] = { P_DL_H, P_DL_M, P_DL_S }, ogon[3] = { 10, 12, 20 };
  float mn = P_CY, mx = P_CY;
  for (int i = 0; i < 3; i++) {
    float c = cos(kat[i] * PI / 180.0);
    float ya = P_CY - c * dl[i], yb = P_CY + c * ogon[i];
    mn = min(mn, min(ya, yb));
    mx = max(mx, max(ya, yb));
  }
  int y0 = (int)mn - 10, y1 = (int)mx + 10;

  if (calosc) {   // caly ekran: obrazek + liczby + wskazowki
    for (int k = 0; k < 8; k++) {
      int py = k * 40;
      plikPog.seek((uint32_t)py * 480 * 2);
      plikPog.read((uint8_t*)sprPasek.getBuffer(), 480 * 40 * 2);
      nakladkiPogody(sprPasek, py);
      wskazowkiPogody(sprPasek, P_CX, P_CY - py, katH, katM, katS);
      sprPasek.pushSprite(0, py);
    }
  } else {        // co sekunde tylko srodek z zegarem (stare + nowe wskazowki)
    int a0 = min(y0, pBoxY0), a1 = max(y1, pBoxY1);
    int k0 = constrain((a0 - D_Y) / 40, 0, D_H / 40 - 1);
    int k1 = constrain((a1 - D_Y) / 40, 0, D_H / 40 - 1);
    for (int k = k0; k <= k1; k++) {
      int py = D_Y + k * 40;
      plikPogD.seek((uint32_t)k * D_W * 40 * 2);
      plikPogD.read((uint8_t*)sprDial.getBuffer(), D_W * 40 * 2);
      wskazowkiPogody(sprDial, P_CX - D_X, P_CY - py, katH, katM, katS);
      sprDial.pushSprite(D_X, py);
    }
  }
  pBoxY0 = y0; pBoxY1 = y1;
}

// =================================================================
//  TARCZA 3 - LAMPY (wielkie swiecace cyfry)
// =================================================================
#define CW 90
#define CH 170
const uint8_t SEGMENTY[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
const int CYFRA_X[4] = { 10, 110, 280, 380 };
#define CYFRA_Y 28
int ostCyfry[4] = { -2, -2, -2, -2 };
int ostSekLamp = -1;

void segmentLampy(LGFX_Sprite &s, int x, int y, int w, int h, bool wlaczony) {
  if (wlaczony) {
    s.fillRoundRect(x - 2, y - 2, w + 4, h + 4, 7, kPoswiata);
    s.fillRoundRect(x, y, w, h, 5, kJasny);
    if (w > h) s.fillRect(x + 5, y + h / 2 - 1, w - 10, 2, rgb(255, 255, 255));
    else       s.fillRect(x + w / 2 - 1, y + 5, 2, h - 10, rgb(255, 255, 255));
  } else {
    s.fillRoundRect(x, y, w, h, 5, kZgaszony);
  }
}

void rysujCyfre(int poz, int cyfra) {   // cyfra -1 = pusta (wszystko zgaszone)
  if (!sprCyfra.getBuffer()) return;
  LGFX_Sprite &s = sprCyfra;
  s.fillScreen(CZARNY);
  uint8_t m = (cyfra >= 0 && cyfra <= 9) ? SEGMENTY[cyfra] : 0;
  const int mg = 6, t = 14, g = 3;
  int dl = CW - 2 * mg - 2 * t;
  int yG = CH / 2 - t / 2;
  int hGora = yG - g - (mg + t + g);
  int yDol  = yG + t + g;
  int hDol  = (CH - mg - t) - g - yDol;
  segmentLampy(s, mg + t, mg, dl, t,                   m & 0x01);   // A
  segmentLampy(s, CW - mg - t, mg + t + g, t, hGora,   m & 0x02);   // B
  segmentLampy(s, CW - mg - t, yDol, t, hDol,          m & 0x04);   // C
  segmentLampy(s, mg + t, CH - mg - t, dl, t,          m & 0x08);   // D
  segmentLampy(s, mg, yDol, t, hDol,                   m & 0x10);   // E
  segmentLampy(s, mg, mg + t + g, t, hGora,            m & 0x20);   // F
  segmentLampy(s, mg + t, yG, dl, t,                   m & 0x40);   // G
  s.pushSprite(CYFRA_X[poz], CYFRA_Y);
}

void dwukropek(bool wl) {
  int cx = 240;
  uint16_t k = wl ? kJasny : kZgaszony;
  int y1 = CYFRA_Y + 55, y2 = CYFRA_Y + 115;
  if (wl) { tft.fillCircle(cx, y1, 11, kPoswiata); tft.fillCircle(cx, y2, 11, kPoswiata); }
  else    { tft.fillCircle(cx, y1, 11, CZARNY);    tft.fillCircle(cx, y2, 11, CZARNY); }
  tft.fillCircle(cx, y1, 8, k);
  tft.fillCircle(cx, y2, 8, k);
}

void pasekSekund(int s, bool calosc) {
  float krok = 440.0 / 60;
  if (calosc || s == 0 || ostSekLamp < 0 || s < ostSekLamp) {
    for (int i = 0; i < 60; i++)
      tft.fillRoundRect(20 + i * krok, 222, 5, 14, 2, i < s ? kJasny : kZgaszony);
  } else {
    for (int i = ostSekLamp; i < s; i++) tft.fillRoundRect(20 + i * krok, 222, 5, 14, 2, kJasny);
  }
  if (s > 0) tft.fillRoundRect(20 + (s - 1) * krok, 222, 5, 14, 2, rgb(255, 255, 255));
  if (ostSekLamp > 0 && ostSekLamp < s) tft.fillRoundRect(20 + (ostSekLamp - 1) * krok, 222, 5, 14, 2, kJasny);
  ostSekLamp = s;
}

void dataLampy(const struct tm &t) {
  tft.setTextDatum(textdatum_t::middle_center);
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.setTextColor(kJasny, CZARNY);
  tft.setTextPadding(470);
  tft.drawString(dataTekst(t).c_str(), 240, 266);
  tft.setTextPadding(0);
  tft.setFont(&fonts::Font0);
  tft.setTextColor(rgb(80, 80, 100), CZARNY);
  tft.drawString("autor Adam Bryks 2026", 240, 306);
}

void tarczaLampy(const struct tm &t, bool calosc) {
  if (calosc) {
    tft.fillScreen(CZARNY);
    for (int i = 0; i < 4; i++) ostCyfry[i] = -2;
    ostSekLamp = -1;
    dataLampy(t);
  }
  int c[4];
  c[0] = (t.tm_hour >= 10) ? t.tm_hour / 10 : -1;   // bez zera z przodu
  c[1] = t.tm_hour % 10;
  c[2] = t.tm_min / 10;
  c[3] = t.tm_min % 10;
  for (int i = 0; i < 4; i++) if (c[i] != ostCyfry[i]) { rysujCyfre(i, c[i]); ostCyfry[i] = c[i]; }
  dwukropek(t.tm_sec % 2 == 0);
  pasekSekund(t.tm_sec, calosc);
  if (t.tm_hour == 0 && t.tm_min == 0 && t.tm_sec == 0) dataLampy(t);
}

// =================================================================
//  przygotowanie tarczy (pamiec na obrazki)
// =================================================================
void przygotujTarcze() {
  sprCentrum.deleteSprite();
  sprTarcza.deleteSprite();
  sprCyfra.deleteSprite();
  sprPasek.deleteSprite();
  sprDial.deleteSprite();
  if (tarcza == 0) {
    sprCentrum.setColorDepth(16);
    sprCentrum.createSprite(160, 120);
  } else if (tarcza == 1 && obrazJest) {
    sprPasek.setColorDepth(16);
    sprPasek.createSprite(OBR, PAS);
    boxY0 = 0; boxY1 = OBR - 1;
  } else if (tarcza == 1) {
    sprTarcza.setColorDepth(8);
    int rozmiary[] = { 300, 280, 240, 200 };
    rozmTarczy = 0;
    for (int i = 0; i < 4; i++) {
      if (sprTarcza.createSprite(rozmiary[i], rozmiary[i])) { rozmTarczy = rozmiary[i]; break; }
    }
  } else if (tarcza == 3) {
    if (pogodaJest) {
      sprPasek.setColorDepth(16);
      sprPasek.createSprite(480, 40);
      sprDial.setColorDepth(16);
      sprDial.createSprite(D_W, 40);
    }
  } else {
    sprCyfra.setColorDepth(16);
    sprCyfra.createSprite(CW, CH);
  }
  Serial.printf("Tarcza %d, wolna pamiec %u\n", tarcza, ESP.getFreeHeap());
}

void rysujZegar(bool calosc) {
  time_t teraz = time(nullptr);
  struct tm t;
  localtime_r(&teraz, &t);
  if (tarcza == 0)      tarczaPierscienie(t, calosc);
  else if (tarcza == 1) { if (obrazJest) tarczaObraz(t, calosc); else tarczaNeon(t, calosc); }
  else if (tarcza == 2) tarczaLampy(t, calosc);
  else                  tarczaPogoda(t, calosc);
}

// =================================================================
//  ekrany pomocnicze
// =================================================================
void ekranStartowy() {
  tft.fillScreen(CZARNY);
  for (int i = 0; i < 60; i++)
    tft.fillArc(240, 120, 70, 80, i * 6 + 1, i * 6 + 5, tecza(i * 6));
  tft.setTextDatum(textdatum_t::middle_center);
  tft.setFont(&fonts::Orbitron_Light_32);
  tft.setTextColor(rgb(255, 255, 255), CZARNY);
  tft.drawString("ZEGAR", 240, 120);
  tft.setFont(&fonts::FreeSans9pt7b);
  tft.setTextColor(rgb(150, 150, 170), CZARNY);
  tft.drawString("autor Adam Bryks 2026", 240, 300);
}

void komunikatStartowy(const String &t, uint16_t kolor) {
  tft.setTextDatum(textdatum_t::middle_center);
  tft.setFont(&fonts::FreeSans12pt7b);
  tft.setTextColor(kolor, CZARNY);
  tft.setTextPadding(470);
  tft.drawString(t.c_str(), 240, 235);
  tft.setTextPadding(0);
}

void ekranBrakCzasu() {
  tft.fillScreen(CZARNY);
  tft.setTextDatum(textdatum_t::middle_center);
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.setTextColor(rgb(255, 180, 60), CZARNY);
  tft.drawString("Czekam na czas...", 240, 80);
  tft.setFont(&fonts::FreeSans12pt7b);
  tft.setTextColor(rgb(220, 220, 230), CZARNY);
  if (trybAP) {
    tft.drawString("Polacz telefon z siecia WiFi:", 240, 140);
    tft.setTextColor(kJasny, CZARNY);
    tft.drawString(NAZWA_AP, 240, 172);
    tft.setTextColor(rgb(220, 220, 230), CZARNY);
    tft.drawString("i otworz strone  192.168.4.1", 240, 210);
    tft.setFont(&fonts::FreeSans9pt7b);
    tft.setTextColor(rgb(150, 150, 170), CZARNY);
    tft.drawString("Tam ustawisz WiFi albo czas z telefonu", 240, 250);
  } else {
    tft.drawString(stanWifi.c_str(), 240, 150);
    tft.drawString("pobieram czas z internetu", 240, 185);
  }
  tft.setFont(&fonts::Font0);
  tft.setTextColor(rgb(80, 80, 100), CZARNY);
  tft.drawString("autor Adam Bryks 2026", 240, 306);
}

void ekranInfo() {
  tft.fillRoundRect(60, 50, 360, 220, 14, rgb(20, 20, 35));
  tft.drawRoundRect(60, 50, 360, 220, 14, kJasny);
  tft.setTextDatum(textdatum_t::middle_center);
  tft.setFont(&fonts::FreeSansBold12pt7b);
  tft.setTextColor(kJasny, rgb(20, 20, 35));
  tft.drawString("Informacja", 240, 80);
  tft.setFont(&fonts::FreeSans12pt7b);
  tft.setTextColor(rgb(230, 230, 240), rgb(20, 20, 35));
  if (trybAP) {
    tft.drawString(String("WiFi: ") + NAZWA_AP, 240, 125);
    tft.drawString("Strona: 192.168.4.1", 240, 160);
  } else {
    tft.drawString(("WiFi: " + WiFi.SSID()).c_str(), 240, 125);
    tft.drawString(("Strona: " + WiFi.localIP().toString()).c_str(), 240, 160);
  }
  tft.setFont(&fonts::FreeSans9pt7b);
  tft.setTextColor(rgb(160, 160, 180), rgb(20, 20, 35));
  tft.drawString((String("Tarcza: ") + NAZWY_TARCZ[tarcza] + "   Kolor: " + NAZWY_MOTYWOW[motyw]).c_str(), 240, 200);
  tft.drawString("autor Adam Bryks 2026", 240, 240);
}

// =================================================================
//  jasnosc - noca ciemniej
// =================================================================
int jasTeraz = -1;
void ustawJasnosc() {
  int j = jasDzien;
  if (czasOk()) {
    time_t teraz = time(nullptr);
    struct tm t; localtime_r(&teraz, &t);
    int h = t.tm_hour;
    bool noc = (nocOd > nocDo) ? (h >= nocOd || h < nocDo) : (h >= nocOd && h < nocDo);
    if (nocOd == nocDo) noc = false;
    if (noc) j = jasNoc;
  }
  if (j != jasTeraz) { tft.setBrightness(j); jasTeraz = j; }
}

// =================================================================
//  strona WWW
// =================================================================
bool odswiezCalosc = false;
bool zmianaTarczy = false;

String opcje(const char* const* nazwy, int ile, int wybrana) {
  String s;
  for (int i = 0; i < ile; i++)
    s += "<option value='" + String(i) + "'" + (i == wybrana ? " selected" : "") + ">" + nazwy[i] + "</option>";
  return s;
}

String stronaHtml() {
  String s = "<!DOCTYPE html><html><head><meta charset='utf-8'>";
  s += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
  s += "<title>Zegar 4\"</title>";
  s += "<link rel='icon' href='/icon.svg'><link rel='manifest' href='/manifest.json'>";
  s += "<meta name='theme-color' content='#000000'>";
  s += "<style>body{font-family:Arial;background:#111;color:#eee;max-width:520px;margin:20px auto;padding:10px}";
  s += "h2{color:#5ef}input,select{width:100%;padding:8px;margin:4px 0 12px;font-size:16px;box-sizing:border-box}";
  s += "button{padding:10px 20px;font-size:16px;background:#1a8;color:#fff;border:0;border-radius:6px;margin:4px 0}";
  s += ".k{background:#222;padding:12px;border-radius:8px;margin-bottom:16px}";
  s += ".r{display:flex;gap:10px}.r>div{flex:1}</style></head><body>";
  s += "<h2>Zegar 4\" - ustawienia</h2>";

  s += "<div class='k'>";
  if (czasOk()) {
    time_t teraz = time(nullptr); struct tm t; localtime_r(&teraz, &t);
    s += "Czas na zegarze: <b>" + dwieCyfry(t.tm_hour) + ":" + dwieCyfry(t.tm_min) + ":" + dwieCyfry(t.tm_sec) + "</b><br>";
  } else s += "Czas: <b style='color:#f84'>nieustawiony</b><br>";
  s += stanWifi + "<br>";
  s += "<button onclick=\"fetch('/czas?t='+Math.floor(Date.now()/1000)).then(()=>location.reload())\">Ustaw czas z telefonu</button>";
  s += "</div>";

  s += "<h3>Wygląd</h3><form action='/ustaw' method='POST' class='k'>";
  s += "Tarcza:<select name='tarcza'>" + opcje(NAZWY_TARCZ, 4, tarcza) + "</select>";
  s += "Kolor (Obraz/Neon i Lampy):<select name='motyw'>" + opcje(NAZWY_MOTYWOW, 5, motyw) + "</select>";
  s += "<div class='r'><div>Jasność w dzień (5-255):<input type='number' min='5' max='255' name='jasD' value='" + String(jasDzien) + "'></div>";
  s += "<div>Jasność w nocy (0-255):<input type='number' min='0' max='255' name='jasN' value='" + String(jasNoc) + "'></div></div>";
  s += "<div class='r'><div>Noc od godziny:<input type='number' min='0' max='23' name='nocOd' value='" + String(nocOd) + "'></div>";
  s += "<div>Noc do godziny:<input type='number' min='0' max='23' name='nocDo' value='" + String(nocDo) + "'></div></div>";
  s += "Stacja na balkonie (adres IP):<input name='balkonIP' value='" + balkonIP + "'>";
  s += "<button type='submit'>Zapisz</button></form>";

  s += "<h3>Tarcza z obrazka</h3><form action='/tarcza' method='POST' enctype='multipart/form-data' class='k'>";
  s += String("Teraz: ") + (obrazJest ? "<b>jest obrazek</b>" : "<b>brak obrazka</b> (tarcza Neon)") + " &nbsp; [" + nazwaDysku + "]<br><br>";
  s += "Obrazek JPG 320x320, bez wskazówek:<input type='file' name='plik' accept='.jpg,.jpeg'>";
  s += "<button type='submit'>Wgraj tarczę</button></form>";

  s += "<h3>Tarcza z pogodą</h3><form action='/pogoda' method='POST' enctype='multipart/form-data' class='k'>";
  s += String("Teraz: ") + (pogodaJest ? "<b>jest obrazek</b>" : "<b>brak obrazka</b>") + "<br>";
  s += "Balkon: " + (isnan(bTemp) ? String("brak danych") : liczbaPL(bTemp, 1) + " °C, " + String(bWilg, 0) + " %, " +
       String(bCisn, 0) + " hPa, UV " + liczbaPL(bUV, 1)) + "<br>";
  s += "Internet: " + (isnan(pTemp) ? String("brak danych") : liczbaPL(pTemp, 1) + " °C, " + String(pWilg) + " %, " +
       String((int)lround(pCisn)) + " hPa, UV " + liczbaPL(pUV, 1) + ", kod " + String(pKod)) + "<br><br>";
  s += "Obrazek JPG 480x320 (z tymi samymi miejscami na liczby):<input type='file' name='plik' accept='.jpg,.jpeg'>";
  s += "<button type='submit'>Wgraj obrazek pogody</button></form>";

  s += "<h3>WiFi</h3><form action='/wifi' method='POST' class='k'>";
  s += "Sieć 1 (dom):<input name='ssid1' value='" + ssid1 + "'>";
  s += "Hasło 1 (puste = bez zmian):<input name='pass1' type='password'>";
  s += "Sieć 2 (hotspot w telefonie):<input name='ssid2' value='" + ssid2 + "'>";
  s += "Hasło 2 (puste = bez zmian):<input name='pass2' type='password'>";
  s += "<button type='submit'>Zapisz WiFi i uruchom ponownie</button></form>";

  s += "<p style='color:#777;font-size:12px'>Na zegarze: dotknij = następna tarcza, przytrzymaj 3 s = informacja<br>";
  s += "autor Adam Bryks 2026</p></body></html>";
  return s;
}

void obslugaGlowna() { server.send(200, "text/html", stronaHtml()); }

void obslugaUstaw() {
  int nowaTarcza = constrain(server.arg("tarcza").toInt(), 0, 3);
  motyw    = constrain(server.arg("motyw").toInt(), 0, 4);
  jasDzien = constrain(server.arg("jasD").toInt(), 5, 255);
  jasNoc   = constrain(server.arg("jasN").toInt(), 0, 255);
  nocOd    = constrain(server.arg("nocOd").toInt(), 0, 23);
  nocDo    = constrain(server.arg("nocDo").toInt(), 0, 23);
  if (server.hasArg("balkonIP")) { balkonIP = server.arg("balkonIP"); balkonIP.trim(); ostBalkon = 0; }
  if (nowaTarcza != tarcza) { tarcza = nowaTarcza; zmianaTarczy = true; }
  zapiszUstawienia();
  ustawMotyw();
  jasTeraz = -1;
  odswiezCalosc = true;
  server.sendHeader("Location", "/");
  server.send(303);
}

void obslugaWifi() {
  String s1 = server.arg("ssid1"); s1.trim();
  String s2 = server.arg("ssid2"); s2.trim();
  prefs.begin("zegar", false);
  prefs.putString("ssid1", s1);
  prefs.putString("ssid2", s2);
  if (server.arg("pass1").length() > 0 || s1.length() == 0) prefs.putString("pass1", server.arg("pass1"));
  if (server.arg("pass2").length() > 0 || s2.length() == 0) prefs.putString("pass2", server.arg("pass2"));
  prefs.end();
  server.send(200, "text/html", "<meta charset='utf-8'><body style='font-family:Arial;background:#111;color:#eee'>"
                                "<h3>Zapisano. Zegar uruchamia się ponownie...</h3></body>");
  delay(1500);
  ESP.restart();
}

void obslugaCzas() {
  long t = server.arg("t").toInt();
  if (t > 1700000000) {
    struct timeval tv = { (time_t)t, 0 };
    settimeofday(&tv, nullptr);
    odswiezCalosc = true;
    server.send(200, "text/plain", "OK");
  } else server.send(400, "text/plain", "zly czas");
}

File plikUpload;
void obslugaUploadu() {
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    if (plikRaw) plikRaw.close();
    obrazJest = false;
    plikUpload = dysk->open("/tarcza.jpg", "w");
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (plikUpload) plikUpload.write(u.buf, u.currentSize);
  } else if (u.status == UPLOAD_FILE_END) {
    if (plikUpload) plikUpload.close();
    trzebaKonwertowac = true;
  }
}

void obslugaUploadPogody() {
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    if (plikPog) plikPog.close();
    if (plikPogD) plikPogD.close();
    pogodaJest = false;
    plikUpload = dysk->open("/pogoda.jpg", "w");
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (plikUpload) plikUpload.write(u.buf, u.currentSize);
  } else if (u.status == UPLOAD_FILE_END) {
    if (plikUpload) plikUpload.close();
    trzebaPogode = true;
  }
}

void obslugaUploadKoniec() {
  server.sendHeader("Location", "/");
  server.send(303);
}

void obslugaIkona() {
  String s = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 100 100'>"
             "<rect width='100' height='100' rx='20' fill='#000'/>"
             "<circle cx='50' cy='50' r='38' fill='none' stroke='#1d2a33' stroke-width='8'/>"
             "<path d='M50 12 A38 38 0 1 1 15 64' fill='none' stroke='#5ef' stroke-width='8' stroke-linecap='round'/>"
             "<circle cx='50' cy='50' r='24' fill='none' stroke='#f6a' stroke-width='6' stroke-dasharray='90 200'/>"
             "<line x1='50' y1='50' x2='50' y2='32' stroke='#fff' stroke-width='5' stroke-linecap='round'/>"
             "<line x1='50' y1='50' x2='64' y2='56' stroke='#fa3' stroke-width='5' stroke-linecap='round'/>"
             "</svg>";
  server.send(200, "image/svg+xml", s);
}

void obslugaManifest() {
  server.send(200, "application/manifest+json",
    "{\"name\":\"Zegar 4 cale\",\"short_name\":\"Zegar\",\"start_url\":\"/\",\"display\":\"standalone\","
    "\"background_color\":\"#000000\",\"theme_color\":\"#000000\","
    "\"icons\":[{\"src\":\"/icon.svg\",\"sizes\":\"any\",\"type\":\"image/svg+xml\"}]}");
}

// =================================================================
//  WiFi
// =================================================================
bool polacz(const String &ssid, const String &pass) {
  if (ssid.length() == 0) return false;
  komunikatStartowy("WiFi: lacze z " + ssid + " ...", rgb(255, 220, 80));
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 12000) delay(250);
  if (WiFi.status() == WL_CONNECTED) return true;
  WiFi.disconnect(true);
  delay(200);
  return false;
}

void startWifi() {
  if (polacz(ssid1, pass1) || polacz(ssid2, pass2)) {
    trybAP = false;
    WiFi.setAutoReconnect(true);
    stanWifi = "WiFi: " + WiFi.SSID() + "  " + WiFi.localIP().toString();
    configTzTime(STREFA_CZASU, "pool.ntp.org", "time.google.com", "ptbtime1.ptb.de");
  } else {
    trybAP = true;
    WiFi.mode(WIFI_AP);
    WiFi.softAP(NAZWA_AP);
    stanWifi = String("WiFi: ") + NAZWA_AP + "  192.168.4.1";
  }
  komunikatStartowy(stanWifi, rgb(120, 255, 140));
  server.on("/", obslugaGlowna);
  server.on("/ustaw", HTTP_POST, obslugaUstaw);
  server.on("/wifi", HTTP_POST, obslugaWifi);
  server.on("/czas", obslugaCzas);
  server.on("/icon.svg", obslugaIkona);
  server.on("/manifest.json", obslugaManifest);
  server.on("/tarcza", HTTP_POST, obslugaUploadKoniec, obslugaUploadu);
  server.on("/pogoda", HTTP_POST, obslugaUploadKoniec, obslugaUploadPogody);
  server.begin();
}

// =================================================================
//  dotyk: krotko = nastepna tarcza, 3 s = informacja
// =================================================================
bool dotykTrwa = false, infoPokazane = false;
unsigned long dotykStart = 0, dotykOstatni = 0, infoDo = 0;

void obslugaDotyku() {
  int32_t x, y;
  bool d = tft.getTouch(&x, &y);
  unsigned long teraz = millis();
  if (d) {
    if (!dotykTrwa) { dotykTrwa = true; dotykStart = teraz; infoPokazane = false; }
    dotykOstatni = teraz;
    if (!infoPokazane && teraz - dotykStart > 2500) {
      ekranInfo();
      infoPokazane = true;
      infoDo = teraz + 6000;
    }
  } else if (dotykTrwa && teraz - dotykOstatni > 120) {
    dotykTrwa = false;
    unsigned long czas = dotykOstatni - dotykStart;
    if (!infoPokazane && czas > 40) {          // krotkie dotkniecie (nie pojedynczy szum)
      tarcza = (tarcza + 1) % 4;
      zapiszUstawienia();
      zmianaTarczy = true;
      odswiezCalosc = true;
    }
  }
}

// =================================================================
void setup() {
  Serial.begin(115200);
  delay(200);
  tft.init();
  tft.setRotation(OBROT);
  delay(50);
  tft.setRotation(OBROT);
  tft.setBrightness(180);

  // kalibracja z programu testowego (jesli jest)
  uint16_t kal[8];
  prefs.begin("dotyk", true);
  size_t n = prefs.getBytes("kal", kal, sizeof(kal));
  uint8_t obr = prefs.getUChar("obr", 255);
  prefs.end();
  if (n == sizeof(kal) && obr == OBROT) tft.setTouchCalibrate(kal);

  wczytajUstawienia();
  ustawMotyw();
  ekranStartowy();

  startDysku();
  konwertujObraz();
  konwertujPogode();

  setenv("TZ", STREFA_CZASU, 1);
  tzset();
  startWifi();

  przygotujTarcze();
  odswiezCalosc = true;
}

time_t ostSekunda = 0;
bool bylCzas = false;
unsigned long ostJasnosc = 0;

void loop() {
  server.handleClient();
  obslugaDotyku();

  unsigned long teraz = millis();
  if (infoDo && teraz < infoDo) return;        // trwa ekran informacji
  if (infoDo && teraz >= infoDo) { infoDo = 0; odswiezCalosc = true; }

  if (trzebaKonwertowac) {
    tft.fillScreen(CZARNY);
    sprPasek.deleteSprite(); sprTarcza.deleteSprite(); sprCentrum.deleteSprite(); sprCyfra.deleteSprite();
    konwertujObraz(); 
    zmianaTarczy = true;
    odswiezCalosc = true;
  }
  if (trzebaPogode) {
    tft.fillScreen(CZARNY);
    sprPasek.deleteSprite(); sprDial.deleteSprite(); sprTarcza.deleteSprite(); sprCentrum.deleteSprite(); sprCyfra.deleteSprite();
    konwertujPogode();
    zmianaTarczy = true;
    odswiezCalosc = true;
  }
  if (zmianaTarczy) { przygotujTarcze(); zmianaTarczy = false; }

  bool jest = czasOk();
  if (!jest) {
    if (bylCzas || odswiezCalosc || ostSekunda == 0) { ekranBrakCzasu(); bylCzas = false; odswiezCalosc = false; ostSekunda = 1; }
    delay(10);
    return;
  }
  if (!bylCzas) { bylCzas = true; odswiezCalosc = true; }

  time_t sek = time(nullptr);
  if (sek != ostSekunda || odswiezCalosc) {
    ostSekunda = sek;
    rysujZegar(odswiezCalosc);
    odswiezCalosc = false;
  }

  if (teraz - ostJasnosc > 5000) { ostJasnosc = teraz; ustawJasnosc(); }

  // pogoda co 10 minut (po bledzie za 1 minute)
  unsigned long odstep = pogodaOk ? 600000UL : 60000UL;
  if (!trybAP && (ostPobranie == 0 || teraz - ostPobranie > odstep)) {
    ostPobranie = teraz;
    pogodaOk = pobierzPogode();
    if (pogodaOk && tarcza == 3) odswiezCalosc = true;
  }

  // temperatura z balkonu co minute (ekran odswiezany tylko gdy sie zmieni)
  if (!trybAP && (ostBalkon == 0 || millis() - ostBalkon > 60000UL)) {
    ostBalkon = millis();
    pobierzBalkon();
    float tt = temperaturaTeraz();
    bool zmiana = (isnan(tt) != isnan(pokazanaTemp)) || (!isnan(tt) && fabs(tt - pokazanaTemp) >= 0.05);
    String inne = String(cisnienieTeraz(), 0) + "/" + String(wilgotnoscTeraz(), 0) + "/" + String(uvTeraz(), 1);
    if (inne != pokazaneInne) zmiana = true;
    if (tarcza == 3 && zmiana) odswiezCalosc = true;
  }
  delay(5);
}
