# Användarhandbok – PSMD

**Power Switch and Measurement Device (PSMD)**

> Status: Utkast. Avsnitt markerade med `[...]` behöver fyllas i när produktens
> funktioner och beteende är fastställda.

## 1. Om denna handbok

Den här handboken beskriver hur du som användare kommer igång med och använder
**[Power Switch and Measurement Device (PSMD)]** – en smart plugg som slår på och
stänger av ansluten utrustning samt mäter spänning, ström och effekt. Produkten
består av både hårdvara och mjukvara.

Handboken vänder sig till [målgrupp, t.ex. slutanvändare, installatörer och
administratörer] och förutsätter [förkunskaper, t.ex. inga särskilda
förkunskaper].

Begrepp som `Operation Mode` och `Output State` skrivs med sina engelska
mjukvarutermer.

- **Version:** [dokumentversion]
- **Gäller produktversion:** [hårdvaruversion / mjukvaruversion]
- **Senast uppdaterad:** [datum]

## 2. Produktöversikt

PSMD är en smart plugg som placeras mellan vägguttaget och den utrustning du vill
styra. Med PSMD kan du:

- **Slå på och stänga av** ansluten utrustning – lokalt eller via Home Assistant.
- **Mäta spänning och ström** i den anslutna utrustningen (värdena visas i `OPERATIONAL`).
- **Följa effekt och energiförbrukning** över tid i Home Assistant.
- **Integrera med Home Assistant** via Matter för automationer och gemensam
  styrning.

PSMD består av en hårdvaruenhet (själva pluggen) och en mjukvarudel som används
för att styra och läsa av enheten.

![Smartplugadapter i modern produktillustration](images/smartplugadapter.webp)

### 2.1 Användningssätt

PSMD kan användas på två sätt:

- **Lokalt (fristående):** pluggen sköter styrning (`ON`/`OFF`) på egen hand, utan
  molntjänst eller internetuppkoppling. Inga mätvärden visas och ingen data lämnar
  den lokala miljön.
- **Integrerat med Home Assistant:** om PSMD ansluts till Wi-Fi och du har en
  **Matter Server** i Home Assistant kan enheten läggas till där. Du kan då styra
  och läsa av PSMD tillsammans med dina övriga enheter och automationer.

> Matter-integrationen kräver att Home Assistant har en Matter Server installerad
> och att PSMD och Home Assistant finns i samma nätverk.

I `OPERATIONAL` fungerar knappen fortfarande, så lokal manövrering finns kvar
även när enheten är parkopplad.

### 2.2 Ingår i förpackningen

| Del | Antal | Kommentar |
|---|---|---|
| PSMD-enhet | 1 | Smart plugg med mätfunktion |
| [Snabbstart] | 1 | |
| [Övrigt tillbehör] | | |

### 2.3 Systemkrav (mjukvara)

| Krav | Minsta | Rekommenderat |
|---|---|---|
| Användning lokalt | Ingen extra mjukvara | – |
| Home Assistant | Version [ ] med Matter Server | Senaste version |
| Wi-Fi | [ 2,4 GHz ] | [ ] |
| Nätverk | PSMD och Home Assistant i samma nätverk | – |

## 3. Säkerhet och viktig information

Läs igenom detta innan PSMD tas i bruk. Anvisningarna gäller både vid
installation och vid daglig användning.

- PSMD är avsedd för **[inomhusbruk]** och ansluts till ett jordat vägguttag.
- Anslut inte en last som överstiger **[max belastning, t.ex. 16 A / 3680 W]**.
- Täck inte över enheten och placera den inte där den kan utsättas för fukt,
  värme eller mekanisk påverkan.
- Dra alltid ur kontakten innan rengöring eller service.
- [Ytterligare säkerhetsanvisning enligt gällande standard/krav]


## 4. Komma igång

### 4.1 Packa upp och kontrollera

[Steg för att packa upp och verifiera att allt finns med.]

### 4.2 Ansluta hårdvaran

