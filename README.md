# 433 Gateway

> [!WARNING]
> **Under uppbyggnad.**
> Provad på en XIAO ESP32-C5, där sändning, parning och inläsning av fjärrkontroller fungerar för både Nexa och Biltema. Resten är bara provat i simulering på dator, och XIAO ESP32-C3 är inte provad alls. Räkna med buggar. Använd den inte till något du är beroende av.

433 Gateway är en WiFi-ansluten gateway för fjärrströmbrytare på 433,92 MHz. Den byggs på en Seeed XIAO ESP32-C3 eller XIAO ESP32-C5 med en CC1101-radiomodul, och styrs från en inbyggd webbportal på svenska.

Två system stöds: **Nexa självlärande** med kompatibla märken, och **Biltema fjärrströmbrytare 35-0136**.

Gatewayen är utvecklad med den här utrustningen:

| Produkt | Modellnummer | Användning under utvecklingen |
|---|---|---|
| Nexa fjärrkontroll | LYCT-705 | Signalerna är uppmätta med `rtl_433`. Inläsning som enhet och som sändare är provad |
| Nexa stickproppsmottagare | MYCR-250 | Mottagaren för Nexa-protokollet |
| Biltema fjärrströmbrytare | 35-0136 | Fjärrkontrollens signaler är uppmätta. Parning av mottagaren med gatewayens egna koder är provad |

Andra självlärande Nexa-produkter och kompatibla märken använder samma protokoll, men är inte provade.

Gatewayen uppträder som en fjärrkontroll. För Nexa får varje enhet du lägger upp en egen kod som mottagaren lär sig, precis som när man parar en vanlig fjärrkontroll. Det gäller även Biltema, där gatewayen räknar fram koderna, eller spelar in dem från en riktig fjärrkontroll. Gatewayen kan också lyssna på fjärrkontroller och sensorer och låta dem styra andra enheter.

Aktuell version: **v0.1.3** (firmware), **v1.0** (kretskort)

<p>
  <img src="docs/img/hem.png" width="230" alt="Startsidan med favoriter">
  <img src="docs/img/enheter.png" width="230" alt="Enheter">
  <img src="docs/img/automationer.png" width="230" alt="Automationer">
</p>

## Dokumentation

**[Systemdokumentation (PDF)](docs/433-Gateway-dokumentation.pdf)** förklarar med text och bilder hur systemet fungerar: hårdvaran, radioprotokollen, firmwarens uppbyggnad, portalen sida för sida, felsökning och underhåll.

Den här sidan är den korta versionen: vad som behövs för att bygga, flasha och komma igång.

## Innehåll

