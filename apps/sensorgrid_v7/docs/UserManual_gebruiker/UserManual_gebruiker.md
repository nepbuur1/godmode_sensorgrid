# Handleiding SensorGrid voor de Gebruiker

Deze handleiding is voor iedereen die met een account van de rol **Gebruiker** werkt. Met die rol kunt u:

- een patiënt meten en de meting opslaan, en tijdens de opname snapshots maken: momenten die u markeert, met een notitie erbij;
- een eerdere meting terugkijken en naar die snapshots springen.

Kalibreren en het beheren van accounts horen bij de rol Onderzoeker. Die rol heeft een eigen handleiding (UserManual_onderzoeker); wat hier staat, is daar een deel van.

De handleiding heeft drie delen. **Deel 1** loopt aan de hand van scenario's door het werk. **Deel 2** beschrijft per pagina wat erop staat. De **appendices** leggen elk onderdeel van de meetpagina's uit; de tekst verwijst daarheen met koppelingen.

Wilt u alleen het gewone verloop in het kort, lees dan de [Quickstart Guide](../QuickstartGuide_gebruiker/QuickstartGuide_gebruiker.html).

De schermafbeeldingen zijn gemaakt met nagebootste meetwaarden en met de bestanden van een testpatiënt. De namen en patient-ID's in de afbeeldingen zijn verzonnen.

## Inhoud

