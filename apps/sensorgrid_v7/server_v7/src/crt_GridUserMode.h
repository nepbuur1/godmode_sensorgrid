// by Marius Versteegen, 2026
// User modes of the Grid visualization page (Patient Meten, Meting Bekijken, Snapshots Bekijken) for
// a Gebruiker and an Onderzoeker, and the check for unsaved data. Served separately.

#pragma once

namespace crt
{
	const char GRID_USERMODE_JS[] = R"rawliteral(
    // gridusermode.js - gebruikersmodi van de Grid View. Een Gebruiker en een Onderzoeker werken
    // altijd in een van de drie keuzes van de Home-pagina (account.js, USER_MODES); alleen een Admin
    // heeft de volledige Grid View. De modus bepaalt wat zichtbaar is, via de body-klasse um-<mode>
    // en de klassen hide-<mode> en hide-gebruiker (grid.css).
    // Een Onderzoeker ziet in een modus meer dan een Gebruiker: de elementen met de klasse
    // oz-<mode> verliezen bij hem hun hide-klassen (applyUserMode).
    // De pagina Kalibreren (Onderzoeker) is Patient Meten (userMode 'meten') met de knop
    // Herkalibreer druksensoren en met Play en Pause om de opname van zojuist af te spelen, zodat
    // de krachttrap in de grafiek is na te kijken (oz-kalibreren); umPage is dan 'kalibreren'.
    // Ook de vraag bij het verlaten van de pagina (leaveAsk) en bij een nieuwe recording op
    // Kalibreren (recordAsk), en de checkboxes "Panels" (pnInit, pnChange).
    // Gebruikt userMode, userRole en de weergave-toestand van grid.html.

    const ROLE_ONDERZOEKER = 1;
    // true zolang enforceUserMode Sensor Value en Kleurnormalisatie oplegt; die gaan dan niet naar
    // de cookies (saveToggleStates in grid.html).
    var umForced = false;
    // De gekozen pagina (mode van USER_MODES); gelijk aan userMode, behalve op Kalibreren.
    var umPage = null;

    // Zonder keuze: terug naar Home.
    function applyUserMode() {
      const page = accUserMode(userRole);
      if (!page) { location.replace("/"); return; }
      const um = USER_MODES.find(u => u.mode === page);
      const mode = um.base || page;
      userMode = mode;
      umPage = page;
      USER_MODES.forEach(u => document.body.classList.toggle("um-" + u.mode, u.mode === mode));
      if (userRole === ROLE_ONDERZOEKER) {
        [mode, page].forEach(k => document.querySelectorAll(".oz-" + k).forEach(
          el => el.classList.remove("hide-" + mode, "hide-gebruiker")));
      }
      // titel van de pagina = de keuze, zoals in de navigatiebalk
      document.getElementById("pageTitle").textContent = um.nav;
      document.title = um.nav;
      enforceUserMode();
      recolorAll();
      snapUpdateSnapshotButton();
      snapNoteSync();
    }
    // Meting bekijken en Snapshots bekijken: alle sensoren aan, en in Meting bekijken single y-axis
    // aan. Sensor Value = Norm AutoCal en Kleurnormalisatie = MaxFixed liggen er vast, behalve voor
    // een Onderzoeker: die kiest ze op beide pagina's zelf (de groepen hebben oz-bekijken en
    // oz-snapshots). Zonder de cookies te wijzigen. Ook na applyMetaState, want de meta van een
    // geladen bestand zou dit anders overschrijven.
    function enforceUserMode() {
      if (userMode !== "bekijken" && userMode !== "snapshots") return;
      SENSOR_IDS.forEach(id => { sensors[id].enabled = true; });
      document.getElementById("chkEnableSensor").checked = true;
      umForced = (userRole !== ROLE_ONDERZOEKER);
      if (umForced) {
        calMode = "autocal";   // zonder kalibratiedata tonen de cirkels 0
        normalized = false;
        maxFixed = true;
      }
      syncCalModeRadios();
      syncDisplayControls();
      if (userMode !== "bekijken") return;
      recSingleY = true;
      document.getElementById("chkSingleY").checked = true;
      recShowClipRow();
    }
    // Niet-opgeslagen (niet gedownload en niet op de SD-kaart) recording en/of snapshots: in Patient
    // meten en voor een Admin beide, in Meting bekijken alleen snapshots, in Snapshots bekijken niets.
    // Snapshots die alleen bestaan uit snapshots van een opgeslagen recording gaan niet verloren:
    // ze staan, met hun notities, in die recording (snapsInSavedRec, gridrecplay.js).
    // Een Gebruiker en Onderzoeker (userMode) hebben geen losse snapshots: die van hen bestaan alleen
    // als deel van een recording (snapLocked, gridsnapshot.js), dus bij hen telt alleen de recording.
    function snapUnsaved() {
      if (userMode) return false;
      return snapFrames.length > 0 && !MI_SNAP.downloaded && !MI_SNAP.sdName && !snapsInSavedRec();
    }
    function unsavedText() {
      const snap = snapUnsaved();
      if (userMode === "bekijken") return snap ? "U heeft nog niet-opgeslagen snapshots." : null;
      if (userMode !== "meten" && userRole !== ROLE_ADMIN) return null;
      const rec = recFrames.length > 0 && !MI_REC.downloaded && !MI_REC.sdName;
      if (rec && snap) return "U heeft uw laatste recording en snapshots nog niet opgeslagen.";
      if (rec) return "U heeft uw laatste recording nog niet opgeslagen.";
      if (snap) return "U heeft uw laatste snapshots nog niet opgeslagen.";
      return null;
    }

