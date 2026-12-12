# Användarhandbok – PSMD

**Power Switch and Measurement Device (PSMD)**

> Status: Utkast. Avsnitt markerade med `[...]` behöver fyllas i när produktens
> funktioner och beteende är fastställda.

## 1. Om denna handbok

Den här handboken beskriver hur du som användare kommer igång med och använder
**Power Switch and Measurement Device (PSMD)** – en enhet som slår på och
stänger av ansluten utrustning samt mäter spänning, ström, effekt, m.fl.

Handboken vänder sig till slutanvändare, installatörer och administratörer.

Begrepp som `Operation Mode` och `Output State` skrivs med sina engelska
mjukvarutermer.

I efterföljande text används **enheten** synonymt med PSMD.

- **Version:** [dokumentversion]
- **Gäller produktversion:** [hårdvaruversion / mjukvaruversion]
- **Senast uppdaterad:** 2026-12-12

## 2. Produktöversikt

Enheten placeras mellan vägguttaget och den utrustning du vill
styra. Den kan:

- **Slå på och stänga av** ansluten utrustning

Om enheten är uppkopplad mot Home Assistant kan du dessutom:

- **Mäta spänning och ström**
- **Följa effekt och energiförbrukning**
- **Uppdatera mjukvara i enheten**

![Smartplugadapter i modern produktillustration](images/smartplugadapter.webp)

### 2.1 Användningssätt

Enheten kan användas på två sätt:

- **Lokalt (fristående):** enheten sköter styrning (`ON`/`OFF`) på egen hand, utan
  molntjänst eller internetuppkoppling. Inga mätvärden visas och ingen data lämnar
  den lokala miljön.
- **Integrerat med Home Assistant:** om enheten ansluts till Wi-Fi och Home
  Assistant har en `Matter Server` kan enheten läggas till där. Du kan då styra
  och läsa värden via Home Assistant.

> Integrationen kräver att Home Assistant och enheten finns i samma nätverk.



### 2.2 Ingår i förpackningen

| Del | Antal | Kommentar |
|---|---|---|
| PSMD-enhet | 1 | Enhet med av/på samt mätfunktioner. Etiketten med parkopplingskoden sitter på enheten. |
| Manual | 1 | |

### 2.3 Systemkrav (mjukvara)

| Krav | Minsta | Rekommenderat |
|---|---|---|
| Användning lokalt | Ingen extra mjukvara | – |
| Home Assistant | Version 2026.12.0 med `Matter Server` 1.5.2 | Senaste version |
| Wi-Fi | [ 2,4 GHz ] | [ ] |
| Nätverk | PSMD och Home Assistant i samma nätverk | – |

## 3. Säkerhet och viktig information

Läs igenom detta innan enheten tas i bruk. Anvisningarna gäller både vid
installation och vid daglig användning.

- Enheten är avsedd för **[inomhusbruk]** och ansluts till ett jordat vägguttag.
- Anslut inte en last som överstiger **[max belastning, t.ex. 16 A / 3680 W]**.
- Täck inte över enheten och placera den inte där den kan utsättas för fukt,
  värme eller mekanisk påverkan.
- Dra alltid ur kontakten innan rengöring eller service.
- [Ytterligare säkerhetsanvisning enligt gällande standard/krav]


## 4. Komma igång

### 4.1 Packa upp och kontrollera

[Steg för att packa upp och verifiera att allt finns med.] Kontrollera att
etiketten med parkopplingskoden sitter på enheten.

### 4.2 Ansluta hårdvaran

Enheten har två anslutningar: en som ansluts till vägguttaget och en som den
utrustning du vill styra och mäta ansluts till.

1. Sätt enhetens ena anslutning (hanen) i **vägguttaget**.
2. Anslut den **utrustning** som ska styras och mätas i enhetens andra anslutning (hona).
3. Kontrollera att enheten får spänning via **vägguttaget**.

