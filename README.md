# 433 Gateway

> [!WARNING]
> **Under uppbyggnad och inte testad ännu.**
> Firmwaren är inte kompilerad mot ESP32-kärnan och inte körd på riktig hårdvara. Logiken är bara provad i simulering på dator. Räkna med kompileringsfel, buggar och att radioinställningarna behöver trimmas. Använd den inte till något du är beroende av.

433 Gateway är en WiFi-ansluten gateway för fjärrströmbrytare på 433,92 MHz. Den byggs på en Seeed XIAO ESP32-C3 eller XIAO ESP32-C5 med en CC1101-radiomodul, och styrs från en inbyggd webbportal på svenska.

Gatewayen uppträder som en fjärrkontroll: varje enhet du lägger upp får en egen kod som mottagaren lär sig, precis som när man parar en vanlig fjärrkontroll. Den kan också lyssna på fjärrkontroller och sensorer och låta dem styra andra enheter.

Aktuell version: **v0.1** (firmware), **v1.0** (kretskort)

![433 Gateway, kretskort v1.0](433-Gateway.png)

## Innehåll i repot

| Sökväg | Innehåll |
|---|---|
| `433-Gateway/433-Gateway.ino` | Firmwaren (Arduino-sketch) |
| `433-Gateway/web_ui.h` | Webbgränssnittet, genererat från filerna i `web` |
| `web/app.html`, `web/setup.html` | Källfilerna till webbgränssnittet |
| `build_web_ui.py` | Bygger `web_ui.h` från källfilerna |
| `Schematic_433-Gateway-v1.0.png` | Kopplingsschema |
| `433-Gateway.png` | Bild på kretskortet |

## Funktioner i v0.1

- Sändning och mottagning av Nexas självlärande protokoll. Samma protokoll används av bland annat Proove, Anslut, Telldus, Luxorparts, KlikAanKlikUit, Intertechno och HomeEasy.
- Brytare (av/på) och dimmer (16 nivåer).
- Parningsguide för nya mottagare, eller kopiering av koden från en befintlig fjärrkontroll.
- Favoriter på startsidan för snabb av/på.
- Scheman på klockslag, soluppgång eller solnedgång med förskjutning, per veckodag.
- Automationer: en fjärrkontroll, rörelsevakt eller dörrsensor kan tända, släcka, växla eller dimra en enhet, med villkor för mörkt/ljust och återställning efter ett antal minuter.
- Användare: en administratör och upp till fem vanliga användare. Administratören väljer vilka enheter varje användare får styra.
- Inloggning som ligger kvar i webbläsaren i ett år.
- Första start som öppen åtkomstpunkt med sökning efter WiFi-nät.
- Byte av WiFi-nät och WiFi-lösenord från portalen.
- Ljust och mörkt läge.
- Firmwareuppdatering via WiFi med versionskontroll.
- Fabriksåterställning med BOOT-knappen.

Gränser: 32 enheter, 32 scheman, 16 sändare, 24 regler.

## Hårdvara

| Del | Kommentar |
|---|---|
| Seeed XIAO ESP32-C3 eller XIAO ESP32-C5 | Samma kretskort och firmware fungerar för båda |
| CC1101-modul för 433 MHz, 8 stift | Helst med SMA-kontakt. Tål bara 3,3 V |
| Tvåfärgad lysdiod röd/grön, 0603 med fyra paddar | Röd = TX, lyser vid sändning. Grön = RX, blinkar vid mottaget paket |
| 2 st 1 kΩ | Seriemotstånd, ett per färg |
| 10 kΩ | Pull-up på CSN |
| 100 nF och 10 µF | Avkoppling nära modulens VCC |

### Kopplingsschema

![Kopplingsschema v1.0](Schematic_433-Gateway-v1.0.png)

På kretskortet v1.0 är XIAO-modulen ytmonterad och CC1101-modulen sitter i ett 2×4-stiftsblock med antennkontakten utanför kortkanten.

### Koppling

| CC1101 | XIAO | Kommentar |
|---|---|---|
| VCC | 3V3 | Inte 5 V |
| GND | GND | |
| SCK | D8 | |
| MISO/GDO1 | D9 | |
| MOSI | D10 | |
| CSN | D5 | 10 kΩ till 3V3 |
| GDO0 | D1 | Data in vid sändning |
| GDO2 | D4 | Data ut vid mottagning |