PSMD har två anslutningar: en som ansluts till vägguttaget och en som den
utrustning du vill styra och mäta ansluts till.

1. Sätt PSMD:s ena anslutning i **vägguttaget**.
2. Anslut den **utrustning** som ska styras och mätas i PSMD:s andra anslutning.
3. Kontrollera att PSMD får spänning.

### 4.3 Använda lokalt

PSMD fungerar direkt efter anslutning och kräver ingen molntjänst. Vid första
`Power-up` startar enheten i `LOCAL`.

Prova kort tryck på knappen (`Short Press`) och kontrollera att utgången växlar.

### 4.4 Ansluta till Home Assistant via Matter

1. Håll knappen intryckt (`Long Press`, > 3 s) tills `Operation Mode LED` börjar
   blinka långsamt. Enheten är nu i `PAIRING`.
2. Öppna Home Assistant, välj att lägga till en enhet via Matter och följ
   instruktionerna i Home Assistant. Ange parkopplingskoden från PSMD.


## 5. Översikt av hårdvara och mjukvara

### 5.1 Hårdvarans delar

PSMD har två anslutningar:

- **Ingång:** ansluts till vägguttaget.
- **Utgång:** den utrustning som ska styras och mätas ansluts här.

På enheten finns dessutom:

- en **knapp** för lokal manövrering och `Operation Mode`.
- **`LED0`** och **`Operation Mode LED`** (LED1) som tillsammans visar
  `Operation Mode` och vad enheten gör just nu,
- **`Output State LED`** (LED2) som visar om utgången är `ON` eller `OFF`.

## 6. Använda produkten

### 6.1 Driftlägen och styrning (Operation Modes)

Driftläget beskriver enhetens förhållande till Home Assistant – inte om utgången
är på eller av.

| Driftläge | Beskrivning | Lämnas genom |
|---|---|---|
| **`LOCAL`** | Standardläge vid första `Power-up` och när inget parningsfönster är öppet. Ingen Home Assistant-anslutning. | `Long Press` → `PAIRING` |
| **`PAIRING`** | Ett parningsfönster är öppet: efter `Long Press`, och när sista `Fabric` tas bort. Enheten är tillgänglig för Matter-`Commissioning`. | Lyckad `Commissioning` → `OPERATIONAL`, `Pairing Timeout`/misslyckande → `OPERATIONAL` om en `Fabric` finns, annars `LOCAL`, eller `Long Press` → `LOCAL` |
| **`OPERATIONAL`** | Enheten är ansluten till en `Fabric` och kan styras via Home Assistant. Enheten startar i detta läge vid `Power-up` om den tidigare varit ansluten. | `Long Press` → `PAIRING` |

**Styrning:**

- **`LOCAL`:** ett `Short Press` på knappen växlar `Output State`.
- **`OPERATIONAL`:** utgången styrs från Home Assistant; `Short Press` växlar
  även `Output State` lokalt.
- **`PAIRING`:** `Short Press` har ingen effekt; utgången behåller aktuellt
  `Output State`.
- `Short Press` ≤ 3 s; `Long Press` > 3 s; `Press Threshold`: 3 s.
- `Output State LED` följer `Output State` oberoende av `Operation Mode`.

**`LED0` och `Operation Mode LED` (LED1):** tillsammans visar de `Operation Mode`
och vad enheten gör just nu. Vid `Power-up` blinkar LED1 snabbt i 5 s
(2 Hz: 0,25 s tänd / 0,25 s släckt) medan LED0 visar driftläget: fast sken i
`LOCAL`, släckt i `OPERATIONAL`. Därefter gäller tabellen nedan.

Mönstren i tabellen är `Solid` (fast sken), `Off` (släckt), `Fast Blink`
(0,25 s tänd / 0,25 s släckt) och `Slow Blink` (1 s tänd / 1 s släckt).

