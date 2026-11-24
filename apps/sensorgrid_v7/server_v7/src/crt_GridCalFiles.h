// by Marius Versteegen, 2026
// Calibration files of the Grid visualization page (Admin): the loadcell calibration and the
// sensor grid calibration as separate JSON files, to and from the pc (Upload / Download) and to
// and from current_state/ on the SD card of the server (Laden / Opslaan). Served separately.

#pragma once

namespace crt
{
	const char GRID_CALFILES_JS[] = R"rawliteral(
    // gridcalfiles.js - de kalibratie als losse bestanden (knoppen in #calFiles, alleen Admin; de
    // pagina's Patient Meten en Grid Kalibreren laden ze bij het openen zelf: calAutoLoad):
    //   sensorgrid-kalibratie  current_state/sensorgridKalibratie.json  auto-kalibratie (knopen,
    //                          versiebytes, log) en de handmatige kalibratie (SumCap, IndivCap)
    //   loadcell-kalibratie, in twee bestanden (tarra, schaal, bekend gewicht per sensor):
    //     current_state/loadcellen_voor_gridKalibratie.json  de loadcellen waarmee de sensorgrids
    //                          worden gekalibreerd (met de 3D-printer); pagina Grid Kalibreren
    //     current_state/loadcellen_voor_patientMeting.json   de loadcellen bij een patientmeting;
    //                          pagina Patient Meten
    //   Tot 2026-11-15 was er een bestand, loadCellKalibratie.json. Zolang een van de twee nieuwe
    //   er nog niet staat, wordt daarvoor dat oude bestand gelezen (calFetchText); het eerste
    //   opslaan maakt het nieuwe bestand.
    // De pagina kent een loadcell-kalibratie tegelijk (sensors[id].lc...): die van het bestand van
    // de pagina. Bij het openen is de kaart de baas: zonder bruikbaar bestand geldt een loadcell
    // als niet gekalibreerd (calLcReset), en dan lukt Meting Voorbereiden niet (gridprepare.js).
    // Upload / Download gaan van en naar de pc, Laden / Opslaan van en naar de SD-kaart van de
    // server (/api/sd/..., crt_SdStore.h; Opslaan vervangt het bestand, de vorige versie blijft als
    // .bak staan). Elk bestand draagt per sensor een tijdstip: lcCalibratedAt = laatste Calibrate,
    // calibratedAt = laatste herkalibratie die de module bijwerkte (null = onbekend).
    // Een bestand heeft dezelfde velden als de meta (buildMetaState), zodat het met applyMetaState
    // wordt toegepast; alleen de velden van de eigen soort worden overgenomen.
    // Rondenummers (calVer per cirkel, global.calibVersion): de SD-kaart is de baas. Bij elk
    // opslaan van de sensorgrid-kalibratie worden ze bepaald tegen wat er op de kaart staat
    // (calNumberRounds); wat de browser na een Herkalibreer zelf toont, is tot dan voorlopig.

    const CAL_DIR = 'current_state';
    const CAL_LC_FIELDS = ['lcTareOffset', 'lcScale', 'lcKnown', 'lcCalibratedAt'];
    const CAL_GRID_FIELDS = ['calibratedAt', 'pwl', 'calVer', 'calLog', 'indivCaps', 'calGrams', 'maxSumCaptured', 'avResidualNoiseSum'];
    const CAL_LC_LEGACY = {fileType: 'loadcellKalibratie', sdName: 'loadCellKalibratie.json'};
    const CAL_KINDS = {
      lcGrid: {
        label: 'Loadcelcal_voor_gridcal', word: 'loadcell-kalibratie voor de gridkalibratie', fileType: 'loadcellKalibratieGrid',
        sdName: 'loadcellen_voor_gridKalibratie.json', fields: CAL_LC_FIELDS, globals: [], isLc: true,
        needs: m => 'lcTareOffset' in m && 'lcScale' in m
      },
      lcPatient: {
        label: 'Loadcelcal_voor_patientmeting', word: 'loadcell-kalibratie voor de patiëntmeting', fileType: 'loadcellKalibratiePatient',
        sdName: 'loadcellen_voor_patientMeting.json', fields: CAL_LC_FIELDS, globals: [], isLc: true,
        needs: m => 'lcTareOffset' in m && 'lcScale' in m
      },
      grid: {
        label: 'SensorgridKalibratie', word: 'sensorgrid-kalibratie', fileType: 'sensorgridKalibratie',
        sdName: 'sensorgridKalibratie.json', fields: CAL_GRID_FIELDS, globals: ['calibDate', 'calibVersion'], isLc: false,
        needs: m => Array.isArray(m.pwl)
      }
    };
    // De loadcell-kalibratie van de pagina: Grid Kalibreren die van de gridkalibratie, anders
    // (Patient Meten, en de Grid View van de Admin in de samenvattingen) die van de patientmeting.
    function calPageLcKind() {
      return umPage === 'kalibreren' ? CAL_KINDS.lcGrid : CAL_KINDS.lcPatient;
    }
    // Is fileType dat van soort k? Een loadcell-soort neemt ook het bestand van voor de splitsing.
    function calIsType(k, fileType) {
      return fileType === k.fileType || (k.isLc && fileType === CAL_LC_LEGACY.fileType);
    }
    // Alle loadcellen niet gekalibreerd (lcIsCalibrated, gridloadcell.js).
    function calLcReset() {
      const meta = {global: {}, sensors: {}};
      SENSOR_IDS.forEach(id => { meta.sensors[id] = {lcTareOffset: 0, lcScale: 1, lcCalibratedAt: null}; });
      applyMetaState(meta);
    }