### 4.3 Använda lokalt

Enheten fungerar direkt efter anslutning och kräver ingen molntjänst. Vid första
`Power-up` startar enheten i `LOCAL`.

Kort tryck på knappen (`Short Press`) växlar utgången. `Operation Mode LED0` och
`Operation Mode LED1` visar driftläget, och `Output State LED` visar om utgången
är `ON` eller `OFF`.

### 4.4 Ansluta till Home Assistant

1. Håll knappen intryckt (`Long Press`, > 3 s) tills `Operation Mode LED1` börjar
   blinka långsamt. Enheten är nu i `PAIRING`.
2. Öppna Home Assistant, välj att lägga till en enhet via Matter och följ
   instruktionerna. Ange parkopplingskoden eller skanna QR-koden från etiketten
   på enheten.


## 5. Översikt av hårdvara och mjukvara

### 5.1 Hårdvarans delar

PSMD har två anslutningar:

- **Ingång:** ansluts till vägguttaget (hane).
- **Utgång:** den utrustning som ska styras och mätas ansluts här (hona).

På enheten finns dessutom:

- en **knapp** för lokal manövrering (`ON`/`OFF`) och ändring av `Operation Mode`.
- **`Operation Mode LED0`** och **`Operation Mode LED1`** som tillsammans visar
  `Operation Mode` och pågående aktivitet.
- **`Output State LED`** som visar om utgången är `ON` eller `OFF`.

## 6. Använda produkten

### 6.1 Driftlägen och styrning

`Operation Mode` beskriver enhetens förhållande till Home Assistant – inte om
utgången är `ON` eller `OFF`. Utgången visas separat av `Output State LED`.

**Så här växlar du driftläge**

- `Short Press` ≤ 3 s och `Long Press` > 3 s; `Press Threshold` är 3 s.
- `Short Press` växlar `Output State` i `LOCAL` och `OPERATIONAL`. I `PAIRING`
  har ett `Short Press` ingen effekt.
- `Long Press` i `LOCAL` och `OPERATIONAL` öppnar `PAIRING`. `Long Press` i
  `PAIRING` stänger parningsfönstret, fabriksåterställer enheten och går till
  `LOCAL`.
- `Output State LED` följer `Output State` oberoende av `Operation Mode`.

**`LOCAL`**

Enheten är inte parkopplad och har ingen kontakt med Home Assistant.

- **Vad du kan göra:** ett `Short Press` växlar `Output State`. Inga mätvärden
  visas.
- **Lysdioder:** `Operation Mode LED0` `On`, `Operation Mode LED1` `Off`.
- **Så kommer du hit och lämnar läget:** hit vid första `Power-up` och efter
  fabriksåterställning; `Long Press` går till `PAIRING`.

**`PAIRING`**

Parningsfönstret är öppet och enheten kan läggas till i Home Assistant.

- **Vad du kan göra:** `Short Press` har ingen effekt; utgången behåller sitt
  läge.
- **Lysdioder:** `Operation Mode LED0` `Off`, `Operation Mode LED1` `Slow Blink`.
- **Så kommer du hit och lämnar läget:** hit med `Long Press` från `LOCAL` eller
  `OPERATIONAL`. Lyckad parkoppling går till `OPERATIONAL`; `Pairing Timeout`
  (3 min) går till `OPERATIONAL` om en `Fabric` finns, annars `LOCAL`;
  `Long Press` fabriksåterställer enheten och går till `LOCAL`.

**`OPERATIONAL`**

Enheten är parkopplad och kan styras från Home Assistant.

- **Vad du kan göra:** styra utgången från Home Assistant eller med ett
  `Short Press`, och läsa mätvärden i Home Assistant.
- **Lysdioder:** `Operation Mode LED0` `Off`, `Operation Mode LED1` `On`.
- **Så kommer du hit och lämnar läget:** hit vid lyckad parkoppling och vid
  `Power-up` när enheten är parkopplad; `Long Press` går till `PAIRING`, och när
  den sista `Fabric` tas bort går enheten också till `PAIRING`.

