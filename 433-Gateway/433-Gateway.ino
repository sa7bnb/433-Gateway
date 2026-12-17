/*
  433 Gateway
  Versionen sätts på ett ställe, FW_VERSION längre ner. Höj den vid varje ändring
  och lägg till en rad i historiken, så syns rätt version i gränssnittet och vid
  uppdatering via WiFi.

  Versionshistorik
    v0.1.2 2026-12-17 Biltema: 25 färdiga koder (fjärr-ID) som delas ut i tur och ordning när
                      en ny enhet läggs upp. Gatewayen minns vilka som har delats ut, och en
                      kod som redan används av en annan enhet går inte att spara.
    v0.1.1 2026-12-17 Biltema: nya koder som portalen räknar fram får alltid ett fjärr-ID som
                      börjar på 3, som Biltemas egen fjärrkontroll. Tidigare kunde ID:t börja
                      på 0, 4, 8 eller C, som hör till protokollets andra variant med andra
                      tabeller. Portalen varnar för enheter som har ett sådant ID.
    v0.1  2026-12-16  Första versionen: Nexa självlärande och Biltema 35-0136, sändning och
                      mottagning, parning, AP-setup, användare med enhetsbehörighet, scheman
                      med soltider, automationer, uppdatering via WiFi, felsökning av radion,
                      fabriksåterställning med BOOT.

  433 MHz-gateway för två system:
    Nexa självlärande och kompatibla (Proove, Anslut, Telldus, Luxorparts,
    KlikAanKlikUit, Intertechno, HomeEasy).
    Biltema fjärrströmbrytare 35-0136 (protokollet GT-9000). Portalen räknar fram en ny
    kod till varje enhet, eller spelar in en riktig fjärrkontrolls koder (se BILT_T).

  Kort:      Seeed XIAO ESP32-C3 eller XIAO ESP32-C5 (Arduino-ESP32 core 3.x)
  Radio:     CC1101-modul, 433,92 MHz, asynkron OOK
  Bibliotek: inga utöver ESP32-kärnan (SHA-256 till lösenorden ligger i den här filen)

  Koppling (samma på C3 och C5):
    CC1101 SCK   -> D8        CC1101 CSN  -> D5 (10k pull-up till 3V3)
    CC1101 MISO  -> D9        CC1101 GDO0 -> D1 (data in vid sändning)
    CC1101 MOSI  -> D10       CC1101 GDO2 -> D4 (data ut vid mottagning)
    TX-LED röd   -> D6        RX-LED grön -> D7   (GPIO -> 1k -> LED -> GND)

  BOOT-knappen: håll in 20 s för fabriksåterställning.
    På XIAO ESP32-C3 sitter BOOT på GPIO9, samma ledning som D9/MISO. Det fungerar
    eftersom CC1101 släpper MISO när CSN är hög; knappen läses bara mellan SPI-anrop.
    På XIAO ESP32-C5 sitter BOOT på GPIO28 enligt Seeeds pinlista.

  Arduino IDE:
    Tools > Board: XIAO_ESP32C3 eller XIAO_ESP32C5. Saknas de i listan fungerar även
    ESP32C3 Dev Module respektive ESP32C5 Dev Module.
    Tools > USB CDC On Boot: Enabled (D6/D7 används till lysdioder, inte till UART).
    Tools > Partition Scheme: "Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)".
    Programmet är för stort för standardvalets 1,25 MB (1,32 MB på C5), och det måste
    finnas två app-partitioner för att uppdatering via WiFi ska gå.
*/
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <SPI.h>
#include <Update.h>
#include <time.h>
#include <math.h>
#include "driver/gpio.h"
#include "esp_random.h"
#include "web_ui.h"

#define FW_VERSION "0.1.2"
#define FW_BUILD   __DATE__ " " __TIME__
// Märke som ligger i den kompilerade .bin-filen. Uppdateringen via WiFi letar efter det
// för att se att filen är en 433 Gateway-firmware och vilken version den innehåller.
static const char FW_TAG[] = "433GW-FW:" FW_VERSION ";";
#define FW_TAG_LEN 9
#define HOSTNAME   "433-Gateway"
#define MDNS_NAME  "433-gateway"
#define AP_SSID    "433-Gateway"

// ---------- Pinnar ----------
// GPIO-nummer per krets i stället för D-namnen, så att firmwaren går att kompilera både med
// kortvalet XIAO och med ett allmänt "Dev Module"-val. Kommentaren visar XIAO-kortets märkning.
#if CONFIG_IDF_TARGET_ESP32C3        // XIAO ESP32-C3
  #define PIN_GDO0   3               // D1
  #define PIN_GDO2   6               // D4
  #define PIN_CSN    7               // D5
  #define PIN_LED_TX 21              // D6
  #define PIN_LED_RX 20              // D7
  #define PIN_SCK    8               // D8
  #define PIN_MISO   9               // D9
  #define PIN_MOSI   10              // D10
  #define PIN_BOOT   9
#elif CONFIG_IDF_TARGET_ESP32C5      // XIAO ESP32-C5
  #define PIN_GDO0   0               // D1
  #define PIN_GDO2   23              // D4
  #define PIN_CSN    24              // D5
  #define PIN_LED_TX 11              // D6
  #define PIN_LED_RX 12              // D7
  #define PIN_SCK    8               // D8
  #define PIN_MISO   9               // D9
  #define PIN_MOSI   10              // D10
  #define PIN_BOOT   28
#else
  #error "433 Gateway är skriven för XIAO ESP32-C3 och XIAO ESP32-C5. Välj ett av de korten under Tools > Board."
#endif

// ---------- Nexa-protokollet ----------
#define NEXA_T        260      // grundperiod i mikrosekunder
#define NEXA_REPEATS  6        // antal paket per sändning
#define PAIR_BURSTS   4        // antal sändningar vid parning

// ---------- Biltema 35-0136 ----------
// Uppmätt med rtl_433 på en fjärrkontroll: OOK, T ca 372 us, 24 bitar per paket.
//   Synk  = T hög, 6T låg (före bitarna)
//   Bit 1 = T hög, 3T låg        Bit 0 = 3T hög, T låg
// Bitarna skrivs som rtl_433 visar dem (kort puls = 1). rc-switch visar samma paket
// inverterat (protokoll 4 där). Fjärren sänder varje paket 12 gånger.
// Varje knapp och kommando har fyra koder som fjärren växlar mellan. Koderna följer
// protokollet GT-9000 version 1, känt från FHEM-modulen SD_GT (RFD-FHEM/RFFHEM): fjärr-ID,
// knapp och läge kedjas ihop halvbyte för halvbyte med en tabell. Uträkningen görs i portalen
// (web/app.html, biltEnc), som antingen räknar fram en ny kod eller spelar in en fjärrkontrolls.
// Firmwaren sparar de åtta koderna per enhet och sänder dem i tur och ordning.
#define BILT_T        372      // grundperiod i mikrosekunder
#define BILT_REPEATS  12       // antal paket per sändning
#define BILT_CODES    4        // koder per kommando
#define PROTO_NEXA    0
#define PROTO_BILT    1

// ---------- Gränser ----------
#define MAX_DEV   32
#define MAX_SCH   32
#define MAX_INP   16
#define MAX_RULE  24
#define MAX_USER  6
#define MAX_SESS  10
#define CFG_MAGIC 0x4E475731UL   // "NGW1"

struct Device  { uint8_t used, type, unit, fav, on, level, proto, rsv; uint32_t code; char name[32]; };   // proto: PROTO_NEXA eller PROTO_BILT
struct Codes   { uint32_t on[BILT_CODES], off[BILT_CODES]; };   // Biltema: 24-bitarskoder, 0 = tom plats
struct Sched   { uint8_t used, dev, en, days, mode, h, m, act, lvl, rsv; int16_t off; };
struct Input   { uint8_t used, unit, proto, rsv; uint32_t code; char name[32]; };   // Biltema: code = fjärr-ID, unit = knappens halvbyte
struct Rule    { uint8_t used, en, inp, ev, cond, dev, act, lvl; uint16_t revert; uint8_t rsv[2]; };
struct User    { uint8_t used, admin, all, rsv; char name[24]; uint8_t salt[16]; uint8_t hash[32]; uint32_t devs; };   // devs: bitmask över tillåtna enheter
struct Session { uint8_t used, user, rsv[2]; uint8_t token[16]; };
struct Config  { uint32_t magic; char ssid[33]; char pass[65]; char tz[48]; float lat, lon; };
struct Sha256  { uint32_t h[8]; uint8_t buf[64]; uint32_t len; uint64_t total; };
struct TxCmd   { uint32_t code; uint8_t unit, kind, level, bursts; };   // kind: 0 av, 1 på, 2 dimra, 3 Biltema-kod (code = 24 bitar)

static Device  dev[MAX_DEV];
static Codes   cod[MAX_DEV];               // Biltema-koder, samma index som dev
static uint8_t codIdx[MAX_DEV];            // nästa kod i tur
static Sched   sch[MAX_SCH];
static Input   inp[MAX_INP];
static Rule    rule[MAX_RULE];
static User    users[MAX_USER];
static Session sess[MAX_SESS];
static Config  cfg;

static WebServer   server(80);
static DNSServer   dns;
static Preferences prefs;

static bool     apMode = false, radioOk = false, rmtOk = false;
static uint32_t apSince = 0, rebootAt = 0, bootDownSince = 0;
static uint32_t txLedUntil = 0, rxLedUntil = 0;
static uint32_t txSeq = 0, rxSeq = 0;
static uint32_t rxLastCode = 0; static uint8_t rxLastUnit = 0, rxLastOn = 0;
#define BLOG 8
static uint32_t bLog[BLOG], bSeq = 0;      // senast hörda Biltema-koder, till inspelningen i portalen
// Färdiga fjärr-ID för nya Biltema-enheter (GT-9000 variant 1, knapp A). Portalen delar ut dem i tur och
// ordning. biltUsed har en bit per ID som någon gång har sparats i en enhet, och nollställs bara vid
// fabriksåterställning, så att en borttagen enhets kod inte genast hamnar på en ny mottagare.
#define BILT_POOL_N 25
static const uint16_t BILT_POOL[BILT_POOL_N] = {
  0x333F, 0x3AE0, 0x3803, 0x3144, 0x30B5, 0x37E6, 0x39F5, 0x35A6,
  0x3E4A, 0x34F5, 0x3F28, 0x3F21, 0x3CC6, 0x3B05,
  0x31F3, 0x3869, 0x33BF, 0x3969, 0x3320, 0x36E1, 0x3B07, 0x326A,
  0x351E, 0x3B77, 0x3037
};
static uint32_t biltUsed = 0;
static uint32_t inpLast[MAX_INP];          // millis när sändaren senast hördes, 0 = aldrig
static uint32_t revertAt[MAX_RULE];        // millis när regeln ska återställa, 0 = ingen
static bool     devDirty = false; static uint32_t devDirtyAt = 0;
static uint8_t  nextSess = 0, loginFails = 0; static uint32_t loginLockUntil = 0;
static int      sunRise = -1, sunSet = -1, sunDay = -1, sunKind = 0;   // minuter lokal tid
static bool     otaAuth = false, otaStarted = false, otaTagOk = false, otaVerDone = false;
static uint8_t  otaMatch = 0, otaVerLen = 0;
static char     otaVer[16], prevFw[16];