    // De kalibratie van deze soort uit de pagina, in de vorm van het bestand.
    function calBuild(k) {
      const meta = buildMetaState();
      const out = {fileType: k.fileType, version: 1, savedAt: new Date().toISOString()};
      if (k.globals.length > 0) {
        out.global = {};
        k.globals.forEach(g => { out.global[g] = meta.global[g]; });
      }
      out.sensors = {};
      SENSOR_IDS.forEach(id => {
        out.sensors[id] = {};
        k.fields.forEach(f => { out.sensors[id][f] = meta.sensors[id][f]; });
      });
      return out;
    }

    // '' als obj een bestand van soort k is, anders wat er mis mee is.
    function calProblem(k, obj) {
      const no = 'Dit is geen bestand met de ' + k.word;
      if (Array.isArray(obj)) return no + ': het is een recording of een snapshot-serie.';
      if (!obj || typeof obj !== 'object') return no + '.';
      if (!calIsType(k, obj.fileType)) {
        const other = Object.values(CAL_KINDS).find(x => calIsType(x, obj.fileType));
        if (other) return no + ': het is een bestand met de ' + other.word + '. Gebruik de knoppen van ' + other.label + '.';
        if (obj.global && obj.sensors) return no + ': het lijkt een meta-bestand. Gebruik Upload Meta.';
        return no + '.';
      }
      if (!obj.sensors || typeof obj.sensors !== 'object') return no + ': de kalibratiewaarden ontbreken.';
      const ok = SENSOR_IDS.some(id => { const m = obj.sensors[id]; return m && typeof m === 'object' && k.needs(m); });
      return ok ? '' : no + ': de kalibratiewaarden ontbreken.';
    }

    // Neemt alleen de velden van soort k over (via applyMetaState, dat ook opslaat en hertekent).
    function calApply(k, obj) {
      const meta = {global: {}, sensors: {}};
      k.globals.forEach(g => { if (obj.global && g in obj.global) meta.global[g] = obj.global[g]; });
      SENSOR_IDS.forEach(id => {
        const m = obj.sensors[id];
        if (!m || typeof m !== 'object' || !k.needs(m)) return;
        meta.sensors[id] = {};
        k.fields.forEach(f => { if (f in m) meta.sensors[id][f] = m[f]; });
      });
      applyMetaState(meta);
    }

    function calWhen(iso) {
      return iso ? recFmtLocal(iso, true) : 'onbekend';
    }
    // Per sensor een regel over de kalibratie van soort k zoals die nu in de pagina staat.
    function calSummary(k) {
      return SENSOR_IDS.map(id => {
        const s = sensors[id];
        if (k.isLc) {
          if (!lcIsCalibrated(s)) return 'Sensor ' + id + ': loadcell niet gekalibreerd';
          return 'Sensor ' + id + ': tarra ' + Math.round(s.lcTareOffset) + ', schaal ' + (Math.round(s.lcScale * 1000) / 1000) +
            ', laatste Calibrate: ' + calWhen(s.lcCalAt);
        }
        const n = (s.pwl || []).filter(p => Array.isArray(p) && p.length >= 2).length;
        return 'Sensor ' + id + ': ' + n + ' cirkels gekalibreerd, laatste herkalibratie: ' + calWhen(s.calAt);
      });
    }
    function calShowSummary(box, k) {
      const ul = box.appendChild(miEl('ul', 'cal-summary'));
      calSummary(k).forEach(t => ul.appendChild(miEl('li', '', t)));
    }