**Tillfälliga driftlägen**

Enheten går själv in i de tillfälliga lägena och lämnar dem när aktiviteten är
klar. `IDENTIFY`, `OTA` och `OTA-MU` startar du via Home Assistant; `FEL` startar
enheten själv vid ett fel. Du behöver inte göra något på enheten.

| Driftläge | Startas av | När | `Operation Mode LED0` | `Operation Mode LED1` |
|---|---|---|---|---|
| `IDENTIFY` | du, via Home Assistant | du begär identifiering | `Fast Blink` | `Fast Blink`, i fas |
| `OTA` | du, via Home Assistant | du startar en mjukvaruuppdatering | `Slow Blink` | `Fast Blink` |
| `OTA-MU` | du, via Home Assistant | du startar en uppdatering av mätdelen | `Fast Blink` | `Slow Blink` |
| `FEL` | enheten själv | fel eller misslyckad uppdatering | `Inverted Fast Blink` | `Inverted Fast Blink` i 10 s |

`IDENTIFY`, `OTA` och `OTA-MU` återgår till föregående driftläge när aktiviteten
tar slut. `FEL` varar i 10 s och visar därefter föregående driftläges mönster.

**Lysdiodsmönster**

`Operation Mode LED0` och `Operation Mode LED1` visar tillsammans `Operation Mode`
och vad enheten gör just nu. Vid `Power-up` blinkar `Operation Mode LED1` snabbt
under 5 s (2 Hz: 0,25 s tänd / 0,25 s släckt) medan `Operation Mode LED0` visar
driftläget: `On` i `LOCAL`, `Off` i `OPERATIONAL`.

| Mönster | Betydelse |
|---|---|
| `On` | lyser utan att blinka |
| `Off` | släckt |
| `Slow Blink` | 1 s tänd / 1 s släckt |
| `Fast Blink` | 0,25 s tänd / 0,25 s släckt (2 Hz) |
| `Inverted Fast Blink` | båda blinkar snabbt med 180° fasförskjutning: den ena är tänd när den andra är släckt |

Om flera händelser infaller samtidigt gäller ordningen `FEL`, `OTA`, `OTA-MU`,
`IDENTIFY`, `Power-up` och därefter `LOCAL`/`PAIRING`/`OPERATIONAL`.

Om Home Assistant inte nås vid `Power-up` startar enheten i `OPERATIONAL` och
ansluter när kontakten kan upprättas.

### 6.2 Återstart efter strömtillslag

Efter ett strömtillslag är utgången alltid `OFF` när enheten får spänning igen
(`Power-loss Recovery`).

Vid `Power-up` startar enheten i `LOCAL` om den inte är parkopplad, annars i
`OPERATIONAL`.

### 6.3 Mätvärden

Mätvärdena läses av i Home Assistant. Följande värden kan ses i Home Assistant:

- Spänning
- Ström
- Skenbar effekt
- Aktiv effekt
- Reaktiv effekt
- Fasförskjutning
- Frekvens
- Energiförbrukning

Mätvärdena uppdateras var 5:e sekund. Ackumulerad energiförbrukning lagras i
enheten och nollställs inte vid strömavbrott.

### 6.4 Matter-parkoppling

Detta kapitel beskriver hur du ansluter PSMD till Home Assistant för första
gången. Ingen tidigare parkoppling har skett.

**På enheten:**

1. Kontrollera att enheten har ström.
2. Håll knappen intryckt (`Long Press`, > 3 s) tills `Operation Mode LED1`
   blinkar långsamt (1 s tänd / 1 s släckt). Enheten är i `PAIRING` och
   parningsfönstret är öppet.
3. Parkopplingskoden finns på etiketten på enheten: QR-koden eller den manuella
   koden.
