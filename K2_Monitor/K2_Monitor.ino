/*
  K2 Monitor - autor Adam Bryks 2026
  Podglad drukarki Creality K2 na ESP32-3248S035C (3,5" ST7796 480x320 + dotyk GT911 + karta SD)

  Ekran (przesuwasz palcem w lewo / w prawo):
    1. Druk     - stan, plik, postep %, warstwa, czasy, temperatury, przyciski Pauza/Stop/Swiatlo/Pik
    2. Podglad  - obrazek tego, co sie drukuje (pobrany z drukarki) + postep
    3. Koszty   - ten druk (gramy, koszt filamentu i pradu), ten miesiac, szpula
    4. Wykres   - temperatura komory i wentylator z ostatniej godziny
  Karta SD (folder /k2): historia wydrukow, wykresy temperatur kazdego druku, podglad.
  Strona WWW: stan, historia z wykresami, ustawienia (WiFi, ekran, dioda, wentylator, koszty, szpula).
  Filamentlager (v5.1): http://k2-monitor.local/lager - magazyn szpul ze zdjeciami i lista "Nachkaufen".

  Jak to dziala: drukarka sama wysyla dane w sieci domowej (WebSocket, port 9999) -
  tak samo jak dla Creality Print. Nic w drukarce nie trzeba zmieniac.

  Biblioteki (Werkzeuge -> Bibliotheken verwalten):
    - LovyanGFX (lovyan03)
    - WebSockets (Markus Sattler)
    - PNGdec (Larry Bank) - obrazek podgladu
  Plytka: "ESP32 Dev Module"

  Wersje:
  - v1.0: pierwsza wersja
  - v1.1: ustawienia ekranu i dotyku z Test_Dotykowy (INT 36, I2C 0)
  - v1.2: dioda RGB na plytce pokazuje stan druku
  - v1.3: jasnosc diody i ekranu, wygaszanie ekranu po X minutach - ustawiane na stronie WWW
  - v1.4: dioda duzo slabsza (12 bit, plynniejsza regulacja)
  - v1.5: automat wentylatora komory (normalnie 60 %, od 36 C szybciej)
  - v2.0: karta SD: historia wydrukow, wykresy temperatur, koszty (filament + prad), licznik szpuli,
          podglad wydruku; 4 strony na ekranie przesuwane palcem
  - v2.1: podglad rysowany przez PNGdec (poprawne kolory i caly obrazek)
  - v2.2: koszt nie ucina sie, wentylator komory jako "W 50%"
  - v2.3: Stop pyta w osobnym oknie "Zatrzymac druk?" (NIE / TAK, STOP), kropka WiFi dalej od zegara
  - v2.4: obrazek kazdego druku zostaje na karcie, miniaturki w Historii
  - v2.5: strona Podglad: warstwy bez slowa "Warstwa" (np. 144 / 177 miesci sie cale), dokladniejsze "caly ~" (z czasu, od 10 %)
  - v2.6: po druku wentylator komory wylacza sie, gdy komora spadnie ponizej 32 C (ustawienie)
  - v2.7: po druku K2 wraca do state 1 przy 100 % - teraz to GOTOWE (nie DRUKUJE), wiec automat wentylatora nie wlacza go znowu
  - v2.8: automat wentylatora sprawdza co 5 s; na stronie widac, co wyslal i czy drukarka to nadpisuje
  - v2.9: obrot ekranu o 180 stopni (strona WWW: Ustawienia -> Ekran i dioda)
  - v3.0: ten sam druk nie zapisuje sie dwa razy w historii; kosz przy wpisie (usuwanie)
  - v3.1: wykres WWW: skala wentylatora w % po prawej stronie
  - v3.2: wylaczona drukarka nie blokuje juz ekranu i dotyku (szybkie sprawdzanie zamiast czekania)
  - v3.3: automat wentylatora dopiero od 1. warstwy (nic nie wysyla w czasie pomiaru stolu), rzadziej (15 s)
  - v3.4: zasieg WiFi jako kreski (jak w telefonie) zamiast kropki
  - v3.5: podglad zmienia sie przy kazdym nowym druku (tez gdy nazwa pliku ta sama),
          drugie pobranie obrazka po 2 min (drukarka czasem podaje jeszcze stary)
  - v3.6: nowa strona 4 "CFS" - filamenty w 4 slotach (kolor, rodzaj, ile zostalo, ktory aktywny),
          temperatura i wilgotnosc w CFS; wykres temperatur przeniesiony na strone 5; CFS tez na stronie WWW
  - v3.7: ile zostalo w slotach CFS wpisujesz sam na stronie WWW (na oko, %); po kazdym druku jednym kolorem
          odejmuje zuzyty filament od slotu, ktory byl w uzyciu; uchwyt z tylu pokazany tylko gdy w uzyciu
  - v3.8: "zostalo" zapamietane dla kazdej szpuli po jej kolorze (nie po slocie) - po zamianie szpul
          kazda pokazuje swoje %, nowy kolor = puste pole do wpisania; usuniety napis na dole strony CFS
  - v3.9: stabilniejsze polaczenie: WiFi bez oszczedzania energii (modem sleep zrywal WebSocket),
          szybsze ponowne laczenie (od razu po zerwaniu, dluzszy test 1 s), WiFi.reconnect gdy WiFi padnie;
          diagnoza polaczenia na stronie WWW (ile zerwan, dlaczego, zasieg, pamiec)
  - v4.0: strona WWW otwiera sie szybko tez w Chrome (Chrome otwiera "na zapas" puste polaczenie,
          a serwer ESP czekal na nie do 5 s - teraz puste polaczenie zamykane po 0,5 s)
  - v4.1: strona WWW odswieza sie bez mrugania (podmienia tylko to, co sie zmienilo, zamiast przeladowania)
  - v4.2: "zostalo" w slotach CFS tez z wagi kuchennej: wpisujesz ile wazy szpula z filamentem,
          K2 Monitor odejmuje pusta szpule i liczy prawdziwe % (waga pustej szpuli do ustawienia)
  - v4.3: waga pustej szpuli wybierana z listy producentow (osobno dla kazdego slotu, zapamietana)
  - v4.4: "SZPULA" (strona kosztow, pasek u gory, WWW, alarm "Malo filamentu") liczy teraz ze slotu CFS,
          z ktorego drukarka drukuje (np. "1C: zostalo 0,96 kg") - stary licznik jednej szpuli odejmowal
          kazdy druk niezaleznie od koloru i pokazywal bzdury (61 g). Stary licznik zostaje tylko dla
          uchwytu z tylu (bez CFS).
  - v4.5: strona WWW po polsku albo po niemiecku (Ustawienia -> Jezyk / Sprache, na samej gorze);
          po wlaczeniu (np. po braku pradu) nie ma juz falszywego "MALO" / alarmu "Malo filamentu!" -
          czeka, az drukarka powie, co jest w CFS
  - v4.6: uchwyt z tylu zapamietuje kazda szpule po kolorze (jak CFS) - po zamianie np. na fioletowa
          kazda ma swoje "zostalo", nowy kolor wpisujesz raz (Ustawienia -> Filamenty w CFS -> Tyl)
          sloty CFS pokazuja ile zostalo w gramach zamiast % (ekran i WWW)
          5. szpula (uchwyt z tylu) zawsze widoczna na stronie CFS (ekran i WWW): kolor, rodzaj, ile zostalo (g),
          zielona ramka "w uzyciu", gdy z niej drukuje (takze gdy zaden slot CFS nie jest zaznaczony)
  - v4.7: KTO DRUKUJE - Adam / Vera / Kevin. Na ekranie (strona Druk, prawy gorny rog) dotykasz "Kto drukuje?"
          i wybierasz osobe; na stronie WWW (Stan) 3 duze przyciski z imionami. Ten druk (gramy, koszt) idzie na konto
          wybranej osoby i zapisuje sie w historii (9. kolumna). Po druku wybor sie zeruje. Strona Historia: podsumowanie
          "Kto ile drukuje" (ten miesiac / razem) i lista przy kazdym wpisie, w ktorej mozna poprawic osobe.
          Imiona zmienisz w jednym miejscu: const char* OSOBY[] na poczatku programu.
  - v4.8: dodany Johann (4. osoba na liscie).
  - v4.9: KOPIA ZAPASOWA - http://k2-monitor.local/kopia pobiera jeden plik z historia wydrukow (karta SD) i ustawieniami
          (szpule, koszty, ekran, wentylator...). Ustawienia -> Kopia zapasowa: pobierz / przywroc z pliku (np. po nowej
          karcie SD). Program Kopia_ESP na laptopie sam co dzien zapisuje te kopie do OneDrive.
  - v5.0: ostatnia strona na ekranie: zamiast wykresu temperatury komory - "KTO ILE DRUKUJE" (ten miesiac i razem:
          wydruki, gramy, koszt dla kazdej osoby) + na dole "Wszyscy" razem (ekran i WWW). Wykres komory zostaje na WWW.
          "Ten miesiac" liczy sie od razu po starcie (wczesniej przez godzine po wlaczeniu pokazywal 0).
          Historia na WWW ma strony po 60 wpisow ("starsze" / "nowsze") - osobe mozna przypisac kazdemu wydrukowi.
  - v5.1: FILAMENTLAGER - strona WWW http://k2-monitor.local/lager (po niemiecku): wszystkie szpule ze zdjeciem, marka,
          materialem, kolorem, waga, cena i miejscem (karta SD: /k2/lager.csv + zdjecia /k2/lager). Szpula tego samego
          koloru co w CFS / z tylu laczy sie sama - po druku gramy odejmuja sie tez w magazynie (zamiana szpul tego samego
          koloru tez dziala). Ponizej 150 g (do zmiany) -> lista "Nachkaufen" z materialem (PLA/PETG...) i informacja,
          czy jest zapas w magazynie; na ekranie strona CFS pokazuje czerwone "KUPIC: n". Kopia zapasowa zawiera magazyn.
  - v5.2: Lager: szpule w drukarce bez polaczenia mozna jednym klikiem "Verbinden" polaczyc z szpula, ktora juz jest w magazynie
          (kolor bierze z drukarki). W formularzu widac kod koloru (#rrggbb).
  - v5.3: Lager: "Kopieren" (nowa szpula z danymi innej) i "Mehrere Spulen auf einmal" (lista "Nazwa #kolor" - np. paczka 10 kolorow).
  - v5.8: QR-Etiketten: /lager/etiketten - naklejki z kodem QR do druku (na pudelka/szpule); po zeskanowaniu telefonem
          strona /s?id=N pokazuje szpule: material, kolor, ile zostalo, gdzie lezy
  - v5.7: Nowe wartosci startowe palety 1-24 (kody z tabeli od Adama); juz nauczone numery zostaja bez zmian
  - v5.6: Numery kolorow drukarki 1-24 (jak w palecie K2): strona /lager/farben (nauka kolorow ze slotu, tabela do wydruku),
          numer na kartach magazynu i wybor "Drucker-Farbe Nr" w formularzu szpuli
  - v5.5: POPRAWKA - szpule tego samego koloru, ale z innego materialu (np. czarny PLA i czarny PETG) to teraz
          dwie rozne szpule: osobny licznik gramow i magazyn laczy tylko ten sam material (wczesniej czarny PLA w slocie
          "przejmowal" czarny PETG z magazynu i nadpisywal mu gramy)
  - v5.4: Verlauf: dluga nazwa pliku lamie sie w kilku liniach, wiec kolumna "Kto/Wer" z imieniem nie ucieka za prawa krawedz.
*/

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <WebSocketsClient.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <SPI.h>
#include <FS.h>
#include <SD.h>
#include <time.h>
#include <PNGdec.h>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>

// ---------------- USTAWIENIA (mozesz tez zmienic potem na stronie WWW) ----------------
#define WIFI_NAZWA    "Wpisz nazwe internetu"
#define WIFI_HASLO    "Passwort"
#define DRUKARKA_IP   "192.168.178.160"  // Twoja K2-3401 - IP drukarki K2 (ekran drukarki: Einstellungen -> Netzwerk)
#define NAZWA_ESP     "k2-monitor"        // strona: http://k2-monitor.local albo IP z ekranu

#define PIN_GLOSNIK   26                 // zlacze SPEAK na plytce
#define LED_R 4                          // dioda RGB na plytce (swieci przy LOW)
#define LED_G 16
#define LED_B 17
#define SD_CS   5                        // karta SD na plytce (osobna szyna VSPI)
#define SD_SCK  18
#define SD_MISO 19
#define SD_MOSI 23
#define GT911_ADRES   0x5D               // dotyk nie dziala -> sprobuj 0x14
#define PANEL_OBROT   0                  // obraz w lustrze / do gory nogami -> sprobuj 1..7
#define KOLORY_ZAMIEN false              // czerwony i niebieski zamienione -> true
#define STRON 5                          // ile stron na ekranie

// typy na samej gorze - Arduino IDE dopisuje deklaracje funkcji przed pierwsza funkcja
enum Faza { F_BRAK, F_CZEKA, F_PRZYG, F_DRUK, F_PAUZA, F_STOP, F_GOTOWE };
struct Przycisk { int x, y, w, h; };
struct SlotCFS { bool jest; String typ, nazwa; uint32_t rgb; int proc; int stan; bool wybr; };
SlotCFS cfs[4], cfsZew;
struct LSpule { int id; String marke, mat, farbe, ort; uint32_t rgb; int netto; float rest; float preis; int slot; int fv; };   // szpula w Filamentlager (v5.1)

// ---------------- WYSWIETLACZ ----------------
class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7796 _panel;
  lgfx::Bus_SPI _bus;
  lgfx::Light_PWM _light;
  lgfx::Touch_GT911 _touch;
public:
  LGFX(void) {
    { auto cfg = _bus.config();
      cfg.spi_host = HSPI_HOST; cfg.spi_mode = 0;
      cfg.freq_write = 40000000; cfg.freq_read = 20000000;
      cfg.spi_3wire = false; cfg.use_lock = true; cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = 14; cfg.pin_mosi = 13; cfg.pin_miso = 12; cfg.pin_dc = 2;
      _bus.config(cfg); _panel.setBus(&_bus); }
    { auto cfg = _panel.config();
      cfg.pin_cs = 15; cfg.pin_rst = -1; cfg.pin_busy = -1;
      cfg.panel_width = 320; cfg.panel_height = 480;
      cfg.offset_x = 0; cfg.offset_y = 0; cfg.offset_rotation = PANEL_OBROT;
      cfg.readable = true; cfg.invert = false; cfg.rgb_order = KOLORY_ZAMIEN;
      cfg.dlen_16bit = false; cfg.bus_shared = false;
      _panel.config(cfg); }
    { auto cfg = _light.config();
      cfg.pin_bl = 27; cfg.invert = false; cfg.freq = 44100; cfg.pwm_channel = 7;
      _light.config(cfg); _panel.setLight(&_light); }
    { auto cfg = _touch.config();
      cfg.x_min = 0; cfg.x_max = 320; cfg.y_min = 0; cfg.y_max = 480;
      cfg.pin_int = 36; cfg.pin_rst = -1; cfg.bus_shared = false; cfg.offset_rotation = 0;   // jak w Twoim Test_Dotykowy (dziala)
      cfg.i2c_port = 0; cfg.i2c_addr = GT911_ADRES; cfg.pin_sda = 33; cfg.pin_scl = 32; cfg.freq = 400000;
      _touch.config(cfg); _panel.setTouch(&_touch); }
    setPanel(&_panel);
  }
};
LGFX tft;
LGFX_Sprite spr(&tft);
SPIClass sdSPI(VSPI);
bool sdOk = false;

// kolory
uint16_t C_TLO, C_PAS, C_TXT, C_SZARY, C_ZIEL, C_POM, C_CZER, C_NIEB, C_ZOLT, C_RAMKA;

// ---------------- DANE Z DRUKARKI ----------------
int wentKomory = -1;   // % wentylatora komory (caseFanPct)
float tDysza = NAN, tDyszaCel = NAN, tStol = NAN, tStolCel = NAN, tKomora = NAN;
int postep = -1, warstwa = -1, warstwWszystkich = -1, stan = -1, swiatlo = -1, pauzaFlag = 0;
long zostalo = -1, drukuje = -1, filMm = 0, startDrukarki = 0;
String plik = "";
unsigned long ostatnieDane = 0;
bool wsPolaczony = false;

WebSocketsClient ws;
// serwer WWW: Chrome otwiera "na zapas" polaczenie, przez ktore nic nie wysyla - zwykly WebServer czeka na nie
// do 5 s i w tym czasie nie obsluguje nikogo innego (strona laduje sie ~10 s). Tu takie puste polaczenie zamykamy szybko.
class SzybkiSerwer : public WebServer {
public:
  SzybkiSerwer(int port) : WebServer(port) {}
  void obsluz() {
    if (_currentStatus == HC_WAIT_READ && !_currentClient.available() && millis() - _statusChange > 500) {
      _currentClient.stop(); _currentClient = WiFiClient(); _currentStatus = HC_NONE;   // puste polaczenie - zamknij, obsluz nastepnego
    }
    handleClient();
  }
};
SzybkiSerwer server(80);
Preferences prefs;
String cfgSsid, cfgHaslo, cfgIp;
bool trybAP = false, dzwiekWl = true;
// ekran i dioda - zmieniasz na stronie WWW (Ustawienia), zapisane w pamieci ESP
int jasEkranu = 80;      // % jasnosci ekranu
bool obrot180 = false;   // ekran do gory nogami (kabel z drugiej strony) - strona WWW: Ustawienia -> Ekran i dioda
int jasDiody = 10;       // % jasnosci diody RGB, 0-100 (0 = wylaczona) - lepiej zmieniaj na stronie WWW
int wygasMin = 3;        // po ilu minutach bez dotyku ekran gasnie (0 = nigdy)
bool wygasDruk = true;   // gasnie tez w czasie druku
// automat wentylatora komory (Gehause Ventilator) - tylko w czasie druku
bool wkWl = true;        // automat wlaczony
int wkBaza = 60;         // % normalnie
int wkProg = 36;         // od tej temperatury komory (C) wentylator przyspiesza
int wkKrok = 10;         // o ile % wiecej na kazdy stopien powyzej progu
int wkMax = 100;         // najwiecej %
int wkWyl = 32;          // po druku: wylacz wentylator, gdy komora spadnie ponizej (C); 0 = nie ruszaj
unsigned long koniecDrukuMs = 0;
int wkOstCel = -1, wkNadpis = 0; unsigned long wkOstMs = 0;   // diagnostyka: co wyslalismy i ile razy drukarka zmienila z powrotem   // kiedy skonczyl sie ostatni druk (do wylaczenia wentylatora)
// koszty i szpula (strona WWW -> Ustawienia -> Koszty i szpula)
float cenaFil = 20.0;    // EUR za 1 kg filamentu
float gestosc = 1.24;    // g/cm3 (PLA 1,24 - PETG 1,27 - ABS 1,04)
float mocW = 150;        // srednia moc drukarki w czasie druku (W)
float cenaKwh = 0.35;    // EUR za 1 kWh
int szpulaWaga = 1000;   // ile g ma nowa szpula
int pustaSzpula = 200;   // ile g wazy pusta szpula (do liczenia % z wagi kuchennej) - "wlasna"
int taraSlot[5] = { -1, -1, -1, -1, -1 };   // [4] = uchwyt z tylu   // wybrana pusta szpula dla slotu (g), -1 = wlasna (pustaSzpula)
// puste szpule 1 kg - przyblizone wagi z internetu (najlepiej zwazyc wlasna)
const char* TARY = "[['Geeetech (plastik)',186],['Creality Hyper PLA (plastik)',215],['Creality zwykla (plastik)',145],['Sunlu nowa (plastik, dziurkowana)',130],['Sunlu stara (plastik, pelna)',200],"
  "['Janbex (plastik)',198],['Prusament (plastik)',200],['eSun (plastik)',220],['3DJake (plastik)',231],['Fiberlogy (plastik)',245],['Bambu Lab (wielorazowa)',250],['Anycubic (plastik + karton)',216],"
  "['Jayo (karton)',133],['Polymaker (karton)',140],['Elegoo (karton)',155],['Overture (karton)',160],['Formfutura (karton)',180]]";
float szpulaZost = 1000; // ile g zostalo na szpuli
int szpulaAlarm = 100;   // ostrzezenie ponizej tylu g
uint8_t jezWWW = 0;      // jezyk strony WWW: 0 polski, 1 niemiecki (ekran TFT zostaje po polsku)
#define TR(pl, de) (jezWWW ? (de) : (pl))

// alarm (dzwiek po skonczonym druku)
bool alarmAkt = false; unsigned long alarmStart = 0, alarmPisk = 0; String alarmTekst = "";
bool bylDruk = false;

// biezacy druk (zapis do historii)
bool jobAkt = false; long jobStart = 0; String jobPlik = ""; bool maloOstrz = false;
String ostatniDruk = "";   // krotki opis ostatniego zapisanego druku
// statystyki z historii (liczone z karty SD)
int mDruki = 0; long mSek = 0; float mGram = 0, mKoszt = 0;   // ten miesiac
int wDruki = 0; long wSek = 0; float wGram = 0, wKoszt = 0;   // wszystko

// ---------------- KTO DRUKUJE (Adam / Vera / Kevin) ----------------
const int OSOB = 4;
const char* OSOBY[OSOB] = { "Adam", "Vera", "Kevin", "Johann" };   // imiona - tu mozna je zmienic (ile ich jest = OSOB wyzej)
int osobaAkt = -1;   // kogo konto liczy sie teraz (-1 = nikt nie wybrany) - wybor na ekranie albo na stronie WWW
int osobaJob = -1;   // czyj jest biezacy druk (zapisze sie w historii)
// statystyki z historii na osobe: [0..2] = osoby, [3] = druki bez podpisu; M = ten miesiac, W = wszystko
float osMG[OSOB + 1], osMK[OSOB + 1], osWG[OSOB + 1], osWK[OSOB + 1]; int osMD[OSOB + 1], osWD[OSOB + 1];
uint16_t kolOsoby(int i) { return i == 0 ? C_NIEB : (i == 1 ? C_ZOLT : (i == 2 ? C_ZIEL : (uint16_t)(((180 & 0xF8) << 8) | ((120 & 0xFC) << 3) | (230 >> 3)))); }   // kolor na ekranie
const char* kolWWW(int i) { return i == 0 ? "#46a0e6" : (i == 1 ? "#e6c83c" : (i == 2 ? "#3fbf6a" : (i == 3 ? "#b47ae6" : "#8a9aa8"))); }   // kolor na stronie WWW
void ustawOsobe(int o) {
  if (o < 0 || o >= OSOB) o = -1;
  osobaAkt = o; prefs.putInt("osb", o);
  if (jobAkt) { osobaJob = o; prefs.putInt("jobO", o); }   // druk juz trwa - od teraz leci na te osobe
}

// wykres na ekranie: ostatnia godzina, co 30 s
const int WYK_N = 120;
float wykK[WYK_N]; int8_t wykW[WYK_N]; int wykIle = 0, wykPoz = 0;

// podglad wydruku (PNG z drukarki na karte SD)
String podgladPlik = ""; long podgladStart = -1; int podgladRaz = 0; int podgladWer = 0; int podgladProby = 0; unsigned long podgladCzas = 0;

int strona = 0;   // ktora strona ekranu
unsigned long czekaOd = 0;   // od kiedy drukarka "czeka" (koniec druku liczony po 60 s - np. przerwa przy zmianie koloru)
String krotkaNazwaZ(String p);

// ---------------- PROSTY CZYTNIK JSON (bez dodatkowej biblioteki) ----------------
// szuka "klucz": i zwraca wartosc (liczba albo liczba w cudzyslowie)
const char* jZnajdz(const char* s, const char* klucz) {
  char wz[40]; snprintf(wz, sizeof(wz), "\"%s\"", klucz);
  const char* p = s;
  while ((p = strstr(p, wz)) != NULL) {
    const char* q = p + strlen(wz);
    while (*q == ' ') q++;
    if (*q == ':') { q++; while (*q == ' ') q++; return q; }
    p = q;
  }
  return NULL;
}
bool jLiczba(const char* s, const char* klucz, float& out) {
  const char* q = jZnajdz(s, klucz); if (!q) return false;
  if (*q == '"') q++;
  if (!((*q >= '0' && *q <= '9') || *q == '-' || *q == '.')) return false;
  out = strtof(q, NULL); return true;
}
bool jInt(const char* s, const char* klucz, long& out) {
  const char* q = jZnajdz(s, klucz); if (!q) return false;
  if (*q == '"') q++;
  if (!((*q >= '0' && *q <= '9') || *q == '-' || *q == '.')) return false;
  out = lround(strtod(q, NULL)); return true;
}
bool jTekst(const char* s, const char* klucz, String& out) {
  const char* q = jZnajdz(s, klucz); if (!q || *q != '"') return false;
  q++; String r = "";
  while (*q && *q != '"') { if (*q == '\\' && q[1]) { q++; if (*q == 'u') { q += 4; r += '?'; } else r += *q; } else r += *q; q++; }
  out = r; return true;
}