    // Een bestand (tekst) toepassen; source = 'pc' | 'sd'. legacy: het kwam uit het bestand van voor
    // de splitsing van de loadcell-kalibratie.
    function calLoadText(k, text, source, legacy) {
      let obj;
      try { obj = JSON.parse(text); } catch (e) { obj = undefined; }
      const problem = calProblem(k, obj);
      if (problem) { sdMessage(k.label + ' niet geladen', problem); return; }
      try {
        if (k.isLc) calLcReset();   // een sensor die niet in het bestand staat, is niet gekalibreerd
        calApply(k, obj);
      } catch (e) {
        sdMessage(k.label + ' niet geladen', 'Het bestand kon niet worden toegepast: ' + e.message);
        return;
      }
      const box = miOpen(k.label + ' geladen');
      box.appendChild(miEl('p', '', 'De ' + k.word + ' is geladen van ' + (source === 'sd' ? 'de SD-kaart' : 'de pc') +
        (legacy ? ' (uit ' + CAL_LC_LEGACY.sdName + ', het bestand van voor de splitsing: ' + k.sdName + ' staat er nog niet)' : '') +
        ' en geldt nu in deze browser:'));
      calShowSummary(box, k);
      miButton(box.appendChild(miEl('div', 'mi-buttons')), 'OK', miClose);
    }

    function calDownload(k) {
      const blob = new Blob([JSON.stringify(calBuild(k), null, 2)], {type: 'application/json'});
      const url = URL.createObjectURL(blob);
      const a = document.createElement('a');
      a.href = url;
      a.download = k.sdName.replace(/\.json$/, '') + '_' + recLocalStamp() + '.json';
      a.click();
      URL.revokeObjectURL(url);
      flashPopup(k.ids.down, 'download completed', 1000);
    }

    function calUpload(k, event) {
      const file = event.target.files[0];
      if (!file) return;
      const reader = new FileReader();
      reader.onload = e => calLoadText(k, e.target.result, 'pc');
      reader.readAsText(file);
      event.target.value = '';
    }

    // Opslaan vervangt het bestand op de SD-kaart: eerst laten zien wat erheen gaat.
    function calSaveClick(k) {
      const box = miOpen('Opslaan ' + k.label);
      box.appendChild(miEl('p', '', 'Dit vervangt ' + k.sdName + ' op de SD-kaart door de ' + k.word + ' van deze browser:'));
      calShowSummary(box, k);
      if (!k.isLc) {
        box.appendChild(miEl('p', '', 'De rondenummers worden bij het opslaan bepaald: een cirkel waarvan de kalibratie ' +
          'verschilt van wat nu op de kaart staat, krijgt het volgende rondenummer.'));
      }
      const row = box.appendChild(miEl('div', 'mi-buttons'));
      miButton(row, 'Ja, opslaan', () => calSave(k));
      miButton(row, 'Afbreken', miClose);
    }
    async function calSave(k) {
      const box = miOpen('Opslaan ' + k.label);
      box.appendChild(miEl('p', '', 'Bezig met opslaan op de SD-kaart...'));
      const r = await calSaveToCard(k, null);
      if (r.error) { sdMessage('Opslaan mislukt', r.error); return; }
      miClose();
      flashPopup(k.ids.save, 'opgeslagen op de SD-kaart' + (r.rounds ? ' (' + r.rounds + ')' : ''), r.rounds ? 4000 : 1500);
    }