4. Under `PAIRING` har `Short Press` ingen effekt på utgången.

**I Home Assistant:** starta parkopplingen via Matter.

**Resultat på enheten:**

- Lyckad parkoppling: enheten går till `OPERATIONAL` och `Operation Mode LED1`
  lyser (`On`).
- Misslyckad parkoppling eller `Pairing Timeout`: parningsfönstret stängs;
  `Operation Mode LED1` visar därefter mönstret för `OPERATIONAL` eller `LOCAL`.
- `Pairing Timeout`: preliminärt 3 minuter.
- `Long Press` (> 3 s) i `PAIRING` fabriksåterställer enheten och går till
  `LOCAL`.

### 6.5 Avregistrering

Du tar bort parkopplingen i Home Assistant. Det tar bort Home Assistants
`Fabric`. När den sista `Fabric` tas bort går enheten till `PAIRING` och raderar
Wi-Fi-uppgifterna. Parkopplingskoden finns på etiketten på enheten.

> **Ta bort enheten på rätt sätt.** Ta bort enheten inifrån Matter-integrationen
> i Home Assistant (Inställningar → Anslutning → Matter → Enheter), inte via
> Home Assistants allmänna enhetslista. Tas den bort på fel ställe kan en post
> bli kvar och enheten går då inte att parkoppla igen, trots att den inte syns
> bland dina enheter.

Har du lagt till enheten från Home Assistant-appen på Android är den också
registrerad i Google Home. Ta bort den även där om den ska bort helt.

[Hur du tar bort en parkoppling som skapats av en annan kontroller]

### 6.6 Fabriksåterställning

Håll knappen intryckt (`Long Press`, > 3 s) i `PAIRING`. Enheten raderar alla
`Fabric`, Wi-Fi-uppgifter och inställningar och startar i `LOCAL`.
Firmwareversionen ändras inte.

### 6.7 Identifiering

I driftläget `OPERATIONAL` kan du begära identifiering i Home Assistant. Enheten
går då till det tillfälliga driftläget `IDENTIFY`, och `Operation Mode LED0` och
`Operation Mode LED1` blinkar snabbt i fas. [Hur länge identifieringen pågår]

## 7. Uppdateringar

### 7.1 OTA

Enheten tar emot och installerar ny mjukvara trådlöst (OTA) via Home Assistant.

Home Assistant visar när en ny version finns. Du startar uppdateringen i Home
Assistant; den kräver ingen åtgärd på enheten.

Under uppdateringen är enheten i driftläget `OTA`: `Operation Mode LED0` blinkar
långsamt och `Operation Mode LED1` blinkar snabbt. Om uppdateringen misslyckas
behåller enheten den tidigare versionen och går till driftläget `FEL`.

När uppdateringen är klar startar enheten om med den nya versionen.

### 7.2 Mätdel

[Mätdelen tar emot ny mjukvara från Home Assistant via Matter BDX. Du startar
uppdateringen i Home Assistant. Under uppdateringen är enheten i driftläget
`OTA-MU`. Hur överföringen går till, verifieras och återställs är inte
fastställt.]

## 8. Underhåll och skötsel

- [Rengöring]
- [Byte av förbrukningsdelar]
- [Förvaring]

## 9. Felsökning

Börja med att kontrollera `Operation Mode LED0` och `Operation Mode LED1`: ett
snabbt blink på `Operation Mode LED1` vid `Power-up` visar att enheten får
spänning, och därefter visar paret vilket driftläge enheten är i. Om båda blinkar
snabbt i motfas (`Inverted Fast Blink`) visar det driftläget `FEL`.