- [Funktioner](#funktioner-i-v01)
- [Hårdvara](#hårdvara)
- [Bygga och flasha](#bygga-och-flasha)
- [Första start](#första-start)
- [Använda portalen](#använda-portalen)
- [Lysdioder](#lysdioder)
- [Fabriksåterställning](#fabriksåterställning)
- [Uppdatera firmware via WiFi](#uppdatera-firmware-via-wifi)
- [Versionshantering](#versionshantering)
- [Kända begränsningar](#kända-begränsningar)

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
| `biltema-koder.md` | De 25 färdiga Biltema-koderna som gatewayen delar ut |
| `docs/433-Gateway-dokumentation.pdf` | Systemdokumentation med text och bilder |
| `docs/img/` | Skärmbilder från portalen |

## Funktioner i v0.1

- Sändning och mottagning av Nexas självlärande protokoll. Samma protokoll används av bland annat Proove, Anslut, Telldus, Luxorparts, KlikAanKlikUit, Intertechno och HomeEasy.
- Biltema fjärrströmbrytare 35-0136: egen kod per enhet eller inspelning av en fjärrkontrolls koder, sändning och parning. Läget i portalen följer med när den riktiga fjärrkontrollen används.
- Brytare (av/på) och dimmer (16 nivåer, bara Nexa).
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
3. Välj kort: `XIAO_ESP32C3` eller `XIAO_ESP32C5`. Saknas de i listan fungerar även `ESP32C3 Dev Module` respektive `ESP32C5 Dev Module`.
4. Sätt **Tools > USB CDC On Boot** till **Enabled**. D6 och D7 används till lysdioderna och får inte vara UART.
5. Välj partitionsschemat **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)**. Programmet får inte plats i standardvalets 1,25 MB (på C5 blir det 1,32 MB), och det behövs två app-partitioner för uppdatering via WiFi.
6. Ladda upp.

Inga bibliotek behövs utöver ESP32-kärnan.

## Första start

1. En nyflashad gateway startar WiFi-nätet `433-Gateway` utan lösenord. Båda lysdioderna blinkar.
2. Anslut till nätet. Inställningssidan öppnas automatiskt, annars går du till `http://192.168.4.1`.
3. Välj ditt hemnätverk, ange WiFi-lösenordet och välj ett lösenord för gatewayen (minst sex tecken).
4. Gatewayen startar om och ansluter. Öppna `http://433-gateway.local` eller gatewayens IP-adress.
5. Logga in med användarnamnet `admin` och lösenordet du valde.

<img src="docs/img/setup.png" width="230" alt="Inställningssidan i åtkomstpunktsläge">

Om gatewayen inte kommer in på nätverket inom 45 sekunder startar den åtkomstpunkten igen. Är den redan inställd krävs gatewayens lösenord för att byta nätverk, och den försöker med det sparade nätverket på nytt efter fem minuter.

## Använda portalen

### Lägga till och para en enhet

1. Gå till **Enheter** och välj **Lägg till enhet**.
2. Ange namn och typ. Gatewayen föreslår en ny unik kod.
3. Spara. Parningsguiden öppnas.
4. Sätt mottagaren i inlärningsläge. På de flesta mottagare håller man in en knapp tills lampan blinkar. Mottagare utan knapp är i inlärningsläge några sekunder efter att de fått ström.
5. Tryck **Para**. Mottagaren bekräftar genom att slå till och från.

Vill du i stället att gatewayen ska använda samma kod som en fjärrkontroll som redan är parad väljer du **Kopiera från fjärrkontroll** och trycker på fjärrkontrollens knapp. Då behövs ingen ny parning.

### Lägga till en Biltema-enhet

Biltema 35-0136 använder protokollet GT-9000. Varje knapp har fyra koder för På och fyra för Av, och fjärren växlar mellan dem. Koderna räknas fram från ett fjärr-ID på 16 bitar, knappen och läget, så gatewayen kan skapa egna.

**Utan fjärrkontroll (ny kod):**

1. Gå till **Enheter**, välj **Lägg till enhet** och välj systemet **Biltema 35-0136**. Portalen fyller i nästa lediga av gatewayens 25 färdiga koder, och **Ny kod** går vidare till nästa.
2. Spara. Parningsguiden öppnas.
3. Håll in knappen på mottagaren tills lampan börjar blinka och tryck **Para**.

Varje enhet får ett eget fjärr-ID, så antalet kanaler begränsas inte av fjärrkontrollens knappar. De 25 färdiga koderna står i [`biltema-koder.md`](biltema-koder.md). Gatewayen minns vilka som har delats ut, även efter att enheten tagits bort, och tar dem som aldrig har använts först. När alla 25 sitter i enheter slumpas ett nytt fjärr-ID. Alla fjärr-ID börjar på 3, som Biltemas egen fjärrkontroll (se nedan). En kod som redan finns i en annan enhet går inte att spara. Minnet nollställs vid fabriksåterställning.

**Följa en knapp på en riktig fjärrkontroll (spela in):**

1. Tryck **Spela in** vid Koder för På och tryck På på fjärrkontrollen fyra gånger, med ett par sekunder emellan. Portalen visar hur många av de fyra koderna den har hört.
2. Gör samma sak för Av. Portalen visar vilket fjärr-ID och vilken knapp koderna hör till.
3. Spara. Är mottagaren redan parad med knappen behövs ingen parning.

Koderna går också att skriva in för hand, till exempel om du har mätt upp dem med `rtl_433`. De skrivs som sex hexadecimala tecken med blanksteg emellan, i samma form som `rtl_433` visar dem (kort puls = 1).

Radiodelen, uppmätt på en fjärrkontroll: OOK, T ungefär 372 µs, 24 bitar per paket. Synk är T hög och 6T låg. Bit 1 är T hög och 3T låg, bit 0 är 3T hög och T låg. Varje paket sänds 12 gånger.

Kodens uppbyggnad är känd från FHEM-modulen SD_GT i [RFD-FHEM/RFFHEM](https://github.com/RFD-FHEM/RFFHEM) (GT-9000 version 1). Uträkningen ligger i `web/app.html` (`biltEnc` och `biltDec`) och stämmer med alla 24 koder som mättes upp på fjärrkontrollen.

GT-9000 finns i två varianter med olika tabeller. Enligt pilights `quigg_gt9000.c` avgör fjärr-ID:ts första hexadecimala siffra vilken som gäller: 0, 4, 8 och C är variant 2, alla andra variant 1. Biltemas fjärrkontroll är variant 1 (uppmätt ID 3C12), och gatewayen räknar bara enligt variant 1. Portalens uträkning ger samma koder som pilight för alla fjärr-ID i variant 1. Om Biltemas mottagare skiljer på varianterna på samma sätt är inte provat, så nya koder får för säkerhets skull samma första siffra som den riktiga fjärren.

### Scheman

Under **Scheman** väljer du enhet, händelse (tänd, släck eller dimra), tidpunkt och veckodagar. Tidpunkten kan vara ett klockslag eller soluppgång och solnedgång med upp till tre timmars förskjutning. Soltiderna räknas ut från latitud och longitud under Inställningar.

### Automationer

Lägg först till en **sändare** under Automationer: ge den ett namn och tryck på fjärrkontrollens knapp eller utlös sensorn när gatewayen lyssnar. Skapa sedan en **regel** som säger vad som ska hända när sändaren slår på eller av. En knapp med På och Av är en enda sändare: lägg upp den en gång och gör en regel för Slår på och en för Slår av. Sändaren kan vara en fjärrkontroll eller sensor för Nexa eller en knapp på Biltemas fjärrkontroll 35-0136.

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
- På XIAO ESP32-C5 sitter BOOT på GPIO28 enligt Seeeds pinlista. Återställning med knappen är inte provad på kortet.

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
| v0.1.3 | 2026-12-17 | Modellnumren på utrustningen som gatewayen är utvecklad med står i koden, portalen och dokumentationen |
| v0.1.2 | 2026-12-17 | Biltema: 25 färdiga koder som delas ut i tur och ordning. Gatewayen minns utdelade koder och vägrar spara en kod som en annan enhet har |
| v0.1.1 | 2026-12-17 | Biltema: nya koder får alltid ett fjärr-ID som börjar på 3 (protokollets variant 1). Varning för enheter med ID från variant 2 |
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

- Provad på en XIAO ESP32-C5: sändning, parning och inläsning av fjärrkontroller för Nexa och Biltema fungerar. XIAO ESP32-C3 är inte provad. Scheman, automationer och uppdatering via WiFi är inte provade på hårdvara.
- CC1101-registren är valda efter datablad. Räckvidden är inte uppmätt, och mottagningens AGC-värden kan behöva justeras.
- Nexa självlärande och Biltema 35-0136. Äldre system med kodhjul och andra märkens protokoll stöds inte än.
- Biltema-stödet bygger på mätningar av en enda fjärrkontroll.
- Biltema-fjärrkontrollens knapp Alla är inte uppmätt. Stödet för den som sändare följer protokollbeskrivningen och är inte provat.
- Nexa: gruppknappen (G) kan inte efterliknas än, gatewayen sänder alltid till en enskild kanal.
- Protokollet är envägs. Gatewayen får ingen kvittens, så läget som visas i portalen är ett antagande.
- Protokollet saknar kryptering och rullande kod. Vem som helst inom räckhåll kan spela in och sända samma koder. Använd det inte till lås, garageportar eller larm.
- Portalen använder HTTP utan kryptering och är avsedd för det egna hemnätverket.
- Gatewayen kan inte ta emot medan den sänder.

## Planerat

- Lyssnarläge som visar råa pulståg från allt gatewayen hör.
- Spela in och spela upp en fjärrkontrollknapp, för märken utan färdigt protokollstöd.
- Nexas gruppknapp (G).
- Stöd för äldre Nexa med kodhjul.
- Mottagning av temperaturgivare på 433,92 MHz.

## Radio

Gatewayen sänder på 433,92 MHz med upp till 10 dBm från CC1101-modulen. Du ansvarar själv för att sändaren uppfyller reglerna för licensfri användning där du bor. Ett egenbyggt kort är inte CE-märkt.

## Licens

Ingen licens är vald ännu.