#define TXQ 16
static TxCmd   txq[TXQ]; static uint8_t txHead = 0, txTail = 0;

// Delas med avbrottsrutinen
static volatile bool     txBusy = false;
static volatile bool     rxReady = false;
static volatile uint32_t rxRaw = 0;
static volatile bool     bReady = false;   // Biltema-paket
static volatile uint32_t bRaw = 0;
// Räknare till "Testa mottagning": flanker på GDO2, startpulser och hela paket per protokoll
static volatile uint32_t dbgEdges = 0, dbgNexaSync = 0, dbgNexaFrames = 0, dbgBiltSync = 0, dbgBiltFrames = 0;
static uint32_t dbgEps = 0;
// Råinspelning: pulslängder från GDO2. capState: 0 vila, 1 väntar på signal, 2 spelar in, 3 klar, 4 ingen signal kom
#define CAP_N 400
static uint16_t capBuf[CAP_N];
static volatile uint16_t capN = 0;
static volatile uint8_t  capState = 0, capFirstHigh = 0;
static int      capBase = 0, capMax = 0;
static uint32_t capAt = 0;

// =====================================================================
//  Lagring
// =====================================================================
static void loadBlob(const char *k, void *p, size_t n) {
  if (prefs.getBytesLength(k) == n) prefs.getBytes(k, p, n); else memset(p, 0, n);
}
static void saveDev()  { prefs.putBytes("dev",  dev,   sizeof(dev));  devDirty = false; }
static void saveCod()  { prefs.putBytes("cod",  cod,   sizeof(cod)); }
static void saveSch()  { prefs.putBytes("sch",  sch,   sizeof(sch)); }
static void saveInp()  { prefs.putBytes("inp",  inp,   sizeof(inp)); }
static void saveRule() { prefs.putBytes("rule", rule,  sizeof(rule)); }
static void saveUsr()  { prefs.putBytes("usr",  users, sizeof(users)); }
static void saveSes()  { prefs.putBytes("ses",  sess,  sizeof(sess)); }
static void saveCfg()  { prefs.putBytes("cfg",  &cfg,  sizeof(cfg)); }

static void loadAll() {
  loadBlob("dev", dev, sizeof(dev));     loadBlob("sch", sch, sizeof(sch));
  loadBlob("inp", inp, sizeof(inp));     loadBlob("rule", rule, sizeof(rule));
  loadBlob("usr", users, sizeof(users)); loadBlob("ses", sess, sizeof(sess));
  loadBlob("cfg", &cfg, sizeof(cfg));     loadBlob("cod", cod, sizeof(cod));
  loadBlob("bpu", &biltUsed, sizeof(biltUsed));
  if (cfg.magic != CFG_MAGIC) {
    memset(&cfg, 0, sizeof(cfg));
    cfg.magic = CFG_MAGIC;
    strlcpy(cfg.tz, "CET-1CEST,M3.5.0,M10.5.0/3", sizeof(cfg.tz));
    cfg.lat = 59.33f; cfg.lon = 18.07f;
  }
}
static void factoryReset() {
  prefs.clear();
  digitalWrite(PIN_LED_TX, HIGH); digitalWrite(PIN_LED_RX, HIGH);     // fast sken: återställt, släpp knappen
  delay(800);
#if PIN_BOOT >= 0
  for (int i = 0; i < 3000 && !gpio_get_level((gpio_num_t)PIN_BOOT); i++) delay(10);   // vänta tills BOOT släpps
#endif
  ESP.restart();
}

// =====================================================================
//  CC1101
// =====================================================================
#define CC_SRES  0x30
#define CC_SRX   0x34
#define CC_STX   0x35
#define CC_SIDLE 0x36
#define CC_SFRX  0x3A
#define CC_MARCSTATE 0x35
#define CC_ST_IDLE 0x01
#define CC_ST_RX   0x0D
#define CC_ST_TX   0x13
static SPISettings ccSpi(4000000, MSBFIRST, SPI_MODE0);

static void ccSelect() {
  SPI.beginTransaction(ccSpi);
  digitalWrite(PIN_CSN, LOW);
  uint32_t t = micros();                       // vänta tills kretsen är redo (MISO låg)
  while (gpio_get_level((gpio_num_t)PIN_MISO) && micros() - t < 2000) {}
}
static void ccDeselect() { digitalWrite(PIN_CSN, HIGH); SPI.endTransaction(); }
static void ccStrobe(uint8_t s) { ccSelect(); SPI.transfer(s); ccDeselect(); }
static void ccWrite(uint8_t a, uint8_t v) { ccSelect(); SPI.transfer(a); SPI.transfer(v); ccDeselect(); }
static uint8_t ccStatus(uint8_t a) { ccSelect(); SPI.transfer(a | 0xC0); uint8_t v = SPI.transfer(0); ccDeselect(); return v; }

static uint8_t ccState() { return ccStatus(CC_MARCSTATE) & 0x1F; }
static bool ccWait(uint8_t want) {                       // vänta högst 3 ms på ett läge
  for (int i = 0; i < 60; i++) { if (ccState() == want) return true; delayMicroseconds(50); }
  return false;
}
// Byt till mottagning (CC_SRX) eller sändning (CC_STX). Kretsen måste ha hunnit till viloläget innan
// nästa kommando ges: från sändning tar det en kvarts bitperiod (50 us vid 5 kBaud), och ett SRX
// som kommer under tiden går förlorat. Därför väntas viloläget in och resultatet kontrolleras.
static bool ccGoto(uint8_t strobe) {
  uint8_t want = strobe == CC_STX ? CC_ST_TX : CC_ST_RX;
  for (int k = 0; k < 3; k++) {
    ccStrobe(CC_SIDLE); ccWait(CC_ST_IDLE);
    if (strobe == CC_SRX) ccStrobe(CC_SFRX);
    ccStrobe(strobe);
    if (ccWait(want)) return true;
  }
  return false;
}

// Asynkron OOK, 433,92 MHz, 325 kHz mottagarbandbredd, ca 5 kBaud.
// AGC-värdena (0x1B-0x1D) kan behöva justeras om räckvidden vid mottagning är dålig.
static const uint8_t CC_INIT[][2] = {
  {0x00, 0x0D},  // IOCFG2: seriell data ut (mottagning) på GDO2
  {0x01, 0x2E},  // IOCFG1: MISO högohmig när CSN är hög
  {0x02, 0x2E},  // IOCFG0: högohmig; GDO0 är dataingång vid sändning
  {0x03, 0x47},  // FIFOTHR
  {0x08, 0x32},  // PKTCTRL0: asynkront seriellt läge, ingen pakethantering
  {0x0B, 0x06},  // FSCTRL1
  {0x0D, 0x10}, {0x0E, 0xB0}, {0x0F, 0x71},   // FREQ: 433,92 MHz med 26 MHz kristall
  {0x10, 0x57},  // MDMCFG4: 325 kHz bandbredd
  {0x11, 0x93},  // MDMCFG3: ca 5 kBaud
  {0x12, 0x30},  // MDMCFG2: ASK/OOK, ingen synk
  {0x17, 0x00},  // MCSM1: ingen CCA, tillbaka till IDLE
  {0x18, 0x18},  // MCSM0: kalibrera vid IDLE -> RX/TX
  {0x19, 0x16},  // FOCCFG
  {0x1B, 0x04}, {0x1C, 0x00}, {0x1D, 0x92},   // AGCCTRL2..0
  {0x21, 0xB6},  // FREND1
  {0x22, 0x11},  // FREND0: PATABLE index 1 för "1", index 0 för "0"
  {0x23, 0xE9}, {0x24, 0x2A}, {0x25, 0x00}, {0x26, 0x1F},   // FSCAL3..0
  {0x2C, 0x81}, {0x2D, 0x35}, {0x2E, 0x09},   // TEST2..0
};

static bool radioInit() {
  pinMode(PIN_CSN, OUTPUT); digitalWrite(PIN_CSN, HIGH);
  SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, -1);
  gpio_set_pull_mode((gpio_num_t)PIN_MISO, GPIO_PULLUP_ONLY);
  digitalWrite(PIN_CSN, LOW); delayMicroseconds(10);
  digitalWrite(PIN_CSN, HIGH); delayMicroseconds(50);
  ccStrobe(CC_SRES); delay(2);
  uint8_t ver = ccStatus(0x31);                // VERSION, normalt 0x14 eller 0x04
  if (ver == 0x00 || ver == 0xFF) return false;
  for (size_t i = 0; i < sizeof(CC_INIT) / 2; i++) ccWrite(CC_INIT[i][0], CC_INIT[i][1]);
  ccSelect(); SPI.transfer(0x3E | 0x40); SPI.transfer(0x00); SPI.transfer(0xC0); ccDeselect();  // PATABLE: av / +10 dBm
  ccGoto(CC_SRX);
  return true;
}

// =====================================================================
//  Nexa: sändning
// =====================================================================
// Bit 1 = T hög, 5T låg, T hög, T låg.  Bit 0 = T hög, T låg, T hög, 5T låg.
// Paket: start, 26 bitar sändar-ID, gruppbit, på/av-bit, 4 bitar kanal, [4 bitar dimnivå], stopp.
static size_t nexaFrame(rmt_data_t *s, uint32_t code, uint8_t unit, uint8_t kind, uint8_t level) {
  size_t n = 0;
  auto sym = [&](uint16_t lowUs) {
    s[n].level0 = 1; s[n].duration0 = NEXA_T; s[n].level1 = 0; s[n].duration1 = lowUs; n++;
  };
  auto bit = [&](bool b) { if (b) { sym(NEXA_T * 5); sym(NEXA_T); } else { sym(NEXA_T); sym(NEXA_T * 5); } };
  sym(NEXA_T * 10 + NEXA_T / 2);                         // start
  for (int i = 25; i >= 0; i--) bit((code >> i) & 1);
  bit(false);                                            // gruppbit
  if (kind == 2) { sym(NEXA_T); sym(NEXA_T); } else bit(kind == 1);
  for (int i = 3; i >= 0; i--) bit((unit >> i) & 1);
  if (kind == 2) for (int i = 3; i >= 0; i--) bit((level >> i) & 1);
  sym(NEXA_T * 40);                                      // stopp och paus
  return n;                                              // 66 eller 74 symboler
}