// diagnoza polaczenia (strona WWW)
int diagZerw = 0, diagWifi = 0; unsigned long diagOstZerw = 0; String diagPowod = ""; uint32_t diagMinHeap = 0xFFFFFFFF;
void diagZerwanie(const char* powod) {
  diagZerw++; diagOstZerw = millis(); diagPowod = String(powod) + " (zasieg " + String(WiFi.RSSI()) + " dBm)";
  Serial.printf("Zerwane polaczenie: %s\n", diagPowod.c_str());
}
// ---------------- CFS (filamenty w 4 slotach) ----------------
// drukarka wysyla "boxsInfo" tylko na zapytanie: {"method":"get","params":{"boxsInfo":1}}
// materialBoxs: type 0 = CFS (4 sloty, temp, humidity), type 1 = szpula z tylu (1 slot)
void wyslij(const char* json);
bool zewByl = false;                      // w tym druku drukowalo z uchwytu z tylu
void lagerSync(); int lagerKaufenAnz();   // Filamentlager (nizej)
bool zewUzyty();
uint8_t cfsUzyte = 0;                     // ktore sloty byly w uzyciu w tym druku (bity 0-3)
bool cfsJest = false; float cfsTemp = NAN, cfsWilg = NAN; unsigned long cfsCzas = 0;
float cfsRecz[4] = { -1, -1, -1, -1 };   // ile zostalo (%) w slocie - z tabeli szpul po kolorze, -1 = nie wpisane (jak podaje drukarka)
float zewRecz = -1;                      // uchwyt z tylu: ile zostalo (%) - z tej samej tabeli szpul po kolorze
float cfsStare[4] = { -1, -1, -1, -1 };  // wartosci z v3.7 (zapisane po slocie) - przeniesione raz do tabeli
// tabela szpul: kolor -> ile zostalo (%); w pamieci ESP jako tekst "ffffff=15.0;000000=76.2"
const int SZP_N = 24;
struct Szpula { uint32_t rgb; float p; };
Szpula szp[SZP_N]; int nSzp = 0;
// v5.5: material -> numer (0 = nie wiadomo); klucz szpuli = kolor (24 bity) + material (gorne 8 bitow)
SlotCFS& slotN(int i) { return i < 4 ? cfs[i] : cfsZew; }
int matKod(String t) {
  t.toUpperCase(); t.trim(); if (!t.length()) return 0;
  if (t.indexOf("PETG") >= 0) return 2; if (t.indexOf("PCTG") >= 0) return 9; if (t.indexOf("PLA") >= 0) return 1;
  if (t.indexOf("ABS") >= 0) return 3; if (t.indexOf("ASA") >= 0) return 4; if (t.indexOf("TPU") >= 0) return 5;
  if (t.indexOf("PA") >= 0 || t.indexOf("NYLON") >= 0) return 6; if (t.indexOf("PC") >= 0) return 7; return 8;
}
bool matPasst(const String& a, const String& b) { int x = matKod(a), y = matKod(b); return !x || !y || x == y; }
uint32_t szpKlucz(uint32_t rgb, const String& mat) { return (rgb & 0xFFFFFF) | ((uint32_t)matKod(mat) << 24); }
uint32_t slotKlucz(int i) { const SlotCFS& s = slotN(i); return szpKlucz(s.rgb, s.typ); }
int szpZnajdz(uint32_t key) {
  for (int i = 0; i < nSzp; i++) if (szp[i].rgb == key) return i;
  // stary wpis (sam kolor, bez materialu, sprzed v5.5) - dostaje material przy pierwszym uzyciu
  if (key >> 24) for (int i = 0; i < nSzp; i++) if (szp[i].rgb == (key & 0xFFFFFF)) { szp[i].rgb = key; return i; }
  return -1;
}
void szpZapisz() {
  String t; char b[24];
  for (int i = 0; i < nSzp; i++) { snprintf(b, sizeof(b), "%lx=%.1f;", (unsigned long)szp[i].rgb, szp[i].p); t += b; }
  prefs.putString("cfsSz", t);
}
void szpUstaw(uint32_t rgb, float p) {   // p < 0: zapomnij te szpule
  int k = szpZnajdz(rgb);
  if (p < 0) { if (k >= 0) { for (int i = k; i < nSzp - 1; i++) szp[i] = szp[i + 1]; nSzp--; } return; }
  if (k < 0) {
    if (nSzp >= SZP_N) { for (int i = 0; i < nSzp - 1; i++) szp[i] = szp[i + 1]; nSzp--; }   // pelno - wypada najstarsza
    k = nSzp++; szp[k].rgb = rgb;
  }
  szp[k].p = p;
}
void szpWczytaj() {
  String t = prefs.getString("cfsSz", ""); nSzp = 0;
  const char* q = t.c_str();
  while (*q && nSzp < SZP_N) {
    unsigned long c; float p; int n = 0;
    if (sscanf(q, "%lx=%f;%n", &c, &p, &n) < 2 || n <= 0) break;
    szp[nSzp].rgb = c; szp[nSzp].p = p; nSzp++; q += n;
  }
}
// sloty -> procenty z tabeli (wolane po kazdym odczycie CFS i po zapisie na stronie)
void cfsPrzelicz() {
  bool zm = false;
  for (int i = 0; i < 4; i++) {
    bool jest = cfs[i].jest && cfs[i].stan != 0;
    if (jest && cfsStare[i] >= 0) { if (szpZnajdz(slotKlucz(i)) < 0) { szpUstaw(slotKlucz(i), cfsStare[i]); zm = true; } }
    int k = jest ? szpZnajdz(slotKlucz(i)) : -1;
    cfsRecz[i] = k >= 0 ? szp[k].p : -1;
  }
  // uchwyt z tylu - tez po kolorze; raz przenies stary licznik (jedna liczba) do tabeli dla obecnej szpuli
  bool zj = cfsZew.jest && cfsZew.stan != 0;
  if (zj && szpZnajdz(slotKlucz(4)) < 0 && !prefs.getBool("zMig", false) && szpulaWaga > 0) { szpUstaw(slotKlucz(4), constrain(szpulaZost / szpulaWaga * 100.0f, 0.0f, 100.0f)); zm = true; prefs.putBool("zMig", true); }
  { int k = zj ? szpZnajdz(slotKlucz(4)) : -1; zewRecz = k >= 0 ? szp[k].p : -1; }
  if (cfsStare[0] >= 0 || cfsStare[1] >= 0 || cfsStare[2] >= 0 || cfsStare[3] >= 0) {
    for (int i = 0; i < 4; i++) { cfsStare[i] = -1; prefs.remove(("cR" + String(i)).c_str()); }
  }
  if (zm) szpZapisz();
}
void zapytajCFS() { wyslij("{\"method\":\"get\",\"params\":{\"boxsInfo\":1}}"); }
// wskaznik za nawiasem zamykajacym obiekt/tablice zaczynajaca sie w p (pomija teksty w cudzyslowach)
const char* jKoniec(const char* p) {
  int d = 0; bool str = false;
  for (; *p; p++) {
    if (str) { if (*p == '\\' && p[1]) p++; else if (*p == '"') str = false; continue; }
    if (*p == '"') str = true;
    else if (*p == '{' || *p == '[') d++;
    else if (*p == '}' || *p == ']') { d--; if (d == 0) return p + 1; }
  }
  return NULL;
}
// kolor "#0RRGGBB" (cyfra wypelnienia + RRGGBB) albo "#RRGGBB" -> 0xRRGGBB (ostatnie 6 znakow)
uint32_t kolorHex(const String& c) {
  String h = c; h.replace("#", ""); h.trim();
  if (h.length() < 6) return 0x808080;
  h = h.substring(h.length() - 6);
  return (uint32_t)strtoul(h.c_str(), NULL, 16);
}
void czytajSlot(const String& m, SlotCFS& sl) {
  long l; String t;
  sl.jest = true;
  sl.typ = jTekst(m.c_str(), "type", t) ? t : String("");
  sl.nazwa = jTekst(m.c_str(), "name", t) ? t : String("");
  if (sl.nazwa == sl.typ) sl.nazwa = "";
  if (!sl.nazwa.length() && jTekst(m.c_str(), "vendor", t)) sl.nazwa = t;
  sl.rgb = jTekst(m.c_str(), "color", t) ? kolorHex(t) : 0x808080;
  sl.proc = jInt(m.c_str(), "percent", l) ? (int)l : -1;
  sl.stan = jInt(m.c_str(), "state", l) ? (int)l : 1;
  sl.wybr = jInt(m.c_str(), "selected", l) && l == 1;
}
void czytajCFS(const char* s) {
  const char* p = strstr(s, "\"materialBoxs\""); if (!p) return;
  p = strchr(p, '['); if (!p) return;
  const char* kon = jKoniec(p); if (!kon) return;
  for (int i = 0; i < 4; i++) cfs[i].jest = false;
  cfsZew.jest = false; bool znalazl = false;
  p++;
  while (p < kon) {
    const char* b0 = strchr(p, '{'); if (!b0 || b0 >= kon) break;
    const char* b1 = jKoniec(b0); if (!b1) break;
    String box(b0); box = box.substring(0, b1 - b0);
    // czesc "pudelka" bez tablicy materials (zeby "type"/"id" slotow nie mylily sie z pudelkiem)
    String gora = box, mat = "";
    int mi = box.indexOf("\"materials\"");
    if (mi >= 0) {
      int a = box.indexOf('[', mi);
      if (a >= 0) { const char* e = jKoniec(box.c_str() + a); if (e) { int z = e - box.c_str(); mat = box.substring(a, z); gora = box.substring(0, a) + "[]" + box.substring(z); } }
    }
    long typ = 0, id = 0; float f;
    jInt(gora.c_str(), "type", typ); jInt(gora.c_str(), "id", id);
    if (typ == 0) { znalazl = true; if (jLiczba(gora.c_str(), "temp", f)) cfsTemp = f; if (jLiczba(gora.c_str(), "humidity", f)) cfsWilg = f; }
    // sloty
    const char* q = mat.c_str(); const char* qk = q + mat.length();
    if (mat.length()) q++;
    int nr = 0;
    while (q < qk) {
      const char* m0 = strchr(q, '{'); if (!m0 || m0 >= qk) break;
      const char* m1 = jKoniec(m0); if (!m1) break;
      String m(m0); m = m.substring(0, m1 - m0);
      long sid = nr; jInt(m.c_str(), "id", sid);
      if (typ == 1) czytajSlot(m, cfsZew);
      else if (typ == 0 && id <= 1 && sid >= 0 && sid < 4) czytajSlot(m, cfs[sid]);   // pierwszy CFS (A-D)
      nr++; q = m1;
    }
    p = b1;
  }
  cfsJest = znalazl; cfsCzas = millis();
  if (znalazl) cfsPrzelicz();
  if (jobAkt) for (int i = 0; i < 4; i++) if (cfs[i].jest && cfs[i].wybr) cfsUzyte |= (1 << i);
  if (jobAkt && zewUzyty()) zewByl = true;
  lagerSync();
}
float gramy(long mm);
// 5. szpula: ile g zostalo (z odjetym trwajacym drukiem); kolor znany z drukarki -> z tabeli szpul, inaczej stary licznik; -1 = kolor nie wpisany
float gramy(long mm);
bool zewUzyty();
float zewGramy() {
  float odj = (zewUzyty() && jobAkt) ? gramy(filMm) : 0;
  if (cfsZew.jest && cfsZew.stan != 0) { if (zewRecz < 0) return -1; float z = zewRecz / 100.0f * szpulaWaga - odj; return z < 0 ? 0 : z; }
  float z = szpulaZost - odj; return z < 0 ? 0 : z;
}
// 5. szpula - uchwyt z tylu: w uzyciu, gdy drukarka ja zaznaczyla albo gdy drukuje, a zaden slot CFS nie jest zaznaczony
bool zewUzyty() {
  if (cfsZew.jest && cfsZew.wybr) return true;
  if (!jobAkt || !cfsJest) return false;
  for (int i = 0; i < 4; i++) if (cfs[i].jest && cfs[i].wybr) return false;
  return cfsUzyte == 0;
}
// ile zostalo w slocie (%) do pokazania: reczne (minus to, co zuzywa trwajacy druk jednym kolorem) albo z drukarki; -1 = nie wiadomo
float cfsProc(int i, bool& recz) {
  recz = cfsRecz[i] >= 0;
  if (!recz) return cfs[i].proc;
  float p = cfsRecz[i];
  if (jobAkt && cfsUzyte == (1 << i) && szpulaWaga > 0) p -= gramy(filMm) / szpulaWaga * 100.0f;
  return p < 0 ? 0 : p;
}
// szpula, z ktorej teraz drukuje: g zostalo (z odjetym trwajacym drukiem), -1 = nie wiadomo; opis = "1C" itp.
// druk kilkoma kolorami -> slot z najmniejsza iloscia; bez druku -> slot "w uzyciu"; bez CFS -> stary licznik
float szpulaTeraz(String& opis) {
  const char* lit[4] = { "1A", "1B", "1C", "1D" };
  opis = "";
  // po wlaczeniu (np. po braku pradu) drukarka jeszcze nie odpowiedziala o CFS - nie wiadomo, z ktorej szpuli drukuje:
  // "nie wiadomo" zamiast starego licznika (inaczej od razu "MALO" i alarm). Po 3 min bez odpowiedzi - stary licznik.
  if (!cfsCzas && millis() < 180000UL) return -1;
  if (cfsJest && !zewUzyty()) {
    uint8_t maska = 0;
    if (jobAkt && cfsUzyte) maska = cfsUzyte;
    else for (int i = 0; i < 4; i++) if (cfs[i].jest && cfs[i].wybr) maska |= (1 << i);
    float naj = -1;
    for (int i = 0; i < 4; i++) if ((maska & (1 << i)) && cfs[i].jest) {
      bool rz; float pr = cfsProc(i, rz); if (pr < 0) continue;
      float g = pr / 100.0f * szpulaWaga;
      if (naj < 0 || g < naj) { naj = g; opis = lit[i]; }
    }
    return naj;
  }
  if (zewUzyty()) opis = "tyl";
  if (cfsJest || cfsZew.jest) return zewGramy();
  float z = szpulaZost - (jobAkt ? gramy(filMm) : 0); return z < 0 ? 0 : z;
}

// ---------------- FILAMENTLAGER (v5.1) ----------------
// strona WWW /lager (po niemiecku): wszystkie szpule (tez te w szafie) ze zdjeciem, marka, materialem, kolorem, waga, cena, miejscem.
// Szpula z magazynu jest polaczona ze slotem CFS / uchwytem z tylu po KOLORZE z drukarki - K2 Monitor sam odejmuje gramy po druku.
// Ponizej lagAlarm g (domyslnie 150) szpula trafia na liste "Nachkaufen" (WWW i czerwony znaczek na stronie CFS ekranu).
// Karta SD: /k2/lager.csv (id;marke;material;farbe;rgb;netto;rest;preis;ort;slot;fotoWersja) + zdjecia /k2/lager/<id>.jpg
const int LAG_N = 60;
LSpule lag[LAG_N]; int nLag = 0, lagNext = 1;
int lagAlarm = 150;   // ponizej tylu g -> "Nachkaufen"
const char* LAG_SLOT[5] = { "1A", "1B", "1C", "1D", "hinten" };

String lagCzysc(String s, int maks) { s.replace(";", ","); s.replace("\n", " "); s.replace("\r", " "); s.trim(); if ((int)s.length() > maks) s = s.substring(0, maks); return s; }
int lagZnajdz(int id) { for (int i = 0; i < nLag; i++) if (lag[i].id == id) return i; return -1; }
void lagerSpeichern() {
  if (!sdOk) return;
  SD.remove("/k2/lager.tmp");
  File f = SD.open("/k2/lager.tmp", FILE_WRITE); if (!f) return;
  for (int i = 0; i < nLag; i++) {
    const LSpule& s = lag[i];
    f.printf("%d;%s;%s;%s;%06lx;%d;%.1f;%.2f;%s;%d;%d\n", s.id, s.marke.c_str(), s.mat.c_str(), s.farbe.c_str(), (unsigned long)s.rgb, s.netto, s.rest, s.preis, s.ort.c_str(), s.slot, s.fv);
  }
  f.close();
  SD.remove("/k2/lager.csv"); SD.rename("/k2/lager.tmp", "/k2/lager.csv");
}
bool lagerZeile(const String& l, LSpule& s) {   // jedna linia CSV -> szpula
  String c[11]; int n = 0, a = 0;
  for (int i = 0; i <= (int)l.length() && n < 11; i++) if (i == (int)l.length() || l[i] == ';') { c[n++] = l.substring(a, i); a = i + 1; }
  if (n < 11 || c[0].toInt() <= 0) return false;
  s.id = c[0].toInt(); s.marke = c[1]; s.mat = c[2]; s.farbe = c[3]; s.rgb = strtoul(c[4].c_str(), NULL, 16) & 0xFFFFFF;
  s.netto = c[5].toInt(); s.rest = c[6].toFloat(); s.preis = c[7].toFloat(); s.ort = c[8]; s.slot = c[9].toInt(); s.fv = c[10].toInt();
  if (s.slot < -1 || s.slot > 4) s.slot = -1;
  return true;
}
void lagerLaden() {
  nLag = 0; lagNext = 1;
  if (!sdOk) return;
  File f = SD.open("/k2/lager.csv", FILE_READ); if (!f) return;
  while (f.available() && nLag < LAG_N) {
    String l = f.readStringUntil('\n'); l.replace("\r", "");
    if (lagerZeile(l, lag[nLag])) { if (lag[nLag].id >= lagNext) lagNext = lag[nLag].id + 1; nLag++; }
  }
  f.close();
}
bool lagSlotJest(int s) { const SlotCFS& sl = slotN(s); return sl.jest && sl.stan != 0; }
// ile zostalo teraz (g) - polaczona ze slotem: z odjetym trwajacym drukiem
float lagRestLive(const LSpule& s) {
  if (s.slot >= 0 && s.slot < 4 && lagSlotJest(s.slot)) { bool rz; float p = cfsProc(s.slot, rz); if (rz && p >= 0) return p / 100.0f * szpulaWaga; }
  if (s.slot == 4 && lagSlotJest(4)) { float g = zewGramy(); if (g >= 0) return g; }
  return s.rest;
}
// polaczenie magazynu ze szpulami w drukarce (po kolorze). Nowo wlozona szpula -> jej "Rest" z magazynu idzie do licznika slotu
// (tak dziala tez zamiana szpul tego samego koloru); polaczona dalej -> magazyn bierze gramy z licznika slotu (odejmowane po druku)
void lagerSync() {
  if (!cfsCzas || !nLag) return;   // drukarka jeszcze nie podala, co jest w CFS
  bool zm = false, szZm = false;
  for (int s = 0; s < 5; s++) {
    if (s < 4 && !cfsJest) continue;
    bool jest = lagSlotJest(s); uint32_t rgb = slotN(s).rgb;
    int k = -1;
    for (int i = 0; i < nLag; i++) if (lag[i].slot == s) { if (jest && lag[i].rgb == rgb && matPasst(lag[i].mat, slotN(s).typ) && k < 0) k = i; else { lag[i].slot = -1; zm = true; } }
    if (!jest) continue;
    bool nowa = false;
    if (k < 0) {   // szukaj w magazynie szpuli tego koloru: najpierw ten sam material, potem napoczeta (najmniej, ale > 0 g)
      String typ = slotN(s).typ; typ.toUpperCase(); int best = -1, bestPkt = -1;
      for (int i = 0; i < nLag; i++) {
        if (lag[i].slot != -1 || lag[i].rgb != rgb || !matPasst(lag[i].mat, slotN(s).typ)) continue;   // v5.5: tylko ten sam material
        String m = lag[i].mat; m.toUpperCase();
        int pkt = (typ.length() && (m.indexOf(typ) >= 0 || typ.indexOf(m) >= 0) ? 4000 : 0) + (lag[i].rest >= 1 ? 2000 - (int)constrain(lag[i].rest, 0.0f, 1999.0f) : 0);
        if (pkt > bestPkt) { bestPkt = pkt; best = i; }
      }
      if (best >= 0) { k = best; lag[k].slot = s; zm = true; nowa = true; }
    }
    if (k < 0 || szpulaWaga <= 0) continue;
    uint32_t key = slotKlucz(s); int si = szpZnajdz(key);
    if (nowa || si < 0) { szpUstaw(key, constrain(lag[k].rest / szpulaWaga * 100.0f, 0.0f, 100.0f)); szZm = true; }
    else { float g = szp[si].p / 100.0f * szpulaWaga; if (fabsf(g - lag[k].rest) > 0.5f) { lag[k].rest = g; zm = true; } }
  }
  if (szZm) { szpZapisz(); cfsPrzelicz(); }
  if (zm) lagerSpeichern();
}
// ile szpul ponizej progu (do znaczka na ekranie)
int lagerKaufenAnz() { int n = 0; for (int i = 0; i < nLag; i++) if (lagRestLive(lag[i]) < lagAlarm) n++; return n; }

void czytajRamke(const char* s) {
  float f; long l;
  if (jLiczba(s, "nozzleTemp", f)) tDysza = f;
  if (jLiczba(s, "targetNozzleTemp", f)) tDyszaCel = f;
  if (jLiczba(s, "bedTemp0", f)) tStol = f;
  if (jLiczba(s, "targetBedTemp0", f)) tStolCel = f;
  if (jLiczba(s, "boxTemp", f)) tKomora = f;
  if (jInt(s, "caseFanPct", l)) wentKomory = l;
  if (jInt(s, "printProgress", l)) postep = l; else if (jInt(s, "dProgress", l)) postep = l;
  if (jInt(s, "printLeftTime", l)) zostalo = l;
  if (jInt(s, "printJobTime", l)) drukuje = l;
  if (jInt(s, "layer", l)) warstwa = l;
  if (jInt(s, "TotalLayer", l)) warstwWszystkich = l;
  if (jInt(s, "state", l)) stan = l;
  if (jInt(s, "lightSw", l)) swiatlo = l;
  if (jInt(s, "pause", l)) pauzaFlag = l;
  if (jInt(s, "usedMaterialLength", l)) filMm = l;          // mm filamentu zuzyte w tym druku
  if (jInt(s, "printStartTime", l)) startDrukarki = l;      // kiedy druk sie zaczal (sekundy od 1970)
  String t; if (jTekst(s, "printFileName", t)) plik = t;
  ostatnieDane = millis();
}

// ---------------- STAN DRUKU ----------------
Faza faza() {
  if (!wsPolaczony || millis() - ostatnieDane > 40000) return F_BRAK;
  if (stan == 5 || (pauzaFlag && stan != 4)) return F_PAUZA;
  if (stan == 1) {   // K2 po skonczonym druku potrafi znowu podac state 1 (100 %, czasy 0, grzanie wylaczone)
    if (postep >= 100 && zostalo <= 0) return F_GOTOWE;
    return F_DRUK;
  }
  if (stan == 4) return F_STOP;
  if (stan == 2 || (postep >= 100 && plik.length())) return F_GOTOWE;
  if ((stan == 0 || stan == 7 || stan == 9) && plik.length() && postep <= 0) return F_PRZYG;   // grzanie, poziomowanie przed startem
  return F_CZEKA;
}
const char* fazaTekst(Faza f) {
  switch (f) {
    case F_BRAK: return "BRAK POLACZENIA"; case F_CZEKA: return "CZEKA"; case F_PRZYG: return "PRZYGOTOWANIE";
    case F_DRUK: return "DRUKUJE"; case F_PAUZA: return "PAUZA"; case F_STOP: return "ZATRZYMANY"; default: return "GOTOWE";
  }
}
uint16_t fazaKolor(Faza f) {
  switch (f) { case F_DRUK: return C_ZIEL; case F_PAUZA: return C_POM; case F_STOP: return C_CZER; case F_GOTOWE: return C_NIEB; case F_PRZYG: return C_ZOLT; default: return C_SZARY; }
}

// ---------------- KOMENDY DO DRUKARKI ----------------
void wyslij(const char* json) { if (wsPolaczony) ws.sendTXT(json); }
void wyslijPauza(bool p) { wyslij(p ? "{\"method\":\"set\",\"params\":{\"pause\":1}}" : "{\"method\":\"set\",\"params\":{\"pause\":0}}"); }
void wyslijStop() { wyslij("{\"method\":\"set\",\"params\":{\"stop\":1}}"); }
void wyslijSwiatlo(bool w) { wyslij(w ? "{\"method\":\"set\",\"params\":{\"lightSw\":1}}" : "{\"method\":\"set\",\"params\":{\"lightSw\":0}}"); }
void zapytaj() { wyslij("{\"method\":\"get\",\"params\":{\"ReqPrinterPara\":1}}"); }
unsigned long cfsPytaj = 0;

void wsZdarzenie(WStype_t typ, uint8_t* dane, size_t dl) {
  if (typ == WStype_CONNECTED) { wsPolaczony = true; ostatnieDane = millis(); zapytaj(); cfsPytaj = millis() - 58000; }   // CFS za 2 s
  else if (typ == WStype_DISCONNECTED) { if (wsPolaczony) diagZerwanie("drukarka zamknela polaczenie"); wsPolaczony = false; }
  else if (typ == WStype_TEXT) {
    if (dl == 2 && dane[0] == 'o' && dane[1] == 'k') return;
    const char* s = (const char*)dane;   // biblioteka konczy tekst znakiem 0
    if (strstr(s, "heart_beat")) { ws.sendTXT("ok"); ostatnieDane = millis(); return; }
    if (strstr(s, "\"boxsInfo\"")) { czytajCFS(s); ostatnieDane = millis(); return; }   // osobno - "state"/"type" slotow to nie stan drukarki
    czytajRamke(s);
  }
}

// ---------------- GLOSNIK ----------------
const int KANAL_TON = 2;
void ton(int hz) { if (hz > 0) ledcWriteTone(KANAL_TON, hz); else ledcWrite(KANAL_TON, 0); }
void piskKrotki() { if (!dzwiekWl) return; ton(2400); delay(60); ton(0); }
// melodyjka bez blokowania: kilka tonow co 120 ms
int melKrok = -1; unsigned long melCzas = 0;
const int MEL[] = { 1568, 0, 1976, 0, 2349, 0, 2349, 0, 0 };
void melodiaStart() { if (dzwiekWl) { melKrok = 0; melCzas = 0; } }
void melodiaPetla() {
  if (melKrok < 0 || millis() - melCzas < 120) return;
  melCzas = millis();
  if (melKrok >= (int)(sizeof(MEL) / sizeof(MEL[0]))) { ton(0); melKrok = -1; return; }
  ton(MEL[melKrok++]);
}
void alarmWlacz(const String& t) { alarmAkt = true; alarmStart = millis(); alarmPisk = 0; alarmTekst = t; }
void alarmWylacz() { alarmAkt = false; ton(0); melKrok = -1; }

// ---------------- DIODA RGB ----------------
// zielona = drukuje, pomaranczowa = pauza, pomaranczowa miga = grzanie/przygotowanie,
// niebieska miga = alarm (druk gotowy), czerwona = zatrzymany, zgaszona = czeka / brak polaczenia
const int KAN_R = 3, KAN_G = 4, KAN_B = 5;   // kanaly PWM diody (7 = podswietlenie, 2 = glosnik)
void dioda(bool r, bool g, bool b) {
  float q = jasDiody / 100.0f; int d = jasDiody <= 0 ? 0 : (int)(4095.0f * q * q * q); if (jasDiody > 0 && d < 1) d = 1;   // 12 bit, krzywa "na oko"
  ledcWrite(KAN_R, 4095 - (r ? d : 0)); ledcWrite(KAN_G, 4095 - (g ? d : 0)); ledcWrite(KAN_B, 4095 - (b ? d : 0));   // dioda swieci przy LOW
}
int diodaOst = -1;   // -1 = narysuj od nowa (np. po zmianie jasnosci)
void diodaPetla(Faza f) {
  static unsigned long t = 0;
  if (millis() - t < 200) return; t = millis();
  bool miga = (millis() / 500) % 2;
  int k;   // r g b jako bity
  if (alarmAkt) k = miga ? 1 : 0;
  else switch (f) {
    case F_DRUK: k = 2; break;
    case F_PAUZA: k = 6; break;
    case F_PRZYG: k = miga ? 6 : 0; break;
    case F_STOP: k = 4; break;
    case F_GOTOWE: k = 1; break;
    default: k = 0;
  }
  if (k != diodaOst) { diodaOst = k; dioda(k & 4, k & 2, k & 1); }
}

// ---------------- AUTOMAT WENTYLATORA KOMORY ----------------
// normalnie wkBaza %, powyzej wkProg C co stopien +wkKrok %, najwyzej wkMax %; od 40 C zawsze 100 %
int wkCel() {
  if (isnan(tKomora)) return wkBaza;
  int c = wkBaza;
  if (tKomora > wkProg) c = wkBaza + (int)((tKomora - wkProg) * wkKrok + 0.5f);
  if (c > wkMax) c = wkMax;
  if (tKomora >= 40) c = 100;
  return constrain(c, 0, 100);
}
void wentylatorPetla(Faza f) {
  static unsigned long t = 0;
  if (!wkWl || !wsPolaczony) return;
  // tylko gdy naprawde drukuje (warstwa >= 1) - w czasie przygotowania (czyszczenie dyszy, pomiar stolu) NIC nie wysylamy
  bool druk = (f == F_DRUK || f == F_PAUZA) && warstwa >= 1 && postep >= 1;
  // po druku (najwyzej 2 h): chlodzi dalej normalnie, a gdy komora < wkWyl - wylacza wentylator
  bool poDruku = !druk && koniecDrukuMs && millis() - koniecDrukuMs < 7200000UL && f != F_PRZYG;
  if (!druk && !poDruku) return;
  if (millis() - t < 15000) return; t = millis();
  int cel = wkCel();
  if (poDruku) {
    if (wkWyl <= 0) { koniecDrukuMs = 0; return; }
    if (isnan(tKomora) || tKomora >= wkWyl) return;   // jeszcze cieplo - zostaje jak jest
    cel = 0;
    if (wentKomory == 0) { koniecDrukuMs = 0; return; }   // juz wylaczony - koniec pilnowania
  }
  if (wentKomory >= 0 && abs(wentKomory - cel) < 3) return;   // juz dobrze
  if (wkOstCel == cel && millis() - wkOstMs < 30000) return;   // dopiero wyslane - poczekaj na odpowiedz drukarki
  if (wkOstCel == cel && wkOstMs) wkNadpis++;                   // wyslalismy to samo, a drukarka znowu ma inaczej
  wkOstCel = cel; wkOstMs = millis();
  char b[96]; snprintf(b, sizeof(b), "{\"method\":\"set\",\"params\":{\"gcodeCmd\":\"M106 P1 S%d\"}}", (cel * 255 + 50) / 100);
  wyslij(b);
  Serial.printf("Wentylator komory: %d%% (komora %.1f C)\n", cel, tKomora);
}

// ---------------- KOSZTY ----------------
float gramy(long mm) { return mm * 2.40528f / 1000.0f * gestosc; }                    // filament 1,75 mm: 2,405 mm3 na 1 mm
float kosztFil(float g) { return g / 1000.0f * cenaFil; }
float kosztPrad(long sek) { return sek / 3600.0f * mocW / 1000.0f * cenaKwh; }
String euro(float v) { String s = String(v, 2); s.replace(".", ","); return s + " EUR"; }
String kg(float g) { if (g < 1000) return String((int)lroundf(g)) + " g"; String s = String(g / 1000.0f, 2); s.replace(".", ","); return s + " kg"; }
String godz(long s) { char b[16]; snprintf(b, sizeof(b), "%ld:%02ld h", s / 3600, (s % 3600) / 60); return String(b); }
// ile gramow wyjdzie na caly druk (z postepu)
float gramySzac() {   // od 10 %: ulamek z czasu (drukuje / (drukuje + zostalo)) - pierwsze warstwy mylily szacunek z procentow
  if (postep < 10 || filMm <= 0) return -1;
  float u = (drukuje > 0 && zostalo >= 0) ? (float)drukuje / (drukuje + zostalo) : postep / 100.0f;
  if (u < 0.05f) return -1;
  return gramy(filMm) / u;
}

// ---------------- KARTA SD: HISTORIA I WYKRESY ----------------
// /k2/historia.csv : start;koniec;wynik;czas_s;filament_mm;gramy;koszt;nazwa
// /k2/temp_akt.csv : czas;komora;dysza;stol;wentylator  (w czasie druku, co minute)
// /k2/t_<start>.csv: to samo po skonczonym druku
// /k2/podglad.png  : obrazek biezacego druku
bool czasOk() { return time(NULL) > 1700000000; }

bool statZCzasem = false;   // statystyki liczone juz ze znana data (po starcie zegar jest gotowy dopiero po chwili)
void liczStatystyki() {
  statZCzasem = time(NULL) > 1700000000;
  mDruki = 0; mSek = 0; mGram = 0; mKoszt = 0; wDruki = 0; wSek = 0; wGram = 0; wKoszt = 0;
  for (int i = 0; i <= OSOB; i++) { osMG[i] = osMK[i] = osWG[i] = osWK[i] = 0; osMD[i] = osWD[i] = 0; }
  if (!sdOk) return;
  File f = SD.open("/k2/historia.csv", FILE_READ); if (!f) return;
  time_t teraz = time(NULL); struct tm tn; localtime_r(&teraz, &tn);
  while (f.available()) {
    String l = f.readStringUntil('\n'); if (l.length() < 10) continue;
    long st = 0, sek = 0; float g = 0, k = 0; int n = 0, p = 0; String os = "";
    for (int i = 0; i <= (int)l.length() && n < 9; i++) {
      if (i == (int)l.length() || l[i] == ';') {
        String c = l.substring(p, i);
        if (n == 0) st = c.toInt(); else if (n == 3) sek = c.toInt(); else if (n == 5) g = c.toFloat(); else if (n == 6) k = c.toFloat(); else if (n == 8) { os = c; os.trim(); }
        n++; p = i + 1;
      }
    }
    wDruki++; wSek += sek; wGram += g; wKoszt += k;
    int oi = OSOB; for (int q = 0; q < OSOB; q++) if (os == OSOBY[q]) oi = q;   // czyj to byl druk
    osWD[oi]++; osWG[oi] += g; osWK[oi] += k;
    time_t ts = st; struct tm t; localtime_r(&ts, &t);
    if (t.tm_year == tn.tm_year && t.tm_mon == tn.tm_mon) { mDruki++; mSek += sek; mGram += g; mKoszt += k; osMD[oi]++; osMG[oi] += g; osMK[oi] += k; }
  }
  f.close();
}

