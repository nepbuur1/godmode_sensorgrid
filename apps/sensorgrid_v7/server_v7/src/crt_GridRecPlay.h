// by Marius Versteegen, 2025
// Record and play functions for the Grid visualization page.

#pragma once

namespace crt
{
	const char GRID_RECPLAY_JS[] = R"rawliteral(
    // recState: 'idle' | 'recording' | 'paused' | 'stopped' | 'playing' | 'playpaused'
    var recState = 'idle';
    var recFrames = [];
    var playIdx = 0;
    // Tag van de geladen/opgenomen recording (meta v2, B8): null = gewone opname;
    // {kind:'calibration', calibratedAt, tool, version} na "Herkalibreer druksensoren" of na
    // upload van zo'n bestand. Gaat mee in de download (metaAppendForExport).
    var recordingTag = null;
    // De offsets die bij de recording horen, per sensor-id (null = geen): vastgelegd bij Record
    // of uit het geladen bestand. Een latere Meting Voorbereiden verandert ze niet; ze gelden bij
    // het afspelen (effOffsets, gridcircle.js) en gaan mee in het bestand (metaAppendForExport).
    // null = geen recording.
    var recOffsets = null;
    function recOffsetsNow() {
      var o = {};
      SENSOR_IDS.forEach(function(id) { o[id] = sensors[id].offsets; });
      return o;
    }
    // ---- Recording-snapshots ----
    // De snapshots die tijdens deze opname zijn gemaakt, oplopend in de tijd. Van zo'n snapshot
    // hoort bij de recording alleen het nummer van de meting (de index in recFrames) waarop hij is
    // gemaakt en zijn notitie; de waarden staan al in de recording. Ze gaan mee in het bestand
    // (meta.recordingSnapshots, metaAppendForExport in grid.html) en komen terug bij het laden.
    //   {index, snap}: tijdens deze opname gemaakt; snap is de snapshot in snapFrames (gridsnapshot.js),
    //                  daar staat de notitie, die dus nog kan veranderen
    //   {index, note}: uit een geladen bestand
    // De snapshots zelf (snapFrames) blijven daarnaast bestaan en zijn apart op te slaan en te laden.
    var recSnaps = [];
    // De recording-snapshot waar de navigatie het laatst naartoe sprong (-1 = geen); alleen nodig om
    // twee snapshots op dezelfde meting uit elkaar te houden.
    var recSnapCur = -1;
    function recSnapNote(r) {
      const n = r.snap ? r.snap.note : r.note;
      return typeof n === 'string' ? n : '';
    }
    // Een snapshot (snapTake) tijdens een opname of een pauze daarin hoort bij de recording.
    // fromFrame: de snapshot komt van de knop op een sensor, in de meting die hierna aan de opname
    // wordt toegevoegd (applyFrame in grid.html); anders hoort hij bij de laatst opgenomen meting.
    function recSnapAdd(snap, fromFrame) {
      if (recState !== 'recording' && recState !== 'paused') return;
      const index = Math.max(0, (fromFrame && recState === 'recording') ? recFrames.length : recFrames.length - 1);
      recSnaps.push({index: index, snap: snap});
      miContentChanged(MI_REC);
      recUpdateInfo();
    }
    // Clear Snapshots: de snapshots van deze opname zijn weg; die uit een geladen bestand horen bij
    // dat bestand en blijven.
    function recSnapsDropLive() {
      if (!recSnaps.some(function(r) { return !!r.snap; })) return;
      recSnaps = recSnaps.filter(function(r) { return !r.snap; });
      recSnapCur = -1;
      recUpdateInfo();
      updateRecChart();
    }
    // Voor het bestand: [{index, note}], note alleen als die er is.
    function recSnapsExport() {
      return recSnaps.filter(function(r) { return r.index >= 0 && r.index < recFrames.length; }).map(function(r) {
        const n = recSnapNote(r);
        return n ? {index: r.index, note: n} : {index: r.index};
      });
    }
    function recSnapSig() { return JSON.stringify(recSnapsExport()); }
    // Uit de meta van een geladen bestand; wat niet bij deze recording kan horen, vervalt.
    function recSnapsFromMeta(meta, nFrames) {
      const list = (meta && Array.isArray(meta.recordingSnapshots)) ? meta.recordingSnapshots : [];
      return list.filter(function(x) { return x && Number.isInteger(x.index) && x.index >= 0 && x.index < nFrames; })
        .map(function(x) { return (typeof x.note === 'string' && x.note) ? {index: x.index, note: x.note.slice(0, 200)} : {index: x.index}; })
        .sort(function(a, b) { return a.index - b.index; });
    }
    // true als elke snapshot op de pagina een snapshot van de huidige recording is, en die recording
    // met precies deze snapshots en notities is opgeslagen of gedownload (MI_REC.snapSig, gezet bij
    // het maken van het bestand). Dan gaat er met de snapshots niets verloren (snapUnsaved,
    // gridusermode.js).
    function snapsInSavedRec() {
      if (snapFrames.length === 0 || recFrames.length === 0) return false;
      if (!MI_REC.downloaded && !MI_REC.sdName) return false;
      if (MI_REC.snapSig !== recSnapSig()) return false;
      return snapFrames.every(function(f) { return recSnaps.some(function(r) { return r.snap === f && r.index < recFrames.length; }); });
    }
    // Het nummer (in recSnaps) van de snapshot op de getoonde meting, of -1.
    function recSnapAt(shown) {
      if (recSnapCur >= 0 && recSnapCur < recSnaps.length && recSnaps[recSnapCur].index === shown) return recSnapCur;
      return recSnaps.findIndex(function(r) { return r.index === shown; });
    }
    // Navigatie in de balk onder de grafiek: 'first' | 'back' | 'forward' | 'last'. De recording
    // wordt gepauzeerd en springt naar de meting van die snapshot.
    function recSnapGoto(which) {
      if (recSnaps.length === 0 || (recState !== 'playing' && recState !== 'playpaused')) return;
      const shown = Math.max(0, playIdx - 1);   // in pauze wordt meting playIdx - 1 getoond (pollLoop)
      const cur = recSnapAt(shown);
      let k = -1;
      if (which === 'first') k = 0;
      else if (which === 'last') k = recSnaps.length - 1;
      else if (which === 'forward') k = cur >= 0 ? cur + 1 : recSnaps.findIndex(function(r) { return r.index > shown; });
      else if (cur >= 0) k = cur - 1;
      else for (let i = 0; i < recSnaps.length; i++) if (recSnaps[i].index < shown) k = i;
      if (k < 0 || k >= recSnaps.length) return;
      if (recState === 'playing') recPlayPause();
      recSnapCur = k;
      playIdx = recSnaps[k].index + 1;
      recUpdateInfo();
      recShowFrame(playIdx - 1);
      updateRecChart();
    }
    // De balk onder de grafiek: er zolang een recording wordt afgespeeld, ook als die geen
    // snapshots heeft (dan staat dat er).
    function recSnapUpdateUI() {
      const row = document.getElementById('recSnapRow');
      if (!row) return;
      const show = (recState === 'playing' || recState === 'playpaused') && recFrames.length > 0;
      row.style.display = show ? 'flex' : 'none';
      if (!show) return;
      const n = recSnaps.length;
      const shown = Math.max(0, playIdx - 1);
      const cur = recSnapAt(shown);
      const set = function(id, text) { const el = document.getElementById(id); if (el.textContent !== text) el.textContent = text; };
      set('recSnapCount', n === 0 ? 'Deze recording heeft geen snapshots.' : 'Snapshots in deze recording: ' + n);
      document.getElementById('recSnapNav').style.display = n === 0 ? 'none' : 'inline-flex';
      document.getElementById('btnRsBack').disabled = cur >= 0 ? cur === 0 : !recSnaps.some(function(r) { return r.index < shown; });
      document.getElementById('btnRsFwd').disabled = cur >= 0 ? cur === n - 1 : !recSnaps.some(function(r) { return r.index > shown; });
      document.getElementById('btnRsFirst').disabled = (n === 0 || cur === 0);
      document.getElementById('btnRsLast').disabled = (n === 0 || cur === n - 1);
      set('recSnapPos', cur >= 0 ? 'Snapshot ' + (cur + 1) + ' van ' + n : '');
      set('recSnapNote', cur >= 0 ? 'Notitie: ' + (recSnapNote(recSnaps[cur]) || '(geen notitie)') : '');
    }