    // ---- Vragen voordat er iets verloren gaat ----
    // Pagina Kalibreren: wat er met de huidige recording nog niet gedaan is. Herkalibreren telt
    // alleen als het kan (er is een kalibratie-trap gevonden) en met deze recording nog niet is gedaan.
    function kalRecLines() {
      const lines = [];
      if (umPage !== "kalibreren" || recFrames.length === 0) return lines;
      const can = acPreviewValid() && acPreview.anyOk;
      if (can && !(acLastRun !== null && acLastRun.result === acPreview.result)) lines.push("Met deze recording is nog niet geherkalibreerd.");
      if (!MI_REC.downloaded && !MI_REC.sdName) lines.push("Deze recording is nog niet opgeslagen.");
      return lines;
    }
    // Wat er verloren gaat als de pagina wordt verlaten; leeg = niets.
    function leaveLines() {
      if (umPage !== "kalibreren") {
        const text = unsavedText();
        return text ? [text] : [];
      }
      const lines = kalRecLines();
      if (snapUnsaved()) lines.push("De snapshots zijn nog niet opgeslagen.");
      return lines;
    }
    function umWarn(title, lines, noLabel, onYes) {
      const box = miOpen(title);
      lines.forEach(l => box.appendChild(miEl("p", "", l)));
      const row = box.appendChild(miEl("div", "mi-buttons"));
      miButton(row, "Ja", () => { miClose(); onYes(); });
      miButton(row, noLabel, miClose);
    }
    // Een link in de navigatiebalk: true als er eerst gevraagd wordt (onYes na Ja).
    function leaveAsk(onYes) {
      const lines = leaveLines();
      if (lines.length === 0) return false;
      if (umPage === "kalibreren") umWarn("Pagina verlaten", lines.concat(["Weet u het zeker?"]), "Nee, blijf op deze pagina", onYes);
      else umWarn("Pagina verlaten?", [lines[0] + " Weet u zeker dat u de pagina wilt verlaten?"], "Nee, afbreken", onYes);
      return true;
    }
    // Record op de pagina Kalibreren, terwijl met de huidige recording nog iets niet gedaan is:
    // true als er eerst gevraagd wordt (onYes na Ja). Op de andere pagina's nooit.
    function recordAsk(onYes) {
      const lines = kalRecLines();
      if (lines.length === 0) return false;
      umWarn("Nieuwe recording", ["Een nieuwe recording vervangt de huidige."].concat(lines, ["Weet u het zeker?"]), "Nee, afbreken", onYes);
      return true;
    }

    // ---- Checkboxes "Panels": welke delen van de pagina zichtbaar zijn ----
    // Per checkbox de body-klasse die het paneel verbergt (grid.css). Welke checkboxes er zijn,
    // hangt af van rol en modus (klassen in grid.html); een checkbox die er niet is, verbergt niets.
    // De keuze wordt per browser onthouden (localStorage gvPanel<id>).
    const PN_BOXES = [["pnCal", "no-cal"], ["pnRec", "no-rec"], ["pnSnap", "no-snap"], ["pnSs", "no-ss"], ["pnSv", "no-sv"]];
    function pnApply() {
      PN_BOXES.forEach(([id, cls]) => {
        const cb = document.getElementById(id);
        document.body.classList.toggle(cls, cb.getClientRects().length > 0 && !cb.checked);
      });
    }
    // Na accPage (de rol en de modus zijn bekend, dus ook welke checkboxes zichtbaar zijn).
    function pnInit() {
      PN_BOXES.forEach(([id]) => {
        try { document.getElementById(id).checked = (localStorage.getItem("gvPanel" + id) !== "0"); } catch (e) {}
      });
      pnApply();
    }
    function pnChange() {
      PN_BOXES.forEach(([id]) => {
        try { localStorage.setItem("gvPanel" + id, document.getElementById(id).checked ? "1" : "0"); } catch (e) {}
      });
      pnApply();
    }
)rawliteral";

} // end namespace crt
