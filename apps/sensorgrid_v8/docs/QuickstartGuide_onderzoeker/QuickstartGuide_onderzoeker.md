# Quickstart Guide SensorGrid voor de Onderzoeker

Deze gids toont in het kort het gewone verloop: een patiënt meten en de meting opslaan, een meting terugkijken, en de sensorgrids kalibreren. Alle details staan in de [User Manual](../UserManual_onderzoeker/UserManual_onderzoeker.html); onder elk onderdeel staat welk deel daarvan erbij hoort. Op de website opent u de User Manual ook met **User Manual** in de navigatiebalk.

## Voor u begint

1. Zet het meetsysteem aan en verbind uw laptop met het wifi-netwerk **SCOLIOSE**. Het wachtwoord van dit netwerk kunt u opvragen bij de ontwikkelaars. Het netwerk heeft geen internet; dat is normaal.
2. Open de browser, ga naar **http://192.168.4.1** en log in.
3. Open het Excel-bestand met de patiënten. De naam en het patient-ID staan daarin in twee cellen naast elkaar.

Meer in de User Manual: [Wat u nodig heeft](../UserManual_onderzoeker/UserManual_onderzoeker.html#nodig) · [De website in het kort](../UserManual_onderzoeker/UserManual_onderzoeker.html#kort)

## Een patiënt meten

Open de pagina **Patient Meten**. Kies in de Weergave Sectie zo nodig **Norm AutoCal** (waarden in gram) en **MaxFixed** met 3500. De cijfers in de afbeelding horen bij de stappen eronder.

![De pagina Patient Meten met de vijf stappen](img/stappen_patient_meten.png)

1. **Controleer de stoplichten.** De cirkel is het sensorgrid, het vierkant de loadcell daarvan. Alles wat u gebruikt, hoort groen te zijn. Gebruikt u een loadcell niet, dan is een rood vierkant in orde.

2. **Klik op Meting Voorbereiden terwijl er nog geen krachten zijn**, dus vóór het aandraaien van de pelottes of het aantrekken van de brace. Na de melding is **Record** te gebruiken. Gebruikt u loadcellen, dan moeten die op deze pagina gekalibreerd zijn (Tare, een bekend gewicht, Calibrate in het Loadcell Paneel); is dat langer dan een dag geleden, dan vraagt de pagina het eerst na.

3. **Klik op Record** en breng de krachten aan. Onder de stoplichten ziet u per sensorgrid wat de druksensoren meten.

   ![Twee sensorgrids onder belasting, in gram en in kleur](img/sensoren_onder_belasting.png)

4. **Klik op Snapshot** op de momenten die ertoe doen, en typ er een notitie bij. Dat mag zo vaak als u wilt, en het mag ook worden overgeslagen. De snapshots worden met de meting bewaard. Het kan alleen tijdens de opname: daarvoor en daarna is de knop grijs.

5. **Klik op Stop.** Het venster **Recording opslaan** opent vanzelf.

   - Selecteer in Excel de cel met de naam en de cel rechts ernaast met het patient-ID, en druk op **Ctrl+C**.

     ![In Excel de naam en het patient-ID van één rij selecteren](img/excel_selectie.png)

   - Klik in het veld **Naam plus patientID** en druk op **Ctrl+V**. Controleer onder het veld of **Naam** en **PatientID** van de bedoelde patiënt zijn, en klik op **Opslaan**. De meting gaat naar de SD-kaart en ook naar de downloadmap van uw laptop.

     ![Het venster Recording opslaan, ingevuld voor een testpatiënt](img/recording_opslaan_ingevuld.png)

**Volgende meting?** Maak de sensoren weer onbelast en begin opnieuw bij stap 2.

**Let op:** een nieuwe opname vervangt de vorige. Sla een meting dus op voordat u de volgende start.

**Een proef?** Gebruik een testpatiënt: een patient-ID dat met `zzz-` begint, bijvoorbeeld `zzz-1`. Bij een patient-ID zonder `zzz-` vraagt de pagina of het om een echte patiënt gaat.

Meer in de User Manual: [Scenario 2: een patiënt meten](../UserManual_onderzoeker/UserManual_onderzoeker.html#scenario-meten) · [de Weergave Sectie](../UserManual_onderzoeker/UserManual_onderzoeker.html#weergave-sectie) · [de stoplichten](../UserManual_onderzoeker/UserManual_onderzoeker.html#stoplicht-sectie) · [Meting Voorbereiden](../UserManual_onderzoeker/UserManual_onderzoeker.html#voorbereiding-sectie) · [snapshots](../UserManual_onderzoeker/UserManual_onderzoeker.html#snapshot-sectie) · [plakken uit Excel en testpatiënten](../UserManual_onderzoeker/UserManual_onderzoeker.html#appendix-b) · [wat waar wordt opgeslagen](../UserManual_onderzoeker/UserManual_onderzoeker.html#appendix-c)

## Een meting terugkijken

1. Open **Meting Bekijken** en klik op **Laden**. Kies **Een patient meting**, plak de naam en het patient-ID uit Excel en klik in de lijst op de meting. De meting speelt daarna vanzelf af.
2. Kies de weergave; gebruikelijk is **Norm AutoCal** met **MaxFixed** op 3500.
3. Versleep de tijdschuif of klik in de grafiek om naar een moment te gaan. Na een klik in de grafiek gaat u met **pijl rechts** en **pijl links** één meting verder of terug; met **Shift** ingedrukt zijn het er tien.
4. Spring met **Step Forward** en **Step Back**, in de balk onder de grafiek, naar de snapshots die tijdens de opname zijn gemaakt. In de grafiek zijn dat de rode streepjes op de onderste as.
5. Klik op een cirkel om het verloop van die ene druksensor in de grafiek te zien.

![Een geladen meting, stilgezet op het moment met de hoogste druk](img/meting_bekijken.png)

Meer in de User Manual: [Scenario 3: een meting terugkijken](../UserManual_onderzoeker/UserManual_onderzoeker.html#scenario-bekijken) · [de grafiek](../UserManual_onderzoeker/UserManual_onderzoeker.html#grafiek) · [snapshots van de opname](../UserManual_onderzoeker/UserManual_onderzoeker.html#meting-snapshots)

## De sensorgrids kalibreren

*Nodig: de aangepaste 3D-printer met veer en loadcell, en een keukenweegschaal. Het sensorgrid ligt vast op de printer.*

1. **Open de pagina Grid Kalibreren** en controleer de stoplichten: de cirkel en het vierkant van het sensorgrid horen groen te zijn.

2. **Kalibreer de loadcell**, in het Loadcell Paneel onder het sensorgrid. Klik met een onbelaste loadcell op **Tare**. Laat de printkop daarna op de keukenweegschaal drukken, vul het afgelezen gewicht in bij **Known weight (g)** en klik op **Calibrate**. De kalibratie staat daarmee op de SD-kaart.

   ![Het Loadcell Paneel na Calibrate met 500 g](img/loadcell_na_calibrate.png)

3. **Maak sensorgrid en loadcell onbelast en klik op Meting Voorbereiden.**

4. **Klik op Record**, laat de printer zijn parcours van krachttrapjes afleggen en klik daarna op **Stop**.

5. **Klik op Opslaan** in het Opname Paneel. De opname wordt als kalibratiemeting bewaard.

6. **Klik op Herkalibreer druksensoren.** De nieuwe kalibratie staat daarna op de SD-kaart. Onder de grafiek staat per sensorgrid hoeveel druksensoren zijn gelukt.

7. **Controleer het resultaat.** Klik op het paneel van het sensorgrid en houd onderaan **kalibratie_check** ingedrukt. Groen is in deze ronde gelukt. Zijn er druksensoren niet groen, herhaal dan vanaf stap 3.

   ![kalibratie_check: zes druksensoren zijn in de laatste ronde gelukt, de rest is nooit gekalibreerd](img/kalibratie_check.png)

**Let op:** de loadcellen voor de gridkalibratie en die voor de patiëntmeting hebben elk een eigen kalibratie. Wat u hier kalibreert, geldt niet op Patient Meten. Is het meetsysteem ingesteld op één printer met één loadcell (dat doet een Admin), dan geldt een Calibrate hier voor alle sensorgrids en sluit u één sensorgrid tegelijk aan.

Meer in de User Manual: [Scenario 1: de sensorgrids kalibreren](../UserManual_onderzoeker/UserManual_onderzoeker.html#scenario-kalibreren) · [het Loadcell Paneel en de twee loadcell-kalibraties](../UserManual_onderzoeker/UserManual_onderzoeker.html#loadcell-paneel) · [Appendix D: herkalibreren in detail](../UserManual_onderzoeker/UserManual_onderzoeker.html#appendix-d)

## Accounts

Een account aanmaken of een vergeten wachtwoord opnieuw instellen doet u in het menu rechtsboven, onder uw gebruikersnaam: **Account aanmaken** en **Accounts beheren**.

Meer in de User Manual: [Scenario 4: accounts aanmaken en beheren](../UserManual_onderzoeker/UserManual_onderzoeker.html#scenario-accounts)

## Als iets niet gaat

| Wat u ziet | Wat u doet |
|---|---|
| **Record** is grijs. | Klik eerst op Meting Voorbereiden. |
| **Snapshot** is grijs. | Snapshots maakt u tijdens een opname. Klik eerst op Record. |
| Een cirkel of vierkant in de stoplichten is rood. | Controleer of de sensor aan staat, of de batterij vol is en of de loadcell is aangesloten. |
| **Herkalibreer druksensoren** is grijs. | Houd de muis erboven: de pagina zegt waarom. |
| De pagina "Oeps, het navigeren mislukte." | Klik op **Home**; daarna werkt alles weer. |
| U komt onverwacht op de inlogpagina. | Uw inlog is verlopen. Log opnieuw in. |
| Een knop is grijs en u weet niet waarom. | Houd de muis er even boven. |

Meer in de User Manual: [Appendix E: als iets niet gaat zoals verwacht](../UserManual_onderzoeker/UserManual_onderzoeker.html#appendix-e)