    function calHasKnots(p) { return Array.isArray(p) && p.length >= 2; }
    // Rondenummers van next (het bestand dat naar de kaart gaat) bepalen tegen card (wat er nu op
    // de kaart staat): een cirkel waarvan de knopen verschillen van die op de kaart krijgt het
    // volgende rondenummer (hoogste van de kaart + 1), de andere houden het nummer van de kaart;
    // een cirkel zonder knopen is 0 (nooit gekalibreerd). Een cirkel die op de kaart wel knopen
    // maar nog geen nummer had, telt als gewijzigd. Bij 255 schuift alles 128 terug (acFinishRun).
    // Geeft een korte tekst voor de gebruiker.
    function calNumberRounds(next, card) {
      const bytes = {}, flags = {};
      let global = (card.global && parseInt(card.global.calibVersion)) || 0;
      SENSOR_IDS.forEach(id => {
        const n = next.sensors[id] || {}, c = (card.sensors && card.sensors[id]) || {};
        const pwl = Array.isArray(n.pwl) ? n.pwl : [];
        const cp = Array.isArray(c.pwl) ? c.pwl : [], cv = Array.isArray(c.calVer) ? c.calVer : [];
        bytes[id] = pwl.map((p, i) => Math.max(0, Math.min(255, parseInt(cv[i]) || 0)));
        flags[id] = pwl.map((p, i) => calHasKnots(p) && (bytes[id][i] === 0 || JSON.stringify(p) !== JSON.stringify(cp[i])));
        bytes[id].forEach(b => { if (b > global) global = b; });
      });
      const run = acFinishRun(bytes, global, flags);
      let changed = 0;
      SENSOR_IDS.forEach(id => {
        const n = next.sensors[id];
        if (!n || !Array.isArray(n.pwl)) return;
        n.calVer = n.pwl.map((p, i) => calHasKnots(p) ? run.bytesByModule[id][i] : 0);
        changed += flags[id].filter(Boolean).length;
      });
      next.global.calibVersion = run.global;
      return changed > 0 ? 'ronde ' + run.global + ': ' + changed + (changed === 1 ? ' cirkel' : ' cirkels') + ' bijgewerkt'
                         : 'ronde ' + run.global + ': geen cirkel gewijzigd';
    }
    // De kalibratie van soort k naar de SD-kaart. Eerst wat er nu op de kaart staat ophalen: voor
    // de rondenummers, en met moduleIds (een lijst sensor-ids) om alleen die sensoren uit de
    // browser te nemen en de andere te laten zoals ze op de kaart staan. moduleIds null = alles uit
    // de browser. Na het opslaan geldt in de pagina precies wat op de kaart staat.
    // Geeft {error} of {rounds: tekst over de rondenummers, '' bij de loadcell}.
    async function calSaveToCard(k, moduleIds) {
      const cur = await calFetchText(k);
      if (cur.error && !cur.missing) return {error: cur.error};
      let card = null;
      if (cur.text) {
        try { card = JSON.parse(cur.text); } catch (e) { card = null; }
        if (calProblem(k, card)) card = null;   // onbruikbaar bestand: wordt vervangen
      }
      const next = calBuild(k);
      if (card && moduleIds) {
        SENSOR_IDS.forEach(id => { if (!moduleIds.includes(id) && card.sensors[id]) next.sensors[id] = card.sensors[id]; });
      }
      // zonder bestand op de kaart is er niets om tegen te nummeren: dan gelden de nummers van de browser
      const rounds = (!k.isLc && card) ? calNumberRounds(next, card) : '';
      const fd = new FormData();
      fd.append('file', new Blob([JSON.stringify(next, null, 2)], {type: 'application/json'}), k.sdName);
      const r = await sdFetchJson('/api/sd/save?path=' + encodeURIComponent(CAL_DIR + '/' + k.sdName), {method: 'POST', body: fd});
      if (!r.ok) return {error: r.error};
      try { calApply(k, next); } catch (e) {}
      return {rounds: rounds};
    }