void zapiszPrefsJob() { prefs.putBool("jobA", jobAkt); prefs.putLong("jobS", jobStart); prefs.putString("jobP", jobPlik); }

long ostS = 0; String ostP = "";   // ostatni zapisany druk (start + plik)
void startDruku() {
  long st = startDrukarki > 1700000000 ? startDrukarki : (czasOk() ? (long)time(NULL) - (drukuje > 0 ? drukuje : 0) : 0);
  // ten druk jest juz w historii (K2 po koncu potrafi na chwile znowu zglosic "drukuje") - nie zaczynaj drugi raz
  if (st > 0 && st == ostS && plik == ostP) return;
  jobAkt = true; maloOstrz = false;
  cfsUzyte = 0; for (int i = 0; i < 4; i++) if (cfs[i].jest && cfs[i].wybr) cfsUzyte |= (1 << i);
  // ESP wlaczony w trakcie druku? jesli to ten sam druk co zapisany - dalej ten sam plik z temperaturami
  bool tenSam = prefs.getBool("jobA", false) && prefs.getString("jobP", "") == plik && labs(prefs.getLong("jobS", 0) - st) < 300;
  if (tenSam) st = prefs.getLong("jobS", st);
  else if (sdOk) SD.remove("/k2/temp_akt.csv");
  jobStart = st; jobPlik = plik;
  zapiszPrefsJob();
  osobaJob = tenSam ? prefs.getInt("jobO", osobaAkt) : osobaAkt; prefs.putInt("jobO", osobaJob);   // czyj to druk - ta osoba, ktora jest teraz wybrana
  podgladProby = 0; podgladCzas = 0; podgladRaz = 0;
  Serial.printf("Start druku: %s (%ld)\n", plik.c_str(), jobStart);
}

void koniecDruku(bool ok) {
  ostS = jobStart; ostP = jobPlik; prefs.putLong("ostS", ostS); prefs.putString("ostP", ostP);   // zapamietaj - drugi raz tego samego druku nie zapisze
  long kon = czasOk() ? (long)time(NULL) : 0;
  long czas = drukuje > 0 ? drukuje : (jobStart > 0 && kon > 0 ? kon - jobStart : 0);
  float g = gramy(filMm), k = kosztFil(g) + kosztPrad(czas);
  // slot CFS: druk jednym kolorem -> odejmij zuzyty filament od recznie wpisanego "zostalo"
  for (int i = 0; i < 4; i++) if (cfsUzyte == (1 << i) && cfsRecz[i] >= 0 && szpulaWaga > 0) {
    cfsRecz[i] -= g / szpulaWaga * 100.0f; if (cfsRecz[i] < 0) cfsRecz[i] = 0;
    szpUstaw(slotKlucz(i), cfsRecz[i]); szpZapisz();
  }
  cfsUzyte = 0;
  String nazwa = krotkaNazwaZ(jobPlik); nazwa.replace(";", ",");
  if (sdOk) {
    File f = SD.open("/k2/historia.csv", FILE_APPEND);
    if (f) { f.printf("%ld;%ld;%s;%ld;%ld;%.1f;%.2f;%s;%s\n", jobStart, kon, ok ? "OK" : "STOP", czas, filMm, g, k, nazwa.c_str(), (osobaJob >= 0 && osobaJob < OSOB) ? OSOBY[osobaJob] : ""); f.close(); }
    String cel = "/k2/t_" + String(jobStart) + ".csv";
    if (SD.exists("/k2/temp_akt.csv")) { SD.remove(cel); SD.rename("/k2/temp_akt.csv", cel); }
  }
  // licznik uchwytu z tylu: tylko gdy drukowalo z tylu (albo drukarka nie ma CFS)
  if (zewByl && cfsZew.jest && zewRecz >= 0 && szpulaWaga > 0) { zewRecz -= g / szpulaWaga * 100.0f; if (zewRecz < 0) zewRecz = 0; szpUstaw(slotKlucz(4), zewRecz); szpZapisz(); }
  else if (zewByl || !cfsJest) { szpulaZost -= g; if (szpulaZost < 0) szpulaZost = 0; prefs.putFloat("szZ", szpulaZost); }
  zewByl = false;
  ostatniDruk = nazwa + ": " + kg(g) + ", " + euro(k) + (ok ? "" : " (przerwany)") + ((osobaJob >= 0 && osobaJob < OSOB) ? String(" - ") + OSOBY[osobaJob] : String(""));
  prefs.putString("ostD", ostatniDruk);
  jobAkt = false; zapiszPrefsJob(); koniecDrukuMs = millis(); if (!koniecDrukuMs) koniecDrukuMs = 1;
  osobaAkt = -1; osobaJob = -1; prefs.putInt("osb", -1); prefs.putInt("jobO", -1);   // po druku nikt nie jest wybrany - przy nastepnym druku wybierz znowu
  lagerSync();
  liczStatystyki();
  Serial.println("Koniec druku: " + ostatniDruk);
}

void logTemperatur() {   // co minute w czasie druku
  if (!sdOk || !jobAkt) return;
  File f = SD.open("/k2/temp_akt.csv", FILE_APPEND); if (!f) return;
  f.printf("%ld;%.1f;%.1f;%.1f;%d\n", czasOk() ? (long)time(NULL) : (long)(millis() / 1000), isnan(tKomora) ? 0.0f : tKomora, isnan(tDysza) ? 0.0f : tDysza, isnan(tStol) ? 0.0f : tStol, wentKomory);
  f.close();
}

void wykresDodaj() {   // co 30 s do wykresu na ekranie
  wykK[wykPoz] = tKomora; wykW[wykPoz] = (int8_t)constrain(wentKomory, -1, 100);
  wykPoz = (wykPoz + 1) % WYK_N; if (wykIle < WYK_N) wykIle++;
}

// ---------------- PODGLAD WYDRUKU (PNG z drukarki) ----------------
bool pobierzPodglad() {
  if (!sdOk || !cfgIp.length()) return false;
  WiFiClient cl; WiFiClientSecure scl; HTTPClient http;
  http.setTimeout(5000);
  String sciezka = "/downloads/original/current_print_image.png";
  int kod = -1;
  if (http.begin(cl, "http://" + cfgIp + sciezka)) { kod = http.GET(); if (kod != 200) http.end(); }
  if (kod != 200) {   // niektore drukarki tylko https
    scl.setInsecure();
    if (http.begin(scl, "https://" + cfgIp + sciezka)) { kod = http.GET(); if (kod != 200) http.end(); }
  }
  if (kod != 200) { Serial.printf("Podglad: blad %d\n", kod); return false; }
  File f = SD.open("/k2/podglad.png", FILE_WRITE);
  if (!f) { http.end(); return false; }
  int n = http.writeToStream(&f);
  f.close(); http.end();
  Serial.printf("Podglad: %d bajtow\n", n);
  return n > 100;
}
// kopia pliku na karcie (obrazek kazdego druku zostaje: /k2/p_<start>.png)
bool kopiujPlik(const String& z, const String& doP) {
  File a = SD.open(z, FILE_READ); if (!a) return false;
  File b = SD.open(doP, FILE_WRITE); if (!b) { a.close(); return false; }
  uint8_t buf[512]; size_t n;
  while ((n = a.read(buf, sizeof(buf))) > 0) b.write(buf, n);
  a.close(); b.close(); return true;
}
// wymiary PNG (naglowek IHDR)
bool pngWymiary(const char* p, int& w, int& h) {
  File f = SD.open(p, FILE_READ); if (!f) return false;
  uint8_t b[24]; bool ok = f.read(b, 24) == 24; f.close();
  if (!ok || b[1] != 'P' || b[2] != 'N' || b[3] != 'G') return false;
  w = (b[16] << 24) | (b[17] << 16) | (b[18] << 8) | b[19];
  h = (b[20] << 24) | (b[21] << 16) | (b[22] << 8) | b[23];
  return w > 0 && h > 0;
}
// podglad nalezy do biezacego druku (ten sam plik I ten sam start)
bool podgladAkt() { return sdOk && podgladWer > 0 && podgladPlik == plik && podgladStart == jobStart; }
void podgladPetla() {
  if (!jobAkt || !sdOk || plik.length() == 0) return;
  bool nowy = !(podgladPlik == plik && podgladStart == jobStart);
  if (nowy) podgladRaz = 0;
  if (!nowy && podgladRaz >= 2) return;                                   // juz pobrany 2 razy
  if (!nowy && millis() - podgladCzas < 120000) return;                   // drugi raz po 2 min
  if (nowy && (podgladProby >= 6 || millis() - podgladCzas < 30000)) return;
  podgladCzas = millis(); if (nowy) podgladProby++;
  if (pobierzPodglad()) {
    podgladPlik = plik; podgladStart = jobStart; podgladRaz++; podgladWer++;
    if (jobStart > 0) kopiujPlik("/k2/podglad.png", "/k2/p_" + String(jobStart) + ".png");
  } else if (!nowy) podgladRaz = 2;                                       // drugi raz nie wyszedl - zostaw pierwszy
}

// rysowanie PNG z karty SD (PNGdec), zmniejszone do kwadratu bok x bok, przezroczyste tlo = kolor ramki
File pngPlik; int pngX0, pngY0, pngOutW, pngOutH, pngW, pngH; uint16_t pngLinia[480], pngWyj[300];
void* pngOtworz(const char* n, int32_t* rozm) { pngPlik = SD.open(n, FILE_READ); if (!pngPlik) return NULL; *rozm = pngPlik.size(); return &pngPlik; }
void pngZamknij(void* h) { if (pngPlik) pngPlik.close(); }
int32_t pngCzytaj(PNGFILE* h, uint8_t* b, int32_t n) { return pngPlik.read(b, n); }
int32_t pngSzukaj(PNGFILE* h, int32_t poz) { return pngPlik.seek(poz) ? poz : -1; }
PNG* pngDek = NULL;
int pngRysujLinie(PNGDRAW* d) {
  int y0 = (int)((long)d->y * pngOutH / pngH), y1 = (int)((long)(d->y + 1) * pngOutH / pngH);
  if (y1 <= y0) return 1;   // ta linia wypada przy zmniejszaniu
  int w = d->iWidth > 480 ? 480 : d->iWidth;
  pngDek->getLineAsRGB565(d, pngLinia, PNG_RGB565_LITTLE_ENDIAN, 0x352A1F);   // tlo = C_PAS (31,42,53) jako 0xBBGGRR
  for (int x = 0; x < pngOutW; x++) pngWyj[x] = pngLinia[(long)x * w / pngOutW];
  for (int y = y0; y < y1; y++) tft.pushImage(pngX0, pngY0 + y, pngOutW, 1, (lgfx::rgb565_t*)pngWyj);
  return 1;
}
bool rysujPng(const char* sciezka, int x, int y, int bok) {
  pngDek = new PNG(); if (!pngDek) return false;
  bool ok = false;
  if (pngDek->open(sciezka, pngOtworz, pngZamknij, pngCzytaj, pngSzukaj, pngRysujLinie) == PNG_SUCCESS) {
    pngW = pngDek->getWidth(); pngH = pngDek->getHeight();
    float sk = min((float)bok / pngW, (float)bok / pngH); if (sk > 1) sk = 1;
    pngOutW = constrain((int)(pngW * sk), 1, 300); pngOutH = constrain((int)(pngH * sk), 1, 300);
    pngX0 = x + (bok - pngOutW) / 2; pngY0 = y + (bok - pngOutH) / 2;
    ok = pngW <= 480 && pngDek->decode(NULL, 0) == PNG_SUCCESS;
    pngDek->close();
  }
  delete pngDek; pngDek = NULL;
  return ok;
}

// ---------------- RYSOWANIE ----------------
String fmtCzas(long s) {
  if (s < 0) return "--:--";
  long h = s / 3600, m = (s % 3600) / 60;
  char b[16]; snprintf(b, sizeof(b), "%ld:%02ld", h, m); return String(b);
}
String fmtTemp(float t) { if (isnan(t)) return "--"; return String((int)lroundf(t)); }
String krotkaNazwaZ(String p) {
  int i = p.lastIndexOf('/'); if (i >= 0) p = p.substring(i + 1);
  if (p.endsWith(".gcode")) p = p.substring(0, p.length() - 6);
  String r = ""; for (unsigned k = 0; k < p.length(); k++) { char c = p[k]; r += (c >= 32 && c < 127) ? c : '_'; }
  return r;
}
String godzinaKonca() {
  struct tm tmv; Faza f = faza();
  if (!(f == F_DRUK || f == F_PAUZA || f == F_PRZYG) || zostalo <= 0 || !getLocalTime(&tmv, 0)) return "--:--";
  time_t t = time(NULL) + zostalo; struct tm k; localtime_r(&t, &k); char b[8]; strftime(b, sizeof(b), "%H:%M", &k); return String(b);
}

// kazdy fragment ekranu rysuje sie tylko gdy cos sie zmienilo (bez migania)
const int PODPISY = 24;
String podpis[PODPISY];
bool zmiana(int i, const String& s) { if (podpis[i] == s) return false; podpis[i] = s; return true; }
void wyczyscPodpisy() { for (int i = 1; i < PODPISY; i++) podpis[i] = ""; }

void panel(int w, int h) { spr.setColorDepth(16); spr.createSprite(w, h); spr.fillSprite(C_TLO); }
void panelWyslij(int x, int y) { spr.pushSprite(x, y); spr.deleteSprite(); }
String przytnij(String t, int szer) { String o = t; while (t.length() > 3 && spr.textWidth(t) > szer) t = t.substring(0, t.length() - 1); if (t != o) t += "..."; return t; }

// przyciski na dole (strona 1)
Przycisk B_PAUZA = { 6, 268, 150, 46 }, B_STOP = { 162, 268, 110, 46 }, B_SWIATLO = { 278, 268, 110, 46 }, B_DZWIEK = { 394, 268, 80, 46 };
bool stopPytanie = false; unsigned long stopCzas = 0;
bool osobaPytanie = false; unsigned long osobaCzas = 0;   // okno "Kto drukuje?"
Przycisk B_OSOBA = { 330, 44, 150, 36 };   // prawy gorny rog strony Druk - dotkniecie otwiera wybor osoby
Przycisk B_OS[OSOB] = { { 23, 134, 104, 60 }, { 133, 134, 104, 60 }, { 243, 134, 104, 60 }, { 353, 134, 104, 60 } }, B_OS_NIKT = { 28, 206, 200, 48 }, B_OS_ANULUJ = { 252, 206, 200, 48 };
Przycisk B_NIE = { 30, 196, 200, 56 }, B_TAK = { 250, 196, 200, 56 };   // okno "Zatrzymac druk?"

void rysujPrzycisk(Przycisk b, const char* t, uint16_t kol, bool akt) {
  panel(b.w, b.h);
  spr.fillRoundRect(0, 0, b.w, b.h, 8, akt ? kol : C_PAS);
  spr.drawRoundRect(0, 0, b.w, b.h, 8, akt ? kol : C_RAMKA);
  spr.setFont(&fonts::FreeSansBold12pt7b); spr.setTextDatum(textdatum_t::middle_center);
  spr.setTextColor(akt ? C_TLO : C_SZARY);
  spr.drawString(t, b.w / 2, b.h / 2 + 1);
  panelWyslij(b.x, b.y);
}

// wiersz tekstu: etykieta szara, wartosc jasna (strona Koszty)
void wiersz(int idx, int y, const String& et, const String& wart, uint16_t kol) {
  if (!zmiana(idx, et + wart + String(kol))) return;
  panel(470, 34);
  spr.setFont(&fonts::FreeSans9pt7b); spr.setTextDatum(textdatum_t::middle_left); spr.setTextColor(C_SZARY);
  spr.drawString(et, 6, 17);
  int wolne = 458 - (et.length() ? spr.textWidth(et) + 14 : 0);   // miejsce na wartosc obok etykiety
  spr.setFont(&fonts::FreeSansBold12pt7b); spr.setTextDatum(textdatum_t::middle_right); spr.setTextColor(kol);
  spr.drawString(przytnij(wart, wolne), 464, 17);
  panelWyslij(5, y);
}
void naglowekStrony(int idx, int y, const String& t) {
  if (!zmiana(idx, t)) return;
  panel(470, 26);
  spr.setFont(&fonts::FreeSansBold9pt7b); spr.setTextDatum(textdatum_t::middle_left); spr.setTextColor(C_POM);
  spr.drawString(t, 6, 13); spr.drawFastHLine(6, 24, 458, C_RAMKA);
  panelWyslij(5, y);
}

void rysujPasek(Faza f) {   // pasek u gory - na kazdej stronie
  struct tm tmv; char zeg[8] = "--:--";
  if (getLocalTime(&tmv, 0)) strftime(zeg, sizeof(zeg), "%H:%M", &tmv);
  String szOp; float szG = szpulaTeraz(szOp); bool malo = szG >= 0 && szG < szpulaAlarm;
  int kreski = 0;   // zasieg WiFi jak w telefonie: 0-4 kreski
  if (WiFi.status() == WL_CONNECTED) { long r = WiFi.RSSI(); kreski = r > -55 ? 4 : r > -65 ? 3 : r > -75 ? 2 : r > -85 ? 1 : 0; } else kreski = -1;
  String s = String(fazaTekst(f)) + zeg + String(kreski) + String(strona) + String(malo);
  if (!zmiana(0, s)) return;
  panel(480, 44); spr.fillSprite(C_PAS);
  spr.setFont(&fonts::FreeSansBold12pt7b); spr.setTextDatum(textdatum_t::middle_left); spr.setTextColor(C_TXT);
  spr.drawString("K2", 10, 22);
  spr.fillRoundRect(52, 7, 250, 30, 15, fazaKolor(f));
  spr.setTextDatum(textdatum_t::middle_center); spr.setTextColor(C_TLO);
  spr.drawString(fazaTekst(f), 177, 22);
  for (int i = 0; i < STRON; i++) {   // kropki stron
    int x = 314 + i * 12;
    if (i == strona) spr.fillCircle(x, 22, 5, C_TXT); else spr.drawCircle(x, 22, 4, C_SZARY);   // 5 stron: 314..362
  }
  if (malo) { spr.fillRoundRect(370, 10, 20, 24, 4, C_CZER); spr.setTextColor(C_TXT); spr.drawString("!", 380, 22); }
  for (int i = 0; i < 4; i++) {   // kreski zasiegu (od najnizszej)
    int h = 5 + i * 4, x = 393 + i * 4;
    uint16_t k = kreski < 0 ? C_CZER : (i < kreski ? (kreski >= 2 ? C_ZIEL : C_POM) : C_RAMKA);
    spr.fillRect(x, 31 - h, 3, h, k);
  }
  spr.setTextDatum(textdatum_t::middle_right); spr.setTextColor(C_TXT);
  spr.drawString(zeg, 472, 22);
  panelWyslij(0, 0);
}

void stronaDruk(Faza f) {
  bool aktywny = (f == F_DRUK || f == F_PAUZA || f == F_PRZYG);
  if (stopPytanie && (millis() - stopCzas > 10000 || !aktywny)) stopPytanie = false;   // samo znika po 10 s
  if (stopPytanie) {
    if (zmiana(14, "S")) {
      tft.fillRoundRect(16, 84, 448, 182, 14, C_PAS); tft.drawRoundRect(16, 84, 448, 182, 14, C_CZER);
      tft.setFont(&fonts::FreeSansBold18pt7b); tft.setTextDatum(textdatum_t::middle_center); tft.setTextColor(C_TXT, C_PAS);
      tft.drawString("Zatrzymac druk?", 240, 122);
      tft.setFont(&fonts::FreeSans9pt7b); tft.setTextColor(C_SZARY, C_PAS);
      tft.drawString("Tego nie da sie cofnac - wydruk trzeba zaczac od nowa", 240, 162);
      rysujPrzycisk(B_NIE, "NIE", C_ZIEL, true);
      rysujPrzycisk(B_TAK, "TAK, STOP", C_CZER, true);
    }
    return;   // reszta strony czeka pod oknem
  }
  if (osobaPytanie && millis() - osobaCzas > 15000) osobaPytanie = false;   // samo znika po 15 s
  if (osobaPytanie) {   // okno "Kto drukuje?"
    if (zmiana(15, "O" + String(osobaAkt))) {
      tft.fillRoundRect(16, 84, 448, 182, 14, C_PAS); tft.drawRoundRect(16, 84, 448, 182, 14, C_POM);
      tft.setFont(&fonts::FreeSansBold18pt7b); tft.setTextDatum(textdatum_t::middle_center); tft.setTextColor(C_TXT, C_PAS);
      tft.drawString("Kto drukuje?", 240, 108);
      for (int i = 0; i < OSOB; i++) rysujPrzycisk(B_OS[i], OSOBY[i], kolOsoby(i), true);
      rysujPrzycisk(B_OS_NIKT, "Nikt", C_SZARY, false);
      rysujPrzycisk(B_OS_ANULUJ, "Anuluj", C_SZARY, false);
    }
    return;   // reszta strony czeka pod oknem
  }
  if (podpis[14].length() || podpis[15].length()) { podpis[14] = ""; podpis[15] = ""; for (int i = 1; i < 7; i++) podpis[i] = ""; tft.fillRect(0, 76, 480, 192, C_TLO); }
  // nazwa pliku
  String nz = plik.length() ? krotkaNazwaZ(plik) : String(f == F_BRAK ? (cfgIp.length() ? ("Lacze z " + cfgIp + " ...") : String("Wpisz IP drukarki na stronie WWW")) : "brak pliku");
  if (zmiana(1, nz + "|" + String(osobaAkt) + String(aktywny))) {
    panel(480, 30);
    spr.setFont(&fonts::FreeSans12pt7b); spr.setTextDatum(textdatum_t::middle_left); spr.setTextColor(C_TXT);
    spr.drawString(przytnij(nz, 318), 10, 15);
    // kto drukuje - dotknij, zeby wybrac osobe
    bool jest = osobaAkt >= 0 && osobaAkt < OSOB;
    uint16_t kc = jest ? kolOsoby(osobaAkt) : (aktywny ? C_POM : C_SZARY);
    if (jest) spr.fillRoundRect(334, 1, 140, 28, 14, kc); else spr.drawRoundRect(334, 1, 140, 28, 14, kc);
    spr.setFont(&fonts::FreeSansBold9pt7b); spr.setTextDatum(textdatum_t::middle_center); spr.setTextColor(jest ? C_TLO : kc);
    spr.drawString(jest ? String(OSOBY[osobaAkt]) : String("Kto drukuje?"), 404, 15);
    panelWyslij(0, 46);
  }
  // postep
  int p = postep < 0 ? 0 : (postep > 100 ? 100 : postep);
  if (!alarmAkt && zmiana(2, String(p) + "|" + String((int)f))) {
    panel(480, 70);
    uint16_t k = fazaKolor(f); if (f == F_CZEKA || f == F_BRAK) k = C_SZARY;
    spr.fillRoundRect(10, 4, 460, 62, 10, C_PAS);
    int w = 460 * p / 100; if (w > 0) spr.fillRoundRect(10, 4, w < 20 ? 20 : w, 62, 10, k);
    spr.drawRoundRect(10, 4, 460, 62, 10, C_RAMKA);
    spr.setFont(&fonts::FreeSansBold24pt7b); spr.setTextDatum(textdatum_t::middle_center);
    spr.setTextColor(C_TXT); spr.drawString(String(p) + " %", 240, 36);
    panelWyslij(0, 80);
  }
  // warstwa / czas druku / zostalo / koniec
  String kon = godzinaKonca();
  String ww = (warstwa >= 0 && warstwWszystkich > 0) ? (String(warstwa) + " / " + String(warstwWszystkich)) : String("--");
  if (zmiana(3, ww + fmtCzas(drukuje) + fmtCzas(zostalo) + kon + String(aktywny))) {
    panel(480, 54);
    const char* et[4] = { "Warstwa", "Drukuje", "Zostalo", "Koniec ok." };
    String wa[4] = { ww, fmtCzas(drukuje), fmtCzas(aktywny ? zostalo : -1), kon };
    for (int i = 0; i < 4; i++) {
      int x = 10 + i * 117;
      spr.setFont(&fonts::FreeSans9pt7b); spr.setTextDatum(textdatum_t::top_left); spr.setTextColor(C_SZARY);
      spr.drawString(et[i], x, 2);
      spr.setFont(&fonts::FreeSansBold12pt7b); spr.setTextColor(C_TXT);
      spr.drawString(wa[i], x, 24);
    }
    panelWyslij(0, 154);
  }
  // temperatury
  if (zmiana(4, fmtTemp(tDysza) + fmtTemp(tDyszaCel) + fmtTemp(tStol) + fmtTemp(tStolCel) + fmtTemp(tKomora) + String(wentKomory))) {
    panel(480, 54);
    const char* et[3] = { "Dysza", "Stol", "Komora" };
    float a[3] = { tDysza, tStol, tKomora }, c[3] = { tDyszaCel, tStolCel, NAN };
    for (int i = 0; i < 3; i++) {
      int x = 6 + i * 158;
      spr.fillRoundRect(x, 2, 152, 50, 8, C_PAS);
      spr.setFont(&fonts::FreeSans9pt7b); spr.setTextDatum(textdatum_t::top_left); spr.setTextColor(C_SZARY);
      spr.drawString(et[i], x + 8, 5);
      bool grzeje = !isnan(c[i]) && c[i] > 0;
      String v = fmtTemp(a[i]) + (grzeje ? (" / " + fmtTemp(c[i])) : String("")) + " C";
      spr.setFont(&fonts::FreeSansBold12pt7b); spr.setTextColor(grzeje ? C_POM : C_TXT);
      spr.drawString(v, x + 8, 24);
      if (i == 2 && wentKomory >= 0) {
        spr.setFont(&fonts::FreeSans9pt7b); spr.setTextDatum(textdatum_t::top_right); spr.setTextColor(C_NIEB);
        spr.drawString("W " + String(wentKomory) + "%", x + 146, 5);
      }
    }
    panelWyslij(0, 210);
  }
  // przyciski
  if (zmiana(5, String((int)f) + String(stopPytanie) + String(swiatlo) + String(dzwiekWl) + String(wsPolaczony))) {
    bool pauza = (f == F_PAUZA);
    rysujPrzycisk(B_PAUZA, pauza ? "Wznow" : "Pauza", pauza ? C_ZIEL : C_POM, f == F_DRUK || pauza);
    rysujPrzycisk(B_STOP, "Stop", C_CZER, aktywny);
    rysujPrzycisk(B_SWIATLO, "Swiatlo", C_ZOLT, wsPolaczony && swiatlo == 1);
    rysujPrzycisk(B_DZWIEK, dzwiekWl ? "Pik" : "Cicho", C_NIEB, dzwiekWl);
  }
  // komunikat alarmu (na pasku postepu)
  if (alarmAkt && zmiana(6, "A" + alarmTekst)) {
    panel(480, 70);
    spr.fillRoundRect(10, 4, 460, 62, 10, C_NIEB);
    spr.setFont(&fonts::FreeSansBold18pt7b); spr.setTextDatum(textdatum_t::middle_center); spr.setTextColor(C_TLO);
    spr.drawString(alarmTekst, 240, 26);
    spr.setFont(&fonts::FreeSans9pt7b); spr.drawString("dotknij ekran - wylacze dzwiek", 240, 54);
    panelWyslij(0, 80);
  }
  if (!alarmAkt && podpis[6].length()) { podpis[6] = ""; podpis[2] = ""; }
}