// Biltema: synk och 24 bitar, 25 symboler.
static size_t biltFrame(rmt_data_t *s, uint32_t code) {
  size_t n = 0;
  auto sym = [&](uint16_t hi, uint16_t lo) { s[n].level0 = 1; s[n].duration0 = hi; s[n].level1 = 0; s[n].duration1 = lo; n++; };
  sym(BILT_T, BILT_T * 6);
  for (int i = 23; i >= 0; i--) { if ((code >> i) & 1) sym(BILT_T, BILT_T * 3); else sym(BILT_T * 3, BILT_T); }
  return n;
}

static void sendFrame(rmt_data_t *f, size_t n) {
  if (rmtOk) { rmtWrite(PIN_GDO0, f, n, RMT_WAIT_FOR_EVER); return; }
  for (size_t i = 0; i < n; i++) {                       // reserv om RMT inte gick att starta
    digitalWrite(PIN_GDO0, HIGH); delayMicroseconds(f[i].duration0);
    digitalWrite(PIN_GDO0, LOW);  delayMicroseconds(f[i].duration1);
  }
}

static rmt_data_t biltBuf[BILT_REPEATS * 25];            // en hel Biltema-sändning
static void radioTx(const TxCmd &c) {
  rmt_data_t f[80];
  bool bilt = c.kind == 3;
  size_t n = bilt ? biltFrame(f, c.code) : nexaFrame(f, c.code, c.unit, c.kind, c.level);
  // Biltema-paketen har ingen paus emellan, så alla tolv läggs i en buffert och går ut i ett svep.
  // Annars hamnar programmets fördröjning mellan två anrop mitt i pulståget.
  if (bilt) for (uint8_t r = 0; r < BILT_REPEATS; r++) memcpy(biltBuf + r * n, f, n * sizeof(rmt_data_t));
  txBusy = true;
  gpio_intr_disable((gpio_num_t)PIN_GDO2);               // brusflanker från mottagaren ska inte störa tidhållningen
  digitalWrite(PIN_LED_TX, HIGH);
  if (radioOk) { ccGoto(CC_STX); delay(1); }
  for (uint8_t b = 0; b < c.bursts; b++) {
    if (bilt) { sendFrame(biltBuf, n * BILT_REPEATS); delay(12); }   // tystnad efter sista paketet, som fjärren
    else for (uint8_t r = 0; r < NEXA_REPEATS; r++) sendFrame(f, n);
    if (b + 1 < c.bursts) delay(250);
  }
  if (radioOk) ccGoto(CC_SRX);
  gpio_intr_enable((gpio_num_t)PIN_GDO2);
  txBusy = false;
  txSeq++;
  txLedUntil = millis() + 60;
}

static void queueTx(uint32_t code, uint8_t unit, uint8_t kind, uint8_t level, uint8_t bursts) {
  uint8_t nx = (txHead + 1) % TXQ;
  if (nx == txTail) return;                              // kön full
  txq[txHead] = {code, unit, kind, level, bursts};
  txHead = nx;
}
static void processTx() {
  if (txTail == txHead || bootDownSince) return;
  TxCmd c = txq[txTail];
  txTail = (txTail + 1) % TXQ;
  radioTx(c);
}

// =====================================================================
//  Mottagning, Nexa och Biltema (avbrott på GDO2)
// =====================================================================
static void IRAM_ATTR rxIsr() {
  static uint32_t last = 0, val = 0, hi = 0, bval = 0;
  static uint8_t  count = 0, prevW = 0, bcount = 0;
  static bool     sync = false, highOk = false, bsync = false;
  uint32_t now = micros();
  uint32_t dur = now - last;
  last = now;
  if (txBusy) { sync = false; bsync = false; return; }
  dbgEdges++;
  if (capState == 2) {                                   // råinspelning: längden på perioden som just tog slut
    if (capN == 0) capFirstHigh = !gpio_get_level((gpio_num_t)PIN_GDO2);
    capBuf[capN++] = dur > 65535 ? 65535 : (uint16_t)dur;
    if (capN >= CAP_N) capState = 3;
  }
  if (!gpio_get_level((gpio_num_t)PIN_GDO2)) {           // fallande flank: en hög puls är slut
    hi = dur;
    highOk = (dur > 100 && dur < 700);
    if (!highOk) sync = false;
    return;
  }
  // Stigande flank: ett lågt mellanrum är slut. hi = pulsen före, dur = mellanrummet.
  // Biltema: kort puls + 6T = synk, kort puls + långt mellanrum = 1, lång puls + kort mellanrum = 0.
  bool ps = hi > 180 && hi < 650, pl = hi > 800 && hi < 1500;
  if (ps && dur > 1800 && dur < 2700) { bsync = true; bcount = 0; bval = 0; dbgBiltSync++; }
  else if (bsync) {
    if (ps && dur > 800 && dur < 1500) { bval = (bval << 1) | 1; bcount++; }
    else if (pl && dur > 150 && dur < 650) { bval <<= 1; bcount++; }
    else bsync = false;
    if (bsync && bcount == 24) { bsync = false; dbgBiltFrames++; if (!bReady) { bRaw = bval; bReady = true; } }
  }
  // Nexa
  if (!highOk) { sync = false; return; }
  if (dur > 2200 && dur < 3300) { sync = true; count = 0; val = 0; dbgNexaSync++; return; }   // start
  if (!sync) return;
  uint8_t w;
  if (dur < 700) w = 0; else if (dur > 900 && dur < 1900) w = 1; else { sync = false; return; }
  if (!(count & 1)) { prevW = w; count++; return; }      // första halvan av ett bitpar
  if (prevW == w) { sync = false; return; }              // kort-kort (dimpaket) eller långt-långt: inget av/på-paket
  val = (val << 1) | prevW;                              // långt-kort = 1, kort-långt = 0
  if (++count < 64) return;
  sync = false;
  dbgNexaFrames++;
  if (!rxReady) { rxRaw = val; rxReady = true; }
}

// =====================================================================
//  Enheter, regler, scheman
// =====================================================================
// Nästa Biltema-kod i tur för enhet i, 0 om ingen finns.
static uint32_t biltPick(int i, bool on) {
  uint32_t *a = on ? cod[i].on : cod[i].off;
  for (int k = 0; k < BILT_CODES; k++) {
    uint8_t x = (codIdx[i] + k) % BILT_CODES;
    if (a[x]) { codIdx[i] = (x + 1) % BILT_CODES; return a[x]; }
  }
  return 0;
}
static void devSet(int i, bool on, int level) {
  if (i < 0 || i >= MAX_DEV || !dev[i].used) return;
  Device &d = dev[i];
  if (d.proto == PROTO_BILT) {
    uint32_t c = biltPick(i, on);
    if (!c) return;                                      // ingen kod inspelad för det kommandot
    d.on = on ? 1 : 0; queueTx(c, 0, 3, 0, 1);
    devDirty = true; devDirtyAt = millis();
    return;
  }
  if (level >= 0 && d.type == 1) { d.level = level & 15; d.on = 1; queueTx(d.code, d.unit, 2, d.level, 1); }
  else { d.on = on ? 1 : 0; queueTx(d.code, d.unit, d.on, 0, 1); }
  devDirty = true; devDirtyAt = millis();
}
static void applyAct(uint8_t id, uint8_t act, uint8_t lvl) {
  if (id >= MAX_DEV || !dev[id].used) return;
  if (act == 0) devSet(id, false, -1);
  else if (act == 1) devSet(id, true, -1);
  else if (act == 2) devSet(id, true, lvl);
  else devSet(id, !dev[id].on, -1);
}

static bool timeValid() { return time(nullptr) > 1600000000; }
static bool localNow(struct tm &t) { if (!timeValid()) return false; time_t n = time(nullptr); localtime_r(&n, &t); return true; }

// Soluppgång och solnedgång (NOAA:s förenklade formler). Returnerar 0 = normal,
// 1 = solen går inte upp, 2 = solen går inte ner. Tider i minuter UTC.
static int sunTimes(int yday, double lat, double lon, double &riseUtc, double &setUtc) {
  const double PI_ = 3.14159265358979;
  double g = 2 * PI_ / 365.0 * (yday - 1);
  double eq = 229.18 * (0.000075 + 0.001868 * cos(g) - 0.032077 * sin(g) - 0.014615 * cos(2 * g) - 0.040849 * sin(2 * g));
  double de = 0.006918 - 0.399912 * cos(g) + 0.070257 * sin(g) - 0.006758 * cos(2 * g) + 0.000907 * sin(2 * g)
              - 0.002697 * cos(3 * g) + 0.00148 * sin(3 * g);
  double la = lat * PI_ / 180;
  double ch = cos(90.833 * PI_ / 180) / (cos(la) * cos(de)) - tan(la) * tan(de);
  if (ch > 1) return 1;
  if (ch < -1) return 2;
  double ha = acos(ch) * 180 / PI_;
  riseUtc = 720 - 4 * (lon + ha) - eq;
  setUtc  = 720 - 4 * (lon - ha) - eq;
  return 0;
}
static void updateSun(const struct tm &t) {
  if (sunDay == t.tm_yday) return;
  sunDay = t.tm_yday;
  time_t n = time(nullptr); struct tm g; gmtime_r(&n, &g);
  int offs = (t.tm_hour * 60 + t.tm_min) - (g.tm_hour * 60 + g.tm_min);
  if (offs > 720) offs -= 1440;
  if (offs < -720) offs += 1440;
  double r, s;
  sunKind = sunTimes(t.tm_yday + 1, cfg.lat, cfg.lon, r, s);
  if (sunKind == 0) { sunRise = (int)lround(r) + offs; sunSet = (int)lround(s) + offs; }
  else sunRise = sunSet = -1;
}
// 1 = mörkt, 0 = ljust, -1 = okänt (klockan inte synkad)
static int isDark() {
  struct tm t; if (!localNow(t)) return -1;
  updateSun(t);
  if (sunKind == 1) return 1;
  if (sunKind == 2) return 0;
  int m = t.tm_hour * 60 + t.tm_min;
  return (m < sunRise || m >= sunSet) ? 1 : 0;
}