    // Na een Herkalibreer druksensoren die de kalibratie wijzigde (acRunRecalibrate); moduleIds =
    // de sensoren waarin een cirkel is bijgewerkt.
    // Onderzoeker: de loadcell-kalibratie voor de gridkalibratie en de sensorgrid-kalibratie van die
    // sensoren gaan meteen naar de SD-kaart (de andere sensoren blijven daar zoals ze zijn), met
    // een melding van de uitkomst.
    // Admin: niets automatisch, alleen een herinnering.
    async function calAfterRecalib(moduleIds) {
      if (isAdmin) {
        const box = miOpen('Herinnering');
        box.appendChild(miEl('p', '', 'Voor de admin-rol wordt na herkalibratie niet automatisch Opslaan SensorgridKalibratie ' +
          'en Opslaan ' + CAL_KINDS.lcGrid.label + ' uitgevoerd.'));
        box.appendChild(miEl('p', 'pid-note', '(klik op deze dialog om hem te sluiten)'));
        box.parentNode.onclick = miClose;
        return;
      }
      if (userRole !== ROLE_ONDERZOEKER) return;
      const box = miOpen('Kalibratie opslaan');
      box.appendChild(miEl('p', '', 'Bezig met opslaan van de kalibratie op de SD-kaart...'));
      const done = [], failed = [];
      for (const k of [CAL_KINDS.lcGrid, CAL_KINDS.grid]) {
        const r = await calSaveToCard(k, moduleIds);
        if (r.error) failed.push(k.label + ': ' + r.error);
        else done.push(k.label + (r.rounds ? ' (' + r.rounds + ')' : ''));
      }
      const res = miOpen(failed.length === 0 ? 'Kalibratie opgeslagen' : 'Kalibratie niet opgeslagen');
      const list = (intro, items) => {
        if (items.length === 0) return;
        res.appendChild(miEl('p', '', intro));
        const ul = res.appendChild(miEl('ul', 'cal-summary'));
        items.forEach(t => ul.appendChild(miEl('li', '', t)));
      };
      list('Na de herkalibratie op de SD-kaart gezet:', done);
      list('Niet op de SD-kaart gezet:', failed);
      if (failed.length > 0) {
        res.appendChild(miEl('p', '', 'De nieuwe kalibratie geldt nu alleen in deze browser. Bij het opnieuw openen van deze ' +
          'pagina wordt weer geladen wat op de kaart staat. Meld dit aan een Admin.'));
      }
      miButton(res.appendChild(miEl('div', 'mi-buttons')), 'OK', miClose);
    }

    // ---- Algemene instelling: een loadcell voor alle sensorgrids, of niet ----
    // De pagina Algemene Instellingen (Admin; /api/settings, crt_SettingsStore.h) legt vast of alle
    // sensorgrids met dezelfde loadcell worden gekalibreerd (een aangepaste printer, een sensorgrid
    // tegelijk) of elk met een eigen. De pagina Grid Kalibreren houdt zich daaraan:
    //   dezelfde: een Calibrate van de loadcell van een sensor geldt meteen ook voor de andere
    //             sensoren (calAfterLcCalibrate), en de pagina waarschuwt als er meer dan een
    //             sensor is aangesloten (calMultiCheck);
    //   elk een eigen: zoals het was, per sensor.
    // calSameLoadcell: true / false, of null zolang de instelling niet is opgehaald.
    var calSameLoadcell = null;
    // Haalt de instelling op; lukt dat niet, dan blijft wat er was.
    async function calLoadSettings() {
      const ac = new AbortController();
      const timer = setTimeout(() => ac.abort(), CAL_FETCH_MS);
      try {
        const r = await fetch('/api/settings', {signal: ac.signal});
        const j = r.ok ? await r.json() : null;
        if (j && j.ok) calSameLoadcell = (j.sameGridLoadcell === true);
      } catch (e) {
      } finally {
        clearTimeout(timer);
      }
      return calSameLoadcell;
    }
    function calSettingText() {
      return calSameLoadcell === true ? 'alle sensorgrids worden gekalibreerd met dezelfde loadcell.'
           : calSameLoadcell === false ? 'elke sensorgrid kan gekalibreerd zijn met een andere loadcell.'
           : 'onbekend (de instelling kon niet worden opgehaald).';
    }
    // De loadcell-kalibratie van sensor id overnemen voor de andere sensoren.
    function calCopyLc(id) {
      const s = sensors[id];
      const meta = {global: {}, sensors: {}};
      SENSOR_IDS.forEach(o => {
        if (o !== id) meta.sensors[o] = {lcTareOffset: s.lcTareOffset, lcScale: s.lcScale, lcKnown: s.lcKnownEl.value, lcCalibratedAt: s.lcCalAt};
      });
      applyMetaState(meta);
    }
    // Grid Kalibreren met "dezelfde loadcell": waarschuwen zodra er meer dan een sensor metingen
    // stuurt. Na elke ronde live metingen (fetchAll, grid.html). Een keer per keer dat het zo is:
    // pas opnieuw als er CAL_MULTI_REARM_MS lang hooguit een sensor was. Niet over een andere
    // dialoog heen; dan bij een volgende ronde.
    const CAL_MULTI_TEXT = 'Volgens de huidige instellingen wordt er uitgegaan dat er maar een sensorgrid gelijktijdig gekalibreerd kan worden, ' +
      'omdat er maar 1 modded printer en loadcell voor gebruikt wordt. Als je meerdere parallel wilt kalibreren (meerdere modded printers ' +
      'met elk eigen loadcell), laat admin daar dan de instelling voor aanpassen.';
    const CAL_MULTI_REARM_MS = 5000;
    var calMultiWarned = false, calMultiSingleSince = 0;
    function calMultiCheck() {
      if (umPage !== 'kalibreren' || calSameLoadcell !== true) return;
      const n = SENSOR_IDS.filter(id => ssState(id).grid).length;
      const now = Date.now();
      if (n <= 1) {
        if (calMultiSingleSince === 0) calMultiSingleSince = now;
        if (calMultiWarned && now - calMultiSingleSince > CAL_MULTI_REARM_MS) calMultiWarned = false;
        return;
      }
      calMultiSingleSince = 0;
      if (calMultiWarned || document.getElementById('miOverlay')) return;
      calMultiWarned = true;
      const box = miOpen('Meerdere sensorgrids aangesloten');
      box.appendChild(miEl('p', '', CAL_MULTI_TEXT));
      miButton(box.appendChild(miEl('div', 'mi-buttons')), 'OK', miClose);
    }