void stronaPodglad(Faza f) {
  // obrazek po lewej (rysowany tylko gdy sie zmieni)
  if (zmiana(7, String(podgladWer) + plik + String(jobStart) + (podgladAkt() ? "1" : "0"))) {
    tft.fillRect(8, 50, 268, 268, C_PAS);
    int w, h;
    if (podgladAkt() && pngWymiary("/k2/podglad.png", w, h)) {
      rysujPng("/k2/podglad.png", 12, 54, 260);
    } else {
      tft.setFont(&fonts::FreeSans9pt7b); tft.setTextDatum(textdatum_t::middle_center); tft.setTextColor(C_SZARY, C_PAS);
      tft.drawString(!sdOk ? "brak karty SD" : (jobAkt ? "pobieram podglad..." : "brak podgladu"), 142, 184);
    }
  }
  // po prawej: nazwa, postep, czasy
  int p = postep < 0 ? 0 : (postep > 100 ? 100 : postep);
  String nz = plik.length() ? krotkaNazwaZ(plik) : String("-");
  if (zmiana(8, nz)) {
    panel(192, 52);
    spr.setFont(&fonts::FreeSans9pt7b); spr.setTextDatum(textdatum_t::top_left); spr.setTextColor(C_TXT);
    String a = nz, b = "";
    while (a.length() > 1 && spr.textWidth(a) > 186) { b = a.substring(a.length() - 1) + b; a = a.substring(0, a.length() - 1); }
    spr.drawString(a, 2, 4); spr.drawString(przytnij(b, 186), 2, 26);
    panelWyslij(284, 50);
  }
  if (zmiana(9, String(p) + String((int)f))) {
    panel(192, 74);
    spr.setFont(&fonts::FreeSansBold24pt7b); spr.setTextDatum(textdatum_t::middle_center); spr.setTextColor(C_TXT);
    spr.drawString(String(p) + " %", 96, 28);
    spr.fillRoundRect(4, 58, 184, 12, 6, C_PAS);
    int w = 184 * p / 100; if (w > 0) spr.fillRoundRect(4, 58, w < 12 ? 12 : w, 12, 6, fazaKolor(f));
    panelWyslij(284, 106);
  }
  String ww = (warstwa >= 0 && warstwWszystkich > 0) ? (String(warstwa) + " / " + String(warstwWszystkich)) : String("--");
  String r[3] = { "Zostalo  " + fmtCzas(zostalo), "Koniec  " + godzinaKonca(), ww };   // warstwy bez slowa - inaczej sie nie mieszcza
  for (int i = 0; i < 3; i++) if (zmiana(10 + i, r[i])) {
    panel(192, 40);
    spr.setFont(&fonts::FreeSansBold12pt7b); spr.setTextDatum(textdatum_t::middle_left); spr.setTextColor(i == 1 ? C_POM : C_TXT);
    spr.drawString(r[i], 4, 20);
    panelWyslij(284, 186 + i * 44);
  }
}

void stronaKoszty(Faza f) {
  bool aktywny = (f == F_DRUK || f == F_PAUZA || f == F_PRZYG);
  naglowekStrony(7, 48, aktywny ? "TEN DRUK" : "OSTATNI DRUK");
  if (aktywny) {
    float g = gramy(filMm), gs = gramySzac();
    float k = kosztFil(g) + kosztPrad(drukuje > 0 ? drukuje : 0);
    float ks = gs > 0 ? kosztFil(gs) + kosztPrad((drukuje > 0 ? drukuje : 0) + (zostalo > 0 ? zostalo : 0)) : -1;
    wiersz(8, 76, "Filament", kg(g) + (gs > 0 ? "  (caly ~" + kg(gs) + ")" : ""), C_TXT);
    wiersz(9, 110, "Koszt", euro(k) + (ks > 0 ? "  (caly ~" + euro(ks) + ")" : ""), C_POM);
  } else {
    wiersz(8, 76, "", ostatniDruk.length() ? ostatniDruk : String("jeszcze nic nie zapisano"), C_TXT);
    wiersz(9, 110, "", "", C_TXT);
  }
  naglowekStrony(10, 146, "TEN MIESIAC");
  wiersz(11, 174, "Wydrukow / czas", String(mDruki) + "  /  " + godz(mSek), C_TXT);
  wiersz(12, 208, "Filament / koszt", kg(mGram) + "  /  " + euro(mKoszt), C_POM);
  // szpula z paskiem
  String szOp; float zost = szpulaTeraz(szOp);
  bool malo = zost >= 0 && zost < szpulaAlarm;
  if (zmiana(13, String((int)zost) + szOp + String(szpulaWaga) + String(malo))) {
    panel(470, 74);
    spr.setFont(&fonts::FreeSansBold9pt7b); spr.setTextDatum(textdatum_t::middle_left); spr.setTextColor(C_POM);
    spr.drawString("SZPULA", 6, 12); spr.drawFastHLine(6, 24, 458, C_RAMKA);
    spr.setFont(&fonts::FreeSansBold12pt7b); spr.setTextColor(malo ? C_CZER : C_TXT);
    String t = szOp.length() ? szOp + ":  " : String("");
    if (zost < 0) t += !cfsCzas ? "czekam na dane z CFS..." : "zostalo ?  (wpisz % na stronie WWW)";
    else t += "zostalo " + kg(zost) + " z " + kg(szpulaWaga) + (malo ? "  - MALO!" : "");
    spr.drawString(t, 6, 44);
    int w = szpulaWaga > 0 ? (int)(458 * zost / szpulaWaga) : 0; w = constrain(w, 0, 458);
    spr.fillRoundRect(6, 60, 458, 12, 6, C_PAS); if (w > 0) spr.fillRoundRect(6, 60, w < 12 ? 12 : w, 12, 6, malo ? C_CZER : C_ZIEL);
    panelWyslij(5, 244);
  }
}

// wykres komory z ostatniej godziny - rysowany w 4 paskach (malo pamieci, bez migania)
void rysujWykresPasek(int y0, int hp) {
  const int X0 = 40, X1 = 470, YG = 60, YD = 300;   // obszar wykresu na ekranie
  const float TMIN = 20, TMAX = 45;
  spr.setFont(&fonts::Font0); spr.setTextColor(C_SZARY);
  // siatka i opisy
  for (int t = 20; t <= 45; t += 5) {
    int y = YD - (int)((t - TMIN) / (TMAX - TMIN) * (YD - YG)) - y0;
    spr.drawFastHLine(X0, y, X1 - X0, C_PAS);
    spr.setTextDatum(textdatum_t::middle_right); spr.drawString(String(t), X0 - 4, y);
  }
  int yP = YD - (int)((wkProg - TMIN) / (TMAX - TMIN) * (YD - YG)) - y0;
  int y40 = YD - (int)((40 - TMIN) / (TMAX - TMIN) * (YD - YG)) - y0;
  for (int x = X0; x < X1; x += 8) { spr.drawFastHLine(x, yP, 4, C_ZOLT); spr.drawFastHLine(x, y40, 4, C_CZER); }
  // dane: najstarsze po lewej
  int px = -1, py = -1, pw = -1;
  for (int i = 0; i < wykIle; i++) {
    int j = (wykPoz - wykIle + i + WYK_N) % WYK_N;
    int x = X1 - (wykIle - 1 - i) * (X1 - X0) / (WYK_N - 1);
    if (wykW[j] >= 0) {   // wentylator 0-100 % na tej samej skali (20..45 = 0..100 %)
      int yw = YD - wykW[j] * (YD - YG) / 100 - y0;
      if (pw >= 0) spr.drawLine(px, pw, x, yw, C_NIEB);
      pw = yw;
    } else pw = -1;
    if (!isnan(wykK[j])) {
      int y = YD - (int)((wykK[j] - TMIN) / (TMAX - TMIN) * (YD - YG)) - y0;
      if (py >= 0) { spr.drawLine(px, py, x, y, C_POM); spr.drawLine(px, py + 1, x, y + 1, C_POM); }
      py = y;
    } else py = -1;
    px = x;
  }
}
// ile zostalo w slocie - w gramach (wagaNowej = 100 %)
String cfsProcTxt(int i) { bool rz; float p = cfsProc(i, rz); return p >= 0 ? String(rz ? "~" : "") + String((int)(p / 100.0f * szpulaWaga + 0.5f)) + " g" : String("? g"); }
// strona 4: filamenty w CFS
uint16_t kol565(uint32_t c) { return tft.color565((c >> 16) & 255, (c >> 8) & 255, c & 255); }
void stronaCFS() {
  String info = (!isnan(cfsTemp) ? String(cfsTemp, 0) + " C" : String("")) + (!isnan(cfsWilg) ? "   wilgotnosc " + String((int)cfsWilg) + " %" : String(""));
  int nKup = lagerKaufenAnz();
  String sig = String(nKup) + String(cfsJest) + info + String(cfsZew.jest) + cfsZew.typ + cfsZew.nazwa + String(zewUzyty()) + String(cfsZew.rgb) + String((int)zewGramy());
  for (int i = 0; i < 4; i++) { bool rz; sig += String(cfs[i].jest) + cfs[i].typ + cfs[i].nazwa + String(cfs[i].rgb) + String((int)cfsProc(i, rz)) + String(rz) + String(cfs[i].stan) + String(cfs[i].wybr); }
  if (!zmiana(7, sig)) return;
  // naglowek
  panel(470, 26);
  spr.setFont(&fonts::FreeSansBold9pt7b); spr.setTextDatum(textdatum_t::middle_left); spr.setTextColor(C_POM);
  spr.drawString("FILAMENTY W CFS", 6, 13);
  spr.setTextDatum(textdatum_t::middle_right); spr.setTextColor(C_SZARY); spr.setFont(&fonts::FreeSans9pt7b);
  spr.drawString(info, 464, 13);
  if (nKup > 0) {   // v5.1: szpule z magazynu ponizej progu -> czerwony znaczek (szczegoly: WWW -> Lager)
    spr.fillRoundRect(168, 2, 104, 20, 10, C_CZER); spr.setTextDatum(textdatum_t::middle_center); spr.setTextColor(C_TXT); spr.setFont(&fonts::FreeSansBold9pt7b);
    spr.drawString("KUPIC: " + String(nKup), 220, 12);
  }
  spr.drawFastHLine(6, 24, 458, C_RAMKA);
  panelWyslij(5, 48);
  if (!cfsJest) {
    panel(470, 230);
    spr.setFont(&fonts::FreeSans12pt7b); spr.setTextDatum(textdatum_t::middle_center); spr.setTextColor(C_SZARY);
    spr.drawString(wsPolaczony ? "czekam na dane z CFS..." : "brak polaczenia z drukarka", 235, 100);
    panelWyslij(5, 80);
    return;
  }
  const char* lit[4] = { "1A", "1B", "1C", "1D" };
  for (int i = 0; i < 4; i++) {
    const SlotCFS& sl = cfs[i];
    bool pusty = !sl.jest || sl.stan == 0;
    panel(114, 200);
    if (sl.wybr) spr.drawRoundRect(0, 0, 114, 200, 10, C_ZIEL), spr.drawRoundRect(1, 1, 112, 198, 9, C_ZIEL);
    else spr.drawRoundRect(0, 0, 114, 200, 10, C_RAMKA);
    spr.setFont(&fonts::FreeSansBold12pt7b); spr.setTextDatum(textdatum_t::middle_center); spr.setTextColor(sl.wybr ? C_ZIEL : C_TXT);
    spr.drawString(lit[i], 57, 18);
    // szpula: kolorowe kolo z dziurka
    if (pusty) { spr.drawCircle(57, 72, 32, C_RAMKA); spr.drawCircle(57, 72, 10, C_RAMKA); }
    else { spr.fillCircle(57, 72, 32, kol565(sl.rgb)); spr.drawCircle(57, 72, 32, C_RAMKA); spr.fillCircle(57, 72, 10, C_TLO); spr.drawCircle(57, 72, 10, C_RAMKA); }
    spr.setFont(&fonts::FreeSansBold9pt7b); spr.setTextColor(C_TXT);
    spr.drawString(pusty ? String("pusty") : (sl.typ.length() ? sl.typ : String("?")), 57, 122);
    spr.setFont(&fonts::Font0); spr.setTextColor(C_SZARY);
    if (!pusty) spr.drawString(przytnij(sl.nazwa, 104), 57, 140);
    // ile zostalo
    bool rz; int pr = (int)(cfsProc(i, rz) + 0.5f);
    if (!pusty && pr >= 0 && pr <= 100) {
      uint16_t k = pr < 15 ? C_CZER : (pr < 35 ? C_POM : C_ZIEL);
      spr.fillRoundRect(10, 150, 94, 10, 5, C_PAS); spr.fillRoundRect(10, 150, max(10, 94 * pr / 100), 10, 5, k);
      spr.setFont(&fonts::FreeSansBold9pt7b); spr.setTextColor(k); spr.drawString((rz ? "~" : "") + String((int)(cfsProc(i, rz) / 100.0f * szpulaWaga + 0.5f)) + " g", 57, 171);
    } else if (!pusty) { spr.setFont(&fonts::FreeSans9pt7b); spr.setTextColor(C_SZARY); spr.drawString("? g", 57, 171); }
    if (sl.wybr) { spr.setFont(&fonts::Font0); spr.setTextColor(C_ZIEL); spr.drawString("w uzyciu", 57, 189); }
    panelWyslij(6 + i * 118, 80);
  }
  // 5. szpula: uchwyt z tylu - zawsze widoczna (zielona ramka, gdy z niej drukuje)
  bool uz = zewUzyty();
  panel(470, 34);
  spr.drawRoundRect(0, 0, 470, 34, 8, uz ? C_ZIEL : C_RAMKA);
  spr.setFont(&fonts::FreeSans9pt7b); spr.setTextDatum(textdatum_t::middle_left);
  if (cfsZew.jest && cfsZew.stan != 0) { spr.fillCircle(17, 17, 10, kol565(cfsZew.rgb)); spr.drawCircle(17, 17, 10, C_RAMKA); spr.fillCircle(17, 17, 3, C_TLO); }
  else { spr.drawCircle(17, 17, 10, C_RAMKA); spr.drawCircle(17, 17, 3, C_RAMKA); }
  spr.setTextColor(uz ? C_ZIEL : C_TXT); spr.drawString("Z tylu:", 34, 17);
  String t = cfsZew.jest ? (cfsZew.typ.length() ? cfsZew.typ : String("?")) : String("szpula zewnetrzna");
  if (cfsZew.jest && cfsZew.nazwa.length()) t += " " + cfsZew.nazwa;
  spr.setTextColor(C_TXT); spr.drawString(przytnij(t, 190), 92, 17);
  spr.setTextDatum(textdatum_t::middle_right);
  float z = zewGramy();
  spr.setTextColor(z >= 0 && z < szpulaAlarm ? C_CZER : C_SZARY); spr.drawString(z >= 0 ? "~" + String((int)(z + 0.5f)) + " g" : String("? g"), uz ? 380 : 462, 17);
  if (uz) { spr.setTextColor(C_ZIEL); spr.setFont(&fonts::Font0); spr.drawString("w uzyciu", 462, 17); }
  panelWyslij(5, 284);
}

void stronaWykres() {
  if (zmiana(7, String(wykIle) + "|" + String(wykPoz) + "|" + String(wkProg))) {
    panel(470, 18);
    spr.setFont(&fonts::FreeSans9pt7b); spr.setTextDatum(textdatum_t::middle_left);
    spr.setTextColor(C_POM); spr.drawString("Komora C", 6, 9);
    spr.setTextColor(C_NIEB); spr.drawString("Wentylator %", 110, 9);
    spr.setTextColor(C_ZOLT); spr.drawString("prog", 240, 9);
    spr.setTextColor(C_SZARY); spr.drawString("ostatnia godzina", 330, 9);
    panelWyslij(5, 46);
    for (int k = 0; k < 4; k++) {   // 4 paski po 64 px (60..316)
      int y0 = 60 + k * 64;
      panel(480, 64);
      rysujWykresPasek(y0, 64);
      panelWyslij(0, y0);
    }
  }
}

// strona 5: kto ile drukuje (to samo co na stronie WWW -> Historia)
void stronaOsoby() {
  String sig = "";
  for (int i = 0; i <= OSOB; i++) sig += String(osMD[i]) + "," + String((int)osMG[i]) + "," + String((int)(osMK[i] * 100)) + "," + String(osWD[i]) + "," + String((int)osWG[i]) + "," + String((int)(osWK[i] * 100)) + ";";
  if (!zmiana(7, sig)) return;
  // naglowek
  panel(470, 26);
  spr.setFont(&fonts::FreeSans9pt7b); spr.setTextDatum(textdatum_t::middle_left); spr.setTextColor(C_SZARY);
  spr.drawString("ten miesiac", 120, 13); spr.drawString("razem", 310, 13);
  spr.drawFastHLine(6, 24, 458, C_RAMKA);
  panelWyslij(5, 48);
  // wiersze: osoby + "bez imienia" (tylko gdy sa takie druki)
  // wiersz OSOB + 1 = wszyscy razem (osoby + bez imienia)
  int n = 0; int lista[OSOB + 2];
  for (int i = 0; i < OSOB; i++) lista[n++] = i;
  lista[n++] = OSOB + 1;   // bez osobnego wiersza "bez imienia" - te druki sa w "Wszyscy"
  int sMD = 0, sWD = 0; float sMG = 0, sMK = 0, sWG = 0, sWK = 0;
  for (int i = 0; i <= OSOB; i++) { sMD += osMD[i]; sMG += osMG[i]; sMK += osMK[i]; sWD += osWD[i]; sWG += osWG[i]; sWK += osWK[i]; }
  int h = min(48, 238 / max(1, n));
  for (int r = 0; r < OSOB + 2; r++) {
    panel(470, h);
    if (r < n) {
      int i = lista[r]; bool suma = i == OSOB + 1;
      uint16_t kc = i < OSOB ? kolOsoby(i) : (suma ? C_TXT : C_SZARY);
      if (suma) spr.drawFastHLine(6, 0, 458, C_TXT); else spr.fillRoundRect(0, 4, 5, h - 8, 2, kc);
      spr.setFont(&fonts::FreeSansBold9pt7b); spr.setTextDatum(textdatum_t::middle_left); spr.setTextColor(kc);
      spr.drawString(i < OSOB ? String(OSOBY[i]) : String(suma ? "Wszyscy" : "bez imienia"), 12, h / 2);
      for (int c = 0; c < 2; c++) {
        int x = c == 0 ? 120 : 310;
        int d = suma ? (c == 0 ? sMD : sWD) : (c == 0 ? osMD[i] : osWD[i]);
        float g = suma ? (c == 0 ? sMG : sWG) : (c == 0 ? osMG[i] : osWG[i]), k = suma ? (c == 0 ? sMK : sWK) : (c == 0 ? osMK[i] : osWK[i]);
        if (suma) spr.setFont(&fonts::FreeSansBold9pt7b);
        else spr.setFont(&fonts::FreeSans9pt7b);
        spr.setTextColor(d ? C_TXT : C_SZARY);
        spr.drawString(String(d) + " wydr.  " + kg(g), x, h / 2 - 9);
        spr.setTextColor(d ? C_ZIEL : C_SZARY); spr.drawString(euro(k), x, h / 2 + 10);
      }
      spr.drawFastHLine(6, h - 1, 458, C_RAMKA);
    }
    if (76 + r * h + h <= 320) panelWyslij(5, 76 + r * h); else spr.deleteSprite();
  }
}

void rysuj() {
  Faza f = faza();
  rysujPasek(f);
  if (strona == 0) stronaDruk(f);
  else if (strona == 1) stronaPodglad(f);
  else if (strona == 2) stronaKoszty(f);
  else if (strona == 3) stronaCFS();
  else stronaOsoby();
}

void zmienStrone(int s) {
  s = constrain(s, 0, STRON - 1);
  if (s == strona) return;
  strona = s; stopPytanie = false; osobaPytanie = false;
  if (s == 3) cfsPytaj = 0;   // strona CFS - zapytaj od razu
  tft.fillRect(0, 44, 480, 276, C_TLO);
  wyczyscPodpisy(); podpis[0] = "";
}

// ---------------- DOTYK (stukniecie albo przesuniecie palcem) ----------------
bool wPrz(Przycisk b, int x, int y) { return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h; }
unsigned long ekranAktywnyDo = 0; bool ekranZgaszony = false;
void budzEkran() { ekranAktywnyDo = millis() + (unsigned long)(wygasMin > 0 ? wygasMin : 1) * 60000UL; }

bool trzyma = false, ignoruj = false; int32_t dx0, dy0, dxl, dyl; unsigned long dT0 = 0, dOst = 0;
void stukniecie(int x, int y) {
  if (strona != 0) return;
  Faza f = faza();
  if (osobaPytanie) {   // okno "Kto drukuje?"
    for (int i = 0; i < OSOB; i++) if (wPrz(B_OS[i], x, y)) { piskKrotki(); ustawOsobe(i); osobaPytanie = false; return; }
    if (wPrz(B_OS_NIKT, x, y)) { piskKrotki(); ustawOsobe(-1); osobaPytanie = false; }
    else if (wPrz(B_OS_ANULUJ, x, y)) { piskKrotki(); osobaPytanie = false; }
    return;
  }
  if (stopPytanie) {   // okno "Zatrzymac druk?" - TAK dziala dopiero po 1 s (zeby nie trafic przypadkiem)
    if (wPrz(B_TAK, x, y) && millis() - stopCzas > 1000) { piskKrotki(); stopPytanie = false; wyslijStop(); }
    else if (wPrz(B_NIE, x, y)) { piskKrotki(); stopPytanie = false; }
    return;
  }
  if (wPrz(B_OSOBA, x, y)) { piskKrotki(); osobaPytanie = true; osobaCzas = millis(); return; }   // wybor osoby
  if (wPrz(B_PAUZA, x, y) && (f == F_DRUK || f == F_PAUZA)) { piskKrotki(); wyslijPauza(f == F_DRUK); }
  else if (wPrz(B_STOP, x, y) && (f == F_DRUK || f == F_PAUZA || f == F_PRZYG)) { piskKrotki(); stopPytanie = true; stopCzas = millis(); }
  else if (wPrz(B_SWIATLO, x, y) && wsPolaczony) { piskKrotki(); wyslijSwiatlo(swiatlo != 1); swiatlo = (swiatlo != 1); }
  else if (wPrz(B_DZWIEK, x, y)) { dzwiekWl = !dzwiekWl; prefs.putBool("dzwiek", dzwiekWl); piskKrotki(); }
}
void dotyk() {
  int32_t x, y;
  if (tft.getTouch(&x, &y)) {
    dOst = millis();
    if (!trzyma) {   // palec dotknal
      trzyma = true; dx0 = dxl = x; dy0 = dyl = y; dT0 = millis();
      bool byloCiemno = ekranZgaszony;
      budzEkran();
      ignoruj = false;
      if (alarmAkt) { alarmWylacz(); zmienStrone(0); ignoruj = true; }
      else if (byloCiemno) ignoruj = true;   // zgaszony ekran: pierwszy dotyk tylko go zapala
    }
    dxl = x; dyl = y;
    return;
  }
  if (!trzyma || millis() - dOst < 60) return;   // puszczony dopiero po 60 ms bez dotyku
  trzyma = false;
  if (ignoruj) return;
  int dx = dxl - dx0, dy = dyl - dy0;
  if (abs(dx) > 60 && abs(dx) > abs(dy)) { piskKrotki(); zmienStrone(strona + (dx < 0 ? 1 : -1)); return; }   // w lewo = nastepna
  if (abs(dx) < 25 && abs(dy) < 25 && millis() - dT0 < 1200) stukniecie(dx0, dy0);
}

// ---------------- STRONA WWW ----------------
const char* fazaWWW(Faza f) {   // stan na stronie WWW (z polskimi literami / po niemiecku)
  switch (f) {
    case F_BRAK: return TR("BRAK POŁĄCZENIA", "KEINE VERBINDUNG"); case F_CZEKA: return TR("CZEKA", "BEREIT"); case F_PRZYG: return TR("PRZYGOTOWANIE", "VORBEREITUNG");
    case F_DRUK: return TR("DRUKUJE", "DRUCKT"); case F_PAUZA: return TR("PAUZA", "PAUSE"); case F_STOP: return TR("ZATRZYMANY", "GESTOPPT"); default: return TR("GOTOWE", "FERTIG");
  }
}
String esc(const String& s) { String r; for (unsigned i = 0; i < s.length(); i++) { char c = s[i]; if (c == '<') r += "&lt;"; else if (c == '>') r += "&gt;"; else if (c == '&') r += "&amp;"; else if (c == '"' || c == '\'') r += "&quot;"; else r += c; } return r; }

String naglowek(const String& tyt, bool odswiez) {
  String h = "<!DOCTYPE html><html lang='" + String(TR("pl", "de")) + "'><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>";
  // odswiezanie co 10 s bez mrugania: pobiera strone w tle i podmienia tylko te kawalki, ktore sie zmienily
  if (odswiez) h += "<script>setInterval(function(){if(document.hidden)return;fetch(location.href,{cache:'no-store'}).then(function(r){return r.text()}).then(function(t){var d=new DOMParser().parseFromString(t,'text/html'),a=document.body.children,b=d.body.children;if(a.length!=b.length){document.body.innerHTML=d.body.innerHTML;return;}for(var i=0;i<b.length;i++){if(a[i].outerHTML!=b[i].outerHTML)a[i].replaceWith(b[i].cloneNode(true));}}).catch(function(){});},10000);</script>";
  h += "<title>" + tyt + "</title><link rel='manifest' href='/manifest.json'><link rel='icon' href='/ikona.svg'><link rel='apple-touch-icon' href='/ikona.svg'>";
  h += "<style>body{font-family:sans-serif;background:#141a21;color:#e8eef3;margin:0;padding:16px;max-width:760px}";
  h += "h1{font-size:22px;margin:0 0 12px}.k{background:#1f2a35;border-radius:12px;padding:14px;margin-bottom:12px}";
  h += ".bar{height:28px;background:#2b3846;border-radius:14px;overflow:hidden}.bar i{display:block;height:100%;background:#3fbf6a}";
  h += "table{width:100%;border-collapse:collapse}td,th{padding:5px 4px}td+td{text-align:right;font-weight:bold}";
  h += ".h td,.h th{text-align:left;font-weight:normal;border-bottom:1px solid #2b3846;font-size:14px}.h th{color:#8a9aa8}";
  h += "input{width:100%;padding:10px;margin:4px 0 12px;box-sizing:border-box;border-radius:8px;border:1px solid #3a4a5a;background:#0f1419;color:#fff;font-size:16px}";
  h += "button,.b{background:#e0a030;color:#141a21;border:0;border-radius:8px;padding:12px 18px;font-size:16px;font-weight:bold;text-decoration:none;display:inline-block;margin:0 6px 6px 0;cursor:pointer}";
  h += ".nav a{margin-right:14px}small{color:#8a9aa8}a{color:#7fc4ff}</style></head><body>";
  h += "<p class='nav'><a href='/'>&#128424; " + String(TR("Stan", "Status")) + "</a><a href='/historia'>&#128210; " + TR("Historia", "Verlauf") + "</a><a href='/lager'>&#129525; Lager</a><a href='/ustawienia'>&#9881; " + TR("Ustawienia", "Einstellungen") + "</a></p>";
  return h;
}

