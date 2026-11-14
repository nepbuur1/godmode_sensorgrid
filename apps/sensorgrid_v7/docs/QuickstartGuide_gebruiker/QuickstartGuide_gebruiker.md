# Quickstart Guide SensorGrid voor de Gebruiker

Deze gids toont in het kort het gewone verloop: een patiënt meten en de meting opslaan, en daarna een meting terugkijken. Alle details staan in de [User Manual](../UserManual_gebruiker/UserManual_gebruiker.html); onder elk onderdeel staat welk deel daarvan erbij hoort. Op de website opent u de User Manual ook met **User Manual** in de navigatiebalk.

## Voor u begint

1. Zet het meetsysteem aan en verbind uw laptop met het wifi-netwerk **SCOLIOSE**. Het wachtwoord van dit netwerk kunt u opvragen bij de ontwikkelaars. Het netwerk heeft geen internet; dat is normaal.
2. Open de browser, ga naar **http://192.168.4.1** en log in.
3. Open het Excel-bestand met de patiënten. De naam en het patient-ID staan daarin in twee cellen naast elkaar.

Meer in de User Manual: [Wat u nodig heeft](../UserManual_gebruiker/UserManual_gebruiker.html#nodig) · [De eerste keer inloggen](../UserManual_gebruiker/UserManual_gebruiker.html#scenario-inloggen)

## Een patiënt meten

Open de pagina **Patient Meten**. De cijfers in de afbeelding horen bij de stappen eronder.

![De pagina Patient Meten met de zes stappen](img/stappen_patient_meten.png)

1. **Controleer de stoplichten.** De cirkel is het sensorgrid, het vierkant de loadcell daarvan. Alles wat u gebruikt, hoort groen te zijn. Gebruikt u een loadcell niet, dan is een rood vierkant in orde.

2. **Klik op Meting Voorbereiden terwijl er nog geen krachten zijn**, dus vóór het aandraaien van de pelottes of het aantrekken van de brace. Na de melding is **Record** te gebruiken.

3. **Klik op Record** en breng de krachten aan.

4. **Klik op Snapshot** op de momenten die ertoe doen, en typ er een notitie bij. Dat mag zo vaak als u wilt, en het mag ook worden overgeslagen.

5. **Klik op Stop.** Het venster **Recording opslaan** opent vanzelf.

   - Selecteer in Excel de cel met de naam en de cel rechts ernaast met het patient-ID, en druk op **Ctrl+C**.

     ![In Excel de naam en het patient-ID van één rij selecteren](img/excel_selectie.png)

   - Klik in het veld **Naam plus patientID** en druk op **Ctrl+V**. Controleer onder het veld of **Naam** en **PatientID** van de bedoelde patiënt zijn, en klik op **Opslaan**.

     ![Het venster Recording opslaan, ingevuld voor een testpatiënt](img/recording_opslaan_ingevuld.png)

6. **Sla ook de snapshots op**, als u die gemaakt heeft: klik in de Snapshot Sectie op **Opslaan**, plak opnieuw de naam en het patient-ID en klik op **Opslaan**.

**Volgende meting?** Maak de sensoren weer onbelast en begin opnieuw bij stap 2.

**Let op:** een nieuwe opname vervangt de vorige. Sla een meting dus op voordat u de volgende start.

**Oefenen?** Gebruik een testpatiënt: een patient-ID dat met `zzz-` begint, bijvoorbeeld `zzz-1`.

Meer in de User Manual: [Scenario 1: een patiënt meten](../UserManual_gebruiker/UserManual_gebruiker.html#scenario-meten) · [de stoplichten](../UserManual_gebruiker/UserManual_gebruiker.html#stoplicht-sectie) · [Meting Voorbereiden](../UserManual_gebruiker/UserManual_gebruiker.html#voorbereiding-sectie) · [snapshots](../UserManual_gebruiker/UserManual_gebruiker.html#snapshot-sectie) · [plakken uit Excel](../UserManual_gebruiker/UserManual_gebruiker.html#appendix-b) · [testpatiënten](../UserManual_gebruiker/UserManual_gebruiker.html#testpatienten)

## Een meting terugkijken

1. Open **Meting Bekijken** en klik op **Laden**. Plak de naam en het patient-ID uit Excel en klik in de lijst op de meting. De meting speelt daarna vanzelf af.
2. Versleep de tijdschuif of klik in de grafiek om naar een moment te gaan. Na een klik in de grafiek gaat u met **pijl rechts** en **pijl links** één meting verder of terug; met **Shift** ingedrukt zijn het er tien.
3. Klik op een cirkel om het verloop van die ene druksensor in de grafiek te zien.
4. Klik op **Snapshot** om het getoonde moment vast te leggen, en sla de snapshots op met **Opslaan** in de Snapshot Sectie.

![Een geladen meting, stilgezet op het moment met de hoogste druk](img/meting_bekijken.png)

Opgeslagen snapshots bekijkt u op **Snapshots Bekijken**: klik op **Laden**, plak de naam en het patient-ID, klik op de serie en blader met **Step Forward** en **Step Back**.

Meer in de User Manual: [Scenario 2: een meting terugkijken](../UserManual_gebruiker/UserManual_gebruiker.html#scenario-bekijken) · [de grafiek](../UserManual_gebruiker/UserManual_gebruiker.html#grafiek) · [Scenario 3: snapshots terugkijken](../UserManual_gebruiker/UserManual_gebruiker.html#scenario-snapshots)

## Als iets niet gaat

| Wat u ziet | Wat u doet |
|---|---|
| **Record** is grijs. | Klik eerst op Meting Voorbereiden. |
| Een cirkel of vierkant in de stoplichten is rood. | Controleer of de sensor aan staat, of de batterij vol is en of de loadcell is aangesloten. |
| De pagina "Oeps, het navigeren mislukte." | Klik op **Home**; daarna werkt alles weer. |
| U komt onverwacht op de inlogpagina. | Uw inlog is verlopen. Log opnieuw in. |
| Een knop is grijs en u weet niet waarom. | Houd de muis er even boven. |

Meer in de User Manual: [Appendix C: als iets niet gaat zoals verwacht](../UserManual_gebruiker/UserManual_gebruiker.html#appendix-c)
