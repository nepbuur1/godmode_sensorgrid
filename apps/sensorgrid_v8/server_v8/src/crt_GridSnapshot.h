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

    // Gebruiker en Onderzoeker (Patient Meten, Kalibreren): snapshots bestaan bij hen alleen als
    // deel van een recording (recording-snapshots, gridrecplay.js). Buiten een lopende of
    // gepauzeerde opname is het snapshot-paneel daarom grijs, en doet ook de knop op een sensor
    // niets. Een Admin (Grid View) maakt, bewaart en bekijkt snapshots zoals voorheen.
    const SNAP_LOCK_TIP = 'Snapshots maakt u tijdens een opname: van Record tot Stop. Ze worden met de opname bewaard.';
    function snapLocked() {
      return userMode === 'meten' && recState !== 'recording' && recState !== 'paused';
    }
    // De knoppen en het notitieveld grijs of niet, met de reden op de span eromheen (data-tip).
    function snapLockSync() {
      const locked = snapLocked();
      document.getElementById('btnSnapClear').disabled = locked || snapFrames.length === 0;
      document.querySelectorAll('.snap-wrap').forEach(function(w) { if (locked) w.dataset.tip = SNAP_LOCK_TIP; else delete w.dataset.tip; });
    }
    // Record (recRecord): bij een Gebruiker en Onderzoeker begint een nieuwe opname zonder de
    // snapshots van de vorige.
    function snapNewRecording() {
      if (!userMode) return;
      snapFrames = [];
      snapIdx = 0;
      miReset(MI_SNAP);
      snapUpdateUI();
    }

    // fromFrame: door de snapshotknop op een sensor (applyFrame in grid.html), anders de knop Snapshot.
    function snapTake(fromFrame) {
      if (snapLocked()) return;
      const frame = {sensors: SENSOR_IDS.map(id => {
        const s = sensors[id];
        const has = s.enabled && s.emaRawValues;
        // rows/cols (mat-weergave, gridcircle.js) alleen als de sensor ze opgaf
        return Object.assign({
          id: id,
          count: has ? s.emaRawValues.length : 0,
          values: has ? s.emaRawValues.map(v => Math.round(v)) : [],
          hasLoadcell: s.enabled ? s.lcVisible : false,
          loadcellRaw: snapLoadcellRaw(s)
        }, has ? matFrameFields(s) : {});
      })};
      // de offsets die nu gelden (effOffsets, gridcircle.js) horen bij deze snapshot: een latere
      // Meting Voorbereiden verandert ze niet
      const off = {};
      SENSOR_IDS.forEach(id => { const o = effOffsets(sensors[id]); if (o) off[id] = o; });
      if (Object.keys(off).length > 0) frame.offsets = off;
      snapFrames.push(frame);
      miContentChanged(MI_SNAP);
      recSnapAdd(frame, fromFrame === true);   // tijdens een opname: ook een snapshot van de recording (gridrecplay.js)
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
      const locked = snapLocked();
      document.getElementById('snapNoteLbl').textContent = snapReplaying ? 'Notitie bij deze snapshot:' : 'Notitie bij laatste snapshot:';
      fld.disabled = !f || locked;
      fld.readOnly = ro;
      fld.placeholder = !f ? (ro ? '' : locked ? 'Snapshots maakt u tijdens een opname' : 'Maak eerst een snapshot') : ro ? '(geen notitie)' : 'Optionele notitie bij deze snapshot';
      const v = (f && typeof f.note === 'string') ? f.note : '';
      if (fld.value !== v) fld.value = v;
    }
    function snapNoteInput(v) {
      const f = snapNoteFrame();
      if (!f || userMode === 'snapshots' || snapLocked()) return;
      if (v) f.note = v; else delete f.note;
      miContentChanged(MI_SNAP);
    }

    // De knop Snapshot en de rest van het paneel volgen de toestand van de opname (recUpdateInfo).
    // Meting bekijken: Snapshot pas als er een recording is geladen (die bepaalt wat er te zien is);
    // het paneel is daar voor een Gebruiker en Onderzoeker verborgen.
    var snapWasLocked = null;
    function snapUpdateSnapshotButton() {
      const b = document.getElementById('btnSnapshot');
      const off = (userMode === 'bekijken' && recFrames.length === 0);
      const locked = snapLocked();
      b.disabled = off || locked;
      b.title = off ? 'Laad eerst een recording.' : '';
      if (locked === snapWasLocked) return;   // alleen bij een wisseling (dit loopt mee met elke opgenomen meting)
      snapWasLocked = locked;
      snapLockSync();
      snapNoteSync();
    }

    function snapClear() {
      snapFrames = [];
      recSnapsDropLive();   // ze horen ook niet meer bij de opname (gridrecplay.js)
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
      snapLockSync();   // Clear Snapshots, en de reden als het paneel grijs is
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