void stronaGlowna() {
  Faza f = faza();
  String h = naglowek("K2 Monitor", true);
  h += "<h1>K2 Monitor</h1><div class='k'><b style='font-size:20px'>" + String(fazaWWW(f)) + "</b><br><small>" + esc(plik.length() ? krotkaNazwaZ(plik) : String("-")) + "</small>";
  int p = postep < 0 ? 0 : (postep > 100 ? 100 : postep);
  h += "<div class='bar' style='margin-top:10px'><i style='width:" + String(p) + "%'></i></div><div style='text-align:center;font-size:22px;font-weight:bold;margin-top:6px'>" + String(p) + " %</div>";
  if (jobAkt && podgladAkt()) h += "<p style='text-align:center'><img src='/podglad.png?v=" + String(podgladWer) + "' style='max-width:260px;width:100%;border-radius:8px;background:#2b3846'></p>";
  h += "</div>";
  {   // kto drukuje: dotknij imie - ten druk (gramy i koszt) poleci na konto tej osoby
    h += "<div class='k'><b>" + String(TR("Kto drukuje?", "Wer druckt?")) + "</b> <small>" + TR("dotknij swoje imię - ten druk poleci na twoje konto", "Namen antippen - dieser Druck geht auf dein Konto") + "</small><div style='display:flex;gap:8px;margin-top:10px'>";
    for (int i = 0; i < OSOB; i++) {
      bool a = (i == osobaAkt);
      h += "<a class='b' href='/osoba?o=" + String(i) + "' style='flex:1;text-align:center;margin:0;padding:16px 6px;font-size:18px;" + (a ? "background:" + String(kolWWW(i)) + ";color:#141a21" : String("background:#2b3846;color:#e8eef3")) + "'>" + OSOBY[i] + "</a>";
    }
    h += "</div>";
    if (osobaAkt < 0 && jobAkt) h += "<p style='color:#e05040;margin:10px 0 0'><b>" + String(TR("Nikt nie jest wybrany - ten druk nie trafi na żadne konto!", "Niemand gewählt - dieser Druck wird keinem Konto zugeordnet!")) + "</b></p>";
    else if (osobaAkt >= 0) h += "<p style='margin:10px 0 0'><small>" + String(TR("Teraz: ", "Jetzt: ")) + OSOBY[osobaAkt] + " · <a href='/osoba?o=-1'>" + TR("wyczyść", "löschen") + "</a></small></p>";
    h += "</div>";
  }
  if (cfsJest) {   // filamenty w CFS
    h += "<div class='k'><b>" + String(TR("Filamenty w CFS", "Filamente im CFS")) + "</b>" + String(!isnan(cfsTemp) ? " <small>" + String(cfsTemp, 0) + " °C" + (!isnan(cfsWilg) ? String(TR(", wilgotność ", ", Feuchte ")) + String((int)cfsWilg) + " %" : String("")) + "</small>" : String("")) + "<div style='display:flex;gap:8px;margin-top:10px'>";
    const char* lit[4] = { "1A", "1B", "1C", "1D" };
    for (int i = 0; i < 4; i++) {
      const SlotCFS& sl = cfs[i]; bool pusty = !sl.jest || sl.stan == 0;
      char hx[8]; snprintf(hx, sizeof(hx), "%06lX", (unsigned long)sl.rgb);
      h += "<div style='flex:1;text-align:center;padding:8px 4px;border-radius:10px;border:2px solid " + String(sl.wybr ? "#3fbf6a" : "#2b3846") + "'><b>" + lit[i] + "</b><br>";
      h += pusty ? String("<div style='width:44px;height:44px;border-radius:50%;border:2px dashed #3a4a5a;margin:6px auto'></div><small>") + TR("pusty", "leer") + "</small>"
                 : "<div style='width:44px;height:44px;border-radius:50%;background:#" + String(hx) + ";border:2px solid #3a4a5a;margin:6px auto'></div>" + esc(sl.typ) + "<br><small>" + esc(sl.nazwa) + "</small><br><b>" + cfsProcTxt(i) + "</b>";
      h += "</div>";
    }
    {   // 5. szpula - uchwyt z tylu
      bool uz = zewUzyty(); char hx[8]; snprintf(hx, sizeof(hx), "%06lX", (unsigned long)cfsZew.rgb);
      float z = zewGramy();
      h += "<div style='flex:1;text-align:center;padding:8px 4px;border-radius:10px;border:2px solid " + String(uz ? "#3fbf6a" : "#2b3846") + "'><b>" + String(TR("Tył", "Hinten")) + "</b><br>";
      h += (cfsZew.jest && cfsZew.stan != 0) ? "<div style='width:44px;height:44px;border-radius:50%;background:#" + String(hx) + ";border:2px solid #3a4a5a;margin:6px auto'></div>" + esc(cfsZew.typ.length() ? cfsZew.typ : String("?")) + "<br><small>" + esc(cfsZew.nazwa) + "</small>"
                                             : String("<div style='width:44px;height:44px;border-radius:50%;border:2px dashed #3a4a5a;margin:6px auto'></div><small>") + TR("uchwyt z tyłu", "Halter hinten") + "</small>";
      h += "<br><b>" + (z >= 0 ? "~" + String((int)(z + 0.5f)) + " g" : String("? g")) + "</b>" + String(uz ? String("<br><small style='color:#3fbf6a'>") + TR("w użyciu", "in Benutzung") + "</small>" : String("")) + "</div>";
    }
    h += "</div></div>";
  }
  h += "<div class='k'><table>";
  h += "<tr><td>" + String(TR("Warstwa", "Schicht")) + "</td><td>" + ((warstwa >= 0 && warstwWszystkich > 0) ? String(warstwa) + " / " + String(warstwWszystkich) : String("-")) + "</td></tr>";
  h += "<tr><td>" + String(TR("Drukuje", "Druckzeit")) + "</td><td>" + fmtCzas(drukuje) + "</td></tr><tr><td>" + TR("Zostało", "Restzeit") + "</td><td>" + fmtCzas(zostalo) + "</td></tr><tr><td>" + TR("Koniec ok.", "Fertig ca.") + "</td><td>" + godzinaKonca() + "</td></tr>";
  h += "<tr><td>" + String(TR("Dysza", "Düse")) + "</td><td>" + fmtTemp(tDysza) + " / " + fmtTemp(tDyszaCel) + " °C</td></tr>";
  h += "<tr><td>" + String(TR("Stół", "Druckbett")) + "</td><td>" + fmtTemp(tStol) + " / " + fmtTemp(tStolCel) + " °C</td></tr>";
  h += "<tr><td>" + String(TR("Komora", "Bauraum")) + "</td><td>" + fmtTemp(tKomora) + " °C</td></tr><tr><td>" + TR("Wentylator komory", "Bauraum-Lüfter") + "</td><td>" + (wentKomory >= 0 ? String(wentKomory) + " %" : String("-")) + "</td></tr>";
  if (jobAkt) {
    float g = gramy(filMm);
    h += "<tr><td>" + String(TR("Filament (do teraz)", "Filament (bisher)")) + "</td><td>" + kg(g) + "</td></tr><tr><td>" + TR("Koszt (do teraz)", "Kosten (bisher)") + "</td><td>" + euro(kosztFil(g) + kosztPrad(drukuje > 0 ? drukuje : 0)) + "</td></tr>";
  }
  { String szOp; float szG = szpulaTeraz(szOp);
    h += "<tr><td>" + String(TR("Szpula", "Spule")) + (szOp.length() ? " " + (szOp == "tyl" ? String(TR("z tyłu", "hinten")) : szOp) : String("")) + TR(" - zostało", " - Rest") + "</td><td" + String(szG >= 0 && szG < szpulaAlarm ? " style='color:#e05040'" : "") + ">" + (szG >= 0 ? kg(szG) : String("?")) + "</td></tr></table></div>"; }
  { int nk = lagerKaufenAnz(); if (nk > 0) h += "<a class='b' href='/lager' style='background:#e05040;color:#fff'>&#128722; " + String(TR("Do kupienia: ", "Nachkaufen: ")) + String(nk) + TR(" szp.", " Spulen") + "</a>"; }
  if (jobAkt && sdOk) h += "<a class='b' href='/wykres?f=akt'>&#128200; " + String(TR("Wykres tego druku", "Diagramm dieses Drucks")) + "</a>";
  { uint32_t hp = ESP.getFreeHeap(); if (hp < diagMinHeap) diagMinHeap = hp;
    unsigned long up = millis() / 1000;
    h += "<div class='k'><small><b>" + String(TR("Połączenie", "Verbindung")) + "</b> · WiFi " + String(WiFi.status() == WL_CONNECTED ? String(WiFi.RSSI()) + " dBm" : String(TR("brak", "keine"))) + TR(" · z drukarką: ", " · Drucker: ") + String(wsPolaczony ? TR("tak", "ja") : TR("nie", "nein"))
      + TR(" · zerwań: ", " · Abbrüche: ") + String(diagZerw) + (diagZerw ? String(TR(" (ostatnie ", " (zuletzt vor ")) + String((millis() - diagOstZerw) / 60000) + TR(" min temu: ", " min: ") + esc(diagPowod) + ")" : String(""))
      + TR(" · ponowne WiFi: ", " · WiFi neu: ") + String(diagWifi) + TR(" · działa od ", " · läuft seit ") + String(up / 3600) + " h " + String((up / 60) % 60) + TR(" min · pamięć ", " min · Speicher ") + String(hp / 1024) + TR(" kB (najmniej ", " kB (min. ") + String(diagMinHeap / 1024) + " kB)</small></div>"; }
  h += "<p><small>K2 Monitor v5.8 - autor Adam Bryks 2026" + String(sdOk ? "" : TR(" - brak karty SD (historia wyłączona)", " - keine SD-Karte (Verlauf aus)")) + "</small></p></body></html>";
  server.send(200, "text/html; charset=utf-8", h);
}

String dataTekst(long t, bool zGodz) {
  if (t < 1700000000) return "-";
  time_t ts = t; struct tm k; localtime_r(&ts, &k); char b[24];
  strftime(b, sizeof(b), zGodz ? "%d.%m.%Y %H:%M" : "%d.%m.%Y", &k); return String(b);
}

int histStrona = 0;   // ktora strona historii jest pokazywana (po 60 wpisow) - po zmianie osoby / usunieciu wraca na nia
// lista wyboru osoby przy wpisie historii (zmiana od razu zapisuje sie na karcie)
String osobaWybor(const String& start, const String& kto) {
  String k = kto; k.trim();
  String s = "<td><select onchange=\"location='/ustaw?s=" + String(histStrona) + "&f=" + String(start.toInt()) + "&o='+this.value\" style='background:#0f1419;color:#fff;border:1px solid #3a4a5a;border-radius:6px;padding:6px;font-size:14px'>";
  s += "<option value='-1'>-</option>";
  for (int i = 0; i < OSOB; i++) s += "<option value='" + String(i) + "'" + (k == OSOBY[i] ? " selected" : "") + ">" + OSOBY[i] + "</option>";
  return s + "</select></td>";
}

void stronaHistoria() {
  String h = naglowek(TR("K2 Monitor - historia", "K2 Monitor - Verlauf"), false);
  h += "<h1>&#128210; " + String(TR("Historia wydruków", "Druckverlauf")) + "</h1>";
  h += "<div class='k'><table><tr><td>" + String(TR("Ten miesiąc", "Dieser Monat")) + "</td><td>" + String(mDruki) + TR(" wydr. · ", " Drucke · ") + godz(mSek) + " · " + kg(mGram) + " · " + euro(mKoszt) + "</td></tr>";
  h += "<tr><td>" + String(TR("Razem", "Gesamt")) + "</td><td>" + String(wDruki) + TR(" wydr. · ", " Drucke · ") + godz(wSek) + " · " + kg(wGram) + " · " + euro(wKoszt) + "</td></tr></table></div>";
  if (!sdOk) { h += "<p>" + String(TR("Brak karty SD.", "Keine SD-Karte.")) + "</p></body></html>"; server.send(200, "text/html; charset=utf-8", h); return; }
  h += "<div class='k'><b>" + String(TR("Kto ile drukuje", "Wer wie viel druckt")) + "</b><table class='h'><tr><th></th><th>" + TR("Ten miesiąc", "Dieser Monat") + "</th><th>" + TR("Razem", "Gesamt") + "</th></tr>";
  for (int i = 0; i <= OSOB; i++) {
    if (i == OSOB) continue;   // druki bez podpisu - tylko w wierszu "Wszyscy"
    h += "<tr><td><b style='color:" + String(kolWWW(i)) + "'>" + (i < OSOB ? String(OSOBY[i]) : String(TR("bez podpisu", "ohne Namen"))) + "</b></td><td>" + String(osMD[i]) + TR(" wydr. · ", " Drucke · ") + kg(osMG[i]) + " · " + euro(osMK[i]) + "</td><td>" + String(osWD[i]) + TR(" wydr. · ", " Drucke · ") + kg(osWG[i]) + " · " + euro(osWK[i]) + "</td></tr>";
  }
  {   // wszyscy razem (osoby + bez podpisu)
    int md = 0, wd = 0; float mg = 0, mk = 0, wg = 0, wk = 0;
    for (int i = 0; i <= OSOB; i++) { md += osMD[i]; mg += osMG[i]; mk += osMK[i]; wd += osWD[i]; wg += osWG[i]; wk += osWK[i]; }
    h += "<tr style='border-top:2px solid #3a4a5a'><td><b>" + String(TR("Wszyscy", "Alle")) + "</b></td><td><b>" + String(md) + TR(" wydr. · ", " Drucke · ") + kg(mg) + " · " + euro(mk) + "</b></td><td><b>" + String(wd) + TR(" wydr. · ", " Drucke · ") + kg(wg) + " · " + euro(wk) + "</b></td></tr>";
  }
  h += "</table></div>";
  // wpisy po 60 na strone, najnowsze na gorze (strona 0 = najnowsze; ?s=1 starsze...)
  const int MAXW = 60; String wpisy[MAXW]; int nrW[MAXW]; int ile = 0, poz = 0, nr = 0, wszyst = 0;
  { File f0 = SD.open("/k2/historia.csv", FILE_READ); if (f0) { while (f0.available()) { String l = f0.readStringUntil('\n'); if (l.length() >= 10) wszyst++; } f0.close(); } }
  int stron = max(1, (wszyst + MAXW - 1) / MAXW);
  histStrona = constrain((int)server.arg("s").toInt(), 0, stron - 1);
  int doK = wszyst - histStrona * MAXW;   // pokaz wpisy o numerach (od najstarszego) [doK-60, doK)
  File f = SD.open("/k2/historia.csv", FILE_READ);
  if (f) { int k = 0; while (f.available()) { String l = f.readStringUntil('\n'); if (l.length() < 10) { nr++; continue; } if (k < doK) { wpisy[poz] = l; nrW[poz] = nr; poz = (poz + 1) % MAXW; if (ile < MAXW) ile++; } k++; nr++; } f.close(); }
  String nawig = "";
  if (stron > 1) {
    nawig = "<div style='display:flex;gap:8px;align-items:center;margin:8px 0'>";
    nawig += histStrona > 0 ? "<a class='b' style='flex:1;text-align:center;margin:0' href='/historia?s=" + String(histStrona - 1) + "'>&#8249; " + TR("nowsze", "neuere") + "</a>" : String("<span style='flex:1'></span>");
    nawig += "<span style='padding:0 10px'>" + String(TR("strona ", "Seite ")) + String(histStrona + 1) + " / " + String(stron) + " (" + String(wszyst) + TR(" wpisów)", " Einträge)") + "</span>";
    nawig += histStrona < stron - 1 ? "<a class='b' style='flex:1;text-align:center;margin:0' href='/historia?s=" + String(histStrona + 1) + "'>" + TR("starsze", "ältere") + " &#8250;</a>" : String("<span style='flex:1'></span>");
    nawig += "</div>";
  }
  h += nawig;
  h += "<div class='k' style='overflow-x:auto'><table class='h'><tr><th></th><th>Start</th><th>" + String(TR("Plik", "Datei")) + "</th><th>" + TR("Czas", "Zeit") + "</th><th>Filament</th><th>" + TR("Koszt", "Kosten") + "</th><th>" + TR("Kto", "Wer") + "</th><th></th></tr>";
  for (int i = 0; i < ile; i++) {
    int ix = (poz - 1 - i + MAXW) % MAXW;
    String l = wpisy[ix];
    String c[9]; int n = 0, p = 0;
    for (int j = 0; j <= (int)l.length() && n < 9; j++) if (j == (int)l.length() || (l[j] == ';' && n < 8)) { c[n++] = l.substring(p, j); p = j + 1; }
    if (n < 8) continue;
    bool ok = c[2] == "OK";
    String ob = "/k2/p_" + String(c[0].toInt()) + ".png";
    String nm = esc(c[7]); nm.replace("_", "_<wbr>");   // v5.4: dluga nazwa pliku sie lamie - kolumna "Wer" zostaje na ekranie
    h += "<tr><td>" + (SD.exists(ob) ? "<a href='/obraz?f=" + c[0] + "'><img src='/obraz?f=" + c[0] + "' loading='lazy' style='width:56px;height:56px;border-radius:6px;background:#2b3846'></a>" : String("")) + "</td><td>" + dataTekst(c[0].toInt(), true) + "</td><td style='overflow-wrap:anywhere;min-width:110px'>" + nm + (ok ? String("") : " <span style='color:#e05040'>" + String(TR("(przerwany)", "(abgebrochen)")) + "</span>") + "</td><td>" + godz(c[3].toInt()) + "</td><td>" + kg(c[5].toFloat()) + "</td><td>" + euro(c[6].toFloat()) + "</td>" + osobaWybor(c[0], c[8]);
    h += "<td><a href='/wykres?f=" + c[0] + "'>" + TR("wykres", "Diagramm") + "</a> &nbsp; <a href='/usun?s=" + String(histStrona) + "&l=" + String(nrW[ix]) + "&f=" + c[0] + "' title='" + TR("Usuń ten wpis", "Eintrag löschen") + "' onclick=\"return confirm('" + TR("Usunąć ten wpis z historii?", "Diesen Eintrag aus dem Verlauf löschen?") + "')\" style='text-decoration:none'>&#128465;</a></td></tr>";
  }
  if (!ile) h += "<tr><td colspan='8'>" + String(TR("Jeszcze nic - pierwszy wpis pojawi się po skończonym druku.", "Noch nichts - der erste Eintrag erscheint nach dem ersten fertigen Druck.")) + "</td></tr>";
  h += "</table></div>" + nawig + "<a class='b' href='/historia.csv'>&#11015; " + String(TR("Pobierz historię (CSV)", "Verlauf herunterladen (CSV)")) + "</a></body></html>";
  server.send(200, "text/html; charset=utf-8", h);
}

void wykresWWW() {
  String id = server.arg("f");
  String sc = id == "akt" ? String("/k2/temp_akt.csv") : "/k2/t_" + String(id.toInt()) + ".csv";
  String h = naglowek(TR("K2 Monitor - wykres", "K2 Monitor - Diagramm"), id == "akt");
  h += "<h1>&#128200; " + String(TR("Temperatury druku", "Temperaturen beim Druck")) + "</h1>";
  if (id != "akt" && sdOk && SD.exists("/k2/p_" + String(id.toInt()) + ".png")) h += "<p><img src='/obraz?f=" + String(id.toInt()) + "' style='width:160px;border-radius:8px;background:#2b3846'></p>";
  h += "<div class='k'>";
  File f = sdOk ? SD.open(sc, FILE_READ) : File();
  if (!f) { h += String(TR("Brak danych.", "Keine Daten.")) + "</div></body></html>"; server.send(200, "text/html; charset=utf-8", h); return; }
  // najpierw policz punkty (zeby rozlozyc je na szerokosc)
  int n = 0; long t0 = 0, t1 = 0;
  while (f.available()) { String l = f.readStringUntil('\n'); if (l.length() < 5) continue; long t = l.toInt(); if (!n) t0 = t; t1 = t; n++; }
  f.seek(0);
  const int W = 720, H = 260, L = 40, R = 680, G = 15, D = 230;
  float dt = (t1 > t0) ? (t1 - t0) : 1;
  String pk = "", pw = "", pd = "";
  int k = 0, co = n > 700 ? n / 700 + 1 : 1;
  while (f.available()) {
    String l = f.readStringUntil('\n'); if (l.length() < 5) continue;
    if ((k++) % co) continue;
    float v[5] = { 0, 0, 0, 0, 0 }; int m = 0, p = 0;
    for (int j = 0; j <= (int)l.length() && m < 5; j++) if (j == (int)l.length() || l[j] == ';') { v[m++] = l.substring(p, j).toFloat(); p = j + 1; }
    int x = L + (int)((l.toInt() - t0) / dt * (R - L));
    // skala: komora 15..50 C, dysza 0..300 C (cienka), wentylator 0..100 %
    pk += String(x) + "," + String(D - (int)((v[1] - 15) / 35.0f * (D - G))) + " ";
    pd += String(x) + "," + String(D - (int)(v[2] / 300.0f * (D - G))) + " ";
    if (v[4] >= 0) pw += String(x) + "," + String(D - (int)(v[4] / 100.0f * (D - G))) + " ";
  }
  f.close();
  h += "<svg viewBox='0 0 " + String(W) + " " + String(H) + "' style='width:100%;background:#141a21;border-radius:8px'>";
  for (int t = 15; t <= 50; t += 5) { int y = D - (int)((t - 15) / 35.0f * (D - G)); h += "<line x1='" + String(L) + "' x2='" + String(R) + "' y1='" + String(y) + "' y2='" + String(y) + "' stroke='#2b3846'/><text x='" + String(L - 6) + "' y='" + String(y + 4) + "' fill='#8a9aa8' font-size='11' text-anchor='end'>" + String(t) + "</text>"; }
  for (int pr = 0; pr <= 100; pr += 25) { int y = D - pr * (D - G) / 100; h += "<text x='" + String(R + 4) + "' y='" + String(y + 4) + "' fill='#46a0e6' font-size='11'>" + String(pr) + "%</text>"; }   // skala wentylatora po prawej
  int y40 = D - (int)((40 - 15) / 35.0f * (D - G));
  h += "<line x1='" + String(L) + "' x2='" + String(R) + "' y1='" + String(y40) + "' y2='" + String(y40) + "' stroke='#dc463c' stroke-dasharray='6 6'/>";
  h += "<polyline points='" + pd + "' fill='none' stroke='#8a9aa8' stroke-width='1' opacity='0.5'/>";
  h += "<polyline points='" + pw + "' fill='none' stroke='#46a0e6' stroke-width='1.5'/>";
  h += "<polyline points='" + pk + "' fill='none' stroke='#e0a030' stroke-width='2.5'/>";
  h += "<text x='" + String(L) + "' y='" + String(H - 8) + "' fill='#8a9aa8' font-size='12'>" + dataTekst(t0, true) + "</text>";
  h += "<text x='" + String(R) + "' y='" + String(H - 8) + "' fill='#8a9aa8' font-size='12' text-anchor='end'>" + dataTekst(t1, true) + " (" + godz(t1 - t0) + ")</text></svg>";
  h += "<p><span style='color:#e0a030'>&#9632; " + String(TR("komora °C", "Bauraum °C")) + "</span> &nbsp; <span style='color:#46a0e6'>&#9632; " + TR("wentylator komory %", "Bauraum-Lüfter %") + "</span> &nbsp; <span style='color:#8a9aa8'>&#9632; " + TR("dysza (0-300 °C)", "Düse (0-300 °C)") + "</span> &nbsp; <span style='color:#dc463c'>- - 40 °C</span></p></div>";
  h += "<a href='/historia'>&larr; " + String(TR("historia", "Verlauf")) + "</a></body></html>";
  server.send(200, "text/html; charset=utf-8", h);
}

void wyslijPlikSD(const char* p, const char* typ) {
  File f = sdOk ? SD.open(p, FILE_READ) : File();
  if (!f) { server.send(404, "text/plain", "brak"); return; }
  server.streamFile(f, typ); f.close();
}
// usuwa jeden wiersz historii (numer linii w pliku); wykres i obrazek tylko gdy zaden inny wpis ich nie uzywa
void usunWpis() {
  long nrUs = server.arg("l").toInt(); String st = String(server.arg("f").toInt());
  if (sdOk) {
    File a = SD.open("/k2/historia.csv", FILE_READ), b = SD.open("/k2/historia.tmp", FILE_WRITE);
    int nr = 0; bool zostaje = false;
    if (a && b) {
      while (a.available()) {
        String l = a.readStringUntil('\n');
        if (nr++ == nrUs) continue;
        if (l.length() >= 10) { b.print(l); b.print('\n'); if (l.startsWith(st + ";")) zostaje = true; }
      }
    }
    if (a) a.close(); if (b) b.close();
    if (SD.exists("/k2/historia.tmp")) { SD.remove("/k2/historia.csv"); SD.rename("/k2/historia.tmp", "/k2/historia.csv"); }
    if (!zostaje) { SD.remove("/k2/t_" + st + ".csv"); SD.remove("/k2/p_" + st + ".png"); }
    liczStatystyki();
  }
  server.sendHeader("Location", "/historia?s=" + String(server.arg("s").toInt())); server.send(303, "text/plain", "");
}
// /osoba?o=0..2 (albo -1 = nikt): kto teraz drukuje
void wybierzOsobe() {
  if (server.hasArg("o")) ustawOsobe(server.arg("o").toInt());
  server.sendHeader("Location", "/"); server.send(303, "text/plain", "");
}
// /ustaw?f=<start druku>&o=<0..2 albo -1>: poprawia w historii, czyj to byl druk
void wpisOsoba() {
  long st = server.arg("f").toInt(); int o = server.arg("o").toInt();
  String nowa = (o >= 0 && o < OSOB) ? String(OSOBY[o]) : String("");
  if (sdOk && st > 0) {
    File a = SD.open("/k2/historia.csv", FILE_READ), b = SD.open("/k2/historia.tmp", FILE_WRITE);
    if (a && b) {
      String pref = String(st) + ";";
      while (a.available()) {
        String l = a.readStringUntil('\n');
        if (l.length() < 10) continue;
        if (l.startsWith(pref)) {
          l.trim();
          int sr = 0; for (unsigned i = 0; i < l.length(); i++) if (l[i] == ';') sr++;
          if (sr >= 8) l = l.substring(0, l.lastIndexOf(';'));   // 9. pole (osoba) juz jest - zdejmij
          l += ";" + nowa;
        }
        b.print(l); b.print('\n');
      }
      a.close(); b.close();
      SD.remove("/k2/historia.csv"); SD.rename("/k2/historia.tmp", "/k2/historia.csv");
    } else { if (a) a.close(); if (b) b.close(); SD.remove("/k2/historia.tmp"); }
    liczStatystyki();
  }
  server.sendHeader("Location", "/historia?s=" + String(server.arg("s").toInt())); server.send(303, "text/plain", "");
}
void wyslijObraz() { String p = "/k2/p_" + String(server.arg("f").toInt()) + ".png"; wyslijPlikSD(p.c_str(), "image/png"); }
void wyslijPodglad() { wyslijPlikSD("/k2/podglad.png", "image/png"); }
void wyslijHistorieCsv() { wyslijPlikSD("/k2/historia.csv", "text/csv"); }

// ---------------- KOPIA ZAPASOWA (v4.9) ----------------
// jeden plik tekstowy: [ustawienia] klucz=typ:wartosc  +  [historia] cala historia.csv z karty SD
// bez hasla WiFi i bez stanu trwajacego druku
struct KluczK { const char* k; char t; };   // t: i = int, f = float, b = bool, s = tekst
const KluczK KOPIA_KLUCZE[] = {
  { "szW", 'i' }, { "szPu", 'i' }, { "szZ", 'f' }, { "szA", 'i' }, { "cF", 'f' }, { "cK", 'f' }, { "gE", 'f' }, { "mW", 'f' },
  { "cfsSz", 's' }, { "cT0", 'i' }, { "cT1", 'i' }, { "cT2", 'i' }, { "cT3", 'i' }, { "cT4", 'i' }, { "zMig", 'b' },
  { "jasD", 'i' }, { "jasE", 'i' }, { "wygas", 'i' }, { "wygasD", 'b' }, { "obr", 'b' }, { "dzwiek", 'b' }, { "jz", 'i' },
  { "lgA", 'i' }, { "pal", 's' }, { "palOK", 'i' }, { "wkWl", 'b' }, { "wkB", 'i' }, { "wkK", 'i' }, { "wkO", 'i' }, { "wkP", 'i' }, { "wkX", 'i' }, { "ostD", 's' }
};
const int KOPIA_N = sizeof(KOPIA_KLUCZE) / sizeof(KOPIA_KLUCZE[0]);
void wyslijKopie() {
  struct tm t; char data[16] = "kopia";
  if (getLocalTime(&t, 10)) strftime(data, sizeof(data), "%Y-%m-%d", &t);
  server.sendHeader("Content-Disposition", String("attachment; filename=K2_Monitor_kopia_") + data + ".txt");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/plain; charset=utf-8", "");
  String h = "K2MONITOR-KOPIA 1\n# K2 Monitor - kopia zapasowa " + String(data) + " - autor Adam Bryks 2026\n[ustawienia]\n";
  for (int i = 0; i < KOPIA_N; i++) {
    const char* k = KOPIA_KLUCZE[i].k; if (!prefs.isKey(k)) continue;
    char tp = KOPIA_KLUCZE[i].t; String v;
    if (tp == 'i') v = String(prefs.getInt(k, 0)); else if (tp == 'f') v = String(prefs.getFloat(k, 0), 3);
    else if (tp == 'b') v = prefs.getBool(k, false) ? "1" : "0"; else { v = prefs.getString(k, ""); v.replace("\n", " "); }
    h += String(k) + "=" + tp + ":" + v + "\n";
  }
  h += "[historia]\n";
  server.sendContent(h);
  if (sdOk) {
    File f = SD.open("/k2/historia.csv", FILE_READ);
    if (f) { uint8_t b[512]; while (f.available()) { int n = f.read(b, sizeof(b)); if (n <= 0) break; server.sendContent((const char*)b, n); } f.close(); }
    File g = SD.open("/k2/lager.csv", FILE_READ);   // v5.1: Filamentlager (bez zdjec)
    if (g) { server.sendContent("\n[lager]\n"); uint8_t b[512]; while (g.available()) { int n = g.read(b, sizeof(b)); if (n <= 0) break; server.sendContent((const char*)b, n); } g.close(); }
  }
  server.sendContent("");
}
// przywracanie: plik wgrany ze strony Ustawienia trafia na karte jako /k2/przywroc.txt, potem jest czytany
File plikPrz; bool przOk = false;
void wgrajKopie() {
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START) { przOk = false; if (sdOk) { SD.remove("/k2/przywroc.txt"); plikPrz = SD.open("/k2/przywroc.txt", FILE_WRITE); } }
  else if (u.status == UPLOAD_FILE_WRITE) { if (plikPrz) plikPrz.write(u.buf, u.currentSize); }
  else if (u.status == UPLOAD_FILE_END) { if (plikPrz) { plikPrz.close(); przOk = true; } }
  else if (u.status == UPLOAD_FILE_ABORTED) { if (plikPrz) plikPrz.close(); SD.remove("/k2/przywroc.txt"); }
}
void przywrocKopie() {
  String msg;
  File f = (przOk && sdOk) ? SD.open("/k2/przywroc.txt", FILE_READ) : File();
  if (!sdOk) msg = TR("Brak karty SD - nie da się przywrócić.", "Keine SD-Karte - Wiederherstellen nicht möglich.");
  else if (!f || f.readStringUntil('\n').indexOf("K2MONITOR-KOPIA") < 0) { msg = TR("To nie jest plik kopii K2 Monitor.", "Das ist keine K2-Monitor-Sicherung."); if (f) f.close(); }
  else {
    int czesc = 0, nUst = 0, nHist = 0, nLg = 0; File hist, lg;
    while (f.available()) {
      String l = f.readStringUntil('\n'); l.replace("\r", "");
      if (l == "[ustawienia]") { czesc = 1; continue; }
      if (l == "[historia]") { czesc = 2; SD.remove("/k2/historia.tmp"); hist = SD.open("/k2/historia.tmp", FILE_WRITE); continue; }
      if (l == "[lager]") { czesc = 3; SD.remove("/k2/lager.tmp"); lg = SD.open("/k2/lager.tmp", FILE_WRITE); continue; }
      if (czesc == 1) {
        int r = l.indexOf('='); if (r < 1 || l.length() < (unsigned)r + 3 || l[r + 2] != ':') continue;
        String k = l.substring(0, r), v = l.substring(r + 3); char tp = l[r + 1];
        bool znany = false; for (int i = 0; i < KOPIA_N; i++) if (k == KOPIA_KLUCZE[i].k && tp == KOPIA_KLUCZE[i].t) znany = true;
        if (!znany) continue;
        if (tp == 'i') prefs.putInt(k.c_str(), v.toInt()); else if (tp == 'f') prefs.putFloat(k.c_str(), v.toFloat());
        else if (tp == 'b') prefs.putBool(k.c_str(), v == "1"); else prefs.putString(k.c_str(), v);
        nUst++;
      } else if (czesc == 2 && hist && l.length() > 5) { hist.print(l); hist.print('\n'); nHist++; }
      else if (czesc == 3 && lg && l.length() > 5) { lg.print(l); lg.print('\n'); nLg++; }
    }
    f.close();
    if (hist) { hist.close(); if (nHist > 0) { SD.remove("/k2/historia.csv"); SD.rename("/k2/historia.tmp", "/k2/historia.csv"); } else SD.remove("/k2/historia.tmp"); }
    if (lg) { lg.close(); if (nLg > 0) { SD.remove("/k2/lager.csv"); SD.rename("/k2/lager.tmp", "/k2/lager.csv"); } else SD.remove("/k2/lager.tmp"); }
    msg = String(TR("Przywrócono: ustawień ", "Wiederhergestellt: Einstellungen ")) + nUst + TR(", wpisów historii ", ", Verlaufseinträge ") + nHist + TR(". K2 Monitor uruchamia się ponownie...", ". K2 Monitor startet neu...");
    SD.remove("/k2/przywroc.txt");
    server.send(200, "text/html; charset=utf-8", "<meta charset='utf-8'><meta http-equiv='refresh' content='8;url=/'><body style='background:#141a21;color:#e8eef3;font-family:sans-serif;padding:20px'><h2>" + msg + "</h2></body>");
    delay(800); ESP.restart();
    return;
  }
  server.send(200, "text/html; charset=utf-8", "<meta charset='utf-8'><meta http-equiv='refresh' content='4;url=/ustawienia'><body style='background:#141a21;color:#e8eef3;font-family:sans-serif;padding:20px'><h2>" + msg + "</h2></body>");
}


