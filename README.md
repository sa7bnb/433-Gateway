# 433 Gateway

> [!WARNING]
> **Under uppbyggnad.**
> Provad på en XIAO ESP32-C5, där sändning, parning och inläsning av fjärrkontroller fungerar för både Nexa och Biltema. Gatewayen tar också emot temperatursensorn Telldus F007TPH och hör Biltemas brandvarnare. Använd den aldrig som enda brandlarm.

433 Gateway är en WiFi-ansluten gateway för fjärrströmbrytare på 433,92 MHz. Den byggs på en Seeed XIAO ESP32-C3 eller XIAO ESP32-C5 med en CC1101-radiomodul, och styrs från en inbyggd webbportal på svenska.

Två system stöds: **Nexa,Proove självlärande** med kompatibla märken, och **Biltema fjärrströmbrytare 35-0136**. Gatewayen tar dessutom emot temperatursensorerna **Biltema 84-0815** och **Telldus F007TPH**, samt **Biltema brandvarnare 21-8005**.

Gatewayen är utvecklad med den här utrustningen:

| Produkt | Modellnummer | Användning under utvecklingen |
|---|---|---|
| Nexa fjärrkontroll | LYCT-705 | Signalerna är uppmätta med `rtl_433`. Inläsning som enhet och som sändare är provad |
| Nexa stickproppsmottagare | MYCR-250 | Mottagaren för Nexa-protokollet |
| [Biltema temperatursensor](https://www.biltema.se/kontor---teknik/vaderstationer/extra-sensor-till-84-081214-2000063827) | 84-0815 | Signalen är uppmätt med `rtl_433` |
| Telldus temperatursensor | F007TPH (art.nr 312203) | Mottagningen är provad med gatewayen, och avkodningen mot `rtl_433`-projektets inspelningar |
| [Biltema brandvarnare](https://www.biltema.se/hem/sakerhet/brandvarnare/brandvarnare-optisk-2-x-aa-2000044121) | 21-8005 | Signalen är uppmätt med RTL-SDR på två brandvarnare |
| [Biltema fjärrströmbrytare](https://www.biltema.se/bygg/el/fjarrstrombrytare/) | 35-0136 | Fjärrkontrollens signaler är uppmätta. Parning av mottagaren med gatewayens egna koder är provad |

Biltemas temperatursensor säljs som extra sensor till Biltemas väderstationer, till exempel [84-0812](https://www.biltema.se/kontor---teknik/vaderstationer/tradlos-vaderstation-2000063796). Väderstationen behövs inte för gatewayen.

Andra självlärande Nexa-produkter och kompatibla märken använder samma protokoll, men är inte provade.

Gatewayen uppträder som en fjärrkontroll. För Nexa får varje enhet du lägger upp en egen kod som mottagaren lär sig, precis som när man parar en vanlig fjärrkontroll. Det gäller även Biltema, där gatewayen räknar fram koderna, eller spelar in dem från en riktig fjärrkontroll. Gatewayen kan också lyssna på fjärrkontroller och sensorer och låta dem styra andra enheter.

Räcker inte radion till hela huset kan en andra enhet med samma firmware bli **repeater**, till exempel på en annan våning. Se [Repeater](#repeater).

Aktuell version: **v1.06** (firmware), **v1.0** (kretskort)

<p>
  <img src="img/hem.png" width="230" alt="Startsidan med favoriter">
  <img src="img/enheter.png" width="230" alt="Enheter">
  <img src="img/automationer.png" width="230" alt="Automationer">
</p>

## Dokumentation

**[Systemdokumentation (PDF)](433-Gateway-dokumentation.pdf)** förklarar med text och bilder hur systemet fungerar: hårdvaran, radioprotokollen, firmwarens uppbyggnad, portalen sida för sida, felsökning och underhåll.

Den här sidan är den korta versionen: vad som behövs för att bygga, flasha och komma igång.

## Stöd projektet

Ska du beställa kretskort? Använd gärna min länk till JLCPCB: **<https://jlcpcb.com/?from=REIMTPRFMUML>**

Det är en värvningslänk. När du använder den stöttar du mig, så att jag kan göra fler roliga kretsar, program och kretskort. Tack!

## Innehåll

- [Stöd projektet](#stöd-projektet)
- [Funktioner](#funktioner-i-v105)
- [Hårdvara](#hårdvara)
- [Bygga och flasha](#bygga-och-flasha)
- [Första start](#första-start)
- [Använda portalen](#använda-portalen)
- [Brandvarnare](#brandvarnare)
- [Mejl vid brandlarm](#mejl-vid-brandlarm)
- [MQTT brandvarnare, till exempel Homey Pro](#mqtt-brandvarnare-till-exempel-homey-pro)
- [Temperatursensorer](#temperatursensorer)
- [Frekvensjustering](#frekvensjustering)
- [Repeater](#repeater)
- [Lysdioder](#lysdioder)
- [Fabriksåterställning](#fabriksåterställning)
- [Uppdatera firmware via WiFi](#uppdatera-firmware-via-wifi)
- [Versionshantering](#versionshantering)
- [Kända begränsningar](#kända-begränsningar)

![433 Gateway, kretskort v1.0](img/pcb.svg)

## Innehåll i repot

| Sökväg | Innehåll |
|---|---|
| `433-Gateway/433-Gateway.ino` | Firmwaren (Arduino-sketch) |
| `img/schema.png` | Kopplingsschema |
| `img/pcb.png` | Bild på kretskortet |
| `img/` | Övriga bilder är skärmbilder från portalen |
| `biltema-koder.md` | De 25 färdiga Biltema-koderna som gatewayen delar ut |
| `433-Gateway-dokumentation.pdf` | Systemdokumentation med text och bilder |

## Funktioner i v1.06

- Sändning och mottagning av Nexas självlärande protokoll. Samma protokoll används av bland annat Proove, Anslut, Telldus, Luxorparts, KlikAanKlikUit, Intertechno och HomeEasy.
- Biltema fjärrströmbrytare 35-0136: egen kod per enhet eller inspelning av en fjärrkontrolls koder, sändning och parning. Läget i portalen följer med när den riktiga fjärrkontrollen används.
- Brytare (av/på) och dimmer (16 nivåer, bara Nexa).
- Parningsguide för nya mottagare, eller kopiering av koden från en befintlig fjärrkontroll.
- Favoriter på startsidan för snabb av/på.
- Scheman på klockslag, soluppgång eller solnedgång med förskjutning, per veckodag.
- Automationer: en fjärrkontroll, rörelsevakt eller dörrsensor kan tända, släcka, växla eller dimra en enhet, med villkor för mörkt/ljust och återställning efter ett antal minuter.
- Temperatur- och fuktsensorer med protokollet Nexus-TH, till exempel Biltema art.nr 84-0815 (extra sensor till 84-0812_14): mätvärden på Hem, varning när sensorn tystnar eller har lågt batteri, och Byt ID efter batteribyte.
- Temperatur- och fuktsensorn Telldus F007TPH, med en givare i lådan och en prob på sladd. De visas som två sensorer med var sitt namn, och ID:t behålls vid batteribyte.
- Sensorregler: en enhet styrs av temperatur eller luftfuktighet, till exempel en fläkt som startar över 65 % och stannar under 60 %.
- Brandvarnare Biltema art.nr 21-8005: eget namn på varje, larm överst i portalen tills någon kvitterar, och regler som till exempel tänder lampor.
- Mejl vid brandlarm via Gmail, med ämnet "Brandlarm - " och brandvarnarens namn.
- MQTT vid brandlarm: larmet skickas vidare till en MQTT-broker, så att till exempel Homey Pro kan starta ett flöde.
- Frekvensjustering: varje fjärrkontrolls, sensors och brandvarnares verkliga frekvens mäts när den läggs till, utom Telldus-sensorernas. Mottagaren ställs in efter de uppmätta, och uttagen styrs på fjärrkontrollens frekvens.
- Repeater: en andra enhet hör och sänder åt huvudenheten över WiFi, för bättre räckvidd. Allt styrs fortfarande från huvudenhetens portal.
- Användare: en administratör och upp till fem vanliga användare. Administratören väljer vilka enheter varje användare får styra.
- Inloggning som ligger kvar i webbläsaren i ett år.
- Första start som öppen åtkomstpunkt med sökning efter WiFi-nät.
- Byte av WiFi-nät och WiFi-lösenord från portalen.
- Ljust och mörkt läge.
- Firmwareuppdatering via WiFi med versionskontroll.
- Fabriksåterställning med BOOT-knappen.

Gränser: 32 enheter, 32 scheman, 16 sändare, 24 regler, 8 sensorer, 16 sensorregler, 8 brandvarnare. En Telldus F007TPH räknas som två sensorer om du lägger till både givaren i lådan och proben. En repeater per huvudenhet.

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

![Kopplingsschema v1.0](img/schema.png)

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

1. Installera Arduino IDE och ESP32-kärnan från Espressif. v1.01 är byggd med version 4.0.0. v1.02 och senare kräver version 3.3.12 eller senare.
2. Hämta repot, till exempel med `git clone https://github.com/sa7bnb/433-Gateway.git`, och öppna `433-Gateway/433-Gateway.ino`. Filen `web_ui.h` måste ligga i samma mapp.
3. Välj kort: `XIAO_ESP32C3` eller `XIAO_ESP32C5`. Saknas de i listan fungerar även `ESP32C3 Dev Module` respektive `ESP32C5 Dev Module`.
4. Sätt **Tools > USB CDC On Boot** till **Enabled**. D6 och D7 används till lysdioderna och får inte vara UART.
5. Välj partitionsschemat **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)**. Programmet får inte plats i standardvalets 1,25 MB (på C5 blir det 1,57 MB), och det behövs två app-partitioner för uppdatering via WiFi.
6. Ladda upp.

Inga bibliotek behövs utöver ESP32-kärnan.

## Första start

1. En nyflashad gateway startar WiFi-nätet `433-Gateway` utan lösenord. Båda lysdioderna blinkar.
2. Anslut till nätet. Inställningssidan öppnas automatiskt, annars går du till `http://192.168.4.1`.
3. Välj ditt hemnätverk, ange WiFi-lösenordet och välj ett lösenord för gatewayen (minst sex tecken). Låt **Enheten ska vara** stå på Gateway, om det inte är en [repeater](#repeater).
4. Gatewayen startar om och ansluter. Öppna `http://433-gateway.local` eller gatewayens IP-adress.
5. Logga in med användarnamnet `admin` och lösenordet du valde.

<img src="img/setup.png" width="230" alt="Inställningssidan i åtkomstpunktsläge">

Om gatewayen inte kommer in på nätverket inom 45 sekunder startar den åtkomstpunkten igen. Är den redan inställd krävs gatewayens lösenord för att byta nätverk, och den försöker med det sparade nätverket på nytt efter fem minuter.

## Använda portalen

### Lägga till och para en enhet

1. Gå till **Enheter** och välj **Lägg till enhet**.
2. Ange namn och typ. Gatewayen föreslår en ny unik kod.
3. Spara. Parningsguiden öppnas.
4. Sätt mottagaren i inlärningsläge. På de flesta mottagare håller man in en knapp tills lampan blinkar. Mottagare utan knapp är i inlärningsläge några sekunder efter att de fått ström.
5. Tryck **Para**. Mottagaren bekräftar genom att slå till och från.

Vill du i stället att gatewayen ska använda samma kod som en fjärrkontroll som redan är parad väljer du **Kopiera från fjärrkontroll** och trycker på fjärrkontrollens knapp. Då behövs ingen ny parning. Håll in knappen ett par sekunder, så mäts även fjärrkontrollens frekvens.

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

Kodens uppbyggnad är känd från FHEM-modulen SD_GT i [RFD-FHEM/RFFHEM](https://github.com/RFD-FHEM/RFFHEM) (GT-9000 version 1). Uträkningen ligger i `433-Gateway/web_ui.h` (`biltEnc` och `biltDec`) och stämmer med alla 24 koder som mättes upp på fjärrkontrollen.

GT-9000 finns i två varianter med olika tabeller. Enligt pilights `quigg_gt9000.c` avgör fjärr-ID:ts första hexadecimala siffra vilken som gäller: 0, 4, 8 och C är variant 2, alla andra variant 1. Biltemas fjärrkontroll är variant 1 (uppmätt ID 3C12), och gatewayen räknar bara enligt variant 1. Portalens uträkning ger samma koder som pilight för alla fjärr-ID i variant 1. Om Biltemas mottagare skiljer på varianterna på samma sätt är inte provat, så nya koder får för säkerhets skull samma första siffra som den riktiga fjärren.

### Scheman

Under **Scheman** väljer du enhet, händelse (tänd, släck eller dimra), tidpunkt och veckodagar. Tidpunkten kan vara ett klockslag eller soluppgång och solnedgång med upp till tre timmars förskjutning. Hamnar tiden efter midnatt körs schemat nästa dygn. Soltiderna räknas ut från latitud och longitud under Inställningar.

### Automationer

Lägg först till en **sändare** under Automationer: ge den ett namn och tryck på fjärrkontrollens knapp eller utlös sensorn när gatewayen lyssnar. Håll in knappen ett par sekunder, så mäts även frekvensen. Skapa sedan en **regel** som säger vad som ska hända när sändaren slår på eller av. En knapp med På och Av är en enda sändare: lägg upp den en gång och gör en regel för Slår på och en för Slår av. Sändaren kan vara en fjärrkontroll eller sensor för Nexa eller en knapp på Biltemas fjärrkontroll 35-0136.

Exempel: när rörelsevakten i hallen slår på, tänd hallampan, bara när det är mörkt ute, och släck den igen efter fem minuter.

### Brandvarnare

**Gatewayen är ett komplement.** Den är beroende av ström, WiFi och att radiosignalen går fram, och ersätter inte att brandvarnarna hörs i hela bostaden. Koppla gärna ihop brandvarnarna med varandra enligt Biltemas anvisning. Gatewayen lyssnar bara och sänder aldrig till dem.

1. Gå till **Enheter** och välj **Lägg till brandvarnare**.
2. Håll in brandvarnarens testknapp tills den larmar. Den dyker upp överst i listan.
3. Välj den, ge den ett namn och spara.
4. Vänta en halv minut och prova testknappen igen. Nu ska larmet synas överst i portalen.

Larmet visas i alla vyer och för alla användare tills någon trycker **Kvittera**, även efter en omstart. Den röda rutan syns bara när portalen är öppen. Ställ in mejl, se nedan, för att få larmet på andra sätt. Under **Automationer** kan en brandvarnare, eller **Någon brandvarnare**, starta en regel, till exempel tända lampor. Reglerna körs en gång per larm, och igen om brandvarnaren har varit tyst i 30 sekunder.

Protokollet är uppmätt på två brandvarnare: 2-FSK på 433,30 MHz, 100 kbit/s. Samma paket upprepas var 1,5:e ms i ca 1,5 sekunder.

| Byte | Innehåll |
|---|---|
| 54 52 4E 49 | Synkord |
| 4 byte | Brandvarnarens ID |
| 1 byte | Kommando: 55 = testknapp, 11 = ihopkoppling |
| 1 byte | Kontrollsumma: ID och kommando summerade |

Vilket kommando som sänds vid riktig rök är inte uppmätt. Gatewayen räknar därför allt utom ihopkoppling som larm. Radion byter till 433,30 MHz i några millisekunder, ungefär tre gånger per sekund, och lyssnar på 433,92 MHz däremellan. Båda frekvenserna justeras efter det som är uppmätt, se [Frekvensjustering](#frekvensjustering).

Brandvarnarna har förtur före allt annat:

- Lyssningen fortsätter medan portalen används, vid WiFi-sökning, vid uppdatering och medan gatewayen ansluter till WiFi vid start. En vanlig sändning tar ca en halv sekund, och brandvarnarens varar tre gånger så länge.
- Ett Telldus-paket som redan har börjat komma in får skjuta upp en lyssning med högst 120 ms. Nästa lyssning kommer då lika mycket tidigare, så att de blir lika många per larm.
- Larmreglernas kommandon sänds före alla andra som väntar, och äldre kommandon till samma enhet stryks.
- Ett larm avbryter en pågående parning eller frekvensmätning.
- Scheman, sensorregler och fjärrkontroller kan fortfarande ändra enheten efter att larmregeln har körts.

### Mejl vid brandlarm

Under **Inställningar → Mejl vid brandlarm** anger du en Gmail-adress, ett applösenord och vem som ska få mejlen. Prova sedan med **Skicka testmejl**.

Så hämtar du ett applösenord:

1. Slå på tvåstegsverifiering på Google-kontot: <https://myaccount.google.com/signinoptions/twosv>
2. Öppna <https://myaccount.google.com/apppasswords> och logga in med samma konto.
3. Skriv ett namn, till exempel 433 Gateway, och välj **Skapa**.
4. Kopiera de 16 bokstäverna till portalen. Google visar dem bara en gång.

- Mejlet skickas direkt när larmet hörs, i bakgrunden. Ämnet är till exempel **Brandlarm - Kök**.
- Ett tryck på testknappen skickar också mejl, eftersom gatewayen inte kan skilja det från ett riktigt larm.
- Varje larm ger ett mejl. Larmar samma brandvarnare igen utan att någon har kvitterat, kommer nästa tidigast efter tio minuter.
- Går mejlet inte iväg görs nya försök, även efter en omstart. Utan internet kommer det inga mejl.
- Applösenordet sparas okrypterat i gatewayen och visas aldrig i portalen. Det kan när som helst tas bort på Google-kontot. Använd gärna ett eget Gmail-konto för gatewayen.
- Andra mejlservrar fungerar om de tar emot TLS direkt vid anslutning, oftast port 465.

### MQTT brandvarnare, till exempel Homey Pro

När en brandvarnare larmar skickar gatewayen ett MQTT-meddelande. Homey Pro kan ta emot det och starta ett flöde. Det fungerar vid sidan av larmet i portalen, mejlet och reglerna, och även för brandvarnare som bara repeatern hör.

<img src="img/mqtt.png" width="230" alt="Inställningarna för MQTT">

Du behöver en MQTT-broker i hemnätet och appen MQTT Client i Homey, ansluten till samma broker.

1. Öppna inställningarna för MQTT Client i Homey och se vilken adress, port och inloggning som används.
2. Gå till **Inställningar > MQTT brandvarnare** i gatewayens portal, tryck **Ställ in MQTT** och skriv samma uppgifter. Står det `localhost` eller `127.0.0.1` i Homey anger du Homeys egen IP-adress.
3. Skapa ett flöde i Homey. Under **När** väljer du MQTT Client och kortet som startar när ett meddelande tas emot. Skriv ämnet `433-gateway/brandlarm`.
4. Under **Då** väljer du vad som ska hända. Taggen med meddelandet innehåller brandvarnarens namn.
5. Tryck **Skicka testmeddelande** i portalen och se att flödet startar.

| | |
|---|---|
| Ämne (topic) | `433-gateway/brandlarm`, går att ändra |
| Meddelande | Brandvarnarens namn, till exempel `Kök`. Testmeddelandet är `Test från 433 Gateway` |
| QoS och retain | QoS 1, inte retain |
| Protokoll | MQTT 3.1.1 utan TLS, normalt port 1883 |

- Ett tryck på testknappen skickas också, eftersom gatewayen inte kan skilja det från ett riktigt larm.
- Varje larm ger ett meddelande. Larmar brandvarnaren igen efter 30 sekunders tystnad kommer ett nytt, även om ingen har kvitterat.
- Svarar inte brokern görs nya försök i en halvtimme, även efter en omstart, eller tills någon kvitterar.
- Att brokern har tagit emot meddelandet betyder inte att flödet i Homey har körts. Prova hela vägen med brandvarnarens testknapp.
- Uppgifterna sparas och skickas okrypterat. Ge gatewayen ett eget lösenord i brokern om det går.

### Sensorregler

Under **Automationer > Temperatur och luftfuktighet** väljer du sensor, mätvärde, gräns och vad enheten ska göra. Regeln slår till en gång när gränsen passeras. Kryssa i återgång för att göra motsatsen när värdet har vänt, till exempel på över 65 % och av under 60 %. Avståndet mellan gränserna gör att enheten inte slår av och på hela tiden.

- Styr du enheten för hand medan regeln är aktiv gäller ditt val tills gränsen passeras nästa gång.
- Är sensorn tyst i 30 minuter görs återgången ändå, så att en fläkt inte blir stående på när batteriet tar slut.
- Gatewayen får ingen kvittens från mottagaren. Låt inte en sensorregel ensam styra något där ett missat kommando är farligt, till exempel ett värmeelement utan egen termostat.

### Temperatursensorer

Två sensorer stöds:

| Sensor | Mäter | ID vid batteribyte | Varning för lågt batteri |
|---|---|---|---|
| Biltema art.nr 84-0815 | Temperatur och luftfuktighet | Nytt ID, använd **Byt ID** | Ja |
| Telldus F007TPH | Temperatur och luftfuktighet i lådan, temperatur med prob på sladd | Samma ID | Nej, sensorn sänder ingen batteristatus |

Andra sensorer med protokollen Nexus-TH och Fine Offset WH2 kan också fungera, men är inte provade.

Under **Enheter** väljer administratören **Lägg till sensor**. Listan visar de sensorer som gatewayen har hört de senaste fem minuterna, med temperatur, luftfuktighet och signalstyrka. Grannars sensorer kan också synas. Är du osäker, ta ur och sätt i batterierna: sensorn hamnar då överst i listan.

**Biltema 84-0815** slumpar ett nytt ID vid varje batteribyte. Gatewayen känner då inte igen den, och efter 15 minuter visas "Inte hörd på". Öppna sensorn, tryck **Byt ID** och välj den som hördes senast. Namnet behålls.

**Telldus F007TPH** visas som två sensorer i listan, till exempel "Telldus, kanal 3, inbyggd givare" och "Telldus, kanal 3, prob på sladd". Lägg till den du vill ha, eller båda. Kanalen, 1 till 8, ställs med mikrobrytarna i sensorn enligt tabellen på baksidan. Ändrar du kanalen får sensorn ett nytt ID, och då väljer du **Byt ID**. Har du flera F007TPH behöver de olika kanaler, annars går de inte att skilja åt.

Mätvärdena visas på **Hem** för alla användare. De sparas inte, så efter en omstart dröjer det upp till ett par minuter innan de visas igen.

#### Protokoll för Biltema 84-0815

Protokollet är uppmätt med rtl_433 (Nexus-TH): OOK på 433,92 MHz, pulser på 500 µs och mellanrum på 1000 µs för 0, 2000 µs för 1 och 4000 µs mellan paketen. Paketet är 36 bitar:

| Bitar | Innehåll |
|---|---|
| 8 | ID, slumpas vid batteribyte |
| 1 | Batteri OK |
| 1 | Används inte av gatewayen |
| 2 | Kanal (0 = kanal 1) |
| 12 | Temperatur i tiondels grader, med tecken |
| 4 | Alltid 1111 |
| 8 | Luftfuktighet i procent |

Kontrollsumma saknas. Gatewayen kräver därför två likadana paket i rad och rimliga värden.

#### Protokoll för Telldus F007TPH

Protokollet heter Fineoffset-TelldusProove i rtl_433 och är en variant av Fine Offset WH2. Tiderna är uppmätta på [rtl_433-projektets inspelningar](https://github.com/merbanan/rtl_433_tests/tree/master/tests/telldus/02): OOK på 433,92 MHz, en puls på ca 450 µs är 1 och en på ca 1400 µs är 0, med ca 1000 µs mellanrum. Paketet börjar med åtta ettor, följda av 40 bitar:

| Bitar | Innehåll |
|---|---|
| 4 | Typ, alltid 4 |
| 8 | ID: en etta, tre bitar kanal (0 = kanal 1) och fyra bitar givare (7 = i lådan, 8 = prob på sladd) |
| 1 | Minustecken |
| 11 | Temperatur i tiondels grader |
| 8 | Luftfuktighet i procent, 255 = saknas |
| 8 | Kontrollsumma, CRC-8 med polynomet 0x31 |

Eftersom paketet har en kontrollsumma räcker det att gatewayen hör det en gång.

### Frekvensjustering

Enkla sändare ligger ofta en bit från den frekvens de är märkta med. Från v1.02 mäter gatewayen därför varje sändares verkliga frekvens när du lägger till den. Det som redan var tillagt i en äldre version mäts när det hörs.

| Enhet | Så mäts den |
|---|---|
| Fjärrkontroll, Nexa eller Biltema | Håll in knappen ett par sekunder medan portalen lyssnar. Ett kort tryck på en Nexa räcker inte |
| Temperatursensor Biltema 84-0815 | Automatiskt när den sänder, ungefär en gång i minuten |
| Temperatursensor Telldus F007TPH | Mäts inte, sändningen är för kort |
| Brandvarnare | Håll in testknappen tills den larmar |
| Uttag och andra mottagare | Går inte att mäta, eftersom de inte sänder. De antas ha samma frekvens som fjärrkontrollen |

Den uppmätta frekvensen visas när du öppnar enheten, sändaren, sensorn eller brandvarnaren för att ändra den. **Mät om** glömmer värdet, och nästa sändning mäts på nytt.

- **Mottagning:** gatewayen kan inte veta vem som sänder härnäst. Radion ställs därför mitt emellan de uppmätta sändarna. När alla är uppmätta minskas bandbredden från 325 kHz till som lägst 203 kHz, vilket teoretiskt ger upp till 2 dB bättre känslighet. Är en Telldus-sensor tillagd används alltid 325 kHz, eftersom dess frekvens inte är känd.
- **Sändning:** har enheten samma kod som en uppmätt fjärrkontroll används den fjärrkontrollens frekvens. Annars används medelvärdet av de uppmätta fjärrkontrollerna i samma system, Nexa eller Biltema. Är ingen uppmätt sänder gatewayen på 433,92 MHz.
- **Nya enheter:** medan portalen lyssnar efter en ny enhet används grundfrekvensen och full bandbredd, så att även sändare som avviker hörs.
- **Brandvarnarna har förtur:** lyssningen efter dem fortsätter under en mätning, och ett larm avbryter den. Var tredje lyssning görs på 433,30 MHz även när frekvensen är justerad.

Under **Inställningar** visar **Testa mottagning** vilken frekvens och bandbredd mottagaren använder just nu.

### Användare

Under **Inställningar** lägger administratören upp användare och väljer vilka enheter var och en får styra. En vanlig användare kan tända, släcka och dimra sina enheter och byta sitt eget lösenord, men ser inga scheman, regler eller inställningar.

### Repeater

En repeater är en andra enhet med samma kretskort och samma firmware. Den fungerar som en extra antenn åt huvudenheten: det den hör skickas till huvudenheten, och det huvudenheten sänder sänds även från repeatern. Enheterna pratar med varandra över ditt WiFi, så repeatern ska stå där WiFi når men 433 MHz inte räcker till.

| | Huvudenheten | Repeatern |
|---|---|---|
| Adress | `http://433-gateway.local` | `http://433-repeater.local` |
| Portal | Som vanligt | En sida med status och inställningar för repeatern |
| Enheter, scheman, regler, larm, mejl och MQTT | Ja | Nej, allt sköts av huvudenheten |

<img src="img/repeater.png" width="230" alt="Repeaterns sida i portalen">

**Lägga till en repeater**

1. Installera samma version i båda enheterna, v1.05 eller senare.
2. Öppna huvudenheten, gå till **Inställningar > Repeater** och tryck **Lägg till repeater**. Skriv upp koden på tolv tecken, den visas bara en gång.
3. Är den andra enheten ny: anslut till dess WiFi-nät `433-Gateway`, välj ditt hemnätverk, välj **Repeater till en gateway som redan finns** och skriv koden.
4. Är den redan inställd som gateway: öppna **Inställningar > Repeater** i den, tryck **Gör den här enheten till repeater** och skriv koden. Enheter och regler som fanns i den slutar att gälla, men ligger kvar.
5. Huvudenheten visar **Ansluten** när de har hittat varandra. Båda ska vara på samma nätverk.

**Stänga av repeatern**

Tryck **Stäng av repeatern** på repeaterns sida. Enheten startar om som vanlig gateway på `http://433-gateway.local`, och enheter och regler som fanns i den innan kommer tillbaka. Innan dess letar den efter en annan enhet med det namnet på nätverket. Finns det en visas ett felmeddelande, och enheten är kvar i repeaterläge.

**Så fungerar det**

- Ett kommando sänds först från huvudenheten och sedan från repeatern, aldrig samtidigt. Det tar därför ungefär dubbelt så lång tid.
- Hör båda samma knapptryck räknas det en gång.
- **Sänd fjärrkontrollernas tryck vidare** gör att ett tryck som ena enheten hör sänds från den andra när knappen släpps. Det gäller fjärrkontroller som är tillagda som enhet eller sändare. Dimrar är undantagna, eftersom ett extra tryck kan ändra ljusstyrkan. Det går att stänga av under **Inställningar > Repeater**.
- Brandvarnare som bara repeatern hör larmar i huvudenheten som vanligt, och har förtur även i repeatern. Är WiFi nere när det larmar försöker repeatern skicka larmet i tio minuter.
- Tappar enheterna kontakten fortsätter huvudenheten på egen hand. Startsidan visar att repeatern inte svarar, och repeaterns gröna lysdiod blinkar långsamt.
- Trafiken mellan enheterna går över UDP på port 4330 och är signerad med en nyckel från koden, så ingen utan koden kan styra dem. Innehållet är inte krypterat.

## Lysdioder

| Mönster | Betydelse |
|---|---|
| Båda blinkar långsamt | Åtkomstpunkt, väntar på WiFi-inställning |
| Grön blinkar | Ansluter till WiFi |
| Röd lyser kort | Sänder |
| Grön blinkar till | Giltigt paket mottaget |
| Grön blinkar en gång i sekunden | Repeatern har ingen kontakt med huvudenheten |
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

Har du en repeater uppdaterar du båda enheterna till samma version. Repeatern uppdateras på sin egen sida, `http://433-repeater.local`.

Enheter, scheman, regler och användare finns kvar. En fil som inte är en 433 Gateway-firmware avvisas, både av portalen och av gatewayen själv.

## Versionshantering

Versionen sätts på ett ställe, `FW_VERSION` överst i `433-Gateway.ino`. Höj den vid varje ändring och lägg till en rad i versionshistoriken i samma fil. Versionen visas under Inställningar tillsammans med byggdatum och vilken version som kördes före senaste uppdateringen.

| Version | Datum | Ändringar |
|---|---|---|
| v1.0 | 2026-12-17 | Första utgåvan |
| v1.01 | 2026-12-26 | Temperatursensor Biltema 84-0815 med Byt ID och sensorregler. Brandvarnare Biltema 21-8005 med larm, kvittering, regler, mejl via Gmail och förtur före allt annat |
| v1.02 | 2026-12-27 | Frekvensjustering: mäter fjärrkontrollers, sensorers och brandvarnares frekvens, ställer in mottagaren efter dem och sänder till uttagen på fjärrkontrollens frekvens |
| v1.03 | 2026-12-27 | Temperatur- och fuktsensor Telldus F007TPH, med inbyggd givare och prob på sladd |
| v1.04 | 2026-12-27 | En lyssning efter brandvarnare som har väntat på ett Telldus-paket tas igen direkt efteråt |
| v1.05 | 2026-12-28 | Repeater för bättre räckvidd: en andra enhet hör och sänder åt huvudenheten. Rättat: Nexa-koderna sändes utan själva koden, bara med start och stopp |
| v1.06 | 2026-12-29 | Brandlarm skickas vidare med MQTT, till exempel till Homey Pro |

## Ändra webbgränssnittet

> [!IMPORTANT]
> Ändringarna från och med v1.01 är gjorda direkt i `433-Gateway/web_ui.h`. Mappen `web` och `build_web_ui.py` finns inte i repot. Bygger du om från en äldre `web/app.html` försvinner sensorerna, brandvarnarna, mejlet, MQTT, frekvensjusteringen och repeatern ur portalen.

## Kända begränsningar

- Repeatern är provad i simulering med två enheter, men inte på hårdvara. Hur mycket den förbättrar räckvidden är inte uppmätt.
- Rättningen av Nexa-sändningen i v1.05 är kontrollerad i simulering, men inte mot en riktig mottagare.
- En huvudenhet kan ha en repeater, och båda måste vara på samma WiFi-nätverk.
- Med repeater kan ett tryck på Av ungefär en sekund efter På missas, eftersom enheterna då sänder det första trycket vidare. Tryck en gång till.
- Med repeater räknas två snabba tryck på samma knapp som ett om det andra kommer medan enheterna sänder.
- Provad på en XIAO ESP32-C5: sändning, parning och inläsning av fjärrkontroller för Nexa och Biltema fungerar. XIAO ESP32-C3 är inte provad. Scheman, automationer och uppdatering via WiFi är inte provade på hårdvara.
- CC1101-registren är valda efter datablad. Räckvidden är inte uppmätt, och mottagningens AGC-värden kan behöva justeras.
- Frekvensjusteringen är provad i simulering, men inte på gatewayens egen radio. Hur mycket den påverkar räckvidden är inte uppmätt.
- Att uttagen har samma frekvens som fjärrkontrollen är ett antagande.
- Nexa självlärande och Biltema 35-0136. Äldre system med kodhjul och andra märkens protokoll stöds inte än.
- Temperatursensorn Telldus F007TPH är provad med gatewayen och fungerar. Biltema 84-0815 är bara provad mot en inspelad signal, och sensorreglerna bara i simulering.
- Brandvarnarstödet är provat mot inspelade paket, och gatewayens egen radio hör dem. Larm vid riktig rök är inte provat.
- MQTT är provat i simulering mot en riktig MQTT-broker, men inte på hårdvara eller mot Homey.
- Mejlutskicket är provat mot en simulerad mejlserver, men inte med ett riktigt Gmail-konto.
- Brandvarnare hörs inte medan gatewayen är strömlös, och inte de första sekunderna efter en omstart.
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

## Radio

Gatewayen sänder på 433,92 MHz, eller på fjärrkontrollens uppmätta frekvens i närheten, med upp till 10 dBm från CC1101-modulen. Du ansvarar själv för att sändaren uppfyller reglerna för licensfri användning där du bor. Ett egenbyggt kort är inte CE-märkt.
