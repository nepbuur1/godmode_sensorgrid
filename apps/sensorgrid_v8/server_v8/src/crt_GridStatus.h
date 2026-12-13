// by Marius Versteegen, 2026
// Sensor status bar of the Grid visualization page (Admin, Onderzoeker, Gebruiker in Patient
// meten): per sensor a circle (sensor grid sends data) and a square (its loadcell sends data).
// Served separately.

#pragma once

namespace crt
{
	const char GRID_STATUS_JS[] = R"rawliteral(
    // gridstatus.js - statusbalk "Sensor 1..4" onder de snapshotbalk. Zichtbaar voor Admin,
    // Onderzoeker en een Gebruiker in Patient meten (verborgen in Meting bekijken en Snapshots
    // bekijken). Per sensor een cirkel (de sensorgrid stuurt metingen) en rechts daarvan een
    // vierkant (de loadcell stuurt metingen): groen of rood. fetchAll() (grid.html) geeft elke live
    // meting door via ssUpdate(); tijdens het afspelen van een recording of snapshots, als er geen
    // live data wordt opgehaald, haalt ssStatusPoll() zelf eens per seconde de status op.

    // Zo lang mag de laatste meting van een sensor oud zijn (ageMs van /api/allmeasurements) om nog
    // als "stuurt data" te gelden. De server pollt de sensoren om de beurt; een sensor die niet
    // antwoordt houdt de andere hooguit ~1,2 s op (6 x 200 ms), daarom ruim daarboven.
    const SS_MAX_AGE_MS = 3000;
    // Zo lang mag de laatste geslaagde fetch geleden zijn; daarna (server weg, of bezig met de
    // SD-kaart) staat alles op rood.
    const SS_MAX_FETCH_AGE_MS = 3000;

    // Zonder live data (afspelen) haalt de balk zelf de status op, zo vaak:
    const SS_STATUS_POLL_MS = 1000;

    let ssLast = null;     // laatste /api/allmeasurements-antwoord
    let ssLastMs = 0;      // tijdstip daarvan (Date.now())
    let ssPolling = false; // ssStatusPoll() wacht op een antwoord

    function ssBuild() {
      const bar = document.getElementById('sensorStatusBar');
      if (!bar || bar.childElementCount > 0) return;
      SENSOR_IDS.forEach(id => {
        const item = bar.appendChild(miEl('div', 'ss-item'));
        item.appendChild(miEl('div', 'ss-label', 'Sensor ' + id));
        const marks = item.appendChild(miEl('div', 'ss-marks'));
        marks.appendChild(miEl('span', 'ss-mark ss-circle ss-off')).id = 'ssGrid' + id;
        marks.appendChild(miEl('span', 'ss-mark ss-square ss-off')).id = 'ssLc' + id;
      });
      const help = bar.appendChild(miEl('button', 'ss-help', '?'));
      help.type = 'button';
      help.title = 'Uitleg van de kleuren';
      help.onclick = ssShowHelp;
      ssRefresh();
    }

    // De metingen ophalen met een tijdslimiet; null als het niet lukt. Zonder limiet wacht de
    // browser op dat ene verzoek tot de verbinding het zelf opgeeft: na een storing van een paar
    // seconden is dat 10 tot 20 s (TCP herhaalt met steeds langere tussenpozen). Na de limiet
    // probeert de volgende ronde het opnieuw over een nieuwe verbinding. 'no-store': niet via de
    // cache van de browser, die een tweede verzoek naar hetzelfde adres op het eerste laat wachten.
    const SS_FETCH_MS = 2000;
    async function ssFetchMeasurements() {
      const ctl = new AbortController();
      const timer = setTimeout(() => ctl.abort(), SS_FETCH_MS);
      try {
        const res = await fetch('/api/allmeasurements', {cache: 'no-store', signal: ctl.signal});
        if (!res.ok) { ssFail('HTTP ' + res.status); return null; }
        return await res.json();
      } catch (e) {
        ssFail(ctl.signal.aborted ? 'geen antwoord binnen ' + ssSec(SS_FETCH_MS) : (e && e.message));
        return null;
      } finally {
        clearTimeout(timer);
      }
    }

    function ssUpdate(all) {
      const now = Date.now();
      ssNote(all, now);
      ssLast = all;
      ssLastMs = now;
      ssRefresh();
    }