    function recExportTag() {
      return recordingTag || {kind: 'normal', calibratedAt: null, tool: 'web', version: 1};
    }
    // Tijdstempel in LOKALE tijd (CEST) voor bestandsnamen: YYYY-MM-DDTHH-MM-SS.
    // (De datums in de data zelf, zoals calibDate, blijven ISO/UTC met 'Z'.)
    function recLocalStamp(d) {
      d = d || new Date();
      var p = function(n) { return String(n).padStart(2, '0'); };
      return d.getFullYear() + '-' + p(d.getMonth() + 1) + '-' + p(d.getDate()) + 'T' +
             p(d.getHours()) + '-' + p(d.getMinutes()) + '-' + p(d.getSeconds());
    }
    // ISO-tijd (UTC) leesbaar in lokale tijd: "YYYY-MM-DD HH:MM" (of met seconden).
    function recFmtLocal(iso, withSeconds) {
      var d = new Date(iso);
      if (isNaN(d.getTime())) return String(iso);
      var s = recLocalStamp(d).replace('T', ' ');
      s = s.slice(0, 10) + ' ' + s.slice(11).replace(/-/g, ':');
      return withSeconds ? s : s.slice(0, 16);
    }
    function recTagText() {
      if (!recordingTag || recordingTag.kind !== 'calibration') return '';
      var d = recordingTag.calibratedAt ? recFmtLocal(recordingTag.calibratedAt) : '?';
      return ' \u00b7 kalibratie-opname (' + d + ')';
    }