    // Calibrate van een loadcell (lcCalibrate, gridloadcell.js). Een Onderzoeker op Patient Meten of
    // Grid Kalibreren: de kalibratie gaat meteen naar het bestand van de pagina op de SD-kaart.
    // Gewoonlijk alleen die ene loadcell; de andere sensoren blijven daar zoals ze zijn. Op Grid
    // Kalibreren met de instelling "dezelfde loadcell" (opnieuw opgehaald, een Admin kan haar
    // intussen hebben gewijzigd): dezelfde waarden voor alle sensoren. Een Admin gebruikt de knoppen.
    async function calAfterLcCalibrate(id) {
      if (userRole !== ROLE_ONDERZOEKER || userMode !== 'meten') return;
      const k = calPageLcKind();
      let all = false, unknown = false;
      if (k === CAL_KINDS.lcGrid) {
        await calLoadSettings();
        all = (calSameLoadcell === true);
        unknown = (calSameLoadcell === null);
        if (all) calCopyLc(id);
      }
      const r = await calSaveToCard(k, all ? null : [id]);
      if (r.error) {
        sdMessage('Loadcell-kalibratie niet opgeslagen', 'De kalibratie van de loadcell van sensor ' + id +
          ' kon niet op de SD-kaart worden gezet: ' + r.error + ' Ze geldt nu alleen in deze browser, tot de pagina opnieuw wordt geopend.');
        return;
      }
      flashPopup('btnLcCal' + id, all ? 'opgeslagen op de SD-kaart, voor alle sensoren' : 'opgeslagen op de SD-kaart', all ? 2500 : 1500);
      if (unknown) {
        sdMessage('Instelling niet opgehaald', 'De algemene instelling over de loadcell (dezelfde voor alle sensorgrids, of niet) kon niet ' +
          'worden opgehaald. De kalibratie is daarom alleen voor sensor ' + id + ' opgeslagen.');
      }
    }

    // Het bestand van soort k van de SD-kaart: {text}, of {error, missing} (missing = het bestand
    // staat er niet). Voor een loadcell-soort waarvan het bestand er nog niet staat: het bestand
    // van voor de splitsing ({text, legacy: true}). Na CAL_FETCH_MS zonder antwoord geldt het als
    // geen verbinding.
    const CAL_FETCH_MS = 15000;
    async function calFetchText(k) {
      const r = await calFetchName(k.sdName);
      if (!r.missing || !k.isLc) return r;
      const old = await calFetchName(CAL_LC_LEGACY.sdName);
      if (old.text) return {text: old.text, legacy: true};
      return old.missing ? r : old;
    }
    async function calFetchName(name) {
      const ac = new AbortController();
      const timer = setTimeout(() => ac.abort(), CAL_FETCH_MS);
      try {
        const r = await fetch('/api/sd/file?path=' + encodeURIComponent(CAL_DIR + '/' + name), {signal: ac.signal});
        if (r.status === 404) return {error: 'Er staat nog geen ' + name + ' op de SD-kaart.', missing: true};
        if (!r.ok) {
          const j = await r.json().catch(() => null);
          return {error: (j && j.error) || ('Fout ' + r.status + ' van de server.')};
        }
        return {text: await r.text()};
      } catch (e) {
        return {error: 'Geen verbinding met de server.'};
      } finally {
        clearTimeout(timer);
      }
    }
    async function calLoad(k) {
      const box = miOpen('Laden ' + k.label);
      box.appendChild(miEl('p', '', 'Bezig met laden van de SD-kaart...'));
      const r = await calFetchText(k);
      if (r.error) {
        sdMessage('Laden mislukt', r.error + (r.missing ? ' Sla de ' + k.word + ' eerst op met Opslaan ' + k.label + '.' : ''));
        return;
      }
      miClose();
      calLoadText(k, r.text, 'sd', r.legacy === true);
    }