// ---------------- FILAMENTLAGER - strony WWW (zawsze po niemiecku) ----------------
// ---- v5.6: paleta kolorow drukarki K2 (24 pola, numeracja jak na ekranie drukarki: rzedami od lewej) ----
// wartosci startowe sa tylko szacunkowe (ze zdjecia ekranu); prawdziwy kod kazdego koloru "uczy sie" na stronie /lager/farben ze slotu
// v5.7: wartosci startowe z tabeli Google AI (Adam) - nadal mozna je "nauczyc" ze slotu
const uint32_t PAL_DEF[24] = { 0xF4E076, 0xFF614B, 0x6C84FF, 0x9CFF4F, 0xBA552A, 0xFF1E1E, 0xFFFFFF, 0x9EA7AE, 0xCE58F8, 0x26EEEE, 0x66DBA2, 0xFC9DA9,
                               0xFF8B1F, 0x1B04AE, 0x000000, 0x7A92AC, 0x00A3FF, 0x90A530, 0x3DDF57, 0xFF37AF, 0xFFF014, 0xB2A1E1, 0x8A43FF, 0xFFA800 };
uint32_t pal[24] = { 0xF4E076, 0xFF614B, 0x6C84FF, 0x9CFF4F, 0xBA552A, 0xFF1E1E, 0xFFFFFF, 0x9EA7AE, 0xCE58F8, 0x26EEEE, 0x66DBA2, 0xFC9DA9,
                     0xFF8B1F, 0x1B04AE, 0x000000, 0x7A92AC, 0x00A3FF, 0x90A530, 0x3DDF57, 0xFF37AF, 0xFFF014, 0xB2A1E1, 0x8A43FF, 0xFFA800 };
uint32_t palOK = 1UL << 14;   // ktore numery sa juz nauczone z drukarki (bit n-1); czarny 15 = 000000 znany
void palZapisz() { String t; for (int i = 0; i < 24; i++) { char b[8]; snprintf(b, sizeof(b), "%06lx", (unsigned long)pal[i]); if (i) t += ","; t += b; } prefs.putString("pal", t); prefs.putInt("palOK", (int)palOK); }
void palLaden() {
  String t = prefs.getString("pal", ""); if (t.length() >= 24 * 6) { int a = 0; for (int i = 0; i < 24; i++) { int e = t.indexOf(',', a); if (e < 0) e = t.length(); pal[i] = strtoul(t.substring(a, e).c_str(), NULL, 16) & 0xFFFFFF; a = e + 1; } }
  palOK = (uint32_t)prefs.getInt("palOK", (int)palOK);
  for (int i = 0; i < 24; i++) if (!(palOK & (1UL << i))) pal[i] = PAL_DEF[i];   // v5.7: nienauczone numery -> nowe wartosci startowe
}
int palNr(uint32_t rgb) { rgb &= 0xFFFFFF; for (int i = 0; i < 24; i++) if (pal[i] == rgb) return i + 1; return 0; }
int palBlisko(uint32_t rgb) {   // najblizszy numer (podpowiedz)
  int best = 0; long bd = 1L << 30; for (int i = 0; i < 24; i++) { long dr = (long)((rgb >> 16) & 255) - ((pal[i] >> 16) & 255), dg = (long)((rgb >> 8) & 255) - ((pal[i] >> 8) & 255), db = (long)(rgb & 255) - (pal[i] & 255), d = dr * dr + dg * dg + db * db; if (d < bd) { bd = d; best = i + 1; } } return best;
}
String lagHex(uint32_t c) { char b[8]; snprintf(b, sizeof(b), "#%06lx", (unsigned long)(c & 0xFFFFFF)); return String(b); }
String lagKg(float g) { return kg(g < 0 ? 0 : g); }
String lagEuro(float v) { String s = String(v, 2); s.replace(".", ","); return s + " &euro;"; }
String lagPunkt(uint32_t c, int r) { return "<span style='display:inline-block;width:" + String(r) + "px;height:" + String(r) + "px;border-radius:50%;background:" + lagHex(c) + ";border:2px solid #3a4a5a;vertical-align:middle;margin-right:6px'></span>"; }
const char* LAG_CSS = "<style>.gr{display:grid;grid-template-columns:repeat(auto-fill,minmax(240px,1fr));gap:10px}"
  ".sp{background:#1f2a35;border-radius:12px;padding:10px;display:flex;gap:10px;align-items:center;color:#e8eef3;text-decoration:none}"
  ".sp img,.sp .dt{width:76px;height:76px;border-radius:10px;object-fit:cover;flex:none;background:#2b3846}.sp .dt{border-radius:50%;border:3px solid #3a4a5a;box-sizing:border-box}"
  ".sp div{flex:1;min-width:0}.mat{display:inline-block;background:#e0a030;color:#141a21;border-radius:6px;padding:1px 7px;font-weight:bold;font-size:14px}"
  ".lb{height:9px;background:#2b3846;border-radius:5px;overflow:hidden;margin:6px 0 3px}.lb i{display:block;height:100%}"
  ".kauf{border:2px solid #e05040}.kauf td{border-bottom:1px solid #2b3846;padding:7px 4px}h2{font-size:18px;margin:0 0 8px}"
  "label{display:block;color:#8a9aa8;font-size:14px}select{width:100%;padding:10px;margin:4px 0 12px;border-radius:8px;border:1px solid #3a4a5a;background:#0f1419;color:#fff;font-size:16px}"
  "input[type=color]{height:46px;padding:4px}.zw{display:grid;grid-template-columns:1fr 1fr;gap:0 12px}"
  ".sp{position:relative}.pn{position:absolute;right:10px;bottom:6px;font-size:26px;font-weight:bold;color:#fff}.nr{display:inline-block;min-width:26px;padding:1px 6px;border-radius:7px;background:#e8eef3;color:#141a21;font-weight:bold;text-align:center}</style>";

void stronaLager() {
  lagerSync();
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");
  String h = naglowek("K2 Monitor - Filamentlager", false);
  h += LAG_CSS;
  h += "<h1>&#129525; Filamentlager</h1>";
  if (!sdOk) { h += "<p>Keine SD-Karte - das Lager braucht die SD-Karte im K2 Monitor.</p></body></html>"; server.sendContent(h); server.sendContent(""); return; }
  // --- Nachkaufen ---
  int nK = 0;
  for (int i = 0; i < nLag; i++) {
    float r = lagRestLive(lag[i]); if (r >= lagAlarm) continue;
    if (!nK) h += "<div class='k kauf'><h2>&#128722; Nachkaufen</h2><small>Spulen mit weniger als " + String(lagAlarm) + " g</small><table>";
    nK++;
    int ersatz = 0; String m1 = lag[i].mat; m1.toUpperCase();
    for (int j = 0; j < nLag; j++) { if (j == i) continue; String m2 = lag[j].mat; m2.toUpperCase(); if (m2 == m1 && lag[j].rgb == lag[i].rgb && lagRestLive(lag[j]) >= lagAlarm) ersatz++; }
    h += "<tr><td>" + lagPunkt(lag[i].rgb, 22) + "<span class='mat'>" + esc(lag[i].mat.length() ? lag[i].mat : String("?")) + "</span> <b>" + esc(lag[i].farbe) + "</b> <small>" + esc(lag[i].marke) + "</small>"
      + (lag[i].slot >= 0 ? " <small style='color:#3fbf6a'>(im Drucker " + String(LAG_SLOT[lag[i].slot]) + ")</small>" : String("")) + "</td>"
      + "<td style='white-space:nowrap'>" + (r < 1 ? String("<span style='color:#e05040'>leer</span>") : "noch " + lagKg(r)) + "<br>"
      + (ersatz ? "<small style='color:#3fbf6a'>Ersatz im Lager: " + String(ersatz) + "</small>" : String("<small style='color:#e05040'>kaufen!</small>")) + "</td></tr>";
    if (h.length() > 3000) { server.sendContent(h); h = ""; }
  }
  if (nK) h += "</table></div>";
  // --- szpule w drukarce, ktorych nie ma w magazynie ---
  String bez = "";
  for (int s = 0; s < 5; s++) {
    if ((s < 4 && !cfsJest) || !lagSlotJest(s)) continue;
    bool ma = false; for (int i = 0; i < nLag; i++) if (lag[i].slot == s) ma = true;
    if (ma) continue;
    const SlotCFS& sl = slotN(s);
    float g = -1; if (s < 4) { bool rz; float p = cfsProc(s, rz); if (p >= 0) g = p / 100.0f * szpulaWaga; } else g = zewGramy();
    bez += "<tr><td>" + lagPunkt(sl.rgb, 18) + "<b>" + String(LAG_SLOT[s]) + "</b> " + (palNr(sl.rgb) ? "<span class='nr'>Nr " + String(palNr(sl.rgb)) + "</span> " : String("")) + esc(sl.typ) + " <small>" + esc(sl.nazwa) + (g >= 0 ? " · ~" + lagKg(g) : String("")) + " · " + lagHex(sl.rgb) + "</small></td><td><a href='/lager/neu?slot=" + String(s) + "'>Ins Lager aufnehmen</a></td></tr>";
    // v5.2: albo polacz z szpula, ktora juz jest w magazynie (np. inny kod koloru niz w drukarce)
    String op = "";
    for (int i = 0; i < nLag; i++) if (lag[i].slot < 0 && matPasst(lag[i].mat, sl.typ)) op += "<option value='" + String(lag[i].id) + "'>" + esc(lag[i].mat) + " " + esc(lag[i].farbe) + " (" + lagKg(lag[i].rest) + ")</option>";
    if (op.length()) bez += "<tr><td colspan='2'><form method='POST' action='/lager/link' style='display:flex;gap:8px;align-items:center;margin:0 0 6px'><input type='hidden' name='slot' value='" + String(s) + "'><small style='white-space:nowrap'>oder ist das:</small><select name='id' style='margin:0'>" + op + "</select><button style='margin:0;white-space:nowrap'>Verbinden</button></form></td></tr>";
  }
  if (bez.length()) h += "<div class='k'><h2>&#128424; Im Drucker, aber nicht im Lager</h2><table>" + bez + "</table></div>";
  // --- podsumowanie ---
  { float sumG = 0, wert = 0; String mats[10]; float matG[10]; int nm = 0;
    for (int i = 0; i < nLag; i++) {
      float r = lagRestLive(lag[i]); sumG += r; if (lag[i].netto > 0) wert += lag[i].preis * constrain(r / lag[i].netto, 0.0f, 1.0f);
      String m = lag[i].mat.length() ? lag[i].mat : String("?"); m.toUpperCase(); int k = -1;
      for (int j = 0; j < nm; j++) if (mats[j] == m) k = j;
      if (k < 0 && nm < 10) { k = nm++; mats[k] = m; matG[k] = 0; }
      if (k >= 0) matG[k] += r;
    }
    h += "<div class='k'><b>" + String(nLag) + " Spulen · " + lagKg(sumG) + "</b> <small>(Wert ca. " + lagEuro(wert) + ")</small><br><small>";
    for (int j = 0; j < nm; j++) h += (j ? " · " : "") + esc(mats[j]) + " " + lagKg(matG[j]);
    h += "</small></div>";
  }
  h += "<a class='b' href='/lager/farben' style='background:#2b3846;color:#fff'>&#127912; Farben-Nummern 1-24</a> ";
  h += "<a class='b' href='/lager/etiketten' style='background:#2b3846;color:#fff'>&#127991; QR-Etiketten</a> ";
  h += "<a class='b' href='/lager/neu'>+ Neue Spule</a><a class='b' href='/lager/mehrere' style='background:#3a4a5a;color:#fff'>+ Mehrere Spulen auf einmal</a><br><br>";
  server.sendContent(h); h = "";
  // --- lista: posortowana po materiale i kolorze ---
  int idx[LAG_N]; for (int i = 0; i < nLag; i++) idx[i] = i;
  for (int i = 1; i < nLag; i++) {
    int v = idx[i], j = i - 1;
    while (j >= 0) {
      String a = lag[idx[j]].mat + "|" + lag[idx[j]].farbe, b = lag[v].mat + "|" + lag[v].farbe; a.toUpperCase(); b.toUpperCase();
      if (a.compareTo(b) <= 0) break;
      idx[j + 1] = idx[j]; j--;
    }
    idx[j + 1] = v;
  }
  h += "<div class='gr'>";
  for (int n = 0; n < nLag; n++) {
    const LSpule& s = lag[idx[n]];
    float r = lagRestLive(s); int pr = s.netto > 0 ? (int)constrain(r * 100.0f / s.netto, 0.0f, 100.0f) : 0;
    String kol = r < lagAlarm ? "#e05040" : (pr < 35 ? "#e0a030" : "#3fbf6a");
    h += "<a class='sp' href='/lager/neu?id=" + String(s.id) + "'>";
    if (s.fv > 0) h += "<img src='/lager/bild?id=" + String(s.id) + "&v=" + String(s.fv) + "' loading='lazy'>";
    else h += "<span class='dt' style='background:" + lagHex(s.rgb) + "'></span>";
    { int pn = palNr(s.rgb); if (pn) h += "<span class='pn' title='Farbe Nr " + String(pn) + " im Drucker'>" + String(pn) + "</span>"; }
    h += "<div><span class='mat'>" + esc(s.mat.length() ? s.mat : String("?")) + "</span> " + lagPunkt(s.rgb, 14) + "<b>" + esc(s.farbe) + "</b><br><small>" + esc(s.marke) + (s.preis > 0 ? " · " + lagEuro(s.preis) : String("")) + "</small>";
    h += "<div class='lb'><i style='width:" + String(pr) + "%;background:" + kol + "'></i></div><small style='color:" + kol + "'>" + lagKg(r) + "</small><small> von " + lagKg(s.netto) + "</small><br>";
    h += s.slot >= 0 ? "<small style='color:#3fbf6a'>&#9679; im Drucker: " + String(LAG_SLOT[s.slot]) + "</small>" : "<small>" + esc(s.ort.length() ? s.ort : String("-")) + "</small>";
    h += "</div></a>";
    if (h.length() > 3000) { server.sendContent(h); h = ""; }
  }
  h += "</div>";
  if (!nLag) h += "<p><small>Noch keine Spulen im Lager. Oben \"+ Neue Spule\" - oder Spulen aus dem Drucker \"Ins Lager aufnehmen\".</small></p>";
  h += "<div class='k' style='margin-top:14px'><form method='POST' action='/lager/alarm'><label>Nachkaufen-Warnung unter (g)</label><input name='a' type='number' min='0' max='1000' value='" + String(lagAlarm) + "'><button>Speichern</button></form>";
  h += "<small>Spulen mit derselben Farbe wie im Drucker werden automatisch verbunden - nach jedem Druck zieht der K2 Monitor die Gramm ab. "
       "Fotos liegen nur auf der SD-Karte (Ordner k2/lager); die Sicherung (Einstellungen) enthält die Liste, aber keine Fotos.</small></div>";
  h += "<p><small>K2 Monitor v5.8 - autor Adam Bryks 2026</small></p></body></html>";
  server.sendContent(h); server.sendContent("");
}

// v5.8: strona jednej szpuli - tu prowadzi kod QR z naklejki (krotki adres = maly, latwy do zeskanowania kod)
void stronaSpule() {
  lagerSync();
  int k = lagZnajdz(server.arg("id").toInt());
  String h = naglowek("K2 Monitor - Spule", false);
  h += LAG_CSS;
  if (k < 0) {
    h += "<h1>Spule nicht gefunden</h1><p><small>Diese Spule ist nicht (mehr) im Lager - vielleicht gelöscht.</small></p><a class='b' href='/lager'>Zum Lager</a></body></html>";
    server.send(200, "text/html; charset=utf-8", h); return;
  }
  const LSpule& s = lag[k];
  float r = lagRestLive(s); int pr = s.netto > 0 ? (int)constrain(r * 100.0f / s.netto, 0.0f, 100.0f) : 0;
  String kol = r < lagAlarm ? "#e05040" : (pr < 35 ? "#e0a030" : "#3fbf6a");
  int pn = palNr(s.rgb);
  h += "<div class='k' style='text-align:center'>";
  if (s.fv > 0) h += "<img src='/lager/bild?id=" + String(s.id) + "&v=" + String(s.fv) + "' style='width:100%;max-width:300px;border-radius:12px;background:#2b3846'>";
  else h += "<span style='display:inline-block;width:120px;height:120px;border-radius:50%;background:" + lagHex(s.rgb) + ";border:4px solid #3a4a5a'></span>";
  h += "<h1 style='font-size:28px;margin:12px 0 4px'><span class='mat'>" + esc(s.mat.length() ? s.mat : String("?")) + "</span> " + lagPunkt(s.rgb, 22) + esc(s.farbe) + "</h1>";
  h += "<small>" + esc(s.marke) + (s.preis > 0 ? " · " + lagEuro(s.preis) : String("")) + (pn ? " · Drucker-Farbe Nr " + String(pn) : String("")) + "</small>";
  h += "<div style='font-size:44px;font-weight:bold;color:" + kol + ";margin:16px 0 2px'>" + lagKg(r) + "</div><small>von " + lagKg(s.netto) + " (" + String(pr) + " %)</small>";
  h += "<div class='bar' style='margin:12px 0'><i style='width:" + String(pr) + "%;background:" + kol + "'></i></div>";
  if (r < lagAlarm) h += "<p style='color:#e05040;font-weight:bold;font-size:18px'>&#128722; Nachkaufen!</p>";
  h += s.slot >= 0 ? "<p style='color:#3fbf6a;font-size:18px'>&#9679; im Drucker: " + String(LAG_SLOT[s.slot]) + "</p>" : "<p style='font-size:18px'>&#128205; " + esc(s.ort.length() ? s.ort : String("-")) + "</p>";
  h += "</div><a class='b' href='/lager/neu?id=" + String(s.id) + "'>&#9998; Bearbeiten</a><a class='b' href='/lager' style='background:#3a4a5a;color:#fff'>&#129525; Zum Lager</a>";
  h += "<p><small>Spule #" + String(s.id) + " · K2 Monitor v5.8 - autor Adam Bryks 2026</small></p></body></html>";
  server.send(200, "text/html; charset=utf-8", h);
}

// v5.8: naklejki z kodem QR do wydruku (A4, 50 x 25 mm, linie do ciecia). Kod QR robi przegladarka (biblioteka z internetu).
void stronaEtiketten() {
  lagerSync();
  int tylko = server.arg("id").toInt();
  String ip = WiFi.localIP().toString();
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/html; charset=utf-8", "");
  String h = naglowek("K2 Monitor - QR-Etiketten", false);
  h += "<style>@page{size:A4;margin:8mm}#bl{background:#fff;padding:5mm;border-radius:8px;line-height:0}"
       ".et{display:inline-flex;align-items:center;gap:2mm;width:50mm;height:25mm;box-sizing:border-box;border:1px dashed #999;padding:1.5mm 2mm;margin:0 -1px -1px 0;"
       "background:#fff;color:#000;vertical-align:top;overflow:hidden;font-family:Arial,sans-serif;line-height:1.15}"
       ".et .q{width:21mm;height:21mm;flex:none}.et .q img,.et .q canvas{width:21mm!important;height:21mm!important}"
       "#bl.qd .et{flex-direction:column;justify-content:center;width:35mm;height:35mm;gap:.6mm;padding:1.5mm;text-align:center}"
       "#bl.qd .et .q,#bl.qd .et .q img,#bl.qd .et .q canvas{width:25mm!important;height:25mm!important}"
       "#bl.qd .et b{display:inline;font-size:8.5pt;margin:0 .6mm}#bl.qd .et span{display:none}"
       ".et b{font-size:11pt;display:block}.et span{font-size:8pt;display:block;color:#333}.et i{display:inline-block;width:3mm;height:3mm;border-radius:50%;border:1px solid #555;vertical-align:middle;margin-right:1mm}"
       ".wy{margin:10px 0}.wy label{display:inline-flex;align-items:center;margin:0 14px 8px 0;color:#e8eef3;font-size:15px}.wy input{width:20px;height:20px;margin:0 6px 0 0}"
       "@media print{body{background:#fff;padding:0;margin:0;max-width:none}.nav,.np{display:none!important}#bl{padding:0;border-radius:0}}</style>";
  h += "<div class='np'><h1>&#127991; QR-Etiketten</h1><div class='k'><small>Etiketten auf Papier oder Klebefolie drucken (Druckeinstellung: <b>Skalierung 100 %</b>), ausschneiden und auf die Box kleben. "
       "QR mit dem Handy scannen - zeigt Material, Farbe und wie viel noch da ist. Funktioniert im Heim-WLAN (Adresse " + ip + ").</small><div class='wy'>";
  for (int i = 0; i < nLag; i++) {
    const LSpule& s = lag[i]; bool an = !tylko || s.id == tylko;
    h += "<label><input type='checkbox' data-e='" + String(s.id) + "'" + (an ? " checked" : "") + ">" + lagPunkt(s.rgb, 14) + esc(s.mat) + " " + esc(s.farbe) + "</label>";
    if (h.length() > 3000) { server.sendContent(h); h = ""; }
  }
  h += "</div><label style='color:#8a9aa8'>Form</label><select id='fo' onchange=\"document.getElementById('bl').className=this.value;try{localStorage.k2et=this.value}catch(e){}\" style='max-width:320px'>"
       "<option value='qd'>Quadrat 35 x 35 mm (nur QR + Farbe)</option><option value=''>Rechteck 50 x 25 mm (QR + Marke, Nr)</option></select><br>";
  h += "<button onclick='al(1)'>Alle</button><button onclick='al(0)' style='background:#3a4a5a;color:#fff'>Keine</button><button onclick='print()'>&#128424; Drucken</button> <span id='st'></span></div></div><div id='bl' class='qd'>";
  for (int i = 0; i < nLag; i++) {
    const LSpule& s = lag[i]; bool an = !tylko || s.id == tylko; int pn = palNr(s.rgb);
    h += "<div class='et' id='e" + String(s.id) + "'" + (an ? "" : " style='display:none'") + "><div class='q' data-u='http://" + ip + "/s?id=" + String(s.id) + "'></div><div>"
         "<b>" + esc(s.mat.length() ? s.mat : String("?")) + "</b><b><i style='background:" + lagHex(s.rgb) + "'></i>" + esc(s.farbe) + "</b><span>" + esc(s.marke) + "</span>"
         "<span>" + (pn ? "Nr " + String(pn) + " · " : String("")) + "#" + String(s.id) + "</span></div></div>";
    if (h.length() > 3000) { server.sendContent(h); h = ""; }
  }
  h += "</div>";
  if (!nLag) h += "<p><small>Noch keine Spulen im Lager.</small></p>";
  h += "<script>function al(v){document.querySelectorAll('[data-e]').forEach(function(c){c.checked=!!v;c.onchange()})}"
       "document.querySelectorAll('[data-e]').forEach(function(c){c.onchange=function(){document.getElementById('e'+c.dataset.e).style.display=c.checked?'':'none'}});"
       "try{var f=localStorage.k2et;if(f!=null){document.getElementById('fo').value=f;document.getElementById('bl').className=f}}catch(e){}"
       "function qr(){document.querySelectorAll('.q').forEach(function(d){new QRCode(d,{text:d.dataset.u,width:200,height:200,correctLevel:QRCode.CorrectLevel.M})})}</script>"
       "<script src='https://cdnjs.cloudflare.com/ajax/libs/qrcodejs/1.0.0/qrcode.min.js' onload='qr()' "
       "onerror=\"document.getElementById('st').textContent='Kein Internet - die QR-Codes brauchen kurz Internet (Bibliothek).'\"></script>";
  h += "<p class='np'><small>K2 Monitor v5.8 - autor Adam Bryks 2026</small></p></body></html>";
  server.sendContent(h); server.sendContent("");
}