    // ---- Haperingenlog (diagnose) ----
    // Elke keer dat de live metingen langer dan SS_GAP_MS wegbleven: wanneer, hoe lang en, voor
    // zover de pagina dat kan zien, waardoor. Bewaard in deze browser (localStorage gvStallLog) en
    // te zien in de uitleg van de statusbalk (Admin, Onderzoeker).
    //   - geen antwoord van de server: de tijd tussen twee antwoorden. De browser weet van het
    //     traagste verzoek of het verbinden zo lang duurde of het wachten op het antwoord.
    //   - de server is opnieuw gestart: upMs van het antwoord is kleiner dan dat van het vorige.
    //   - een sensor stuurde geen metingen terwijl de server wel antwoordde (ageMs); drops telt
    //     hoe vaak de server de sensor heeft afgemeld.
    // Een tabblad dat niet zichtbaar is, wordt door de browser afgeremd (tot een keer per minuut):
    // dat telt niet mee. Na het weer zichtbaar worden telt de tijd vanaf dat moment.
    const SS_GAP_MS = 2000;
    const SS_LOG_MAX = 40;
    let ssLog = [];
    try { ssLog = JSON.parse(localStorage.getItem('gvStallLog') || '[]'); } catch (e) { ssLog = []; }
    if (!Array.isArray(ssLog)) ssLog = [];
    let ssPrevUp = null;                // upMs van het vorige antwoord
    let ssVisibleMs = 0;                // sinds wanneer het tabblad weer zichtbaar is
    let ssFails = 0, ssFailText = '';   // mislukte verzoeken sinds het laatste antwoord
    const ssStale = {};                 // per sensor-id {since, drops}: stuurt niets, de server antwoordt wel
    document.addEventListener('visibilitychange', () => { if (document.visibilityState === 'visible') ssVisibleMs = Date.now(); });
    function ssSec(ms) { return (ms / 1000).toFixed(1).replace('.', ',') + ' s'; }
    function ssFail(text) { ssFails++; ssFailText = String(text); }
    // Het geheugen van de server (heap, in /api/allmeasurements): vrij, het grootste vrije blok en
    // de laagste stand sinds de start. Elke hapering krijgt de stand van dat moment mee; ssHeap0
    // is de stand bij het eerste antwoord sinds deze pagina openging (of sinds een herstart van de
    // server), om te zien of het geheugen in de loop van de tijd achteruitgaat.
    let ssHeap0 = null;   // {at (ms), heap, block}
    function ssKb(bytes) { return Math.round(bytes / 1024) + ' kB'; }
    function ssMemText(heap, block) { return ssKb(heap) + ' vrij, grootste blok ' + ssKb(block); }
    function ssLogAdd(atMs, ms, what, all) {
      const x = {at: new Date(atMs).toISOString(), ms: Math.round(ms), what: what};
      if (all && typeof all.heap === 'number') { x.heap = all.heap; x.block = all.heapBlock; }
      ssLog.push(x);
      if (ssLog.length > SS_LOG_MAX) ssLog = ssLog.slice(-SS_LOG_MAX);
      try { localStorage.setItem('gvStallLog', JSON.stringify(ssLog)); } catch (e) {}
    }
    // Het traagste verzoek om metingen sinds de vorige keer, volgens de browser. Maakt ook de
    // buffer van de browser leeg (die is anders na 250 verzoeken vol).
    function ssSlowest() {
      let best = null;
      try {
        performance.getEntriesByType('resource').forEach(e => {
          if (e.name.indexOf('/api/allmeasurements') >= 0 && (!best || e.duration > best.duration)) best = e;
        });
        performance.clearResourceTimings();
      } catch (e) {}
      return best;
    }
    function ssNote(all, now) {
      const slow = ssSlowest();
      const from = Math.max(ssLastMs, ssVisibleMs);
      const gap = ssLastMs ? now - from : 0;
      const up = typeof all.upMs === 'number' ? all.upMs : null;
      if (gap > SS_GAP_MS && document.visibilityState === 'visible') {
        let what;
        if (up !== null && ssPrevUp !== null && up < ssPrevUp) {
          what = 'de server is opnieuw gestart (' + ssSec(up) + ' voor het eerste antwoord)';
        } else {
          const parts = [];
          if (slow && slow.duration > 1000 && slow.requestStart > 0) {
            // de drie fasen van het traagste verzoek: wachten in de browser (op een vrije verbinding
            // of op een eerder verzoek naar hetzelfde adres), verbinding maken, wachten op het antwoord
            const queued = slow.connectStart - slow.startTime, conn = slow.connectEnd - slow.connectStart;
            const wait = slow.responseStart - slow.requestStart;
            const ph = [];
            if (queued > 500) ph.push('wachtte ' + ssSec(queued) + ' in de browser');
            if (conn > 500) ph.push('verbinding maken duurde ' + ssSec(conn));
            if (wait > 500) ph.push('het antwoord liet ' + ssSec(wait) + ' op zich wachten');
            if (ph.length) parts.push('traagste verzoek ' + ssSec(slow.duration) + ': ' + ph.join(', '));
          }
          if (ssFails > 0) parts.push(ssFails + ' mislukte verzoeken (laatste: ' + ssFailText + ')');
          what = 'geen antwoord van de server' + (parts.length ? ': ' + parts.join('; ') : '');
        }
        if (ssVisibleMs > ssLastMs) what += ' (direct nadat het tabblad weer zichtbaar werd)';
        ssLogAdd(from, gap, what, all);
      }
      ssFails = 0;
      if (typeof all.heap === 'number' && (ssHeap0 === null || (up !== null && ssPrevUp !== null && up < ssPrevUp))) {
        ssHeap0 = {at: now, heap: all.heap, block: all.heapBlock};
      }
      if (up !== null) ssPrevUp = up;
      (Array.isArray(all.sensors) ? all.sensors : []).forEach(d => {
        const old = typeof d.ageMs === 'number' && d.ageMs > SS_MAX_AGE_MS;
        const st = ssStale[d.id];
        if (old && !st) {
          ssStale[d.id] = {since: now - d.ageMs, drops: d.drops};
        } else if (!old && st) {
          delete ssStale[d.id];
          if (d.ageMs >= 0) {
            ssLogAdd(st.since, now - st.since, 'sensor ' + d.id + ' stuurde geen metingen, de server antwoordde wel' +
              (typeof d.drops === 'number' && d.drops !== st.drops ? ' (de sensor is opnieuw aangemeld)' : ''), all);
          }
        }
      });
    }
    function ssShowLog(box) {
      if (ssLast && typeof ssLast.heap === 'number') {
        const min = Math.round(ssLast.upMs / 60000);
        box.appendChild(miEl('p', '', 'Geheugen van de server: nu ' + ssMemText(ssLast.heap, ssLast.heapBlock) +
          (ssHeap0 ? '; om ' + recFmtLocal(new Date(ssHeap0.at).toISOString(), true).slice(11) + ' ' + ssMemText(ssHeap0.heap, ssHeap0.block) : '') +
          '; laagste stand sinds de start ' + ssKb(ssLast.heapMin) + '. De server draait ' +
          (min < 120 ? min + ' min' : Math.floor(min / 60) + ' uur en ' + (min % 60) + ' min') + '.' +
          // verbindingen waarover geen verzoek kwam en die de server na 0,3 s heeft losgelaten
          // (crt_SilentDropWebServer.h); voorheen hield elk daarvan de server 5 s vast
          (typeof ssLast.silentDrops === 'number' ? ' Stille verbindingen losgelaten: ' + ssLast.silentDrops + '.' : '')));
      }
      box.appendChild(miEl('p', '', ssLog.length === 0 ? 'Haperingen in de live metingen: geen vastgelegd (in deze browser).'
        : 'Haperingen in de live metingen (in deze browser; de laatste ' + Math.min(10, ssLog.length) + ' van ' + ssLog.length + '):'));
      if (ssLog.length > 0) {
        const ul = box.appendChild(miEl('ul', 'cal-summary'));
        ssLog.slice(-10).reverse().forEach(x => ul.appendChild(miEl('li', '', recFmtLocal(x.at, true) + ' \u2013 ' + ssSec(x.ms) + ': ' + x.what +
          (typeof x.heap === 'number' ? ' [geheugen: ' + ssMemText(x.heap, x.block) + ']' : ''))));
      }
      const nav = ssNavFails();
      if (nav.length === 0) return;
      box.appendChild(miEl('p', '', 'Mislukte navigaties (de Oeps-pagina; in deze browser; de laatste ' + Math.min(10, nav.length) + ' van ' + nav.length + '):'));
      const ul2 = box.appendChild(miEl('ul', 'cal-summary'));
      nav.slice(-10).reverse().forEach(x => ul2.appendChild(miEl('li', '', recFmtLocal(x.at, true) + ' \u2013 ' + x.page + ': ' + x.why)));
    }
    // De keren dat een pagina niet volledig binnenkwam en de Oeps-pagina verscheen (de
    // paginawacht, crt_PageGuard.h): [{at, page, why}], in deze browser.
    function ssNavFails() {
      try {
        const a = JSON.parse(localStorage.getItem('sgNavFail') || '[]');
        return Array.isArray(a) ? a : [];
      } catch (e) { return []; }
    }
    function ssLogClear() {
      ssLog = [];
      try { localStorage.removeItem('gvStallLog'); localStorage.removeItem('sgNavFail'); } catch (e) {}
      miClose();
      ssShowHelp();
    }