    // force: zonder de vraag van de pagina Kalibreren (recordAsk, gridusermode.js).
    function recRecord(force) {
      if (!force && recordAsk(() => recRecord(true))) return;
      snapNewRecording();   // Gebruiker, Onderzoeker: zonder de snapshots van de vorige opname (gridsnapshot.js)
      recFrames = [];
      playIdx = 0;
      recSnaps = [];
      recSnapCur = -1;
      recordingTag = null;
      recOffsets = recOffsetsNow();
      miReset(MI_REC);
      if (typeof acOnRecordingLoaded === 'function') acPreview = null;
      recState = 'recording';
      document.getElementById('btnRecord').classList.add('rec-active');
      document.getElementById('btnPause').disabled = false;
      document.getElementById('btnPause').classList.remove('pause-active');
      document.getElementById('btnStop').disabled = false;
      document.getElementById('btnPlay').disabled = true;
      document.getElementById('btnPlay').classList.remove('play-active');
      document.getElementById('btnPlayPause').disabled = true;
      document.getElementById('btnPlayPause').classList.remove('pause-active');
      document.getElementById('btnDownload').disabled = true;
      recUpdateInfo();
    }

    // Recording verwijderen (bij een snapshots-upload): terug naar de begintoestand met live data.
    function recClear() {
      recFrames = [];
      playIdx = 0;
      recSnaps = [];
      recSnapCur = -1;
      recordingTag = null;
      recOffsets = null;
      miReset(MI_REC);
      recState = 'idle';
      ['btnRecord', 'btnPlay'].forEach(function(b) { document.getElementById(b).classList.remove('rec-active', 'play-active'); });
      ['btnPause', 'btnPlayPause'].forEach(function(b) { document.getElementById(b).classList.remove('pause-active'); });
      ['btnPause', 'btnStop', 'btnPlay', 'btnPlayPause', 'btnDownload'].forEach(function(b) { document.getElementById(b).disabled = true; });
      if (typeof acOnRecordingLoaded === 'function') acOnRecordingLoaded();
      recUpdateInfo();
      updateRecChart();
    }

    function recPause() {
      if (recState === 'recording') {
        recState = 'paused';
        document.getElementById('btnPause').classList.add('pause-active');
        document.getElementById('btnDownload').disabled = (recFrames.length === 0);
      } else if (recState === 'paused') {
        recState = 'recording';
        miContentChanged(MI_REC);
        document.getElementById('btnPause').classList.remove('pause-active');
        document.getElementById('btnDownload').disabled = true;
      }
      recUpdateInfo();
    }

    function recStop() {
      if (recState !== 'recording' && recState !== 'paused') return;
      recState = 'stopped';
      document.getElementById('btnRecord').classList.remove('rec-active');
      document.getElementById('btnPause').disabled = true;
      document.getElementById('btnPause').classList.remove('pause-active');
      document.getElementById('btnStop').disabled = true;
      document.getElementById('btnPlay').disabled = (recFrames.length === 0);
      document.getElementById('btnDownload').disabled = (recFrames.length === 0);
      if (typeof acOnRecordingLoaded === 'function') acOnRecordingLoaded();
      prepSet(false);   // een volgende opname vraagt een nieuwe Meting Voorbereiden (gridprepare.js)
      recUpdateInfo();
      updateRecChart();
      miAfterStop();
    }