// formularz: nowa szpula / bearbeiten (?id=) / z drukarki (?slot=)
void stronaLagerForm() {
  int id = server.arg("id").toInt(), k = id > 0 ? lagZnajdz(id) : -1;
  LSpule s; s.id = 0; s.rgb = 0x808080; s.netto = szpulaWaga > 0 ? szpulaWaga : 1000; s.rest = s.netto; s.preis = 0; s.slot = -1; s.fv = 0;
  if (k >= 0) s = lag[k];
  else if (server.hasArg("kopie") && lagZnajdz(server.arg("kopie").toInt()) >= 0) {   // v5.3: kopia innej szpuli (bez zdjecia, pelna)
    s = lag[lagZnajdz(server.arg("kopie").toInt())]; s.id = 0; s.fv = 0; s.slot = -1; s.rest = s.netto; s.farbe = "";
  }
  else if (server.hasArg("slot")) {
    int sl = constrain((int)server.arg("slot").toInt(), 0, 4);
    if (lagSlotJest(sl)) {
      const SlotCFS& c = slotN(sl); s.rgb = c.rgb; s.mat = c.typ; s.marke = c.nazwa; s.ort = sl < 4 ? "CFS" : "Hinten am Drucker";
      float g = -1; if (sl < 4) { bool rz; float p = cfsProc(sl, rz); if (p >= 0) g = p / 100.0f * szpulaWaga; } else g = zewGramy();
      if (g >= 0) s.rest = g;
    }
  }
  String h = naglowek("K2 Monitor - Spule", false);
  h += LAG_CSS;
  h += "<h1>" + String(k >= 0 ? "Spule bearbeiten" : "Neue Spule") + "</h1><form id='f' class='k' onsubmit='return sp(event)'><input type='hidden' name='id' value='" + String(k >= 0 ? s.id : 0) + "'>";
  h += "<label>Foto</label><p style='margin:4px 0 12px'><img id='pv' src='" + String(s.fv > 0 ? "/lager/bild?id=" + String(s.id) + "&v=" + String(s.fv) : String("")) + "' style='width:140px;height:140px;object-fit:cover;border-radius:10px;background:#2b3846;" + String(s.fv > 0 ? "" : "display:none") + "'></p>";
  h += "<input type='file' id='fo' accept='image/*'>";
  // kolor z drukarki
  String opt = "";
  for (int i = 0; i < 5; i++) if ((i == 4 || cfsJest) && lagSlotJest(i)) { const SlotCFS& c = slotN(i); opt += "<option value='" + lagHex(c.rgb) + "' data-t='" + esc(c.typ) + "' data-n='" + esc(c.nazwa) + "'>" + String(LAG_SLOT[i]) + ": " + esc(c.typ) + " " + esc(c.nazwa) + " (" + lagHex(c.rgb) + ")</option>"; }
  if (opt.length()) h += "<label>Farbe aus dem Drucker übernehmen</label><select id='zd' onchange='zd1()'><option value=''>-</option>" + opt + "</select>";
  { String po = "<option value=''>-</option>"; int cur = palNr(s.rgb);
    for (int i = 0; i < 24; i++) po += "<option value='" + lagHex(pal[i]) + "'" + (cur == i + 1 ? " selected" : "") + " style='background:" + lagHex(pal[i]) + ";color:" + ((((pal[i] >> 16) & 255) * 3 + ((pal[i] >> 8) & 255) * 6 + (pal[i] & 255)) > 1280 ? "#000" : "#fff") + "'>Nr " + String(i + 1) + (palOK & (1UL << i) ? "" : " (noch nicht gelernt)") + "</option>";
    h += "<label>Drucker-Farbe Nr (wie am Drucker gewählt)</label><select id='pnr' onchange=\"if(this.value){document.getElementById('rgb').value=this.value;document.getElementById('hx').textContent=this.value}\">" + po + "</select>"; }
  h += "<div class='zw'><div><label>Material</label><input name='mat' list='lmat' value='" + esc(s.mat) + "' placeholder='PLA, PETG...'></div>";
  h += "<div><label>Marke</label><input name='marke' list='lmk' value='" + esc(s.marke) + "'></div>";
  h += "<div><label>Farbe (Name)</label><input name='farbe' value='" + esc(s.farbe) + "' placeholder='Schwarz'></div>";
  h += "<div><label>Farbe</label><input type='color' name='rgb' id='rgb' value='" + lagHex(s.rgb) + "' oninput=\"document.getElementById('hx').textContent=this.value\"><small id='hx'>" + lagHex(s.rgb) + "</small></div>";
  h += "<div><label>Spule netto (g)</label><input name='netto' id='ne' type='number' min='0' max='5000' value='" + String(s.netto) + "'></div>";
  h += "<div><label>Noch übrig (g)</label><input name='rest' id='re' type='number' step='1' min='0' max='5000' value='" + String((int)lroundf(s.rest)) + "'></div>";
  h += "<div><label>oder: Küchenwaage mit Spule (g)</label><input name='waage' type='number' min='0' max='6000' placeholder='leer lassen'></div>";
  h += "<div><label>leere Spule wiegt (g)</label><input name='leer' type='number' min='0' max='1000' value='" + String(pustaSzpula) + "'></div>";
  h += "<div><label>Preis (&euro;)</label><input name='preis' inputmode='decimal' value='" + (s.preis > 0 ? String(s.preis, 2) : String("")) + "'></div>";
  h += "<div><label>Wo liegt sie?</label><input name='ort' list='lort' value='" + esc(s.ort) + "'></div></div>";
  if (s.slot >= 0) h += "<p><small style='color:#3fbf6a'>&#9679; Im Drucker: " + String(LAG_SLOT[s.slot]) + " - der Rest wird nach jedem Druck automatisch abgezogen.</small></p>";
  h += "<p><small>Damit die Spule mit dem Drucker verbunden wird, muss die Farbe genau wie im Drucker sein - am besten oben \"Farbe aus dem Drucker übernehmen\".</small></p>";
  h += "<button id='bt'>Speichern</button> <button type='button' onclick=\"document.getElementById('re').value=document.getElementById('ne').value\" style='background:#3a4a5a;color:#fff'>Neue volle Spule</button> <a href='/lager'>Abbrechen</a> <span id='st'></span></form>";
  if (k >= 0) h += "<p><a class='b' href='/lager/neu?kopie=" + String(s.id) + "' style='background:#3a4a5a;color:#fff'>&#128203; Kopieren (noch eine Spule davon)</a>"
                   "<a class='b' href='/lager/etiketten?id=" + String(s.id) + "' style='background:#3a4a5a;color:#fff'>&#127991; QR-Etikett</a></p>";
  if (k >= 0) h += "<form method='POST' action='/lager/del' onsubmit=\"return confirm('Diese Spule aus dem Lager löschen?')\"><input type='hidden' name='id' value='" + String(s.id) + "'><button style='background:#e05040;color:#fff'>Spule löschen (leer / weg)</button></form>";
  // listy podpowiedzi
  h += "<datalist id='lmat'><option>PLA<option>PLA+<option>PLA Matt<option>PLA Silk<option>PETG<option>ABS<option>ASA<option>TPU<option>PA<option>PC</datalist>";
  h += "<datalist id='lmk'><option>SUNLU<option>Creality<option>eSUN<option>Elegoo<option>Geeetech<option>Jayo<option>Polymaker<option>Bambu Lab";
  for (int i = 0; i < nLag; i++) { bool juz = false; for (int j = 0; j < i; j++) if (lag[j].marke == lag[i].marke) juz = true; if (!juz && lag[i].marke.length()) h += "<option>" + esc(lag[i].marke); }
  h += "</datalist><datalist id='lort'><option>CFS<option>Hinten am Drucker<option>Schrank<option>Trockenbox<option>Kiste";
  for (int i = 0; i < nLag; i++) { bool juz = false; for (int j = 0; j < i; j++) if (lag[j].ort == lag[i].ort) juz = true; if (!juz && lag[i].ort.length()) h += "<option>" + esc(lag[i].ort); }
  h += "</datalist>";
  // zdjecie zmniejszane w przegladarce (max 480 px, JPG) - szybko i malo miejsca na karcie
  h += "<script>var fo=document.getElementById('fo'),bl=null;"
       "fo.onchange=function(){var f=fo.files[0];if(!f)return;var im=new Image();im.onload=function(){var m=480,w=im.width,hh=im.height,s=Math.min(1,m/Math.max(w,hh));"
       "var c=document.createElement('canvas');c.width=Math.round(w*s);c.height=Math.round(hh*s);c.getContext('2d').drawImage(im,0,0,c.width,c.height);"
       "c.toBlob(function(b){bl=b;var p=document.getElementById('pv');p.src=URL.createObjectURL(b);p.style.display='';},'image/jpeg',0.82);};im.src=URL.createObjectURL(f);};"
       "function zd1(){var s=document.getElementById('zd'),o=s.options[s.selectedIndex];if(!o.value)return;document.getElementById('rgb').value=o.value;document.getElementById('hx').textContent=o.value;"
       "var f=document.getElementById('f');if(!f.mat.value)f.mat.value=o.dataset.t;if(!f.marke.value)f.marke.value=o.dataset.n;}"
       "function sp(e){e.preventDefault();var f=document.getElementById('f'),st=document.getElementById('st');document.getElementById('bt').disabled=true;st.textContent=' speichere...';"
       "fetch('/lager/save',{method:'POST',body:new URLSearchParams(new FormData(f))}).then(function(r){if(!r.ok)throw r.status;return r.text();}).then(function(id){"
       "if(!bl){location='/lager';return;}var d=new FormData();d.append('f',bl,'foto.jpg');st.textContent=' Foto wird hochgeladen...';"
       "return fetch('/lager/foto?id='+id,{method:'POST',body:d}).then(function(){location='/lager';});})"
       ".catch(function(x){st.textContent=' Fehler ('+x+')';document.getElementById('bt').disabled=false;});return false;}</script>";
  h += "</body></html>";
  server.send(200, "text/html; charset=utf-8", h);
}
// v5.6: strona numerow kolorow drukarki (nauka ze slotu + tabela do wydruku)

void stronaFarben() {

  String h = naglowek("K2 Monitor - Farben-Nummern", false);

  h += LAG_CSS;

  h += "<style>.pt{display:grid;grid-template-columns:repeat(6,1fr);gap:14px;background:#fff;color:#000;padding:16px;border-radius:12px}"

       ".pt div{text-align:center;font-size:12px}.pt b{display:flex;align-items:center;justify-content:center;width:64px;height:64px;margin:0 auto 4px;border-radius:50%;border:2px solid #888;font-size:26px}"

       "@media print{body{background:#fff!important}.noprint{display:none!important}.pt{padding:0}}</style>";

  h += "<div class='noprint'><h1>&#127912; Farben-Nummern 1-24</h1><p><small>Die Nummern sind wie die Farben am Drucker-Bildschirm (Farbe wählen) - Reihe für Reihe von links: 1-6, 7-12, 13-18, 19-24. "

       "Am Anfang sind die Farben nur geschätzt. So lernt der K2 Monitor die echte Farbe: Spule in den CFS, am Drucker die Farbe Nr X wählen, dann hier beim Slot Nr X einstellen und \"Lernen\" drücken.</small></p>";

  // nauka ze slotow

  String sl = "";

  for (int i = 0; i < 5; i++) {

    if ((i < 4 && !cfsJest) || !lagSlotJest(i)) continue;

    const SlotCFS& c = slotN(i); int pn = palNr(c.rgb), sug = pn ? pn : palBlisko(c.rgb);

    String op; for (int n = 1; n <= 24; n++) op += "<option value='" + String(n) + "'" + (n == sug ? " selected" : "") + ">Nr " + String(n) + "</option>";

    sl += "<tr><td>" + lagPunkt(c.rgb, 20) + "<b>" + String(LAG_SLOT[i]) + "</b> " + esc(c.typ) + " <small>" + lagHex(c.rgb) + "</small></td><td>"

       + (pn ? "<span class='nr'>Nr " + String(pn) + "</span>" : String("<small style='color:#e0a030'>unbekannt</small>")) + "</td>"

       + "<td><form method='POST' action='/lager/farben' style='display:flex;gap:6px;margin:0'><input type='hidden' name='slot' value='" + String(i) + "'><select name='n' style='margin:0'>" + op + "</select><button style='margin:0'>Lernen</button></form></td></tr>";

  }

  h += "<div class='k'><h2>Farbe vom Drucker lernen</h2>" + (sl.length() ? "<table>" + sl + "</table>" : String("<small>Keine Spule im Drucker gemeldet.</small>")) + "</div>";

  // lista 24

  int nOK = 0; for (int i = 0; i < 24; i++) if (palOK & (1UL << i)) nOK++;

  h += "<div class='k'><h2>Alle 24 Farben <small>(" + String(nOK) + " von 24 gelernt)</small></h2><table>";

  for (int i = 0; i < 24; i++) {

    bool ok = palOK & (1UL << i);

    h += "<tr><td><span class='nr'>" + String(i + 1) + "</span></td><td>" + lagPunkt(pal[i], 22) + "</td><td><form method='POST' action='/lager/farben' style='display:flex;gap:6px;margin:0'><input type='hidden' name='n' value='" + String(i + 1) + "'>"

       + "<input name='hex' value='" + lagHex(pal[i]) + "' style='width:100px;margin:0'><button style='margin:0'>OK</button></form></td><td>"

       + (ok ? String("<small style='color:#3fbf6a'>&#10004; vom Drucker</small>") : String("<small style='color:#e0a030'>geschätzt</small>")) + "</td></tr>";

  }

  h += "</table></div><p><button onclick='window.print()'>&#128424; Tabelle drucken</button> <a href='/lager'>Zurück zum Lager</a></p></div>";

  // tabela do wydruku

  h += "<div class='pt'>";

  for (int i = 0; i < 24; i++) {

    uint32_t c = pal[i]; bool hell = (((c >> 16) & 255) * 3 + ((c >> 8) & 255) * 6 + (c & 255)) > 1280;

    h += "<div><b style='background:" + lagHex(c) + ";color:" + String(hell ? "#000" : "#fff") + "'>" + String(i + 1) + "</b>" + lagHex(c) + "</div>";

  }

  h += "</div><p class='noprint'><small>K2 Monitor v5.8 - autor Adam Bryks 2026</small></p></body></html>";

  server.send(200, "text/html; charset=utf-8", h);

}

void farbenZapisz() {

  int n = server.arg("n").toInt();

  if (n >= 1 && n <= 24) {

    if (server.hasArg("slot")) {

      int sl = constrain((int)server.arg("slot").toInt(), 0, 4);

      if (lagSlotJest(sl)) {

        uint32_t c = slotN(sl).rgb & 0xFFFFFF;

        for (int i = 0; i < 24; i++) if (i != n - 1 && pal[i] == c && !(palOK & (1UL << i))) pal[i] ^= 0x010101;   // szacunkowa o tym samym kodzie - odsun

        pal[n - 1] = c; palOK |= 1UL << (n - 1);

      }

    } else if (server.hasArg("hex")) {

      String x = server.arg("hex"); x.trim(); x.replace("#", "");

      if (x.length() == 6) { pal[n - 1] = strtoul(x.c_str(), NULL, 16) & 0xFFFFFF; palOK |= 1UL << (n - 1); }

    }

    palZapisz();

  }

  server.sendHeader("Location", "/lager/farben"); server.send(303);

}

float lagLiczba(const String& n) { String a = server.arg(n); a.trim(); a.replace(",", "."); return a.toFloat(); }
void lagerZapisz() {
  if (!sdOk) { server.send(500, "text/plain", "keine SD-Karte"); return; }
  int id = server.arg("id").toInt(), k = id > 0 ? lagZnajdz(id) : -1;
  if (k < 0) {
    if (nLag >= LAG_N) { server.send(507, "text/plain", "Lager voll (max 60)"); return; }
    k = nLag++; lag[k].id = lagNext++; lag[k].slot = -1; lag[k].fv = 0;
  }
  LSpule& s = lag[k];
  uint32_t staryRgb = s.rgb; float staryRest = s.rest;
  s.marke = lagCzysc(server.arg("marke"), 30); s.mat = lagCzysc(server.arg("mat"), 16); s.farbe = lagCzysc(server.arg("farbe"), 30); s.ort = lagCzysc(server.arg("ort"), 30);
  s.rgb = kolorHex(server.arg("rgb"));
  s.netto = constrain((int)lagLiczba("netto"), 0, 5000); if (!s.netto) s.netto = 1000;
  s.preis = constrain(lagLiczba("preis"), 0.0f, 999.0f);
  String w = server.arg("waage"); w.trim();
  s.rest = w.length() ? lagLiczba("waage") - lagLiczba("leer") : lagLiczba("rest");
  s.rest = constrain(s.rest, 0.0f, 5000.0f);
  if (s.slot >= 0) {
    if (s.rgb != staryRgb) s.slot = -1;   // inny kolor - lagerSync polaczy od nowa
    else if (fabsf(s.rest - staryRest) > 0.5f && szpulaWaga > 0) { szpUstaw(slotKlucz(s.slot), constrain(s.rest / szpulaWaga * 100.0f, 0.0f, 100.0f)); szpZapisz(); cfsPrzelicz(); }
  }
  lagerSpeichern(); lagerSync();
  wyczyscPodpisy(); podpis[0] = "";
  server.send(200, "text/plain", String(s.id));
}
File plikFoto;
void lagerFotoUp() {
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START) { if (sdOk) { SD.remove("/k2/lager/neu.tmp"); plikFoto = SD.open("/k2/lager/neu.tmp", FILE_WRITE); } }
  else if (u.status == UPLOAD_FILE_WRITE) { if (plikFoto && u.totalSize < 600000) plikFoto.write(u.buf, u.currentSize); }
  else if (u.status == UPLOAD_FILE_END) {
    if (plikFoto) plikFoto.close();
    int k = lagZnajdz(server.arg("id").toInt());
    if (k >= 0 && sdOk) { String p = "/k2/lager/" + String(lag[k].id) + ".jpg"; SD.remove(p); SD.rename("/k2/lager/neu.tmp", p); lag[k].fv++; lagerSpeichern(); }
  }
  else if (u.status == UPLOAD_FILE_ABORTED) { if (plikFoto) plikFoto.close(); SD.remove("/k2/lager/neu.tmp"); }
}
void lagerFotoFertig() { server.send(200, "text/plain", "ok"); }
void lagerBild() {
  String p = "/k2/lager/" + String(server.arg("id").toInt()) + ".jpg";
  File f = sdOk ? SD.open(p, FILE_READ) : File();
  if (!f) { server.send(404, "text/plain", "kein Foto"); return; }
  server.sendHeader("Cache-Control", "max-age=31536000");
  server.streamFile(f, "image/jpeg"); f.close();
}
void lagerLoeschen() {
  int k = lagZnajdz(server.arg("id").toInt());
  if (k >= 0) {
    if (sdOk) SD.remove("/k2/lager/" + String(lag[k].id) + ".jpg");
    for (int i = k; i < nLag - 1; i++) lag[i] = lag[i + 1];
    nLag--; lagerSpeichern();
    wyczyscPodpisy(); podpis[0] = "";
  }
  server.sendHeader("Location", "/lager"); server.send(303, "text/plain", "");
}
// v5.3: kilka szpul naraz (np. paczka 10 kolorow): wspolne dane + lista "Nazwa #rrggbb", jedna linia = jedna szpula
void stronaLagerMehrere() {
  String h = naglowek("K2 Monitor - Mehrere Spulen", false);
  h += LAG_CSS;
  h += "<h1>Mehrere Spulen auf einmal</h1><form method='POST' action='/lager/mehrere' class='k'><div class='zw'>";
  h += "<div><label>Material</label><input name='mat' list='lmat' placeholder='PETG'></div><div><label>Marke</label><input name='marke' placeholder='SUNLU'></div>";
  h += "<div><label>Spule netto (g)</label><input name='netto' type='number' value='" + String(szpulaWaga > 0 ? szpulaWaga : 1000) + "'></div><div><label>Preis pro Spule (&euro;)</label><input name='preis' inputmode='decimal'></div>";
  h += "<div><label>Wo liegen sie?</label><input name='ort' value='Schrank'></div></div>";
  h += "<label>Farben - eine Zeile pro Spule: Name und Farbcode, z. B. <b>Rot #F24747</b></label><textarea name='liste' rows='12' style='width:100%;box-sizing:border-box;padding:10px;border-radius:8px;border:1px solid #3a4a5a;background:#0f1419;color:#fff;font-size:16px;margin:4px 0 12px'></textarea>";
  h += "<button>Alle ins Lager</button> <a href='/lager'>Abbrechen</a></form>";
  h += "<datalist id='lmat'><option>PLA<option>PLA+<option>PLA Matt<option>PLA Silk<option>PETG<option>ABS<option>ASA<option>TPU</datalist>";
  h += "<p><small>Fotos kannst du danach bei jeder Spule mit \"Bearbeiten\" hinzufügen.</small></p></body></html>";
  server.send(200, "text/html; charset=utf-8", h);
}
void lagerMehrereZapisz() {
  if (!sdOk) { server.send(500, "text/plain", "keine SD-Karte"); return; }
  String l = server.arg("liste"); l.replace("\r", ""); l += "\n";
  int netto = constrain((int)lagLiczba("netto"), 0, 5000); if (!netto) netto = 1000;
  int a = 0, n = 0;
  for (int i = 0; i < (int)l.length(); i++) {
    if (l[i] != '\n') continue;
    String z = l.substring(a, i); a = i + 1; z.trim();
    if (!z.length()) continue;
    if (nLag >= LAG_N) break;
    uint32_t rgb = 0x808080; int h = z.indexOf('#');
    if (h >= 0 && (int)z.length() >= h + 7) { rgb = strtoul(z.substring(h + 1, h + 7).c_str(), NULL, 16) & 0xFFFFFF; z = z.substring(0, h) + z.substring(h + 7); z.trim(); }
    LSpule& s = lag[nLag++];
    s.id = lagNext++; s.slot = -1; s.fv = 0; s.rgb = rgb; s.netto = netto; s.rest = netto;
    s.farbe = lagCzysc(z, 30); s.marke = lagCzysc(server.arg("marke"), 30); s.mat = lagCzysc(server.arg("mat"), 16); s.ort = lagCzysc(server.arg("ort"), 30);
    s.preis = constrain(lagLiczba("preis"), 0.0f, 999.0f);
    n++;
  }
  if (n) { lagerSpeichern(); lagerSync(); wyczyscPodpisy(); podpis[0] = ""; }
  server.sendHeader("Location", "/lager"); server.send(303, "text/plain", "");
}
// v5.2: polacz szpule z magazynu ze slotem drukarki - kolor bierze z drukarki, "noch übrig" z magazynu idzie do licznika slotu
void lagerVerbinden() {
  int s = constrain((int)server.arg("slot").toInt(), 0, 4), k = lagZnajdz(server.arg("id").toInt());
  if (k >= 0 && lagSlotJest(s)) {
    for (int i = 0; i < nLag; i++) if (lag[i].slot == s) lag[i].slot = -1;
    lag[k].rgb = slotN(s).rgb; lag[k].slot = s;
    if (szpulaWaga > 0) { szpUstaw(slotKlucz(s), constrain(lag[k].rest / szpulaWaga * 100.0f, 0.0f, 100.0f)); szpZapisz(); cfsPrzelicz(); }
    lagerSpeichern(); lagerSync();
    wyczyscPodpisy(); podpis[0] = "";
  }
  server.sendHeader("Location", "/lager"); server.send(303, "text/plain", "");
}
void lagerAlarmZapisz() {
  lagAlarm = constrain((int)server.arg("a").toInt(), 0, 1000); prefs.putInt("lgA", lagAlarm);
  wyczyscPodpisy(); podpis[0] = "";
  server.sendHeader("Location", "/lager"); server.send(303, "text/plain", "");
}

String liczbaPl(float v, int m) { String s = String(v, m); return s; }

void stronaUstawienia() {
  String h = naglowek(TR("K2 Monitor - ustawienia", "K2 Monitor - Einstellungen"), false);
  // jezyk strony - na samej gorze
  h += "<form method='POST' action='/jezyk' class='k' style='display:flex;gap:10px;align-items:center'><b>&#127760; Język / Sprache</b><select name='j' onchange='this.form.submit()' style='padding:8px;border-radius:8px;background:#0f1419;color:#fff;border:1px solid #3a4a5a;font-size:16px'>"
       "<option value='0'" + String(jezWWW == 0 ? " selected" : "") + ">Polski</option><option value='1'" + String(jezWWW == 1 ? " selected" : "") + ">Deutsch</option></select></form>";
  h += "<h1>&#9881; " + String(TR("Ustawienia", "Einstellungen")) + "</h1><form method='POST' action='/zapisz' class='k'>";
  h += "<label>" + String(TR("Nazwa WiFi", "WLAN-Name")) + "</label><input name='ssid' value='" + esc(cfgSsid) + "'>";
  h += "<label>" + String(TR("Hasło WiFi", "WLAN-Passwort")) + "</label><input name='haslo' type='password' placeholder='" + String(TR("(bez zmian)", "(unverändert)")) + "'>";
  h += "<label>" + String(TR("IP drukarki K2", "IP-Adresse des K2")) + "</label><input name='ip' value='" + esc(cfgIp) + "' placeholder='" + String(TR("np.", "z. B.")) + " 192.168.178.50'>";
  h += "<small>" + String(TR("IP drukarki znajdziesz na jej ekranie (ustawienia sieci) albo w FRITZ!Box.", "Die IP-Adresse steht auf dem Druckerdisplay (Netzwerkeinstellungen) oder in der FRITZ!Box.")) + "</small><br><br>";
  h += "<button>" + String(TR("Zapisz i uruchom ponownie", "Speichern und neu starten")) + "</button></form>";

  h += "<h1>&#128176; " + String(TR("Koszty i szpula", "Kosten und Spule")) + "</h1><form method='POST' action='/koszty' class='k'>";
  h += "<label>" + String(TR("Cena filamentu (EUR za 1 kg)", "Filamentpreis (EUR pro 1 kg)")) + "</label><input name='cf' type='number' step='0.01' min='0' value='" + liczbaPl(cenaFil, 2) + "'>";
  h += "<label>" + String(TR("Gęstość filamentu (g/cm³)", "Filamentdichte (g/cm³)")) + "</label><input name='ge' type='number' step='0.01' min='0.5' max='3' value='" + liczbaPl(gestosc, 2) + "'>";
  h += "<small>PLA 1,24 · PETG 1,27 · ABS 1,04 · TPU 1,21</small><br><br>";
  h += "<label>" + String(TR("Średnia moc drukarki w czasie druku (W)", "Durchschnittliche Leistung beim Drucken (W)")) + "</label><input name='mw' type='number' step='1' min='0' max='2000' value='" + String((int)mocW) + "'>";
  h += "<small>" + String(TR("K2 przy PLA zwykle 120-200 W (dokładnie zmierzysz gniazdkiem z licznikiem).", "K2 bei PLA meist 120-200 W (genau misst du es mit einer Steckdose mit Strommessung).")) + "</small><br><br>";
  h += "<label>" + String(TR("Cena prądu (EUR za 1 kWh)", "Strompreis (EUR pro 1 kWh)")) + "</label><input name='ck' type='number' step='0.01' min='0' value='" + liczbaPl(cenaKwh, 2) + "'>";
  h += "<label>" + String(TR("Nowa szpula waży (g)", "Neue Spule wiegt (g)")) + "</label><input name='sw' type='number' step='1' min='100' max='10000' value='" + String(szpulaWaga) + "'>";
  h += "<label>" + String(TR("Uchwyt z tyłu (5. szpula): na szpuli zostało teraz (g) - przy nowej szpuli wpisz jej wagę filamentu, np. 1000", "Halter hinten (5. Spule): Rest auf der Spule (g) - bei neuer Spule ihr Filamentgewicht eintragen, z. B. 1000")) + "</label><input name='sz' type='number' step='1' min='0' max='10000' value='" + String((int)szpulaZost) + "'>";
  h += "<label>" + String(TR("Ostrzeż, gdy zostanie mniej niż (g)", "Warnen, wenn weniger übrig ist als (g)")) + "</label><input name='sa' type='number' step='1' min='0' max='5000' value='" + String(szpulaAlarm) + "'>";
  h += "<button>" + String(TR("Zapisz", "Speichern")) + "</button></form>";
  h += "<form method='POST' action='/nowaszpula' class='k'><small>" + String(TR("Uchwyt z tyłu: każda szpula jest zapamiętana po kolorze (jak w CFS, niżej). Założyłeś z tyłu zupełnie nową, pełną szpulę? Jedno kliknięcie ustawia „zostało” na ", "Halter hinten: jede Spule wird nach ihrer Farbe gespeichert (wie im CFS, unten). Ganz neue, volle Spule hinten eingelegt? Ein Klick setzt den Rest auf ")) + "" + String(szpulaWaga) + " g.</small><br><br><button>&#129525; " + String(TR("Nowa szpula", "Neue Spule")) + "</button></form>";

  h += "<h1>&#129525; " + String(TR("Filamenty w CFS", "Filamente im CFS")) + "</h1><form method='POST' action='/cfs' class='k'><small>" + String(TR("Ile zostało na szpuli w każdym slocie (%, na oko). Puste pole = tak, jak podaje drukarka. Po każdym druku jednym kolorem K2 Monitor sam odejmuje zużyty filament (liczy ", "Wie viel auf der Spule in jedem Slot übrig ist (%, geschätzt). Leeres Feld = wie der Drucker meldet. Nach jedem einfarbigen Druck zieht K2 Monitor das verbrauchte Filament selbst ab (rechnet mit ")) + "" + String(szpulaWaga) + "" + String(TR(" g = 100 %). Każda szpula jest zapamiętana po swoim kolorze - po zamianie szpul każda ma swoje %, nowy kolor trzeba wpisać raz. Pamiętane szpule: ", " g = 100 %). Jede Spule wird nach ihrer Farbe gespeichert - nach dem Tausch behält jede ihre %, eine neue Farbe trägst du einmal ein. Gespeicherte Spulen: ")) + "" + String(nSzp) + ".</small><br><br>";
  { const char* lit[5] = { "1A", "1B", "1C", "1D", "" };
    for (int i = 0; i < 5; i++) {
      const SlotCFS& sl = slotN(i); float rc = i < 4 ? cfsRecz[i] : zewRecz;
      char hx[8]; snprintf(hx, sizeof(hx), "%06lX", (unsigned long)sl.rgb);
      String opis = sl.jest ? (" <span style='display:inline-block;width:14px;height:14px;border-radius:50%;background:#" + String(hx) + ";border:1px solid #3a4a5a;vertical-align:middle'></span> " + esc(sl.typ) + " " + esc(sl.nazwa)) : String(i == 4 ? TR(" (drukarka jeszcze nie podała koloru)", " (Drucker hat die Farbe noch nicht gemeldet)") : "");
      String nz = i < 4 ? String(lit[i]) : String(TR("Tył (uchwyt)", "Hinten (Halter)"));
      h += "<label><b>" + nz + "</b>" + opis + "</label><div style='display:flex;gap:8px'><input name='c" + String(i) + "' id='c" + String(i) + "' type='number' min='0' max='100' step='1' placeholder='" + TR("% z drukarki", "% vom Drucker") + "' value='" + (rc >= 0 ? String((int)(rc + 0.5f)) : String("")) + "'>"
        + "<input name='w" + String(i) + "' id='w" + String(i) + "' type='number' min='0' max='5000' step='1' placeholder='" + TR("albo waga (g)", "oder Gewicht (g)") + "' oninput='wg(" + String(i) + ")'>"
        + "<select name='t" + String(i) + "' id='t" + String(i) + "' data-v='" + String(taraSlot[i]) + "' onchange='wg(" + String(i) + ")' title='" + TR("pusta szpula", "leere Spule") + "'></select></div>";
    }
  }
  h += "<label>" + String(TR("Własna pusta szpula waży (g) - gdy na liście wybierzesz „własna”", "Eigene leere Spule wiegt (g) - wenn in der Liste „eigene“ gewählt ist")) + "</label><input name='pu' id='pu' type='number' min='0' max='1000' step='1' value='" + String(pustaSzpula) + "' oninput='for(var i=0;i<5;i++)wg(i)'>";
  h += "<small>" + String(TR("Waga kuchenna: połóż szpulę z filamentem, wpisz gramy w pole „waga” i wybierz obok, jaka to szpula - K2 Monitor odejmie pustą szpulę i policzy %. Wagi z listy są przybliżone (producenci zmieniają szpule) - najdokładniej: zważ pustą szpulę i wpisz jako „własna”.", "Küchenwaage: Spule mit Filament wiegen, Gramm ins Feld „Gewicht“ eintragen und daneben die Spulenart wählen - K2 Monitor zieht die leere Spule ab und rechnet die % aus. Die Gewichte in der Liste sind ungefähr (Hersteller ändern ihre Spulen) - am genauesten: leere Spule wiegen und als „eigene“ eintragen.")) + "</small><br><br>";
  h += "<script>var T=" + String(TARY) + ";for(var i=0;i<5;i++){var s=document.getElementById('t'+i);s.add(new Option('" + TR("własna", "eigene") + " ('+document.getElementById('pu').value+' g)',-1));T.forEach(function(t){s.add(new Option(t[0]+' - '+t[1]+' g',t[1]));});s.value=s.dataset.v;if(s.selectedIndex<0)s.value=-1;}"
       "function wg(i){var w=document.getElementById('w'+i),c=document.getElementById('c'+i),t=+document.getElementById('t'+i).value,p=t<0?(+document.getElementById('pu').value||0):t;if(w.value==='')return;var v=Math.round((+w.value-p)/" + String(szpulaWaga) + "*100);c.value=Math.max(0,Math.min(100,v));}</script>";
  h += "<button>" + String(TR("Zapisz (od razu)", "Speichern (sofort)")) + "</button></form>";

  h += "<h1>&#128161; " + String(TR("Ekran i dioda", "Display und LED")) + "</h1><form method='POST' action='/ekran' class='k'>";
  h += "<label><input name='ob' type='checkbox' style='width:auto;margin-right:8px'" + String(obrot180 ? " checked" : "") + ">" + TR("Obróć ekran o 180° (kabel z drugiej strony)", "Display um 180° drehen (Kabel auf der anderen Seite)") + "</label><br><br>";
  h += "<label>" + String(TR("Jasność ekranu (%)", "Display-Helligkeit (%)")) + "</label><input name='je' type='number' min='5' max='100' value='" + String(jasEkranu) + "'>";
  h += "<label>" + String(TR("Ekran gaśnie po (minutach bez dotyku)", "Display aus nach (Minuten ohne Berührung)")) + "</label><input name='wm' type='number' min='0' max='240' value='" + String(wygasMin) + "'>";
  h += "<small>" + String(TR("0 = nigdy nie gaśnie. Zgaszony ekran zapala się dotykiem albo gdy druk się skończy.", "0 = nie aus. Das ausgeschaltete Display geht bei Berührung oder am Druckende wieder an.")) + "</small><br><br>";
  h += "<label><input name='wd' type='checkbox' style='width:auto;margin-right:8px'" + String(wygasDruk ? " checked" : "") + ">" + TR("Gaśnie też w czasie druku", "Auch während des Drucks ausschalten") + "</label><br><br>";
  h += "<label>" + String(TR("Jasność diody (%)", "LED-Helligkeit (%)")) + "</label><input name='jd' type='number' min='0' max='100' value='" + String(jasDiody) + "'>";
  h += "<small>" + String(TR("0 = dioda wyłączona. Słabo: 5-15, średnio: 30, mocno: 60-100.", "0 = LED aus. Schwach: 5-15, mittel: 30, hell: 60-100.")) + "</small><br><br>";
  h += "<button>" + String(TR("Zapisz (od razu, bez restartu)", "Speichern (sofort, ohne Neustart)")) + "</button></form>";

  h += "<h1>&#127744; " + String(TR("Wentylator komory", "Bauraum-Lüfter")) + "</h1><form method='POST' action='/went' class='k'>";
  h += "<label><input name='ww' type='checkbox' style='width:auto;margin-right:8px'" + String(wkWl ? " checked" : "") + ">" + TR("Automat włączony (tylko w czasie druku)", "Automatik an (nur während des Drucks)") + "</label><br><br>";
  h += "<label>" + String(TR("Normalnie (%)", "Normal (%)")) + "</label><input name='wb' type='number' min='0' max='100' value='" + String(wkBaza) + "'>";
  h += "<label>" + String(TR("Przyspiesza od temperatury komory (°C)", "Schneller ab Bauraumtemperatur (°C)")) + "</label><input name='wp' type='number' min='25' max='45' value='" + String(wkProg) + "'>";
  h += "<label>" + String(TR("Na każdy stopień więcej dodaj (%)", "Pro Grad mehr hinzufügen (%)")) + "</label><input name='wk' type='number' min='1' max='50' value='" + String(wkKrok) + "'>";
  h += "<label>" + String(TR("Najwyżej (%)", "Höchstens (%)")) + "</label><input name='wx' type='number' min='0' max='100' value='" + String(wkMax) + "'>";
  h += "<label>" + String(TR("Po druku wyłącz, gdy komora spadnie poniżej (°C)", "Nach dem Druck aus, wenn der Bauraum unter (°C) fällt")) + "</label><input name='wo' type='number' min='0' max='45' value='" + String(wkWyl) + "'>";
  h += "<small>" + String(TR("0 = po druku nie ruszaj wentylatora.", "0 = Lüfter nach dem Druck nicht ändern.")) + "</small><br><br>";
  h += "<small>" + String(TR("Przykład: 60 %, od 36 °C, +10 % na stopień → 37 °C = 70 %, 38 °C = 80 %… Od 40 °C zawsze 100 % (PLA mięknie). Teraz komora: ", "Beispiel: 60 %, ab 36 °C, +10 % pro Grad → 37 °C = 70 %, 38 °C = 80 %… Ab 40 °C immer 100 % (PLA wird weich). Jetzt Bauraum: ")) + "" + fmtTemp(tKomora) + TR(" °C, wentylator: ", " °C, Lüfter: ") + (wentKomory >= 0 ? String(wentKomory) + " %" : String("-")) + ".</small><br>";
  h += "<small>" + String(TR("Ostatnio wysłane do drukarki: ", "Zuletzt an den Drucker gesendet: ")) + (wkOstMs ? String(wkOstCel) + " % (" + String((millis() - wkOstMs) / 1000) + TR(" s temu)", " s her)") : String(TR("jeszcze nic", "noch nichts"))) + TR(" · drukarka zmieniła z powrotem: ", " · Drucker hat zurückgestellt: ") + String(wkNadpis) + TR(" razy", " mal") + (wkNadpis > 3 ? String(TR(" - <b>wentylator ustawia też plik z wydrukiem (profil filamentu)</b>", " - <b>den Lüfter stellt auch die Druckdatei (Filamentprofil)</b>")) : String("")) + "</small><br><br>";
  h += "<button>" + String(TR("Zapisz (od razu)", "Speichern (sofort)")) + "</button></form>";
  // kopia zapasowa
  h += "<h1>&#128190; " + String(TR("Kopia zapasowa", "Sicherung")) + "</h1><div class='k'><small>" + TR("Jeden plik: cała historia wydruków (z karty SD) i ustawienia - szpule, koszty, ekran, wentylator. Bez hasła WiFi. Program Kopia_ESP na laptopie zapisuje ją sam co dzień do OneDrive.", "Eine Datei: der ganze Druckverlauf (von der SD-Karte) und die Einstellungen - Spulen, Kosten, Display, Lüfter. Ohne WLAN-Passwort. Das Programm Kopia_ESP auf dem Laptop speichert sie täglich selbst in OneDrive.") + "</small><br><br>";
  h += "<a class='b' href='/kopia' style='display:block;text-align:center'>&#11015; " + String(TR("Pobierz kopię", "Sicherung herunterladen")) + "</a></div>";
  h += "<form method='POST' action='/przywroc' enctype='multipart/form-data' class='k' onsubmit=\"return confirm('" + String(TR("Zastąpić historię i ustawienia tymi z pliku?", "Verlauf und Einstellungen durch die aus der Datei ersetzen?")) + "')\"><small>" + TR("Przywróć z pliku kopii (np. po wymianie karty SD). Historia na karcie zostanie zastąpiona tą z pliku.", "Aus einer Sicherungsdatei wiederherstellen (z. B. nach neuer SD-Karte). Der Verlauf auf der Karte wird ersetzt.") + "</small><br><br>";
  h += "<input type='file' name='f' accept='.txt' required><br><br><button>" + String(TR("Przywróć", "Wiederherstellen")) + "</button></form>";
  h += "</body></html>";
  server.send(200, "text/html; charset=utf-8", h);
}