    // Patient Meten en Grid Kalibreren (userMode 'meten', elke rol): bij het openen van de pagina
    // eerst de sensorgrid-kalibratie en de loadcell-kalibratie van de pagina (calPageLcKind) van de
    // SD-kaart laden, zoals de knoppen Laden van de Admin, maar zonder dialoog als het lukt. done()
    // als het klaar is, ook na een fout: pas dan haalt de pagina live metingen op.
    // Sensorgrid-kalibratie die niet geladen kan worden: gemeld, en dan blijft die van deze browser
    // gelden. Loadcell-kalibratie: de kaart is de baas. Staat het bestand er nog niet (en het oude
    // ook niet), dan is dat geen fout: de loadcellen zijn dan niet gekalibreerd. Lukt het lezen
    // niet, dan wordt dat gemeld en gelden ze ook als niet gekalibreerd; wat de browser nog had,
    // kan van de andere pagina zijn.
    // Onder de controls komt de knop "Kalibratie Details" (calAutoInfo): per sensor wat er van de
    // kaart kwam.
    // Op de Grid View (Admin) wordt niets automatisch geladen; de knop toont daar de kalibratie
    // die in de browser geldt.
    // calAutoResult: null = niet van toepassing of nog bezig, anders de lijst met wat mislukte.
    var calAutoResult = null;
    async function calAutoLoad(done) {
      if (userMode !== 'meten') {
        done();
        if (isAdmin) calAutoInfo(null, []);
        return;
      }
      const failed = [], loaded = [];
      if (umPage === 'kalibreren') await calLoadSettings();   // dezelfde loadcell voor alle sensorgrids, of niet
      for (const k of [CAL_KINDS.grid, calPageLcKind()]) {
        const r = await calFetchText(k);
        if (k.isLc) {
          try { calLcReset(); } catch (e) {}
          if (r.missing) {
            loaded.push({k: k, savedAt: null, note: 'staat nog niet op de SD-kaart', lines: calSummary(k)});
            continue;
          }
        }
        let why = r.error || '';
        if (!why) {
          let obj;
          try { obj = JSON.parse(r.text); } catch (e) { obj = undefined; }
          why = calProblem(k, obj);
          if (!why) {
            try {
              calApply(k, obj);
              // lines: wat er nu van de kaart geldt (later kan de pagina het nog wijzigen)
              loaded.push({k: k, savedAt: typeof obj.savedAt === 'string' ? obj.savedAt : null,
                note: r.legacy ? 'uit ' + CAL_LC_LEGACY.sdName + ', het bestand van voor de splitsing' : '', lines: calSummary(k)});
            } catch (e) { why = 'Het bestand kon niet worden toegepast: ' + e.message; }
          }
        }
        if (why) failed.push(k.label + ': ' + why);
      }
      calAutoResult = failed;
      done();
      calAutoInfo(loaded, failed);
      if (failed.length === 0) return;
      const box = miOpen('Kalibratie niet geladen');
      box.appendChild(miEl('p', '', 'Bij het openen van deze pagina kon de kalibratie niet van de SD-kaart worden geladen:'));
      const ul = box.appendChild(miEl('ul', 'cal-summary'));
      failed.forEach(t => ul.appendChild(miEl('li', '', t)));
      box.appendChild(miEl('p', '', 'Voor de sensorgrid-kalibratie geldt dan de kalibratie die in deze browser staat; die kan verouderd zijn. ' +
        'Een loadcell geldt dan als niet gekalibreerd. Meld dit aan een Admin.'));
      miButton(box.appendChild(miEl('div', 'mi-buttons')), 'OK', miClose);
    }

