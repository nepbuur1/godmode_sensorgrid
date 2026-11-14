// by Marius Versteegen, 2025
// Snapshot functions for the Grid visualization page.

#pragma once

namespace crt
{
	const char GRID_SNAPSHOT_JS[] = R"rawliteral(
    var snapFrames = [];
    var snapReplaying = false;
    var snapIdx = 0;

    // Loadcell: net als bij recordings alleen een ruwe waarde, geen loadcellGram; de gram volgt
    // bij het afspelen uit de tarra/schaal in de meta. Zoals de cirkelwaarden (emaRawValues) de
    // gefilterde waarden zijn, is dit de ruwe waarde die bij de getoonde, gefilterde gram hoort.
    function snapLoadcellRaw(s) {
      if (!s.enabled) return 0;
      if (s.filteredWeight === null) return s.lcLastRaw;
      return Math.round(s.filteredWeight * s.lcScale + s.lcTareOffset);
    }

    function snapTake() {
      const frame = {sensors: SENSOR_IDS.map(id => {
        const s = sensors[id];
        return {
          id: id,
          count: (s.enabled && s.emaRawValues) ? s.emaRawValues.length : 0,
          values: (s.enabled && s.emaRawValues) ? s.emaRawValues.map(v => Math.round(v)) : [],
          hasLoadcell: s.enabled ? s.lcVisible : false,
          loadcellRaw: snapLoadcellRaw(s)
        };
      })};
      // de offsets die nu gelden (effOffsets, gridcircle.js) horen bij deze snapshot: een latere
      // Meting Voorbereiden verandert ze niet
      const off = {};
      SENSOR_IDS.forEach(id => { const o = effOffsets(sensors[id]); if (o) off[id] = o; });
      if (Object.keys(off).length > 0) frame.offsets = off;
      snapFrames.push(frame);
      miContentChanged(MI_SNAP);
      snapUpdateUI();
    }

    // Een snapshot tonen: de loadcell-gram uit loadcellRaw (lcGramFromRaw). Oudere bestanden
    // bevatten nog een loadcellGram (de toen getoonde waarde); die blijft daar gelden.
    function snapApplyFrame(idx) {
      const frame = snapFrames[idx];
      applyFrame({sensors: frame.sensors.map(sd => {
        const s = sensors[sd.id];
        if (!s || !sd.hasLoadcell || typeof sd.loadcellGram === 'number') return sd;
        return Object.assign({}, sd, { loadcellGram: lcGramFromRaw(s, sd.loadcellRaw) });
      })});
    }

    // Notitie per snapshot: frame.note (een string; ontbreekt als er geen notitie is), gaat dus mee
    // in het bestand. Het veld onder de knoppen hoort tijdens een replay bij de getoonde snapshot,
    // anders bij de laatst gemaakte; zonder snapshots is het grijs. In Snapshots bekijken alleen lezen.
    function snapNoteFrame() {
      if (snapFrames.length === 0) return null;
      return snapFrames[snapReplaying ? Math.min(snapIdx, snapFrames.length - 1) : snapFrames.length - 1];
    }
    function snapNoteSync() {
      const fld = document.getElementById('snapNote');
      const f = snapNoteFrame();
      const ro = (userMode === 'snapshots');
      document.getElementById('snapNoteLbl').textContent = snapReplaying ? 'Notitie bij deze snapshot:' : 'Notitie bij laatste snapshot:';
      fld.disabled = !f;
      fld.readOnly = ro;
      fld.placeholder = !f ? (ro ? '' : 'Maak eerst een snapshot') : ro ? '(geen notitie)' : 'Optionele notitie bij deze snapshot';
      const v = (f && typeof f.note === 'string') ? f.note : '';
      if (fld.value !== v) fld.value = v;
    }
    function snapNoteInput(v) {
      const f = snapNoteFrame();
      if (!f || userMode === 'snapshots') return;
      if (v) f.note = v; else delete f.note;
      miContentChanged(MI_SNAP);
    }