// En sändare har hörts: kör reglerna som hör till den.
static void fireInput(int i, bool on) {
  inpLast[i] = millis() ? millis() : 1;
  for (int r = 0; r < MAX_RULE; r++) {
    Rule &x = rule[r];
    if (!x.used || !x.en || x.inp != i) continue;
    if (x.ev != 2 && x.ev != (on ? 1 : 0)) continue;
    int dk = isDark();
    if (x.cond == 1 && dk == 0) continue;
    if (x.cond == 2 && dk == 1) continue;
    applyAct(x.dev, x.act, x.lvl);
    revertAt[r] = x.revert ? (millis() + (uint32_t)x.revert * 60000UL) | 1 : 0;
  }
}
// Biltema 35-0136 använder GT-9000 version 1 (känt från FHEM-modulen SD_GT och pilights quigg_gt9000.c,
// som ger samma koder). Version 2 har andra tabeller och gäller fjärr-ID som börjar på 0, 4, 8 eller C;
// den stöds inte här, och portalen ger därför bara ut ID som börjar på 3. Koden är sex halvbytes:
// fjärr-ID, tre kedjade halvbytes, läge och knapp. Tabellerna står i rc-switch-form, den mottagna
// koden är inverterad mot den. Ger 1 = på, 0 = av, -1 = inte en giltig kod.
#define BILT_ALL 2                                       // knappen Alla
static const uint8_t GT_H[16] = { 0, 9, 15, 4, 10, 13, 5, 11, 3, 2, 1, 7, 14, 6, 12, 8 };
static int biltDecode(uint32_t code, uint16_t &sys, uint8_t &unit) {
  uint32_t v = ~code & 0xFFFFFF;
  uint8_t n[6]; for (int i = 0; i < 6; i++) n[i] = (v >> (20 - 4 * i)) & 15;
  sys = (uint16_t)(n[0] << 12 | (n[2] ^ GT_H[n[1]]) << 8 | (n[3] ^ GT_H[n[2]]) << 4 | (n[4] ^ GT_H[n[3]]));
  unit = n[5];
  uint16_t on, off;                                      // tillåtna lägen per knapp, en bit per värde
  switch (unit) {
    case 12:       on = 0x0462; off = 0x0984; break;     // A
    case 5:        on = 0xC009; off = 0x3210; break;     // B
    case 14:       on = 0x0984; off = 0x0462; break;     // C
    case 7:        on = 0x3210; off = 0xC009; break;     // D
    case BILT_ALL: on = 0x0984; off = 0x0462; break;
    default: return -1;
  }
  if (on >> n[4] & 1) return 1;
  if (off >> n[4] & 1) return 0;
  return -1;
}

static void onRf(uint32_t raw) {
  uint32_t code = raw >> 6; bool grp = (raw >> 5) & 1, on = (raw >> 4) & 1; uint8_t unit = raw & 15;
  rxSeq++; rxLastCode = code; rxLastUnit = unit; rxLastOn = on;
  rxLedUntil = millis() + 120;
  // Håll enheternas läge i fas när någon använder en fjärrkontroll med samma kod
  for (int i = 0; i < MAX_DEV; i++)
    if (dev[i].used && dev[i].proto == PROTO_NEXA && dev[i].code == code && (grp || dev[i].unit == unit)) { dev[i].on = on; devDirty = true; devDirtyAt = millis(); }
  for (int i = 0; i < MAX_INP; i++)
    if (inp[i].used && inp[i].proto == PROTO_NEXA && inp[i].code == code && (grp || inp[i].unit == unit)) fireInput(i, on);
}
// Ett Biltema-paket har hörts: spara det till inspelningen, håll enheternas läge i fas och kör reglerna.
static void onBilt(uint32_t code) {
  bLog[bSeq % BLOG] = code; bSeq++;
  rxLedUntil = millis() + 120;
  for (int i = 0; i < MAX_DEV; i++) {
    if (!dev[i].used || dev[i].proto != PROTO_BILT) continue;
    for (int k = 0; k < BILT_CODES; k++) {
      if (cod[i].on[k] == code)  { dev[i].on = 1; devDirty = true; devDirtyAt = millis(); }
      if (cod[i].off[k] == code) { dev[i].on = 0; devDirty = true; devDirtyAt = millis(); }
    }
  }
  uint16_t sys; uint8_t unit; int on = biltDecode(code, sys, unit);
  if (on < 0) return;
  for (int i = 0; i < MAX_INP; i++)                      // knappen Alla gäller fjärrens alla knappar
    if (inp[i].used && inp[i].proto == PROTO_BILT && inp[i].code == sys && (unit == BILT_ALL || inp[i].unit == unit)) fireInput(i, on == 1);
}
static void handleRx() {
  static uint32_t lastRaw = 0, lastRawAt = 0, lastEvt = 0, lastEvtAt = 0;
  static uint32_t bLast = 0, bLastAt = 0, bEvt = 0, bEvtAt = 0;
  uint32_t now = millis();
  if (bReady) {
    uint32_t c = bRaw; bReady = false;
    if (c && c == bLast && now - bLastAt < 400) {        // kräver två likadana paket i rad
      if (c == bEvt && now - bEvtAt < 800) bEvtAt = now; // samma knapptryckning
      else { bEvt = c; bEvtAt = now; onBilt(c); }
    }
    bLast = c; bLastAt = now;
  }
  if (!rxReady) return;
  uint32_t raw = rxRaw; rxReady = false;
  if (raw == lastRaw && now - lastRawAt < 400) {         // kräver två likadana paket i rad
    if (raw == lastEvt && now - lastEvtAt < 800) lastEvtAt = now;   // samma knapptryckning
    else { lastEvt = raw; lastEvtAt = now; onRf(raw); }
  }
  lastRaw = raw; lastRawAt = now;
}
static void handleReverts() {
  uint32_t now = millis();
  for (int r = 0; r < MAX_RULE; r++) {
    if (!revertAt[r] || (int32_t)(now - revertAt[r]) < 0) continue;
    revertAt[r] = 0;
    Rule &x = rule[r];
    if (!x.used) continue;
    applyAct(x.dev, x.act == 0 ? 1 : x.act == 3 ? 3 : 0, x.lvl);
  }
}
static void handleSchedules() {
  static int lastMin = -1;
  struct tm t; if (!localNow(t)) return;
  int m = t.tm_hour * 60 + t.tm_min;
  if (m == lastMin) return;
  lastMin = m;
  updateSun(t);
  int wd = (t.tm_wday + 6) % 7;                          // måndag = 0
  for (int i = 0; i < MAX_SCH; i++) {
    Sched &s = sch[i];
    if (!s.used || !s.en || !((s.days >> wd) & 1)) continue;
    int at;
    if (s.mode == 0) at = s.h * 60 + s.m;
    else { int b = s.mode == 1 ? sunRise : sunSet; if (b < 0) continue; at = b + s.off; }
    if (at == m) applyAct(s.dev, s.act, s.lvl);
  }
}