    // Knop "Kalibratie Details", rechts in de rij onder de controls (#prepRow, gridprepare.js): wat
    // er bij het openen van de pagina van de SD-kaart is geladen (per soort wanneer het daar is
    // gezet, en per sensor wat er kwam) en wat niet geladen kon worden.
    // loaded null (Grid View van de Admin, daar wordt niets automatisch geladen): de kalibratie
    // die op het moment van klikken in de browser geldt.
    function calAutoInfo(loaded, failed) {
      const row = document.getElementById('prepRow');
      if (!row) return;
      const el = miEl('div', 'cal-auto-info');
      el.id = 'calAutoInfo';
      miButton(el, 'Kalibratie Details', () => {
        if (loaded === null) {
          const box = miOpen('Kalibratie in deze browser');
          box.appendChild(miEl('p', '', 'Op de Grid View wordt de kalibratie niet automatisch van de SD-kaart geladen. ' +
            'In deze browser geldt nu:'));
          [[CAL_KINDS.grid, CAL_KINDS.grid.label], [CAL_KINDS.lcPatient, 'Loadcell-kalibratie']].forEach(([k, label]) => {
            box.appendChild(miEl('p', '', label));
            calShowSummary(box, k);
          });
          miButton(box.appendChild(miEl('div', 'mi-buttons')), 'OK', miClose);
          return;
        }
        const box = miOpen('Kalibratie van de SD-kaart');
        if (loaded.length > 0) box.appendChild(miEl('p', '', 'Bij het openen van deze pagina geladen van de SD-kaart:'));
        loaded.forEach(x => {
          box.appendChild(miEl('p', '', x.k.label + ' (' + (x.savedAt || !x.note ? 'op de kaart gezet: ' + calWhen(x.savedAt) : '') +
            (x.savedAt && x.note ? '; ' : '') + (x.note || '') + ')'));
          const ul = box.appendChild(miEl('ul', 'cal-summary'));
          x.lines.forEach(s => ul.appendChild(miEl('li', '', s)));
        });
        if (failed.length > 0) {
          box.appendChild(miEl('p', '', 'Bij het openen van deze pagina niet geladen:'));
          const ul = box.appendChild(miEl('ul', 'cal-summary'));
          failed.forEach(s => ul.appendChild(miEl('li', '', s)));
        }
        if (umPage === 'kalibreren') box.appendChild(miEl('p', '', 'Algemene instelling: ' + calSettingText())).id = 'calSettingLine';
        miButton(box.appendChild(miEl('div', 'mi-buttons')), 'OK', miClose);
      }).id = 'btnCalAutoDetails';
      row.appendChild(el);
    }

    // De knoppen: per soort een groep voor de pc en een groep voor de SD-kaart.
    function calBuildButtons() {
      const host = document.getElementById('calFiles');
      if (!host || host.childElementCount > 0) return;
      Object.keys(CAL_KINDS).forEach(key => {
        const k = CAL_KINDS[key];
        k.ids = {up: 'btnCalUp_' + key, down: 'btnCalDown_' + key, load: 'btnCalLoad_' + key, save: 'btnCalSave_' + key};
        const input = host.appendChild(miEl('input'));
        input.type = 'file';
        input.accept = '.json';
        input.style.display = 'none';
        input.id = 'calFileInput_' + key;
        input.onchange = ev => calUpload(k, ev);
        const add = (group, id, text, title, fn) => {
          const b = miButton(group, text, fn);
          b.id = id;
          b.className = 'toggle-btn';
          b.title = title;
        };
        const pc = host.appendChild(miEl('div', 'cal-group'));
        add(pc, k.ids.up, 'Upload ' + k.label, 'De ' + k.word + ' laden uit een bestand op de pc', () => input.click());
        add(pc, k.ids.down, 'Download ' + k.label, 'De ' + k.word + ' van deze browser als bestand naar de pc', () => calDownload(k));
        const sd = host.appendChild(miEl('div', 'cal-group'));
        add(sd, k.ids.load, 'Laden ' + k.label, 'De ' + k.word + ' laden van de SD-kaart (' + CAL_DIR + '/' + k.sdName + ')', () => calLoad(k));
        add(sd, k.ids.save, 'Opslaan ' + k.label, 'De ' + k.word + ' van deze browser opslaan op de SD-kaart (' + CAL_DIR + '/' + k.sdName + ')', () => calSaveClick(k));
      });
    }
    document.addEventListener('DOMContentLoaded', calBuildButtons);
)rawliteral";

} // end namespace crt
