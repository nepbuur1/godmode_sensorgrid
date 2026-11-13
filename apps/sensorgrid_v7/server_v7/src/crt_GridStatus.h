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

    function ssUpdate(all) {
      ssLast = all;
      ssLastMs = Date.now();
      ssRefresh();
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
      try {
        const res = await fetch('/api/allmeasurements');
        if (res.ok) ssUpdate(await res.json());
      } catch (e) {
      }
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
      miButton(box.appendChild(miEl('div', 'mi-buttons')), 'OK', miClose);
    }

    // De timers pas als de pagina er is: de scripts na dit bestand (met SENSOR_IDS) laden nog.
    document.addEventListener('DOMContentLoaded', () => {
      ssBuild();
      setInterval(ssRefresh, 500);   // ook rood worden als er geen antwoorden meer komen
      setInterval(ssStatusPoll, SS_STATUS_POLL_MS);
    });
)rawliteral";

} // end namespace crt
