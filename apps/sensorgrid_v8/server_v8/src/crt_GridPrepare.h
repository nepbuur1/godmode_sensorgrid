// by Marius Versteegen, 2026
// "Meting Voorbereiden" of the Grid visualization page: one button that measures the offsets of
// the pressure sensors and the tare of the loadcells of all active sensors. Also the measuring of
// the offsets itself (Remove Offset). Served separately.

#pragma once

namespace crt
{
	const char GRID_PREPARE_JS[] = R"rawliteral(
    // gridprepare.js - de rij onder de controls op de Grid View (Admin), Patient Meten en
    // Kalibreren: de knop "Meting Voorbereiden" met een "?" en, rechts, de knop "Kalibratie
    // Details" (calAutoInfo, gridcalfiles.js).
    // Meting Voorbereiden doet voor elke actieve sensor wat de knoppen Remove Offset
    // (removeOffset, grid.html) en Tare van de loadcell (lcTare, gridloadcell.js) per sensor doen.
    // Actief = de sensor staat aan (Enable Sensor) en stuurt metingen (ssState, gridstatus.js);
    // de tarra alleen als hij ook loadcellmetingen stuurt.
    // Record kan pas na een gelukte voorbereiding (prepOk): tot dan is de Record-knop grijs en
    // heeft Meting Voorbereiden een groene rand. Na Stop van een opname (recStop, gridrecplay.js)
    // is een nieuwe voorbereiding nodig. Op de pagina Kalibreren lukt de voorbereiding alleen als
    // elke actieve sensor ook loadcellmetingen stuurt.

    // ---- Offsets meten (Remove Offset, Meting Voorbereiden) ----
    // De offset van een cirkel = zijn ruwe waarde zonder belasting: het gemiddelde over OFF_MS.
    // Norm AutoCal rekent ermee (calShift, gridcircle.js), dus de ruis van een enkel frame zou een
    // vaste fout in elke gram-waarde worden. Tijdens het afspelen van een recording of snapshots
    // komen er geen live frames: dan is de offset het getoonde frame.
    const OFF_MS = 1000;
    var offCap = {};   // lopende metingen, per sensor-id {start, n, sum, done}

    // done(ok) (optioneel) na afloop; ok = false als er geen metingen waren.
    function offCapture(id, done) {
      const s = sensors[id];
      if (s.lastValues.length === 0) { if (done) done(false); return; }
      if (!prepLive()) { offStore(id, s.lastValues); if (done) done(true); return; }
      const old = offCap[id];
      offCap[id] = {start: Date.now(), n: 0, sum: null, done: done || null};
      if (old && old.done) old.done(false);
    }
    // Na elk live frame (fetchAll, grid.html).
    function offFrame() {
      Object.keys(offCap).forEach(key => {
        const c = offCap[key], s = sensors[key], v = s.lastValues;
        if (!s.enabled || v.length === 0 || (c.sum !== null && c.sum.length !== v.length)) return;
        if (c.sum === null) c.sum = v.map(() => 0);
        for (let i = 0; i < v.length; i++) c.sum[i] += v[i];
        c.n++;
      });
    }
    // Elke ronde van de pollLoop (grid.html): metingen die lang genoeg lopen afronden.
    function offTick() {
      Object.keys(offCap).forEach(key => {
        const c = offCap[key];
        if (Date.now() - c.start < OFF_MS) return;
        delete offCap[key];
        if (c.n > 0) offStore(Number(key), c.sum.map(x => x / c.n));
        if (c.done) c.done(c.n > 0);
      });
    }
    // De offsets vastleggen (in hele raw-eenheden: 1 raw is een fractie van een gram), de
    // Raw-weergave van Origineel naar "Met offset afgetrokken", en de ruismeting van 1 s starten
    // (residual, grid.html).
    function offStore(id, values) {
      sensors[id].offsets = values.map(v => Math.round(v));
      residual[id] = {start: Date.now(), samples: []};
      if (rawView === 'orig') setRawView('minus'); else offsetViewChanged();
    }