| Situation | LED0 | LED1 |
|---|---|---|
| `LOCAL` | `Solid` | `Off` |
| `PAIRING` | `Off` | `Slow Blink` |
| `OPERATIONAL` | `Off` | `Solid` |
| Identify | `Fast Blink` | `Fast Blink`, i fas med LED0 |
| OTA pågår | `Slow Blink` | `Fast Blink` |
| MU-uppdatering pågår | `Fast Blink` | `Slow Blink` |
| Fel eller misslyckad uppdatering | `Fast Blink`, 180° fasskjutet mot LED1 | `Fast Blink`, 180° fasskjutet mot LED0, i 10 s och därefter mönstret för aktuellt `Operation Mode` |

Vid fel är de två LED:arna fasskjutna 180°, det vill säga den ena är tänd när
den andra är släckt. Om flera händelser infaller samtidigt gäller ordningen fel,
OTA, MU-uppdatering, Identify, `Power-up` och därefter `Operation Mode`.
`Output State LED` visar utgången oberoende av mönstren ovan.

Beteendet vid `Power-up` i
`OPERATIONAL` när Home Assistant inte nås är ännu inte fastställt – ska
undersökas mot Matter-standarden.

### 6.2 Återstart efter strömtillslag

Efter ett strömtillslag är utgången alltid `OFF` när PSMD får spänning igen
(`Power-loss Recovery`).

### 6.3 Mätvärden

Mätvärdena läses av i Home Assistant. Följande värden kan läsas av:

- Spänning
- Ström
- Skenbar effekt
- Aktiv effekt
- Reaktiv effekt
- Fasförskjutning
- Frekvens
- Energiförbrukning

Mätvärdena uppdateras var 5:e sekund. Energiförbrukningen lagras i PSMD och nollställs inte vid strömavbrott.

### 6.4 Matter-parkoppling

Detta kapitel beskriver hur du ansluter PSMD till Home Assistant för första
gången. Ingen tidigare parkoppling har skett.

**På PSMD:**

1. Kontrollera att PSMD har ström.
2. Håll knappen intryckt (`Long Press`, > 3 s) tills `Operation Mode LED`
   blinkar långsamt (1 s tänd / 1 s släckt). Enheten är i `PAIRING` och
   parningsfönstret är öppet.
3. PSMD tillhandahåller parkopplingskoden: QR-koden eller den manuella koden.
4. Under `PAIRING` har `Short Press` ingen effekt på utgången.

**I Home Assistant:** starta parkopplingen.

**Resultat på PSMD:**

- Lyckad parkoppling: enheten går till `OPERATIONAL` och `Operation Mode LED`
  lyser fast.
- Misslyckad parkoppling eller `Pairing Timeout`: parningsfönstret stängs;
  `Operation Mode LED` visar därefter `OPERATIONAL` eller `LOCAL`.
- `Pairing Timeout`: preliminärt 3 minuter.
- Avbryt `PAIRING` med `Long Press` (> 3 s): parningsfönstret stängs och
  enheten går tillbaka till `LOCAL`.

### 6.5 Avregistrering

En befintlig parkoppling kan tas bort från PSMD. Metoden är inte fastställd.

## 7. Uppdateringar

### 7.1 OTA

PSMD tar emot och installerar ny mjukvara trådlöst (OTA) via Home Assistant.
Home Assistant visar när en ny version finns och startar uppdateringen; den
kräver ingen åtgärd på enheten. Under uppdateringen visar lägeslysdioderna att
en uppdatering pågår. Om uppdateringen misslyckas behåller PSMD den tidigare
versionen och visar att uppdateringen misslyckades. När uppdateringen är klar
startar enheten om med den nya versionen.

### 7.2 MCU

[Mätdelens mikrokontroller (MCU) tar emot ny mjukvara från Home Assistant via
Matter BDX. Hur överföringen startas, verifieras och återställs är inte
fastställt.]

## 8. Underhåll och skötsel

- [Rengöring]
- [Byte av förbrukningsdelar]
- [Förvaring]

## 9. Felsökning

