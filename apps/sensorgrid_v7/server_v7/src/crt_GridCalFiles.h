// by Marius Versteegen, 2026
// Calibration files of the Grid visualization page (Admin): the loadcell calibration and the
// sensor grid calibration as separate JSON files, to and from the pc (Upload / Download) and to
// and from current_state/ on the SD card of the server (Laden / Opslaan). Served separately.

#pragma once

namespace crt
{
	const char GRID_CALFILES_JS[] = R"rawliteral(
    // gridcalfiles.js - de kalibratie als losse bestanden (alleen Admin; knoppen in #calFiles):
    //   loadcell-kalibratie    current_state/loadCellKalibratie.json    tarra, schaal, bekend gewicht
    //   sensorgrid-kalibratie  current_state/sensorgridKalibratie.json  auto-kalibratie (knopen,
    //                          versiebytes, log) en de handmatige kalibratie (SumCap, IndivCap)
    // Upload / Download gaan van en naar de pc, Laden / Opslaan van en naar de SD-kaart van de
    // server (/api/sd/..., crt_SdStore.h; Opslaan vervangt het bestand, de vorige versie blijft als
    // .bak staan). Elk bestand draagt per sensor een tijdstip: lcCalibratedAt = laatste Tare of
    // Calibrate, calibratedAt = laatste herkalibratie die de module bijwerkte (null = onbekend).
    // Een bestand heeft dezelfde velden als de meta (buildMetaState), zodat het met applyMetaState
    // wordt toegepast; alleen de velden van de eigen soort worden overgenomen.

    const CAL_DIR = 'current_state';
    const CAL_LC_FIELDS = ['lcTareOffset', 'lcScale', 'lcKnown', 'lcCalibratedAt'];
    const CAL_GRID_FIELDS = ['calibratedAt', 'pwl', 'calVer', 'calLog', 'indivCaps', 'calGrams', 'maxSumCaptured', 'avResidualNoiseSum'];
    const CAL_KINDS = {
      lc: {
        label: 'LoadcellKalibratie', word: 'loadcell-kalibratie', fileType: 'loadcellKalibratie',
        sdName: 'loadCellKalibratie.json', fields: CAL_LC_FIELDS, globals: [],
        needs: m => 'lcTareOffset' in m && 'lcScale' in m
      },
      grid: {
        label: 'SensorgridKalibratie', word: 'sensorgrid-kalibratie', fileType: 'sensorgridKalibratie',
        sdName: 'sensorgridKalibratie.json', fields: CAL_GRID_FIELDS, globals: ['calibDate', 'calibVersion'],
        needs: m => Array.isArray(m.pwl)
      }
    };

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
      const no = 'Dit is geen ' + k.word + 'bestand';
      if (Array.isArray(obj)) return no + ': het is een recording of een snapshot-serie.';
      if (!obj || typeof obj !== 'object') return no + '.';
      if (obj.fileType !== k.fileType) {
        const other = Object.values(CAL_KINDS).find(x => x.fileType === obj.fileType);
        if (other) return no + ': het is een ' + other.word + 'bestand. Gebruik de knoppen van ' + other.label + '.';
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
        if (k === CAL_KINDS.lc) {
          return 'Sensor ' + id + ': tarra ' + Math.round(s.lcTareOffset) + ', schaal ' + (Math.round(s.lcScale * 1000) / 1000) +
            ', laatste Tare of Calibrate: ' + calWhen(s.lcCalAt);
        }
        const n = (s.pwl || []).filter(p => Array.isArray(p) && p.length >= 2).length;
        return 'Sensor ' + id + ': ' + n + ' cirkels gekalibreerd, laatste herkalibratie: ' + calWhen(s.calAt);
      });
    }
    function calShowSummary(box, k) {
      const ul = box.appendChild(miEl('ul', 'cal-summary'));
      calSummary(k).forEach(t => ul.appendChild(miEl('li', '', t)));
    }

    // Een bestand (tekst) toepassen; source = 'pc' | 'sd'.
    function calLoadText(k, text, source) {
      let obj;
      try { obj = JSON.parse(text); } catch (e) { obj = undefined; }
      const problem = calProblem(k, obj);
      if (problem) { sdMessage(k.label + ' niet geladen', problem); return; }
      try {
        calApply(k, obj);
      } catch (e) {
        sdMessage(k.label + ' niet geladen', 'Het bestand kon niet worden toegepast: ' + e.message);
        return;
      }
      const box = miOpen(k.label + ' geladen');
      box.appendChild(miEl('p', '', 'De ' + k.word + ' is geladen van ' + (source === 'sd' ? 'de SD-kaart' : 'de pc') +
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
      const row = box.appendChild(miEl('div', 'mi-buttons'));
      miButton(row, 'Ja, opslaan', () => calSave(k));
      miButton(row, 'Afbreken', miClose);
    }
    async function calSave(k) {
      const box = miOpen('Opslaan ' + k.label);
      box.appendChild(miEl('p', '', 'Bezig met opslaan op de SD-kaart...'));
      const fd = new FormData();
      fd.append('file', new Blob([JSON.stringify(calBuild(k), null, 2)], {type: 'application/json'}), k.sdName);
      const r = await sdFetchJson('/api/sd/save?path=' + encodeURIComponent(CAL_DIR + '/' + k.sdName), {method: 'POST', body: fd});
      if (!r.ok) { sdMessage('Opslaan mislukt', r.error); return; }
      miClose();
      flashPopup(k.ids.save, 'opgeslagen op de SD-kaart', 1500);
    }

    async function calLoad(k) {
      const box = miOpen('Laden ' + k.label);
      box.appendChild(miEl('p', '', 'Bezig met laden van de SD-kaart...'));
      let text;
      try {
        const r = await fetch('/api/sd/file?path=' + encodeURIComponent(CAL_DIR + '/' + k.sdName));
        if (r.status === 404) {
          sdMessage('Laden mislukt', 'Er staat nog geen ' + k.sdName + ' op de SD-kaart. Sla de ' + k.word + ' eerst op met Opslaan ' + k.label + '.');
          return;
        }
        if (!r.ok) {
          const j = await r.json().catch(() => null);
          sdMessage('Laden mislukt', (j && j.error) || ('Fout ' + r.status + ' van de server.'));
          return;
        }
        text = await r.text();
      } catch (e) {
        sdMessage('Laden mislukt', 'Geen verbinding met de server.');
        return;
      }
      miClose();
      calLoadText(k, text, 'sd');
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