| Lysdiod | XIAO | Koppling |
|---|---|---|
| TX, röd | D6 | D6, R3 1 kΩ, röd anod. Katod till GND |
| RX, grön | D7 | D7, R2 1 kΩ, grön anod. Katod till GND |

Två separata lysdioder fungerar lika bra som en tvåfärgad. Om den gröna lyser svagt på 3,3 V kan R2 minskas.

Stiftordningen på 8-stiftsmoduler varierar mellan tillverkare. Kontrollera märkningen på din modul innan du ritar kretskortet.

### Komponenter hos JLCPCB (0603 om inget annat anges)

| Värde | JLCPCB-nummer |
|---|---|
| 100 nF | C14663 |
| 10 µF | C19702 |
| 10 kΩ | C25804 |
| 1 kΩ | C21190 |

## Bygga och flasha

1. Installera Arduino IDE och ESP32-kärnan från Espressif, version 3.x.
2. Hämta repot, till exempel med `git clone https://github.com/sa7bnb/433-Gateway.git`, och öppna `433-Gateway/433-Gateway.ino`. Filen `web_ui.h` måste ligga i samma mapp.
3. Välj kort: `XIAO_ESP32C3` eller `XIAO_ESP32C5`.
4. Sätt **Tools > USB CDC On Boot** till **Enabled**. D6 och D7 används till lysdioderna och får inte vara UART.
5. Använd en partitionstabell med två app-partitioner, till exempel standardvalet "Default 4MB with spiffs". Det krävs för uppdatering via WiFi.
6. Ladda upp.

Inga bibliotek behövs utöver ESP32-kärnan.

## Första start

1. En nyflashad gateway startar WiFi-nätet `433-Gateway` utan lösenord. Båda lysdioderna blinkar.
2. Anslut till nätet. Inställningssidan öppnas automatiskt, annars går du till `http://192.168.4.1`.
3. Välj ditt hemnätverk, ange WiFi-lösenordet och välj ett lösenord för gatewayen (minst sex tecken).
4. Gatewayen startar om och ansluter. Öppna `http://433-gateway.local` eller gatewayens IP-adress.
5. Logga in med användarnamnet `admin` och lösenordet du valde.

Om gatewayen inte kommer in på nätverket inom 45 sekunder startar den åtkomstpunkten igen. Är den redan inställd krävs gatewayens lösenord för att byta nätverk, och den försöker med det sparade nätverket på nytt efter fem minuter.

## Använda portalen

### Lägga till och para en enhet

1. Gå till **Enheter** och välj **Lägg till enhet**.
2. Ange namn och typ. Gatewayen föreslår en ny unik kod.
3. Spara. Parningsguiden öppnas.
4. Sätt mottagaren i inlärningsläge. På de flesta mottagare håller man in en knapp tills lampan blinkar. Mottagare utan knapp är i inlärningsläge några sekunder efter att de fått ström.
5. Tryck **Para**. Mottagaren bekräftar genom att slå till och från.

Vill du i stället att gatewayen ska använda samma kod som en fjärrkontroll som redan är parad väljer du **Kopiera från fjärrkontroll** och trycker på fjärrkontrollens knapp. Då behövs ingen ny parning.

### Scheman

Under **Scheman** väljer du enhet, händelse (tänd, släck eller dimra), tidpunkt och veckodagar. Tidpunkten kan vara ett klockslag eller soluppgång och solnedgång med upp till tre timmars förskjutning. Soltiderna räknas ut från latitud och longitud under Inställningar.

### Automationer

Lägg först till en **sändare** under Automationer: ge den ett namn och tryck på fjärrkontrollens knapp eller utlös sensorn när gatewayen lyssnar. Skapa sedan en **regel** som säger vad som ska hända när sändaren slår på eller av.

Exempel: när rörelsevakten i hallen slår på, tänd hallampan, bara när det är mörkt ute, och släck den igen efter fem minuter.

### Användare