void wrocDoUstawien() { server.sendHeader("Location", "/ustawienia"); server.send(303, "text/plain", ""); }
void zapiszJezyk() { jezWWW = constrain((int)server.arg("j").toInt(), 0, 1); prefs.putInt("jz", jezWWW); wrocDoUstawien(); }

void zapisz() {
  String s = server.arg("ssid"), p = server.arg("haslo"), ip = server.arg("ip");
  s.trim(); ip.trim();
  if (s.length()) prefs.putString("ssid", s);
  if (p.length()) prefs.putString("haslo", p);
  prefs.putString("ip", ip);
  server.send(200, "text/html; charset=utf-8", naglowek(TR("Zapisano", "Gespeichert"), false) + "<h1>" + TR("Zapisano", "Gespeichert") + " &#10004;</h1><p>" + TR("Uruchamiam ponownie...", "Starte neu...") + "</p><p><a href='/'>" + TR("Strona główna", "Startseite") + "</a> " + TR("(za ok. 15 s)", "(in ca. 15 s)") + "</p></body></html>");
  delay(800); ESP.restart();
}
void zapiszKoszty() {
  cenaFil = constrain(server.arg("cf").toFloat(), 0.0f, 1000.0f);
  gestosc = constrain(server.arg("ge").toFloat(), 0.5f, 3.0f);
  mocW = constrain(server.arg("mw").toFloat(), 0.0f, 2000.0f);
  cenaKwh = constrain(server.arg("ck").toFloat(), 0.0f, 5.0f);
  szpulaWaga = constrain((int)server.arg("sw").toInt(), 100, 10000);
  szpulaZost = constrain(server.arg("sz").toFloat(), 0.0f, 10000.0f);
  szpulaAlarm = constrain((int)server.arg("sa").toInt(), 0, 5000);
  prefs.putFloat("cF", cenaFil); prefs.putFloat("gE", gestosc); prefs.putFloat("mW", mocW); prefs.putFloat("cK", cenaKwh);
  prefs.putInt("szW", szpulaWaga); prefs.putFloat("szZ", szpulaZost); prefs.putInt("szA", szpulaAlarm);
  wyczyscPodpisy(); podpis[0] = "";
  wrocDoUstawien();
}
void zapiszCFS() {
  if (server.hasArg("pu")) { pustaSzpula = constrain((int)server.arg("pu").toInt(), 0, 1000); prefs.putInt("szPu", pustaSzpula); }
  for (int i = 0; i < 5; i++) {
    String a = server.arg(("c" + String(i)).c_str()); a.trim();
    String w = server.arg(("w" + String(i)).c_str()); w.trim();
    const SlotCFS& sl = slotN(i);
    if (!sl.jest || sl.stan == 0) continue;   // pusty slot - nie ma czego zapisac
    if (server.hasArg(("t" + String(i)).c_str())) { taraSlot[i] = constrain((int)server.arg(("t" + String(i)).c_str()).toInt(), -1, 1000); prefs.putInt(("cT" + String(i)).c_str(), taraSlot[i]); }
    float proc = a.length() ? constrain(a.toFloat(), 0.0f, 100.0f) : -1.0f;
    int tara = taraSlot[i] >= 0 ? taraSlot[i] : pustaSzpula;
    if (w.length() && szpulaWaga > 0) proc = constrain((w.toFloat() - tara) / szpulaWaga * 100.0f, 0.0f, 100.0f);   // z wagi kuchennej (dokladniej niz na oko)
    szpUstaw(slotKlucz(i), proc);
  }
  szpZapisz(); cfsPrzelicz(); lagerSync();
  wyczyscPodpisy(); podpis[0] = "";
  wrocDoUstawien();
}
void nowaSzpula() { szpulaZost = szpulaWaga; prefs.putFloat("szZ", szpulaZost); if (cfsZew.jest && cfsZew.stan != 0) { szpUstaw(slotKlucz(4), 100); szpZapisz(); cfsPrzelicz(); } wyczyscPodpisy(); podpis[0] = ""; wrocDoUstawien(); }
void zapiszWent() {
  wkWl = server.hasArg("ww");
  wkBaza = constrain((int)server.arg("wb").toInt(), 0, 100);
  wkProg = constrain((int)server.arg("wp").toInt(), 25, 45);
  wkKrok = constrain((int)server.arg("wk").toInt(), 1, 50);
  wkMax = constrain((int)server.arg("wx").toInt(), 0, 100);
  wkWyl = constrain((int)server.arg("wo").toInt(), 0, 45); prefs.putInt("wkO", wkWyl);
  prefs.putBool("wkWl", wkWl); prefs.putInt("wkB", wkBaza); prefs.putInt("wkP", wkProg); prefs.putInt("wkK", wkKrok); prefs.putInt("wkX", wkMax);
  wrocDoUstawien();
}
void zapiszEkran() {
  jasEkranu = constrain((int)server.arg("je").toInt(), 5, 100);
  bool ob = server.hasArg("ob");
  if (ob != obrot180) { obrot180 = ob; prefs.putBool("obr", obrot180); tft.setRotation(obrot180 ? 3 : 1); tft.fillScreen(C_TLO); wyczyscPodpisy(); podpis[0] = ""; }
  wygasMin = constrain((int)server.arg("wm").toInt(), 0, 240);
  wygasDruk = server.hasArg("wd");
  jasDiody = constrain((int)server.arg("jd").toInt(), 0, 100);
  prefs.putInt("jasE", jasEkranu); prefs.putInt("wygas", wygasMin); prefs.putBool("wygasD", wygasDruk); prefs.putInt("jasD", jasDiody);
  diodaOst = -1; budzEkran();
  wrocDoUstawien();
}

void wyslijManifest() {
  server.send(200, "application/manifest+json", "{\"name\":\"K2 Monitor\",\"short_name\":\"K2\",\"start_url\":\"/\",\"display\":\"standalone\",\"background_color\":\"#141a21\",\"theme_color\":\"#141a21\",\"icons\":[{\"src\":\"/ikona.svg\",\"sizes\":\"any\",\"type\":\"image/svg+xml\"}]}");
}
void wyslijIkone() {
  String s = "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 96 96'><rect width='96' height='96' rx='20' fill='#1f2a35'/>";
  s += "<rect x='18' y='16' width='60' height='62' rx='6' fill='none' stroke='#e0a030' stroke-width='6'/>";
  s += "<rect x='38' y='26' width='20' height='14' rx='3' fill='#e8eef3'/><path d='M48 40v8' stroke='#e8eef3' stroke-width='4'/>";
  s += "<rect x='28' y='60' width='40' height='8' rx='2' fill='#3fbf6a'/></svg>";
  server.send(200, "image/svg+xml", s);
}

// ---------------- START ----------------
void ekranInfo(const String& a, const String& b) {
  tft.fillScreen(C_TLO);
  tft.setFont(&fonts::FreeSansBold18pt7b); tft.setTextDatum(textdatum_t::middle_center); tft.setTextColor(C_TXT);
  tft.drawString(a, 240, 130);
  tft.setFont(&fonts::FreeSans12pt7b); tft.setTextColor(C_SZARY);
  tft.drawString(b, 240, 180);
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nK2 Monitor v5.8 - start");
  tft.init(); tft.setBrightness(200);
  C_TLO = tft.color565(20, 26, 33); C_PAS = tft.color565(31, 42, 53); C_TXT = tft.color565(232, 238, 243);
  C_SZARY = tft.color565(138, 154, 168); C_ZIEL = tft.color565(63, 191, 106); C_POM = tft.color565(224, 160, 48);
  C_CZER = tft.color565(220, 70, 60); C_NIEB = tft.color565(70, 160, 230); C_ZOLT = tft.color565(230, 200, 60); C_RAMKA = tft.color565(58, 74, 90);

  ledcSetup(KAN_R, 5000, 12); ledcSetup(KAN_G, 5000, 12); ledcSetup(KAN_B, 5000, 12);
  ledcAttachPin(LED_R, KAN_R); ledcAttachPin(LED_G, KAN_G); ledcAttachPin(LED_B, KAN_B);
  ledcSetup(KANAL_TON, 2000, 8); ledcAttachPin(PIN_GLOSNIK, KANAL_TON); ton(0);

  prefs.begin("k2mon", false);
  cfgSsid = prefs.getString("ssid", WIFI_NAZWA);
  cfgHaslo = prefs.getString("haslo", WIFI_HASLO);
  cfgIp = prefs.getString("ip", DRUKARKA_IP);
  dzwiekWl = prefs.getBool("dzwiek", true);
  obrot180 = prefs.getBool("obr", obrot180); tft.setRotation(obrot180 ? 3 : 1);   // 1 = normalnie, 3 = do gory nogami (dotyk obraca sie razem z obrazem)
  jasEkranu = constrain(prefs.getInt("jasE", jasEkranu), 5, 100); jasDiody = constrain(prefs.getInt("jasD", jasDiody), 0, 100);   // wartosc ze strony WWW ma pierwszenstwo
  wygasMin = prefs.getInt("wygas", wygasMin); wygasDruk = prefs.getBool("wygasD", true);
  wkWl = prefs.getBool("wkWl", wkWl); wkBaza = prefs.getInt("wkB", wkBaza); wkProg = prefs.getInt("wkP", wkProg); wkKrok = prefs.getInt("wkK", wkKrok); wkMax = prefs.getInt("wkX", wkMax); wkWyl = prefs.getInt("wkO", wkWyl);
  cenaFil = prefs.getFloat("cF", cenaFil); gestosc = prefs.getFloat("gE", gestosc); mocW = prefs.getFloat("mW", mocW); cenaKwh = prefs.getFloat("cK", cenaKwh);
  pustaSzpula = prefs.getInt("szPu", pustaSzpula);
  for (int i = 0; i < 5; i++) taraSlot[i] = prefs.getInt(("cT" + String(i)).c_str(), -1);
  szpulaWaga = prefs.getInt("szW", szpulaWaga); szpulaZost = prefs.getFloat("szZ", (float)szpulaWaga); szpulaAlarm = prefs.getInt("szA", szpulaAlarm); jezWWW = constrain(prefs.getInt("jz", 0), 0, 1);
  ostatniDruk = prefs.getString("ostD", ""); ostS = prefs.getLong("ostS", 0); ostP = prefs.getString("ostP", "");
  osobaAkt = prefs.getInt("osb", -1); osobaJob = prefs.getInt("jobO", -1);   // kto drukuje (przezyje restart w czasie druku)
  if (osobaAkt < -1 || osobaAkt >= OSOB) osobaAkt = -1; if (osobaJob < -1 || osobaJob >= OSOB) osobaJob = -1;
  for (int i = 0; i < 4; i++) cfsStare[i] = prefs.getFloat(("cR" + String(i)).c_str(), -1.0f);
  szpWczytaj();
  dioda(false, false, false);
  for (int i = 0; i < WYK_N; i++) { wykK[i] = NAN; wykW[i] = -1; }

  // karta SD
  sdSPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  sdOk = SD.begin(SD_CS, sdSPI, 20000000);
  if (sdOk) { if (!SD.exists("/k2")) SD.mkdir("/k2"); if (!SD.exists("/k2/lager")) SD.mkdir("/k2/lager"); }
  lagAlarm = prefs.getInt("lgA", lagAlarm); palLaden(); lagerLaden();
  Serial.println(sdOk ? "Karta SD: OK" : "Karta SD: brak");

  ekranInfo("K2 Monitor", "Lacze z WiFi: " + cfgSsid);
  WiFi.mode(WIFI_STA); WiFi.setHostname(NAZWA_ESP);
  WiFi.setSleep(false);          // bez oszczedzania energii - z nim WebSocket przy slabym zasiegu sie zrywal
  WiFi.setAutoReconnect(true);
  WiFi.begin(cfgSsid.c_str(), cfgHaslo.c_str());
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(200);

  if (WiFi.status() != WL_CONNECTED) {
    // nie ma WiFi -> wlasna siec do ustawien z telefonu
    trybAP = true;
    WiFi.mode(WIFI_AP); WiFi.softAP("K2-Monitor", "12345678");
    ekranInfo("Brak WiFi", "Telefon: siec K2-Monitor, haslo 12345678");
    tft.drawString("potem otworz: http://192.168.4.1/ustawienia", 240, 215);
  } else {
    configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.nist.gov");
    MDNS.begin(NAZWA_ESP);
    ekranInfo("Polaczono", "Strona: http://" + WiFi.localIP().toString());
    tft.setFont(&fonts::FreeSans9pt7b); tft.drawString(sdOk ? "Karta SD: OK" : "Karta SD: brak - bez historii", 240, 220);
    delay(2500);
    if (cfgIp.length()) {
      ws.begin(cfgIp.c_str(), 9999, "/");
      ws.onEvent(wsZdarzenie);
      ws.setReconnectInterval(2000);
    }
    struct tm tmv; getLocalTime(&tmv, 3000);   // poczekaj chwile na godzine (do statystyk miesiaca)
    liczStatystyki();
    tft.fillScreen(C_TLO);
  }

  server.on("/", stronaGlowna);
  server.on("/historia", stronaHistoria);
  server.on("/historia.csv", wyslijHistorieCsv);
  server.on("/kopia", wyslijKopie);
  server.on("/przywroc", HTTP_POST, przywrocKopie, wgrajKopie);
  server.on("/wykres", wykresWWW);
  server.on("/podglad.png", wyslijPodglad);
  server.on("/obraz", wyslijObraz);
  server.on("/usun", usunWpis);
  server.on("/osoba", wybierzOsobe);
  server.on("/ustaw", wpisOsoba);
  server.on("/ustawienia", stronaUstawienia);
  server.on("/zapisz", HTTP_POST, zapisz);
  server.on("/koszty", HTTP_POST, zapiszKoszty);
  server.on("/nowaszpula", HTTP_POST, nowaSzpula);
  server.on("/cfs", HTTP_POST, zapiszCFS);
  server.on("/ekran", HTTP_POST, zapiszEkran);
  server.on("/went", HTTP_POST, zapiszWent);
  server.on("/jezyk", HTTP_POST, zapiszJezyk);
  server.on("/lager", stronaLager);
  server.on("/lager/neu", stronaLagerForm);
  server.on("/lager/etiketten", stronaEtiketten);   // v5.8
  server.on("/s", stronaSpule);                      // v5.8: tu prowadzi kod QR
  server.on("/lager/save", HTTP_POST, lagerZapisz);
  server.on("/lager/foto", HTTP_POST, lagerFotoFertig, lagerFotoUp);
  server.on("/lager/bild", lagerBild);
  server.on("/lager/del", HTTP_POST, lagerLoeschen);
  server.on("/lager/alarm", HTTP_POST, lagerAlarmZapisz);
  server.on("/lager/link", HTTP_POST, lagerVerbinden);
  server.on("/lager/farben", HTTP_GET, stronaFarben);
  server.on("/lager/farben", HTTP_POST, farbenZapisz);
  server.on("/lager/mehrere", HTTP_GET, stronaLagerMehrere);
  server.on("/lager/mehrere", HTTP_POST, lagerMehrereZapisz);
  server.on("/manifest.json", wyslijManifest);
  server.on("/ikona.svg", wyslijIkone);
  server.begin();
  budzEkran();
  koniecDrukuMs = 1;   // po wlaczeniu ESP tez dopilnuj wylaczenia wentylatora (przez 2 h)
}

// Polaczenie z drukarka bez blokowania ekranu: gdy drukarka jest wylaczona, biblioteka WebSockets
// przy kazdej probie czeka kilka sekund (ekran i dotyk wtedy nie reaguja). Dlatego najpierw szybkie
// sprawdzenie (0,4 s) co 10 s, a dopiero gdy drukarka odpowiada - prawdziwe laczenie.
unsigned long wsTest = 0, wsLaczDo = 0;
void polaczenieDrukarki() {
  // WiFi padlo - sprobuj ponownie co 15 s (bez tego czasem wisi bez sieci do restartu)
  static unsigned long wifiProba = 0;
  if (WiFi.status() != WL_CONNECTED) {
    if (wsPolaczony) { diagZerwanie("brak WiFi"); wsPolaczony = false; }
    if (millis() - wifiProba > 15000) { wifiProba = millis(); diagWifi++; WiFi.reconnect(); }
    return;
  }
  if (wsPolaczony) {
    ws.loop();
    if (millis() - ostatnieDane > 45000) { ws.disconnect(); wsPolaczony = false; diagZerwanie("45 s bez danych"); wsTest = 0; Serial.println("Drukarka nie odpowiada - rozlaczam"); }
    return;
  }
  if ((long)(wsLaczDo - millis()) > 0) { ws.loop(); return; }   // drukarka odpowiedziala - przez chwile laczymy
  // po zerwaniu w czasie pracy sprawdzaj czesciej (3 s), gdy drukarka wylaczona - co 10 s
  if (millis() - wsTest < (millis() - diagOstZerw < 120000 ? 3000UL : 10000UL)) return;
  wsTest = millis();
  IPAddress ip; WiFiClient t;
  if (ip.fromString(cfgIp) && t.connect(ip, 9999, 1000)) { t.stop(); wsLaczDo = millis() + 8000; }
}

unsigned long ostRys = 0, ostZap = 0, ostLog = 0, ostWyk = 0, ostStat = 0;
void loop() {
  server.obsluz();
  if (trybAP) { delay(5); return; }
  if (cfgIp.length()) polaczenieDrukarki();
  if (wsPolaczony && millis() - ostZap > 5000) { ostZap = millis(); zapytaj(); }
  { uint32_t hp = ESP.getFreeHeap(); if (hp < diagMinHeap) diagMinHeap = hp; }
  if (wsPolaczony && millis() - cfsPytaj > (strona == 3 ? 15000UL : 60000UL)) { cfsPytaj = millis(); zapytajCFS(); }   // CFS: co minute, na stronie CFS co 15 s

  Faza f = faza();
  bool drukTrwa = (f == F_DRUK || f == F_PAUZA || f == F_PRZYG);

  // historia: poczatek i koniec druku (bez polaczenia nic nie zmieniamy)
  if (f != F_BRAK) {
    if (drukTrwa && !jobAkt && plik.length()) startDruku();
    if (jobAkt && f == F_GOTOWE) koniecDruku(true);
    else if (jobAkt && f == F_STOP) koniecDruku(false);
    else if (jobAkt && f == F_CZEKA && czekaOd && millis() - czekaOd > 60000) koniecDruku(postep >= 100);
    if (f == F_CZEKA) { if (!czekaOd) czekaOd = millis(); } else czekaOd = 0;
  }

  // alarm po skonczonym / zatrzymanym druku
  if (f == F_DRUK || f == F_PAUZA) bylDruk = true;
  if (bylDruk && f == F_GOTOWE) { bylDruk = false; alarmWlacz("Druk gotowy!"); zmienStrone(0); }
  if (bylDruk && f == F_STOP) { bylDruk = false; alarmWlacz("Druk zatrzymany"); zmienStrone(0); }
  if (f == F_CZEKA) bylDruk = false;
  // za malo filamentu na szpuli na ten druk?
  if (jobAkt && !maloOstrz && postep >= 5) {
    float gs = gramySzac();
    String szOp; float szG = szpulaTeraz(szOp);   // ile zostalo teraz vs. ile jeszcze potrzeba
    bool jedenKolor = !cfsJest || (cfsUzyte & (cfsUzyte - 1)) == 0;   // przy kilku kolorach nie wiadomo, ile pojdzie z ktorej szpuli
    if (jedenKolor && gs > 0 && szG >= 0 && gs - gramy(filMm) > szG + 1) { maloOstrz = true; alarmWlacz("Malo filamentu!"); zmienStrone(0); }
  }

  if (alarmAkt) {   // melodyjka co 20 s, najdluzej 10 minut
    budzEkran();
    if (millis() - alarmStart > 600000UL) alarmWylacz();
    else if (alarmPisk == 0 || millis() - alarmPisk > 20000) { alarmPisk = millis(); melodiaStart(); }
  }
  melodiaPetla();
  diodaPetla(f);
  wentylatorPetla(f);
  podgladPetla();
  if (millis() - ostLog > 60000) { ostLog = millis(); logTemperatur(); }
  if (millis() - ostWyk > 30000) { ostWyk = millis(); if (f != F_BRAK) wykresDodaj(); }
  if (millis() - ostStat > 3600000UL) { ostStat = millis(); liczStatystyki(); }   // nowy miesiac
  if (!statZCzasem && time(NULL) > 1700000000) liczStatystyki();   // po starcie: zegar juz zna date -> policz "ten miesiac"
  dotyk();

  // podswietlenie: gasnie po X minutach bez dotyku, dotyk zapala
  bool swieci = wygasMin <= 0 || alarmAkt || (long)(ekranAktywnyDo - millis()) > 0 || (drukTrwa && !wygasDruk);
  if (ekranZgaszony == false && !swieci && strona != 0) zmienStrone(0);   // po zgaszeniu wraca na pierwsza strone
  ekranZgaszony = !swieci;
  static int jasnosc = -1; int cel = swieci ? map(constrain(jasEkranu, 5, 100), 0, 100, 0, 255) : 0;
  if (cel != jasnosc) { jasnosc = cel; tft.setBrightness(cel); }

  if (millis() - ostRys > 250) { ostRys = millis(); rysuj(); }
}