Börja med att kontrollera `LED0` och `Operation Mode LED` (LED1): ett snabbt
blink på LED1 vid `Power-up` visar att enheten får spänning, och därefter visar
paret vilket driftläge enheten är i. Om båda blinkar snabbt i motfas visar det
ett fel eller en misslyckad uppdatering.

| Symtom | Möjlig orsak | Åtgärd |
|---|---|---|
| Ingen av lysdioderna lyser | PSMD saknar spänning | Kontrollera att PSMD sitter i vägguttaget |
| Går inte att lägga till i Home Assistant | Matter Server saknas eller PSMD är inte i `PAIRING` | Kontrollera Matter Server och upprepa parkopplingen |
| Inga mätvärden visas | Enheten är inte i `OPERATIONAL`, eller Home Assistant når den inte | Kontrollera driftläget och anslutningen till Home Assistant |
| Båda lägeslysdioderna blinkar snabbt i motfas | Fel eller misslyckad uppdatering | Kontrollera Home Assistant och felet i loggen; mönstret varar i 10 s |
| [ ] | [ ] | [ ] |

## 10. Support och kontakt

- **Webb:** [ ]
- **E-post:** [ ]
- **Telefon:** [ ]
- **Öppettider:** [ ]

## 11. Ordlista

Termerna är engelska eftersom de används oförändrade i programvara och
dokumentation.

| Term (EN) | Svenska | Kort förklaring |
|---|---|---|
| `Operation Mode` | Driftläge | `LOCAL`, `PAIRING` eller `OPERATIONAL` |
| `LOCAL` | Lokalt läge | Standardläge, inget parningsfönster och ingen anslutning till Home Assistant |
| `PAIRING` | Parkopplingsläge | Parningsfönster öppet, tillgänglig för Matter-`Commissioning` |
| `OPERATIONAL` | Anslutet läge | Ansluten till Home Assistant via Matter |
| `Output State` | Utgångstillstånd | `ON` eller `OFF` |
| `Short Press` / `Long Press` | Kort/långt tryck | ≤ 3 s respektive > 3 s |
| `LED0` / `Operation Mode LED` (LED1) | Lägeslysdiod 0 / lägeslysdiod 1 | Visar tillsammans `Operation Mode` och pågående aktivitet |
| `Output State LED` (LED2) | Utgångslysdiod | Visar utgångstillstånd |
| `Commissioning` | Idrifttagning | Matter-processen för att lägga till enheten |
| `Pairing Timeout` | Parkopplingstimeout | Preliminärt 3 min, sedan återgång till `LOCAL` |
| `Slow Blink` | Långsamt blink | 1 s tänd / 1 s släckt |
| `Fast Blink` | Snabbt blink | 0,25 s tänd / 0,25 s släckt (2 Hz) |
| `Inverted Fast Blink` | Inverterat snabbt blink | Båda lägeslysdioderna blinkar snabbt med 180° fasförskjutning; visar fel |
| `Power-loss Recovery` | Återstart efter strömavbrott | `Output State` sätts alltid till `OFF` |
| `Measurement` | Mätning | Kontinuerlig; värdena visas i `OPERATIONAL`, även vid `OFF` |
| `Decommissioning` | Avregistrering | Lämna `PAIRING`/`Fabric`; metod ska undersökas |

## 12. Tekniska data

| Egenskap | Värde |
|---|---|
| [Mått/vikt] | [ ] |
| [Strömförsörjning] | [ ] |
| [Anslutningar] | [ ] |
| [Miljö/Drifttemperatur] | [ ] |
| Mätvärden: områden och enheter | [ ] |

> Mätområden, upplösning och enheter för mätvärdena är inte fastställda.

### 12.1 Parkopplingskod

![QR-kod för parkoppling](images/qr-pairing-example.png)

*Exempel: QR-koden som utvecklingskortet skriver i loggen när `PAIRING` öppnas
(`MT:Y.K9042C00KA0648G00`, manuell kod `34970112332`). [Var koden för en färdig
enhet finns]*