- [Wat u nodig heeft](#nodig)
- [De website in het kort](#kort)
- [Deel 1: scenario's](#deel1)
  - [Scenario 1: een patiënt meten](#scenario-meten)
  - [Scenario 2: een meting terugkijken](#scenario-bekijken)
  - [Scenario 3: de eerste keer inloggen](#scenario-inloggen)
- [Deel 2: de pagina's één voor één](#deel2)
  - [Patient Meten](#pagina-meten)
  - [Meting Bekijken](#pagina-bekijken)
  - [Inloggen, Home en de navigatiebalk](#pagina-home)
  - [Mijn account](#pagina-account)
- [Appendix A: de secties en panelen van de meetpagina's](#appendix-a)
  - [A.1 Weergave Sectie](#weergave-sectie)
  - [A.2 Voorbereiding Sectie](#voorbereiding-sectie)
  - [A.3 Opname Sectie](#opname-sectie)
  - [A.4 Snapshot Sectie](#snapshot-sectie)
  - [A.5 Stoplicht Sectie](#stoplicht-sectie)
  - [A.6 Sensoren Sectie](#sensoren-sectie)
  - [A.7 Statusregel](#statusregel)
- [Appendix B: naam en patient-ID plakken uit Excel](#appendix-b)
- [Appendix C: als iets niet gaat zoals verwacht](#appendix-c)

<a id="nodig"></a>
## Wat u nodig heeft

- **Een laptop of tablet met een browser** (bijvoorbeeld Chrome of Edge).
- **Het meetsysteem staat aan.** Het meetsysteem maakt zelf een wifi-netwerk; de website staat op het meetsysteem en niet op internet.
- **Een account.** Een Onderzoeker maakt dat voor u aan en geeft u een gebruikersnaam en een wachtwoord.
- **Het Excel-bestand met de patiënten**, met in twee kolommen naast elkaar de naam (links) en het patient-ID (rechts). Een patient-ID typt u nooit over: u plakt het uit Excel. Zie [Appendix B](#appendix-b).

Zo komt u op de website:

1. Verbind uw laptop met het wifi-netwerk **SCOLIOSE**. Het wachtwoord van dit netwerk kunt u opvragen bij de ontwikkelaars. Het netwerk heeft geen internet; dat is normaal.
2. Open de browser en ga naar **http://192.168.4.1**.
3. Log in met uw gebruikersnaam en wachtwoord.

<a id="kort"></a>
## De website in het kort

Na het inloggen komt u op **Home**. Bovenaan elke pagina staat de navigatiebalk:

- links de pagina's: **Home**, **Patient Meten** en **Meting Bekijken**, en als laatste **Quickstart Guide** (het gewone verloop in het kort) en **User Manual** (deze handleiding). Die twee openen in een nieuw tabblad, zodat de pagina waarop u werkt open blijft;
- rechts uw gebruikersnaam. Een klik daarop opent een menu met **Mijn Account** en **Uitloggen**.

| Pagina | Waarvoor |
|---|---|
| Patient Meten | Een meting opnemen en opslaan, en tijdens de opname snapshots maken. |
| Meting Bekijken | Een opgeslagen meting van een patiënt laden en afspelen, en naar de snapshots van die meting springen. |

De twee meetpagina's zijn uit dezelfde onderdelen opgebouwd. Deze handleiding noemt die onderdelen **secties**, van boven naar beneden: de Weergave Sectie, de Voorbereiding Sectie, de Opname Sectie, de Snapshot Sectie, de Stoplicht Sectie en de Sensoren Sectie. Niet elke pagina heeft ze alle zes. [Appendix A](#appendix-a) legt ze één voor één uit.

Vier dingen gelden op alle pagina's:

- **Alles wordt op het meetsysteem opgeslagen**, op de SD-kaart daarin. U hoeft geen bestanden op uw laptop te bewaren.
- **Wat u opslaat, hoort altijd bij een patiënt.** Wilt u oefenen of iets uitproberen, gebruik dan een testpatiënt; zie [Appendix B](#testpatienten).
- **Een knop die grijs is, kunt u op dat moment niet gebruiken.** Houd de muis er even boven; bij de meeste grijze knoppen verschijnt dan waarom.
- **De pagina vraagt het na voordat u iets kwijtraakt.** Verlaat u een pagina met een meting die nog niet is opgeslagen, dan volgt eerst de vraag of u dat zeker weet.

<a id="deel1"></a>
## Deel 1: scenario's

<a id="scenario-meten"></a>
### Scenario 1: een patiënt meten

*U gaat de druk meten bij een patiënt. De sensorgrids liggen bijvoorbeeld op een pelotte van de aanmeettafel, of zitten in de brace. Het Excel-bestand met de patiënten staat open.*

1. **Open de pagina Patient Meten.** De pagina haalt eerst de actuele kalibratie van het meetsysteem op; dat gaat vanzelf en duurt een paar seconden.

   ![De pagina Patient Meten direct na het openen](img/patient_meten_start.png)

2. **Controleer de [stoplichten](#stoplicht-sectie).** Onder elke sensor staan een cirkel (het sensorgrid) en een vierkant (de loadcell van dat sensorgrid). Alles wat u gebruikt, hoort groen te zijn. Wordt een loadcell niet gebruikt, dan is een rood vierkant in orde.

3. **Klik op [Meting Voorbereiden](#voorbereiding-sectie) terwijl er nog geen krachten zijn.** Doe dit dus vóór het aandraaien van de pelottes of het aantrekken van de brace. De pagina meet het nulpunt van de sensoren, zodat ze dat van de meting kan aftrekken. Gebruikt u een loadcell, dan kan de pagina eerst iets over de kalibratie daarvan melden; zie [Meting Voorbereiden](#voorbereiding-sectie).

   ![De melding na Meting Voorbereiden](img/meting_voorbereid.png)

   De rand van de knop is nu grijs in plaats van groen, en **Record** is te gebruiken. Zolang de voorbereiding niet gelukt is, is Record grijs:

   ![Record is grijs tot de meting is voorbereid](img/record_grijs_tooltip.png)

4. **Klik op Record** en breng de krachten aan: draai de pelottes aan of trek de brace aan. De knop is rood en ernaast loopt het aantal metingen op (ongeveer tien per seconde).

   ![Een lopende opname](img/opname_loopt.png)

5. **Maak op de momenten die ertoe doen een snapshot**, en typ er een notitie bij. Dat kan zo vaak als u wilt, zolang de opname loopt of in pauze staat; daarvoor en daarna is de knop grijs. Een snapshot wordt met de meting bewaard: bij het terugkijken ziet u waar hij is gemaakt, met de notitie. Zie de [Snapshot Sectie](#snapshot-sectie).

   ![Een snapshot met een notitie](img/snapshot_met_notitie.png)

6. **Klik op Stop.** Het venster **Recording opslaan** opent vanzelf.

7. **Kopieer de naam en het patient-ID uit Excel.** Selecteer in Excel de cel met de naam en de cel rechts ernaast met het patient-ID, in dezelfde rij, en druk op Ctrl+C.

   ![In Excel de naam en het patient-ID van één rij selecteren](img/excel_selectie.png)

8. **Plak in het venster.** Klik in het veld **Naam plus patientID** en druk op Ctrl+V. Controleer onder het veld of **Naam** en **PatientID** van de bedoelde patiënt zijn. Typ zo nodig een aantekening en klik op **Opslaan**. Heeft u tijdens de opname snapshots gemaakt, dan meldt het venster dat die in de meting worden bewaard.

   ![Het venster Recording opslaan, ingevuld voor een testpatiënt](img/recording_opslaan_ingevuld.png)

   Onder de knop Opslaan verschijnt kort "opgeslagen op de SD-kaart".

   ![De melding na het opslaan](img/recording_opgeslagen.png)

9. **Volgende meting?** Maak de sensoren weer onbelast en begin opnieuw bij stap 3. Na Stop is Record weer grijs: elke opname heeft haar eigen voorbereiding nodig.

10. **Klaar?** Klik rechtsboven op uw gebruikersnaam en kies **Uitloggen**.

Let op: een nieuwe opname vervangt de vorige. Sla een meting dus op voordat u de volgende start.

<a id="scenario-bekijken"></a>
### Scenario 2: een meting terugkijken

*U wilt een eerdere meting terugzien en het interessante moment opzoeken.*

1. **Open Meting Bekijken en klik op Laden.** Plak de naam en het patient-ID uit Excel. Onder het veld verschijnen de metingen van deze patiënt, de nieuwste bovenaan, met datum, tijd en grootte.

   ![De lijst met metingen van een patiënt](img/recording_laden_lijst.png)

2. **Klik op de meting.** Het laden van een lange meting duurt ongeveer tien seconden. Daarna speelt de meting vanzelf af.

   ![Een geladen meting, stilgezet op het moment met de hoogste druk](img/meting_bekijken.png)

3. **Ga grof naar het juiste moment** door de [tijdschuif](#tijdschuif) onder de knoppen te verslepen, of door in de [grafiek](#grafiek) te klikken.

4. **Ga daarna precies naar het juiste moment met de pijltjestoetsen.** Klik eerst in de grafiek. Daarna gaat **pijl rechts** één meting verder en **pijl links** één meting terug (een tiende seconde). Met **Shift** ingedrukt gaat het tien keer zo snel: een seconde per toetsaanslag.

5. **Spring naar de snapshots van de meting.** Onder de grafiek staat een balk met de snapshots die tijdens de opname zijn gemaakt; in de grafiek zijn dat de rode streepjes op de onderste as. **Step Forward** en **Step Back** springen naar de volgende en de vorige snapshot, **Goto First** en **Goto Last** naar de eerste en de laatste. De meting wordt daarbij stilgezet, en de balk toont de notitie van die snapshot. Zie [Snapshots van de meting](#meting-snapshots).

   ![De grafiek met drie snapshots als rode streepjes, en daaronder de balk waarmee u ernaartoe springt](img/meting_bekijken_snapshots_balk.png)

6. **Klik op een cirkel** om het verloop van die ene druksensor in de grafiek te zien.

<a id="scenario-inloggen"></a>
### Scenario 3: de eerste keer inloggen

*U heeft net een account gekregen.*

1. Verbind met het wifi-netwerk SCOLIOSE, ga naar http://192.168.4.1 en log in met de gebruikersnaam en het wachtwoord die u gekregen heeft.
2. Klik rechtsboven op uw gebruikersnaam en kies **Mijn Account**.
3. Vul bij **Wachtwoord wijzigen** uw huidige wachtwoord in en twee keer een nieuw wachtwoord, en klik op **Wijzigen**.

Een wachtwoord heeft 5 tot 20 tekens en bestaat uit kleine letters, cijfers en de tekens `_ ! . ?`.

<a id="deel2"></a>
## Deel 2: de pagina's één voor één

<a id="pagina-meten"></a>
### Patient Meten

Op deze pagina neemt u een meting op. U ziet hier niet wat de sensoren meten, wel of ze meten (de stoplichten). Het verloop staat in [Scenario 1](#scenario-meten).

![De secties van de pagina Patient Meten](img/secties_overzicht.png)

| Sectie | Wat ervan op deze pagina staat |
|---|---|
| [Weergave Sectie](#weergave-sectie) | Panels: de vinkjes Snapshots en Stoplichten. |
| [Voorbereiding Sectie](#voorbereiding-sectie) | Meting Voorbereiden, de **?** en Kalibratie Details. |
| [Opname Sectie](#opname-sectie) | Record, Pause, Stop en Opslaan; na het opslaan ook Info. |
| [Snapshot Sectie](#snapshot-sectie) | Snapshot en Clear Snapshots; te gebruiken tijdens een opname. |
| [Stoplicht Sectie](#stoplicht-sectie) | De stoplichten van de vier sensoren. |
| [Statusregel](#statusregel) | Het tijdstip van de laatste meting. |

Na Stop opent het venster **Recording opslaan** vanzelf. Klikt u daar op **Afbreken**, dan is de meting niet opgeslagen maar ook niet weg: de knop **Opslaan** in de Opname Sectie opent het venster opnieuw. Doe dat voordat u een nieuwe opname start, want die vervangt de vorige.

Verlaat u de pagina met een meting die nog niet is opgeslagen, dan vraagt de pagina het eerst na:

![De vraag bij het verlaten van de pagina](img/pagina_verlaten.png)

- **Ja:** u verlaat de pagina en de niet-opgeslagen gegevens zijn weg.
- **Nee, afbreken:** u blijft op de pagina en kunt alsnog opslaan.

Bij het sluiten of verversen van het tabblad stelt de browser zelf een vergelijkbare vraag.

<a id="pagina-bekijken"></a>
### Meting Bekijken

Op deze pagina laadt u een opgeslagen meting en speelt u die af. De pagina toont nooit wat de sensoren nu meten, alleen wat er in de geladen meting staat. Het verloop staat in [Scenario 2](#scenario-bekijken).

![De secties van de pagina Meting Bekijken](img/secties_meting_bekijken.png)

| Sectie | Wat ervan op deze pagina staat |
|---|---|
| [Weergave Sectie](#weergave-sectie) | Display (Grays of Colors). |
| [Opname Sectie](#opname-sectie) | Play, Pause, Laden en Info, de [tijdschuif](#tijdschuif), de [grafiek](#grafiek) en de balk met de [snapshots van de meting](#meting-snapshots). |
| [Sensoren Sectie](#sensoren-sectie) | De vier Sensor Panelen. |

De waarden staan hier altijd in gram, met een vaste kleurschaal.

<a id="pagina-home"></a>
### Inloggen, Home en de navigatiebalk

![De inlogpagina](img/inloggen.png)

- **Gebruikersnaam:** wordt altijd in kleine letters geschreven, ook als u hoofdletters typt.
- **Login** is grijs tot beide velden zijn ingevuld. Na een mislukte poging moet u een seconde wachten.
- **Wachtwoord vergeten:** vul uw gebruikersnaam in en klik op deze knop. Er verschijnt aan wie u het moet vragen; voor een Gebruiker is dat een Onderzoeker of Admin. Die stelt een nieuw wachtwoord voor u in. Wijzig het daarna zelf onder Mijn Account.
- Na drie uur verloopt uw inlog, en ook als het meetsysteem opnieuw is opgestart. U logt dan opnieuw in.

![De pagina Home](img/home.png)

Home toont de vraag "Wat wilt u doen?" met een knop voor elke meetpagina. De knoppen doen hetzelfde als de koppelingen in de navigatiebalk.

![Het menu rechtsboven](img/gebruikersmenu.png)

<a id="pagina-account"></a>
### Mijn account

![De pagina Mijn account](img/mijn_account.png)

- **Wachtwoord wijzigen:** vul uw huidige wachtwoord in en twee keer het nieuwe, en klik op **Wijzigen**.
- **Account verwijderen:** verwijdert uw eigen account helemaal. Daarna kunt u niet meer inloggen. Gebruik dit alleen als u het account niet meer nodig heeft. De opgeslagen metingen blijven staan.

<a id="appendix-a"></a>
## Appendix A: de secties en panelen van de meetpagina's

| Sectie | Patient Meten | Meting Bekijken |
|---|---|---|
| [Weergave Sectie](#weergave-sectie) | ja | ja |
| [Voorbereiding Sectie](#voorbereiding-sectie) | ja | – |
| [Opname Sectie](#opname-sectie) | ja | ja |
| [Snapshot Sectie](#snapshot-sectie) | ja | – |
| [Stoplicht Sectie](#stoplicht-sectie) | ja | – |
| [Sensoren Sectie](#sensoren-sectie) | – | ja |
| [Statusregel](#statusregel) | ja | – |

De afbeeldingen met de namen van de secties staan bij [Patient Meten](#pagina-meten) en [Meting Bekijken](#pagina-bekijken).

<a id="weergave-sectie"></a>
### A.1 Weergave Sectie

De Weergave Sectie bepaalt wat u ziet. Ze verandert niets aan wat er gemeten of opgeslagen wordt. De keuzes worden in de browser onthouden.

#### Display

Op Meting Bekijken kiest u hoe de waarden worden getoond:

- **Grays:** grijstinten, van middengrijs (laag) naar wit (hoog).
- **Colors:** kleur, van grijs via blauw, groen en geel naar rood (hoog).

#### Panels

Op Patient Meten verbergt u met de vinkjes secties die u niet nodig heeft: **Snapshots** de Snapshot Sectie en **Stoplichten** de Stoplicht Sectie.

<a id="voorbereiding-sectie"></a>
### A.2 Voorbereiding Sectie

#### Meting Voorbereiden

De knop **Meting Voorbereiden (Remove grid offsets en meet Loadcell Tarras)** meet een seconde lang wat de druksensoren en de loadcellen zonder belasting aangeven. Dat nulpunt wordt van de meting afgetrokken.

- **Vóór het klikken** moeten sensorgrids en loadcellen onbelast zijn.
- **Een groene rand** betekent: nog doen. **Een grijze rand** betekent: gedaan, u kunt opnemen.
- **Tijdens het meten** staat op de knop "Bezig met meten...".
- **De melding daarna** noemt per sensor wat er gemeten is. Een sensor die niet meet, wordt overgeslagen.
- **Na Stop** is de rand weer groen: elke opname vraagt een nieuwe voorbereiding.

Deze meldingen vragen uw aandacht:

- **"Meting niet voorbereid":** geen enkele sensor meet. Er is niets gemeten en Record blijft grijs. Kijk naar de stoplichten.

  ![De melding als geen enkele sensor meet](img/meting_niet_voorbereid.png)

- **Een rode regel "Let op: ...":** bij een sensorgrid wijkt het gemeten nulpunt sterk af van dat tijdens de kalibratie. Meestal was het sensorgrid dan niet onbelast. Ontlast het en klik opnieuw op Meting Voorbereiden.

  ![De waarschuwing dat een sensorgrid mogelijk niet onbelast was](img/meting_voorbereid_waarschuwing.png)

- **"Meting niet voorbereid", met "De loadcell is nog niet gekalibreerd":** een loadcell die metingen stuurt, is nog niet gekalibreerd. De melding noemt welke. Vraag een Onderzoeker om de loadcell te kalibreren; daarna kunt u verder.

  ![De melding dat een loadcell nog niet gekalibreerd is](img/loadcell_niet_gekalibreerd.png)

- **"Loadcell kalibratie", met de vraag "Is dat acceptabel?":** de kalibratie van een loadcell is ouder dan een dag. De melding noemt van wanneer ze is. **Ja, ga verder** gaat door met de voorbereiding. **Nee, ik wil eerst een nieuwe kalibratie maken** breekt af; er is dan niets gemeten. Vraag in dat geval een Onderzoeker om de loadcell opnieuw te kalibreren.

  ![De vraag of een loadcell-kalibratie van meer dan een dag oud acceptabel is](img/loadcell_kalibratie_oud.png)

De **?** naast de knop geeft de korte uitleg.

#### Kalibratie Details

De knop **Kalibratie Details** toont welke kalibratie de pagina bij het openen van het meetsysteem heeft opgehaald en van wanneer die is. Dit is ter informatie. Kon de kalibratie niet worden opgehaald, dan meldt de pagina dat bij het openen al met "Kalibratie niet geladen"; meld dat aan een Onderzoeker voordat u gaat meten.

<a id="opname-sectie"></a>
### A.3 Opname Sectie

De Opname Sectie bestaat uit het Opname Paneel en, op Meting Bekijken, de tijdschuif, de grafiek en de balk met de snapshots van de meting.

![De Opname Sectie op Meting Bekijken: het Opname Paneel, de tijdschuif, de grafiek en de balk met de snapshots van de meting](img/meting_bekijken_opname_sectie.png)

<a id="opname-paneel"></a>
#### Opname Paneel

Opnemen (Patient Meten):

- **Record** start de opname en wordt rood. De knop is grijs tot de meting is voorbereid.
- **Pause** onderbreekt de opname en wordt oranje. Nog een klik op Pause gaat verder met dezelfde opname.

  ![Een onderbroken opname](img/opname_pauze.png)

- **Stop** beëindigt de opname en opent het venster **Recording opslaan**.
- **Opslaan** opent dat venster opnieuw, zolang de opname nog niet is opgeslagen. Wat al is opgeslagen, kan niet nog een keer worden opgeslagen; dat is ook niet nodig.

Afspelen (Meting Bekijken):

- **Laden** haalt een meting van een patiënt op.
- **Play** speelt de meting af vanaf het begin; aan het einde begint ze opnieuw. Een klik op Play tijdens het afspelen stopt het afspelen.
- **Pause** zet het afspelen stil en gaat weer verder.

Verder in het paneel:

- **De tekst naast de knoppen** toont de stand: Ready, Recording, Paused, Stopped of Playing, met het aantal metingen (frames). Er zijn ongeveer tien metingen per seconde. Maakte u tijdens de opname snapshots, dan staat hun aantal erachter.
- **sensor_val** en **loadcell_val** (Meting Bekijken) zijn de waarden van de geselecteerde druksensor en van de loadcell op het getoonde moment.
- **Info** toont het patient-ID, het aantal snapshots in de meting en de aantekening van de meting. De knop verschijnt zodra de meting is opgeslagen of geladen.

  ![Het venster Recording info](img/recording_info.png)

- **Zoom** (Meting Bekijken) stelt in hoe ver de rechter grafiek is ingezoomd.
- **y-clip** (Meting Bekijken) begrenst de verticale as van de grafiek tussen de twee ingevulde waarden, zodat een uitschieter de rest niet platdrukt.

#### Het venster Recording opslaan

![Het venster Recording opslaan, nog leeg](img/recording_opslaan_leeg.png)

- **Naam plus patientID:** hier plakt u de twee cellen uit Excel; zie [Appendix B](#appendix-b).
- **Aantekening (optioneel):** vrije tekst die bij de meting wordt bewaard.
- **Opslaan** is grijs tot er een geldig patient-ID is geplakt.
- **Afbreken** (of de Escape-toets) sluit het venster zonder op te slaan.

<a id="tijdschuif"></a>
#### Tijdschuif

De schuif onder het paneel verschijnt op Meting Bekijken zodra een meting is geladen. Verslepen springt naar dat moment in de meting.

<a id="grafiek"></a>
#### Grafiek

![De grafiek van een meting](img/meting_bekijken_grafiek.png)

- **Links** staat de hele meting: in blauw de geselecteerde druksensor (de cirkel met de blauwe rand) en in groen de loadcell van dat sensorgrid. De stippen geven het getoonde moment aan.
- **Rechts** staat hetzelfde, ingezoomd rond het getoonde moment.
- **Klikken of slepen in de grafiek** springt naar dat moment. Een afspelende meting wordt daarbij eerst stilgezet.
- **Pijltjestoetsen:** na een klik in de grafiek gaat pijl rechts één meting verder en pijl links één meting terug. Met Shift ingedrukt zijn het er tien. De pijltjestoetsen werken ook als de tijdschuif is aangeklikt. Staat de cursor in een invoerveld of op een keuzerondje, dan doen ze daar hun gewone werk; klik dan eerst in de grafiek.
- **Een andere druksensor bekijken:** klik op de cirkel daarvan.
- **Rode streepjes op de onderste as** geven aan waar tijdens de opname een snapshot is gemaakt; zie [Snapshots van de meting](#meting-snapshots).

<a id="meting-snapshots"></a>
#### Snapshots van de meting

Een snapshot die tijdens een opname is gemaakt, ook in een pauze van die opname, wordt met de meting meebewaard: het moment waarop hij is gemaakt en zijn notitie. Op Meting Bekijken staat daarvoor onder de grafiek een balk.

![De grafiek met drie snapshots als rode streepjes, en daaronder de balk waarmee u ernaartoe springt](img/meting_bekijken_snapshots_balk.png)

- **Snapshots in deze recording:** het aantal. Heeft de meting er geen, dan staat dat er. Dat geldt ook voor elke meting die is opgeslagen voordat het meetsysteem dit kon.
- **Step Back** en **Step Forward** springen naar de vorige en de volgende snapshot, gerekend vanaf het getoonde moment. **Goto First** en **Goto Last** springen naar de eerste en de laatste.
- **Een sprong zet de meting stil** op het moment van die snapshot. De cirkels, de grafiek en de tijdschuif tonen dat moment. Met **Pause** speelt de meting vanaf daar verder.
- **Snapshot 2 van 3** en **Notitie:** staan er zolang het getoonde moment dat van een snapshot is.
- **In de grafiek** is elke snapshot een rood streepje op de onderste as, links en in het ingezoomde deel rechts. Het streepje van de getoonde snapshot is langer.

Deze snapshots horen bij de meting: bij het terugkijken kunt u ze niet wijzigen of weggooien, en er ook geen bijmaken. Maken doet u tijdens de opname; zie de [Snapshot Sectie](#snapshot-sectie).

<a id="snapshot-sectie"></a>
### A.4 Snapshot Sectie

Met een snapshot markeert u een moment in de opname, met een notitie erbij. De snapshots worden met de meting bewaard; bij het terugkijken springt u ernaartoe (zie [Snapshots van de meting](#meting-snapshots)).

De Snapshot Sectie staat op Patient Meten. Ze is alleen te gebruiken zolang een opname loopt of in pauze staat: van Record tot Stop. Daarbuiten is ze grijs. Houd de muis boven een grijze knop of boven het grijze notitieveld; dan verschijnt waarom.

![De grijze Snapshot Sectie, met de uitleg die verschijnt als u de muis boven de knop Snapshot houdt](img/snapshot_grijs_tooltip.png)

- **Snapshot** maakt er een bij. De snapshotknop op een sensor doet hetzelfde.
- **Notitie bij laatste snapshot:** de tekst hoort bij de snapshot die u het laatst maakte (hooguit 200 tekens). Bij een nieuwe snapshot wordt het veld leeg; de eerdere notitie blijft bij haar eigen snapshot. Typ de notitie vóór Stop: daarna is het veld grijs.
- **Clear Snapshots** gooit de snapshots van de lopende opname weg.
- **Snapshots:** toont het aantal van de laatste opname. Bij een nieuwe Record begint de telling opnieuw.

![Een snapshot met een notitie, tijdens een opname](img/snapshot_met_notitie.png)

<a id="stoplicht-sectie"></a>
### A.5 Stoplicht Sectie

De stoplichten tonen per sensor of er metingen binnenkomen.

![Stoplichten: sensor 2 meet niet, sensor 4 heeft geen loadcell](img/stoplichten_rood.png)

- **Cirkel:** het sensorgrid. Groen: het stuurt metingen. Rood: er komt niets binnen (bijvoorbeeld uit, lege batterij of buiten bereik).
- **Vierkant:** de loadcell van dat sensorgrid. Groen: de loadcell stuurt metingen. Rood: geen loadcell aangesloten, of het sensorgrid zelf stuurt niets.
- In de afbeelding meet sensor 2 niet, en heeft sensor 4 geen werkende loadcell.
- Staat **alles** rood, dan krijgt de pagina geen antwoord van het meetsysteem.

De **?** rechts legt de kleuren uit:

![De uitleg van de stoplichten](img/stoplicht_uitleg.png)

<a id="sensoren-sectie"></a>
### A.6 Sensoren Sectie

Op Meting Bekijken toont de Sensoren Sectie de vier sensoren naast elkaar, elk in een eigen Sensor Paneel. Van boven naar beneden:

- **3D Surface** toont de waarden als een oppervlak in drie dimensies. Nog een klik gaat terug naar de cirkels.
- **De cirkels:** elke cirkel is één druksensor, met zijn waarde in gram. Een cirkel met een zwarte rand is gekalibreerd; een druksensor zonder kalibratie toont altijd 0. "No data" betekent dat dit sensorgrid niet in de meting voorkomt.
- **Een klik op een cirkel** selecteert die druksensor (blauwe rand). De grafiek toont dan zijn verloop.
- **Het staafdiagram** onder de cirkels toont hoe de waarden over het bereik zijn verdeeld.
- **sum** en **max:** de som en de hoogste waarde van dit sensorgrid.
- **Het zwarte vlak** toont het recente verloop van de waarden van dit sensorgrid.
- **Loadcell:** het gewicht dat de loadcell van dit sensorgrid op het getoonde moment mat, als die er was.

**Een klik op het paneel zelf** (naast de cirkels) selecteert de sensor: het paneel krijgt een groene rand en onderaan verschijnt de knop **kalibratie_check**. Zolang u die ingedrukt houdt, tonen de cirkels hoe actueel hun kalibratie is: groen is actueel, oranje heeft één kalibratieronde gemist, rood twee of meer, zwart is nooit gekalibreerd. Ziet u veel oranje, rood of zwart, meld dat dan aan een Onderzoeker.

<a id="statusregel"></a>
### A.7 Statusregel

Onderaan Patient Meten staat **Laatste update** met het tijdstip waarop de pagina voor het laatst metingen ontving. Loopt die tijd niet meer, dan komen er geen metingen binnen.

<a id="appendix-b"></a>
## Appendix B: naam en patient-ID plakken uit Excel

Overal waar een meting bij een patiënt hoort (opslaan en laden), vraagt de website om **Naam plus patientID**. Dat veld vult u niet in door te typen, alleen door te plakken. Zo kan er geen tikfout in een patient-ID komen.

1. Selecteer in Excel de twee cellen van de patiënt: de naam (links) en het patient-ID (rechts ernaast), in dezelfde rij.

   ![In Excel de naam en het patient-ID van één rij selecteren](img/excel_selectie.png)

2. Druk op **Ctrl+C**.
3. Klik in het veld op de website en druk op **Ctrl+V**.
4. Controleer onder het veld of **Naam** en **PatientID** van de bedoelde patiënt zijn.

De naam dient alleen voor die controle. Ze wordt niet opgeslagen en niet verstuurd; alleen het patient-ID wordt bij de meting bewaard.

De **?** naast het veld toont de uitleg ook op de website:

![De uitleg bij het veld Naam plus patientID](img/naam_plus_patientid_uitleg.png)

<a id="testpatienten"></a>
### Testpatiënten

Wat u opslaat, hoort altijd bij een patiënt. Wilt u oefenen of iets uitproberen, gebruik dan een **testpatiënt**. Het patient-ID van een testpatiënt begint met `zzz-`, bijvoorbeeld `zzz-1`. Zo komen proefmetingen nooit tussen die van echte patiënten. De testpatiënten staan, met een naam en zo'n ID, in hetzelfde Excel-bestand; vraag er een aan wie het bestand beheert als er nog geen is.

### Als het plakken wordt geweigerd

De reden staat in rood onder het veld:

![Een geweigerd patient-ID](img/recording_opslaan_fout.png)

| Melding | Wat er aan de hand is |
|---|---|
| "Selecteer in Excel precies 2 naastgelegen cellen van een rij: de naam en het patient-ID." | U heeft één cel, meer dan twee cellen of cellen uit verschillende rijen gekopieerd. |
| "Een van de twee cellen is leeg. ..." | De naam of het patient-ID ontbreekt in Excel. |
| "Het patient-ID mag geen hoofdletters bevatten, alleen kleine letters en cijfers." | Het patient-ID moet in Excel worden aangepast; vraag dat aan wie het bestand beheert. |
| "Het patient-ID mag alleen kleine letters en cijfers bevatten (eventueel na de testprefix zzz-)." | Het patient-ID bevat een spatie, een streepje of een ander teken. Het moet in Excel worden aangepast. |
| "... kan geen patient-ID zijn." | Het woord is gereserveerd voor het systeem (`kalibratie` en `andere`). |

<a id="appendix-c"></a>
## Appendix C: als iets niet gaat zoals verwacht

| Wat u ziet | Wat u kunt doen |
|---|---|
| De website opent niet. | Controleer of uw laptop met het wifi-netwerk SCOLIOSE is verbonden en of het meetsysteem aan staat. Sommige laptops verlaten een netwerk zonder internet vanzelf; verbind dan opnieuw. |
| De pagina **"Oeps, het navigeren mislukte."** (zie de afbeelding onder de tabel) | Een pagina kwam niet volledig binnen. Klik op **Home**; daarna werkt alles weer. Gebeurt het vaak, geef dan de tekst tussen haakjes onder de knop door aan een Onderzoeker. |
| U komt onverwacht op de inlogpagina. | Uw inlog is verlopen (na drie uur) of het meetsysteem is opnieuw opgestart. Log opnieuw in. |
| Een cirkel of vierkant in de stoplichten is rood. | Dat sensorgrid of die loadcell stuurt geen metingen. Controleer of de sensor aan staat, of de batterij vol is en of de loadcell is aangesloten. |
| Alle stoplichten zijn rood. | De pagina krijgt geen antwoord van het meetsysteem. Wacht een paar seconden; tijdens opslaan en laden kan dit kort voorkomen. Blijft het zo, controleer dan de wifi-verbinding. |
| De stoplichten gaan even op rood en daarna weer op groen. | Een korte storing in de verbinding. Een lopende opname mist dan die seconden; herhaal de meting als dat ertoe doet. |
| **Record** is grijs. | De meting is nog niet voorbereid. Klik op Meting Voorbereiden. |
| **Snapshot** is grijs. | Snapshots maakt u tijdens een opname. Klik eerst op Record. |
| "Meting niet voorbereid". | Geen enkele sensor meet. Kijk naar de stoplichten. |
| "De loadcell is nog niet gekalibreerd." | Een loadcell die metingen stuurt, is niet gekalibreerd. Vraag een Onderzoeker om hem te kalibreren. |
| "De laatste loadcell kalibratie is van ..." | De kalibratie is ouder dan een dag. Kies **Ja, ga verder**, of vraag een Onderzoeker om de loadcell opnieuw te kalibreren. |
| Een rode regel "Let op: ..." na Meting Voorbereiden. | Een sensorgrid was waarschijnlijk niet onbelast. Ontlast het en klik opnieuw op Meting Voorbereiden. |
| "Kalibratie niet geladen" bij het openen van Patient Meten. | De kalibratie kon niet van het meetsysteem worden opgehaald. De melding noemt de reden. Meld dit aan een Onderzoeker voordat u gaat meten. |
| "Opslaan mislukt", met "Geen SD-kaart gevonden." | Er zit geen SD-kaart in het meetsysteem, of die wordt niet herkend. De meting staat nog op de pagina: laat de pagina open en waarschuw een Onderzoeker. |
| "Opslaan mislukt" of "Laden mislukt", met "Geen verbinding met de server." | De verbinding met het meetsysteem viel weg. Controleer de wifi en probeer het opnieuw. |
| De lijst bij Laden is leeg. | Voor dit patient-ID is niets opgeslagen. Controleer of u de juiste rij uit Excel heeft gekopieerd. |
| Alle cirkels tonen 0 op Meting Bekijken. | De druksensoren in die meting zijn niet gekalibreerd. Meld dat aan een Onderzoeker. |
| Een knop is grijs en u weet niet waarom. | Houd de muis er even boven. |

![De Oeps-pagina](img/oeps.png)

Komt u er niet uit, noteer dan wat u deed en welke melding u kreeg, en vraag een Onderzoeker.
