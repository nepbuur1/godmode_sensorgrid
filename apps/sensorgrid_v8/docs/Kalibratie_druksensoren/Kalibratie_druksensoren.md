# Kalibratie van de druksensoren: van ruwe waarde naar gram

Dit document beschrijft hoe het meetsysteem sensorgrid_v8 er op dit moment voor zorgt dat de ruwe waarde van een druksensor bij de patiënt wordt weergegeven als een kracht in gram. Elke bewerkingsstap komt aan bod, met de getallen van een echte kalibratie-opname als voorbeeld.

- **Stand:** de software van 15 december 2026.
- **Let op de traphoogte:** sinds 15 december 2026 is de krachttrap ongeveer 1,5 kg hoog, met treden van ongeveer 300 g. De voorbeeldopname en de testopnames in dit document zijn van juni 2026 en hebben nog trappen van ongeveer 2,7 kg. Wat er veranderd is, staat in [hoofdstuk 3](#traphoogte).
- **Voor wie:** onderzoekers die de kalibratie moeten kunnen uitleggen of beoordelen, bijvoorbeeld voor de ethische commissie. Kennis van de programmacode is niet nodig.
- **Bediening:** hoe u de stappen op de website uitvoert, staat in de [handleiding voor de Onderzoeker](../UserManual_onderzoeker/UserManual_onderzoeker.md). Dit document legt uit wat er daarbij gerekend wordt.

## Inhoud

- [De keten in het kort](#kort)
- [Antwoorden voor de ethische commissie](#antwoorden)
  - [Welke functie wordt er gefit?](#functie)
  - [Welke fouten worden gecompenseerd?](#fouten)
  - [Wat ontbreekt er nog in de lijst?](#ontbreekt)
- [1. De signalen](#signalen)
- [2. De referentie: de loadcell](#loadcell)
- [3. De kalibratie-opname: een trap van elf treden](#opname)
- [4. Van opname naar knopen](#analyse)
  - [Stap 1: de kracht per meting](#stap-kracht)
  - [Stap 2: de trap van één druksensor vinden](#stap-trap)
  - [Stap 3: het nulpunt van de trap](#stap-nulpunt)
  - [Stap 4: de treden vinden](#stap-treden)
  - [Stap 5: één waarde per trede en het beleid bij uitschieters](#stap-mediaan)
  - [Stap 6: de controles](#stap-controles)
  - [Stap 7: heenweg en terugweg middelen tot zes knopen](#stap-knopen)
  - [Stap 8: opslaan](#stap-opslaan)
- [5. Bij de patiënt: van ruwe waarde naar gram](#patient)
- [6. Wat de testopnames laten zien](#testopnames)
- [Bijlage A: alle instelwaarden](#bijlage-a)
- [Bijlage B: waar het in de code staat](#bijlage-b)

<a id="kort"></a>
## De keten in het kort

De omrekening van ruwe waarde naar gram rust op drie schakels. Elke schakel gebruikt de vorige als referentie.

![De drie schakels: de loadcell als referentie, de kalibratie van het sensorgrid en de meting bij de patiënt](img/01_overzicht_keten.png)

1. **De loadcell** wordt met een bekend gewicht gekalibreerd. Daarna geeft hij de kracht in gram.
2. **Het sensorgrid** wordt tegen die loadcell gekalibreerd. Een aangepaste 3D-printer drukt op één druksensor tegelijk met een trap van oplopende en aflopende krachten. Uit die opname berekent de website per druksensor zes punten, de **knopen**: bij welke ruwe waarde hoort welke kracht.
3. **Bij de patiënt** meet de website eerst het nulpunt van elke druksensor (onbelast). Elke ruwe waarde wordt daarna omgerekend door lineair te interpoleren tussen de knopen van die druksensor.

De belangrijkste eigenschappen:

- **Elke druksensor heeft zijn eigen curve.** Een sensorgrid heeft 128 druksensoren, dus 128 curves van elk zes knopen.
- **Er wordt niets gefit.** De curve loopt precies door de gemeten punten.
- **De uitkomst is een kracht in gram** (gram-kracht; 1000 g komt overeen met 9,81 N), geen druk.
- **Afkeuren in plaats van repareren.** Een trap die niet aan de eisen voldoet, levert geen kalibratie op. Die druksensor houdt de kalibratie die hij had.

<a id="antwoorden"></a>
## Antwoorden voor de ethische commissie

<a id="functie"></a>
### Welke functie wordt er gefit?

Geen polynoom, en strikt genomen ook geen fit. De kalibratie is een **stuksgewijs lineaire interpolatie** (in het Engels: piecewise linear) door zes gemeten punten per druksensor.

- **Zes knopen:** het nulpunt en vijf krachtniveaus, ongeveer 0, 300, 600, 900, 1200 en 1500 g. In de voorbeeldopname, met een hogere trap, zijn ze ongeveer 0, 530, 1050, 1580, 2130 en 2660 g.
- **Vijf rechte lijnstukken** verbinden de knopen. Binnen elk lijnstuk is het verband lineair (eerste orde).
- **Buiten de knopen** wordt het eerste of het laatste lijnstuk rechtdoor getrokken.
- **Geen kleinste-kwadraten.** Elke knoop is rechtstreeks een gemeten waarde: de mediaan van de metingen op een krachtniveau, gemiddeld over de heenweg en de terugweg.

Wie het in één zin wil opschrijven: *per druksensor een lineaire spline met zes knopen (vijf segmenten), bepaald uit een krachttrap van 0 tot ongeveer 1,5 kg en terug*. Zie [figuur 10](#fig10).

<a id="fouten"></a>
### Welke fouten worden gecompenseerd?

| Fout | Gecompenseerd? | Hoe | Wat overblijft |
|---|---|---|---|
| **Offset** (nulpuntfout) | Ja | Per druksensor: het nulpunt is de eerste knoop van de curve, en vóór elke opname wordt het nulpunt opnieuw gemeten (Meting Voorbereiden) en de curve ernaartoe verschoven. Loadcell: Tare vóór elke opname, en per trap nog eens een eigen nulstelling. | Een nulpunt dat tijdens de opname verloopt. Een voorbereiding waarbij het sensorgrid niet onbelast was; de website waarschuwt als het nulpunt meer dan 150 g afwijkt van dat tijdens de kalibratie. |
| **Gain** (gevoeligheid) | Ja | Per druksensor volgt de gevoeligheid uit zijn eigen knopen. De schaal van de loadcell volgt uit het bekende gewicht. | Een gevoeligheid die na de kalibratie verandert, wordt pas bij een nieuwe kalibratie gecorrigeerd. Een fout in het bekende gewicht werkt één op één door in alle grammen. |
| **Non-linearity** | Ja, stuksgewijs | Zes knopen, vijf lijnstukken per druksensor. In het voorbeeld loopt de gevoeligheid terug van 0,064 naar 0,050 g per ruwe eenheid; de lijnstukken volgen dat. | De kromming tussen twee knopen (ongeveer 300 g uit elkaar, in het voorbeeld 530 g). Boven de hoogste knoop wordt lineair doorgetrokken. De loadcell zelf wordt als lineair beschouwd. |
| **Static drift** | Deels | Nulpuntdrift tussen kalibratie en meting: ja, door het nulpunt vóór elke opname te meten. Nulpuntdrift van de loadcell tijdens de kalibratie-opname: ja, per trap. | Drift tijdens een opname (kruip onder constante belasting) en drift van de gevoeligheid: nee. De website dwingt geen maximale leeftijd af voor de kalibratie van de druksensoren; alleen voor de loadcell vraagt ze het na als de kalibratie ouder is dan een dag. |
| **Hysteresis** | Nee, wel gemiddeld | De curve is het gemiddelde van de heenweg (kracht loopt op) en de terugweg (kracht loopt af). De fout wordt daardoor verdeeld over beide richtingen in plaats van eenzijdig. | De hysterese zelf blijft als onzekerheid: ongeveer de halve breedte van de lus naar boven of naar beneden. Zie [hoofdstuk 6](#testopnames). |
| **Repeatability** | Nee | Een toevallige fout is niet te compenseren. Ze wordt wel beperkt: de mediaan per trede, het nulpunt als gemiddelde over 1 s, en controles die een onrustige trap afkeuren. | De spreiding tussen herhaalde metingen. Zie [hoofdstuk 6](#testopnames). |

<a id="ontbreekt"></a>
### Wat ontbreekt er nog in de lijst?

Deze punten staan niet in de lijst en worden door de kalibratie niet of maar deels afgedekt. Het zijn kandidaten om in het document voor de commissie te benoemen.

- **Onzekerheid van de referentie.** De hele keten hangt aan het bekende gewicht waarmee de loadcell is gekalibreerd. In de huidige werkwijze is dat de aflezing van een keukenweegschaal, op één punt (bijvoorbeeld 500 of 1000 g). De nauwkeurigheid van die weegschaal en de lineariteit van de loadcell zijn daarmee de ondergrens voor alles wat volgt.
- **Kruip.** Onder een constante kracht loopt de sensorwaarde nog even door, en na het ontlasten zakt ze langzaam terug ([figuur 5](#fig5) en [figuur 7](#fig7) laten het zien). Een trede duurt ongeveer tien seconden; een patiëntmeting kan langer duren.
- **Temperatuur.** Een nulpunt dat met de temperatuur verschuift, wordt door Meting Voorbereiden opgevangen. Een gevoeligheid die met de temperatuur verandert niet.
- **Manier van belasten.** De kalibratie drukt met één stempel op één druksensor, op een vlak liggend sensorgrid. In een brace is de belasting verdeeld over meerdere druksensoren en ligt het sensorgrid gekromd. Overspraak tussen naburige druksensoren en het effect van de kromming op de gevoeligheid worden niet gekalibreerd.
- **Kracht, geen druk.** De uitkomst is gram per druksensor. Voor een druk is ook het oppervlak nodig waarover de kracht werkt.
- **Meetbereik.** De knopen lopen tot ongeveer 1,5 kg (in de voorbeeldopname 2,7 kg). Daarboven wordt doorgetrokken; [hoofdstuk 3](#traphoogte) geeft een indruk van de fout. De ruwe waarde kan niet hoger worden dan 65535; in de voorbeeldopname zit de hoogste trede daar al dicht bij (tot 59519).
- **Resolutie en ruis.** Eén ruwe eenheid is in het voorbeeld 0,05 tot 0,06 g. De ruis is in de praktijk groter dan de resolutie.
- **Dynamisch gedrag.** Er komen ongeveer tien metingen per seconde binnen, en zowel het sensorbord als de weergave vlakken de waarde af. Snelle veranderingen worden daardoor afgezwakt en iets vertraagd getoond.
- **Niet-gekalibreerde druksensoren.** Een druksensor zonder knopen toont 0 g. Een druksensor waarvan de laatste kalibratie is afgekeurd, werkt met een oudere. De knop kalibratie_check laat per druksensor zien hoe recent zijn kalibratie is.

<a id="signalen"></a>
## 1. De signalen

Het meetsysteem werkt met twee soorten ruwe signalen.

| Signaal | Wat het is | Bereik |
|---|---|---|
| Ruwe sensorwaarde | De uitlezing van één druksensor. Het sensorbord meet 128 druksensoren (8 bij 16) met 24-bits AD-omzetters en brengt elke waarde terug tot een geheel getal. | 0 tot 65535 |
| Ruwe loadcellwaarde | De uitlezing van de loadcell (krachtopnemer) via een HX711-versterker. | 24 bits, met teken |

- **Een meting (frame)** is één uitlezing van alle 128 druksensoren en de loadcell. De website haalt ongeveer tien frames per seconde op.
- **Filter op het sensorbord.** Het sensorbord vlakt elke ruwe sensorwaarde licht af: de nieuwe waarde telt voor de helft mee, de vorige uitkomst voor de andere helft.
- **Opnames bewaren de ruwe waarden.** Een opname bevat per frame de ruwe sensorwaarden en de ruwe loadcellwaarde, en aan het eind de gegevens om ze om te rekenen (knopen, nulpunten, tarra en schaal van de loadcell). De grammen zijn dus achteraf opnieuw te berekenen.
- **Druksensor of cirkel.** Op de website is elke druksensor een cirkel; in de code heet een sensorgrid een module.

<a id="loadcell"></a>
## 2. De referentie: de loadcell

De loadcell is de referentie voor de kracht. Hij wordt met twee punten gekalibreerd, op de pagina Grid Kalibreren:

1. **Tare:** de loadcell is onbelast. De ruwe waarde van dat moment wordt het nulpunt (de tarra).
2. **Calibrate:** op de loadcell drukt een bekend gewicht. Uit het verschil met de tarra volgt de schaal: het aantal ruwe eenheden per gram.

Daarna geldt voor elke meting:

```
kracht (g) = (ruwe loadcellwaarde − tarra) / schaal
```

![De loadcell: een rechte lijn door het nulpunt en het punt van het bekende gewicht](img/02_loadcell_tweepunts.png)

*Figuur 2. De loadcell-kalibratie van de voorbeeldopname: tarra 9588, bekend gewicht 1019 g, schaal −265,2 ruwe eenheden per gram. De schaal is negatief omdat de ruwe waarde van deze loadcell daalt als de kracht toeneemt.*

- **Mediaan van één seconde.** Tare en Calibrate gebruiken niet één meting, maar de mediaan van de laatste tien (ongeveer één seconde). Een toevallige verstoring op het moment van klikken komt zo niet in de kalibratie.
- **Lineair.** Twee punten leggen een rechte lijn vast. Een eventuele niet-lineariteit van de loadcell wordt niet gecorrigeerd.
- **Het bekende gewicht** is in de huidige werkwijze de aflezing van een keukenweegschaal waar de printkop op drukt.
- **Bewaking.** Een opname kan pas beginnen als de loadcell gekalibreerd is. Is de laatste Calibrate ouder dan een dag, dan vraagt de website eerst of dat acceptabel is.
- **Twee kalibraties.** De loadcell op de 3D-printer en een loadcell bij een patiëntmeting hebben elk hun eigen kalibratie. Voor de grammen van de druksensoren telt alleen de eerste.

![Het venster van de loadcell na Calibrate met 500 g](img/scherm_loadcell_na_calibrate.png)

<a id="opname"></a>
## 3. De kalibratie-opname: een trap van elf treden

Het sensorgrid ligt vast op een aangepaste 3D-printer. De printkop drukt via een veer en de loadcell op één druksensor. Door de hoogte van de printkop in stappen te veranderen, verandert de kracht in stappen. Zo ontstaat per druksensor een **trap van elf treden**:

| Trede | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Wat | onbelast | op | op | op | op | top | neer | neer | neer | neer | onbelast |
| Kracht in het voorbeeld (g) | 0 | 538 | 1069 | 1605 | 2141 | 2659 | 2113 | 1556 | 1039 | 524 | 0 |

Daarna gaat de printer naar de volgende druksensor. De website neemt alles op in één opname.

<a id="traphoogte"></a>
**De hoogte van de trap.** De trap is ongeveer 1500 g hoog, met treden van ongeveer 300 g. Tot 15 december 2026 was dat ongeveer 2500 g met treden van ongeveer 500 g; de voorbeeldopname is van vóór die datum. Er zijn twee dingen veranderd:

- **De grens waarmee de website treden uit elkaar houdt** ([stap 4](#stap-treden)) ging van 200 naar 120 g. Dat is in beide gevallen 40% van een trede.
- **De hoogte van de trap wordt nu gecontroleerd.** Een trap lager dan 1200 g of hoger dan 1800 g wordt afgekeurd (code H7, [stap 6](#stap-controles)). Dat is 1500 g met een marge van 20%. De marge vangt gewone verschillen op: in de testopnames van 2026 lagen 102 van de 103 goedgekeurde trappen binnen 20% van de middelste waarde.

De andere eisen rekenen met de gemeten trede en schalen vanzelf mee.

- **Een fout in de kalibratie van de loadcell valt hierdoor eerder op.** Is bij Calibrate een verkeerd gewicht ingevuld, dan zijn alle krachten met dezelfde factor fout. De andere eisen zijn relatief en merken dat niet. Wijkt de gemeten hoogte daardoor meer dan ongeveer 20% af, dan wordt de trap nu afgekeurd. Een kleinere fout blijft onopgemerkt.
- **Opnames van vóór 15 december 2026 worden niet meer goedgekeurd.** Hun trappen zijn te hoog. Kalibraties die er al mee gemaakt zijn, blijven werken.
- **Boven 1,5 kg is de uitkomst een schatting.** De website trekt daar het laatste lijnstuk door. Ter indicatie: van 103 goedgekeurde trappen uit de testopnames zijn alleen de knopen tot ongeveer 1,5 kg gebruikt om de kracht op de top (ongeveer 2,6 kg) te berekenen. Bij 80% van de trappen lag de uitkomst tussen 6% te laag en 5% te hoog, in de uitersten 23% te laag en 13% te hoog.

![Eén kalibratie-opname: boven de kracht van de loadcell, onder de ruwe waarden van de zes druksensoren](img/03_opname_zes_trappen.png)

*Figuur 3. De voorbeeldopname (22 juni 2026, een testgrid met zes aangesloten druksensoren). Boven de kracht van de loadcell, onder de ruwe sensorwaarden. Elke trap hoort bij een andere druksensor. Druksensor 117 is in dit document het doorlopende voorbeeld.*

Een trap duurt in deze opname ongeveer anderhalve minuut, een trede ongeveer tien seconden. Op de website ziet dezelfde soort opname er zo uit:

![De grafiek op de pagina Grid Kalibreren: in groen de kracht, in blauw de druksensor](img/scherm_krachttrap_website.png)

*Figuur 3b. De grafiek van de website (schermafbeelding uit de handleiding): in groen de kracht van de loadcell, in blauw de geselecteerde druksensor.*

Vóór de opname klikt de onderzoeker op **Meting Voorbereiden**, met sensorgrid en loadcell onbelast. Dat meet onder meer de tarra van de loadcell opnieuw.

<a id="analyse"></a>
## 4. Van opname naar knopen

De knop **Herkalibreer druksensoren** rekent de opname om naar knopen. De berekening loopt voor elke druksensor apart, in acht stappen. Alle grenswaarden staan in [bijlage A](#bijlage-a).

<a id="stap-kracht"></a>
### Stap 1: de kracht per meting

Voor elke meting wordt de kracht berekend met de formule van [hoofdstuk 2](#loadcell), met de tarra en de schaal die bij de opname zijn bewaard. Deze kracht is ongefilterd.

<a id="stap-trap"></a>
### Stap 2: de trap van één druksensor vinden

In de opname staan de trappen van alle druksensoren achter elkaar. De website zoekt voor elke druksensor het stuk waarin op hem gedrukt is.

1. **Is er op deze druksensor gedrukt?** De ruwe waarde wordt eerst ontdaan van losse pieken (mediaan van 5 metingen). Het rustniveau is de waarde waar 5% van de metingen onder ligt. Stijgt de druksensor nergens meer dan 500 ruwe eenheden boven dat rustniveau, dan is hij "niet belast" (code H1) en gebeurt er verder niets met hem.
2. **De kern van de trap** loopt van de eerste tot de laatste meting waarin de druksensor boven een drempel komt: het rustniveau plus 5% van zijn grootste uitslag.
3. **Uitbreiden tot het dal in de kracht.** De eerste en de laatste trede (onbelast) vallen buiten die kern. Daarom loopt de website vanaf de kern naar buiten zolang de kracht van de loadcell daalt, tot het laagste punt: het dal tussen twee trappen. Voor deze stap wordt de kracht licht afgevlakt.
4. **Randcorrectie.** Is de druksensor in dat dal nog niet terug onder 2% van zijn uitslag, dan schuift de grens nog maximaal 60 metingen op.

![Het begin en het einde van de trap van druksensor 117](img/04_episode_detectie.png)

*Figuur 4. Begin en einde van de trap van druksensor 117. Boven de ruwe sensorwaarde met de drempel van 5% (oranje streepjes) en de eerste en laatste meting daarboven (oranje lijn). Onder de kracht. De zwarte lijn is de uiteindelijke grens: het dal in de kracht. Het grijze vlak is de trap die wordt uitgeknipt.*

In het voorbeeld loopt de trap van meting 1844 tot en met 2761: 918 metingen.

Het uitgeknipte stuk krijgt tot slot **vijftig kopieën van zijn eerste meting ervoor en vijftig kopieën van zijn laatste meting erachter**. Dat geeft de volgende stappen aan beide kanten een vlak stuk "onbelast", ook als de printer tussen twee trappen maar kort loslaat.

<a id="stap-nulpunt"></a>
### Stap 3: het nulpunt van de trap

De laagste trede van de trap wordt per definitie 0 g. Dat gaat zo:

1. De website zoekt de treden in de kracht (zoals in [stap 4](#stap-treden)) en neemt de eerste en de laatste: de twee nul-treden.
2. Van elke nul-trede neemt ze de mediaan van de kracht en de mediaan van de ruwe sensorwaarde.
3. **Het nulpunt van de kracht** is het gemiddelde van de twee kracht-medianen. Het wordt van alle krachten van deze trap afgetrokken.
4. **Het nulpunt van de druksensor** is het gemiddelde van de twee sensor-medianen. Dat wordt de ruwe waarde van knoop 0.

De laatste nul-trede telt alleen mee als haar kracht minder dan 120 g van de eerste afligt.

<a id="fig5"></a>
![De nul-treden aan het begin en het einde van de trap](img/05_nultrede_tarra.png)

*Figuur 5. De nul-treden van druksensor 117. De loadcell gaf onbelast −6,4 g vóór de trap en −10,4 g erna; het gemiddelde, −8,4 g, wordt 0 g. De druksensor gaf 3 en 26 ruw; het gemiddelde, 14,5, is het nulpunt van zijn curve.*

Wat dit betekent:

- **De tarra van de loadcell doet er voor de knopen niet toe.** Stond de loadcell onbelast niet precies op 0 g (hier −8,4 g), dan wordt dat per trap weggenomen. Ook een nulpunt dat tijdens een lange opname langzaam verloopt, wordt zo per trap gecorrigeerd. Alleen de schaal van de loadcell bepaalt de grammen.
- **De nul-trede bestaat uit de kopieën van stap 2.** Die zijn volkomen vlak en worden daarom als nul-trede gekozen. In 67 van de 68 goedgekeurde trappen uit de testopnames van juni 2026 bestaan beide nul-treden zelfs alleen uit kopieën. De mediaan is dan gelijk aan de waarde van één meting: die in het dal vóór de trap, en die in het dal erna. Het nulpunt rust dus op twee losse metingen, niet op een gemiddelde over een rustperiode.
- **De druksensor is na het ontlasten niet meteen terug op nul.** Rechtsonder in de figuur staat de sensorwaarde na de trap nog even rond 130 ruw (ongeveer 8 g) voordat ze verder zakt.

<a id="stap-treden"></a>
### Stap 4: de treden vinden

De treden worden gezocht in de kracht van de loadcell, niet in de sensorwaarde. De loadcell is de referentie en heeft de minste ruis.

1. **Gladstrijken.** De kracht wordt gladgestreken met een Hamming-venster van 50 metingen (ongeveer 5 seconden). Dit dient alleen om vlakke stukken te vinden.
2. **Helling.** Per meting wordt de helling van die gladde lijn berekend: het verschil tussen de volgende en de vorige meting, gedeeld door twee.
3. **De 40% vlakste metingen.** De metingen worden gesorteerd op helling. De 40% met de kleinste helling blijven over. De overgangen tussen de treden vallen zo af, en meestal ook het begin van een trede, waar de kracht nog nazakt.
4. **Indelen in treden.** De overgebleven metingen worden in tijdsvolgorde doorlopen. Verschilt de gladgestreken kracht 120 g of meer van die van de vorige overgebleven meting, dan begint een nieuwe trede.

![Het vinden van de treden: kracht, helling en sensorwaarde](img/06_treden_detectie.png)

*Figuur 6. De trap van druksensor 117. Boven: de kracht per meting (dun), gladgestreken (dik) en de mediaan per trede (zwart). Midden: de helling op een logaritmische schaal; de oranje punten zijn de 40% vlakste metingen. Onder: de ruwe sensorwaarde met de mediaan over dezelfde metingen. De grijze banen zijn de elf treden.*

De grens van 40% is relatief: bij deze trap komt ze uit op een helling van 0,15 g per meting. De eis van 120 g legt vast dat twee opeenvolgende krachtniveaus minstens 120 g uit elkaar moeten liggen. Dat is 40% van een trede van 300 g. De figuren in dit document zijn getekend met de vroegere grens van 200 g; voor deze trap is de uitkomst gelijk.

<a id="stap-mediaan"></a>
### Stap 5: één waarde per trede en het beleid bij uitschieters

Elke trede levert twee getallen:

- **de kracht:** de mediaan van de (ongefilterde) kracht over de metingen van die trede;
- **de sensorwaarde:** de mediaan van de ruwe sensorwaarde over precies dezelfde metingen.

De mediaan is de middelste waarde. Anders dan een gemiddelde verandert ze niet door een enkele uitschieter. Uitschieters worden op drie manieren opgevangen:

1. **Ze tellen meestal niet mee.** Een uitschieter in de kracht geeft een helling in de gladgestreken lijn. De metingen eromheen horen dan niet bij de 40% vlakste.
2. **Tellen ze toch mee, dan negeert de mediaan ze.**
3. **Blijft de trede onrustig of klopt de trap niet meer, dan wordt de druksensor afgekeurd** ([stap 6](#stap-controles)). Er wordt niets weggepoetst of geschat.

<a id="fig7"></a>
![Trede 2 van druksensor 117 met een uitschieter in de kracht](img/07_mediaan_binnen_trede.png)

*Figuur 7. Trede 2 van druksensor 117. De loadcell gaf hier twee metingen lang een storing (45 g in plaats van ongeveer 1070 g). De metingen rond de storing tellen niet mee (open rondjes); 17 van de 55 metingen blijven over (dichte rondjes). De mediaan is 1068,7 g en de trede is goedgekeurd. Onder: de sensorwaarde loopt aan het begin van de trede nog op; de mediaan komt vooral uit de metingen aan het eind.*

<a id="stap-controles"></a>
### Stap 6: de controles

Een druksensor krijgt alleen nieuwe knopen als zijn trap alle controles doorstaat. De grenzen zijn relatief: ze zijn een vijfde (20%) van de gemiddelde stap tussen twee treden. In het voorbeeld is die stap 532 g voor de kracht en 10708 ruwe eenheden voor de druksensor. Bij een trap van 1500 g is de krachtstap 300 g en de grens voor de kracht dus 60 g.

| Code | Eis | Grens in het voorbeeld |
|---|---|---|
| H1 | Er is op de druksensor gedrukt: zijn uitslag is minstens 500 ruwe eenheden. | uitslag 53891 |
| H2 | Er zijn precies elf treden gevonden. | 11 |
| H3 | De kracht stijgt bij elke trede van 0 tot 5 en daalt bij elke trede van 5 tot 10. | |
| H4 | Symmetrie: een trede op de heenweg en dezelfde trede op de terugweg verschillen niet meer dan 20% van de gemiddelde krachtstap. | hoogstens 106 g |
| H5 | Rust: binnen elke trede ligt 80% van de metingen (van het 10e tot het 90e percentiel) dichter bij elkaar dan 20% van de gemiddelde stap. Dit geldt voor de kracht en voor de sensorwaarde. | 106 g en 2142 ruw |
| H6 | De zes knopen zijn te onderscheiden: de kracht loopt bij elke knoop op, de ruwe waarde neemt per knoop minstens 20% van de gemiddelde sensorstap toe, en de knopen beslaan samen minstens 500 ruwe eenheden. | 2142 ruw per knoop |
| H7 | De trap is 1200 tot 1800 g hoog: de kracht op de top (trede 5) boven het nulpunt. | 2659 g; deze eis bestond nog niet |

H5 kijkt naar alle metingen tussen het begin en het einde van de trede, ook naar de metingen die bij de mediaan niet meetellen.

![Twee afgekeurde trappen](img/08_controles_afkeur.png)

*Figuur 8. Twee trappen uit de testopnames die zijn afgekeurd. Links schommelt de sensorwaarde op trede 3 te veel (H5: 944 ruwe eenheden, toegestaan 553). Rechts viel een storing van de loadcell samen met trede 4: van die trede bleven maar twee metingen over, waarvan één de storing zelf, en de mediaan (1100 g) past niet in de trap (H3 en H4).*

Het resultaat per druksensor is **ok** (nieuwe knopen), **overgeslagen** (afgekeurd, met de code van de eerste eis die niet gehaald is) of **niet belast**. De website toont dat na afloop:

![Het resultaat van Herkalibreer druksensoren met de knopen per druksensor](img/scherm_herkalibratie_details.png)

*Figuur 8b. Het resultaatvenster van de website (schermafbeelding uit de handleiding): per druksensor de status, het aantal treden en de zes knopen als ruwe waarde → gram.*

<a id="stap-knopen"></a>
### Stap 7: heenweg en terugweg middelen tot zes knopen

De elf treden bevatten zes krachtniveaus: het nulpunt, vier niveaus die twee keer voorkomen (op de heenweg en op de terugweg) en de top. Per niveau wordt één knoop gemaakt:

- **Niveau 0:** het gemiddelde van trede 0 en trede 10. Door stap 3 is dat het nulpunt van de druksensor bij 0 g.
- **Niveau 1 tot en met 4:** het gemiddelde van de trede op de heenweg en de bijbehorende trede op de terugweg (1 met 9, 2 met 8, 3 met 7, 4 met 6). Zowel de sensorwaarde als de kracht wordt gemiddeld.
- **Niveau 5:** de top, trede 5.

![De zes knopen van druksensor 117, en ingezoomd het verschil tussen heenweg en terugweg](img/09_knopen_op_en_neer.png)

*Figuur 9. Links: alle metingen van de trap (grijs), de treden en de zes knopen. Rechts ingezoomd op niveau 1: op de terugweg geeft de druksensor bij een iets lagere kracht (524 tegen 538 g) een hogere waarde (8722 tegen 7940 ruw). De knoop ligt er midden tussen.*

Dit middelen is de manier waarop het meetsysteem met **hysterese** omgaat. Een druksensor geeft bij dezelfde kracht een andere waarde als de kracht oploopt dan als ze afloopt. Bij een patiëntmeting is niet bekend welke van de twee geldt. De curve door het midden maakt de fout in beide richtingen even groot. Ze neemt de hysterese niet weg.

De zes knopen van druksensor 117:

| Knoop | 0 | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|---|
| Ruwe waarde | 14,5 | 8331 | 19261 | 30898 | 42990 | 53552 |
| Kracht (g) | 0 | 531 | 1054 | 1580 | 2127 | 2659 |

<a id="fig10"></a>
![De kalibratiecurve van druksensor 117 en de curves van alle zes druksensoren](img/10_kalibratiecurve.png)

*Figuur 10. Links de kalibratiecurve van druksensor 117: rechte lijnstukken tussen de knopen, en buiten de knopen doorgetrokken (gestreept). Rechts de curves van alle zes druksensoren uit dezelfde opname: ze verschillen in gevoeligheid en in vorm, en daarom heeft elke druksensor zijn eigen knopen.*

<a id="stap-opslaan"></a>
### Stap 8: opslaan

- **Per druksensor** worden de zes knopen bewaard, samen met het nummer van de kalibratieronde waarin ze zijn bepaald.
- **Een afgekeurde of niet belaste druksensor** houdt zijn vorige knopen en zijn vorige rondenummer.
- **Is er geen enkele druksensor goedgekeurd,** dan verandert er niets.
- **De geldende kalibratie** staat op de SD-kaart van het meetsysteem (`sensorgridKalibratie.json`). De vorige versie blijft ernaast staan. De knopen gaan bovendien mee in elke opname die daarna wordt opgeslagen.
- **kalibratie_check** laat per druksensor zien of hij in de laatste ronde is gelukt (groen), één ronde heeft gemist (oranje), meer rondes heeft gemist (rood) of nooit is gekalibreerd (zwart).

<a id="patient"></a>
## 5. Bij de patiënt: van ruwe waarde naar gram

### Meting Voorbereiden: het nulpunt van dat moment

Vóór elke opname klikt de gebruiker op **Meting Voorbereiden**, met het sensorgrid onbelast. De website meet dan één seconde lang en bewaart per druksensor het gemiddelde van de ruwe waarde, afgerond op een heel getal. Dat is de **offset**: het nulpunt van die druksensor op dat moment. Zonder een gelukte voorbereiding kan er niet worden opgenomen, en na elke opname is een nieuwe voorbereiding nodig.

De website controleert of het nulpunt geloofwaardig is. Zou een druksensor zonder compensatie onbelast meer dan 150 g aanwijzen, dan was het sensorgrid waarschijnlijk niet onbelast en volgt een waarschuwing:

![De waarschuwing dat een sensorgrid bij de voorbereiding mogelijk niet onbelast was](img/scherm_meting_voorbereid_waarschuwing.png)

De voorbereiding telt ook met die waarschuwing; de gebruiker beslist zelf of hij haar herhaalt.

### Het nulpunt verschuiven

De vorm van de curve ligt vast in de knopen. Het nulpunt van een druksensor kan sinds de kalibratie verschoven zijn, bijvoorbeeld door de temperatuur, de tijd of de manier waarop het sensorgrid in de brace ligt. Daarom wordt de ruwe waarde eerst verschoven, zodat het gemeten nulpunt samenvalt met het nulpunt van de kalibratie (knoop 0):

```
verschoven waarde = ruwe waarde + (ruwe waarde van knoop 0 − offset)
```

Onbelast komt de druksensor zo altijd op 0 g uit.

![Rekenvoorbeeld van de compensatie voor een verschoven nulpunt](img/11_offset_compensatie.png)

*Figuur 11. Een rekenvoorbeeld met de curve van druksensor 117. Stel dat het nulpunt bij de patiënt op 1500 ruw ligt in plaats van op 14,5. De hele curve schuift dan 1486 ruw mee. Een meetwaarde van 20000 ruw wordt 1018 g; zonder compensatie zou dat 1087 g zijn.*

De compensatie verschuift alleen. De gevoeligheid (de helling van de lijnstukken) blijft die van de kalibratie.

### Interpoleren tussen de knopen

De verschoven waarde wordt opgezocht op de curve van die druksensor:

1. Zoek de twee knopen waar de waarde tussen ligt.
2. Interpoleer lineair tussen die twee knopen.
3. Ligt de waarde onder de eerste of boven de laatste knoop, trek dan het eerste of het laatste lijnstuk door.

Een druksensor zonder knopen geeft 0 g.

### Weergave en opslag

- **Op het scherm** worden de grammen licht afgevlakt, op dezelfde manier als op het sensorbord (instelbaar; standaard telt de nieuwe waarde voor de helft mee).
- **In de opname** staan de ruwe waarden, met de knopen en de offsets van die opname erbij. De omrekening is dus achteraf te herhalen of te vergelijken met en zonder compensatie.
- **Deze omrekening heet op de website Norm AutoCal** (onder Sensor Value). Onder Raw toont de website de ruwe waarden.

<a id="testopnames"></a>
## 6. Wat de testopnames laten zien

Dit hoofdstuk geeft een indruk van de grootte van hysterese en herhaalbaarheid. Het is geen validatie. De getallen komen uit zes kalibratie-opnames van 22 juni 2026, kort na elkaar gemaakt met een testgrid waarop zes druksensoren waren aangesloten, zonder het sensorgrid tussendoor los te nemen. Van de 36 trappen zijn er 33 goedgekeurd, met de toenmalige grens van 200 g tussen twee treden.

![De curves van zes opnames op één dag, en de afwijking van elke curve ten opzichte van het gemiddelde](img/12_herhaling_zes_opnames.png)

*Figuur 12. Links: de curves van druksensor 126 uit zes opnames. Rechts: voor alle zes druksensoren de afwijking van elke curve ten opzichte van de gemiddelde curve van die druksensor.*

| Wat | Hoe bepaald | Uitkomst |
|---|---|---|
| Herhaalbaarheid van de kalibratie | Het verschil tussen de curve van één opname en de gemiddelde curve van dezelfde druksensor, boven 100 g | mediaan 19 g, 90% binnen 59 g, grootste 124 g |
| Hysterese | Hoeveel gram de druksensor bij dezelfde kracht op de terugweg meer aangeeft dan op de heenweg (132 niveaus) | mediaan 50 g, 90% onder 109 g; de afzonderlijke waarden lopen van −78 tot 157 g |

Ter vergelijking: het gekalibreerde bereik loopt in deze opnames tot ongeveer 2700 g. Voor trappen van 1500 g zijn deze waarden nog niet bepaald.

- **Hysterese.** De curve ligt midden in de lus. De fout door hysterese is dus ongeveer de helft van de genoemde breedte: typisch 25 g, in een deel van de gevallen meer dan 50 g. Voor druksensor 117 in het voorbeeld is de breedte 58, 68, 91 en 29 g op de niveaus 1 tot en met 4. De afzonderlijke waarden spreiden sterk, omdat de sensorwaarde binnen een trede zelf ook nog verloopt.
- **Herhaalbaarheid.** Het verschil tussen opnames loopt op met de kracht (rechts in de figuur).
- **Wat hier niet in zit:** het effect van opnieuw monteren, een andere dag of temperatuur, een verdeelde belasting, en alle 128 druksensoren. Voor een onderbouwde uitspraak over de nauwkeurigheid bij de patiënt zijn daar aparte metingen voor nodig.

<a id="bijlage-a"></a>
## Bijlage A: alle instelwaarden

De waarden staan als constanten in de code en zijn niet op de website in te stellen.

| Stap | Instelwaarde | Waarde | Naam in de code |
|---|---|---|---|
| Loadcell | Aantal metingen voor de mediaan bij Tare en Calibrate | 10 (ongeveer 1 s) | `LC_HIST_N` |
| Loadcell | Leeftijd waarboven de website de kalibratie navraagt | 24 uur | `LC_MAX_AGE_MS` |
| Trap vinden | Mediaanfilter tegen losse pieken | 5 metingen | `AC_SMOOTH_WINDOW` |
| Trap vinden | Rustniveau: percentiel van de metingen | 5% | `AC_BASELINE_PCT` |
| Trap vinden | Kleinste uitslag om als belast te gelden (H1) | 500 ruw | `AC_MIN_PEAK_ABS` |
| Trap vinden | Drempel voor de kern van de trap | 5% van de uitslag | `AC_ON_FRACTION` |
| Trap vinden | Afvlakking van de kracht bij het zoeken van het dal | 0,72 (aandeel van de vorige uitkomst) | `AC_LC_RANGE_EMA` |
| Trap vinden | Marge boven het rustniveau van de kracht, en stijging die het dal afsluit | 50 g en 50 g | `AC_LC_REST_TOL`, `AC_LC_RISE_TOL` |
| Trap vinden | Randcorrectie: grens en grootste verschuiving | 2% van de uitslag, 60 metingen | `AC_SENSOR_EDGE_FRACTION`, `AC_SENSOR_EDGE_MAX` |
| Trap vinden | Kopieën van de eerste en de laatste meting | 50 aan elke kant | `AC_LEAD_FRAMES` |
| Treden | Hamming-venster voor het gladstrijken | 50 metingen | `AC_FIT_HAMMING_N` |
| Treden | Aandeel vlakste metingen dat meetelt | 40% | `AC_FIT_FLAT_FRACTION` |
| Treden, nulpunt | Krachtverschil waarbij een nieuwe trede begint | 120 g | `AC_PWL_STEP_THRESHOLD` |
| Controles | Aantal treden (H2) | 11 | `AC_EXPECTED_TREADS` |
| Controles | Laagste en hoogste toegestane trap (H7) | 1200 g en 1800 g | `AC_STAIR_MIN_HEIGHT`, `AC_STAIR_MAX_HEIGHT` |
| Controles | Toegestane afwijking bij H4, H5 en H6 | 20% van de gemiddelde stap | `AC_TOL` |
| Controles | Aantal knopen en kleinste bereik in ruwe waarde (H6) | 6 en 500 ruw | `AC_KNOTS_PER_SENSOR`, `AC_MIN_KNOT_SPAN` |
| Patiënt | Duur van de nulpuntmeting | 1 s | `OFF_MS` |
| Patiënt | Waarschuwing bij een afwijkend nulpunt | meer dan 150 g | `PREP_WARN_GRAM` |
| Weergave | Afvlakking op het sensorbord en op het scherm | 0,5 en 0,5 (scherm instelbaar) | `FILTER_FACTOR`, Value Filter |

<a id="bijlage-b"></a>
## Bijlage B: waar het in de code staat

| Onderdeel | Bestand | Functies |
|---|---|---|
| Uitlezen van de druksensoren | [crt_RealMeasurement.h](../../sensor_v8/src/crt_RealMeasurement.h), [crt_ADS1220.h](../../sensor_v8/src/crt_ADS1220.h) | `measure`, `rawToUint16` |
| Loadcell: Tare, Calibrate, gram | [crt_GridLoadcell.h](../../server_v8/src/crt_GridLoadcell.h) | `lcTare`, `lcCalibrate`, `lcGramFromRaw` |
| Herkalibreer druksensoren (stap 1 tot en met 7) | [crt_GridAutoCalib.h](../../server_v8/src/crt_GridAutoCalib.h) | `acCalibrateSensor`, `acDetectPressRange`, `acTarraGroups`, `acTreadGroups`, `acCheck...`, `acUpdownKnots` |
| Resultaatvenster, rondes, opslaan | [crt_GridAutoCalibUi.h](../../server_v8/src/crt_GridAutoCalibUi.h), [crt_GridCalFiles.h](../../server_v8/src/crt_GridCalFiles.h) | `acRunRecalibrate` |
| Meting Voorbereiden (offsets) | [crt_GridPrepare.h](../../server_v8/src/crt_GridPrepare.h) | `offCapture`, `prepRun`, `prepOffsetCheck` |
| Omrekenen bij de meting | [crt_GridCircle.h](../../server_v8/src/crt_GridCircle.h), [crt_GridAutoCalib.h](../../server_v8/src/crt_GridAutoCalib.h) | `calShift`, `displayValueForCircle`, `pwlLookup` |

De figuren 2 tot en met 12 zijn getekend met [figuren_maken/maak_figuren.py](figuren_maken/maak_figuren.py) uit de kalibratie-opnames van juni 2026. De berekening daarin ([autocalib_port.py](figuren_maken/autocalib_port.py)) is een vertaling naar Python van de rekenkern van de website en dient alleen voor de figuren; de website rekent met haar eigen code.