    // De offsets die bij de recording of de snapshots horen, voor de Info-dialoog
    // (miShowInfo, gridmeasinfo.js).
    function offInfoText(m) {
      const pre = 'Offsetcompensatie in Norm AutoCal: ';
      const off = acCompOn ? '' : ' De compensatie staat nu uit (AutoCal: offset compenseren).';
      if (m === MI_REC) {
        const ids = SENSOR_IDS.filter(id => (recOffsets ? !!recOffsets[id] : !!sensors[id].offsets));
        if (ids.length === 0) return pre + 'nee, bij deze opname zijn geen offsets gemeten.';
        return pre + 'ja, voor ' + prepNames(ids.map(id => 'sensor ' + id)) + ', met de offsets die bij deze opname horen.' + off;
      }
      const n = snapFrames.length, own = snapFrames.filter(f => !!f.offsets).length;
      const page = SENSOR_IDS.some(id => !!sensors[id].offsets);
      if (n > 0 && own === n) return pre + 'ja, met de offsets die bij elke snapshot zijn vastgelegd.' + off;
      if (own > 0) {
        return pre + 'bij ' + own + ' van de ' + n + ' snapshots met de eigen offsets; bij de andere ' +
          (page ? 'met de laatst gemeten offsets.' : 'niet.') + off;
      }
      if (page) return pre + 'ja, met dezelfde offsets voor alle snapshots.' + off;
      return pre + 'nee, bij deze snapshots zijn geen offsets gemeten.';
    }

    // ---- De rij met Meting Voorbereiden ----
    const PREP_LABEL = 'Meting Voorbereiden (Remove grid offsets en meet Loadcell Tarras)';
    const PREP_BUSY_LABEL = 'Bezig met meten...';
    const PREP_REC_TIP = 'De meting is nog niet voorbereid. Druk eerst op de knop Meting Voorbereiden.';
    // Een loadcell die metingen stuurt, moet gekalibreerd zijn (lcIsCalibrated, gridloadcell.js).
    // Een Gebruiker ziet het loadcell-venster met de "?" niet: hij vraagt het aan een Onderzoeker.
    const PREP_LC_UNCAL = 'De loadcell is nog niet gekalibreerd. Klik op het vraagteken naast de Kalibreer knop van de loadcell voor informatie hoe je dat kunt doen.';
    const PREP_LC_UNCAL_GEBRUIKER = 'De loadcell is nog niet gekalibreerd. Vraag een Onderzoeker om de loadcell te kalibreren.';
    // Waarschuwing als een cirkel zonder de compensatie onbelast meer dan zoveel gram zou tonen:
    // dan is het grid waarschijnlijk niet onbelast (of de sensor is sterk verlopen).
    const PREP_WARN_GRAM = 150;
    // Is de laatste voorbereiding gelukt (sinds de pagina is geopend en sinds de laatste Stop)?
    var prepOk = false;
    var prepBusy = false;

    // Na accPage (de rol en de modus zijn bekend). In Meting bekijken en Snapshots bekijken is er
    // geen live data: daar komt de rij niet.
    function prepInit() {
      if ((userMode !== null && userMode !== 'meten') || document.getElementById('prepRow')) return;
      const row = miEl('div', 'prep-row');
      row.id = 'prepRow';
      const run = miButton(row, PREP_LABEL, prepRun);
      run.id = 'btnPrep';
      run.className = 'prep-btn';
      const help = miButton(row, '?', prepHelp);
      help.id = 'btnPrepHelp';
      help.className = 'prep-help';
      help.title = 'Uitleg van Meting Voorbereiden';
      const controls = document.querySelector('.controls');
      controls.parentNode.insertBefore(row, controls.nextSibling);
      // Een grijze knop krijgt zelf geen muis-events: de span eromheen toont waarom hij grijs is
      // (data-tip, grid.html), zoals bij Herkalibreer druksensoren.
      const rec = document.getElementById('btnRecord');
      const wrap = miEl('span', '');
      wrap.id = 'recWrap';
      wrap.dataset.tipMs = 300;
      rec.parentNode.insertBefore(wrap, rec);
      wrap.appendChild(rec);
      prepSync();
    }

    // Rand van de knop (groen = nog doen, grijs = gedaan) en de Record-knop. Een lopende opname
    // houdt zijn Record-knop. Op een pagina zonder de rij verandert er niets.
    function prepSync() {
      const b = document.getElementById('btnPrep');
      if (!b) return;
      b.classList.toggle('prep-done', prepOk);
      const off = !prepOk && recState !== 'recording' && recState !== 'paused';
      document.getElementById('btnRecord').disabled = off;
      const wrap = document.getElementById('recWrap');
      if (off) wrap.dataset.tip = PREP_REC_TIP; else delete wrap.dataset.tip;
    }
    function prepSet(ok) {
      prepOk = ok;
      prepSync();
    }
    // Tijdens het meten (OFF_MS): de knop toont dat en is niet te kiezen; hij houdt zijn breedte.
    function prepSetBusy(busy) {
      prepBusy = busy;
      const b = document.getElementById('btnPrep');
      if (!b) return;
      if (busy) b.style.minWidth = b.offsetWidth + 'px';
      b.textContent = busy ? PREP_BUSY_LABEL : PREP_LABEL;
      b.disabled = busy;
    }

