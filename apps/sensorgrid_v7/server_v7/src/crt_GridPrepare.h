// by Marius Versteegen, 2026
// "Meting Voorbereiden" of the Grid visualization page: one button that measures the offsets of
// the pressure sensors and the tare of the loadcells of all active sensors. Served separately.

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

    const PREP_LABEL = 'Meting Voorbereiden (Remove grid offsets en meet Loadcell Tarras)';
    const PREP_REC_TIP = 'De meting is nog niet voorbereid. Druk eerst op de knop Meting Voorbereiden.';
    // Is de laatste voorbereiding gelukt (sinds de pagina is geopend en sinds de laatste Stop)?
    var prepOk = false;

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

    function prepRun() {
      if (!prepLive()) {
        prepSet(false);
        prepResult('Meting niet voorbereid', ['Meting voorbereiden kan alleen met live metingen: niet tijdens het afspelen van ' +
          'een recording of van snapshots. Er is niets gemeten.'], [], []);
        return;
      }
      const done = [], skipped = [], noLc = [];
      SENSOR_IDS.forEach(id => {
        const s = sensors[id], st = ssState(id);
        if (!s.enabled || !st.grid || s.lastValues.length === 0) { skipped.push('sensor ' + id); return; }
        removeOffset(id);
        if (st.lc) lcTare(id); else noLc.push('sensor ' + id);
        done.push('Sensor ' + id + ': offsets van de druksensoren gemeten, ' +
          (st.lc ? 'tarra van de loadcell gemeten' : 'geen tarra (stuurt geen loadcellmetingen)'));
      });
      if (done.length === 0) {
        prepSet(false);
        prepResult('Meting niet voorbereid', ['Geen enkele sensor is actief (aan, en stuurt metingen). Er is niets gemeten.'], [], []);
        return;
      }
      const after = skipped.length > 0 ? ['Niet actief, overgeslagen: ' + skipped.join(', ') + '.'] : [];
      // Kalibreren: zonder loadcell kan een sensor niet gekalibreerd worden.
      if (umPage === 'kalibreren' && noLc.length > 0) {
        prepSet(false);
        const names = noLc.length === 1 ? noLc[0] : noLc.slice(0, -1).join(', ') + ' en ' + noLc[noLc.length - 1];
        prepResult('Voorbereiding mislukt', [
          (noLc.length === 1 ? 'De loadcell van ' + names + ' ontbreekt: hij stuurt geen metingen.'
                             : 'De loadcellen van ' + names + ' ontbreken: ze sturen geen metingen.'),
          'Daardoor is de voorbereiding van de kalibratiemeting mislukt.',
          'Wel gemeten met de waarden van dit moment:'], done, after);
        return;
      }
      prepSet(true);
      prepResult('Meting voorbereid', ['Gemeten met de waarden van dit moment:'], done, after);
    }
    function prepResult(title, intro, items, after) {
      const box = miOpen(title);
      intro.forEach(t => box.appendChild(miEl('p', '', t)));
      if (items.length > 0) {
        const ul = box.appendChild(miEl('ul', 'cal-summary'));
        items.forEach(t => ul.appendChild(miEl('li', '', t)));
      }
      after.forEach(t => box.appendChild(miEl('p', '', t)));
      miButton(box.appendChild(miEl('div', 'mi-buttons')), 'OK', miClose);
    }
)rawliteral";

} // end namespace crt