| Symtom | Möjlig orsak | Åtgärd |
|---|---|---|
| Ingen av lysdioderna lyser | Enheten saknar spänning | Kontrollera att enheten sitter i vägguttaget |
| Går inte att lägga till i Home Assistant | `Matter Server` saknas eller enheten är inte i `PAIRING` | Kontrollera `Matter Server` och upprepa parkopplingen |
| Enheten går inte att lägga till trots att den är i `PAIRING` | En post från en tidigare parkoppling finns kvar i Home Assistant | Ta bort enheten via Matter-integrationen och försök igen. En fabriksåterställning tar bort enhetens parkopplingar men inte posten i Home Assistant |
| Inga mätvärden visas | Enheten är inte i `OPERATIONAL`, eller Home Assistant når den inte | Kontrollera driftläget och anslutningen till Home Assistant |
| Båda lägeslysdioderna blinkar snabbt i motfas | `FEL` eller misslyckad uppdatering | Kontrollera Home Assistant och felet i loggen; mönstret varar i 10 s |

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
| `Operation Mode` | Driftläge | `LOCAL`, `PAIRING`, `OPERATIONAL`, `IDENTIFY`, `OTA`, `OTA-MU` eller `FEL` |
| `LOCAL` | Lokalt läge | Utgångsläge vid första `Power-up`; inget parningsfönster och ingen anslutning till Home Assistant |
| `PAIRING` | Parkopplingsläge | Parningsfönster öppet, tillgänglig för Matter-`Commissioning` |
| `OPERATIONAL` | Anslutet läge | Ansluten till Home Assistant via Matter |
| `IDENTIFY` | Identifiering | Tillfälligt driftläge; båda lägeslysdioderna blinkar snabbt i fas |
| `OTA` | OTA-uppdatering | Tillfälligt driftläge under mjukvaruuppdatering |
| `OTA-MU` | Mätdelsuppdatering | Tillfälligt driftläge under uppdatering av mätdelen |
| `FEL` | Fel | Tillfälligt driftläge vid fel eller misslyckad uppdatering; `Inverted Fast Blink` i 10 s |
| `Output State` | Utgångstillstånd | `ON` eller `OFF` |
| `Short Press` / `Long Press` | Kort/långt tryck | ≤ 3 s respektive > 3 s |
| `Operation Mode LED0` / `Operation Mode LED1` | Lägeslysdiod 0 / lägeslysdiod 1 | Visar tillsammans `Operation Mode` och pågående aktivitet |
| `Output State LED` (LED2) | Utgångslysdiod | Visar utgångstillstånd |
| `Commissioning` | Idrifttagning | Matter-processen för att lägga till enheten |
| `Fabric` | Fabric | Matter-domän som enheten tillhör och som skapas av en kontroller, till exempel Home Assistant |
| `Pairing Timeout` | Parkopplingstimeout | Preliminärt 3 min; därefter `OPERATIONAL` om en `Fabric` finns, annars `LOCAL` |
| `On` | Tänd | Lysdiod som lyser utan att blinka |
| `Off` | Släckt | Lysdiod som inte lyser |
| `Slow Blink` | Långsamt blink | 1 s tänd / 1 s släckt |
| `Fast Blink` | Snabbt blink | 0,25 s tänd / 0,25 s släckt (2 Hz) |
| `Inverted Fast Blink` | Inverterat snabbt blink | Båda lägeslysdioderna blinkar snabbt med 180° fasförskjutning; visar `FEL` |
| `Power-loss Recovery` | Återstart efter strömavbrott | `Output State` sätts alltid till `OFF` |
| `Measurement` | Mätning | Kontinuerlig; värdena visas i `OPERATIONAL`, även vid `OFF` |
| `Decommissioning` | Avregistrering | Ta bort enheten från Home Assistants `Fabric`; när den sista `Fabric` tas bort går enheten till `PAIRING` |
| `Factory Reset` | Fabriksåterställning | `Long Press` i `PAIRING` raderar `Fabric`, Wi-Fi och inställningar; enheten startar i `LOCAL` |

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

[Bild på etiketten med parkopplingskoden]

Etiketten på enheten visar parkopplingskoden som QR-kod och som manuell kod.
Koden gäller bara din enhet.