    function prepHelp() {
      const box = miOpen('Meting voorbereiden');
      box.appendChild(miEl('p', '', 'Zorg ervoor dat de loadcells en de sensorgrid onbelast zijn.'));
      box.appendChild(miEl('p', '', 'Druk vervolgens op de Meting Voorbereiden knop.'));
      box.appendChild(miEl('p', '', 'Dat meet de offsets van de druksensors en loadcellen, zodat daarvoor gecompenseerd kan worden.'));
      miButton(box.appendChild(miEl('div', 'mi-buttons')), 'OK', miClose);
    }

    // Komen de waarden op de pagina nu van de sensoren (en niet uit een recording of snapshots)?
    function prepLive() {
      return !(snapReplaying && snapFrames.length > 0) && recState !== 'playing' && recState !== 'playpaused';
    }
    // "sensor 1", "sensor 1 en sensor 2", "sensor 1, sensor 2 en sensor 3"
    function prepNames(list) {
      return list.length <= 1 ? list.join('') : list.slice(0, -1).join(', ') + ' en ' + list[list.length - 1];
    }

    // De gekalibreerde cirkels van sensor id waarvan de offset ver van het nulpunt van hun
    // kalibratie ligt: {n, total, maxGram}, of null als er geen is.
    function prepOffsetCheck(id) {
      const s = sensors[id];
      let n = 0, total = 0, maxGram = 0;
      (s.offsets || []).forEach((off, i) => {
        const pw = s.pwl && s.pwl[i];
        if (!pw || pw.length < 2) return;
        total++;
        const g = Math.abs(pwlLookup(off, pw) - pw[0].gram);
        if (g > PREP_WARN_GRAM) n++;
        if (g > maxGram) maxGram = g;
      });
      return n > 0 ? {n: n, total: total, maxGram: maxGram} : null;
    }

    // De loadcell-kalibratie van de sensoren in ids is ouder dan een dag (lcCalOld): eerst navragen.
    // Ja = verder met de voorbereiding, Nee = afgebroken (er is niets gemeten).
    function prepAskOld(ids) {
      const when = id => sensors[id].lcCalAt ? recFmtLocal(sensors[id].lcCalAt) : 'een onbekend tijdstip';
      const box = miOpen('Loadcell kalibratie');
      if (ids.every(id => when(id) === when(ids[0]))) {
        box.appendChild(miEl('p', '', 'De laatste loadcell kalibratie is van ' + when(ids[0]) + '.'));
      } else {
        box.appendChild(miEl('p', '', 'De laatste loadcell kalibratie is van:'));
        const ul = box.appendChild(miEl('ul', 'cal-summary'));
        ids.forEach(id => ul.appendChild(miEl('li', '', 'Sensor ' + id + ': ' + when(id))));
      }
      box.appendChild(miEl('p', '', 'Is dat acceptabel?'));
      const row = box.appendChild(miEl('div', 'mi-buttons'));
      const yes = miButton(row, 'Ja, ga verder', () => { miClose(); prepRun(true); });
      yes.id = 'prepOldYes';
      yes.style.whiteSpace = 'nowrap';   // de lange knop ernaast mag breken, deze niet
      miButton(row, 'Nee, ik wil eerst een nieuwe kalibratie maken', miClose).id = 'prepOldNo';
    }

