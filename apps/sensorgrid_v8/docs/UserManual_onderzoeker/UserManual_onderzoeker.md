# Handleiding SensorGrid voor de Onderzoeker

Deze handleiding is voor iedereen die met een account van de rol **Onderzoeker** werkt. Met die rol kunt u:

- de sensorgrids kalibreren (pagina Grid Kalibreren);
- een patiënt meten en de meting opslaan, en tijdens de opname snapshots maken: momenten die u markeert, met een notitie erbij;
- een eerdere meting terugkijken en naar die snapshots springen;
- accounts aanmaken en de accounts van Gebruikers beheren.

De handleiding heeft drie delen. **Deel 1** loopt aan de hand van scenario's door het werk. **Deel 2** beschrijft per pagina wat erop staat. De **appendices** leggen elk onderdeel van de meetpagina's uit; de tekst verwijst daarheen met koppelingen.

Wilt u alleen het gewone verloop in het kort, lees dan de [Quickstart Guide](../QuickstartGuide_onderzoeker/QuickstartGuide_onderzoeker.html).

De schermafbeeldingen zijn gemaakt met nagebootste meetwaarden en met de bestanden van een testpatiënt. De namen en patient-ID's in de afbeeldingen zijn verzonnen.

## Inhoud

- [Wat u nodig heeft](#nodig)
- [De website in het kort](#kort)
- [Deel 1: scenario's](#deel1)
  - [Scenario 1: de sensorgrids kalibreren](#scenario-kalibreren)
  - [Scenario 2: een patiënt meten](#scenario-meten)
  - [Scenario 3: een meting terugkijken](#scenario-bekijken)
  - [Scenario 4: accounts aanmaken en beheren](#scenario-accounts)
- [Deel 2: de pagina's één voor één](#deel2)
  - [Grid Kalibreren](#pagina-kalibreren)
  - [Patient Meten](#pagina-meten)
  - [Meting Bekijken](#pagina-bekijken)
  - [Inloggen, Home en de navigatiebalk](#pagina-home)
  - [Mijn account, Account aanmaken en Accounts beheren](#pagina-accounts)
- [Appendix A: de secties en panelen van de meetpagina's](#appendix-a)
  - [A.1 Weergave Sectie](#weergave-sectie)
  - [A.2 Voorbereiding Sectie](#voorbereiding-sectie)
  - [A.3 Opname Sectie](#opname-sectie)
  - [A.4 Snapshot Sectie](#snapshot-sectie)
  - [A.5 Stoplicht Sectie](#stoplicht-sectie)
  - [A.6 Sensoren Sectie](#sensoren-sectie)
  - [A.7 Statusregel](#statusregel)
- [Appendix B: naam en patient-ID plakken uit Excel](#appendix-b)
- [Appendix C: wat waar wordt opgeslagen](#appendix-c)
- [Appendix D: herkalibreren in detail](#appendix-d)
- [Appendix E: als iets niet gaat zoals verwacht](#appendix-e)

<a id="nodig"></a>
## Wat u nodig heeft

- **Een laptop met een browser** (bijvoorbeeld Chrome of Edge).
- **Het meetsysteem staat aan.** Het meetsysteem maakt zelf een wifi-netwerk; de website staat op het meetsysteem en niet op internet.
- **Een account van de rol Onderzoeker.** Een Onderzoeker of Admin maakt dat voor u aan.
- **Het Excel-bestand met de patiënten**, met in twee kolommen naast elkaar de naam (links) en het patient-ID (rechts). Een patient-ID typt u nooit over: u plakt het uit Excel. Zie [Appendix B](#appendix-b).
- **Voor het kalibreren:** de aangepaste 3D-printer met veer en loadcell, en een keukenweegschaal.

Zo komt u op de website:

1. Verbind uw laptop met het wifi-netwerk **SCOLIOSE**. Het wachtwoord van dit netwerk kunt u opvragen bij de ontwikkelaars. Het netwerk heeft geen internet; dat is normaal.
2. Open de browser en ga naar **http://192.168.4.1**.
3. Log in met uw gebruikersnaam en wachtwoord.

<a id="kort"></a>
## De website in het kort

Na het inloggen komt u op **Home**. Bovenaan elke pagina staat de navigatiebalk:

- links de pagina's: **Home**, **Patient Meten**, **Meting Bekijken** en **Grid Kalibreren**, en als laatste **Quickstart Guide** (het gewone verloop in het kort) en **User Manual** (deze handleiding). Die twee openen in een nieuw tabblad, zodat de pagina waarop u werkt open blijft;
- rechts uw gebruikersnaam. Een klik daarop opent een menu met **Mijn Account**, **Account aanmaken**, **Accounts beheren** en **Uitloggen**.

| Pagina | Waarvoor |
|---|---|
| Grid Kalibreren | Een kalibratie-opname maken met de 3D-printer en daarmee de druksensoren herkalibreren. |
| Patient Meten | Een meting opnemen en opslaan, en tijdens de opname snapshots maken. |
| Meting Bekijken | Een opgeslagen meting van een patiënt, of een kalibratie-opname, laden en afspelen, en naar de snapshots daarin springen. |

De drie meetpagina's zijn uit dezelfde onderdelen opgebouwd. Deze handleiding noemt die onderdelen **secties**, van boven naar beneden: de Weergave Sectie, de Voorbereiding Sectie, de Opname Sectie, de Snapshot Sectie, de Stoplicht Sectie en de Sensoren Sectie. Niet elke pagina heeft ze alle zes. [Appendix A](#appendix-a) toont ze in één afbeelding en legt ze één voor één uit.

Vier dingen gelden op alle pagina's:

- **Opslaan gaat naar het meetsysteem**, op de SD-kaart daarin. Als Onderzoeker krijgt u hetzelfde bestand ook op uw laptop, in de downloadmap van de browser. Zie [Appendix C](#appendix-c).
- **Een knop die grijs is, kunt u op dat moment niet gebruiken.** Houd de muis er even boven; bij de meeste grijze knoppen verschijnt dan waarom.
- **Uitleg bij een keuze** verschijnt als u de muis anderhalve seconde boven de keuze stilhoudt.
- **De pagina vraagt het na voordat u iets kwijtraakt.** Verlaat u een pagina met een opname die nog niet is opgeslagen, dan volgt eerst de vraag of u dat zeker weet.

<a id="deel1"></a>
## Deel 1: scenario's

<a id="scenario-kalibreren"></a>
### Scenario 1: de sensorgrids kalibreren

*De druksensoren van een sensorgrid geven een ruwe waarde. De kalibratie legt per druksensor vast welke ruwe waarde bij welke kracht in gram hoort. Daarvoor drukt een aangepaste 3D-printer met een veer en een loadcell op één druksensor tegelijk, met een trap van oplopende en aflopende krachten. De loadcell meet de kracht en is daarmee de referentie.*

De opstelling: het sensorgrid ligt vast op de 3D-printer. De "printkop" drukt via de veer met de loadcell op een druksensor. Door de hoogte van de printkop in stappen te veranderen, verandert de kracht waarmee de veer drukt. De printer bezoekt zo alle druksensoren één voor één.

1. **Open de pagina Grid Kalibreren.** De pagina haalt eerst de kalibratie op die nu op de SD-kaart staat. Daarna tonen de sensoren hun actuele waarden.

   ![De pagina Grid Kalibreren direct na het openen](img/kalibreren_start.png)

2. **Controleer de [stoplichten](#stoplicht-sectie).** Voor elk sensorgrid dat u gaat kalibreren moeten de cirkel (het sensorgrid) en het vierkant (zijn loadcell) groen zijn.

3. **Kalibreer de loadcell.** Dat doet u in het [Loadcell Paneel](#loadcell-paneel) onder het sensorgrid:

   1. Zorg dat er niets op de loadcell drukt en klik op **Tare**. Het getoonde gewicht wordt ongeveer 0 g.
   2. Zet een keukenweegschaal onder de printkop en laat de printkop een eind zakken, zodat de loadcell op de weegschaal drukt.
   3. Lees het gewicht af op de keukenweegschaal, vul dat in bij **Known weight (g)** en klik op **Calibrate**. Het getoonde gewicht wordt nu ongeveer gelijk aan dat van de weegschaal.
   4. Haal de printkop omhoog. De loadcell hoort weer ongeveer 0 g te tonen. Wijkt dat af, herhaal dan vanaf stap 1.

   ![Het Loadcell Paneel na Calibrate met 500 g](img/loadcell_na_calibrate.png)

   **Calibrate** zet de kalibratie van die loadcell meteen op de SD-kaart, bij de loadcellen voor de gridkalibratie. Onder de knop verschijnt kort "opgeslagen op de SD-kaart".

   ![De melding onder Calibrate dat de kalibratie is opgeslagen](img/loadcell_opgeslagen.png)

   Is de loadcell al gekalibreerd, dan mag u deze stap overslaan. Is dat langer dan een dag geleden, dan vraagt de pagina het bij stap 4 na.

4. **Zorg dat sensorgrid en loadcell onbelast zijn en klik op [Meting Voorbereiden](#voorbereiding-sectie).** De pagina meet een seconde lang het nulpunt van de druksensoren en van de loadcell. Op Grid Kalibreren controleert ze ook of elk sensorgrid dat meet een loadcell heeft; zonder loadcell is er geen referentie en mislukt de voorbereiding. Is een loadcell nog niet gekalibreerd, dan weigert de pagina; is zijn kalibratie ouder dan een dag, dan vraagt ze eerst of dat acceptabel is.

   ![De melding na een gelukte voorbereiding](img/meting_voorbereid.png)

   De rand van de knop is nu grijs in plaats van groen, en **Record** is te gebruiken.

5. **Klik op Record** en laat daarna de 3D-printer zijn parcours van krachttrapjes afleggen.

   ![Een lopende opname op Grid Kalibreren](img/opname_loopt.png)

6. **Klik op Stop** als de printer klaar is. Op Grid Kalibreren opent er geen venster om op te slaan; u beslist zelf over de volgende stappen.

   ![Na Stop: Play, Opslaan en Herkalibreer druksensoren zijn te gebruiken](img/na_stop.png)

7. **Kijk de krachttrap na.** Klik op **Play**: de opname van zojuist wordt afgespeeld en de [grafiek](#grafiek) verschijnt. Klik op de cirkel van een druksensor waarop gedrukt is. In groen ziet u de kracht van de loadcell, in blauw de druksensor. Een goede trap heeft elf vlakke treden: onbelast, vijf omhoog, vier omlaag en weer onbelast. Klik nog een keer op **Play** om terug te gaan naar de live metingen. Deze stap mag u overslaan.

   ![De opname van zojuist afgespeeld op Grid Kalibreren: één krachttrap](img/kalibreren_afspelen.png)

8. **Klik op Opslaan** in het [Opname Paneel](#opname-paneel). Het venster toont dat het om een kalibratiemeting gaat. Typ zo nodig een aantekening (bijvoorbeeld welk sensorgrid op welke printer lag) en klik op **Opslaan**.

   ![Het venster Recording opslaan op de pagina Grid Kalibreren](img/kalibratie_recording_opslaan.png)

   De opname staat nu op de SD-kaart en in de downloadmap van uw laptop.

9. **Klik op Herkalibreer druksensoren.** De pagina zoekt in de opname per druksensor de trap van krachten en berekent daaruit de nieuwe kalibratie. Daarna zet ze de kalibratie van de druksensoren en die van de loadcellen voor de gridkalibratie meteen op de SD-kaart.

   ![De melding dat de kalibratie op de SD-kaart staat](img/kalibratie_op_kaart.png)

   Onder de grafiek verschijnt het resultaat: per sensorgrid hoeveel druksensoren zijn gelukt (**ok**), hoeveel zijn **overgeslagen** en hoeveel **niet belast** waren.

   ![Het resultaat van Herkalibreer druksensoren](img/herkalibratie_resultaat.png)

   Is de knop grijs, houd dan de muis erboven: de pagina zegt waarom. Zie [Appendix D](#appendix-d).

10. **Controleer met kalibratie_check welke druksensoren zijn bijgewerkt.** Klik op het paneel van het sensorgrid (het krijgt een groene rand) en houd onderaan de knop **kalibratie_check** ingedrukt. Elke cirkel toont dan het nummer van de kalibratieronde waarin hij voor het laatst is gelukt, met een kleur:

   - **groen:** gelukt in de laatste ronde;
   - **oranje:** één ronde gemist, de druksensor gebruikt nog de kalibratie van de ronde daarvoor;
   - **rood:** twee of meer rondes gemist;
   - **zwart:** nog nooit gekalibreerd.

   ![kalibratie_check: zes druksensoren zijn in de laatste ronde gelukt, de rest is nooit gekalibreerd](img/kalibratie_check.png)

11. **Beslis of u de kalibratie herhaalt.** Elke druksensor die niet groen is, werkt met een oudere kalibratie of met geen. U kunt het hele proces herhalen (vanaf stap 4). Lukken in de nieuwe ronde de druksensoren die eerst mislukten, dan zijn daarna alle druksensoren weer recent gekalibreerd. Een druksensor die in een ronde niet lukt, houdt de kalibratie die hij had.

**Met meer printers tegelijk.** Het bovenstaande beschrijft één 3D-printer met één sensorgrid. Het werkt ook met tot vier printers, elk met een eigen sensorgrid. De vier kalibraties worden dan in dezelfde opname tegelijk opgenomen. Dat kan omdat elk sensorgrid aan zijn eigen loadcell is gekoppeld: sensor 1 hoort bij loadcell 1, enzovoort. Kalibreer in stap 3 dan elke loadcell. Daarvoor moet in de Algemene Instellingen, die alleen een Admin kan wijzigen, staan dat elke sensorgrid met een andere loadcell gekalibreerd kan zijn.

**Met één printer en één loadcell.** Staat in de Algemene Instellingen dat alle sensorgrids met dezelfde loadcell worden gekalibreerd, dan geldt de Calibrate van stap 3 meteen voor de loadcell van alle vier de sensoren: u hoeft de loadcell niet voor elk sensorgrid opnieuw te kalibreren. Sluit dan één sensorgrid tegelijk aan; bij meer dan één waarschuwt de pagina. Zie het [Loadcell Paneel](#loadcell-paneel).

**Twee loadcell-kalibraties.** Het meetsysteem bewaart de kalibratie van de loadcellen twee keer: één voor de loadcellen waarmee u de sensorgrids kalibreert (deze pagina) en één voor de loadcellen bij een patiëntmeting (pagina Patient Meten). Wat u hier met Calibrate vastlegt, geldt dus niet op Patient Meten, en omgekeerd. Zie het [Loadcell Paneel](#loadcell-paneel).

<a id="scenario-meten"></a>
### Scenario 2: een patiënt meten

*U gaat de druk meten bij een patiënt. Er zijn twee gangbare opstellingen:*

- *Op de aanmeettafel voor scoliosebraces: de sensorgrids liggen bijvoorbeeld op het aambeeld van een pelotte, zodat u ziet hoe de aangebrachte kracht zich verdeelt. De loadcellen kunnen daarbij de totale kracht op de pelotte meten.*
- *In een scoliosebrace: de sensorgrids zitten in de brace en meten daar de drukverdeling. De loadcellen worden dan meestal niet gebruikt.*

1. **Open de pagina Patient Meten.** De pagina haalt de actuele kalibratie van de SD-kaart. Kies in de [Weergave Sectie](#weergave-sectie) zo nodig **Norm AutoCal** (waarden in gram) en **MaxFixed** met 3500.

   ![De pagina Patient Meten voor een Onderzoeker](img/patient_meten_start.png)

2. **Controleer de [stoplichten](#stoplicht-sectie).** De cirkel van elk sensorgrid dat u gebruikt hoort groen te zijn, en het vierkant van elke loadcell die u gebruikt ook. Een rood vierkant bij een sensorgrid zonder loadcell is in orde. Gebruikt u loadcellen, dan moeten die op deze pagina gekalibreerd zijn: dat is een andere kalibratie dan die van Grid Kalibreren. Kalibreer ze zo nodig in het [Loadcell Paneel](#loadcell-paneel) onder het sensorgrid, op dezelfde manier: Tare zonder belasting, een bekend gewicht erop, Calibrate.

3. **Klik op [Meting Voorbereiden](#voorbereiding-sectie) terwijl er nog geen krachten zijn.** Doe dit dus vóór het aandraaien van de pelottes of het aantrekken van de brace. De pagina meet het nulpunt van de druksensoren en de loadcellen, zodat ze dat van de meting kan aftrekken. Is een loadcell die u gebruikt nog niet gekalibreerd, dan weigert de pagina. Is zijn kalibratie ouder dan een dag, dan vraagt ze eerst of dat acceptabel is; zie [Meting Voorbereiden](#voorbereiding-sectie).

   ![De melding na Meting Voorbereiden](img/meting_voorbereid.png)

   Zolang de voorbereiding niet gelukt is, is Record grijs:

   ![Record is grijs tot de meting is voorbereid](img/record_grijs_tooltip.png)

4. **Klik op Record** en breng de krachten aan: draai de pelottes aan of trek de brace aan.

   ![Twee sensorgrids onder belasting, in gram en in kleur](img/sensoren_onder_belasting.png)

5. **Maak op de momenten die ertoe doen een snapshot**, en typ er een notitie bij. Dat kan zo vaak als u wilt, zolang de opname loopt of in pauze staat; daarvoor en daarna is de knop grijs. Een snapshot wordt met de opname bewaard: bij het terugkijken ziet u waar hij is gemaakt, met de notitie. Zie de [Snapshot Sectie](#snapshot-sectie).

   ![Een snapshot met een notitie](img/snapshot_met_notitie.png)

6. **Klik op Stop.** Het venster **Recording opslaan** opent vanzelf.

7. **Kopieer de naam en het patient-ID uit Excel.** Selecteer in Excel de cel met de naam en de cel rechts ernaast met het patient-ID, in dezelfde rij, en druk op Ctrl+C.

   ![In Excel de naam en het patient-ID van één rij selecteren](img/excel_selectie.png)

8. **Plak in het venster.** Klik in het veld **Naam plus patientID** en druk op Ctrl+V. Controleer onder het veld of **Naam** en **PatientID** van de bedoelde patiënt zijn. Typ zo nodig een aantekening en klik op **Opslaan**. Heeft u tijdens de opname snapshots gemaakt, dan meldt het venster dat die in de opname worden bewaard.

   ![Het venster Recording opslaan, ingevuld voor een testpatiënt](img/recording_opslaan_ingevuld.png)

   Onder de knop Opslaan verschijnt kort "opgeslagen op de SD-kaart en gedownload naar uw pc".

   ![De melding na het opslaan](img/recording_opgeslagen.png)

9. **Gebruik voor een proef een testpatiënt.** Voor testpatiënten geldt een aparte naamgeving: hun patient-ID begint met `zzz-`, bijvoorbeeld `zzz-1`. Zo komen proefmetingen nooit tussen die van echte patiënten. Plakt u een patient-ID zonder `zzz-`, dan vraagt de pagina het na:

   ![De vraag of het om een echte patiënt of een test gaat](img/echte_patient_of_test.png)

   - **het is een echte patient:** het patient-ID blijft staan en u kunt opslaan.
   - **het betreft een test:** de pagina meldt dat het patient-ID dan met `zzz-` had moeten beginnen en maakt het veld leeg. Zet de testpatiënt met een `zzz-`-ID in Excel en plak opnieuw.

   De volledige regels staan in [Appendix B](#appendix-b).

10. **Volgende meting?** Maak de sensoren weer onbelast en begin opnieuw bij stap 3. Na Stop is Record weer grijs: elke opname heeft haar eigen voorbereiding nodig.

Let op: een nieuwe opname vervangt de vorige. Sla een meting dus op voordat u de volgende start.

<a id="scenario-bekijken"></a>
### Scenario 3: een meting terugkijken

*U wilt een eerdere patiëntmeting terugzien en het interessante moment opzoeken.*

1. **Open Meting Bekijken en klik op Laden.** Kies **Een patient meting** en plak de naam en het patient-ID uit Excel. Onder het veld verschijnen de metingen van deze patiënt, de nieuwste bovenaan, met datum, tijd en grootte.

   ![De lijst met metingen van een patiënt](img/recording_laden_lijst.png)

2. **Klik op de meting.** Het laden van een lange meting duurt ongeveer tien seconden. Daarna speelt de meting vanzelf af.

3. **Kies de weergave.** De gebruikelijke weergave is **Norm AutoCal** met **MaxFixed** op 3500 g. Zie de [Weergave Sectie](#weergave-sectie).

   ![Een geladen meting, stilgezet op het moment met de hoogste druk](img/meting_bekijken.png)

4. **Ga grof naar het juiste moment** door de [tijdschuif](#tijdschuif) onder de knoppen te verslepen, of door in de [grafiek](#grafiek) te klikken.

5. **Ga daarna precies naar het juiste moment met de pijltjestoetsen.** Klik eerst in de grafiek. Daarna gaat **pijl rechts** één meting verder en **pijl links** één meting terug (een tiende seconde). Met **Shift** ingedrukt gaat het tien keer zo snel: een seconde per toetsaanslag.

6. **Spring naar de snapshots van de opname.** Onder de grafiek staat een balk met de snapshots die tijdens de opname zijn gemaakt; in de grafiek zijn dat de rode streepjes op de onderste as. **Step Forward** en **Step Back** springen naar de volgende en de vorige snapshot, **Goto First** en **Goto Last** naar de eerste en de laatste. De opname wordt daarbij stilgezet, en de balk toont de notitie van die snapshot. Zie [Snapshots van de opname](#meting-snapshots).

   ![De grafiek met drie snapshots als rode streepjes, en daaronder de balk waarmee u ernaartoe springt](img/meting_bekijken_snapshots_balk.png)

7. **Klik op een cirkel** om het verloop van die ene druksensor in de grafiek te zien.

<a id="scenario-accounts"></a>
### Scenario 4: accounts aanmaken en beheren

**Een account aanmaken.** Klik rechtsboven op uw gebruikersnaam en kies **Account aanmaken**. Kies de rol (Gebruiker of Onderzoeker; Gebruiker staat vooraf geselecteerd), vul een gebruikersnaam en twee keer een wachtwoord in en klik op **Account Aanmaken**. Geef de gebruikersnaam en het wachtwoord aan de nieuwe gebruiker en vraag die het wachtwoord zelf te wijzigen onder Mijn Account.

![De pagina Account aanmaken](img/account_aanmaken.png)

**Een vergeten wachtwoord opnieuw instellen.** Kies **Accounts beheren**. Kies rechts het account, vul twee keer een nieuw wachtwoord in en klik op **Resetten**.

**Een account verwijderen.** Klik in de lijst links op de prullenbak achter het account en bevestig.

![De pagina Accounts beheren](img/accounts_beheren.png)

De regels staan bij [de accountpagina's](#pagina-accounts).

<a id="deel2"></a>
## Deel 2: de pagina's één voor één

<a id="pagina-kalibreren"></a>
### Grid Kalibreren

Op deze pagina maakt u een kalibratie-opname en herkalibreert u daarmee de druksensoren. Het verloop staat in [Scenario 1](#scenario-kalibreren).

| Sectie | Wat ervan op deze pagina staat |
|---|---|
| [Weergave Sectie](#weergave-sectie) | Raw value Display, Sensor Value, Kleurnormalisatie, Display en Panels (Snapshots, Stoplichten, Sensor View). |
| [Voorbereiding Sectie](#voorbereiding-sectie) | Meting Voorbereiden, de **?** en Kalibratie Details. De voorbereiding controleert hier ook de loadcellen. |
| [Opname Sectie](#opname-sectie) | Record, Pause, Stop, Play, Pause, Opslaan en **Herkalibreer druksensoren**; tijdens het afspelen de [tijdschuif](#tijdschuif), de [grafiek](#grafiek) en de balk met de [snapshots van de opname](#meting-snapshots); na het herkalibreren het [Herkalibratie Paneel](#herkalibratie-paneel). |
| [Snapshot Sectie](#snapshot-sectie) | Snapshot en Clear Snapshots; te gebruiken tijdens een opname. |
| [Stoplicht Sectie](#stoplicht-sectie) | De stoplichten van de vier sensoren. |
| [Sensoren Sectie](#sensoren-sectie) | De vier Sensor Panelen met hun Loadcell Paneel, en het paneel met kalibratie_check. |

Wat op deze pagina anders is dan op Patient Meten:

- **U kunt de opname van zojuist afspelen** met Play, om de krachttrap in de grafiek na te kijken. Tijdens het afspelen toont de pagina de opname en niet wat de sensoren nu meten; Meting Voorbereiden en Record kunnen dan niet. Nog een klik op Play gaat terug naar de live metingen. Een eerder opgeslagen kalibratie-opname laadt u niet hier, maar op [Meting Bekijken](#pagina-bekijken).

- **Na Stop opent er geen venster om op te slaan.** Meestal herkalibreert u eerst. De pagina bewaakt het opslaan wel: bij een nieuwe opname of bij het verlaten van de pagina noemt ze wat u met de opname nog niet gedaan heeft.

  ![De vraag bij het verlaten van Grid Kalibreren](img/kalibreren_verlaten.png)

- **Een nieuwe opname vervangt de vorige.** Klikt u op Record terwijl u met de vorige opname nog niet heeft geherkalibreerd of haar nog niet heeft opgeslagen, dan vraagt de pagina het eerst na:

  ![De vraag bij een nieuwe opname op Grid Kalibreren](img/nieuwe_recording_vraag.png)

- **Een opname wordt als kalibratiemeting opgeslagen**, zonder patient-ID.
- **Snapshots worden met de kalibratie-opname bewaard**, zoals op Patient Meten met de meting. Tijdens het afspelen van de opname is de Snapshot Sectie grijs.

<a id="pagina-meten"></a>
### Patient Meten

Op deze pagina neemt u een meting op. Het verloop staat in [Scenario 2](#scenario-meten).

| Sectie | Wat ervan op deze pagina staat |
|---|---|
| [Weergave Sectie](#weergave-sectie) | Raw value Display, Sensor Value, Kleurnormalisatie, Display en Panels (Snapshots, Stoplichten, Sensor View). |
| [Voorbereiding Sectie](#voorbereiding-sectie) | Meting Voorbereiden, de **?** en Kalibratie Details. |
| [Opname Sectie](#opname-sectie) | Record, Pause, Stop en Opslaan; na het opslaan ook Info. |
| [Snapshot Sectie](#snapshot-sectie) | Snapshot en Clear Snapshots; te gebruiken tijdens een opname. |
| [Stoplicht Sectie](#stoplicht-sectie) | De stoplichten van de vier sensoren. |
| [Sensoren Sectie](#sensoren-sectie) | De vier Sensor Panelen met hun Loadcell Paneel, en het paneel met kalibratie_check. |

Een Gebruiker ziet op deze pagina geen Sensoren Sectie en van de Weergave Sectie alleen Panels. De Gebruiker ziet dus niet wat de sensoren meten, alleen of ze meten.

Na Stop opent het venster **Recording opslaan** vanzelf. Klikt u daar op **Afbreken**, dan is de opname niet opgeslagen maar ook niet weg: de knop **Opslaan** in het Opname Paneel opent het venster opnieuw.

Verlaat u de pagina met een opname die nog niet is opgeslagen, dan vraagt de pagina het eerst na:

![De vraag bij het verlaten van de pagina](img/pagina_verlaten.png)

<a id="pagina-bekijken"></a>
### Meting Bekijken

Op deze pagina laadt u een opgeslagen meting en speelt u die af: een patiëntmeting of een kalibratie-opname. De pagina toont nooit wat de sensoren nu meten. Het verloop staat in [Scenario 3](#scenario-bekijken).

| Sectie | Wat ervan op deze pagina staat |
|---|---|
| [Weergave Sectie](#weergave-sectie) | Raw value Display, Sensor Value, Kleurnormalisatie en Display. |
| [Opname Sectie](#opname-sectie) | Play, Pause, Laden en Info, de [tijdschuif](#tijdschuif), de [grafiek](#grafiek) en de balk met de [snapshots van de opname](#meting-snapshots). |
| [Sensoren Sectie](#sensoren-sectie) | De vier Sensor Panelen (zonder de knoppen van de loadcell), en het paneel met kalibratie_check. |

Bij het laden neemt de pagina de weergave over waarmee de meting is opgeslagen. Daarna kiest u zelf.

**Laden** vraagt eerst wat u wilt laden:

![De vraag bij Laden op Meting Bekijken](img/recording_laden_soort.png)

- **Een patient meting:** u plakt de naam en het patient-ID en kiest uit de metingen van die patiënt.
- **Een kalibratiemeting:** u kiest uit de opgeslagen kalibratie-opnamen, de nieuwste bovenaan.

  ![De lijst met kalibratie-opnamen](img/kalibratie_laden_lijst.png)

**Een kalibratie-opname terugkijken.** Laad de opname, kies in de Weergave Sectie **Raw** en klik op de cirkel van een druksensor waarop gedrukt is. De grafiek toont dan de krachttrappen van de loadcell (groen) en de reactie van die druksensor (blauw). Herkalibreren kan op deze pagina niet; dat doet u op Grid Kalibreren, met een opname die u daar net heeft gemaakt.

![Een kalibratie-opname op Meting Bekijken: zes krachttrappen, de vierde op de geselecteerde druksensor](img/kalibratie_bekijken.png)

<a id="pagina-home"></a>
### Inloggen, Home en de navigatiebalk

![De inlogpagina](img/inloggen.png)

- **Gebruikersnaam:** wordt altijd in kleine letters geschreven, ook als u hoofdletters typt.
- **Login** is grijs tot beide velden zijn ingevuld. Na een mislukte poging moet u een seconde wachten.
- **Wachtwoord vergeten:** vul uw gebruikersnaam in en klik op deze knop. Er verschijnt aan wie u het moet vragen; voor een Onderzoeker is dat een Admin.
- Na drie uur verloopt uw inlog, en ook als het meetsysteem opnieuw is opgestart. U logt dan opnieuw in.

![De pagina Home voor een Onderzoeker](img/home.png)

Home toont de vraag "Wat wilt u doen?" met een knop voor elke meetpagina. De knoppen doen hetzelfde als de koppelingen in de navigatiebalk.

![Het menu rechtsboven](img/gebruikersmenu.png)

<a id="pagina-accounts"></a>
### Mijn account, Account aanmaken en Accounts beheren

![De pagina Mijn account](img/mijn_account.png)

- **Mijn account – Wachtwoord wijzigen:** vul uw huidige wachtwoord in en twee keer het nieuwe, en klik op **Wijzigen**.
- **Mijn account – Account verwijderen:** verwijdert uw eigen account. Daarna kunt u niet meer inloggen. De opgeslagen metingen blijven staan.
- **Account aanmaken:** u kunt accounts maken met de rol Gebruiker of Onderzoeker. Het meetsysteem heeft plaats voor 20 accounts; is dat aantal bereikt, dan moet eerst een account worden verwijderd.
- **Accounts beheren:** u ziet de accounts met een lagere rol dan de uwe, dus die van Gebruikers. Daarvan kunt u het wachtwoord opnieuw instellen en u kunt ze verwijderen.

Een gebruikersnaam heeft 5 tot 15 tekens en een wachtwoord 5 tot 20. Beide bestaan uit kleine letters, cijfers en de tekens `_ ! . ?`.

<a id="appendix-a"></a>
## Appendix A: de secties en panelen van de meetpagina's

De afbeelding toont de pagina Grid Kalibreren terwijl de opname van zojuist wordt afgespeeld, na een herkalibratie. Op deze pagina zijn alle secties aanwezig.

![De secties van een meetpagina](img/secties_overzicht.png)

| Sectie | Grid Kalibreren | Patient Meten | Meting Bekijken |
|---|---|---|---|
| [Weergave Sectie](#weergave-sectie) | ja | ja | ja, zonder Panels |
| [Voorbereiding Sectie](#voorbereiding-sectie) | ja | ja | – |
| [Opname Sectie](#opname-sectie) | ja | ja | ja |
| [Snapshot Sectie](#snapshot-sectie) | ja | ja | – |
| [Stoplicht Sectie](#stoplicht-sectie) | ja | ja | – |
| [Sensoren Sectie](#sensoren-sectie) | ja | ja | ja |
| [Statusregel](#statusregel) | ja | ja | – |

<a id="weergave-sectie"></a>
### A.1 Weergave Sectie

De Weergave Sectie bepaalt hoe de waarden van de druksensoren worden getoond. Ze verandert niets aan wat er gemeten of opgeslagen wordt. De keuzes worden in de browser onthouden.

![De Weergave Sectie](img/weergave_sectie.png)

#### Raw value Display

Hoe de ruwe waarde wordt getoond. Deze groep werkt alleen als Sensor Value op **Raw** staat; anders is ze grijs. Houdt u de muis boven de grijze groep, dan verschijnt de reden:

![De uitleg bij een grijze groep Raw value Display](img/raw_value_display_grijs.png)

Werkt de groep, dan kiest u uit drie weergaven. De **offset** van een druksensor is zijn waarde zonder belasting, gemeten met Meting Voorbereiden.

- **Origineel:** de ruwe waarde zelf.
- **Met offset afgetrokken:** de ruwe waarde min de offset. Zonder belasting is dat 0. Na Meting Voorbereiden springt de keuze vanzelf van Origineel hierheen.
- **Met offset aangepast naar kalibratie-offset:** de ruwe waarde, verschoven zodat het nulpunt gelijk is aan dat tijdens de kalibratie. Dit is de waarde waarmee Norm AutoCal rekent.

#### Sensor Value

Welke waarde de cirkels tonen.

- **Raw:** de ruwe sensorwaarde (0 tot 65535), getoond volgens Raw value Display.
- **Norm AutoCal:** gram, berekend met de kalibratie van Herkalibreer druksensoren. Zijn er offsets gemeten met Meting Voorbereiden, dan corrigeert de pagina voor een nulpunt dat sinds de kalibratie verschoven is. Een druksensor zonder kalibratie toont 0.

Norm AutoCal is alleen te kiezen als er kalibratiedata is. Anders blijft de vorige keuze staan en verschijnt een melding.

#### Kleurnormalisatie

Welk bereik van waarden op de volle grijs- of kleurschaal wordt afgebeeld.

- **Normalised:** per sensorgrid van de laagste tot de hoogste waarde van dit moment. U ziet altijd contrast, maar geen absolute niveaus.
- **MaxFixed:** van 0 tot een vaste maximumwaarde, die u instelt met de schuif of het veld eronder. Bij Raw is dat in ruwe eenheden (1 tot 65535), bij Norm AutoCal in gram (1 tot 3500). Gebruik MaxFixed om metingen met elkaar te vergelijken.

#### Display

- **Grays:** grijstinten, van middengrijs (laag) naar wit (hoog).
- **Colors:** kleur, van grijs via blauw, groen en geel naar rood (hoog).

#### Panels

Met de vinkjes verbergt u secties die u niet nodig heeft: **Snapshots** de Snapshot Sectie, **Stoplichten** de Stoplicht Sectie en **Sensor View** de Sensoren Sectie. Welke vinkjes er zijn, hangt af van de pagina. Op Meting Bekijken is de groep er niet.

<a id="voorbereiding-sectie"></a>
### A.2 Voorbereiding Sectie

![De Voorbereiding Sectie](img/voorbereiding_sectie.png)

#### Meting Voorbereiden

De knop **Meting Voorbereiden (Remove grid offsets en meet Loadcell Tarras)** meet een seconde lang wat de druksensoren en de loadcellen zonder belasting aangeven. Dat nulpunt wordt van de meting afgetrokken.

- **Vóór het klikken** moeten sensorgrids en loadcellen onbelast zijn.
- **Een groene rand** betekent: nog doen. **Een grijze rand** betekent: gedaan, u kunt opnemen.
- **Tijdens het meten** staat op de knop "Bezig met meten...".
- **De melding daarna** noemt per sensor wat er gemeten is. Een sensor die niet meet, wordt overgeslagen.
- **Na Stop** is de rand weer groen: elke opname vraagt een nieuwe voorbereiding.

De meldingen die uw aandacht vragen:

- **"Meting niet voorbereid":** geen enkele sensor meet. Er is niets gemeten en Record blijft grijs. Kijk naar de stoplichten. Dezelfde melding, met een andere uitleg, krijgt u op Grid Kalibreren als u de opname aan het afspelen bent: voorbereiden kan alleen met live metingen. Klik dan eerst op Play om het afspelen te stoppen.
- **"Meting niet voorbereid", met "De loadcell is nog niet gekalibreerd":** een loadcell die metingen stuurt, is op deze pagina nog niet gekalibreerd. De melding noemt welke. Kalibreer hem in het [Loadcell Paneel](#loadcell-paneel); de **?** naast Calibrate geeft de stappen. Klik daarna opnieuw op Meting Voorbereiden. Een loadcell die metingen stuurt, telt als in gebruik.

  ![De melding dat een loadcell nog niet gekalibreerd is](img/loadcell_niet_gekalibreerd.png)

- **"Loadcell kalibratie", met de vraag "Is dat acceptabel?":** de kalibratie van een loadcell die metingen stuurt, is ouder dan een dag. De melding noemt van wanneer ze is. **Ja, ga verder** gaat door met de voorbereiding. **Nee, ik wil eerst een nieuwe kalibratie maken** breekt af; er is dan niets gemeten.

  ![De vraag of een loadcell-kalibratie van meer dan een dag oud acceptabel is](img/loadcell_kalibratie_oud.png)

- **"Voorbereiding mislukt"** (alleen op Grid Kalibreren): een sensorgrid meet wel, maar zijn loadcell niet. De melding noemt welke loadcell ontbreekt. Record blijft grijs.

  ![De voorbereiding mislukt op Grid Kalibreren omdat een loadcell ontbreekt](img/voorbereiding_mislukt.png)

- **Een rode regel "Let op: ..."** (niet op Grid Kalibreren): bij een sensorgrid wijkt het gemeten nulpunt sterk af van dat tijdens de kalibratie. Meestal was het sensorgrid dan niet onbelast. Ontlast het en klik opnieuw op Meting Voorbereiden.

  ![De waarschuwing dat een sensorgrid mogelijk niet onbelast was](img/meting_voorbereid_waarschuwing.png)

De **?** naast de knop geeft de korte uitleg.

#### Kalibratie Details

De knop **Kalibratie Details** toont wat de pagina bij het openen van de SD-kaart heeft geladen: wanneer de kalibratie op de kaart is gezet, per sensor hoeveel druksensoren gekalibreerd zijn en wanneer voor het laatst, en per loadcell de tarra, de schaal en het tijdstip van de laatste Tare of Calibrate. Kon iets niet worden geladen, dan staat dat er ook; de pagina meldt dat bij het openen al met "Kalibratie niet geladen".

<a id="opname-sectie"></a>
### A.3 Opname Sectie

De Opname Sectie bestaat uit het Opname Paneel, tijdens het afspelen de tijdschuif, de grafiek en de balk met de snapshots van de opname (Meting Bekijken en Grid Kalibreren), en na een herkalibratie het Herkalibratie Paneel (Grid Kalibreren).

![De Opname Sectie op Meting Bekijken: het Opname Paneel, de tijdschuif, de grafiek en de balk met de snapshots van de opname](img/meting_bekijken_opname_sectie.png)

![De Opname Sectie op Grid Kalibreren, tijdens het afspelen en na een herkalibratie: daaronder ook het Herkalibratie Paneel](img/opname_sectie_kalibreren.png)

<a id="opname-paneel"></a>
#### Opname Paneel

Opnemen (Grid Kalibreren en Patient Meten):

- **Record** start de opname en wordt rood. De knop is grijs tot de meting is voorbereid.
- **Pause** onderbreekt de opname en wordt oranje. Nog een klik op Pause gaat verder met dezelfde opname.
- **Stop** beëindigt de opname.
- **Opslaan** slaat de opname op de SD-kaart op. Wat al op de kaart staat, kan niet nog een keer worden opgeslagen.
- **Herkalibreer druksensoren** (alleen Grid Kalibreren): zie [Appendix D](#appendix-d).

Afspelen (Meting Bekijken, en op Grid Kalibreren de opname van zojuist):

- **Laden** (Meting Bekijken) haalt een patiëntmeting of een kalibratie-opname van de SD-kaart; zie [Meting Bekijken](#pagina-bekijken).
- **Play** speelt de opname af vanaf het begin; aan het einde begint ze opnieuw. Een klik op Play tijdens het afspelen stopt het afspelen. Op Grid Kalibreren toont de pagina daarna weer de live metingen.
- **Pause** zet het afspelen stil en gaat weer verder. Op Grid Kalibreren staan er twee knoppen Pause: de linker hoort bij Record, de rechter bij Play.

Verder in het paneel:

- **De tekst naast de knoppen** toont de stand: Ready, Recording, Paused, Stopped of Playing, met het aantal metingen (frames). Er zijn ongeveer tien metingen per seconde. Maakte u tijdens de opname snapshots, dan staat hun aantal erachter. Bij een kalibratie-opname waarmee is geherkalibreerd staat erachter "kalibratie-opname" met het tijdstip.
- **sensor_val** en **loadcell_val** (tijdens het afspelen) zijn de waarden van de geselecteerde druksensor en van de loadcell op het getoonde moment.
- **Info** toont de soort meting, het patient-ID, het aantal snapshots in de opname en de aantekening, en of Norm AutoCal de waarden corrigeert met de voorbereiding van die opname. De knop verschijnt zodra de opname is opgeslagen of geladen.

  ![Het venster Recording info](img/recording_info.png)

- **Zoom** (tijdens het afspelen) stelt in hoe ver de rechter grafiek is ingezoomd.
- **single y-axis** (Grid Kalibreren, tijdens het afspelen, als Sensor Value op Norm AutoCal staat) zet beide lijnen van de grafiek op dezelfde verticale as, in gram. Op Meting Bekijken staat dit bij Norm AutoCal altijd aan.
- **y-clip** (bij single y-axis) begrenst die gezamenlijke as tussen de twee ingevulde waarden, zodat een uitschieter de rest niet platdrukt.

<a id="tijdschuif"></a>
#### Tijdschuif

De schuif onder het paneel verschijnt tijdens het afspelen. Verslepen springt naar dat moment in de opname.

<a id="grafiek"></a>
#### Grafiek

![De grafiek van een meting](img/meting_bekijken_grafiek.png)

- **Links** staat de hele opname: in blauw de geselecteerde druksensor (de cirkel met de blauwe rand) en in groen de loadcell van dat sensorgrid. De stippen geven het getoonde moment aan.
- **Rechts** staat hetzelfde, ingezoomd rond het getoonde moment.
- **Klikken of slepen in de grafiek** springt naar dat moment. Een afspelende opname wordt daarbij eerst stilgezet.
- **Pijltjestoetsen:** na een klik in de grafiek gaat pijl rechts één meting verder en pijl links één meting terug. Met Shift ingedrukt zijn het er tien. De pijltjestoetsen werken ook als de tijdschuif is aangeklikt. Staat de cursor in een invoerveld of op een keuzerondje, dan doen ze daar hun gewone werk; klik dan eerst in de grafiek.
- **Een andere druksensor bekijken:** klik op de cirkel daarvan.
- **Rode streepjes op de onderste as** geven aan waar tijdens de opname een snapshot is gemaakt; zie [Snapshots van de opname](#meting-snapshots).

De grafiek is er tijdens het afspelen, als er een druksensor is geselecteerd; bij Play kiest de pagina er zelf een als u dat nog niet deed. Dat is op Meting Bekijken en, voor de opname van zojuist, op Grid Kalibreren. Op Patient Meten kunt u een opname niet afspelen en is er dus geen grafiek.

<a id="meting-snapshots"></a>
#### Snapshots van de opname

Een snapshot die tijdens een opname is gemaakt, ook in een pauze van die opname, wordt met de opname meebewaard: het moment waarop hij is gemaakt en zijn notitie. Op Meting Bekijken, en op Grid Kalibreren terwijl u de opname van zojuist afspeelt, staat daarvoor onder de grafiek een balk.

![De grafiek met drie snapshots als rode streepjes, en daaronder de balk waarmee u ernaartoe springt](img/meting_bekijken_snapshots_balk.png)

- **Snapshots in deze recording:** het aantal. Heeft de opname er geen, dan staat dat er. Dat geldt ook voor elke opname die is opgeslagen voordat het meetsysteem dit kon.
- **Step Back** en **Step Forward** springen naar de vorige en de volgende snapshot, gerekend vanaf het getoonde moment. **Goto First** en **Goto Last** springen naar de eerste en de laatste.
- **Een sprong zet de opname stil** op het moment van die snapshot. De cirkels, de grafiek en de tijdschuif tonen dat moment. Met **Pause** speelt de opname vanaf daar verder.
- **Snapshot 2 van 3** en **Notitie:** staan er zolang het getoonde moment dat van een snapshot is.
- **In de grafiek** is elke snapshot een rood streepje op de onderste as, links en in het ingezoomde deel rechts. Het streepje van de getoonde snapshot is langer.

Deze snapshots horen bij de opname: bij het terugkijken kunt u ze niet wijzigen of weggooien, en er ook geen bijmaken. Maken doet u tijdens de opname; zie de [Snapshot Sectie](#snapshot-sectie). Ook een kalibratie-opname bewaart de snapshots die u tijdens het opnemen maakte.

<a id="herkalibratie-paneel"></a>
#### Herkalibratie Paneel

Het paneel onder de grafiek verschijnt na **Herkalibreer druksensoren**. Het toont de kalibratieronde met het tijdstip, en per sensorgrid ("Module") hoeveel druksensoren **ok** zijn, hoeveel zijn **overgeslagen** en hoeveel **niet belast** waren. **Details** toont per druksensor de uitkomst; **Sluiten** verbergt het paneel. De uitleg staat in [Appendix D](#appendix-d).

<a id="snapshot-sectie"></a>
### A.4 Snapshot Sectie

Met een snapshot markeert u een moment in de opname, met een notitie erbij. De snapshots worden met de opname bewaard; bij het terugkijken springt u ernaartoe (zie [Snapshots van de opname](#meting-snapshots)).

De Snapshot Sectie staat op Patient Meten en Grid Kalibreren. Ze is alleen te gebruiken zolang een opname loopt of in pauze staat: van Record tot Stop. Daarbuiten is ze grijs, ook terwijl u op Grid Kalibreren de opname van zojuist afspeelt. Houd de muis boven een grijze knop of boven het grijze notitieveld; dan verschijnt waarom.

![De grijze Snapshot Sectie, met de uitleg die verschijnt als u de muis boven de knop Snapshot houdt](img/snapshot_grijs_tooltip.png)

- **Snapshot** maakt er een bij. De snapshotknop op een sensor doet hetzelfde.
- **Notitie bij laatste snapshot:** de tekst hoort bij de snapshot die u het laatst maakte (hooguit 200 tekens). Bij een nieuwe snapshot wordt het veld leeg; de eerdere notitie blijft bij haar eigen snapshot. Typ de notitie vóór Stop: daarna is het veld grijs.
- **Clear Snapshots** gooit de snapshots van de lopende opname weg.
- **Snapshots:** toont het aantal van de laatste opname. Bij een nieuwe Record begint de telling opnieuw.

![Een snapshot met een notitie, tijdens een opname](img/snapshot_met_notitie.png)

<a id="stoplicht-sectie"></a>
### A.5 Stoplicht Sectie

De stoplichten tonen per sensor of er metingen binnenkomen.

![De Stoplicht Sectie: alle sensorgrids en loadcellen meten](img/stoplicht_sectie.png)

![Stoplichten: sensor 2 meet niet, sensor 4 heeft geen loadcell](img/stoplichten_rood.png)

- **Cirkel:** het sensorgrid. Groen: het stuurt metingen. Rood: er komt niets binnen (bijvoorbeeld uit, lege batterij of buiten bereik).
- **Vierkant:** de loadcell van dat sensorgrid. Groen: de loadcell stuurt metingen. Rood: geen loadcell aangesloten, of het sensorgrid zelf stuurt niets.
- Staat **alles** rood, dan krijgt de pagina geen antwoord van het meetsysteem.

De **?** rechts legt de kleuren uit. Voor een Onderzoeker staat daar ook informatie voor het opsporen van storingen:

![De uitleg van de stoplichten, met de storingsinformatie voor een Onderzoeker](img/stoplicht_uitleg.png)

- **Geheugen van de server:** het vrije geheugen van het meetsysteem, nu en bij het openen van de pagina, hoe lang het meetsysteem al draait en hoeveel verbindingen zonder verzoek het heeft losgelaten.
- **Haperingen in de live metingen:** de keren dat de metingen in deze browser meer dan twee seconden stilstonden, met wat de pagina van de oorzaak kon zien.
- **Mislukte navigaties:** de keren dat een pagina niet volledig binnenkwam en de Oeps-pagina verscheen (zie [Appendix E](#appendix-e)).
- **Log wissen** maakt beide lijsten leeg.

Geef deze regels door aan de ontwikkelaars als u een storing meldt.

<a id="sensoren-sectie"></a>
### A.6 Sensoren Sectie

De Sensoren Sectie toont de vier sensoren naast elkaar, elk in een eigen Sensor Paneel. Onder de vier panelen verschijnt een paneel voor de geselecteerde sensor.

#### Sensor Paneel

![Twee Sensor Panelen onder belasting, met Norm AutoCal en Colors](img/sensoren_onder_belasting.png)

Van boven naar beneden:

- **3D Surface** toont de waarden als een oppervlak in drie dimensies. Nog een klik gaat terug naar de cirkels.

  ![Een sensorgrid als 3D-oppervlak](img/sensor_3d.png)

- **De cirkels:** elke cirkel is één druksensor, met zijn waarde volgens de Weergave Sectie. Een cirkel met een zwarte rand is gekalibreerd. "No data" betekent dat dit sensorgrid niet meet of niet in de opname voorkomt.
- **Een klik op een cirkel** selecteert die druksensor (blauwe rand). De grafiek toont dan zijn verloop.
- **Het staafdiagram** onder de cirkels toont hoe de waarden over het bereik zijn verdeeld.
- **sum** en **max:** de som en de hoogste waarde van dit sensorgrid.
- **Het zwarte vlak** toont het recente verloop van de waarden van dit sensorgrid.
- **Het Loadcell Paneel:** zie hieronder. Het is er alleen als dit sensorgrid een loadcell heeft die meet.

**Een klik op het paneel zelf** (naast de cirkels) selecteert de sensor: het paneel krijgt een groene rand. Nog een klik maakt de selectie ongedaan.

<a id="loadcell-paneel"></a>
#### Loadcell Paneel

| Niet gekalibreerd | Na Tare | Na Calibrate met 500 g |
|---|---|---|
| ![Loadcell die nooit is gekalibreerd](img/loadcell_voor.png) | ![Loadcell na Tare](img/loadcell_na_tare.png) | ![Loadcell na Calibrate](img/loadcell_na_calibrate.png) |

- **Het gewicht** is wat de loadcell nu meet, in gram.
- **Tare** maakt het huidige gewicht het nulpunt. Gebruik dit met een onbelaste loadcell.
- **Known weight (g)** en **Calibrate** leggen de schaal vast: zet een bekend gewicht op de loadcell, vul dat gewicht in en klik op Calibrate.
- **De ?** naast Calibrate geeft de stappen in volgorde.

Tare en Calibrate gebruiken de middelste waarde van de laatste seconde. Wacht dus tot het getoonde gewicht stil staat. Is alleen het nulpunt verschoven, dan is opnieuw Tare genoeg; de schaal blijft gelden. Meting Voorbereiden doet voor elke loadcell die meet hetzelfde als Tare.

Op Meting Bekijken toont het paneel alleen het gewicht.

**Twee kalibraties.** Het meetsysteem bewaart de kalibratie van de loadcellen twee keer, omdat het om verschillende loadcellen kan gaan:

| Pagina | Kalibratie van | Bestand op de SD-kaart |
|---|---|---|
| Grid Kalibreren | de loadcellen waarmee de sensorgrids worden gekalibreerd (op de 3D-printer) | `loadcellen_voor_gridKalibratie.json` |
| Patient Meten | de loadcellen bij een patiëntmeting | `loadcellen_voor_patientMeting.json` |

- **Bij het openen** haalt elke pagina haar eigen kalibratie van de SD-kaart. Staat daar voor een loadcell niets, dan is die loadcell op die pagina niet gekalibreerd.
- **Calibrate** zet de kalibratie van die ene loadcell meteen op de SD-kaart, in het bestand van de pagina. Onder de knop verschijnt kort "opgeslagen op de SD-kaart". Lukt dat niet, dan meldt de pagina het; de kalibratie geldt dan tot u de pagina opnieuw opent.
- **Tare** alleen wordt niet bewaard: Meting Voorbereiden meet het nulpunt bij elke opname opnieuw.
- **De leeftijd** van een kalibratie is de tijd sinds de laatste Calibrate. Is dat langer dan een dag, dan vraagt Meting Voorbereiden het eerst na.
- **Kalibratie Details**, rechts naast Meting Voorbereiden, toont per loadcell de tarra, de schaal en het tijdstip van de laatste Calibrate.

**Eén loadcell voor alle sensorgrids, of niet.** Een Admin legt in de Algemene Instellingen vast hoe de sensorgrids worden gekalibreerd. Welke keuze geldt, ziet u onderaan **Kalibratie Details** op Grid Kalibreren.

- **Alle sensorgrids worden gekalibreerd met dezelfde loadcell** (één aangepaste printer, één sensorgrid tegelijk): een Calibrate op Grid Kalibreren geldt meteen voor alle vier de sensoren.

  ![De melding onder Calibrate dat de kalibratie voor alle sensoren is opgeslagen](img/loadcell_opgeslagen_alle.png)

  Zijn er meer sensoren tegelijk aangesloten, dan waarschuwt de pagina. De waarschuwing komt één keer; ze komt terug als er eerst een tijd hooguit één sensor was aangesloten.

  ![De waarschuwing dat er meer dan één sensorgrid is aangesloten](img/meerdere_sensorgrids.png)

- **Elke sensorgrid kan gekalibreerd zijn met een andere loadcell** (meer printers, elk met een eigen loadcell): een Calibrate geldt alleen voor de loadcell van die sensor. Zo staat het zolang een Admin niets anders heeft gekozen.

Op Patient Meten speelt deze keuze geen rol: daar heeft elke loadcell altijd zijn eigen kalibratie.

Heeft het meetsysteem nog het ene bestand van vroeger, `loadCellKalibratie.json`, dan gebruiken beide pagina's dat tot er voor de pagina een eigen kalibratie is opgeslagen.

#### Paneel van de geselecteerde sensor

![Het paneel van de geselecteerde sensor](img/geselecteerde_sensor_paneel.png)

- **kalibratie_check:** zolang u de knop ingedrukt houdt, tonen de cirkels van de geselecteerde sensor het nummer van hun kalibratieronde, met een kleur. Zie [Scenario 1, stap 10](#scenario-kalibreren) en [Appendix D](#appendix-d).
- **Enable Sensor** (Grid Kalibreren en Patient Meten): haalt u het vinkje weg, dan doet deze sensor niet meer mee. Hij wordt niet getoond, niet voorbereid en niet opgenomen. Het paneel toont dan "Disabled".

Een klik op het paneel naast de knoppen maakt de selectie ongedaan.

<a id="statusregel"></a>
### A.7 Statusregel

Onderaan staat **Laatste update** met het tijdstip waarop de pagina voor het laatst metingen ontving. Loopt die tijd niet meer, dan komen er geen metingen binnen.

<a id="appendix-b"></a>
## Appendix B: naam en patient-ID plakken uit Excel

Overal waar een meting bij een patiënt hoort (opslaan en laden), vraagt de website om **Naam plus patientID**. Dat veld vult u niet in door te typen, alleen door te plakken. Zo kan er geen tikfout in een patient-ID komen.

1. Selecteer in Excel de twee cellen van de patiënt: de naam (links) en het patient-ID (rechts ernaast), in dezelfde rij.

   ![In Excel de naam en het patient-ID van één rij selecteren](img/excel_selectie.png)

2. Druk op **Ctrl+C**.
3. Klik in het veld op de website en druk op **Ctrl+V**.
4. Controleer onder het veld of **Naam** en **PatientID** van de bedoelde patiënt zijn.

De naam dient alleen voor die controle. Ze wordt niet opgeslagen en niet verstuurd; alleen het patient-ID wordt bij de meting bewaard.

### De regels voor een patient-ID

- Een patient-ID bestaat uit kleine letters en cijfers, hooguit 40 tekens. Geen hoofdletters, spaties of andere tekens. Het enige streepje dat mag, is dat van de prefix `zzz-` van een testpatiënt.
- Het patient-ID mag niets over de naam van de patiënt verraden.
- De woorden `kalibratie` en `andere` kunnen geen patient-ID zijn.
- Twee patiënten met hetzelfde patient-ID kan de website niet onderscheiden. Laat Excel dubbele waarden markeren (Voorwaardelijke opmaak > Markeringsregels voor cellen > Dubbele waarden).

### Testpatiënten

Voor proeven, oefenen en demonstraties gebruikt u een **testpatiënt**. Het patient-ID van een testpatiënt begint met de prefix `zzz-`, gevolgd door kleine letters en cijfers: bijvoorbeeld `zzz-1` of `zzz-proefbrace2`. Zet testpatiënten gewoon in het Excel-bestand, met een naam en zo'n ID.

Plakt u als Onderzoeker bij het opslaan een patient-ID zonder `zzz-`, dan vraagt de pagina "Is dit een echte patient of een test?". Antwoordt u **het betreft een test**, dan wordt het veld leeggemaakt met deze melding:

![De melding dat het patient-ID van een test met zzz- had moeten beginnen](img/geen_testprefix.png)

Bij het laden komt de vraag niet.

### Als het plakken wordt geweigerd

De reden staat in rood onder het veld:

![Een geweigerd patient-ID](img/recording_opslaan_fout.png)

| Melding | Wat er aan de hand is |
|---|---|
| "Selecteer in Excel precies 2 naastgelegen cellen van een rij: de naam en het patient-ID." | U heeft één cel, meer dan twee cellen of cellen uit verschillende rijen gekopieerd. |
| "Een van de twee cellen is leeg. ..." | De naam of het patient-ID ontbreekt in Excel. |
| "Het patient-ID mag geen hoofdletters bevatten, alleen kleine letters en cijfers." | Pas het patient-ID in Excel aan. |
| "Het patient-ID mag alleen kleine letters en cijfers bevatten (eventueel na de testprefix zzz-)." | Het patient-ID bevat een spatie, een streepje of een ander teken. Pas het in Excel aan. |
| "... kan geen patient-ID zijn." | Het woord is gereserveerd (`kalibratie`, `andere`). |

De **?** naast het veld toont de uitleg ook op de website.

<a id="appendix-c"></a>
## Appendix C: wat waar wordt opgeslagen

Alles wat u opslaat, gaat naar de SD-kaart in het meetsysteem. Als Onderzoeker krijgt u bij elk opslaan hetzelfde bestand ook op uw laptop, onder dezelfde naam, in de downloadmap van de browser. Dat gebeurt meteen bij de klik. Mislukt het opslaan op de kaart, dan heeft u dus nog de kopie op uw laptop; de melding zegt dat erbij.

| Wat | Map op de SD-kaart | Bestandsnaam |
|---|---|---|
| Opname van een patiënt | `patientmetingen/<patient-ID>/` | `recording_<patient-ID>_<datum en tijd>_org.json` |
| Kalibratie-opname | `kalibraties/` | `recording_kalibratie_<datum en tijd>_org.json` |
| De geldende kalibratie van de druksensoren | `current_state/` | `sensorgridKalibratie.json` |
| De kalibratie van de loadcellen voor de gridkalibratie | `current_state/` | `loadcellen_voor_gridKalibratie.json` |
| De kalibratie van de loadcellen voor de patiëntmeting | `current_state/` | `loadcellen_voor_patientMeting.json` |

- **Een opname bevat ook de snapshots die tijdens die opname zijn gemaakt:** van elke snapshot het nummer van de meting waarop hij is gemaakt en de notitie.
- **Datum en tijd** in de naam zijn die van het opslaan, in de vorm `2026-11-14T13-27-05`.
- **Een bestand op de kaart wordt nooit overschreven.** Opnieuw opslaan van dezelfde opname of serie kan niet. Alleen de drie bestanden van de geldende kalibratie worden vervangen; de vorige versie blijft ernaast staan.
- **Laden** (Meting Bekijken) haalt de metingen van een patiënt op, of een kalibratie-opname.

<a id="appendix-d"></a>
## Appendix D: herkalibreren in detail

### Wat de opname moet bevatten

Herkalibreer druksensoren zoekt per druksensor een **trap van elf treden** in de kracht van de loadcell: onbelast, vijf treden omhoog, vier treden omlaag en weer onbelast. De trap is **ongeveer 1500 g hoog**, met treden van ongeveer 300 g. Een trap lager dan 1200 g of hoger dan 1800 g wordt afgekeurd. De treden moeten minstens 120 g van elkaar liggen en elk lang genoeg duren om vlak te zijn (ongeveer tien seconden). Uit de vijf krachtniveaus en het nulpunt volgen zes punten ("knopen") die samen de kalibratie van die druksensor vormen: bij welke ruwe waarde hoort welk aantal gram. Krachten boven de top van de trap schat de website door de laatste lijn door te trekken; daar is de waarde minder zeker.

De afbeeldingen hieronder zijn van een eerdere opname, met hogere trappen (ongeveer 2,6 kg). De vorm is hetzelfde, maar zo'n hoge trap wordt nu afgekeurd.

![Eén krachttrap: in groen de kracht van de loadcell, in blauw de druksensor waarop gedrukt wordt](img/kalibratie_opname_grafiek.png)

Deze grafiek ziet u op Grid Kalibreren door na Stop op **Play** te klikken ([Scenario 1, stap 7](#scenario-kalibreren)). Een eerder opgeslagen kalibratie-opname bekijkt u op [Meting Bekijken](#pagina-bekijken). Daar ziet een opname van zes druksensoren er zo uit: zes trappen achter elkaar, waarbij de blauwe lijn alleen de trap volgt waarin de printer op de geselecteerde druksensor drukte.

![Een kalibratie-opname van zes druksensoren](img/kalibratie_bekijken.png)

### Wanneer de knop te gebruiken is

De knop is te gebruiken als de opname gestopt is of wordt afgespeeld, en er voor minstens één druksensor een geldige trap in zit. Is de knop grijs, dan zegt de pagina waarom als u de muis erboven houdt:

![De uitleg bij een grijze knop Herkalibreer druksensoren](img/herkalibreer_grijs.png)

| Uitleg | Wat u doet |
|---|---|
| "De opname loopt nog. ..." | Klik eerst op Stop. |
| "Er is nog geen recording. ..." | Neem eerst een kalibratie-opname op. |
| "In deze recording heeft geen enkele sensor een loadcell. ..." | Zonder loadcell is er geen referentie. Sluit de loadcell aan en neem opnieuw op. |
| "De kalibratie-trappen in deze recording zijn ... g hoog. ..." | De trappen zijn lager dan 1200 g of hoger dan 1800 g. Meestal is bij Calibrate een verkeerd gewicht ingevuld: kalibreer de loadcell opnieuw. Klopt de loadcell, kijk dan de instelling van de printer na. Neem daarna opnieuw op. |
| "In deze recording is geen kalibratie-trap (11 treden) gevonden: ..." | De printer heeft zijn parcours niet (volledig) afgelegd tijdens de opname, of de loadcell was niet gekalibreerd. |

### Het resultaat lezen

Per sensorgrid ("Module") staan drie aantallen:

- **ok:** de druksensor heeft een nieuwe kalibratie gekregen.
- **overgeslagen:** er was een poging, maar de trap voldeed niet. De druksensor houdt zijn vorige kalibratie.
- **niet belast:** op deze druksensor is in deze opname niet gedrukt. Ook hij houdt zijn vorige kalibratie.

**Details** toont een regel per druksensor die ok is of is overgeslagen:

![De details van een herkalibratie](img/herkalibratie_details.png)

- **idx** is het nummer van de druksensor binnen het sensorgrid, **treden** het aantal gevonden treden en **versie** de kalibratieronde.
- Bij **ok** staan de zes knopen, als ruwe waarde → gram.
- Bij **skipped** staat de reden. De reden begint met een code:

| Code | Betekenis |
|---|---|
| H2 | Er zijn niet precies elf treden gevonden. |
| H3 | De kracht loopt niet op elke trede op, of daarna niet af. |
| H4 | Een trede op de heenweg en dezelfde trede op de terugweg verschillen te veel in kracht. |
| H5 | Een trede is onrustig: de kracht of de sensorwaarde schommelt te veel. |
| H6 | De zes knopen zijn niet goed te onderscheiden, of de druksensor reageert te weinig. |
| H7 | De trap is lager dan 1200 g of hoger dan 1800 g. Vaak is dan bij Calibrate een verkeerd gewicht ingevuld. |

Staat er "geen enkele sensor goedgekeurd", dan is er niets gewijzigd en ook niets naar de kaart geschreven.

### Naar de SD-kaart

Als er minstens één druksensor ok is, zet de pagina na het herkalibreren meteen twee dingen op de SD-kaart: de kalibratie van de loadcellen voor de gridkalibratie en die van de druksensoren. Alleen de sensorgrids waarin een druksensor is bijgewerkt worden vervangen; de andere blijven op de kaart zoals ze waren. De melding **Kalibratie opgeslagen** noemt de ronde en het aantal bijgewerkte druksensoren.

Verschijnt **Kalibratie niet opgeslagen**, dan geldt de nieuwe kalibratie alleen in deze browser. Bij het opnieuw openen van de pagina wordt weer geladen wat op de kaart staat. Meld dit aan een Admin.

### Kalibratierondes en kalibratie_check

Elke herkalibratie die iets wijzigt, is een nieuwe **ronde** met een oplopend nummer. Elke druksensor onthoudt het nummer van de ronde waarin hij voor het laatst is gelukt. kalibratie_check vergelijkt dat met de laatste ronde: groen is gelijk, oranje is één ronde achter, rood twee of meer, zwart is nooit gekalibreerd.

Het nummer van de ronde wordt bepaald bij het opslaan op de kaart. Het nummer in de melding **Kalibratie opgeslagen** is daarom leidend.

<a id="appendix-e"></a>
## Appendix E: als iets niet gaat zoals verwacht

| Wat u ziet | Wat u kunt doen |
|---|---|
| De website opent niet. | Controleer of uw laptop met het wifi-netwerk SCOLIOSE is verbonden en of het meetsysteem aan staat. Sommige laptops verlaten een netwerk zonder internet vanzelf; verbind dan opnieuw. |
| De pagina **"Oeps, het navigeren mislukte."** (zie de afbeelding onder de tabel) | Een pagina kwam niet volledig binnen. Klik op **Home**; daarna werkt alles weer. Onder de knop staat tussen haakjes de reden. De keren dat dit gebeurde staan ook in de **?** van de stoplichten. |
| U komt onverwacht op de inlogpagina. | Uw inlog is verlopen (na drie uur) of het meetsysteem is opnieuw opgestart. Log opnieuw in. |
| Een cirkel of vierkant in de stoplichten is rood. | Dat sensorgrid of die loadcell stuurt geen metingen. Controleer of de sensor aan staat, of de batterij vol is en of de loadcell is aangesloten. |
| Alle stoplichten zijn rood. | De pagina krijgt geen antwoord van het meetsysteem. Wacht een paar seconden; tijdens opslaan en laden kan dit kort voorkomen. Blijft het zo, controleer dan de wifi-verbinding. |
| De metingen staan een paar seconden stil en gaan dan verder. | Een korte storing in de verbinding. Een lopende opname mist dan die seconden. De **?** van de stoplichten toont wanneer het gebeurde en wat de pagina van de oorzaak kon zien. |
| **Record** is grijs. | De meting is nog niet voorbereid. Klik op Meting Voorbereiden. |
| **Snapshot** is grijs. | Snapshots maakt u tijdens een opname. Klik eerst op Record. |
| "Meting niet voorbereid". | Geen enkele sensor meet. Kijk naar de stoplichten. |
| "Voorbereiding mislukt" op Grid Kalibreren. | Een loadcell ontbreekt. Sluit hem aan, wacht tot zijn vierkant groen is en klik opnieuw. |
| "De loadcell is nog niet gekalibreerd." | Een loadcell die metingen stuurt, is op deze pagina niet gekalibreerd. Kalibreer hem in het Loadcell Paneel en klik opnieuw op Meting Voorbereiden. |
| "De laatste loadcell kalibratie is van ..." | De kalibratie is ouder dan een dag. Kies **Ja, ga verder**, of kalibreer de loadcell opnieuw. |
| "Loadcell-kalibratie niet opgeslagen" na Calibrate. | De SD-kaart kon niet worden beschreven; de melding noemt de reden. De kalibratie geldt tot u de pagina opnieuw opent. Meld dit aan een Admin. |
| "Meerdere sensorgrids aangesloten" op Grid Kalibreren. | Volgens de Algemene Instellingen wordt er met één printer en één loadcell gekalibreerd. Sluit één sensorgrid tegelijk aan. Kalibreert u met meer printers tegelijk, vraag dan een Admin om de instelling te wijzigen. |
| **Herkalibreer druksensoren** is grijs. | Houd de muis erboven; zie [Appendix D](#appendix-d). |
| **Norm AutoCal** is niet te kiezen. | Er is nog geen kalibratie. Herkalibreer eerst de druksensoren. |
| Alle cirkels tonen 0 bij Norm AutoCal. | Deze druksensoren zijn niet gekalibreerd. Controleer het met kalibratie_check. |
| "Kalibratie niet geladen" bij het openen van Grid Kalibreren of Patient Meten. | De kalibratie kon niet van de SD-kaart worden gehaald. De melding noemt de reden. De pagina werkt dan met de kalibratie die nog in de browser staat; die kan verouderd zijn. Meld dit aan een Admin. |
| "Opslaan mislukt", met "Geen SD-kaart gevonden." | Er zit geen SD-kaart in het meetsysteem, of die wordt niet herkend. Het bestand staat wel op uw laptop. |
| "Opslaan mislukt" of "Laden mislukt", met "Geen verbinding met de server." | De verbinding met het meetsysteem viel weg. Controleer de wifi en probeer het opnieuw. |
| De lijst bij Laden is leeg. | Voor dit patient-ID is niets opgeslagen. Controleer of u de juiste rij uit Excel heeft gekopieerd. |
| Een knop is grijs en u weet niet waarom. | Houd de muis er even boven. |

![De Oeps-pagina](img/oeps.png)

Komt u er niet uit, noteer dan wat u deed en welke melding u kreeg, neem de regels uit de **?** van de stoplichten over, en geef dat door aan de ontwikkelaars.
