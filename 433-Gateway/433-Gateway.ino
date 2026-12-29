/*
  433 Gateway
  Versionen sätts på ett ställe, FW_VERSION längre ner. Höj den vid varje ändring
  och lägg till en rad i historiken, så syns rätt version i gränssnittet och vid
  uppdatering via WiFi.

  Versionshistorik
    v1.0  2026-12-17  Första utgåvan: Nexa självlärande och Biltema 35-0136, sändning och
                      mottagning, parning, 25 färdiga Biltema-koder, AP-setup, användare med
                      enhetsbehörighet, scheman med soltider, automationer, uppdatering via
                      WiFi, felsökning av radion, fabriksåterställning med BOOT.
    v1.01 2026-12-26  Temperatur- och fuktsensorer med protokollet Nexus-TH (Biltema art.nr 84-0815):
                      lägg till, visning på Hem, Byt ID och regler på temperatur och luftfuktighet.
                      Brandvarnare Biltema art.nr 21-8005: lägg till, larm med kvittering och regler.
                      Brandvarnarna har förtur före allt annat. Mejl vid brandlarm via Gmail.
    v1.02 2026-12-27  Mäter varje fjärrkontrolls, sensors och brandvarnares verkliga frekvens när den
                      läggs till, och ställer in mottagaren efter de uppmätta (se FRQ_STEP).
                      Sänder till uttagen på fjärrkontrollens uppmätta frekvens.
    v1.03 2026-12-27  Temperatur- och fuktsensorer från Telldus/Proove: F007TPH med inbyggd givare och prob
                      på sladd, FT007TH och andra med samma protokoll (se SEN_FINE).
    v1.04 2026-12-27  En titt efter brandvarnare som har väntat på ett Telldus-paket tas igen: nästa titt
                      kommer lika mycket tidigare (se smkTask).
    v1.05 2026-12-28  Repeater: en andra enhet med samma firmware, 433-repeater.local, blir en extra antenn åt
                      huvudenheten över WiFi (se LNK_PORT).
                      Rättat: Nexa-koderna sändes utan sina 32 bitar (se nexaFrame).
    v1.06 2026-12-29  Brandlarm skickas vidare med MQTT, till exempel till Homey Pro (se mqSend).

  433 MHz-gateway för två system:
    Nexa självlärande och kompatibla (Proove, Anslut, Telldus, Luxorparts,
    KlikAanKlikUit, Intertechno, HomeEasy).
    Biltema fjärrströmbrytare 35-0136 (protokollet GT-9000). Portalen räknar fram en ny
    kod till varje enhet, eller spelar in en riktig fjärrkontrolls koder (se BILT_T).

  Temperatur- och fuktsensorer med protokollet Nexus-TH tas emot (se NEXUS_BITS), och Telldus/Proove
  F007TPH med släktingar (se SEN_FINE).

  Brandvarnare Biltema 21-8005 tas emot på 433,30 MHz (se SMK_EVERY). Gatewayen sänder aldrig till dem.

  Utvecklad med:
    Nexa fjärrkontroll LYCT-705 (signalerna uppmätta med rtl_433)
    Nexa stickproppsmottagare MYCR-250
    Biltema fjärrströmbrytare 35-0136, fjärrkontroll och mottagare
    Biltema temperatursensor art.nr 84-0815, extra sensor till 84-0812_14 (signalen uppmätt med rtl_433)
    Biltema brandvarnare art.nr 21-8005 (signalen uppmätt med RTL-SDR)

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
#include <WiFiUdp.h>
#include <NetworkClientSecure.h>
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

#define FW_VERSION "1.06"
#define FW_BUILD   __DATE__ " " __TIME__
// Märke som ligger i den kompilerade .bin-filen. Uppdateringen via WiFi letar efter det
// för att se att filen är en 433 Gateway-firmware och vilken version den innehåller.
static const char FW_TAG[] = "433GW-FW:" FW_VERSION ";";
#define FW_TAG_LEN 9
#define HOSTNAME   "433-Gateway"
#define MDNS_NAME  "433-gateway"
#define AP_SSID    "433-Gateway"
#define RPT_HOST   "433-Repeater"          // samma tre namn när enheten är repeater
#define RPT_MDNS   "433-repeater"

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

// ---------- Nexus-TH, temperatur och luftfuktighet ----------
// Uppmätt med rtl_433 på Biltema art.nr 84-0815: OOK, alla pulser ca 500 us.
//   Mellanrum 1000 us = 0, 2000 us = 1, 4000 us = paketet slut
// 36 bitar, högsta biten först: 8 ID, 1 batteri OK, 1 oanvänd, 2 kanal (0 = kanal 1),
// 12 temperatur i tiondels grader med tecken, 4 ettor, 8 luftfuktighet i procent.
// Paketet upprepas ca nio gånger, ungefär en gång i minuten. Sensorn slumpar ett nytt ID vid
// varje batteribyte. Kontrollsumma saknas, därför krävs två likadana paket och rimliga värden.
#define NEXUS_BITS    36

// ---------- Telldus/Proove F007TPH, temperatur och luftfuktighet ----------
// Protokollet är Fine Offset WH2 (heter Fineoffset-TelldusProove i rtl_433), inte det som Ambient Weather
// F007TH använder trots det lika namnet. Tiderna är uppmätta på rtl_433:s inspelningar av en F007TPH: OOK.
//   Puls 450-600 us = 1, 1450 us = 0, mellanrum alltid ca 1000 us
// 8 eller 9 ettor, sedan 40 bitar, högsta biten först: 4 typ (alltid 4), 8 ID, 1 minustecken,
// 11 temperatur i tiondels grader, 8 luftfuktighet i procent (255 = saknas), 8 CRC (polynom 0x31).
// ID:t slumpas inte utan ställs med mikrobrytarna i sensorn: 1, tre bitar kanal (0 = kanal 1), och sist 7 för
// den inbyggda givaren eller 8 för proben på sladden, som saknar fukt. F007TPH hörs alltså som två sensorer.
// Batteristatus sänds inte. I inspelningarna kommer paketet bara en gång, därför räcker ett paket när
// kontrollsumman stämmer. Av samma skäl mäts inte sensorns frekvens: sändningen är slut när den är tolkad.
#define SEN_FINE      16         // Sensor.ch och Reading.ch för de här sensorerna, 0-3 är Nexus-kanaler
#define FINE_WAIT     120        // ms: så länge får ett påbörjat paket skjuta upp en titt efter brandvarnare

// ---------- Biltema brandvarnare 21-8005 ----------
// Uppmätt med RTL-SDR på två brandvarnare: 2-FSK på 433,30 MHz, 100 kbit/s. Efter växlande ettor och
// nollor kommer 54 52 4E 49, fyra byte ID, ett kommando och en kontrollsumma (ID och kommando summerade).
// Paketet upprepas var 1,5:e ms i 1,5 sekunder. Kommando 0x55 sänds av testknappen, 0x11 vid ihopkoppling.
// Vilket kommando riktig rök ger är inte uppmätt, så allt utom ihopkoppling räknas som larm.
// Radion lyssnar annars på 433,92 MHz och tittar därför in på 433,30 en kort stund flera gånger per
// sekund. Det kostar högst ett paket av de andra protokollen, som alla upprepar sina.
// Brandvarnarna har förtur. Tittarna görs av en egen uppgift (smkTask) med högre prioritet än loop(), så
// att varken portalen, WiFi-sökning eller en uppdatering kan hindra dem. Bara en pågående sändning, högst
// ca 0,5 s, får radion att vänta, och brandvarnarens sändning är tre gånger så lång.
#define SMK_EVERY     300        // ms mellan tittarna, sändningen varar ca 1540 ms
#define SMK_LISTEN    4000       // us per titt, drygt två paket
#define SMK_LEN       7          // byte efter synkordet: 49, ID, kommando, summa
#define SMK_PAIR      0x11
#define SMK_QUIET     30000UL    // ms tystnad innan en ny sändning räknas som ett nytt larm
#define MAX_SMK       8
#define SMK_LOG       8          // senast hörda, till "Lägg till brandvarnare"
#define INP_SMK       100        // Rule.inp: 100 + plats = en viss brandvarnare
#define INP_SMK_ANY   200        // Rule.inp: vilken tillagd brandvarnare som helst

// ---------- Frekvensmätning ----------
// Billiga sändare ligger ofta några tiotal kHz från den frekvens de är märkta med. CC1101 kan bara mäta
// avvikelsen själv vid FSK (registret FREQEST), inte vid OOK. Därför mäts de två slagen på olika sätt:
//   OOK (Nexa, Biltema, Nexus): medan sändningen pågår stegas ett smalt filter, 102 kHz, förbi 433,92 MHz
//     och signalstyrkan noteras i varje steg. Mitt emellan de två flankerna ligger sändaren.
//     Två svep i rad måste ge samma svar, annars kastas mätningen och nästa sändning får duga.
//   FSK (brandvarnarna): FREQEST läses vid varje mottaget paket, och medianen av de senaste används.
// Mottagaren vet inte vem som sänder härnäst, så den kan inte stå på en egen frekvens för varje enhet.
// Den ställs mitt emellan de uppmätta, och bandbredden görs så smal som deras spridning tillåter: mindre
// brus ger bättre känslighet. Finns en sändare som inte är uppmätt används full bandbredd, 325 kHz.
// Medan portalen lyssnar efter en ny enhet gäller alltid 433,92 MHz (433,30) och full bandbredd.
// Ett uttag sänder inget och går inte att mäta. Det antas ligga på samma frekvens som sin fjärrkontroll, så
// sändningen görs där: i första hand den fjärrkontroll som enheten delar kod med, annars medelvärdet av de
// uppmätta fjärrkontrollerna i samma system (Nexa eller Biltema). Är ingen uppmätt gäller 433,92 MHz.
// Brandvarnarna har förtur även här: radion släpps efter varje mätpunkt, högst ca 15 ms, och ett larm avbryter
// mätningen. Deras egen frekvens mäts i det vanliga lyssnandet och tar ingen extra tid.
// Frekvensen sparas i en byte per enhet, som var oanvänd och 0 i v1.01: 0 = inte uppmätt, annars
// 128 + avvikelsen i steg om 2 kHz.
#define FRQ_STEP      25         // kHz mellan mätpunkterna
#define FRQ_N         17         // mätpunkter: -200 till +200 kHz
#define FRQ_SWEEPS    3          // högst så många svep per försök
#define FRQ_AGREE     12         // kHz: så lika ska två svep vara
#define FRQ_TRIES     8          // misslyckade försök innan en känd sändare lämnas i fred till nästa omstart
#define FRQ_LOG       12
#define FRQ_MARGIN    60         // kHz på var sida om de uppmätta: signalens bredd, mätfel och temperaturdrift
#define FRQ_OOK       433920     // kHz
#define FRQ_SMK       433301
#define PROTO_NEXUS   2          // bara i FrqLog

// ---------- Repeater ----------
// En andra enhet med samma firmware kan ställas in som repeater. Den är då bara en extra antenn: allt den hör
// skickas över WiFi till huvudenheten, och huvudenhetens kommandon sänds ut från båda. Enheter, regler, scheman,
// larm och mejl finns bara i huvudenheten.
//   Länk:   UDP på LNK_PORT. Repeatern ropar ut sig på nätverket (HELLO) och huvudenheten svarar (WELCOME).
//     Alla paket är signerade med HMAC-SHA256. Nyckeln räknas fram ur en kod på tolv tecken som huvudenheten
//     visar och som skrivs in i repeatern; den skickas aldrig. Varje anslutning får en egen nyckel av två
//     slumptal, och paketen är numrerade, så ett inspelat paket går inte att spela upp igen.
//     Innehållet är inte krypterat. Det är samma koder som sänds öppet på 433 MHz.
//   Sändning: först huvudenheten, sedan repeatern, aldrig samtidigt, eftersom en mottagare som hör båda annars
//     inte hör någon. Till en dimmer sänds På som en ljusnivå, för ett På till en dimmer som redan lyser
//     startar på många modeller en upp- och nedreglering.
//   Mottagning: hör båda samma tryck räknas det en gång (rfHeard). Det den ena enheten sänder hörs av den andra
//     och ska inte räknas alls (echoHit).
//   Fjärrkontroller: ett tryck som ena enheten hör sänds ut från den andra när knappen har släppts, så att det
//     inte krockar med fjärrkontrollens egen sändning. Det gäller bara koder som finns som enhet eller sändare,
//     inte grannars, och inte dimrar, av samma skäl som ovan. Ett nyare kommando stryker det som väntar.
//   Brandvarnarna har förtur även här: båda enheterna lyssnar var för sig, och en hörd brandvarnare skickas före
//     allt annat och på nytt tills huvudenheten har svarat, även om kontakten har varit bruten en stund.
#define LNK_PORT      4330
#define LNK_VER       1
#define LNK_PING      2000       // ms mellan livstecknen
#define LNK_LOST      7000       // ms utan svar innan länken räknas som bruten
#define LNK_EVQ       16         // händelser som väntar på kvittens i repeatern
#define LNK_MAC       16         // byte av signaturen som skickas med
#define LNK_SMK_KEEP  600000UL   // ms som en hörd brandvarnare sparas om huvudenheten inte svarar
#define RF_QUIET      300        // ms tystnad innan en knapp räknas som släppt
#define RELAY_WAIT    600        // ms tystnad innan trycket sänds vidare, så att ett snabbt På och Av hinner höras först
#define ECHO_MS       1500       // ms efter en egen sändning som samma kod räknas som eko
#define CODE_LEN      12
enum { EV_START = 1, EV_END, EV_SEN, EV_FRQ, EV_SMK };   // händelser från repeatern, se lnkEvent()

// ---------- Gränser ----------
#define MAX_SEN   8
#define MAX_SRULE 16
#define SR_SILENT 1800000UL      // ms: en regel som ska återgå gör det om sensorn är tyst så här länge
#define SEN_LOG   12             // senast hörda sensorer, även grannars, till "Lägg till sensor"
#define MAX_DEV   32
#define MAX_SCH   32
#define MAX_INP   16
#define MAX_RULE  24
#define MAX_USER  6
#define MAX_SESS  10
#define CFG_MAGIC 0x4E475731UL   // "NGW1"

struct Device  { uint8_t used, type, unit, fav, on, level, proto, frq; uint32_t code; char name[32]; };   // proto: PROTO_NEXA eller PROTO_BILT, frq: fjärrkontrollen med samma kod
struct Codes   { uint32_t on[BILT_CODES], off[BILT_CODES]; };   // Biltema: 24-bitarskoder, 0 = tom plats
struct Sched   { uint8_t used, dev, en, days, mode, h, m, act, lvl, rsv; int16_t off; };
struct Input   { uint8_t used, unit, proto, frq; uint32_t code; char name[32]; };   // Biltema: code = fjärr-ID, unit = knappens halvbyte
struct Rule    { uint8_t used, en, inp, ev, cond, dev, act, lvl; uint16_t revert; uint8_t rsv[2]; };
struct User    { uint8_t used, admin, all, rsv; char name[24]; uint8_t salt[16]; uint8_t hash[32]; uint32_t devs; };   // devs: bitmask över tillåtna enheter
struct Session { uint8_t used, user, rsv[2]; uint8_t token[16]; };
struct Config  { uint32_t magic; char ssid[33]; char pass[65]; char tz[48]; float lat, lon; };
struct Sha256  { uint32_t h[8]; uint8_t buf[64]; uint32_t len; uint64_t total; };
struct Sensor  { uint8_t used, code, ch, frq; char name[32]; };   // code: sensorns ID, ch: 0-3 eller SEN_FINE
// Sensorregel: what 0 temperatur, 1 fukt; dir 0 över, 1 under; gränserna i tiondelar (grader eller procent).
// back: gör motsatsen när värdet har passerat blim. active sparas, så att en omstart inte tappar en fläkt som går.
struct SenRule { uint8_t used, en, sen, what, dir, dev, act, lvl, back, active, rsv[2]; int16_t lim, blim; };
struct Reading { uint8_t ok, code, ch, batt, hum; int8_t rssi; int16_t temp; uint32_t at; };   // temp i tiondels grader, hum 0 = saknas
struct Smoke    { uint8_t used, frq, rsv[2]; uint32_t code; char name[32]; };
struct SmokeAl  { uint8_t on, cmd, mq, rsv; uint32_t at; };   // okvitterat larm, sparas. at: klockslag, 0 = okänt. mq: ska skickas med MQTT
struct SmokeLog { uint8_t ok, cmd, fn; int8_t f[5]; uint32_t code, at; };   // f: senaste avvikelserna i steg om 2 kHz, fn: antal
struct FrqLog   { uint8_t ok, proto, frq, tries; uint32_t key, at; };
struct MailCfg  { uint8_t on, rsv; uint16_t port; char host[64], user[72], pass[64], to[200]; };   // to: adresser med komma emellan
struct MailPend { uint8_t on, cmd, rsv[2]; uint32_t at; char name[32]; };   // brandlarm som ska mejlas, sparas
struct MailJob  { MailCfg c; MailPend p; int slot, res; uint32_t gen; char msg[120]; };   // slot -1 = testmejl
struct SmkHit  { uint32_t code; uint8_t cmd; int8_t off; };   // off: avvikelse i steg om 2 kHz
struct MqCfg    { uint8_t on, rsv; uint16_t port; char host[64], user[64], pass[64], topic[64]; };
struct MqJob    { MqCfg c; char text[40], msg[120]; int slot, res; uint32_t gen; };   // slot -1 = testmeddelande
// kind: 0 av, 1 på, 2 dimra, 3 Biltema-kod (code = 24 bitar), 4 Nexa som det hördes (code = 32 bitar)
// where: 1 härifrån, 2 från repeatern, 3 båda. rel: ett fjärrtryck som sänds vidare
struct TxCmd   { uint32_t code; uint8_t unit, kind, level, bursts, dev, where, rel; };
struct RptCfg  { uint8_t role, on, norelay, rsv; uint8_t key[32]; };   // role 1 = den här enheten är repeater. on: nyckel finns
struct Press   { uint8_t ok, proto, seen, open, rel; uint32_t raw, last[2], openAt; };   // ett tryck. seen: bit 0 hört här, bit 1 av repeatern
struct Echo    { uint8_t ok, proto, busy; uint32_t raw, at; };
struct LnkEv   { uint8_t ok, type, len, tries; uint32_t id, at, next; uint8_t d[8]; };   // repeaterns händelser
struct LnkTx   { uint8_t on, ack, left; uint32_t id, t0, next; int tf; TxCmd c; };        // kommandot som repeatern håller på med

static Device  dev[MAX_DEV];
static Codes   cod[MAX_DEV];               // Biltema-koder, samma index som dev
static uint8_t codIdx[MAX_DEV];            // nästa kod i tur
static Sched   sch[MAX_SCH];
static Input   inp[MAX_INP];
static Rule    rule[MAX_RULE];
static User    users[MAX_USER];
static Session sess[MAX_SESS];
static Config  cfg;
static Sensor  sen[MAX_SEN];
static Reading senVal[MAX_SEN];            // senaste mätningen, sparas inte över omstart
static SenRule srule[MAX_SRULE];
static Smoke    smk[MAX_SMK];
static SmokeAl  smkAl[MAX_SMK];
static MailCfg  mailCfg;
static MailPend mailP[MAX_SMK];
static MailJob  mailJob;                   // ägs av mailTask medan mailState är 1
static volatile uint8_t mailState = 0;     // 0 ledig, 1 skickar, 2 klar
static uint8_t  mailSt[MAX_SMK], mailTries[MAX_SMK];   // mailSt: 0 inget, 1 på väg, 2 skickat, 3 nytt försök väntar, 4 gav upp
static uint32_t mailNext[MAX_SMK], mailGen[MAX_SMK], mailAt[MAX_SMK], mailMsgAt = 0;
static bool     mailTest = false, mailOk = false;
static char     mailMsg[120] = "";
static MqCfg    mqCfg;
static MqJob    mqJob;                     // ägs av mqTask medan mqState är 1
static volatile uint8_t mqState = 0;       // som mailState
static uint8_t  mqSt[MAX_SMK], mqTries[MAX_SMK];       // som mailSt
static uint32_t mqNext[MAX_SMK], mqGen[MAX_SMK], mqAt[MAX_SMK];
static bool     mqTest = false, mqOk = false;
static char     mqMsg[120] = "";
static uint32_t smkSeen[MAX_SMK];          // millis när den senast hördes, 0 = aldrig
static SmokeLog smkLog[SMK_LOG];
static uint32_t dbgSmkFrames = 0, dbgSmkBad = 0, dbgSmkPeakAt = 0;   // bad: synkord hört men fel innehåll
static int      dbgSmkPeak = -138;         // starkaste signal på 433,30 MHz de senaste 30 s, dBm
static FrqLog  frqLog[FRQ_LOG];            // senast hörda OOK-sändare och deras uppmätta frekvens
static int     ookOff = 0, ookBw = 325;    // mottagarens läge på 433,92: avvikelse och bandbredd i kHz
static volatile int smkOff = 0;            // och på 433,30
static uint32_t addAt = 0, smkAddAt = 0;   // millis när portalen senast lyssnade efter en ny enhet, 0 = aldrig
static Reading senLog[SEN_LOG];            // allt som hörts, en rad per ID och kanal

static RptCfg   rpt;
static WiFiUDP  udp;
static bool     lnkOpen = false, lnkSess = false, lnkPend = false;   // sess: gällande nyckel finns, pend: ny väntar på första paketet
static uint8_t  lnkS[32], lnkP[32], lnkRn[8], lnkMn[8];
static uint32_t lnkTxN = 0, lnkRxN = 0, lnkRxAt = 0, lnkId = 0;
static IPAddress lnkIp, lnkPIp;
static char     lnkFw[9] = "";
static int8_t   lnkRssi = 0; static uint8_t lnkRadio = 0;
static uint32_t lnkHeard = 0;              // antal händelser som repeatern har skickat
static Press    press[6];
static Echo     echo[8];
static LnkEv    lnkEv[LNK_EVQ];
static LnkTx    rTx;
static uint32_t rfTxEnd = 0;               // millis när någon av enheterna senast slutade sända
static uint32_t rfTxFrom = 0;              // millis när den sändningen, eller raden av sändningar, började
static uint32_t wantKey = 0, wantAt = 0; static uint8_t wantProto = 0;   // sändare som huvudenheten vill ha uppmätt
static bool isRpt() { return rpt.role == 1; }
static bool linkUp() { return lnkSess && millis() - lnkRxAt < LNK_LOST; }
static void linkPoll();
static void lnkQueue(uint8_t type, const uint8_t *d, uint8_t len, uint32_t at);
static void lnkSmoke(uint32_t code, uint8_t cmd, int8_t off);
static void relayCancel(uint8_t proto, uint32_t raw);
static int  biltDecode(uint32_t code, uint16_t &sys, uint8_t &unit);

static WebServer   server(80);
static DNSServer   dns;
static Preferences prefs;

static bool     apMode = false, radioOk = false, rmtOk = false;
static uint32_t apSince = 0, rebootAt = 0, bootDownSince = 0;
static uint32_t txLedUntil = 0, rxLedUntil = 0;
static uint32_t txSeq = 0, rxSeq = 0, rxSeqSen = 0;   // rxSeqSen: sensorer, skilt från rxSeq som "Lyssna" väntar på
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

#define TXQ 64                             // fler platser än enheter, så att "Släck allt" får plats
static TxCmd   txq[TXQ]; static uint8_t txHead = 0, txTail = 0;
static TxCmd   alq[TXQ]; static uint8_t alHead = 0, alTail = 0;   // larmreglernas kommandon, sänds alltid först
static bool    alarmTx = false;            // sant medan en larmregel körs: kommandon läggs i alq
static SemaphoreHandle_t radioMx = nullptr;   // en i taget använder radion: loop() eller smkTask
static QueueHandle_t     smkQ = nullptr;      // brandvarnare som smkTask har hört
struct RadioLock { RadioLock() { if (radioMx) xSemaphoreTakeRecursive(radioMx, portMAX_DELAY); } ~RadioLock() { if (radioMx) xSemaphoreGiveRecursive(radioMx); } };

// Delas med avbrottsrutinen
static volatile bool     txBusy = false;
static volatile bool     rxReady = false;
static volatile uint32_t rxRaw = 0;
static volatile bool     bReady = false;   // Biltema-paket
static volatile uint32_t bRaw = 0;
static volatile bool     nReady = false;   // Nexus-paket
static volatile uint64_t nRaw = 0;
static volatile bool     fReady = false;   // Telldus-paket
static volatile uint64_t fRaw = 0;
static volatile uint8_t  fCount = 0;       // bitar hittills i det paket som tas emot
// Räknare till "Testa mottagning": flanker på GDO2, startpulser och hela paket per protokoll
static volatile uint32_t dbgEdges = 0, dbgNexaSync = 0, dbgNexaFrames = 0, dbgBiltSync = 0, dbgBiltFrames = 0, dbgNexusFrames = 0, dbgFineFrames = 0;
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
static void saveSen()  { prefs.putBytes("sen",  sen,   sizeof(sen)); }
static void saveSRule() { prefs.putBytes("srule", srule, sizeof(srule)); }
static void saveSmk()  { prefs.putBytes("smk",  smk,   sizeof(smk)); }
static void saveSmkAl() { prefs.putBytes("smka", smkAl, sizeof(smkAl)); }
static void saveMail()  { prefs.putBytes("mail",  &mailCfg, sizeof(mailCfg)); }
static void saveMailP() { prefs.putBytes("mailp", mailP, sizeof(mailP)); }
static void saveMq()    { prefs.putBytes("mqtt", &mqCfg, sizeof(mqCfg)); }
static void saveRpt()   { prefs.putBytes("rpt",  &rpt, sizeof(rpt)); }
static void saveCfg()  { prefs.putBytes("cfg",  &cfg,  sizeof(cfg)); }

static void loadAll() {
  loadBlob("dev", dev, sizeof(dev));     loadBlob("sch", sch, sizeof(sch));
  loadBlob("inp", inp, sizeof(inp));     loadBlob("rule", rule, sizeof(rule));
  loadBlob("usr", users, sizeof(users)); loadBlob("ses", sess, sizeof(sess));
  loadBlob("cfg", &cfg, sizeof(cfg));     loadBlob("cod", cod, sizeof(cod));
  loadBlob("bpu", &biltUsed, sizeof(biltUsed)); loadBlob("sen", sen, sizeof(sen));
  loadBlob("srule", srule, sizeof(srule));
  loadBlob("smk", smk, sizeof(smk));     loadBlob("smka", smkAl, sizeof(smkAl));
  loadBlob("mail", &mailCfg, sizeof(mailCfg)); loadBlob("mailp", mailP, sizeof(mailP));
  loadBlob("mqtt", &mqCfg, sizeof(mqCfg));
  loadBlob("rpt", &rpt, sizeof(rpt));
  if (isRpt()) {
    // En repeater styr inget själv. Det som fanns i enheten ligger kvar i flashminnet, orört, och kommer
    // tillbaka om den görs till huvudenhet igen. Portalens anrop som sparar sådant finns inte i repeatern.
    memset(dev, 0, sizeof(dev));   memset(cod, 0, sizeof(cod));     memset(sch, 0, sizeof(sch));
    memset(inp, 0, sizeof(inp));   memset(rule, 0, sizeof(rule));   memset(sen, 0, sizeof(sen));
    memset(srule, 0, sizeof(srule)); memset(smk, 0, sizeof(smk));   memset(smkAl, 0, sizeof(smkAl));
    memset(&mailCfg, 0, sizeof(mailCfg)); memset(mailP, 0, sizeof(mailP));
    memset(&mqCfg, 0, sizeof(mqCfg));
  }
  for (int i = 0; i < MAX_SMK; i++) if (mqCfg.on && smkAl[i].on && smkAl[i].mq) mqSt[i] = 1;   // hann inte iväg före omstarten
  for (int i = 0; i < MAX_SMK; i++) if (mailP[i].on) mailSt[i] = 1;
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

// Avvikande register för brandvarnarna: 2-FSK på 433,301 MHz, 100 kbit/s, ca 38 kHz deviation, 232 kHz
// bandbredd, synkord 52 4E, sju byte till FIFO. Övriga värden är datablads/SmartRF-värden för 100 kbit/s.
static const uint8_t CC_SMK[][2] = {
  {0x00, 0x2E},                               // GDO2 högohmig, så att avkodarna för 433,92 inte störs
  {0x04, 0x52}, {0x05, 0x4E},                 // synkord
  {0x06, SMK_LEN}, {0x07, 0x00}, {0x08, 0x00},// fast längd, ingen CRC, FIFO
  {0x0B, 0x08}, {0x0D, 0x10}, {0x0E, 0xAA}, {0x0F, 0x59},
  {0x10, 0x7B}, {0x11, 0xF8}, {0x12, 0x02}, {0x15, 0x44},
  {0x17, 0x0C},                               // stanna i mottagning efter ett paket
  {0x19, 0x1D}, {0x1A, 0x1D}, {0x1B, 0xC7}, {0x1C, 0x00}, {0x1D, 0xB2}, {0x21, 0xB6}, {0x23, 0xEA},
};
static void ccFreq(uint32_t base, int khz) {              // kretsen måste stå i viloläget
  uint32_t f = base + (int32_t)khz * 65536 / 26000;      // 26 MHz / 2^16 = 0,397 kHz per steg
  ccWrite(0x0D, f >> 16); ccWrite(0x0E, f >> 8); ccWrite(0x0F, f);
}
#define CC_F_OOK 0x10B071UL                              // samma värden som i tabellerna
#define CC_F_SMK 0x10AA59UL
static void ccOokRegs() {
  for (size_t i = 0; i < sizeof(CC_INIT) / 2; i++) ccWrite(CC_INIT[i][0], CC_INIT[i][1]);
  if (ookOff) ccFreq(CC_F_OOK, ookOff);
  if (ookBw != 325) ccWrite(0x10, ookBw == 203 ? 0x87 : ookBw == 232 ? 0x77 : 0x67);
  ccWrite(0x1A, 0x6C);                         // BSCFG, kretsens grundvärde
}

static bool radioInit() {
  pinMode(PIN_CSN, OUTPUT); digitalWrite(PIN_CSN, HIGH);
  SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, -1);
  gpio_set_pull_mode((gpio_num_t)PIN_MISO, GPIO_PULLUP_ONLY);
  digitalWrite(PIN_CSN, LOW); delayMicroseconds(10);
  digitalWrite(PIN_CSN, HIGH); delayMicroseconds(50);
  ccStrobe(CC_SRES); delay(2);
  uint8_t ver = ccStatus(0x31);                // VERSION, normalt 0x14 eller 0x04
  if (ver == 0x00 || ver == 0xFF) return false;
  ccOokRegs();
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
  auto put = [&](bool b) { if (b) { sym(NEXA_T * 5); sym(NEXA_T); } else { sym(NEXA_T); sym(NEXA_T * 5); } };
  sym(NEXA_T * 10 + NEXA_T / 2);                         // start
  if (kind == 4) { for (int i = 31; i >= 0; i--) put((code >> i) & 1); sym(NEXA_T * 40); return n; }   // hela paketet som det hördes
  for (int i = 25; i >= 0; i--) put((code >> i) & 1);
  put(false);                                            // gruppbit
  if (kind == 2) { sym(NEXA_T); sym(NEXA_T); } else put(kind == 1);
  for (int i = 3; i >= 0; i--) put((unit >> i) & 1);
  if (kind == 2) for (int i = 3; i >= 0; i--) put((level >> i) & 1);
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
static int frqKhz(uint8_t f) { return ((int)f - 128) * 2; }     // sparad byte till avvikelse i kHz
// Avvikelsen att sända med till en enhet: fjärrkontrollens, annars medelvärdet för systemet (se FRQ_STEP).
static int frqTx(uint8_t proto, uint8_t own) {
  if (own) return frqKhz(own);
  int sum = 0, n = 0;
  for (int i = 0; i < MAX_INP; i++) if (inp[i].used && inp[i].proto == proto && inp[i].frq) { sum += frqKhz(inp[i].frq); n++; }
  for (int i = 0; i < MAX_DEV; i++) if (dev[i].used && dev[i].proto == proto && dev[i].frq) { sum += frqKhz(dev[i].frq); n++; }
  return n ? sum / n : 0;
}
static int txOffset(const TxCmd &c) {
  uint8_t own = 0, proto = c.kind == 3 ? PROTO_BILT : PROTO_NEXA, un; uint16_t sys;
  uint32_t nx = c.kind == 4 ? c.code >> 6 : c.code;
  if (c.rel)                                             // sändaren som trycket kom från
    for (int i = 0; i < MAX_INP && !own; i++)
      if (inp[i].used && inp[i].proto == proto && (proto == PROTO_NEXA ? inp[i].code == nx : (biltDecode(c.code, sys, un) >= 0 && inp[i].code == sys))) own = inp[i].frq;
  for (int i = 0; i < MAX_DEV && !own; i++) {
    if (!dev[i].used || dev[i].proto != proto) continue;
    bool hit = proto == PROTO_NEXA && dev[i].code == nx;
    for (int k = 0; k < BILT_CODES && proto == PROTO_BILT; k++) if (cod[i].on[k] == c.code || cod[i].off[k] == c.code) hit = true;
    if (hit) own = dev[i].frq;
  }
  return frqTx(proto, own);
}
static void radioTx(const TxCmd &c, int tf) {              // tf: avvikelse från 433,92 MHz i kHz
  rmt_data_t f[80];
  bool bilt = c.kind == 3;
  size_t n = bilt ? biltFrame(f, c.code) : nexaFrame(f, c.code, c.unit, c.kind, c.level);
  // Biltema-paketen har ingen paus emellan, så alla tolv läggs i en buffert och går ut i ett svep.
  // Annars hamnar programmets fördröjning mellan två anrop mitt i pulståget.
  if (bilt) for (uint8_t r = 0; r < BILT_REPEATS; r++) memcpy(biltBuf + r * n, f, n * sizeof(rmt_data_t));
  bool was = txBusy;                                     // sant under en uppdatering, ska då förbli det
  txBusy = true;
  digitalWrite(PIN_LED_TX, HIGH);
  // Ett fjärrtryck som sänds vidare görs kortare, så att fjärrens nästa tryck inte dränks av det.
  uint8_t reps = c.rel ? (bilt ? BILT_REPEATS : NEXA_REPEATS) * 2 / 3 : bilt ? BILT_REPEATS : NEXA_REPEATS;
  for (uint8_t b = 0; b < c.bursts; b++) {
    {
    RadioLock lk;                                        // släpps mellan omgångarna, så att brandvarnarna hörs
    gpio_intr_disable((gpio_num_t)PIN_GDO2);             // brusflanker från mottagaren ska inte störa tidhållningen
    if (radioOk) {
      if (tf != ookOff) { ccStrobe(CC_SIDLE); ccWait(CC_ST_IDLE); ccFreq(CC_F_OOK, tf); }     // uttagets frekvens
      ccGoto(CC_STX); delay(1);
    }
    if (bilt) { sendFrame(biltBuf, n * reps); delay(12); }   // tystnad efter sista paketet, som fjärren
    else for (uint8_t r = 0; r < reps; r++) sendFrame(f, n);
    if (radioOk) {
      if (tf != ookOff) { ccStrobe(CC_SIDLE); ccWait(CC_ST_IDLE); ccFreq(CC_F_OOK, ookOff); }
      ccGoto(CC_SRX);
    }
    gpio_intr_enable((gpio_num_t)PIN_GDO2);
    }
    if (b + 1 < c.bursts) { delay(250); if (smkQ && uxQueueMessagesWaiting(smkQ)) break; }   // larm avbryter en parning
  }
  txBusy = was;
  txSeq++;
  rfTxEnd = millis();
  txLedUntil = rfTxEnd + 60;
}

// ----- Eko: det som den ena enheten sänder hörs av den andra -----
static bool txRaw(const TxCmd &c, uint8_t &proto, uint32_t &raw) {        // paketet som mottagaren kommer att se
  if (c.kind == 2) return false;                         // dimpaket avkodas inte
  proto = c.kind == 3 ? PROTO_BILT : PROTO_NEXA;
  raw = c.kind >= 3 ? c.code : c.code << 6 | (uint32_t)(c.kind == 1) << 4 | c.unit;
  return true;
}
static void echoAdd(const TxCmd &c, bool busy, uint32_t ago = 0) {   // busy: sändningen pågår, annars slutade den för ago ms sedan
  uint8_t p; uint32_t raw;
  if (!rpt.on || !txRaw(c, p, raw)) return;
  uint32_t now = millis(); int k = 0;
  for (int i = 0; i < 8; i++) {
    if (echo[i].ok && echo[i].proto == p && echo[i].raw == raw) { k = i; break; }
    if (!echo[i].ok || (echo[k].ok && now - echo[i].at > now - echo[k].at)) k = i;
  }
  echo[k] = {1, p, (uint8_t)busy, raw, now - ago};
}
static bool echoHit(uint8_t proto, uint32_t raw, uint32_t age) {
  uint32_t now = millis();
  for (Echo &e : echo) if (e.ok && e.proto == proto && e.raw == raw && now - e.at < (e.busy ? 5000 : ECHO_MS) + age) return true;
  return false;
}

static void queueTx(uint32_t code, uint8_t unit, uint8_t kind, uint8_t level, uint8_t bursts, uint8_t dv = 0xFF) {
  // ett fjärrtryck som väntar på att sändas vidare får inte komma efteråt och ta tillbaka det här kommandot
  relayCancel(kind == 3 ? PROTO_BILT : PROTO_NEXA, kind == 3 ? code : code << 6 | unit);
  if (alarmTx) {
    uint8_t nx = (alHead + 1) % TXQ;
    if (nx == alTail) return;
    alq[alHead] = {code, unit, kind, level, bursts, dv, 3, 0}; alHead = nx;
    // ett äldre kommando till samma enhet får inte sändas efteråt och ta tillbaka larmregelns läge
    for (uint8_t i = txTail; i != txHead; i = (i + 1) % TXQ) if (dv != 0xFF && txq[i].dev == dv) txq[i].bursts = 0;
    return;
  }
  uint8_t nx = (txHead + 1) % TXQ;
  if (nx == txTail) return;                              // kön full
  txq[txHead] = {code, unit, kind, level, bursts, dv, 3, 0};
  txHead = nx;
}
// Sänder ett kommando härifrån och lämnar det sedan till repeatern. Fortsättningen sköts i linkPoll().
static void sendCmd(TxCmd c) {
  bool r = (c.where & 2) && !isRpt() && linkUp();
  if (r && c.kind == 1 && c.dev < MAX_DEV && dev[c.dev].used && dev[c.dev].type == 1) { c.kind = 2; c.level = dev[c.dev].level & 15; }
  int tf = txOffset(c);
  if (millis() - rfTxEnd > 100) rfTxFrom = millis();
  if (c.where & 1) { echoAdd(c, true); radioTx(c, tf); echoAdd(c, false); }
  if (!r || (c.bursts > 1 && smkQ && uxQueueMessagesWaiting(smkQ))) return;      // ett larm avbryter en parning
  rTx.on = 1; rTx.ack = 0; rTx.left = c.bursts; rTx.id = ++lnkId; rTx.t0 = rTx.next = millis(); rTx.tf = tf; rTx.c = c; rTx.c.bursts = 1;
  echoAdd(c, true);
}
// Nästa kommando i kö, larmreglernas först. Medan repeatern sänder väntar allt annat, högst ca 0,6 s.
static void processAlarmTx() {
  while (alTail != alHead && !rTx.on) { TxCmd c = alq[alTail]; alTail = (alTail + 1) % TXQ; sendCmd(c); }
}
static void processTx() {
  if (txTail == txHead || bootDownSince || rTx.on || alTail != alHead) return;
  TxCmd c = txq[txTail];
  txTail = (txTail + 1) % TXQ;
  if (c.bursts) sendCmd(c);
}

// =====================================================================
//  Mottagning, Nexa, Biltema, Nexus och Telldus-sensorer (avbrott på GDO2)
// =====================================================================
static void IRAM_ATTR rxIsr() {
  static uint32_t last = 0, val = 0, hi = 0, bval = 0;
  static uint8_t  count = 0, prevW = 0, bcount = 0;
  static bool     sync = false, highOk = false, bsync = false;
  static uint64_t nval = 0; static uint8_t ncount = 0;
  static uint64_t fval = 0; static uint32_t lo = 0;
  uint32_t now = micros();
  uint32_t dur = now - last;
  last = now;
  if (txBusy) { sync = false; bsync = false; ncount = 0; fCount = 0; return; }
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
    // Telldus: pulsens längd är biten. Den tolkas redan här, eftersom sista pulsen inte följs av något
    // mellanrum med känd längd. lo = mellanrummet före pulsen.
    bool f1 = dur > 250 && dur < 800, f0 = dur > 1150 && dur < 1800;
    if (!f1 && !f0) { fCount = 0; return; }
    if (lo < 700 || lo > 1300) fCount = 0;               // paketets första puls
    if (!fCount) fval = 0;
    fval = (fval << 1) | (f1 ? 1 : 0);
    if (fCount < 255) fCount = fCount + 1;
    if (fCount >= 48 && ((fval >> 36) & 0xFFF) == 0xFF4) {    // åtta ettor och typ 4
      fCount = 0;
      dbgFineFrames++;
      if (!fReady) { fRaw = fval & 0xFFFFFFFFFFULL; fReady = true; }
    }
    return;
  }
  lo = dur;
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
  // Nexus: kort puls, sedan avgör mellanrummet. Räkningen stannar på 37, så att ett för långt paket ratas.
  if (hi > 250 && hi < 800 && dur > 700 && dur < 5000) {
    if (dur < 1450)      { nval <<= 1; if (ncount <= NEXUS_BITS) ncount++; }
    else if (dur < 2700) { nval = (nval << 1) | 1; if (ncount <= NEXUS_BITS) ncount++; }
    else {
      if (dur > 3200 && ncount == NEXUS_BITS) { dbgNexusFrames++; if (!nReady) { nRaw = nval & 0xFFFFFFFFFULL; nReady = true; } }
      ncount = 0; nval = 0;
    }
  } else { ncount = 0; nval = 0; }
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
    d.on = on ? 1 : 0; queueTx(c, 0, 3, 0, 1, i);
    devDirty = true; devDirtyAt = millis();
    return;
  }
  if (level >= 0 && d.type == 1) { d.level = level & 15; d.on = 1; queueTx(d.code, d.unit, 2, d.level, 1, i); }
  else { d.on = on ? 1 : 0; queueTx(d.code, d.unit, d.on, 0, 1, i); }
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
// =====================================================================
//  Mejl vid brandlarm (SMTP med TLS)
// =====================================================================
// Ett larm läggs i mailP och sparas, så att det skickas även om WiFi är nere eller gatewayen startar om.
// Själva utskicket görs i en egen uppgift med låg prioritet, så att det aldrig fördröjer lyssningen,
// larmreglerna eller portalen. Uppgiften läser bara mailJob; resten sköts i handleMail().
static String b64(const char *s, size_t n, bool wrap = false) {
  static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  String o; o.reserve(n * 4 / 3 + 8);
  for (size_t i = 0; i < n; i += 3) {
    if (wrap && i && i % 57 == 0) o += "\r\n";
    uint32_t v = (uint32_t)(uint8_t)s[i] << 16 | (i + 1 < n ? (uint32_t)(uint8_t)s[i + 1] << 8 : 0) | (i + 2 < n ? (uint8_t)s[i + 2] : 0);
    o += T[v >> 18]; o += T[(v >> 12) & 63]; o += i + 1 < n ? T[(v >> 6) & 63] : '='; o += i + 2 < n ? T[v & 63] : '=';
  }
  return o;
}
// Skickar en rad (om den inte är tom) och läser svaret. Ger svarskoden, 0 om servern inte svarade.
static int smtpCmd(NetworkClientSecure &c, const String &line) {
  if (line.length()) { String l = line + "\r\n"; if (c.write((const uint8_t *)l.c_str(), l.length()) != l.length()) return 0; }
  char b[5] = ""; uint8_t n = 0; uint32_t t0 = millis();
  while (millis() - t0 < 15000) {
    int ch = c.available() ? c.read() : -1;
    if (ch < 0) { if (!c.connected()) return 0; delay(5); continue; }
    if (ch == '\n') { if (n >= 3 && b[3] != '-') { b[3] = 0; return atoi(b); } n = 0; b[3] = 0; continue; }   // "250-" = fler rader följer
    if (n < 4) b[n++] = (char)ch;
  }
  return 0;
}
// Ger 0 = skickat, 1 = tillfälligt fel, 2 = fel som kräver att inställningarna ändras.
static int mailSend(const MailCfg &m, const String &subj, const String &body, bool urgent, char *msg, size_t cap) {
  NetworkClientSecure c;
  c.useBuiltinCACertBundle();                            // servern måste ha ett giltigt certifikat
  c.setHandshakeTimeout(20);
  auto fail = [&](int r, const char *t, int code) { if (code) snprintf(msg, cap, "%.*s (svar %d).", (int)strlen(t) - 1, t, code); else strlcpy(msg, t, cap); c.stop(); return r; };
  if (!c.connect(m.host, m.port, 10000)) return fail(1, "Fick ingen säker kontakt med mejlservern.", 0);
  int r = smtpCmd(c, "");
  if (r != 220) return fail(1, "Mejlservern svarade inte som väntat.", r);
  if ((r = smtpCmd(c, "EHLO [127.0.0.1]")) != 250) return fail(1, "Mejlservern svarade inte som väntat.", r);
  char a[sizeof(m.user) + sizeof(m.pass) + 2]; size_t ul = strlen(m.user), pl = strlen(m.pass);
  a[0] = 0; memcpy(a + 1, m.user, ul); a[1 + ul] = 0; memcpy(a + 2 + ul, m.pass, pl);
  r = smtpCmd(c, "AUTH PLAIN " + b64(a, ul + pl + 2));
  if (r == 534 || r == 535) return fail(2, "Mejlkontot godkände inte adressen eller applösenordet.", r);
  if (r != 235) return fail(1, "Inloggningen på mejlkontot misslyckades.", r);
  if ((r = smtpCmd(c, String("MAIL FROM:<") + m.user + ">")) != 250) return fail(r >= 500 ? 2 : 1, "Avsändaren godkändes inte.", r);
  int ok = 0, bad = 0; String to = m.to, hdr;
  for (int p = 0; p <= (int)to.length();) {
    int e = to.indexOf(',', p); if (e < 0) e = to.length();
    String one = to.substring(p, e); p = e + 1;
    if (!one.length()) continue;
    r = smtpCmd(c, "RCPT TO:<" + one + ">");
    if (r == 250 || r == 251) ok++; else bad++;
    if (hdr.length()) hdr += ", ";
    hdr += "<" + one + ">";
  }
  if (!ok) return fail(r >= 500 ? 2 : 1, "Ingen mottagare godkändes.", r);
  if ((r = smtpCmd(c, "DATA")) != 354) return fail(1, "Mejlet togs inte emot.", r);
  char id[20]; snprintf(id, sizeof(id), "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
  String o = String("From: \"433 Gateway\" <") + m.user + ">\r\nTo: " + hdr + "\r\nSubject: =?UTF-8?B?" + b64(subj.c_str(), subj.length()) + "?=\r\n";
  o += String("Message-ID: <") + id + "@433-gateway.local>\r\n";
  if (timeValid()) { time_t n = time(nullptr); struct tm t; gmtime_r(&n, &t); char d[40]; strftime(d, sizeof(d), "%a, %d %b %Y %H:%M:%S +0000", &t); o += String("Date: ") + d + "\r\n"; }
  if (urgent) o += "X-Priority: 1\r\nImportance: high\r\n";
  o += "MIME-Version: 1.0\r\nContent-Type: text/plain; charset=UTF-8\r\nContent-Transfer-Encoding: base64\r\n\r\n" + b64(body.c_str(), body.length(), true) + "\r\n.";
  if ((r = smtpCmd(c, o)) != 250) return fail(r >= 500 ? 2 : 1, "Mejlet togs inte emot.", r);
  c.write((const uint8_t *)"QUIT\r\n", 6); c.stop();
  if (bad) snprintf(msg, cap, "Mejlet skickades, men %d mottagare godkändes inte.", bad); else strlcpy(msg, "Mejlet skickades.", cap);
  return 0;
}
static void mailTask(void *) {
  {
    String subj, body;
    if (mailJob.slot < 0) { subj = "Testmejl från 433 Gateway"; body = "Mejlfunktionen fungerar. När en brandvarnare larmar får du ett mejl med ämnet \"Brandlarm - \" och brandvarnarens namn.\r\n"; }
    else {
      char t[40] = "okänt klockslag";
      if (mailJob.p.at) { time_t n = mailJob.p.at; struct tm x; localtime_r(&n, &x); strftime(t, sizeof(t), "%Y-%m-%d kl. %H:%M:%S", &x); }
      subj = String("Brandlarm - ") + mailJob.p.name;
      body = String("Brandvarnaren ") + mailJob.p.name + " har larmat.\r\n\r\nTid: " + t + "\r\n\r\nRing 112 om det brinner.\r\n\r\n"
             "Gatewayen kan inte skilja ett tryck på testknappen från ett riktigt larm.\r\nKvittera i portalen: http://433-gateway.local\r\n";
    }
    mailJob.res = mailSend(mailJob.c, subj, body, mailJob.slot >= 0, mailJob.msg, sizeof(mailJob.msg));
  }
  mailState = 2;
  vTaskDelete(nullptr);
}
static void queueMail(int i, uint8_t cmd, uint32_t age) {
  if (!mailCfg.on) { mailSt[i] = 0; return; }
  MailPend &p = mailP[i];
  p.on = 1; p.cmd = cmd; p.at = timeValid() ? (uint32_t)time(nullptr) - age / 1000 : 0; strlcpy(p.name, smk[i].name, sizeof(p.name));
  mailGen[i]++; mailTries[i] = 0; mailNext[i] = millis(); mailSt[i] = 1; mailAt[i] = millis();
  saveMailP();
}
static void handleMail() {
  uint32_t now = millis();
  if (mailState == 2) {
    int s = mailJob.slot;
    strlcpy(mailMsg, mailJob.msg, sizeof(mailMsg)); mailOk = mailJob.res == 0; mailMsgAt = now | 1;
    if (s < 0) mailTest = false;
    else if (mailP[s].on && mailGen[s] == mailJob.gen) {  // annars har ett nytt larm kommit under tiden
      if (mailTries[s] < 255) mailTries[s]++;
      if (mailOk || mailTries[s] >= 100) { mailP[s].on = 0; saveMailP(); mailSt[s] = mailOk ? 2 : 4; }
      else {
        static const uint16_t W[] = { 5, 15, 30, 60, 60 };                   // sekunder till nästa försök
        mailNext[s] = now + 1000UL * (mailJob.res == 2 ? 900 : mailTries[s] <= 5 ? W[mailTries[s] - 1] : 300);
        mailSt[s] = 3;
      }
    }
    mailState = 0;
  }
  if (mailState || WiFi.status() != WL_CONNECTED) return;
  int s = -2;
  if (mailCfg.on) for (int i = 0; i < MAX_SMK && s < 0; i++) if (mailP[i].on && (int32_t)(now - mailNext[i]) >= 0) s = i;
  if (s < 0) { if (!mailTest) return; s = -1; }
  mailJob.slot = s; mailJob.c = mailCfg; mailJob.res = 1; mailJob.msg[0] = 0;
  if (s >= 0) { mailJob.p = mailP[s]; mailJob.gen = mailGen[s]; }
  mailState = 1;
  if (xTaskCreate(mailTask, "mail", 12288, nullptr, 1, nullptr) != pdPASS) { strlcpy(mailJob.msg, "Minnet räckte inte till för att skicka.", sizeof(mailJob.msg)); mailState = 2; }
}

// =====================================================================
//  MQTT vid brandlarm, till exempel till Homey Pro
// =====================================================================
// Varje larm blir ett meddelande med brandvarnarens namn som text. Gatewayen ansluter till brokern när det
// larmar, skickar med QoS 1, väntar på kvittensen och kopplar ner. Meddelandet sparas inte i brokern (retain),
// för då skulle ett gammalt larm komma igen varje gång Homey ansluter. Ett larm som inte har kommit fram
// ligger kvar i smkAl.mq, även över en omstart, och försöks igen i MQ_GIVEUP eller tills någon kvitterar.
// Utskicket görs i en egen uppgift, som mejlet. MQTT 3.1.1 utan kryptering, bara till en broker i hemnätet.
#define MQ_GIVEUP  1800000UL
static size_t mqStr(uint8_t *b, size_t n, const char *s) {
  size_t l = strlen(s);
  b[n++] = l >> 8; b[n++] = l & 255; memcpy(b + n, s, l);
  return n + l;
}
static bool mqWrite(NetworkClient &c, uint8_t type, const uint8_t *b, size_t n) {
  uint8_t o[320]; size_t k = 0, l = n;
  if (n + 5 > sizeof(o)) return false;
  o[k++] = type;
  do { uint8_t d = l & 127; l >>= 7; o[k++] = d | (l ? 128 : 0); } while (l);
  memcpy(o + k, b, n); k += n;
  return c.write(o, k) == k;                             // allt i ett paket
}
// Väntar på ett paket av rätt typ och ger dess två första byte. Annat hoppas över.
static bool mqRead(NetworkClient &c, uint8_t type, uint8_t *d) {
  uint32_t t0 = millis(), len = 0, got = 0; uint8_t st = 0, t = 0, sh = 0;
  while (millis() - t0 < 5000) {
    int ch = c.available() ? c.read() : -1;
    if (ch < 0) { if (!c.connected()) return false; delay(5); continue; }
    if (st == 0) { t = ch; len = got = 0; sh = 0; st = 1; continue; }
    if (st == 1) { len |= (uint32_t)(ch & 127) << sh; sh += 7; if (ch & 128) { if (sh > 21) return false; continue; } st = 2; }
    else { if (got < 2) d[got] = ch; got++; }
    if (got < len) continue;
    if ((t & 0xF0) == type && len >= 2) return true;
    st = 0;
  }
  return false;
}
// Ger 0 = framme, 1 = tillfälligt fel, 2 = fel som kräver att inställningarna ändras.
static int mqSend(const MqCfg &m, const char *text, char *msg, size_t cap) {
  NetworkClient c;
  auto fail = [&](int r, const char *t) { strlcpy(msg, t, cap); c.stop(); return r; };
  size_t hl = strlen(m.host); int ok;
  if (hl > 6 && !strcasecmp(m.host + hl - 6, ".local")) {                    // sådana namn finns inte i routerns DNS
    char h[64]; strlcpy(h, m.host, sizeof(h)); h[hl - 6] = 0;
    IPAddress ip = MDNS.queryHost(h, 2000);
    if (!(uint32_t)ip) return fail(1, "Hittade ingen enhet med det namnet på nätverket. Prova med IP-adressen.");
    ok = c.connect(ip, m.port, 5000);
  } else ok = c.connect(m.host, m.port, 5000);
  if (!ok) return fail(1, "Fick ingen kontakt med MQTT-brokern. Kontrollera adressen och porten, och att brokern är igång.");
  uint8_t b[300], d[2] = {0, 0}; size_t n = mqStr(b, 0, "MQTT");
  b[n++] = 4; b[n++] = 0x02 | (m.user[0] ? 0x80 : 0) | (m.user[0] && m.pass[0] ? 0x40 : 0);   // version 3.1.1, ny session
  b[n++] = 0; b[n++] = 30;
  uint8_t mac[6]; WiFi.macAddress(mac);
  char id[24]; snprintf(id, sizeof(id), "433gateway-%02x%02x%02x", mac[3], mac[4], mac[5]);
  n = mqStr(b, n, id);
  if (m.user[0]) { n = mqStr(b, n, m.user); if (m.pass[0]) n = mqStr(b, n, m.pass); }
  if (!mqWrite(c, 0x10, b, n) || !mqRead(c, 0x20, d)) return fail(1, "MQTT-brokern svarade inte som väntat.");
  if (d[1] == 4 || d[1] == 5) return fail(2, "MQTT-brokern godkände inte användarnamnet eller lösenordet.");
  if (d[1]) return fail(1, "MQTT-brokern tog inte emot anslutningen.");
  n = mqStr(b, 0, m.topic); b[n++] = 0; b[n++] = 1;                          // paket-id 1
  size_t tl = strlen(text); memcpy(b + n, text, tl); n += tl;
  if (!mqWrite(c, 0x32, b, n) || !mqRead(c, 0x40, d) || d[0] != 0 || d[1] != 1) return fail(1, "MQTT-brokern tog inte emot meddelandet. Kontrollera att användaren får skriva till ämnet.");
  mqWrite(c, 0xE0, b, 0); c.stop();
  strlcpy(msg, "MQTT-brokern har tagit emot meddelandet.", cap);
  return 0;
}
static void mqTask(void *) {
  mqJob.res = mqSend(mqJob.c, mqJob.text, mqJob.msg, sizeof(mqJob.msg));
  mqState = 2;
  vTaskDelete(nullptr);
}
static void queueMq(int i) {                             // anroparen sparar smkAl
  smkAl[i].mq = mqCfg.on; mqSt[i] = mqCfg.on ? 1 : 0;
  mqGen[i]++; mqTries[i] = 0; mqNext[i] = mqAt[i] = millis();
}
static void mqClear() {
  bool any = false;
  for (int i = 0; i < MAX_SMK; i++) { mqSt[i] = 0; if (smkAl[i].mq) { smkAl[i].mq = 0; any = true; } }
  if (any) saveSmkAl();
}
static void handleMq() {
  uint32_t now = millis();
  if (mqState == 2) {
    int s = mqJob.slot;
    strlcpy(mqMsg, mqJob.msg, sizeof(mqMsg)); mqOk = mqJob.res == 0;
    if (s < 0) mqTest = false;
    else if (smkAl[s].mq && mqGen[s] == mqJob.gen) {     // annars är larmet kvitterat, eller så har ett nytt kommit
      if (mqTries[s] < 255) mqTries[s]++;
      if (mqOk || now - mqAt[s] > MQ_GIVEUP) { smkAl[s].mq = 0; saveSmkAl(); mqSt[s] = mqOk ? 2 : 4; }
      else {
        static const uint8_t W[] = { 1, 2, 5, 10, 20 };                      // sekunder till nästa försök
        mqNext[s] = now + 1000UL * (mqJob.res == 2 ? 60 : mqTries[s] <= 5 ? W[mqTries[s] - 1] : 30);
        mqSt[s] = 3;
      }
    }
    mqState = 0;
  }
  if (mqState || WiFi.status() != WL_CONNECTED) return;
  int s = -1;
  if (mqCfg.on) for (int i = 0; i < MAX_SMK; i++)        // det larm som har väntat längst, så att ett nytt inte fastnar bakom ett som inte går fram
    if (smkAl[i].on && smkAl[i].mq && (int32_t)(now - mqNext[i]) >= 0 && (s < 0 || (int32_t)(mqNext[i] - mqNext[s]) < 0)) s = i;
  if (s < 0 && !mqTest) return;
  mqJob.slot = s; mqJob.c = mqCfg; mqJob.res = 1; mqJob.msg[0] = 0;
  strlcpy(mqJob.text, s < 0 ? "Test från 433 Gateway" : smk[s].name, sizeof(mqJob.text));
  if (s >= 0) mqJob.gen = mqGen[s];
  mqState = 1;
  if (xTaskCreate(mqTask, "mqtt", 6144, nullptr, 1, nullptr) != pdPASS) { strlcpy(mqJob.msg, "Minnet räckte inte till för att skicka.", sizeof(mqJob.msg)); mqState = 2; }
}

// ----- Brandvarnare -----
static bool smokeDecode(const uint8_t *b, uint32_t &code, uint8_t &cmd) {
  if (b[0] != 0x49 || (uint8_t)(b[1] + b[2] + b[3] + b[4] + b[5]) != b[6]) return false;
  code = (uint32_t)b[1] << 24 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 8 | b[4]; cmd = b[5];
  return code != 0;
}
static void smokeRules(int i) {
  alarmTx = true;
  for (int r = 0; r < MAX_RULE; r++) {
    Rule &x = rule[r];
    if (!x.used || !x.en || (x.inp != INP_SMK + i && x.inp != INP_SMK_ANY)) continue;
    int dk = isDark();
    if ((x.cond == 1 && dk == 0) || (x.cond == 2 && dk == 1)) continue;
    applyAct(x.dev, x.act, x.lvl);
    revertAt[r] = x.revert ? (millis() + (uint32_t)x.revert * 60000UL) | 1 : 0;
  }
  alarmTx = false;
}
// Uppmätt frekvens som den sparas: medianen av de senaste paketen, 0 om färre än tre har hörts.
static uint8_t smkFrq(const SmokeLog &l) {
  if (l.fn < 3) return 0;
  int8_t a[5]; memcpy(a, l.f, 5);
  for (int i = 1; i < l.fn; i++) for (int j = i; j > 0 && a[j] < a[j - 1]; j--) { int8_t t = a[j]; a[j] = a[j - 1]; a[j - 1] = t; }
  return (uint8_t)(128 + a[l.fn / 2]);
}
// age: ms sedan den hördes, om repeatern har behövt vänta på kontakt
static void onSmoke(uint32_t code, uint8_t cmd, int8_t off, uint32_t age = 0) {
  uint32_t now = millis() | 1;
  dbgSmkFrames++; rxSeqSen++; rxLedUntil = now + 120;
  int k = -1;
  for (int i = 0; i < SMK_LOG && k < 0; i++) if (smkLog[i].ok && smkLog[i].code == code) k = i;
  for (int i = 0; i < SMK_LOG && k < 0; i++) if (!smkLog[i].ok) k = i;
  if (k < 0) { k = 0; for (int i = 1; i < SMK_LOG; i++) if (now - smkLog[i].at > now - smkLog[k].at) k = i; }
  if (!smkLog[k].ok || smkLog[k].code != code) smkLog[k].fn = 0;
  memmove(smkLog[k].f + 1, smkLog[k].f, 4); smkLog[k].f[0] = off; if (smkLog[k].fn < 5) smkLog[k].fn++;
  smkLog[k].ok = 1; smkLog[k].code = code; smkLog[k].cmd = cmd; smkLog[k].at = (now - age) | 1;
  for (int i = 0; i < MAX_SMK; i++) {
    if (!smk[i].used || smk[i].code != code || cmd == SMK_PAIR) continue;
    bool fresh = !smkSeen[i] || now - smkSeen[i] > SMK_QUIET + age;
    if (!smkSeen[i] || now - smkSeen[i] > age) smkSeen[i] = (now - age) | 1;
    if (!fresh) continue;                                // samma larm, sändningen upprepas
    // ett mejl per larm, och en påminnelse om det larmar igen efter tio minuter utan att någon har kvitterat
    if (!smkAl[i].on || now - mailAt[i] > 600000) queueMail(i, cmd, age);
    if (!smkAl[i].on) {
      smkAl[i].on = 1; smkAl[i].cmd = cmd; smkAl[i].at = timeValid() ? (uint32_t)time(nullptr) - age / 1000 : 0;
      queueMq(i); saveSmkAl();
    } else if (mqCfg.on) { queueMq(i); saveSmkAl(); }     // larmar igen: ett nytt meddelande, som reglerna
    smokeRules(i);
  }
  uint8_t f = smkFrq(smkLog[k]);                         // sist, så att larmet inte väntar på flashminnet
  if (f) for (int i = 0; i < MAX_SMK; i++) if (smk[i].used && smk[i].code == code && !smk[i].frq) { smk[i].frq = f; saveSmk(); }
}
// En titt på 433,30 MHz: byt register, lyssna drygt två paket och gå tillbaka.
static void smokePeek() {
  RadioLock lk;
  uint32_t now = millis();
  gpio_intr_disable((gpio_num_t)PIN_GDO2);
  ccStrobe(CC_SIDLE); ccWait(CC_ST_IDLE);
  for (size_t i = 0; i < sizeof(CC_SMK) / 2; i++) ccWrite(CC_SMK[i][0], CC_SMK[i][1]);
  // Var tredje titt görs på den nominella frekvensen, så att en brandvarnare som avviker åt andra hållet
  // också hörs. Sändningen räcker till fem tittar.
  static uint8_t turn = 0;
  int off = ++turn % 3 ? smkOff : 0, est = 0;
  if (off) ccFreq(CC_F_SMK, off);
  uint32_t code = 0; uint8_t cmd = 0; bool hit = false; int peak = -138;
  if (ccGoto(CC_SRX)) {
    uint32_t t0 = micros();
    while (!hit && micros() - t0 < SMK_LISTEN) {
      uint8_t rs = ccStatus(0x34);                       // RSSI
      int dbm = (rs >= 128 ? (int)rs - 256 : (int)rs) / 2 - 74;
      if (dbm > peak && micros() - t0 > 500) peak = dbm; // först när mätningen har stabiliserats
      uint8_t n = ccStatus(0x3B);                        // RXBYTES
      if (n & 0x80) { ccGoto(CC_SRX); continue; }        // FIFO full
      if (n < SMK_LEN || ccStatus(0x3B) < SMK_LEN) { delayMicroseconds(60); continue; }
      est = (int8_t)ccStatus(0x32);                      // FREQEST, 1,587 kHz per steg
      uint8_t b[SMK_LEN];
      ccSelect(); SPI.transfer(0xFF); for (int i = 0; i < SMK_LEN; i++) b[i] = SPI.transfer(0); ccDeselect();
      hit = smokeDecode(b, code, cmd);
      if (!hit && b[0] == 0x49) dbgSmkBad++;
    }
  }
  ccStrobe(CC_SIDLE); ccWait(CC_ST_IDLE);
  ccOokRegs();
  ccGoto(CC_SRX);
  gpio_intr_enable((gpio_num_t)PIN_GDO2);
  if (peak >= dbgSmkPeak || now - dbgSmkPeakAt > 30000) { dbgSmkPeak = peak; dbgSmkPeakAt = now; }
  if (hit) { SmkHit h = {code, cmd, (int8_t)constrain((int)lroundf((off + est * 1.587f) / 2), -127, 127)}; xQueueSend(smkQ, &h, 0); }
}
static void smkTask(void *) {
  int late = 0;                                          // ms som förra titten fick vänta på ett Telldus-paket
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(SMK_EVERY - late));         // väntan tas igen, så att tittarna blir lika många
    for (int i = 0; i < 40 && capState == 2; i++) vTaskDelay(pdMS_TO_TICKS(20));   // råinspelning får högst 0,8 s
    // Ett Telldus-paket är 100 ms långt och upprepas inte: låt ett påbörjat bli klart, högst
    // FINE_WAIT. Brandvarnarens sändning på 1540 ms räcker ändå till minst fyra tittar, som utan väntan.
    for (late = 0; late < FINE_WAIT && fCount >= 6; late += 10) vTaskDelay(pdMS_TO_TICKS(10));
    smokePeek();
  }
}
// Tar hand om det smkTask har hört. Anropas i loop() och i allt som håller loop() upptagen en längre stund.
static void handleSmoke() {
  SmkHit h;
  while (smkQ && xQueueReceive(smkQ, &h, 0) == pdTRUE) { if (isRpt()) lnkSmoke(h.code, h.cmd, h.off); else onSmoke(h.code, h.cmd, h.off); }
  linkPoll();                                            // det som repeatern har hört, eller i repeatern: skicka det
  handleMq();                                            // startar bara utskicken, de går i bakgrunden
  handleMail();                                          // MQTT först, det går fortast
  processAlarmTx();
}
static void smokeInit() {
  if (!radioOk) return;
  radioMx = xSemaphoreCreateRecursiveMutex();
  smkQ = xQueueCreate(16, sizeof(SmkHit));
  if (radioMx && smkQ) xTaskCreate(smkTask, "smoke", 4096, nullptr, 3, nullptr);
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

// ----- Frekvensmätning (se FRQ_STEP) -----
static int radioRssi();
static uint8_t frqByte(int khz) { return (uint8_t)constrain(128 + (int)lroundf(khz / 2.0f), 1, 255); }
static bool portalAdds() { return addAt && millis() - addAt < 5000; }

// Mitten av ett svep. v = högsta signalstyrkan per mätpunkt i dBm. Flankerna räknas 8 dB under toppen, och
// avståndet mellan dem måste stämma med filtrets bredd. Annars var det störningar eller så tystnade sändaren.
static bool frqCentre(const int16_t *v, int &khz) {
  int top = 0, lo = 0;
  for (int i = 1; i < FRQ_N; i++) { if (v[i] > v[top]) top = i; if (v[i] < v[lo]) lo = i; }
  if (v[top] - v[lo] < 14) return false;                 // för svagt över bruset
  float lim = v[top] - 8.0f;
  int a = top, b = top;
  while (a > 0 && v[a - 1] >= lim) a--;
  while (b < FRQ_N - 1 && v[b + 1] >= lim) b++;
  if (a == 0 || b == FRQ_N - 1) return false;            // flanken ligger utanför svepet
  float x = a - (v[a] - lim) / (float)(v[a] - v[a - 1]);
  float y = b + (v[b] - lim) / (float)(v[b] - v[b + 1]);
  float w = (y - x) * FRQ_STEP;
  if (w < 85 || w > 190) return false;
  khz = (int)lroundf(((x + y) / 2 - FRQ_N / 2) * FRQ_STEP);
  return true;
}
// En mätpunkt. Radion släpps mellan punkterna, så att brandvarnarna hörs som vanligt under mätningen.
static int16_t frqPoint(int khz, int best, uint8_t proto) {
  // FSK-läge, eftersom medelvärdet för RSSI då går att göra kort nog för en puls på 260 us
  static const uint8_t R[][2] = { {0x00, 0x2E}, {0x10, 0xC7}, {0x12, 0x00}, {0x19, 0x00}, {0x1B, 0x03}, {0x1C, 0x00}, {0x1D, 0x80} };
  RadioLock lk;
  ccStrobe(CC_SIDLE); ccWait(CC_ST_IDLE);
  for (size_t i = 0; i < sizeof(R) / 2; i++) ccWrite(R[i][0], R[i][1]);
  ccFreq(CC_F_OOK, khz);
  if (!ccGoto(CC_SRX)) return -138;
  // Lyssna längre än sändarens längsta tystnad: 4 ms för Nexus, 2,3 ms för Biltema. Nexa är tyst 10,4 ms
  // mellan paketen, så där förlängs punkten bara när den ser svag ut.
  uint32_t t0 = micros(), us = proto == PROTO_BILT ? 4000 : 6000;
  int16_t pk = -138;
  for (;;) {
    uint32_t t = micros() - t0;
    if (t > us && (proto != PROTO_NEXA || t > 12500 || pk >= best - 8)) break;
    int v = radioRssi();
    if (t > 400 && v > pk) pk = v;
  }
  return pk;
}
static bool frqMeasure(uint8_t proto, int &khz) {
  bool was = txBusy, ok = false; txBusy = true;          // avkodarna vilar under mätningen
  int c[FRQ_SWEEPS], n = 0, best = -138;
  for (int s = 0; s < FRQ_SWEEPS && !ok; s++) {
    int16_t v[FRQ_N]; int m; bool stop = false;
    for (int i = 0; i < FRQ_N; i++) {
      int p = s & 1 ? FRQ_N - 1 - i : i;                 // vartannat svep baklänges
      v[p] = frqPoint((p - FRQ_N / 2) * FRQ_STEP, best, proto);
      if (v[p] > best) best = v[p];
      if (smkQ && uxQueueMessagesWaiting(smkQ)) { stop = true; break; }     // brandlarm går före
    }
    if (stop) break;
    if (!frqCentre(v, m)) continue;
    for (int i = 0; i < n && !ok; i++) if (abs(c[i] - m) <= FRQ_AGREE) { khz = (c[i] + m) / 2; ok = true; }
    c[n++] = m;
  }
  { RadioLock lk; ccStrobe(CC_SIDLE); ccWait(CC_ST_IDLE); ccOokRegs(); ccGoto(CC_SRX); }
  txBusy = was;
  return ok;
}
static uint32_t senKey(uint8_t code, uint8_t ch) { return (uint32_t)code << 8 | ch; }
static bool devKey(int i, uint32_t &key) {               // koden på den fjärrkontroll som enheten delar kod med
  if (dev[i].proto == PROTO_NEXA) { key = dev[i].code; return true; }
  uint16_t sys; uint8_t un;
  for (int k = 0; k < BILT_CODES; k++) if (cod[i].on[k] && biltDecode(cod[i].on[k], sys, un) >= 0) { key = sys; return true; }
  return false;
}
static FrqLog *frqFind(uint8_t proto, uint32_t key) {
  for (int i = 0; i < FRQ_LOG; i++) if (frqLog[i].ok && frqLog[i].proto == proto && frqLog[i].key == key) return &frqLog[i];
  return nullptr;
}
static uint8_t frqGet(uint8_t proto, uint32_t key) {      // uppmätt nu eller sparad hos något med samma kod
  FrqLog *l = frqFind(proto, key); uint32_t k;
  if (l && l->frq) return l->frq;
  for (int i = 0; i < MAX_INP; i++) if (inp[i].used && inp[i].frq && inp[i].proto == proto && inp[i].code == key) return inp[i].frq;
  for (int i = 0; i < MAX_DEV; i++) if (dev[i].used && dev[i].frq && dev[i].proto == proto && devKey(i, k) && k == key) return dev[i].frq;
  if (proto == PROTO_NEXUS) for (int i = 0; i < MAX_SEN; i++) if (sen[i].used && sen[i].frq && senKey(sen[i].code, sen[i].ch) == key) return sen[i].frq;
  return 0;
}
// Går igenom allt som är tillagt med den här koden. f = 0: säg bara om något saknar frekvens. Annars: spara f där.
static bool frqKnown(uint8_t proto, uint32_t key, uint8_t f) {
  bool d = false, n = false, s = false; uint32_t k;
  for (int i = 0; i < MAX_DEV; i++) if (dev[i].used && !dev[i].frq && dev[i].proto == proto && devKey(i, k) && k == key) { d = true; dev[i].frq = f; }
  for (int i = 0; i < MAX_INP; i++) if (inp[i].used && !inp[i].frq && inp[i].proto == proto && inp[i].code == key) { n = true; inp[i].frq = f; }
  if (proto == PROTO_NEXUS) for (int i = 0; i < MAX_SEN; i++) if (sen[i].used && !sen[i].frq && senKey(sen[i].code, sen[i].ch) == key) { s = true; sen[i].frq = f; }
  if (f) { if (d) saveDev(); if (n) saveInp(); if (s) saveSen(); }
  return d || n || s;
}
static FrqLog *frqEntry(uint8_t proto, uint32_t key) {    // sändarens rad i frqLog, annars en ny på den äldstas plats
  uint32_t now = millis();
  FrqLog *l = frqFind(proto, key);
  if (!l) {
    l = &frqLog[0];
    for (int i = 0; i < FRQ_LOG; i++) { if (!frqLog[i].ok) { l = &frqLog[i]; break; } if (now - frqLog[i].at > now - l->at) l = &frqLog[i]; }
    *l = {1, proto, 0, 0, key, now};
  }
  l->at = now;
  return l;
}
// Ska repeatern mäta den sändare som den just har hört? Huvudenheten mäter själv dem den hör.
static bool frqWant(uint8_t proto, uint32_t key) {
  bool adds = portalAdds(), known = frqKnown(proto, key, 0);
  if (!adds && !known) return false;
  FrqLog *l = frqEntry(proto, key);
  if (!l->frq) l->frq = frqGet(proto, key);
  if (l->frq) { if (known) frqKnown(proto, key, l->frq); return false; }
  if (!adds && l->tries >= FRQ_TRIES) return false;
  if (txTail != txHead || alTail != alHead || rTx.on) return false;       // vår egen sändning skulle mätas i stället
  if (l->tries < 255) l->tries++;
  return true;
}
// Anropas när ett paket har bekräftats och sändningen troligen pågår än. Sant om en mätning gjordes.
static bool frqHeard(uint8_t proto, uint32_t key) {
  if (!radioOk || txBusy || capState == 1 || capState == 2) return false;
  bool adds = portalAdds(), known = frqKnown(proto, key, 0);
  if (!adds && !known) return false;                     // grannars sändare mäts bara medan portalen lyssnar
  FrqLog *l = frqEntry(proto, key);
  if (!l->frq) l->frq = frqGet(proto, key);
  if (l->frq) { if (known) frqKnown(proto, key, l->frq); return false; }
  if (!adds && l->tries >= FRQ_TRIES) return false;
  if (txTail != txHead || alTail != alHead || rTx.on) return false;   // en regel har något att sända: lampan ska inte vänta
  int khz;
  if (frqMeasure(proto, khz)) { l->frq = frqByte(khz); frqKnown(proto, key, l->frq); }
  else if (l->tries < 255) l->tries++;
  return true;
}
// Ställer mottagaren efter det som är uppmätt. Anropas i loop().
static void setTune(int off, int bw) {
  if (off == ookOff && bw == ookBw) return;
  RadioLock lk;
  ookOff = off; ookBw = bw;
  ccStrobe(CC_SIDLE); ccWait(CC_ST_IDLE); ccOokRegs(); ccGoto(CC_SRX);
}
static void handleTune() {
  if (isRpt()) return;                                   // repeatern får sitt läge av huvudenheten
  static uint32_t last = 0;
  uint32_t now = millis();
  if (!radioOk || now - last < 200) return;
  last = now;
  int lo = 1000, hi = -1000; bool all = true;
  auto add = [&](uint8_t f) { int k = f ? frqKhz(f) : 0; if (!f) all = false; if (k < lo) lo = k; if (k > hi) hi = k; };
  for (int i = 0; i < MAX_INP; i++) if (inp[i].used) add(inp[i].frq);
  for (int i = 0; i < MAX_SEN; i++) if (sen[i].used) add(sen[i].frq);
  for (int i = 0; i < MAX_DEV; i++) if (dev[i].used && dev[i].frq) add(dev[i].frq);   // utan frq är det oftast gatewayens egen kod
  int off = 0, bw = 325;
  if (lo <= hi && !portalAdds()) {
    off = constrain((lo + hi) / 2, -120, 120);
    int need = 2 * (max(hi - off, off - lo) + FRQ_MARGIN);
    if (all) bw = need <= 203 ? 203 : need <= 232 ? 232 : need <= 270 ? 270 : 325;
  }
  setTune(off, bw);
  lo = 1000; hi = -1000;
  for (int i = 0; i < MAX_SMK; i++) if (smk[i].used) add(smk[i].frq);
  smkOff = lo > hi || (smkAddAt && now - smkAddAt < 5000) ? 0 : constrain((lo + hi) / 2, -50, 50);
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
// Tolkar ett Nexus-paket. Ger false om den fasta fyran ettor saknas eller värdena är orimliga.
static bool nexusDecode(uint64_t raw, Reading &m) {
  if (((raw >> 8) & 15) != 15) return false;
  int t = (int)((raw >> 12) & 0xFFF); if (t & 0x800) t -= 0x1000;
  uint8_t h = raw & 0xFF;
  if (t < -400 || t > 700 || h > 100) return false;
  m.ok = 1; m.code = (raw >> 28) & 0xFF; m.batt = (raw >> 27) & 1; m.ch = (raw >> 24) & 3;
  m.temp = t; m.hum = h; m.rssi = 0; m.at = 0;
  return true;
}
// Tolkar ett Telldus-paket: 40 bitar från och med typen.
static bool fineDecode(uint64_t raw, Reading &m) {
  uint8_t crc = 0;
  for (int i = 4; i >= 0; i--) {                         // med kontrollsumman inräknad blir resultatet 0
    crc ^= (uint8_t)(raw >> (8 * i));
    for (int k = 0; k < 8; k++) crc = crc & 0x80 ? (crc << 1) ^ 0x31 : crc << 1;
  }
  if (crc || ((raw >> 36) & 15) != 4) return false;
  int t = (int)((raw >> 16) & 0x7FF); if ((raw >> 27) & 1) t = -t;
  uint8_t h = (raw >> 8) & 0xFF;
  if (h == 255) h = 0;                                   // proben saknar fuktmätning
  if (t < -400 || t > 700 || h > 100) return false;
  m.ok = 1; m.code = (raw >> 28) & 0xFF; m.batt = 1; m.ch = SEN_FINE;
  m.temp = t; m.hum = h; m.rssi = 0; m.at = 0;
  return true;
}
// ----- Sensorregler -----
static void srEnd(SenRule &x) {                          // villkoret gäller inte längre
  x.active = 0;
  if (x.back) applyAct(x.dev, x.act == 0 ? 1 : 0, 0);
}
// Kör sensorns regler på en ny mätning. En regel slår till en gång när gränsen passeras och är sedan
// aktiv tills värdet har gått tillbaka. Avståndet mellan gränserna hindrar att enheten slår av och på.
static void senRules(int s, const Reading &m) {
  bool dirty = false;
  for (int r = 0; r < MAX_SRULE; r++) {
    SenRule &x = srule[r];
    if (!x.used || !x.en || x.sen != s || (x.what && !m.hum)) continue;      // fukt 0 = sensorn saknar fuktmätning
    int sg = x.dir ? -1 : 1, v = sg * (x.what ? m.hum * 10 : m.temp), lim = sg * x.lim;
    int end = x.back ? sg * x.blim : lim - (x.what ? 20 : 5);                // utan återgång: 2 % eller 0,5 grader
    if (!x.active && v > lim) { x.active = 1; dirty = true; applyAct(x.dev, x.act, x.lvl); }
    else if (x.active && v < end) { srEnd(x); dirty = true; }
  }
  if (dirty) saveSRule();
}
// Tystnar sensorn (batteri slut, nytt ID) ska en fläkt eller ett element inte stå på i onödan.
static void handleSenRules() {
  static uint32_t last = 0;
  uint32_t now = millis();
  if (now - last < 10000) return;
  last = now;
  bool dirty = false;
  for (int r = 0; r < MAX_SRULE; r++) {
    SenRule &x = srule[r];
    if (!x.used || !x.en || !x.active || !x.back || x.sen >= MAX_SEN) continue;
    if (now - (senVal[x.sen].ok ? senVal[x.sen].at : 0) > SR_SILENT) { srEnd(x); dirty = true; }
  }
  if (dirty) saveSRule();
}
static void onReading(Reading &m, int rs, uint32_t age = 0) {     // rs: signalstyrka i dBm
  m.rssi = constrain(rs, -128, 0); m.at = millis() - age;
  rxSeqSen++; rxLedUntil = millis() + 120;
  if (isRpt()) {
    uint8_t d[7] = {m.code, m.ch, m.batt, m.hum, (uint8_t)m.rssi, (uint8_t)m.temp, (uint8_t)(m.temp >> 8)};
    lnkQueue(EV_SEN, d, 7, m.at);
    return;
  }
  int k = -1;                                            // samma sensor, annars tom plats, annars den äldsta
  for (int i = 0; i < SEN_LOG && k < 0; i++) if (senLog[i].ok && senLog[i].code == m.code && senLog[i].ch == m.ch) k = i;
  for (int i = 0; i < SEN_LOG && k < 0; i++) if (!senLog[i].ok) k = i;
  if (k < 0) { k = 0; for (int i = 1; i < SEN_LOG; i++) if (m.at - senLog[i].at > m.at - senLog[k].at) k = i; }
  senLog[k] = m;
  for (int i = 0; i < MAX_SEN; i++) if (sen[i].used && sen[i].code == m.code && sen[i].ch == m.ch) { senVal[i] = m; senRules(i, m); }
}
// ----- Tryck som hörs av två enheter -----
static bool rfKey(uint8_t proto, uint32_t raw, uint32_t &key, uint8_t &unit, bool &grp) {
  if (proto == PROTO_NEXA) { key = raw >> 6; unit = raw & 15; grp = (raw >> 5) & 1; return true; }
  uint16_t sys; if (biltDecode(raw, sys, unit) < 0) return false;
  key = sys; grp = unit == BILT_ALL;
  return true;
}
// Hör två paket till samma knapp? På och Av är samma knapp.
static bool rfSame(uint8_t proto, uint32_t a, uint32_t b) {
  uint32_t ka, kb; uint8_t ua, ub; bool ga, gb;
  if (!rfKey(proto, a, ka, ua, ga) || !rfKey(proto, b, kb, ub, gb)) return a == b;
  return ka == kb && (ua == ub || ga || gb);
}
static void relayCancel(uint8_t proto, uint32_t raw) {
  if (!rpt.on) return;
  for (Press &p : press) if (p.ok && p.rel && p.proto == proto && rfSame(proto, p.raw, raw)) p.rel = 0;
  for (uint8_t i = txTail; i != txHead; i = (i + 1) % TXQ)
    if (txq[i].rel && (txq[i].kind == 3 ? PROTO_BILT : PROTO_NEXA) == proto && rfSame(proto, txq[i].code, raw)) txq[i].bursts = 0;
}
// Ska trycket sändas ut från den andra enheten? Bara tillagda koder, och aldrig till en dimmer.
static bool relayable(uint8_t proto, uint32_t raw) {
  uint32_t key; uint8_t un; bool grp, hit = false;
  if (isRpt() || rpt.norelay || !linkUp() || !rfKey(proto, raw, key, un, grp)) return false;
  for (int i = 0; i < MAX_DEV; i++) {
    if (!dev[i].used || dev[i].proto != proto) continue;
    bool m = proto == PROTO_NEXA && dev[i].code == key && (grp || dev[i].unit == un);
    for (int k = 0; k < BILT_CODES && proto == PROTO_BILT; k++)
      if ((cod[i].on[k] && rfSame(proto, cod[i].on[k], raw)) || (cod[i].off[k] && rfSame(proto, cod[i].off[k], raw))) m = true;
    if (m && dev[i].type == 1) return false;
    hit |= m;
  }
  for (int i = 0; i < MAX_INP; i++) if (inp[i].used && inp[i].proto == proto && inp[i].code == key && (grp || inp[i].unit == un)) hit = true;
  return hit;
}
static Press *pressFind(uint8_t proto, uint32_t raw) {
  for (Press &p : press) if (p.ok && p.proto == proto && p.raw == raw) return &p;
  return nullptr;
}
// Ett paket har hörts av src: 0 den egna radion, 1 repeatern. start = ett nytt tryck enligt den som hörde det.
// age = ms sedan dess. Varje tryck körs en gång: hör den andra enheten samma tryck, eller hörde den det nyss
// utan att src har räknat det, är det samma. Annars har knappen tryckts en gång till.
static void rfHeard(uint8_t proto, uint32_t raw, uint8_t src, bool start, uint32_t age) {
  uint32_t now = millis(); uint8_t me = 1 << src, ot = 1 << !src;
  Press *p = pressFind(proto, raw);
  auto ago = [&](uint8_t k) { return now - p->last[k]; };
  if (p && !start && (!(p->seen & me) || ago(src) > 1000 + age)) start = true;       // det förra trycket räknades aldrig
  if (!p) start = true;
  bool fire = false;
  if (start) {
    bool same = p && (p->seen & ot) && ((src == 0 && p->open) || ago(!src) < 500 + age || (!(p->seen & me) && ago(!src) < 1000 + age));
    // Knappen hölls inne medan enheterna själva sände, till exempel för regeln som trycket startade.
    if (p && (p->seen & me) && (int32_t)(rfTxFrom - p->last[src]) < 400 && (int32_t)(now - age - rfTxEnd) < 350) same = true;
    if (!same) {
      relayCancel(proto, raw);                           // ett äldre tryck på samma knapp gäller inte längre
      if (!p) { p = &press[0]; for (Press &x : press) if (!x.ok || (p->ok && now - max(x.last[0], x.last[1]) > now - max(p->last[0], p->last[1]))) p = &x; }
      *p = {1, proto, 0, 0, relayable(proto, raw), raw, {now, now}, now};
      fire = true;
    }
    p->seen |= me;
  }
  p->last[src] = now - age;
  if (src) { p->open = 1; p->openAt = now; }
  if (fire) { if (proto == PROTO_BILT) onBilt(raw); else onRf(raw); }
}
// Knappen är släppt: sänd trycket från den enhet som inte hörde det. Hörde båda det sänder båda, eftersom
// mottagarna ofta hör sämre än gatewayen.
static void handleRelay() {
  if (isRpt()) return;                                   // repeatern sänder bara på begäran
  uint32_t now = millis();
  for (Press &p : press) {
    if (!p.ok) continue;
    if (p.open && now - p.openAt > 10000) p.open = 0;    // slutet kom aldrig fram
    if (!p.rel || p.open || rTx.on || now - rfTxEnd < RELAY_WAIT) continue;
    if (((p.seen & 1) && now - p.last[0] < RELAY_WAIT) || ((p.seen & 2) && now - p.last[1] < RELAY_WAIT)) continue;
    p.rel = 0;
    uint8_t nx = (txHead + 1) % TXQ;
    if (nx == txTail) continue;
    txq[txHead] = {p.raw, 0, (uint8_t)(p.proto == PROTO_BILT ? 3 : 4), 0, 1, 0xFF, (uint8_t)((p.seen & 2 ? 1 : 0) | (p.seen & 1 ? 2 : 0)), 1};
    txHead = nx;
  }
}
static void lnkPress(uint8_t proto, uint32_t raw, bool start);
static bool lnkMeasure(uint8_t proto, uint32_t key);
// Ett bekräftat paket från den egna radion. Sant om sändarens frekvens mättes, för då har tiden gått.
static bool rfLocal(uint8_t proto, uint32_t raw, bool start) {
  uint32_t key; uint8_t un; bool grp, ok = rfKey(proto, raw, key, un, grp);
  if (isRpt()) { lnkPress(proto, raw, start); return ok && lnkMeasure(proto, key); }
  if (rpt.on && echoHit(proto, raw, 0)) return false;    // repeaterns sändning
  rfHeard(proto, raw, 0, start, 0);
  if (!ok || !frqHeard(proto, key)) return false;
  Press *p = pressFind(proto, raw); if (p) p->last[0] = millis();
  return true;
}
static void onNexus(uint64_t raw) {
  Reading m;
  if (!nexusDecode(raw, m)) return;
  int rs = -128;                                         // sändningen pågår än: högsta värdet är pulserna
  for (int i = 0; i < 12; i++) { int v = radioRssi(); if (v > rs) rs = v; delayMicroseconds(250); }
  onReading(m, rs);
}
static void handleFine() {
  static uint64_t last = 0; static uint32_t lastAt = 0; static int rs = -128;
  if (!fReady) {                                         // signalstyrkan måste mätas medan paketet kommer in
    uint8_t n = fCount;
    if (n < 6) rs = -128;
    else if (n >= 12) { int v = radioRssi(); if (v > rs) rs = v; }
    return;
  }
  uint64_t c = fRaw; fReady = false;
  int r = rs; rs = -128;
  uint32_t now = millis();
  Reading m;
  if (!fineDecode(c, m)) return;
  if (c == last && now - lastAt < 800) { lastAt = now; return; }     // upprepning i samma sändning
  last = c; lastAt = now;
  onReading(m, r);
}
static void handleNexus() {
  static uint64_t last = 0, evt = 0; static uint32_t lastAt = 0, evtAt = 0;
  if (!nReady) return;
  uint64_t c = nRaw; nReady = false;
  uint32_t now = millis();
  if (c == last && now - lastAt < 400) {                 // kräver två likadana paket i rad
    if (c == evt && now - evtAt < 800) evtAt = now;      // samma sändning
    else { evt = c; evtAt = now; onNexus(c); }
    Reading m;
    if (nexusDecode(c, m) && (isRpt() ? lnkMeasure(PROTO_NEXUS, senKey(m.code, m.ch)) : frqHeard(PROTO_NEXUS, senKey(m.code, m.ch)))) evtAt = millis();
  }
  last = c; lastAt = now;
}
static void handleRx() {
  static uint32_t lastRaw = 0, lastRawAt = 0, lastEvt = 0, lastEvtAt = 0;
  static uint32_t bLast = 0, bLastAt = 0, bEvt = 0, bEvtAt = 0;
  uint32_t now = millis();
  if (bReady) {
    uint32_t c = bRaw; bReady = false;
    if (c && c == bLast && now - bLastAt < 400) {        // kräver två likadana paket i rad
      bool nw = !(c == bEvt && now - bEvtAt < 800);      // annars samma knapptryckning
      bEvt = c; bEvtAt = now;
      if (rfLocal(PROTO_BILT, c, nw)) bEvtAt = millis();
    }
    bLast = c; bLastAt = now;
  }
  if (!rxReady) return;
  uint32_t raw = rxRaw; rxReady = false;
  if (raw == lastRaw && now - lastRawAt < 400) {         // kräver två likadana paket i rad
    bool nw = !(raw == lastEvt && now - lastEvtAt < 800);           // annars samma knapptryckning
    lastEvt = raw; lastEvtAt = now;
    if (rfLocal(PROTO_NEXA, raw, nw)) lastEvtAt = millis();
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
static int schLastMin = -1;                              // minuten som scheman senast kördes för
static void handleSchedules() {
  struct tm t; if (!localNow(t)) return;
  int m = t.tm_hour * 60 + t.tm_min;
  if (m == schLastMin) return;
  schLastMin = m;
  updateSun(t);
  int wd = (t.tm_wday + 6) % 7;                          // måndag = 0
  for (int i = 0; i < MAX_SCH; i++) {
    Sched &s = sch[i];
    if (!s.used || !s.en || !((s.days >> wd) & 1)) continue;
    int at;
    if (s.mode == 0) at = s.h * 60 + s.m;
    else { int b = s.mode == 1 ? sunRise : sunSet; if (b < 0) continue; at = ((b + s.off) % 1440 + 1440) % 1440; }   // över midnatt: nästa dygn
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

// =====================================================================
//  Länken mellan huvudenheten och repeatern (se LNK_PORT)
// =====================================================================
// Paket: 'R' '4', version, typ, fyra byte löpnummer, innehåll, sexton byte signatur.
// HELLO och WELCOME signeras med nyckeln från koden, allt annat med anslutningens egen nyckel. Händelser och
// kommandon har ett id och skickas om tills de kvitteras; samma id utförs bara en gång.
enum { LK_HELLO = 1, LK_WELCOME, LK_PING, LK_PONG, LK_EV, LK_ACK, LK_TX, LK_TXACK };
#define LNK_HEAD 8
#define LNK_BODY 48

static void hmac(const uint8_t *key, const uint8_t *d, size_t n, uint8_t *out) {          // HMAC-SHA256, 32 byte nyckel
  uint8_t p[64]; Sha256 c;
  for (int i = 0; i < 64; i++) p[i] = (i < 32 ? key[i] : 0) ^ 0x36;
  shaInit(c); shaUpdate(c, p, 64); shaUpdate(c, d, n); shaFinal(c, out);
  for (int i = 0; i < 64; i++) p[i] ^= 0x36 ^ 0x5C;
  shaInit(c); shaUpdate(c, p, 64); shaUpdate(c, out, 32); shaFinal(c, out);
}
static void put32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = v >> (8 * i); }
static uint32_t get32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

// Koden: tolv tecken ur ett alfabet på 32, utan I, O, 0 och 1. 60 slumpade bitar och samma 2000 varv som lösenorden.
static const char CODE_ABC[] = "23456789ABCDEFGHJKLMNPQRSTUVWXYZ";
static bool codeKey(const String &in, uint8_t *key) {
  String c;
  for (size_t i = 0; i < in.length(); i++) {
    char x = toupper((unsigned char)in[i]);
    if (x == ' ' || x == '-') continue;
    if (!x || !strchr(CODE_ABC, x)) return false;
    c += x;
  }
  if (c.length() != CODE_LEN) return false;
  static const uint8_t salt[16] = {'4', '3', '3', '-', 'r', 'e', 'p', 'e', 'a', 't', 'e', 'r', '-', 'v', '1', 0};
  pwHash(salt, c, key);
  return true;
}
static void sessKey(uint8_t *out) {
  uint8_t d[16]; memcpy(d, lnkRn, 8); memcpy(d + 8, lnkMn, 8);
  hmac(rpt.key, d, 16, out);
}
static void lnkSend(uint8_t type, const uint8_t *body, uint8_t len, IPAddress ip) {
  uint8_t b[LNK_HEAD + LNK_BODY + LNK_MAC], m[32];
  if (len > LNK_BODY || WiFi.status() != WL_CONNECTED) return;
  b[0] = 'R'; b[1] = '4'; b[2] = LNK_VER; b[3] = type; put32(b + 4, ++lnkTxN);
  if (len) memcpy(b + LNK_HEAD, body, len);
  hmac(type <= LK_WELCOME ? rpt.key : lnkS, b, LNK_HEAD + len, m);
  memcpy(b + LNK_HEAD + len, m, LNK_MAC);
  if (udp.beginPacket(ip, LNK_PORT)) { udp.write(b, LNK_HEAD + len + LNK_MAC); udp.endPacket(); }
}
static void lnkReset() {                                 // glöm anslutningen, till exempel när koden byts
  lnkSess = lnkPend = false; rTx.on = 0; lnkFw[0] = 0;
}

// ----- Repeaterns sida: händelser -----
static void lnkQueue(uint8_t type, const uint8_t *d, uint8_t len, uint32_t at) {
  if (!rpt.on || (type != EV_SMK && !linkUp())) return;  // utan kontakt sparas bara brandvarnare
  int k = -1;
  for (int i = 0; i < LNK_EVQ && k < 0; i++) if (!lnkEv[i].ok) k = i;
  if (k < 0)                                             // fullt: den äldsta som inte är en brandvarnare får ge plats
    for (int i = 0; i < LNK_EVQ; i++) if (lnkEv[i].type != EV_SMK && (k < 0 || millis() - lnkEv[i].at > millis() - lnkEv[k].at)) k = i;
  if (k < 0) return;
  LnkEv &e = lnkEv[k];
  e.ok = 1; e.type = type; e.len = len; e.tries = 0; e.id = ++lnkId; e.at = at; e.next = millis();
  memcpy(e.d, d, len);
}
static void lnkSmoke(uint32_t code, uint8_t cmd, int8_t off) {
  dbgSmkFrames++; rxSeqSen++; rxLedUntil = millis() + 120;
  uint8_t d[6]; put32(d, code); d[4] = cmd; d[5] = (uint8_t)off;
  for (LnkEv &e : lnkEv) if (e.ok && e.type == EV_SMK && !memcmp(e.d, d, 5)) return;       // väntar redan på svar
  lnkQueue(EV_SMK, d, 6, millis());
}
static void lnkPress(uint8_t proto, uint32_t raw, bool start) {
  Press *p = pressFind(proto, raw); uint32_t now = millis();
  if (start) { if (proto == PROTO_BILT) { bLog[bSeq % BLOG] = raw; bSeq++; } else rxSeq++; rxLedUntil = now + 120; }
  if (!p) { p = &press[0]; for (Press &x : press) if (!x.ok || (p->ok && now - x.last[0] > now - p->last[0])) p = &x; *p = {1, proto, 1, 0, 0, raw, {now, now}, now}; }
  p->last[0] = now;
  if (p->open && !start) return;
  p->open = 1;
  uint8_t d[6] = {proto, start}; put32(d + 2, raw);
  lnkQueue(EV_START, d, 6, now);
}
// Mäter sändaren om huvudenheten har bett om det i sitt svar på det första paketet.
static bool lnkMeasure(uint8_t proto, uint32_t key) {
  if (!wantAt || wantProto != proto || wantKey != key) return false;
  if (millis() - wantAt > 5000) { wantAt = 0; return false; }
  if (!radioOk || txBusy || capState == 1 || capState == 2) return false;
  int khz;
  if (frqMeasure(proto, khz)) {
    uint8_t d[6] = {proto, frqByte(khz)}; put32(d + 2, key);
    lnkQueue(EV_FRQ, d, 6, millis()); wantAt = 0;
  }
  for (Press &p : press) if (p.ok && p.open && p.proto == proto) p.last[0] = millis();
  return true;
}
static uint32_t evKeep(uint8_t type) {                   // ms innan en händelse är för gammal för att vara till nytta
  return type == EV_SMK ? LNK_SMK_KEEP : type == EV_START ? 1500 : type == EV_SEN ? 30000 : 5000;
}
static bool evSend(LnkEv &e, uint32_t now) {
  if (!e.ok || (int32_t)(now - e.next) < 0) return false;
  if (e.type == EV_END) for (LnkEv &x : lnkEv) if (x.ok && x.type == EV_START && !memcmp(x.d + 2, e.d + 2, 4)) return false;   // början först
  uint8_t b[LNK_BODY]; put32(b, e.id); b[4] = e.type; put32(b + 5, now - e.at); memcpy(b + 9, e.d, e.len);
  lnkSend(LK_EV, b, 9 + e.len, lnkIp);
  e.next = now + min(1000, 40 << min((int)e.tries, 5)); if (e.tries < 255) e.tries++;
  return true;
}
static void rptPoll(uint32_t now) {
  static uint32_t helloAt = 0, pingAt = 0;
  for (Press &p : press) if (p.ok && p.open && now - p.last[0] > RF_QUIET && now - rfTxEnd > RF_QUIET) {
    p.open = 0;
    uint8_t d[6] = {p.proto, 0}; put32(d + 2, p.raw);
    lnkQueue(EV_END, d, 6, p.last[0]);
  }
  for (LnkEv &e : lnkEv) if (e.ok && now - e.at > evKeep(e.type)) e.ok = 0;
  if (!linkUp()) {
    if (now - helloAt < LNK_PING) return;
    helloAt = now;
    if (lnkSess) { lnkSess = false; lnkPend = false; }
    if (!lnkPend) { esp_fill_random(lnkRn, 8); lnkPend = true; }
    lnkSend(LK_HELLO, lnkRn, 8, WiFi.broadcastIP());
    if ((uint32_t)lnkIp) lnkSend(LK_HELLO, lnkRn, 8, lnkIp);           // nät som stoppar utrop: prova den senaste adressen
    return;
  }
  for (LnkEv &e : lnkEv) if (e.type == EV_SMK) evSend(e, now);
  for (LnkEv &e : lnkEv) if (e.type != EV_SMK) evSend(e, now);
  if (now - pingAt >= LNK_PING) {
    pingAt = now;
    uint8_t b[10] = {(uint8_t)(int8_t)constrain((int)WiFi.RSSI(), -128, 0), radioOk}; strncpy((char *)b + 2, FW_VERSION, 8);
    lnkSend(LK_PING, b, 10, lnkIp);
  }
}

// ----- Huvudenhetens sida -----
static void sendPong() {
  uint8_t b[14] = {(uint8_t)ookOff, (uint8_t)(ookOff >> 8), (uint8_t)ookBw, (uint8_t)(ookBw >> 8), (uint8_t)smkOff, (uint8_t)(smkOff >> 8)};
  strncpy((char *)b + 6, FW_VERSION, 8);
  lnkSend(LK_PONG, b, 14, lnkIp);
}
// En händelse från repeatern. Ger 1 om den ska mäta sändarens frekvens.
static uint8_t lnkEvent(uint8_t type, const uint8_t *d, uint8_t len, uint32_t age) {
  uint32_t key; uint8_t un; bool grp;
  if (type == EV_SMK && len == 6) { onSmoke(get32(d), d[4], (int8_t)d[5], age); return 0; }
  if (type == EV_SEN && len == 7) {
    Reading m; memset(&m, 0, sizeof(m));
    m.ok = 1; m.code = d[0]; m.ch = d[1]; m.batt = d[2]; m.hum = d[3]; m.temp = (int16_t)(d[5] | d[6] << 8);
    onReading(m, (int8_t)d[4], age);
    return m.ch != SEN_FINE && frqWant(PROTO_NEXUS, senKey(m.code, m.ch));
  }
  if (len != 6) return 0;
  uint32_t raw = get32(d + 2);
  if (type == EV_FRQ) { if (d[1]) { frqEntry(d[0], raw)->frq = d[1]; frqKnown(d[0], raw, d[1]); } return 0; }
  if (d[0] > PROTO_BILT) return 0;
  if (type == EV_END) { Press *p = pressFind(d[0], raw); if (p && p->open) { p->open = 0; p->last[1] = millis() - age; } return 0; }
  if (type != EV_START || echoHit(d[0], raw, age)) return 0;           // vår egen sändning
  rfHeard(d[0], raw, 1, d[1], age);
  Press *p = pressFind(d[0], raw);
  if (p && (p->seen & 1) && millis() - p->last[0] < 500) return 0;     // hörs här också, och mäts här
  return rfKey(d[0], raw, key, un, grp) && frqWant(d[0], key);
}
static void mainPoll(uint32_t now) {
  static int o = 0, w = 0, k = 0;
  if (linkUp() && (o != ookOff || w != ookBw || k != smkOff)) { o = ookOff; w = ookBw; k = smkOff; sendPong(); }   // nytt läge gäller direkt
  if (!rTx.on) return;
  bool al = alTail != alHead;                            // ett larm väntar inte ut en parning eller en tyst repeater
  if (!linkUp() || now - rTx.t0 > (rTx.ack ? 2500 : al ? 800 : 1500)) {
    if (linkUp() && !rTx.ack) lnkRxAt = now - LNK_LOST;  // svarar inte: räkna den som borta tills den hörs igen
    rTx.on = 0; echoAdd(rTx.c, false); rfTxEnd = now; return;
  }
  if (rTx.ack == 2) {                                    // sänt. Vid parning följer fler omgångar
    if (rTx.left <= 1 || al) { rTx.on = 0; return; }
    if ((int32_t)(now - rTx.next) < 0) return;
    rTx.left--; rTx.ack = 0; rTx.id = ++lnkId; rTx.t0 = rTx.next = now; echoAdd(rTx.c, true);
  }
  if ((int32_t)(now - rTx.next) < 0) return;
  rTx.next = now + (rTx.ack ? 700 : 60);
  uint8_t b[14]; put32(b, rTx.id); b[4] = rTx.c.kind; b[5] = rTx.c.unit; b[6] = rTx.c.level; put32(b + 7, rTx.c.code);
  b[11] = (uint8_t)rTx.tf; b[12] = (uint8_t)(rTx.tf >> 8); b[13] = rTx.c.rel;
  lnkSend(LK_TX, b, 14, lnkIp);
}

static void lnkRecv(const uint8_t *b, int n, IPAddress ip) {
  if (n < LNK_HEAD + LNK_MAC || b[0] != 'R' || b[1] != '4' || b[2] != LNK_VER) return;
  uint8_t type = b[3], len = n - LNK_HEAD - LNK_MAC, m[32]; const uint8_t *d = b + LNK_HEAD; uint32_t now = millis();
  auto signedBy = [&](const uint8_t *key) { hmac(key, b, n - LNK_MAC, m); return eqConst(m, b + n - LNK_MAC, LNK_MAC); };
  // vilken enhet som får skicka vad, så att ett eget paket inte kan studsas tillbaka
  bool fromRpt = type == LK_HELLO || type == LK_PING || type == LK_EV || type == LK_TXACK;
  if (fromRpt == isRpt()) return;
  if (type <= LK_WELCOME) {
    if (!signedBy(rpt.key)) return;
    if (type == LK_HELLO && len == 8) {                  // den gamla anslutningen gäller tills den nya har använts
      if (!lnkPend || memcmp(lnkRn, d, 8)) { memcpy(lnkRn, d, 8); esp_fill_random(lnkMn, 8); sessKey(lnkP); lnkPend = true; }
      uint8_t w[16]; memcpy(w, lnkRn, 8); memcpy(w + 8, lnkMn, 8);
      lnkSend(LK_WELCOME, w, 16, ip);
    } else if (type == LK_WELCOME && len == 16 && lnkPend && !memcmp(lnkRn, d, 8)) {
      memcpy(lnkMn, d + 8, 8); sessKey(lnkS);
      lnkPend = false; lnkSess = true; lnkRxN = 0; lnkRxAt = now; lnkIp = ip;
      lnkSend(LK_PING, nullptr, 0, ip);                  // först nu vet huvudenheten att nyckeln används
    }
    return;
  }
  uint32_t no = get32(b + 4);
  if (lnkSess && signedBy(lnkS)) { if (no <= lnkRxN) return; }
  else if (!isRpt() && lnkPend && signedBy(lnkP)) { memcpy(lnkS, lnkP, 32); lnkPend = false; lnkSess = true; rTx.on = 0; }
  else return;
  lnkRxN = no; lnkRxAt = now; lnkIp = ip;
  if (type == LK_PING) {
    if (len == 10) { lnkRssi = (int8_t)d[0]; lnkRadio = d[1]; memcpy(lnkFw, d + 2, 8); lnkFw[8] = 0; }
    sendPong();
  } else if (type == LK_PONG && len == 14) {
    memcpy(lnkFw, d + 6, 8); lnkFw[8] = 0;
    int bw = d[2] | d[3] << 8;
    if (radioOk) setTune(constrain((int)(int16_t)(d[0] | d[1] << 8), -120, 120), bw == 203 || bw == 232 || bw == 270 ? bw : 325);
    smkOff = constrain((int)(int16_t)(d[4] | d[5] << 8), -50, 50);
  } else if (type == LK_EV && len >= 9 && len <= 17) {
    static uint32_t ids[16]; static uint8_t res[16], at = 0;
    uint32_t id = get32(d); int k = -1;
    for (int i = 0; i < 16; i++) if (ids[i] == id) k = i;
    if (k < 0) { k = at; at = (at + 1) % 16; ids[k] = id; lnkHeard++; res[k] = lnkEvent(d[4], d + 9, len - 9, min(get32(d + 5), (uint32_t)LNK_SMK_KEEP)); }
    uint8_t a[5]; put32(a, id); a[4] = res[k];
    lnkSend(LK_ACK, a, 5, ip);
  } else if (type == LK_ACK && len == 5) {
    for (LnkEv &e : lnkEv) {
      if (!e.ok || e.id != get32(d)) continue;
      e.ok = 0;
      if (!d[4]) continue;
      uint8_t un; bool grp;
      wantProto = e.type == EV_SEN ? PROTO_NEXUS : e.d[0];
      if (e.type == EV_SEN) wantKey = senKey(e.d[0], e.d[1]); else if (!rfKey(e.d[0], get32(e.d + 2), wantKey, un, grp)) continue;
      wantAt = now | 1;
    }
  } else if (type == LK_TX && len == 14) {
    static uint32_t done = 0, doneAt = 0;
    uint8_t a[7]; memcpy(a, d, 4); a[5] = a[6] = 0;
    if (get32(d) != done) {
      a[4] = 1; lnkSend(LK_TXACK, a, 7, ip);             // uppfattat, så att huvudenheten inte skickar om
      done = get32(d);
      TxCmd c = {get32(d + 7), (uint8_t)(d[5] & 15), (uint8_t)min((int)d[4], 4), (uint8_t)(d[6] & 15), 1, 0xFF, 1, d[13]};
      radioTx(c, constrain((int)(int16_t)(d[11] | d[12] << 8), -254, 254));
      doneAt = millis();
    }
    uint32_t ago = min(millis() - doneAt, (uint32_t)5000);       // svaret kan ha kommit bort och skickas då igen
    a[4] = 2; a[5] = ago; a[6] = ago >> 8; lnkSend(LK_TXACK, a, 7, ip);
  } else if (type == LK_TXACK && len == 7 && rTx.on && get32(d) == rTx.id && d[4] > rTx.ack) {
    rTx.ack = d[4] > 1 ? 2 : 1; rTx.next = now + (rTx.ack == 2 ? 250 : 700);
    if (rTx.ack == 2) { rfTxEnd = now - (d[5] | d[6] << 8); echoAdd(rTx.c, false, now - rfTxEnd); }
  }
}
// Anropas i loop() och i allt som håller loop() upptagen en längre stund, via handleSmoke().
static void linkPoll() {
  if (!lnkOpen || !rpt.on) return;
  int n;
  for (int k = 0; k < 12 && (n = udp.parsePacket()) > 0; k++) {
    uint8_t b[LNK_HEAD + LNK_BODY + LNK_MAC];
    IPAddress ip = udp.remoteIP();
    if (n <= (int)sizeof(b) && udp.read(b, sizeof(b)) == n) lnkRecv(b, n, ip);
    udp.clear();                                         // resten av ett för långt paket
  }
  if (isRpt()) rptPoll(millis()); else mainPoll(millis());
}
static void linkInit() {                                 // när WiFi är anslutet och en kod finns
  if (!rpt.on || apMode) return;
  if (!lnkId) lnkId = esp_random();
  WiFi.setSleep(false);                                  // annars kan ett paket dröja 0,1-0,3 s i routern
  if (!lnkOpen) lnkOpen = udp.begin(LNK_PORT);
}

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
static void frqJson(String &o, uint8_t f, int base) { o += ",\"f\":"; o += f ? base + frqKhz(f) : 0; }   // kHz, 0 = inte uppmätt
static void readingJson(String &o, const Reading &m) {
  o += ",\"t\":"; o += (int)m.temp; o += ",\"h\":"; o += m.hum; o += ",\"b\":"; o += m.batt;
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
  o += ",\"role\":"; o += rpt.role;
  if (adm) {                                             // länken till den andra enheten
    o += ",\"rpt\":{\"on\":"; o += rpt.on; o += ",\"up\":"; o += linkUp() ? 1 : 0; o += ",\"relay\":"; o += rpt.norelay ? 0 : 1;
    o += ",\"age\":"; o += lnkRxAt ? (int)((millis() - lnkRxAt) / 1000) : -1;
    o += ",\"ip\":\""; if ((uint32_t)lnkIp) o += lnkIp.toString();
    o += "\",\"fw\":"; jStr(o, lnkFw); o += ",\"rssi\":"; o += (int)lnkRssi; o += ",\"radio\":"; o += lnkRadio;
    int w = 0; for (LnkEv &e : lnkEv) if (e.ok && e.type == EV_SMK) w++;
    o += ",\"heard\":"; o += lnkHeard; o += ",\"smk\":"; o += w; o += '}';
  }
  o += ",\"lat\":"; o += String(cfg.lat, 4); o += ",\"lon\":"; o += String(cfg.lon, 4);
  o += ",\"mail\":"; o += mailCfg.on; o += ",\"mailTo\":"; jStr(o, mailCfg.to);
  if (adm) { o += ",\"mq\":"; o += mqCfg.on; o += ",\"mqHost\":"; jStr(o, mqCfg.host); o += ",\"mqTopic\":"; jStr(o, mqCfg.topic); }
  o += ",\"tz\":"; jStr(o, cfg.tz);
  o += ",\"rxSeq\":"; o += rxSeq + rxSeqSen; o += ",\"txSeq\":"; o += txSeq;
  o += ",\"sen\":["; bool first = true;
  for (int i = 0; i < MAX_SEN; i++) {                    // alla inloggade får se mätvärdena
    if (!sen[i].used) continue;
    if (!first) o += ',';
    first = false;
    o += "{\"id\":"; o += i; o += ",\"name\":"; jStr(o, sen[i].name);
    if (adm) { o += ",\"code\":"; o += sen[i].code; o += ",\"ch\":"; o += sen[i].ch; frqJson(o, sen[i].frq, FRQ_OOK); }
    o += ",\"age\":"; o += senVal[i].ok ? (int)((millis() - senVal[i].at) / 1000) : -1;
    readingJson(o, senVal[i]); o += '}';
  }
  o += "],\"smk\":["; first = true;
  for (int i = 0; i < MAX_SMK; i++) {                    // larm visas för alla inloggade
    if (!smk[i].used) continue;
    if (!first) o += ',';
    first = false;
    o += "{\"id\":"; o += i; o += ",\"name\":"; jStr(o, smk[i].name);
    if (adm) { char h[12]; snprintf(h, sizeof(h), "%08lX", (unsigned long)smk[i].code); o += ",\"code\":\""; o += h; o += "\""; frqJson(o, smk[i].frq, FRQ_SMK); }
    o += ",\"age\":"; o += smkSeen[i] ? (int)((millis() - smkSeen[i]) / 1000) : -1;
    o += ",\"al\":"; o += smkAl[i].on; o += ",\"cmd\":"; o += smkAl[i].cmd; o += ",\"at\":"; o += smkAl[i].at; o += ",\"ml\":"; o += mailSt[i]; o += ",\"mq\":"; o += mqSt[i]; o += '}';
  }
  o += "],\"dev\":["; first = true;
  for (int i = 0; i < MAX_DEV; i++) {
    if (!dev[i].used || !mayUse(u, i)) continue;
    if (!first) o += ',';
    first = false;
    o += "{\"id\":"; o += i; o += ",\"name\":"; jStr(o, dev[i].name);
    o += ",\"type\":"; o += dev[i].type; o += ",\"proto\":"; o += dev[i].proto;
    if (adm && dev[i].proto == PROTO_BILT) { o += ",\"con\":\""; codesStr(o, cod[i].on); o += "\",\"coff\":\""; codesStr(o, cod[i].off); o += "\""; }
    if (adm) { frqJson(o, dev[i].frq, FRQ_OOK); o += ",\"tf\":"; o += FRQ_OOK + frqTx(dev[i].proto, dev[i].frq); }   // tf: sändfrekvens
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
    o += ",\"last\":"; o += inpLast[i] ? (int)((millis() - inpLast[i]) / 1000) : -1; frqJson(o, inp[i].frq, FRQ_OOK); o += '}';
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
  o += "],\"srule\":["; first = true;
  for (int i = 0; adm && i < MAX_SRULE; i++) {
    const SenRule &x = srule[i];
    if (!x.used) continue;
    if (!first) o += ',';
    first = false;
    o += "{\"id\":"; o += i; o += ",\"en\":"; o += x.en; o += ",\"sen\":"; o += x.sen;
    o += ",\"what\":"; o += x.what; o += ",\"dir\":"; o += x.dir; o += ",\"lim\":"; o += (int)x.lim;
    o += ",\"dev\":"; o += x.dev; o += ",\"act\":"; o += x.act; o += ",\"lvl\":"; o += x.lvl;
    o += ",\"back\":"; o += x.back; o += ",\"blim\":"; o += (int)x.blim; o += ",\"active\":"; o += x.active; o += '}';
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
  uint32_t k0 = 0, k1 = 0; uint8_t p0 = d.proto; bool h0 = d.used && devKey(id, k0);
  d.used = 1; setName(d.name, sizeof(d.name), server.arg("name"));
  d.proto = bilt ? PROTO_BILT : PROTO_NEXA;
  d.type = (!bilt && argInt("type", 0)) ? 1 : 0; d.code = code; d.unit = bilt ? 0 : constrain(argInt("unit", 0), 0, 15); d.fav = argInt("fav", 0) ? 1 : 0;
  cod[id] = nc; codIdx[id] = 0;
  bool h1 = devKey(id, k1);                              // kopierad från en fjärrkontroll: ta med dess frekvens
  if (!h1 || !h0 || k0 != k1 || p0 != d.proto) { d.frq = 0; if (h1) d.frq = frqGet(d.proto, k1); }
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
  for (int i = 0; i < MAX_SRULE; i++) if (srule[i].used && srule[i].dev == id) srule[i].used = 0;
  saveDev(); saveSch(); saveRule(); saveSRule(); saveUsr();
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
  if (id < 0) { for (int i = 0; i < MAX_INP; i++) if (!inp[i].used) { id = i; break; } if (id < 0) { sendErr("Det går inte att lägga till fler sändare."); return; } inpLast[id] = 0; inp[id].frq = 0; }
  else if (id >= MAX_INP || !inp[id].used) { sendErr("Sändaren finns inte."); return; }
  for (int i = 0; i < MAX_INP; i++)                      // På och Av på samma knapp är en och samma sändare
    if (i != id && inp[i].used && inp[i].proto == (bilt ? PROTO_BILT : PROTO_NEXA) && inp[i].code == code && inp[i].unit == unit) {
      sendErr("Knappen finns redan som sändare. På och Av hör till samma sändare: välj Slår på eller Slår av i regeln."); return;
    }
  Input &x = inp[id];
  uint8_t f = frqGet(bilt ? PROTO_BILT : PROTO_NEXA, code);
  if (f || x.code != code || x.proto != (bilt ? PROTO_BILT : PROTO_NEXA)) x.frq = f;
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
// Sensorer som hörts de senaste fem minuterna, även de som inte är tillagda
static void hSenHeard() {
  if (need(true) < 0) return;
  uint32_t now = millis();
  addAt = now | 1;
  String o = "{\"heard\":["; bool first = true;
  for (int i = 0; i < SEN_LOG; i++) {
    if (!senLog[i].ok || now - senLog[i].at > 300000) continue;
    if (!first) o += ',';
    first = false;
    o += "{\"code\":"; o += senLog[i].code; o += ",\"ch\":"; o += senLog[i].ch; o += ",\"rssi\":"; o += (int)senLog[i].rssi;
    o += ",\"age\":"; o += (int)((now - senLog[i].at) / 1000); readingJson(o, senLog[i]); frqJson(o, frqGet(PROTO_NEXUS, senKey(senLog[i].code, senLog[i].ch)), FRQ_OOK); o += '}';
  }
  o += "]}";
  sendJson(200, o);
}
// Ny sensor, nytt namn eller Byt ID. Vid Byt ID behålls platsen och namnet.
static void hSenSave() {
  if (need(true) < 0) return;
  int id = argInt("id", -1), code = argInt("code", -1), ch = argInt("ch", -1);
  if (server.arg("name").length() == 0) { sendErr("Ange ett namn."); return; }
  if (code < 0 || code > 255 || ch < 0 || (ch > 3 && ch != SEN_FINE)) { sendErr("Välj en sensor i listan."); return; }
  for (int i = 0; i < MAX_SEN; i++)
    if (i != id && sen[i].used && sen[i].code == code && sen[i].ch == ch) { sendErr("Sensorn är redan tillagd."); return; }
  if (id < 0) { for (int i = 0; i < MAX_SEN; i++) if (!sen[i].used) { id = i; break; } if (id < 0) { sendErr("Det går inte att lägga till fler sensorer."); return; } memset(&sen[id], 0, sizeof(Sensor)); }
  else if (id >= MAX_SEN || !sen[id].used) { sendErr("Sensorn finns inte."); return; }
  Sensor &x = sen[id];
  if (!x.used || x.code != code || x.ch != ch) {         // nytt ID: börja med det som redan har hörts
    memset(&senVal[id], 0, sizeof(Reading));
    for (int i = 0; i < SEN_LOG; i++) if (senLog[i].ok && senLog[i].code == code && senLog[i].ch == ch) senVal[id] = senLog[i];
  }
  uint8_t f = frqGet(PROTO_NEXUS, senKey(code, ch));
  if (f) x.frq = f;                                      // annars gäller den gamla: Byt ID är oftast samma sensor med nytt batteri
  if (ch == SEN_FINE) x.frq = 0;                         // mäts inte
  x.used = 1; x.code = code; x.ch = ch; setName(x.name, sizeof(x.name), server.arg("name"));
  saveSen(); sendOk();
}
static void hSenDel() {
  if (need(true) < 0) return;
  int id = argInt("id", -1);
  if (id < 0 || id >= MAX_SEN) { sendErr("Sensorn finns inte."); return; }
  sen[id].used = 0; memset(&senVal[id], 0, sizeof(Reading));
  for (int i = 0; i < MAX_SRULE; i++) if (srule[i].used && srule[i].sen == id) srule[i].used = 0;
  saveSen(); saveSRule(); sendOk();
}
static void hSRuleSave() {
  if (need(true) < 0) return;
  int id = argInt("id", -1), s = argInt("sen", -1), d = argInt("dev", -1);
  if (s < 0 || s >= MAX_SEN || !sen[s].used) { sendErr("Välj en sensor."); return; }
  if (d < 0 || d >= MAX_DEV || !dev[d].used) { sendErr("Välj en enhet."); return; }
  SenRule n; memset(&n, 0, sizeof(n));
  n.used = 1; n.en = argInt("en", 1) ? 1 : 0; n.sen = s; n.dev = d;
  n.what = argInt("what", 0) ? 1 : 0; n.dir = argInt("dir", 0) ? 1 : 0; n.back = argInt("back", 0) ? 1 : 0;
  n.act = constrain(argInt("act", 1), 0, 2); n.lvl = constrain(argInt("lvl", 15), 0, 15);
  int lo = n.what ? 0 : -400, hi = n.what ? 1000 : 700, lim = argInt("lim", 9999), blim = argInt("blim", 9999);
  if (lim < lo || lim > hi || (n.back && (blim < lo || blim > hi))) { sendErr(n.what ? "Luftfuktigheten ska vara 0 till 100 %." : "Temperaturen ska vara -40 till 70 grader."); return; }
  if (n.back && (n.dir ? blim - lim : lim - blim) < (n.what ? 10 : 5)) {
    sendErr(n.dir ? "Gränsen för återgång måste vara högre än den första gränsen." : "Gränsen för återgång måste vara lägre än den första gränsen."); return;
  }
  n.lim = lim; n.blim = n.back ? blim : lim;
  if (id < 0) { for (int i = 0; i < MAX_SRULE; i++) if (!srule[i].used) { id = i; break; } if (id < 0) { sendErr("Det går inte att lägga till fler sensorregler."); return; } }
  else if (id >= MAX_SRULE || !srule[id].used) { sendErr("Regeln finns inte."); return; }
  else {                                                 // ändrad gräns: en pågående regel fortsätter vara aktiv
    const SenRule &o = srule[id];
    if (o.sen == n.sen && o.what == n.what && o.dir == n.dir && o.dev == n.dev && o.act == n.act) n.active = o.active;
  }
  srule[id] = n;
  saveSRule(); sendOk();
}
static void hSRuleDel() {
  if (need(true) < 0) return;
  int id = argInt("id", -1);
  if (id >= 0 && id < MAX_SRULE) { srule[id].used = 0; saveSRule(); }
  sendOk();
}
// ----- Brandvarnare -----
static void hSmkHeard() {
  if (need(true) < 0) return;
  uint32_t now = millis();
  smkAddAt = now | 1;
  String o = "{\"heard\":["; bool first = true;
  for (int i = 0; i < SMK_LOG; i++) {
    if (!smkLog[i].ok || now - smkLog[i].at > 600000) continue;
    if (!first) o += ',';
    first = false;
    char h[12]; snprintf(h, sizeof(h), "%08lX", (unsigned long)smkLog[i].code);
    o += "{\"code\":\""; o += h; o += "\",\"cmd\":"; o += smkLog[i].cmd; o += ",\"age\":"; o += (int)((now - smkLog[i].at) / 1000); frqJson(o, smkFrq(smkLog[i]), FRQ_SMK); o += '}';
  }
  o += "]}";
  sendJson(200, o);
}
static void hSmkSave() {
  if (need(true) < 0) return;
  int id = argInt("id", -1);
  uint32_t code = strtoul(server.arg("code").c_str(), nullptr, 16);
  if (server.arg("name").length() == 0) { sendErr("Ange ett namn."); return; }
  if (!code) { sendErr("Tryck på brandvarnarens testknapp och välj den i listan."); return; }
  for (int i = 0; i < MAX_SMK; i++) if (i != id && smk[i].used && smk[i].code == code) { sendErr("Brandvarnaren är redan tillagd."); return; }
  if (id < 0) { for (int i = 0; i < MAX_SMK; i++) if (!smk[i].used) { id = i; break; } if (id < 0) { sendErr("Det går inte att lägga till fler brandvarnare."); return; } memset(&smk[id], 0, sizeof(Smoke)); }
  else if (id >= MAX_SMK || !smk[id].used) { sendErr("Brandvarnaren finns inte."); return; }
  Smoke &x = smk[id];
  if (!x.used || x.code != code) {                       // testet som användes för att lägga till ska inte larma
    smkSeen[id] = 0; memset(&smkAl[id], 0, sizeof(SmokeAl)); saveSmkAl();
    x.frq = 0;
    for (int i = 0; i < SMK_LOG; i++) if (smkLog[i].ok && smkLog[i].code == code) { smkSeen[id] = smkLog[i].at; x.frq = smkFrq(smkLog[i]); }
  }
  x.used = 1; x.code = code; setName(x.name, sizeof(x.name), server.arg("name"));
  saveSmk(); sendOk();
}
static void hSmkDel() {
  if (need(true) < 0) return;
  int id = argInt("id", -1);
  if (id < 0 || id >= MAX_SMK) { sendErr("Brandvarnaren finns inte."); return; }
  if (mailP[id].on) { mailP[id].on = 0; saveMailP(); }
  mailSt[id] = mqSt[id] = 0;
  smk[id].used = 0; smkSeen[id] = 0; memset(&smkAl[id], 0, sizeof(SmokeAl));
  bool any = false; for (int i = 0; i < MAX_SMK; i++) if (smk[i].used) any = true;
  for (int i = 0; i < MAX_RULE; i++) if (rule[i].used && (rule[i].inp == INP_SMK + id || (!any && rule[i].inp == INP_SMK_ANY))) { rule[i].used = 0; revertAt[i] = 0; }
  saveSmk(); saveSmkAl(); saveRule(); sendOk();
}
static void hSmkAck() {                                  // alla inloggade får kvittera
  if (need(false) < 0) return;
  int id = argInt("id", -1);
  if (id < 0 || id >= MAX_SMK || !smk[id].used) { sendErr("Brandvarnaren finns inte."); return; }
  if (smkAl[id].on) { memset(&smkAl[id], 0, sizeof(SmokeAl)); saveSmkAl(); }
  sendOk();
}
// ----- Mejl vid brandlarm. Applösenordet lämnas aldrig ut, bara om det finns ett. -----
static void hMailGet() {
  if (need(true) < 0) return;
  String o = "{\"on\":"; o += mailCfg.on; o += ",\"has\":"; o += mailCfg.pass[0] ? 1 : 0;
  o += ",\"user\":"; jStr(o, mailCfg.user); o += ",\"to\":"; jStr(o, mailCfg.to);
  o += ",\"host\":"; jStr(o, mailCfg.host); o += ",\"port\":"; o += mailCfg.port;
  o += ",\"busy\":"; o += (mailTest || mailState) ? 1 : 0; o += ",\"ok\":"; o += mailOk ? 1 : 0;
  o += ",\"msg\":"; jStr(o, mailMsg); o += ",\"age\":"; o += mailMsgAt ? (int)((millis() - mailMsgAt) / 1000) : -1; o += '}';
  sendJson(200, o);
}
static bool mailAddrOk(const String &a) {
  int at = a.indexOf('@');
  if (at < 1 || at != a.lastIndexOf('@') || at >= (int)a.length() - 3 || a.indexOf('.', at) < 0) return false;
  for (size_t i = 0; i < a.length(); i++) { uint8_t c = a[i]; if (c <= ' ' || c > 126 || strchr("<>,;:\"\\()[]", c)) return false; }
  return true;
}
static void hMailSave() {
  if (need(true) < 0) return;
  MailCfg m = mailCfg;
  String u = server.arg("user"), h = server.arg("host"), pw = server.arg("pass"), in = server.arg("to"), to;
  u.trim(); h.trim(); if (!h.length()) h = "smtp.gmail.com";
  int port = argInt("port", 465);
  if (!mailAddrOk(u) || u.length() >= sizeof(m.user)) { sendErr("Ange en giltig mejladress att skicka från."); return; }
  if (h.length() >= sizeof(m.host) || port < 1 || port > 65535) { sendErr("Ogiltig mejlserver."); return; }
  for (size_t i = 0; i < h.length(); i++) if (!isalnum((uint8_t)h[i]) && h[i] != '.' && h[i] != '-') { sendErr("Ogiltig mejlserver."); return; }
  if (h.endsWith("gmail.com")) pw.replace(" ", "");      // Google visar applösenordet i fyra grupper
  if (pw.length() >= sizeof(m.pass)) { sendErr("Lösenordet är för långt."); return; }
  if (h == "smtp.gmail.com" && pw.length() && pw.length() != 16) { sendErr("Ett applösenord från Google har 16 bokstäver. Ditt vanliga lösenord fungerar inte."); return; }
  // ett sparat lösenord får inte följa med till ett annat konto eller en annan server
  if (!pw.length() && (!m.pass[0] || u != m.user || h != m.host || port != m.port)) { sendErr("Ange applösenordet."); return; }
  in.replace(";", ","); in.replace("\n", ","); in.replace(" ", ","); in.replace("\r", "");
  for (int p = 0; p <= (int)in.length();) {
    int e = in.indexOf(',', p); if (e < 0) e = in.length();
    String one = in.substring(p, e); p = e + 1;
    if (!one.length()) continue;
    if (!mailAddrOk(one)) { sendErr("En av mottagarnas adresser är ogiltig."); return; }
    if (to.length()) to += ',';
    to += one;
  }
  if (!to.length()) to = u;
  if (to.length() >= sizeof(m.to)) { sendErr("För många mottagare."); return; }
  strlcpy(m.user, u.c_str(), sizeof(m.user)); strlcpy(m.host, h.c_str(), sizeof(m.host)); strlcpy(m.to, to.c_str(), sizeof(m.to));
  if (pw.length()) strlcpy(m.pass, pw.c_str(), sizeof(m.pass));
  m.port = port; m.on = argInt("on", 1) ? 1 : 0;
  mailCfg = m;
  if (!m.on) { memset(mailP, 0, sizeof(mailP)); memset(mailSt, 0, sizeof(mailSt)); saveMailP(); }
  for (int i = 0; i < MAX_SMK; i++) mailNext[i] = millis();                   // prova väntande mejl direkt med de nya uppgifterna
  saveMail(); sendOk();
}
static void hMailDel() {
  if (need(true) < 0) return;
  memset(&mailCfg, 0, sizeof(mailCfg)); memset(mailP, 0, sizeof(mailP)); memset(mailSt, 0, sizeof(mailSt)); mailMsgAt = 0; mailMsg[0] = 0; mailTest = false;
  saveMail(); saveMailP(); sendOk();
}
static void hMailTest() {
  if (need(true) < 0) return;
  if (!mailCfg.pass[0]) { sendErr("Ställ in ett mejlkonto först."); return; }
  if (WiFi.status() != WL_CONNECTED) { sendErr("Gatewayen är inte ansluten till WiFi."); return; }
  mailTest = true; sendOk();
}
// ----- MQTT vid brandlarm. Lösenordet lämnas aldrig ut, bara om det finns ett. -----
static void hMqGet() {
  if (need(true) < 0) return;
  String o = "{\"on\":"; o += mqCfg.on; o += ",\"has\":"; o += mqCfg.pass[0] ? 1 : 0;
  o += ",\"host\":"; jStr(o, mqCfg.host); o += ",\"port\":"; o += mqCfg.port;
  o += ",\"user\":"; jStr(o, mqCfg.user); o += ",\"topic\":"; jStr(o, mqCfg.topic);
  o += ",\"busy\":"; o += (mqTest || mqState) ? 1 : 0; o += ",\"ok\":"; o += mqOk ? 1 : 0;
  o += ",\"msg\":"; jStr(o, mqMsg); o += '}';
  sendJson(200, o);
}
static void hMqSave() {
  if (need(true) < 0) return;
  MqCfg m = mqCfg;
  String h = server.arg("host"), u = server.arg("user"), pw = server.arg("pass"), t = server.arg("topic");
  h.trim(); u.trim(); t.trim(); if (!t.length()) t = "433-gateway/brandlarm";
  int port = argInt("port", 1883);
  bool okH = h.length() && h.length() < sizeof(m.host) && port >= 1 && port <= 65535;
  for (size_t i = 0; i < h.length(); i++) if (!isalnum((uint8_t)h[i]) && h[i] != '.' && h[i] != '-') okH = false;
  if (!okH) { sendErr("Ange brokerns IP-adress, till exempel 192.168.1.20, utan mqtt:// och port."); return; }
  if (h == "localhost" || h.startsWith("127.")) { sendErr("Den adressen betyder gatewayen själv. Ange Homeys IP-adress i nätverket."); return; }
  if (u.length() >= sizeof(m.user) || pw.length() >= sizeof(m.pass)) { sendErr("Användarnamnet eller lösenordet är för långt."); return; }
  bool okT = t.length() < sizeof(m.topic) && t[0] != '$';
  for (size_t i = 0; i < t.length(); i++) if ((uint8_t)t[i] < ' ' || t[i] == '+' || t[i] == '#') okT = false;
  if (!okT) { sendErr("Ämnet får inte innehålla + eller #, börja med $ eller vara för långt."); return; }
  if (!u.length()) {
    if (pw.length()) { sendErr("Ange användarnamnet som hör till lösenordet."); return; }
    m.pass[0] = 0;
  } else if (pw.length()) strlcpy(m.pass, pw.c_str(), sizeof(m.pass));
  // ett sparat lösenord får inte följa med till en annan broker eller användare
  else if (m.pass[0] && (u != m.user || h != m.host || port != m.port)) { sendErr("Ange lösenordet igen."); return; }
  strlcpy(m.host, h.c_str(), sizeof(m.host)); strlcpy(m.user, u.c_str(), sizeof(m.user)); strlcpy(m.topic, t.c_str(), sizeof(m.topic));
  m.port = port; m.on = argInt("on", 1) ? 1 : 0;
  mqCfg = m; saveMq();
  if (!m.on) mqClear();
  for (int i = 0; i < MAX_SMK; i++) mqNext[i] = millis();                     // prova väntande larm direkt med de nya uppgifterna
  sendOk();
}
static void hMqDel() {
  if (need(true) < 0) return;
  memset(&mqCfg, 0, sizeof(mqCfg)); mqMsg[0] = 0; mqTest = false;
  saveMq(); mqClear(); sendOk();
}
static void hMqTest() {
  if (need(true) < 0) return;
  if (!mqCfg.host[0]) { sendErr("Ställ in MQTT först."); return; }
  if (WiFi.status() != WL_CONNECTED) { sendErr("Gatewayen är inte ansluten till WiFi."); return; }
  mqTest = true; sendOk();
}
static void hRuleSave() {
  if (need(true) < 0) return;
  int id = argInt("id", -1), i = argInt("inp", -1), d = argInt("dev", -1);
  bool okSmk = false;                                    // en brandvarnare kan starta regeln i stället för en sändare
  for (int k = 0; k < MAX_SMK; k++) if (smk[k].used && (i == INP_SMK + k || i == INP_SMK_ANY)) okSmk = true;
  if (!okSmk && (i < 0 || i >= MAX_INP || !inp[i].used)) { sendErr("Välj en sändare."); return; }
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
// Glöm en uppmätt frekvens. Nästa sändning från den mäts på nytt.
static void hFrq() {
  if (need(true) < 0) return;
  String k = server.arg("k"); int id = argInt("id", -1);
  uint8_t p = 0; uint32_t key = 0; bool rf = false;
  if (k == "inp" && id >= 0 && id < MAX_INP && inp[id].used) {
    p = inp[id].proto; key = inp[id].code; rf = true;
  } else if (k == "dev" && id >= 0 && id < MAX_DEV && dev[id].used) {
    p = dev[id].proto; rf = devKey(id, key);
  } else if (k == "sen" && id >= 0 && id < MAX_SEN && sen[id].used) {
    p = PROTO_NEXUS; key = senKey(sen[id].code, sen[id].ch); sen[id].frq = 0; saveSen();
  } else if (k == "smk" && id >= 0 && id < MAX_SMK && smk[id].used) {
    for (int i = 0; i < SMK_LOG; i++) if (smkLog[i].code == smk[id].code) smkLog[i].fn = 0;
    smk[id].frq = 0; saveSmk();
  } else { sendErr("Enheten finns inte."); return; }
  if (rf) {                                              // allt som hör till samma fjärrkontroll
    uint32_t x;
    for (int i = 0; i < MAX_INP; i++) if (inp[i].used && inp[i].proto == p && inp[i].code == key) inp[i].frq = 0;
    for (int i = 0; i < MAX_DEV; i++) if (dev[i].used && dev[i].proto == p && devKey(i, x) && x == key) dev[i].frq = 0;
    saveInp(); saveDev();
  }
  FrqLog *l = k == "smk" ? nullptr : frqFind(p, key);
  if (l) l->ok = 0;
  sendOk();
}
static void hRx() {
  if (need(true) < 0) return;
  addAt = millis() | 1;
  String o = "{\"seq\":"; o += rxSeq; o += ",\"code\":"; o += rxLastCode; o += ",\"unit\":"; o += rxLastUnit; o += ",\"on\":"; o += rxLastOn;
  frqJson(o, frqGet(PROTO_NEXA, rxLastCode), FRQ_OOK);
  uint16_t sys; uint8_t un; bool bk = bSeq && biltDecode(bLog[(bSeq - 1) % BLOG], sys, un) >= 0;
  o += ",\"bfr\":"; o += bk && frqGet(PROTO_BILT, sys) ? FRQ_OOK + frqKhz(frqGet(PROTO_BILT, sys)) : 0;
  o += ",\"bseq\":"; o += bSeq; o += ",\"b\":[";              // Biltema: de senaste koderna, äldst först
  uint32_t n = bSeq < BLOG ? bSeq : BLOG;
  for (uint32_t k = 0; k < n; k++) { if (k) o += ','; o += bLog[(bSeq - n + k) % BLOG]; }
  o += "]}";
  sendJson(200, o);
}
static int radioRssi() { RadioLock lk; uint8_t rs = ccStatus(0x34); return (rs >= 128 ? (int)rs - 256 : (int)rs) / 2 - 74; }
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
  if (radioOk) { RadioLock lk; ver = ccStatus(0x31); st = ccState(); rs = ccStatus(0x34); }   // VERSION, MARCSTATE, RSSI
  int dbm = (rs >= 128 ? (int)rs - 256 : (int)rs) / 2 - 74;
  String o = "{\"ok\":"; o += radioOk ? "true" : "false";
  o += ",\"ver\":"; o += ver; o += ",\"state\":"; o += st; o += ",\"rssi\":"; o += dbm;
  o += ",\"pin\":"; o += (int)gpio_get_level((gpio_num_t)PIN_GDO2);
  o += ",\"eps\":"; o += dbgEps; o += ",\"edges\":"; o += (uint32_t)dbgEdges;
  o += ",\"ns\":"; o += (uint32_t)dbgNexaSync; o += ",\"nf\":"; o += (uint32_t)dbgNexaFrames;
  o += ",\"bs\":"; o += (uint32_t)dbgBiltSync; o += ",\"bf\":"; o += (uint32_t)dbgBiltFrames;
  o += ",\"xf\":"; o += (uint32_t)dbgNexusFrames; o += ",\"tp\":"; o += (uint32_t)dbgFineFrames;
  o += ",\"sf\":"; o += dbgSmkFrames; o += ",\"sb\":"; o += dbgSmkBad; o += ",\"sp\":"; o += dbgSmkPeak;
  o += ",\"rf\":"; o += FRQ_OOK + ookOff; o += ",\"bw\":"; o += ookBw; o += ",\"srf\":"; o += FRQ_SMK + smkOff;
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
// ----- Repeater -----
// Ny kod i huvudenheten. Den visas bara i svaret, här sparas nyckeln. En redan ansluten repeater kopplas ifrån.
static void hRptNew() {
  if (need(true) < 0) return;
  char c[CODE_LEN + 1]; uint8_t rnd[CODE_LEN];
  esp_fill_random(rnd, sizeof(rnd));
  for (int i = 0; i < CODE_LEN; i++) c[i] = CODE_ABC[rnd[i] & 31];
  c[CODE_LEN] = 0;
  codeKey(c, rpt.key); rpt.on = 1; saveRpt();
  lnkReset(); lnkRxAt = 0; lnkIp = IPAddress(); linkInit();
  String o = "{\"ok\":true,\"code\":\""; o += c; o += "\"}";
  sendJson(200, o);
}
static void hRptDel() {
  if (need(true) < 0) return;
  rpt.on = 0; memset(rpt.key, 0, sizeof(rpt.key)); saveRpt();
  lnkReset(); lnkRxAt = 0; lnkIp = IPAddress(); memset(press, 0, sizeof(press));
  sendOk();
}
static void hRptSet() {
  if (need(true) < 0) return;
  rpt.norelay = argInt("relay", 1) ? 0 : 1; saveRpt(); sendOk();
}
static bool nameTaken() {                                // svarar någon på 433-gateway.local?
  for (int i = 0; i < 2; i++) { handleSmoke(); if ((uint32_t)MDNS.queryHost(MDNS_NAME, 1500)) return true; }
  return false;
}
// Gör enheten till repeater (role 1, med koden från huvudenheten) eller till huvudenhet igen.
static void hRptRole() {
  if (need(true) < 0) return;
  RptCfg n; memset(&n, 0, sizeof(n));
  if (argInt("role", 0) == 1) {
    n.role = 1; n.on = 1;
    if (!codeKey(server.arg("code"), n.key)) { sendErr("Koden ska ha tolv tecken. Skriv den som den visas i huvudenheten."); return; }
  }
  // Tillbaka till vanlig gateway: namnet 433-gateway.local får inte redan användas av en annan enhet.
  if (isRpt() && !n.role && WiFi.status() == WL_CONNECTED && (linkUp() || nameTaken())) {
    sendErr("Det finns redan en enhet med namnet 433-gateway.local på nätverket. Stäng av eller koppla ur den först. Repeatern är kvar i repeaterläge.");
    return;
  }
  if (devDirty) saveDev();
  rpt = n; saveRpt(); lnkReset(); sendOk();
  ESP.restart();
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
    handleSmoke();                                                         // larm går före uppdateringen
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
  String o = "{\"configured\":"; o += users[0].used ? "true" : "false"; o += ",\"role\":"; o += rpt.role; o += ",\"nets\":[";
  WiFi.scanNetworks(true);                               // i bakgrunden, så att ett larm hanteras under tiden
  uint32_t t0 = millis(); int n;
  while ((n = WiFi.scanComplete()) == WIFI_SCAN_RUNNING && millis() - t0 < 15000) { handleSmoke(); delay(10); }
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
  bool rp = !users[0].used && argInt("role", 0) == 1; uint8_t key[32];
  if (rp && !codeKey(server.arg("code"), key)) { sendErr("Koden ska ha tolv tecken. Skriv den som den visas i huvudenheten."); return; }
  if (users[0].used) {
    if (!checkPassword(users[0], pw)) { delay(1000); sendErr("Fel lösenord till 433 Gateway."); return; }
  } else {
    if (pw.length() < 6) { sendErr("Lösenordet måste ha minst sex tecken."); return; }
    memset(&users[0], 0, sizeof(User));
    users[0].used = 1; users[0].admin = 1; strlcpy(users[0].name, "admin", sizeof(users[0].name));
    setPassword(users[0], pw); saveUsr();
    if (rp) { memset(&rpt, 0, sizeof(rpt)); rpt.role = rpt.on = 1; memcpy(rpt.key, key, 32); saveRpt(); }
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
  server.on("/api/radio", HTTP_GET, hRadio);
  server.on("/api/cap", HTTP_GET, hCap);
  server.on("/api/cap", HTTP_POST, hCapStart);
  server.on("/api/scan", HTTP_GET, hScan);
  server.on("/api/setup", HTTP_POST, hSetup);
  server.on("/api/login", HTTP_POST, hLogin);
  server.on("/api/logout", HTTP_POST, hLogout);
  server.on("/api/password", HTTP_POST, hPassword);
  server.on("/api/wifi", HTTP_POST, hWifi);
  server.on("/api/reboot", HTTP_POST, hReboot);
  server.on("/api/factory", HTTP_POST, hFactory);
  server.on("/api/ota", HTTP_POST, hOtaDone, hOtaUpload);
  server.on("/api/rpt/role", HTTP_POST, hRptRole);
  if (!isRpt()) {                                        // en repeater har inga egna enheter, regler eller användare
    server.on("/api/rx", HTTP_GET, hRx);
    server.on("/api/frq", HTTP_POST, hFrq);
    server.on("/api/dev/set", HTTP_POST, hDevSet);
    server.on("/api/alloff", HTTP_POST, hAllOff);
    server.on("/api/dev/save", HTTP_POST, hDevSave);
    server.on("/api/dev/del", HTTP_POST, hDevDel);
    server.on("/api/dev/pair", HTTP_POST, hDevPair);
    server.on("/api/sch/save", HTTP_POST, hSchSave);
    server.on("/api/sch/del", HTTP_POST, hSchDel);
    server.on("/api/inp/save", HTTP_POST, hInpSave);
    server.on("/api/inp/del", HTTP_POST, hInpDel);
    server.on("/api/sen/heard", HTTP_GET, hSenHeard);
    server.on("/api/sen/save", HTTP_POST, hSenSave);
    server.on("/api/sen/del", HTTP_POST, hSenDel);
    server.on("/api/srule/save", HTTP_POST, hSRuleSave);
    server.on("/api/srule/del", HTTP_POST, hSRuleDel);
    server.on("/api/smk/heard", HTTP_GET, hSmkHeard);
    server.on("/api/smk/save", HTTP_POST, hSmkSave);
    server.on("/api/smk/del", HTTP_POST, hSmkDel);
    server.on("/api/smk/ack", HTTP_POST, hSmkAck);
    server.on("/api/rule/save", HTTP_POST, hRuleSave);
    server.on("/api/rule/del", HTTP_POST, hRuleDel);
    server.on("/api/mail", HTTP_GET, hMailGet);
    server.on("/api/mail/save", HTTP_POST, hMailSave);
    server.on("/api/mail/del", HTTP_POST, hMailDel);
    server.on("/api/mail/test", HTTP_POST, hMailTest);
    server.on("/api/mqtt", HTTP_GET, hMqGet);
    server.on("/api/mqtt/save", HTTP_POST, hMqSave);
    server.on("/api/mqtt/del", HTTP_POST, hMqDel);
    server.on("/api/mqtt/test", HTTP_POST, hMqTest);
    server.on("/api/settings", HTTP_POST, hSettings);
    server.on("/api/user/save", HTTP_POST, hUserSave);
    server.on("/api/user/del", HTTP_POST, hUserDel);
    server.on("/api/rpt/new", HTTP_POST, hRptNew);
    server.on("/api/rpt/del", HTTP_POST, hRptDel);
    server.on("/api/rpt/set", HTTP_POST, hRptSet);
  }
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
  else if (isRpt() && !linkUp()) { tx = false; rx = (now / 1000) & 1; }           // repeater utan kontakt med huvudenheten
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
  WiFi.softAP(isRpt() ? RPT_HOST : AP_SSID);
  dns.start(53, "*", WiFi.softAPIP());
  apMode = true; apSince = millis();
}
static void startWifi() {
  WiFi.persistent(false);
  if (cfg.ssid[0] && users[0].used) {
    WiFi.setHostname(isRpt() ? RPT_HOST : HOSTNAME);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(cfg.ssid, cfg.pass);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 45000) {
      digitalWrite(PIN_LED_RX, (millis() / 250) & 1);                             // grön blink: ansluter
      pollBoot(); handleSmoke();
      delay(20);
    }
    digitalWrite(PIN_LED_RX, LOW);
    if (WiFi.status() == WL_CONNECTED) {
      MDNS.begin(isRpt() ? RPT_MDNS : MDNS_NAME); MDNS.addService("http", "tcp", 80);
      configTzTime(cfg.tz, "pool.ntp.org", "time.cloudflare.com");
      linkInit();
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
  smokeInit();                                           // före WiFi, så att larm hörs medan gatewayen ansluter
  startWifi();
  webInit();
  if (apMode) Serial.println("AP-lage: anslut till WiFi-natet och oppna http://192.168.4.1");
  else Serial.printf("Ansluten: http://%s  eller  http://%s.local\n", WiFi.localIP().toString().c_str(), isRpt() ? RPT_MDNS : MDNS_NAME);
}

void loop() {
  handleSmoke();                                         // brandvarnarna först
  server.handleClient();
  if (apMode) dns.processNextRequest();
  pollBoot();
  handleRx();
  handleNexus();
  handleFine();
  handleTune();
  handleSenRules();
  handleCap();
  handleRelay();
  processTx();
  handleSchedules();
  handleReverts();
  handleLeds();
  uint32_t now = millis();
  static uint32_t rxChk = 0;                             // radion ska alltid stå i mottagning när den inte sänder
  if (radioOk && now - rxChk >= 2000) { rxChk = now; RadioLock lk; if (ccState() != CC_ST_RX) ccGoto(CC_SRX); }
  static uint32_t epsAt = 0, epsLast = 0;
  if (now - epsAt >= 1000) { uint32_t e = dbgEdges; dbgEps = (uint32_t)((uint64_t)(e - epsLast) * 1000 / (now - epsAt)); epsLast = e; epsAt = now; }
  if (devDirty && now - devDirtyAt > 30000) saveDev();                            // spara lägen först när det varit lugnt en stund
  if (rebootAt && (int32_t)(now - rebootAt) >= 0) { if (devDirty) saveDev(); ESP.restart(); }
  // Reserv-AP efter misslyckad anslutning: försök med det sparade nätverket igen efter fem minuter
  if (apMode && cfg.ssid[0] && now - apSince > 300000 && WiFi.softAPgetStationNum() == 0) ESP.restart();
  delay(1);
}