    function ssSet(el, on, text) {
      if (!el) return;
      el.classList.toggle('ss-on', on);
      el.classList.toggle('ss-off', !on);
      el.title = text;
    }

    // Stuurt sensor id nu metingen, volgens het laatste antwoord? {grid, lc}; ook voor Meting
    // Voorbereiden (gridprepare.js).
    function ssState(id) {
      const fresh = ssLast !== null && Date.now() - ssLastMs <= SS_MAX_FETCH_AGE_MS;
      const d = fresh && Array.isArray(ssLast.sensors) ? ssLast.sensors.find(x => x.id === id) : null;
      const grid = !!d && typeof d.ageMs === 'number' && d.ageMs >= 0 && d.ageMs <= SS_MAX_AGE_MS && d.count > 0;
      return {grid: grid, lc: grid && !!d.hasLoadcell};
    }
    function ssRefresh() {
      SENSOR_IDS.forEach(id => {
        const st = ssState(id), gridOn = st.grid, lcOn = st.lc;
        ssSet(document.getElementById('ssGrid' + id), gridOn,
          'Sensor ' + id + (gridOn ? ' stuurt metingen' : ' stuurt geen metingen'));
        ssSet(document.getElementById('ssLc' + id), lcOn,
          'Loadcell van sensor ' + id + (lcOn ? ' stuurt metingen' : ' stuurt geen metingen'));
      });
    }