    // confirmed === true: de vraag over een oude loadcell-kalibratie is met Ja beantwoord.
    function prepRun(confirmed) {
      if (prepBusy) return;
      if (!prepLive()) {
        prepSet(false);
        prepResult('Meting niet voorbereid', ['Meting voorbereiden kan alleen met live metingen: niet tijdens het afspelen van ' +
          'een recording of van snapshots. Er is niets gemeten.'], [], []);
        return;
      }
      const active = [], skipped = [];
      SENSOR_IDS.forEach(id => {
        const s = sensors[id];
        if (!s.enabled || !ssState(id).grid || s.lastValues.length === 0) skipped.push('sensor ' + id); else active.push(id);
      });
      if (active.length === 0) {
        prepSet(false);
        prepResult('Meting niet voorbereid', ['Geen enkele sensor is actief (aan, en stuurt metingen). Er is niets gemeten.'], [], []);
        return;
      }
      // de loadcellen die metingen sturen: gekalibreerd, en niet te lang geleden?
      const lcIds = active.filter(id => ssState(id).lc);
      const uncal = lcIds.filter(id => !lcIsCalibrated(sensors[id]));
      if (uncal.length > 0) {
        prepSet(false);
        prepResult('Meting niet voorbereid', [userRole === 0 ? PREP_LC_UNCAL_GEBRUIKER : PREP_LC_UNCAL,
          'Het gaat om de loadcell van ' + prepNames(uncal.map(id => 'sensor ' + id)) + '. Er is niets gemeten.'], [], []);
        return;
      }
      const old = lcIds.filter(id => lcCalOld(sensors[id]));
      if (old.length > 0 && confirmed !== true) { prepAskOld(old); return; }
      // de offsets: het gemiddelde over OFF_MS, daarna verder in prepFinish
      prepSetBusy(true);
      const got = {};
      let pending = active.length;
      active.forEach(id => removeOffset(id, ok => {
        got[id] = ok;
        if (--pending === 0) prepFinish(active, skipped, got);
      }));
    }
    function prepFinish(active, skipped, got) {
      prepSetBusy(false);
      const done = [], noLc = [], warn = [];
      active.forEach(id => {
        if (!got[id]) { skipped.push('sensor ' + id); return; }   // viel weg tijdens het meten
        const lc = ssState(id).lc;
        if (lc) lcTare(id); else noLc.push('sensor ' + id);
        done.push('Sensor ' + id + ': offsets van de druksensoren gemeten, ' +
          (lc ? 'tarra van de loadcell gemeten' : 'geen tarra (stuurt geen loadcellmetingen)'));
        const far = prepOffsetCheck(id);
        if (far && umPage !== 'kalibreren') {
          warn.push('Let op: bij sensor ' + id + ' wijkt de offset van ' + far.n + ' van de ' + far.total +
            ' gekalibreerde cirkels sterk af van die tijdens de kalibratie (tot ongeveer ' + Math.round(far.maxGram) +
            ' g). Is het sensorgrid echt onbelast? Zo niet: ontlast het en druk opnieuw op Meting Voorbereiden.');
        }
      });
      skipped.sort();
      if (done.length === 0) {
        prepSet(false);
        prepResult('Meting niet voorbereid', ['Geen enkele sensor is actief (aan, en stuurt metingen). Er is niets gemeten.'], [], []);
        return;
      }
      const after = skipped.length > 0 ? ['Niet actief, overgeslagen: ' + skipped.join(', ') + '.'] : [];
      // Kalibreren: zonder loadcell kan een sensor niet gekalibreerd worden.
      if (umPage === 'kalibreren' && noLc.length > 0) {
        prepSet(false);
        prepResult('Voorbereiding mislukt', [
          (noLc.length === 1 ? 'De loadcell van ' + noLc[0] + ' ontbreekt: hij stuurt geen metingen.'
                             : 'De loadcellen van ' + prepNames(noLc) + ' ontbreken: ze sturen geen metingen.'),
          'Daardoor is de voorbereiding van de kalibratiemeting mislukt.',
          'Wel gemeten (gemiddeld over 1 seconde):'], done, after);
        return;
      }
      prepSet(true);
      prepResult('Meting voorbereid', ['Gemeten (gemiddeld over 1 seconde):'], done, after, warn);
    }
    function prepResult(title, intro, items, after, warn) {
      const box = miOpen(title);
      intro.forEach(t => box.appendChild(miEl('p', '', t)));
      if (items.length > 0) {
        const ul = box.appendChild(miEl('ul', 'cal-summary'));
        items.forEach(t => ul.appendChild(miEl('li', '', t)));
      }
      after.forEach(t => box.appendChild(miEl('p', '', t)));
      (warn || []).forEach(t => box.appendChild(miEl('p', 'prep-warn', t)));
      miButton(box.appendChild(miEl('div', 'mi-buttons')), 'OK', miClose);
    }
)rawliteral";

} // end namespace crt