    // Bij Play: als er nog geen sensor geselecteerd is, de eerste ingeschakelde sensor met data
    // in de recording selecteren, en daarvan (als er nog geen cirkel geselecteerd is) de cirkel
    // met de laagste index - met hetzelfde effect als een muisklik.
    function recSensorCount(id) {
      for (const fr of recFrames) {
        const sd = fr.sensors.find(function(x) { return x.id === id; });
        if (sd && sd.count > 0) return sd.count;
      }
      return 0;
    }
    function recAutoSelect() {
      if (selectedSensorId === null) {
        const first = SENSOR_IDS.find(function(id) { return sensors[id].enabled && recSensorCount(id) > 0; });
        if (first === undefined) return;
        selectSensor(first);
      }
      if (selectedCircleIdx !== null) return;
      const s = sensors[selectedSensorId];
      const count = recSensorCount(selectedSensorId);
      if (!s.enabled || count === 0) return;
      if (s.cells.length === 0) createGrid(s, count, selectedSensorId);
      selectCircle(selectedSensorId, 0, { stopPropagation: function() {} });
    }

    function recPlay() {
      if (recFrames.length === 0) return;
      if (recState === 'playing' || recState === 'playpaused') {
        recState = 'stopped';
        document.getElementById('btnPlay').classList.remove('play-active');
        document.getElementById('btnPlayPause').classList.remove('pause-active');
        document.getElementById('btnPlayPause').disabled = true;
        recUpdateInfo();
        updateRecChart();
        return;
      }
      recState = 'playing';
      playIdx = 0;
      recResetFilters();
      recAutoSelect();
      document.getElementById('btnPlay').classList.add('play-active');
      document.getElementById('btnPlayPause').disabled = false;
      document.getElementById('btnRecord').classList.remove('rec-active');
      recUpdateInfo();
      updateRecChart();
    }

    function recPlayPause() {
      if (recState === 'playing') {
        recState = 'playpaused';
        document.getElementById('btnPlayPause').classList.add('pause-active');
      } else if (recState === 'playpaused') {
        recState = 'playing';
        recAutoSelect();
        document.getElementById('btnPlayPause').classList.remove('pause-active');
      }
      recUpdateInfo();
      updateRecChart();
    }

    // Download via de dialogen van gridmeasinfo.js (soort meting, patient-id, aantekening).
    function recDownload() {
      if (recFrames.length === 0) return;
      miDownloadClick(MI_REC);
    }

    function recUpload(event) {
      const file = event.target.files[0];
      if (!file) return;
      const reader = new FileReader();
      reader.onload = function(e) { recLoadText(e.target.result, file.name, false); };
      reader.readAsText(file);
      event.target.value = '';
    }

    // Een recording laden uit de tekst van een bestand: van de pc (Upload) of van de SD-kaart
    // (Laden, fromSd; gridsd.js).
    function recLoadText(text, name, fromSd) {
      let parsed;
      try { parsed = JSON.parse(text); } catch (err) { parsed = undefined; }
      // eerst de soort van het bestand controleren (gridmeasinfo.js)
      miCheckUpload(MI_REC, name, parsed, function() { try {
        const split = metaSplitFromImport(parsed);
        const data = split.frames;
        if (snapFrames.length > 0) snapClear();   // na de vraag in miConfirmReplace
        recFrames = data;
        playIdx = 0;
        recSnaps = recSnapsFromMeta(split.meta, data.length);
        recSnapCur = -1;
        recordingTag = (split.meta && split.meta.recording && split.meta.recording.kind === 'calibration')
          ? split.meta.recording : null;
        if (split.meta) applyMetaState(split.meta);
        recOffsets = recOffsetsNow();
        miLoaded(MI_REC, split.meta, name, fromSd);
        if (typeof acOnRecordingLoaded === 'function') acOnRecordingLoaded();
        recState = 'stopped';
        document.getElementById('btnRecord').classList.remove('rec-active');
        document.getElementById('btnPause').disabled = true;
        document.getElementById('btnPause').classList.remove('pause-active');
        document.getElementById('btnStop').disabled = true;
        document.getElementById('btnPlay').disabled = false;
        document.getElementById('btnPlay').classList.remove('play-active');
        document.getElementById('btnPlayPause').disabled = true;
        document.getElementById('btnPlayPause').classList.remove('pause-active');
        document.getElementById('btnDownload').disabled = false;
        recUpdateInfo();
        updateRecChart();
        recPlay();   // een geladen recording speelt meteen af
      } catch (err) {
        alert('Failed to load recording file: ' + err.message);
      } });
    }