// =====================================================================
//  Användare och inloggning
// =====================================================================
// SHA-256 (FIPS 180-4). Fristående, så att firmwaren inte beror på vilken mbedTLS-version
// ESP32-kärnan råkar ha.
static const uint32_t SHA_K[64] = {
  0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
  0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
  0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
  0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
  0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
  0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
  0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
  0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
static inline uint32_t shaRor(uint32_t x, uint8_t n) { return (x >> n) | (x << (32 - n)); }
static void shaBlock(Sha256 &s, const uint8_t *p) {
  uint32_t w[64], v[8];
  for (int i = 0; i < 16; i++) w[i] = ((uint32_t)p[4 * i] << 24) | ((uint32_t)p[4 * i + 1] << 16) | ((uint32_t)p[4 * i + 2] << 8) | p[4 * i + 3];
  for (int i = 16; i < 64; i++)
    w[i] = w[i - 16] + (shaRor(w[i - 15], 7) ^ shaRor(w[i - 15], 18) ^ (w[i - 15] >> 3)) + w[i - 7] + (shaRor(w[i - 2], 17) ^ shaRor(w[i - 2], 19) ^ (w[i - 2] >> 10));
  memcpy(v, s.h, sizeof(v));
  for (int i = 0; i < 64; i++) {
    uint32_t t1 = v[7] + (shaRor(v[4], 6) ^ shaRor(v[4], 11) ^ shaRor(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + SHA_K[i] + w[i];
    uint32_t t2 = (shaRor(v[0], 2) ^ shaRor(v[0], 13) ^ shaRor(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
    v[7] = v[6]; v[6] = v[5]; v[5] = v[4]; v[4] = v[3] + t1; v[3] = v[2]; v[2] = v[1]; v[1] = v[0]; v[0] = t1 + t2;
  }
  for (int i = 0; i < 8; i++) s.h[i] += v[i];
}
static void shaInit(Sha256 &s) {
  static const uint32_t H0[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  memcpy(s.h, H0, sizeof(H0)); s.len = 0; s.total = 0;
}
static void shaUpdate(Sha256 &s, const uint8_t *d, size_t n) {
  s.total += n;
  while (n--) { s.buf[s.len++] = *d++; if (s.len == 64) { shaBlock(s, s.buf); s.len = 0; } }
}
static void shaFinal(Sha256 &s, uint8_t *out) {
  uint64_t bits = s.total * 8; uint8_t b = 0x80, l[8];
  shaUpdate(s, &b, 1); b = 0;
  while (s.len != 56) shaUpdate(s, &b, 1);
  for (int i = 0; i < 8; i++) l[i] = (uint8_t)(bits >> (56 - 8 * i));
  shaUpdate(s, l, 8);
  for (int i = 0; i < 8; i++) { out[4 * i] = s.h[i] >> 24; out[4 * i + 1] = s.h[i] >> 16; out[4 * i + 2] = s.h[i] >> 8; out[4 * i + 3] = s.h[i]; }
}
// Lösenord: SHA-256 över salt och lösenord, sedan 2000 varv över resultat och salt.
static void pwHash(const uint8_t *salt, const String &pw, uint8_t *out) {
  Sha256 c;
  shaInit(c); shaUpdate(c, salt, 16); shaUpdate(c, (const uint8_t *)pw.c_str(), pw.length()); shaFinal(c, out);
  for (int i = 0; i < 2000; i++) { shaInit(c); shaUpdate(c, out, 32); shaUpdate(c, salt, 16); shaFinal(c, out); }
}
static bool eqConst(const uint8_t *a, const uint8_t *b, size_t n) { uint8_t d = 0; for (size_t i = 0; i < n; i++) d |= a[i] ^ b[i]; return d == 0; }
static void setPassword(User &u, const String &pw) { esp_fill_random(u.salt, 16); pwHash(u.salt, pw, u.hash); }
static bool checkPassword(const User &u, const String &pw) { uint8_t h[32]; pwHash(u.salt, pw, h); return eqConst(h, u.hash, 32); }

static int authUser() {
  if (!server.hasHeader("Cookie")) return -1;
  String c = server.header("Cookie");
  int p = c.indexOf("ngw=");
  if (p < 0 || (int)c.length() < p + 36) return -1;
  uint8_t tok[16];
  for (int i = 0; i < 16; i++) {
    char h[3] = {c[p + 4 + 2 * i], c[p + 5 + 2 * i], 0}; char *e;
    tok[i] = (uint8_t)strtoul(h, &e, 16);
    if (*e) return -1;
  }
  for (int i = 0; i < MAX_SESS; i++)
    if (sess[i].used && eqConst(sess[i].token, tok, 16) && sess[i].user < MAX_USER && users[sess[i].user].used) return sess[i].user;
  return -1;
}
static void sendJson(int code, const String &s) { server.sendHeader("Cache-Control", "no-store"); server.send(code, "application/json", s); }
static void sendOk() { sendJson(200, "{\"ok\":true}"); }
static void sendErrCode(const char *msg, int code) { String s = "{\"ok\":false,\"err\":\""; s += msg; s += "\"}"; sendJson(code, s); }
static void sendErr(const char *msg) { sendErrCode(msg, 200); }
// Returnerar användarens index, eller -1 efter att ha svarat med 401/403.
static int need(bool admin) {
  int u = authUser();
  if (u < 0) { sendErrCode("Inte inloggad.", 401); return -1; }
  if (admin && !users[u].admin) { sendErrCode("Kräver administratör.", 403); return -1; }
  return u;
}
// Får användaren u styra enhet d? Administratörer och användare med "alla enheter" får allt.
static bool mayUse(int u, int d) { return users[u].admin || users[u].all || ((users[u].devs >> d) & 1); }
static int argInt(const char *n, int def) { return server.hasArg(n) ? server.arg(n).toInt() : def; }
static void setName(char *dst, size_t cap, String s) {
  s.trim();
  size_t n = s.length();
  if (n > cap - 1) { n = cap - 1; while (n > 0 && ((uint8_t)s[n] & 0xC0) == 0x80) n--; }   // klipp inte mitt i ett UTF-8-tecken
  memcpy(dst, s.c_str(), n); dst[n] = 0;
  for (size_t i = 0; i < n; i++) if ((uint8_t)dst[i] < 0x20) dst[i] = ' ';
}
static void jStr(String &o, const char *s) {
  o += '"';
  for (; *s; s++) { char c = *s; if (c == '"' || c == '\\') { o += '\\'; o += c; } else if ((uint8_t)c < 0x20) o += ' '; else o += c; }
  o += '"';
}
// Biltema-koder som text ("C0B4A3 C96C93") och tillbaka. parseCodes returnerar antal koder, -1 vid fel.
static void codesStr(String &o, const uint32_t *a) {
  bool first = true; char b[12];
  for (int k = 0; k < BILT_CODES; k++) { if (!a[k]) continue; if (!first) o += ' '; first = false; snprintf(b, sizeof(b), "%06lX", (unsigned long)(a[k] & 0xFFFFFF)); o += b; }
}
static bool codeSep(char c) { return c == ' ' || c == ',' || c == ';' || c == '\t' || c == '\r' || c == '\n'; }
static int parseCodes(const String &str, uint32_t *out) {
  int n = 0; const char *p = str.c_str();
  memset(out, 0, BILT_CODES * sizeof(uint32_t));
  for (;;) {
    while (codeSep(*p)) p++;
    if (!*p) return n;
    const char *q = p; uint32_t v = 0;
    while (isxdigit((unsigned char)*q)) { char c = *q++; v = (v << 4) | (uint32_t)(c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10); if (q - p > 6) return -1; }
    if (q == p || (*q && !codeSep(*q)) || v == 0) return -1;
    p = q;
    bool dup = false; for (int k = 0; k < n; k++) if (out[k] == v) dup = true;
    if (dup) continue;
    if (n >= BILT_CODES) return -1;
    out[n++] = v;
  }
}
static void hm(String &o, int m) { char b[8]; m = ((m % 1440) + 1440) % 1440; snprintf(b, sizeof(b), "%02d:%02d", m / 60, m % 60); o += b; }

// =====================================================================
//  Webb-API
// =====================================================================
static void hRoot() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html", apMode ? SETUP_HTML : APP_HTML);
}
static void hState() {
  int u = need(false); if (u < 0) return;
  bool adm = users[u].admin;
  struct tm t; bool tok = localNow(t);
  if (tok) updateSun(t);
  String o; o.reserve(6000);
  o += "{\"fw\":\"" FW_VERSION "\",\"build\":\"" FW_BUILD "\",\"prevFw\":"; jStr(o, prevFw);
  o += ",\"user\":"; jStr(o, users[u].name);
  o += ",\"admin\":"; o += adm ? "true" : "false";
  if (adm) {                                             // Biltemas färdiga koder och vilka som har delats ut
    o += ",\"bpool\":[";
    for (int i = 0; i < BILT_POOL_N; i++) { if (i) o += ','; o += BILT_POOL[i]; }
    o += "],\"bused\":"; o += biltUsed;
  }
  o += ",\"ssid\":"; jStr(o, WiFi.SSID().c_str());
  o += ",\"ip\":\""; o += WiFi.localIP().toString();
  o += "\",\"rssi\":"; o += (int)WiFi.RSSI();
  o += ",\"up\":"; o += (uint32_t)(millis() / 1000);
  o += ",\"timeOk\":"; o += tok ? "true" : "false";
  o += ",\"time\":\""; if (tok) hm(o, t.tm_hour * 60 + t.tm_min);
  o += "\",\"wd\":"; o += tok ? (t.tm_wday + 6) % 7 : 0;
  o += ",\"sun\":{\"rise\":\""; if (tok && sunRise >= 0) hm(o, sunRise);
  o += "\",\"set\":\""; if (tok && sunSet >= 0) hm(o, sunSet);
  o += "\"},\"radio\":"; o += radioOk ? "true" : "false";
  o += ",\"lat\":"; o += String(cfg.lat, 4); o += ",\"lon\":"; o += String(cfg.lon, 4);
  o += ",\"tz\":"; jStr(o, cfg.tz);
  o += ",\"rxSeq\":"; o += rxSeq; o += ",\"txSeq\":"; o += txSeq;
  o += ",\"dev\":["; bool first = true;
  for (int i = 0; i < MAX_DEV; i++) {
    if (!dev[i].used || !mayUse(u, i)) continue;
    if (!first) o += ',';
    first = false;
    o += "{\"id\":"; o += i; o += ",\"name\":"; jStr(o, dev[i].name);
    o += ",\"type\":"; o += dev[i].type; o += ",\"proto\":"; o += dev[i].proto;
    if (adm && dev[i].proto == PROTO_BILT) { o += ",\"con\":\""; codesStr(o, cod[i].on); o += "\",\"coff\":\""; codesStr(o, cod[i].off); o += "\""; }
    o += ",\"code\":"; o += adm ? dev[i].code : 0;
    o += ",\"unit\":"; o += dev[i].unit; o += ",\"fav\":"; o += dev[i].fav;
    o += ",\"on\":"; o += dev[i].on; o += ",\"level\":"; o += dev[i].level; o += '}';
  }
  o += "],\"sch\":["; first = true;
  for (int i = 0; adm && i < MAX_SCH; i++) {
    if (!sch[i].used) continue;
    if (!first) o += ',';
    first = false;
    o += "{\"id\":"; o += i; o += ",\"dev\":"; o += sch[i].dev; o += ",\"en\":"; o += sch[i].en;
    o += ",\"days\":"; o += sch[i].days; o += ",\"mode\":"; o += sch[i].mode; o += ",\"h\":"; o += sch[i].h;
    o += ",\"m\":"; o += sch[i].m; o += ",\"off\":"; o += sch[i].off; o += ",\"act\":"; o += sch[i].act;
    o += ",\"lvl\":"; o += sch[i].lvl; o += '}';
  }
  o += "],\"inp\":["; first = true;
  for (int i = 0; adm && i < MAX_INP; i++) {
    if (!inp[i].used) continue;
    if (!first) o += ',';
    first = false;
    o += "{\"id\":"; o += i; o += ",\"name\":"; jStr(o, inp[i].name);
    o += ",\"proto\":"; o += inp[i].proto; o += ",\"code\":"; o += inp[i].code; o += ",\"unit\":"; o += inp[i].unit;
    o += ",\"last\":"; o += inpLast[i] ? (int)((millis() - inpLast[i]) / 1000) : -1; o += '}';
  }
  o += "],\"rule\":["; first = true;
  for (int i = 0; adm && i < MAX_RULE; i++) {
    if (!rule[i].used) continue;
    if (!first) o += ',';
    first = false;
    o += "{\"id\":"; o += i; o += ",\"en\":"; o += rule[i].en; o += ",\"inp\":"; o += rule[i].inp;
    o += ",\"ev\":"; o += rule[i].ev; o += ",\"cond\":"; o += rule[i].cond; o += ",\"dev\":"; o += rule[i].dev;
    o += ",\"act\":"; o += rule[i].act; o += ",\"lvl\":"; o += rule[i].lvl; o += ",\"revert\":"; o += rule[i].revert; o += '}';
  }
  o += "],\"users\":["; first = true;
  for (int i = 0; adm && i < MAX_USER; i++) {
    if (!users[i].used) continue;
    if (!first) o += ',';
    first = false;
    o += "{\"id\":"; o += i; o += ",\"name\":"; jStr(o, users[i].name); o += ",\"admin\":"; o += users[i].admin;
    o += ",\"all\":"; o += users[i].all; o += ",\"devs\":"; o += users[i].devs; o += '}';
  }
  o += "]}";
  sendJson(200, o);
}

static void hLogin() {
  uint32_t now = millis();
  if (loginFails >= 5 && (int32_t)(now - loginLockUntil) < 0) { sendErr("För många försök. Vänta en minut."); return; }
  String name = server.arg("user"), pw = server.arg("pw"); name.trim();
  int u = -1;
  for (int i = 0; i < MAX_USER; i++) if (users[i].used && name.equalsIgnoreCase(users[i].name)) u = i;
  if (u < 0 || !checkPassword(users[u], pw)) {
    if (++loginFails >= 5) loginLockUntil = now + 60000;
    sendErr("Fel användarnamn eller lösenord.");
    return;
  }
  loginFails = 0;
  int s = -1;
  for (int i = 0; i < MAX_SESS; i++) if (!sess[i].used) { s = i; break; }
  if (s < 0) { s = nextSess; nextSess = (nextSess + 1) % MAX_SESS; }      // äldsta inloggningen får ge plats
  sess[s].used = 1; sess[s].user = u; esp_fill_random(sess[s].token, 16);
  saveSes();
  char hex[33]; for (int i = 0; i < 16; i++) snprintf(hex + 2 * i, 3, "%02x", sess[s].token[i]);
  String ck = "ngw="; ck += hex; ck += "; Path=/; Max-Age=31536000; HttpOnly; SameSite=Strict";
  server.sendHeader("Set-Cookie", ck);
  sendOk();
}
static void hLogout() {
  if (server.hasHeader("Cookie")) {
    int u = authUser();
    String c = server.header("Cookie"); int p = c.indexOf("ngw=");
    if (u >= 0 && p >= 0)
      for (int i = 0; i < MAX_SESS; i++) {
        if (!sess[i].used) continue;
        char hex[33]; for (int k = 0; k < 16; k++) snprintf(hex + 2 * k, 3, "%02x", sess[i].token[k]);
        if (c.substring(p + 4, p + 36).equalsIgnoreCase(hex)) sess[i].used = 0;
      }
    saveSes();
  }
  server.sendHeader("Set-Cookie", "ngw=; Path=/; Max-Age=0");
  sendOk();
}

static void hDevSet() {
  int u = need(false); if (u < 0) return;
  int id = argInt("id", -1);
  if (id < 0 || id >= MAX_DEV || !dev[id].used) { sendErr("Enheten finns inte."); return; }
  if (!mayUse(u, id)) { sendErrCode("Du får inte styra den enheten.", 403); return; }
  if (server.hasArg("lvl")) devSet(id, true, constrain(argInt("lvl", 0), 0, 15));
  else devSet(id, argInt("on", 0) != 0, -1);
  sendOk();
}
static void hAllOff() {
  int u = need(false); if (u < 0) return;
  for (int i = 0; i < MAX_DEV; i++) if (dev[i].used && mayUse(u, i)) devSet(i, false, -1);
  sendOk();
}
static void hDevSave() {
  if (need(true) < 0) return;
  int id = argInt("id", -1);
  bool bilt = argInt("proto", 0) == PROTO_BILT;
  uint32_t code = bilt ? 0 : strtoul(server.arg("code").c_str(), nullptr, 10);
  Codes nc; memset(&nc, 0, sizeof(nc));
  if (server.arg("name").length() == 0) { sendErr("Ange ett namn."); return; }
  if (bilt) {
    int a = parseCodes(server.arg("con"), nc.on), b = parseCodes(server.arg("coff"), nc.off);
    if (a < 0 || b < 0) { sendErr("Skriv högst fyra koder per rad, sex tecken var, till exempel C0B4A3."); return; }
    if (a == 0 || b == 0) { sendErr("Spela in minst en kod för På och en för Av."); return; }
    for (int i = 0; i < a; i++) for (int k = 0; k < b; k++) if (nc.on[i] == nc.off[k]) { sendErr("Samma kod kan inte vara både På och Av."); return; }
    for (int j = 0; j < MAX_DEV; j++) {                  // en kod får bara finnas i en enhet
      if (j == id || !dev[j].used || dev[j].proto != PROTO_BILT) continue;
      for (int i = 0; i < BILT_CODES; i++) for (int k = 0; k < BILT_CODES; k++) {
        uint32_t x = i < a ? nc.on[i] : 0, y = i < b ? nc.off[i] : 0;
        if ((x && (x == cod[j].on[k] || x == cod[j].off[k])) || (y && (y == cod[j].on[k] || y == cod[j].off[k]))) {
          sendErr("Koden används redan av en annan enhet. Tryck Ny kod."); return;
        }
      }
    }
  } else if (code < 1 || code > 0x3FFFFFF) { sendErr("Ogiltig radiokod."); return; }
  if (id < 0) { for (int i = 0; i < MAX_DEV; i++) if (!dev[i].used) { id = i; break; } if (id < 0) { sendErr("Det går inte att lägga till fler enheter."); return; } memset(&dev[id], 0, sizeof(Device)); dev[id].level = 15; }
  else if (id >= MAX_DEV || !dev[id].used) { sendErr("Enheten finns inte."); return; }
  Device &d = dev[id];
  d.used = 1; setName(d.name, sizeof(d.name), server.arg("name"));
  d.proto = bilt ? PROTO_BILT : PROTO_NEXA;
  d.type = (!bilt && argInt("type", 0)) ? 1 : 0; d.code = code; d.unit = bilt ? 0 : constrain(argInt("unit", 0), 0, 15); d.fav = argInt("fav", 0) ? 1 : 0;
  cod[id] = nc; codIdx[id] = 0;
  saveDev(); saveCod();
  if (bilt) {                                            // kom ihåg vilka färdiga koder som har delats ut
    uint32_t was = biltUsed; uint16_t sys; uint8_t un;
    for (int i = 0; i < BILT_CODES; i++) {
      if (!nc.on[i] || biltDecode(nc.on[i], sys, un) < 0) continue;
      for (int k = 0; k < BILT_POOL_N; k++) if (BILT_POOL[k] == sys) biltUsed |= 1UL << k;
    }
    if (biltUsed != was) prefs.putBytes("bpu", &biltUsed, sizeof(biltUsed));
  }
  String o = "{\"ok\":true,\"id\":"; o += id; o += '}';
  sendJson(200, o);
}
static void hDevDel() {
  if (need(true) < 0) return;
  int id = argInt("id", -1);
  if (id < 0 || id >= MAX_DEV) { sendErr("Enheten finns inte."); return; }
  dev[id].used = 0;
  memset(&cod[id], 0, sizeof(Codes)); saveCod();
  for (int i = 0; i < MAX_USER; i++) users[i].devs &= ~(1UL << id);      // en ny enhet på samma plats ärver inga rättigheter
  for (int i = 0; i < MAX_SCH; i++) if (sch[i].used && sch[i].dev == id) sch[i].used = 0;
  for (int i = 0; i < MAX_RULE; i++) if (rule[i].used && rule[i].dev == id) { rule[i].used = 0; revertAt[i] = 0; }
  saveDev(); saveSch(); saveRule(); saveUsr();
  sendOk();
}
static void hDevPair() {
  if (need(true) < 0) return;
  int id = argInt("id", -1);
  if (id < 0 || id >= MAX_DEV || !dev[id].used) { sendErr("Enheten finns inte."); return; }
  bool on = argInt("on", 1) != 0;
  if (dev[id].proto == PROTO_BILT) {
    uint32_t c = biltPick(id, on);
    if (!c) { sendErr("Enheten saknar inspelad kod."); return; }
    dev[id].on = on;
    queueTx(c, 0, 3, 0, PAIR_BURSTS);
    sendOk(); return;
  }
  dev[id].on = on;
  queueTx(dev[id].code, dev[id].unit, on ? 1 : 0, 0, PAIR_BURSTS);
  sendOk();
}
static void hSchSave() {
  if (need(true) < 0) return;
  int id = argInt("id", -1), d = argInt("dev", -1);
  if (d < 0 || d >= MAX_DEV || !dev[d].used) { sendErr("Välj en enhet."); return; }
  if (id < 0) { for (int i = 0; i < MAX_SCH; i++) if (!sch[i].used) { id = i; break; } if (id < 0) { sendErr("Det går inte att lägga till fler scheman."); return; } }
  else if (id >= MAX_SCH) { sendErr("Schemat finns inte."); return; }
  Sched &s = sch[id];
  memset(&s, 0, sizeof(s));
  s.used = 1; s.dev = d; s.en = argInt("en", 1) ? 1 : 0; s.days = argInt("days", 127) & 127;
  s.mode = constrain(argInt("mode", 0), 0, 2); s.h = constrain(argInt("h", 0), 0, 23); s.m = constrain(argInt("m", 0), 0, 59);
  s.off = constrain(argInt("off", 0), -180, 180); s.act = constrain(argInt("act", 1), 0, 2); s.lvl = constrain(argInt("lvl", 15), 0, 15);
  saveSch(); sendOk();
}
static void hSchDel() {
  if (need(true) < 0) return;
  int id = argInt("id", -1);
  if (id >= 0 && id < MAX_SCH) { sch[id].used = 0; saveSch(); }
  sendOk();
}
static void hInpSave() {
  if (need(true) < 0) return;
  int id = argInt("id", -1);
  uint32_t code = strtoul(server.arg("code").c_str(), nullptr, 10);
  if (server.arg("name").length() == 0) { sendErr("Ange ett namn."); return; }
  bool bilt = argInt("proto", 0) == PROTO_BILT;
  int unit = argInt("unit", 0);
  if (bilt) {
    if (code > 0xFFFF || !(unit == 12 || unit == 5 || unit == 14 || unit == 7 || unit == BILT_ALL)) { sendErr("Tryck på Lyssna och använd sändaren först."); return; }
  } else if (code < 1 || code > 0x3FFFFFF) { sendErr("Tryck på Lyssna och använd sändaren först."); return; }
  if (id < 0) { for (int i = 0; i < MAX_INP; i++) if (!inp[i].used) { id = i; break; } if (id < 0) { sendErr("Det går inte att lägga till fler sändare."); return; } inpLast[id] = 0; }
  else if (id >= MAX_INP || !inp[id].used) { sendErr("Sändaren finns inte."); return; }
  for (int i = 0; i < MAX_INP; i++)                      // På och Av på samma knapp är en och samma sändare
    if (i != id && inp[i].used && inp[i].proto == (bilt ? PROTO_BILT : PROTO_NEXA) && inp[i].code == code && inp[i].unit == unit) {
      sendErr("Knappen finns redan som sändare. På och Av hör till samma sändare: välj Slår på eller Slår av i regeln."); return;
    }
  Input &x = inp[id];
  x.used = 1; setName(x.name, sizeof(x.name), server.arg("name")); x.code = code; x.unit = constrain(unit, 0, 15);
  x.proto = bilt ? PROTO_BILT : PROTO_NEXA;
  saveInp(); sendOk();
}
static void hInpDel() {
  if (need(true) < 0) return;
  int id = argInt("id", -1);
  if (id < 0 || id >= MAX_INP) { sendErr("Sändaren finns inte."); return; }
  inp[id].used = 0;
  for (int i = 0; i < MAX_RULE; i++) if (rule[i].used && rule[i].inp == id) { rule[i].used = 0; revertAt[i] = 0; }
  saveInp(); saveRule(); sendOk();
}
static void hRuleSave() {
  if (need(true) < 0) return;
  int id = argInt("id", -1), i = argInt("inp", -1), d = argInt("dev", -1);
  if (i < 0 || i >= MAX_INP || !inp[i].used) { sendErr("Välj en sändare."); return; }
  if (d < 0 || d >= MAX_DEV || !dev[d].used) { sendErr("Välj en enhet."); return; }
  if (id < 0) { for (int k = 0; k < MAX_RULE; k++) if (!rule[k].used) { id = k; break; } if (id < 0) { sendErr("Det går inte att lägga till fler regler."); return; } }
  else if (id >= MAX_RULE) { sendErr("Regeln finns inte."); return; }
  Rule &x = rule[id];
  memset(&x, 0, sizeof(x)); revertAt[id] = 0;
  x.used = 1; x.en = argInt("en", 1) ? 1 : 0; x.inp = i; x.dev = d;
  x.ev = constrain(argInt("ev", 1), 0, 2); x.cond = constrain(argInt("cond", 0), 0, 2);
  x.act = constrain(argInt("act", 1), 0, 3); x.lvl = constrain(argInt("lvl", 15), 0, 15); x.revert = constrain(argInt("revert", 0), 0, 720);
  saveRule(); sendOk();
}
static void hRuleDel() {
  if (need(true) < 0) return;
  int id = argInt("id", -1);
  if (id >= 0 && id < MAX_RULE) { rule[id].used = 0; revertAt[id] = 0; saveRule(); }
  sendOk();
}
static void hRx() {
  if (need(true) < 0) return;
  String o = "{\"seq\":"; o += rxSeq; o += ",\"code\":"; o += rxLastCode; o += ",\"unit\":"; o += rxLastUnit; o += ",\"on\":"; o += rxLastOn;
  o += ",\"bseq\":"; o += bSeq; o += ",\"b\":[";              // Biltema: de senaste koderna, äldst först
  uint32_t n = bSeq < BLOG ? bSeq : BLOG;
  for (uint32_t k = 0; k < n; k++) { if (k) o += ','; o += bLog[(bSeq - n + k) % BLOG]; }
  o += "]}";
  sendJson(200, o);
}
static int radioRssi() { uint8_t rs = ccStatus(0x34); return (rs >= 128 ? (int)rs - 256 : (int)rs) / 2 - 74; }
// Råinspelning. POST startar: mäter grundnivån och väntar sedan på att signalstyrkan stiger 15 dB.
static void hCapStart() {
  if (need(true) < 0) return;
  if (!radioOk) { sendErr("Radiomodulen svarar inte."); return; }
  long sum = 0; for (int i = 0; i < 8; i++) { sum += radioRssi(); delay(2); }
  capBase = (int)(sum / 8); capMax = capBase; capN = 0; capAt = millis(); capState = 1;
  sendOk();
}
static void handleCap() {
  static uint32_t last = 0;
  if (capState != 1) return;
  uint32_t now = millis();
  if (now - last < 3) return;
  last = now;
  int r = radioRssi();
  if (r > capMax) capMax = r;
  if (r >= capBase + 15) { capN = 0; capState = 2; }
  else if (now - capAt > 20000) capState = 4;
}
static void hCap() {
  if (need(true) < 0) return;
  uint8_t st = capState;
  String o; o.reserve(2600);
  o += "{\"state\":"; o += st; o += ",\"base\":"; o += capBase; o += ",\"max\":"; o += capMax;
  o += ",\"high\":"; o += (int)capFirstHigh; o += ",\"d\":[";
  if (st == 3) for (int i = 0; i < CAP_N; i++) { if (i) o += ','; o += capBuf[i]; }
  o += "]}";
  sendJson(200, o);
}
// Felsökning: radions läge och vad som kommer in på GDO2
static void hRadio() {
  if (need(true) < 0) return;
  uint8_t ver = 0, st = 0xFF, rs = 0;
  if (radioOk) { ver = ccStatus(0x31); st = ccState(); rs = ccStatus(0x34); }   // VERSION, MARCSTATE, RSSI
  int dbm = (rs >= 128 ? (int)rs - 256 : (int)rs) / 2 - 74;
  String o = "{\"ok\":"; o += radioOk ? "true" : "false";
  o += ",\"ver\":"; o += ver; o += ",\"state\":"; o += st; o += ",\"rssi\":"; o += dbm;
  o += ",\"pin\":"; o += (int)gpio_get_level((gpio_num_t)PIN_GDO2);
  o += ",\"eps\":"; o += dbgEps; o += ",\"edges\":"; o += (uint32_t)dbgEdges;
  o += ",\"ns\":"; o += (uint32_t)dbgNexaSync; o += ",\"nf\":"; o += (uint32_t)dbgNexaFrames;
  o += ",\"bs\":"; o += (uint32_t)dbgBiltSync; o += ",\"bf\":"; o += (uint32_t)dbgBiltFrames;
  o += ",\"rxSeq\":"; o += rxSeq; o += ",\"bseq\":"; o += bSeq;
  o += ",\"rmt\":"; o += rmtOk ? "true" : "false"; o += ",\"txSeq\":"; o += txSeq; o += '}';
  sendJson(200, o);
}
static void hSettings() {
  if (need(true) < 0) return;
  String tz = server.arg("tz");
  if (tz.length() == 0 || tz.length() >= sizeof(cfg.tz)) { sendErr("Ogiltig tidszon."); return; }
  cfg.lat = constrain(server.arg("lat").toFloat(), -90.0f, 90.0f);
  cfg.lon = constrain(server.arg("lon").toFloat(), -180.0f, 180.0f);
  strlcpy(cfg.tz, tz.c_str(), sizeof(cfg.tz));
  saveCfg();
  setenv("TZ", cfg.tz, 1); tzset();
  sunDay = -1;
  sendOk();
}
static void hPassword() {
  int u = need(false); if (u < 0) return;
  if (!checkPassword(users[u], server.arg("old"))) { sendErr("Nuvarande lösenord stämmer inte."); return; }
  if (server.arg("new").length() < 6) { sendErr("Det nya lösenordet måste ha minst sex tecken."); return; }
  setPassword(users[u], server.arg("new")); saveUsr();
  sendOk();
}
static bool validUserName(const String &n) {
  if (n.length() < 1 || n.length() > 20) return false;
  for (size_t i = 0; i < n.length(); i++) {
    uint8_t c = n[i];
    if (!(isalnum(c) || c == '.' || c == '_' || c == '-' || c >= 0x80)) return false;
  }
  return true;
}
static void hUserSave() {
  if (need(true) < 0) return;
  int id = argInt("id", -1);
  String name = server.arg("name"), pw = server.arg("pw"); name.trim();
  if (!validUserName(name)) { sendErr("Användarnamnet får bara innehålla bokstäver, siffror, punkt, bindestreck och understreck."); return; }
  for (int i = 0; i < MAX_USER; i++) if (users[i].used && i != id && name.equalsIgnoreCase(users[i].name)) { sendErr("Användarnamnet är upptaget."); return; }
  if (id < 0) {
    if (pw.length() < 6) { sendErr("Lösenordet måste ha minst sex tecken."); return; }
    for (int i = 1; i < MAX_USER; i++) if (!users[i].used) { id = i; break; }
    if (id < 0) { sendErr("Det går inte att lägga till fler användare."); return; }
    memset(&users[id], 0, sizeof(User)); users[id].used = 1;
  } else if (id < 1 || id >= MAX_USER || !users[id].used) { sendErr("Användaren finns inte."); return; }
  else if (pw.length() > 0 && pw.length() < 6) { sendErr("Lösenordet måste ha minst sex tecken."); return; }
  strlcpy(users[id].name, name.c_str(), sizeof(users[id].name));
  users[id].all = argInt("all", 1) ? 1 : 0;
  users[id].devs = strtoul(server.arg("devs").c_str(), nullptr, 10);
  if (pw.length()) setPassword(users[id], pw);
  saveUsr(); sendOk();
}
static void hUserDel() {
  if (need(true) < 0) return;
  int id = argInt("id", -1);
  if (id < 1 || id >= MAX_USER) { sendErr("Användaren kan inte tas bort."); return; }
  users[id].used = 0;
  for (int i = 0; i < MAX_SESS; i++) if (sess[i].used && sess[i].user == id) sess[i].used = 0;
  saveUsr(); saveSes(); sendOk();
}
static void hWifi() {
  if (need(true) < 0) return;
  String ss = server.arg("ssid"); ss.trim();
  if (ss.length() < 1 || ss.length() > 32 || server.arg("pass").length() > 64) { sendErr("Ogiltigt nätverksnamn eller lösenord."); return; }
  strlcpy(cfg.ssid, ss.c_str(), sizeof(cfg.ssid)); strlcpy(cfg.pass, server.arg("pass").c_str(), sizeof(cfg.pass));
  saveCfg(); sendOk();
  rebootAt = millis() + 1500;
}
static void hReboot() { if (need(true) < 0) return; if (devDirty) saveDev(); sendOk(); rebootAt = millis() + 1000; }
static void hFactory() {
  int u = need(true); if (u < 0) return;
  if (!checkPassword(users[u], server.arg("pw"))) { sendErr("Fel lösenord."); return; }
  sendOk(); delay(300);
  factoryReset();
}
static void hOtaDone() {
  if (!otaAuth) { sendErrCode("Kräver administratör.", 403); return; }
  if (otaStarted && !Update.hasError()) {
    String o = "{\"ok\":true,\"ver\":"; jStr(o, otaVer); o += '}';
    sendJson(200, o);
    rebootAt = millis() + 1500;
  } else {
    txBusy = false;
    sendErr(otaTagOk ? "Filen gick inte att installera. Försök igen." : "Filen är inte en 433 Gateway-firmware. Inget har ändrats.");
  }
}
static void hOtaUpload() {
  HTTPUpload &up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    int u = authUser();
    otaAuth = (u >= 0 && users[u].admin);
    otaStarted = false; otaTagOk = false; otaVerDone = false; otaMatch = 0; otaVerLen = 0; otaVer[0] = 0;
    if (otaAuth) { if (devDirty) saveDev(); txBusy = true; otaStarted = Update.begin(UPDATE_SIZE_UNKNOWN); }
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!otaAuth || !otaStarted) return;
    for (size_t i = 0; i < up.currentSize && !otaVerDone; i++) {          // leta efter versionsmärket i filen
      char c = (char)up.buf[i];
      if (!otaTagOk) {
        if (c == FW_TAG[otaMatch]) { if (++otaMatch == FW_TAG_LEN) otaTagOk = true; }
        else otaMatch = (c == FW_TAG[0]) ? 1 : 0;
      } else if (c == ';' || otaVerLen >= sizeof(otaVer) - 1) { otaVer[otaVerLen] = 0; otaVerDone = true; }
      else otaVer[otaVerLen++] = c;
    }
    if (Update.write(up.buf, up.currentSize) != up.currentSize) otaStarted = false;
  } else if (up.status == UPLOAD_FILE_END) {
    if (!otaAuth || !otaStarted) return;
    if (otaTagOk && otaVerDone) otaStarted = Update.end(true);            // först nu byts startpartitionen
    else { Update.abort(); otaStarted = false; otaTagOk = false; }
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.abort(); otaStarted = false; txBusy = false;
  }
}

// ----- Endast i AP-läge -----
static void hScan() {
  if (!apMode && need(true) < 0) return;
  String o = "{\"configured\":"; o += users[0].used ? "true" : "false"; o += ",\"nets\":[";
  int n = WiFi.scanNetworks();
  bool first = true;
  for (int i = 0; i < n && i < 24; i++) {
    String ss = WiFi.SSID(i);
    if (ss.length() == 0) continue;
    bool dup = false;
    for (int k = 0; k < i; k++) if (WiFi.SSID(k) == ss) dup = true;       // listan är sorterad på signalstyrka
    if (dup) continue;
    if (!first) o += ',';
    first = false;
    o += "{\"ssid\":"; jStr(o, ss.c_str()); o += ",\"rssi\":"; o += (int)WiFi.RSSI(i);
    o += ",\"lock\":"; o += WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? 0 : 1; o += '}';
  }
  WiFi.scanDelete();
  o += "]}";
  sendJson(200, o);
}
static void hSetup() {
  if (!apMode) { sendErrCode("Gatewayen är redan ansluten.", 403); return; }
  String ss = server.arg("ssid"), pw = server.arg("adminpw"); ss.trim();
  if (ss.length() < 1 || ss.length() > 32 || server.arg("pass").length() > 64) { sendErr("Ogiltigt nätverksnamn eller lösenord."); return; }
  if (users[0].used) {
    if (!checkPassword(users[0], pw)) { delay(1000); sendErr("Fel lösenord till 433 Gateway."); return; }
  } else {
    if (pw.length() < 6) { sendErr("Lösenordet måste ha minst sex tecken."); return; }
    memset(&users[0], 0, sizeof(User));
    users[0].used = 1; users[0].admin = 1; strlcpy(users[0].name, "admin", sizeof(users[0].name));
    setPassword(users[0], pw); saveUsr();
  }
  strlcpy(cfg.ssid, ss.c_str(), sizeof(cfg.ssid)); strlcpy(cfg.pass, server.arg("pass").c_str(), sizeof(cfg.pass));
  saveCfg(); sendOk();
  rebootAt = millis() + 1500;
}
static void hNotFound() {
  if (apMode) { server.sendHeader("Location", "http://192.168.4.1/"); server.send(302, "text/plain", ""); }
  else server.send(404, "text/plain", "Not found");
}

static void webInit() {
  static const char *HDRS[] = {"Cookie"};
  server.collectHeaders(HDRS, 1);
  server.on("/", HTTP_GET, hRoot);
  server.on("/api/state", HTTP_GET, hState);
  server.on("/api/rx", HTTP_GET, hRx);
  server.on("/api/radio", HTTP_GET, hRadio);
  server.on("/api/cap", HTTP_GET, hCap);
  server.on("/api/cap", HTTP_POST, hCapStart);
  server.on("/api/scan", HTTP_GET, hScan);
  server.on("/api/setup", HTTP_POST, hSetup);
  server.on("/api/login", HTTP_POST, hLogin);
  server.on("/api/logout", HTTP_POST, hLogout);
  server.on("/api/dev/set", HTTP_POST, hDevSet);
  server.on("/api/alloff", HTTP_POST, hAllOff);
  server.on("/api/dev/save", HTTP_POST, hDevSave);
  server.on("/api/dev/del", HTTP_POST, hDevDel);
  server.on("/api/dev/pair", HTTP_POST, hDevPair);
  server.on("/api/sch/save", HTTP_POST, hSchSave);
  server.on("/api/sch/del", HTTP_POST, hSchDel);
  server.on("/api/inp/save", HTTP_POST, hInpSave);
  server.on("/api/inp/del", HTTP_POST, hInpDel);
  server.on("/api/rule/save", HTTP_POST, hRuleSave);
  server.on("/api/rule/del", HTTP_POST, hRuleDel);
  server.on("/api/settings", HTTP_POST, hSettings);
  server.on("/api/password", HTTP_POST, hPassword);
  server.on("/api/user/save", HTTP_POST, hUserSave);
  server.on("/api/user/del", HTTP_POST, hUserDel);
  server.on("/api/wifi", HTTP_POST, hWifi);
  server.on("/api/reboot", HTTP_POST, hReboot);
  server.on("/api/factory", HTTP_POST, hFactory);
  server.on("/api/ota", HTTP_POST, hOtaDone, hOtaUpload);
  server.onNotFound(hNotFound);
  server.begin();
}

// =====================================================================
//  Lysdioder, BOOT-knapp, WiFi
// =====================================================================
static void handleLeds() {
  uint32_t now = millis();
  bool tx, rx;
  if (bootDownSince && now - bootDownSince > 2000) tx = rx = (now / 100) & 1;     // snabb blink: fabriksåterställning på väg
  else if (apMode) tx = rx = (now / 400) & 1;                                     // AP-läge: båda blinkar
  else { tx = (int32_t)(txLedUntil - now) > 0; rx = (int32_t)(rxLedUntil - now) > 0; }
  digitalWrite(PIN_LED_TX, tx); digitalWrite(PIN_LED_RX, rx);
}
static void pollBoot() {
#if PIN_BOOT >= 0
  static uint32_t lastPoll = 0;
  uint32_t now = millis();
  if (now - lastPoll < 20) return;
  lastPoll = now;
  if (gpio_get_level((gpio_num_t)PIN_BOOT)) { bootDownSince = 0; return; }
  if (!bootDownSince) bootDownSince = now ? now : 1;
  if (now - bootDownSince >= 20000) factoryReset();
#endif
}
static void startAp() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID);
  dns.start(53, "*", WiFi.softAPIP());
  apMode = true; apSince = millis();
}
static void startWifi() {
  WiFi.persistent(false);
  if (cfg.ssid[0] && users[0].used) {
    WiFi.setHostname(HOSTNAME);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(cfg.ssid, cfg.pass);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 45000) {
      digitalWrite(PIN_LED_RX, (millis() / 250) & 1);                             // grön blink: ansluter
      pollBoot();
      delay(20);
    }
    digitalWrite(PIN_LED_RX, LOW);
    if (WiFi.status() == WL_CONNECTED) {
      MDNS.begin(MDNS_NAME); MDNS.addService("http", "tcp", 80);
      configTzTime(cfg.tz, "pool.ntp.org", "time.cloudflare.com");
      return;
    }
    WiFi.disconnect(true);
  }
  startAp();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_TX, OUTPUT); pinMode(PIN_LED_RX, OUTPUT);
  pinMode(PIN_GDO0, OUTPUT); digitalWrite(PIN_GDO0, LOW);
  pinMode(PIN_GDO2, INPUT_PULLDOWN);                     // CC1101 driver pinnen; pull-down om ledningen saknas