Under **Inställningar** lägger administratören upp användare och väljer vilka enheter var och en får styra. En vanlig användare kan tända, släcka och dimra sina enheter och byta sitt eget lösenord, men ser inga scheman, regler eller inställningar.

## Lysdioder

| Mönster | Betydelse |
|---|---|
| Båda blinkar långsamt | Åtkomstpunkt, väntar på WiFi-inställning |
| Grön blinkar | Ansluter till WiFi |
| Röd lyser kort | Sänder |
| Grön blinkar till | Giltigt paket mottaget |
| Båda blinkar snabbt | BOOT hålls in, fabriksåterställning på väg |
| Båda lyser fast | Fabriksåterställd, släpp knappen |

## Fabriksåterställning

Håll BOOT-knappen på XIAO-kortet intryckt i 20 sekunder. Allt raderas: enheter, scheman, regler, användare, WiFi och lösenord. Gatewayen startar sedan som åtkomstpunkt igen.

Återställning går också att göra från Inställningar i portalen.

- På XIAO ESP32-C3 sitter BOOT på GPIO9, samma ledning som D9/MISO. Firmwaren läser knappen mellan SPI-anropen, så ingen ändring i kopplingen behövs.
- På XIAO ESP32-C5 antas BOOT sitta på GPIO28. Detta är inte kontrollerat mot kortets schema.

## Uppdatera firmware via WiFi

1. Välj **Sketch > Export Compiled Binary** i Arduino IDE.
2. Gå till **Inställningar > Uppdatera firmware** i portalen och välj `.bin`-filen.
3. Portalen visar vilken version filen innehåller och om den är nyare, samma eller äldre än den installerade.
4. Tryck **Uppdatera firmware**. Gatewayen startar om med den nya versionen.

Enheter, scheman, regler och användare finns kvar. En fil som inte är en 433 Gateway-firmware avvisas, både av portalen och av gatewayen själv.

## Versionshantering

Versionen sätts på ett ställe, `FW_VERSION` överst i `433-Gateway.ino`. Höj den vid varje ändring och lägg till en rad i versionshistoriken i samma fil. Versionen visas under Inställningar tillsammans med byggdatum och vilken version som kördes före senaste uppdateringen.

| Version | Datum | Ändringar |
|---|---|---|
| v0.1 | 2026-12-16 | Första versionen |

## Ändra webbgränssnittet

`web_ui.h` är genererad. Redigera källfilerna i mappen `web` och bygg om:

```
python3 build_web_ui.py
```

| Fil | Innehåll |
|---|---|
| `web/app.html` | Portalen: inloggning, Hem, Enheter, Scheman, Automationer, Inställningar |
| `web/setup.html` | Sidan som visas i åtkomstpunktsläge |
| `433-Gateway/web_ui.h` | Genereras från de två filerna ovan |

## Kända begränsningar

- Inte kompilerad mot ESP32-kärnan och inte testad på hårdvara.
- CC1101-registren är valda efter datablad och har inte provats mot en riktig modul. Framför allt mottagningens AGC-värden kan behöva justeras.
- Bara Nexas självlärande protokoll. Äldre system med kodhjul och andra märkens protokoll stöds inte än.
- Protokollet är envägs. Gatewayen får ingen kvittens, så läget som visas i portalen är ett antagande.
- Protokollet saknar kryptering och rullande kod. Vem som helst inom räckhåll kan spela in och sända samma koder. Använd det inte till lås, garageportar eller larm.
- Portalen använder HTTP utan kryptering och är avsedd för det egna hemnätverket.
- Gatewayen kan inte ta emot medan den sänder.

## Planerat

- Lyssnarläge som visar råa pulståg från allt gatewayen hör.
- Spela in och spela upp en fjärrkontrollknapp, för märken utan färdigt protokollstöd.
- Stöd för Biltemas självlärande fjärrströmbrytare.
- Stöd för äldre Nexa med kodhjul.
- Mottagning av temperaturgivare på 433,92 MHz.

## Radio

Gatewayen sänder på 433,92 MHz med upp till 10 dBm från CC1101-modulen. Du ansvarar själv för att sändaren uppfyller reglerna för licensfri användning där du bor. Ett egenbyggt kort är inte CE-märkt.

## Licens

Ingen licens är vald ännu.