    function recSliderChange(val) {
      playIdx = parseInt(val);
      recUpdateInfo();
      updateRecChart();
    }

    function recUpdateInfo() {
      const el = document.getElementById('recInfo');
      // het aantal snapshots dat bij deze recording hoort (recSnaps)
      const ns = recSnaps.length;
      const snapText = ns === 0 ? '' : ' \u00b7 ' + ns + (ns === 1 ? ' snapshot' : ' snapshots');
      if (recState === 'recording') el.textContent = 'Recording: ' + recFrames.length + ' frames' + snapText;
      else if (recState === 'paused') el.textContent = 'Paused: ' + recFrames.length + ' frames' + snapText;
      else if (recState === 'stopped') el.textContent = 'Stopped: ' + recFrames.length + ' frames' + snapText + recTagText();
      else if (recState === 'playing') el.textContent = 'Playing: ' + playIdx + '/' + recFrames.length + recTagText();
      else if (recState === 'playpaused') el.textContent = 'Paused: ' + playIdx + '/' + recFrames.length + recTagText();
      else el.textContent = 'Ready';
      if (typeof acUpdateRecalibButton === 'function') acUpdateRecalibButton();
      document.getElementById('btnRecSave').disabled = document.getElementById('btnDownload').disabled;
      snapUpdateSnapshotButton();
      var sl = document.getElementById('recSlider');
      var show = (recState === 'playing' || recState === 'playpaused');
      document.getElementById('recSliderRow').style.display = show ? 'block' : 'none';
      if (show) { sl.max = Math.max(0, recFrames.length - 1); sl.value = playIdx; }
      recSnapUpdateUI();
    }

    // ---- Afspelen: zelfde Value Filter als de cirkels, ook voor de loadcell ----
    // Filtertoestand van de cellen wissen, zodat de EMA (updateSensor) op het volgende frame
    // opnieuw begint - zoals de grafiek, die vanaf frame 0 filtert.
    function recResetFilters() {
      SENSOR_IDS.forEach(function(id) { sensors[id].filteredValues = null; sensors[id].emaRawValues = null; });
    }
    // Frame idx op het grid zetten: de sensorwaarden gaan door de EMA van updateSensor; de
    // loadcell-gram wordt vervangen door de op dezelfde manier gefilterde reeks
    // (recLcFilteredSeries, gridrecchart.js), zodat loadcell-venster en groene curve gelijk zijn.
    function recApplyFrame(idx, quiet) {
      const fr = recFrames[idx];
      if (!fr) return;
      const copy = { sensors: fr.sensors.map(function(sd) {
        if (!sd.hasLoadcell || !sensors[sd.id]) return sd;
        return Object.assign({}, sd, { loadcellGram: recLcFilteredSeries(sd.id)[idx] });
      }) };
      applyFrame(copy, quiet);
    }
    // Aantal frames waarna de EMA zijn startwaarde tot 0,1 % is vergeten (max 400).
    function recWarmupFrames(vf) {
      if (vf <= 0) return 0;
      if (vf >= 1) return 400;
      return Math.min(400, Math.ceil(Math.log(1e-3) / Math.log(vf)));
    }
    // Weergave in pauze of na een seek: de cel-EMA wordt stil opnieuw opgebouwd vanaf frame
    // idx-K en eindigt op frame idx. De cellen tonen dan dezelfde gefilterde waarde als de
    // grafiek, i.p.v. bij herhaald toepassen naar de ongefilterde framewaarde te convergeren.
    function recShowFrame(idx) {
      if (idx < 0 || idx >= recFrames.length) return;
      const start = Math.max(0, idx - recWarmupFrames(getValueFilter()));
      recResetFilters();
      for (let f = start; f < idx; f++) recApplyFrame(f, true);
      recApplyFrame(idx, false);
    }
)rawliteral";

} // end namespace crt