    // Alleen als de live-lus niets ophaalt (afspelen, snapshot replay) en de balk zichtbaar is.
    // De metingen zelf worden hier niet getoond, alleen de status.
    async function ssStatusPoll() {
      if (ssPolling || !pageReady || userMode === 'bekijken' || userMode === 'snapshots') return;
      // de live-lus levert al (elke 100 ms); de halve periode, want ssLastMs ligt net na de vorige tik
      if (Date.now() - ssLastMs < SS_STATUS_POLL_MS / 2) return;
      ssPolling = true;
      const all = await ssFetchMeasurements();
      if (all) ssUpdate(all);
      ssPolling = false;
    }

    function ssShowHelp() {
      const box = miOpen('Uitleg statusbalk');
      box.appendChild(miEl('p', '', 'Onder elk sensorlabel staan een cirkel en een vierkant.'));
      box.appendChild(miEl('p', '', 'Cirkel: de sensor (het sensorgrid). Groen: de sensor stuurt metingen. ' +
        'Rood: er komen geen metingen van deze sensor binnen (bijvoorbeeld uit, leeg of buiten bereik).'));
      box.appendChild(miEl('p', '', 'Vierkant: de loadcell van die sensor. Groen: de loadcell stuurt metingen. ' +
        'Rood: er komen geen loadcellmetingen binnen (geen loadcell aangesloten, of de sensor zelf stuurt niets).'));
      box.appendChild(miEl('p', 'pid-note', 'Voorbeeld: een groene cirkel met een rood vierkant onder "Sensor 1" betekent ' +
        'dat sensor 1 wel metingen van zijn druksensoren stuurt, maar geen loadcellmetingen.'));
      const row = miEl('div', 'mi-buttons');
      if (isAdmin || userRole === ROLE_ONDERZOEKER) {
        ssShowLog(box);
        if (ssLog.length > 0 || ssNavFails().length > 0) miButton(row, 'Log wissen', ssLogClear);
      }
      miButton(box.appendChild(row), 'OK', miClose);
    }

    // De timers pas als de pagina er is: de scripts na dit bestand (met SENSOR_IDS) laden nog.
    document.addEventListener('DOMContentLoaded', () => {
      ssBuild();
      setInterval(ssRefresh, 500);   // ook rood worden als er geen antwoorden meer komen
      setInterval(ssStatusPoll, SS_STATUS_POLL_MS);
    });
)rawliteral";

} // end namespace crt