    // Meting bekijken: Snapshot pas als er een recording is geladen (die bepaalt wat er te zien is).
    function snapUpdateSnapshotButton() {
      const b = document.getElementById('btnSnapshot');
      const off = (userMode === 'bekijken' && recFrames.length === 0);
      b.disabled = off;
      b.title = off ? 'Laad eerst een recording.' : '';
    }

    function snapClear() {
      snapFrames = [];
      if (snapReplaying) snapReplayStop();
      snapIdx = 0;
      miReset(MI_SNAP);
      snapUpdateUI();
    }

    // Download via de dialogen van gridmeasinfo.js (patient-meting?, patient-id, aantekening).
    function snapDownload() {
      if (snapFrames.length === 0) return;
      miDownloadClick(MI_SNAP);
    }

    function snapUpload(event) {
      const file = event.target.files[0];
      if (!file) return;
      const reader = new FileReader();
      reader.onload = function(e) { snapLoadText(e.target.result, file.name, false); };
      reader.readAsText(file);
      event.target.value = '';
    }

    // Snapshots laden uit de tekst van een bestand: van de pc (Upload) of van de SD-kaart (Laden,
    // fromSd; gridsd.js).
    function snapLoadText(text, name, fromSd) {
      let parsed;
      try { parsed = JSON.parse(text); } catch (err) { parsed = undefined; }
      // eerst de soort van het bestand controleren (gridmeasinfo.js)
      miCheckUpload(MI_SNAP, name, parsed, () => { try {
        const split = metaSplitFromImport(parsed);
        const data = split.frames;
        if (snapReplaying) snapReplayStop();
        if (recFrames.length > 0) recClear();   // na de vraag in miConfirmReplace
        snapFrames = data;
        snapIdx = 0;
        if (split.meta) applyMetaState(split.meta);
        miLoaded(MI_SNAP, split.meta, name, fromSd);
        snapUpdateUI();
        if (userMode === 'snapshots') snapReplayStart();   // Snapshots bekijken: replay-knoppen verborgen
      } catch (err) {
        alert('Failed to load snapshot file: ' + err.message);
      } });
    }

    function snapReplayStart() {
      if (snapFrames.length === 0) return;
      snapReplaying = true;
      snapIdx = 0;
      document.getElementById('snapReplayRow').style.display = 'none';
      document.getElementById('snapControlRow').style.display = 'flex';
      snapUpdateUI();
    }

    function snapReplayStop() {
      snapReplaying = false;
      document.getElementById('snapControlRow').style.display = 'none';
      document.getElementById('snapReplayRow').style.display = 'flex';
      snapUpdateUI();
    }

    function snapStepBack() {
      if (snapIdx > 0) snapIdx--;
      snapUpdateUI();
    }

    function snapStepForward() {
      if (snapIdx < snapFrames.length - 1) snapIdx++;
      snapUpdateUI();
    }

    function snapGotoFirst() {
      snapIdx = 0;
      snapUpdateUI();
    }

    function snapGotoLast() {
      if (snapFrames.length > 0) snapIdx = snapFrames.length - 1;
      snapUpdateUI();
    }

    function snapSliderChange(val) {
      snapIdx = parseInt(val);
      document.getElementById('snapIdxInfo').textContent = 'Index: ' + snapIdx;
      snapNoteSync();
    }

    function snapUpdateUI() {
      document.getElementById('snapInfo').textContent = 'Snapshots: ' + snapFrames.length;
      document.getElementById('snapIdxInfo').textContent = 'Index: ' + snapIdx;
      document.getElementById('btnSnapDownload').disabled = (snapFrames.length === 0);
      document.getElementById('btnSnapSave').disabled = (snapFrames.length === 0);
      document.getElementById('btnSnapClear').disabled = (snapFrames.length === 0);
      document.getElementById('btnSnapReplay').disabled = (snapFrames.length === 0);
      const slider = document.getElementById('snapSlider');
      slider.max = Math.max(0, snapFrames.length - 1);
      slider.value = snapIdx;
      const showSlider = snapReplaying && snapFrames.length > 3;
      document.getElementById('snapSliderRow').style.display = showSlider ? 'flex' : 'none';
      snapNoteSync();
    }
)rawliteral";

} // end namespace crt