#if PIN_BOOT >= 0
  if (PIN_BOOT != PIN_MISO) pinMode(PIN_BOOT, INPUT_PULLUP);
#endif
  prefs.begin("ngw", false);
  loadAll();
  String was = prefs.getString("ver", "");                 // kom ihåg vilken version som kördes före en uppdatering
  if (!(was == FW_VERSION)) { if (was.length()) prefs.putString("prev", was.c_str()); prefs.putString("ver", FW_VERSION); }
  strlcpy(prevFw, prefs.getString("prev", "").c_str(), sizeof(prevFw));
  radioOk = radioInit();
  rmtOk = rmtInit(PIN_GDO0, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_2, 1000000);
  attachInterrupt(digitalPinToInterrupt(PIN_GDO2), rxIsr, CHANGE);
  Serial.printf("\n433 Gateway v%s (%s), radio %s\n", FW_VERSION, FW_BUILD, radioOk ? "OK" : "saknas");
  startWifi();
  webInit();
  if (apMode) Serial.println("AP-lage: anslut till WiFi-natet " AP_SSID " och oppna http://192.168.4.1");
  else Serial.printf("Ansluten: http://%s  eller  http://%s.local\n", WiFi.localIP().toString().c_str(), MDNS_NAME);
}

void loop() {
  server.handleClient();
  if (apMode) dns.processNextRequest();
  pollBoot();
  handleRx();
  handleCap();
  processTx();
  handleSchedules();
  handleReverts();
  handleLeds();
  uint32_t now = millis();
  static uint32_t rxChk = 0;                             // radion ska alltid stå i mottagning när den inte sänder
  if (radioOk && now - rxChk >= 2000) { rxChk = now; if (ccState() != CC_ST_RX) ccGoto(CC_SRX); }
  static uint32_t epsAt = 0, epsLast = 0;
  if (now - epsAt >= 1000) { uint32_t e = dbgEdges; dbgEps = (uint32_t)((uint64_t)(e - epsLast) * 1000 / (now - epsAt)); epsLast = e; epsAt = now; }
  if (devDirty && now - devDirtyAt > 30000) saveDev();                            // spara lägen först när det varit lugnt en stund
  if (rebootAt && (int32_t)(now - rebootAt) >= 0) { if (devDirty) saveDev(); ESP.restart(); }
  // Reserv-AP efter misslyckad anslutning: försök med det sparade nätverket igen efter fem minuter
  if (apMode && cfg.ssid[0] && now - apSince > 300000 && WiFi.softAPgetStationNum() == 0) ESP.restart();
  delay(1);
}
