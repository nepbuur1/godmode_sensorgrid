// by Marius Versteegen, 2025
// Grid/circle rendering functions for the Grid visualization page.

#pragma once

namespace crt
{
	const char GRID_CIRCLE_JS[] = R"rawliteral(
    const COLS = 8;

    function computeRowSizes(n) {
      if (n <= 0) return [];
      const rows = [];
      let remaining = n;
      while (remaining > 0) {
        const s = Math.min(COLS, remaining);
        rows.push(s);
        remaining -= s;
      }
      return rows;
    }

    // --- Mat layout ---
    // Een sensor die zijn gebruikte rijen en kolommen opgeeft (build-parameters rows/cols van
    // sensor_v8, in /api/allmeasurements en in de frames van opnames en snapshots als "rows" en
    // "cols"), wordt getoond zoals de mat zelf: rows rijen (R1 boven) bij cols kolommen, bekeken
    // vanaf de sensorkant met de connector onder, dus C1 rechts. Zoals op mat v14 liggen de oneven
    // kolommen (C1, C3, ..) een halve steek lager dan de even kolommen (KiCad-posities).
    // Zonder rows/cols (oudere sensoren, eerder opgeslagen bestanden) blijft de oude weergave:
    // alle 128 waarden, 8 per rij. De waarden zelf staan in beide gevallen in dezelfde volgorde
    // (128 lang), zodat kalibraties en opnames per index hun betekenis houden; alleen de plaats
    // van de cirkels verschilt.
    const MAT_MAX_ROWS = 8;    // TIA's/ADC's (MATRIX_MAX_ROWS in crt_SensorGridPacket.h)
    const MAT_MAX_COLS = 16;   // kanalen van de mux (MATRIX_MAX_COLS)
    // Index in de waarden van matrij r (0 = R1) en matkolom c (0 = C1): matrixIndex() in
    // crt_SensorGridPacket.h, de volgorde van RealMeasurement::measure in sensor_v8.
    function matIndex(r, c) { return (MAT_MAX_COLS - 1 - c) * MAT_MAX_ROWS + (MAT_MAX_ROWS - 1 - r); }
    // rows/cols uit een frame op de sensor zetten; ongeldig of ontbrekend = 0 (oude weergave).
    // true als het veranderde (dan moet de grid opnieuw worden opgebouwd).
    function setMatSize(s, rows, cols) {
      const ok = Number.isInteger(rows) && Number.isInteger(cols) &&
                 rows >= 1 && rows <= MAT_MAX_ROWS && cols >= 1 && cols <= MAT_MAX_COLS;
      const r = ok ? rows : 0, c = ok ? cols : 0;
      const changed = (s.matRows || 0) !== r || (s.matCols || 0) !== c;
      s.matRows = r; s.matCols = c;
      return changed;
    }
    function matLayoutActive(s, count) {
      return s.matRows > 0 && s.matCols > 0 && count === MAT_MAX_ROWS * MAT_MAX_COLS;
    }
    // De waarden van de getoonde cirkels; in de mat-weergave rij voor rij zoals op het scherm
    // (s.usedIdx), anders alle. Voor min/max, histogram, Sum/Max en de 3D-weergave.
    function visibleValues(s, vals) {
      return s.usedIdx ? s.usedIdx.map(i => vals[i]) : vals;
    }
    // rows/cols van sensor s in een frame (opname, snapshot), alleen als die er zijn.
    function matFrameFields(s) {
      return (s && s.matRows > 0) ? { rows: s.matRows, cols: s.matCols } : {};
    }

    function newCell(sensorId, ci) {
      const cell = document.createElement("div");
      cell.className = "cell";
      cell.textContent = "?";
      cell.addEventListener("click", function(ev) { selectCircle(sensorId, ci, ev); });
      return cell;
    }

    function createMatGrid(s, count, sensorId) {
      const R = s.matRows, C = s.matCols;
      // alle count cellen bestaan (s.cells[i] hoort bij waarde i); alleen de gebruikte staan op het scherm
      for (let i = 0; i < count; i++) s.cells.push(newCell(sensorId, i));
      s.usedIdx = [];
      for (let r = 0; r < R; r++)
        for (let x = 0; x < C; x++) s.usedIdx.push(matIndex(r, C - 1 - x));
      s.gridEl.classList.add("mat-grid");
      for (let x = 0; x < C; x++) {   // x = 0 links = C<cols>
        const c = C - 1 - x;
        const colEl = document.createElement("div");
        colEl.className = "matcol" + (c % 2 === 0 ? " matcol-low" : "");
        colEl.title = "C" + (c + 1);
        for (let r = 0; r < R; r++) {
          const cell = s.cells[matIndex(r, c)];
          cell.title = "R" + (r + 1) + " C" + (c + 1);
          colEl.appendChild(cell);
        }
        s.gridEl.appendChild(colEl);
      }
    }

    function createGrid(s, count, sensorId) {
      s.gridEl.innerHTML = "";
      s.gridEl.classList.remove("mat-grid");
      s.cells = [];
      s.usedIdx = null;
      s.currentCount = count;
      ensureIndivCaps(s, count);
      if (matLayoutActive(s, count)) {
        createMatGrid(s, count, sensorId);
        updateCircleBorders(s);
        return;
      }
      const rowSizes = computeRowSizes(count);
      let cellIdx = 0;
      rowSizes.forEach((size, rowIdx) => {
        const rowEl = document.createElement("div");
        rowEl.className = "row";
        if (rowIdx % 2 === 1) {
          rowEl.style.marginLeft = "12px";
        }
        for (let i = 0; i < size; i++) {
          const cell = newCell(sensorId, cellIdx);
          rowEl.appendChild(cell);
          s.cells.push(cell);
          cellIdx++;
        }
        s.gridEl.appendChild(rowEl);
      });
      updateCircleBorders(s);
    }

    function colorForValue(v, minV, maxV) {
      const lo = normalized ? minV : 0;
      const hi = normalized ? maxV : (maxFixed ? getFixedMax() : MAX_VALUE);
      const r = (hi > lo) ? (hi - lo) : 1;
      const t = Math.max(0, Math.min(1, (v - lo) / r));

      if (!colorized) {
        const gray = Math.round(128 + 127 * t);
        return { bg: `rgb(${gray},${gray},${gray})`, dark: gray < 128 };
      }
      const fl = Math.round(128 * (1 - t));
      let cr, cg, cb;
      if (t < 0.25) {
        const p = t / 0.25;
        cr = 0; cg = 0; cb = Math.round(255 * p);
      } else if (t < 0.5) {
        const p = (t - 0.25) / 0.25;
        cr = 0; cg = Math.round(255 * p); cb = Math.round(255 * (1 - p));
      } else if (t < 0.75) {
        const p = (t - 0.5) / 0.25;
        cr = Math.round(255 * p); cg = 255; cb = 0;
      } else {
        const p = (t - 0.75) / 0.25;
        cr = 255; cg = Math.round(255 * (1 - p)); cb = 0;
      }
      cr = Math.min(255, cr + fl);
      cg = Math.min(255, cg + fl);
      cb = Math.min(255, cb + fl);
      const lum = 0.299 * cr + 0.587 * cg + 0.114 * cb;
      return { bg: `rgb(${cr},${cg},${cb})`, dark: lum < 128 };
    }

    function minMax(values) {
      let mn = values[0], mx = values[0];
      for (const v of values) {
        if (v < mn) mn = v;
        if (v > mx) mx = v;
      }
      return [mn, mx];
    }

    function indivLookup(rawVal, tuples) {
      const pts = [{x:0, y:0}];
      for (const t of tuples) {
        if (t.cap !== 0 || t.grams !== 0) {
          pts.push({x: t.cap, y: t.grams});
        }
      }
      if (pts.length === 1) return 0;
      pts.sort((a, b) => a.x - b.x);
      if (rawVal <= pts[0].x) {
        const p0 = pts[0], p1 = pts[1];
        const slope = (p1.x !== p0.x) ? (p1.y - p0.y) / (p1.x - p0.x) : 0;
        return p0.y + slope * (rawVal - p0.x);
      }
      for (let i = 1; i < pts.length; i++) {
        if (rawVal <= pts[i].x) {
          const p0 = pts[i-1], p1 = pts[i];
          const t = (p1.x !== p0.x) ? (rawVal - p0.x) / (p1.x - p0.x) : 0;
          return p0.y + t * (p1.y - p0.y);
        }
      }
      const pA = pts[pts.length - 2], pB = pts[pts.length - 1];
      const slope = (pB.x !== pA.x) ? (pB.y - pA.y) / (pB.x - pA.x) : 0;
      return pB.y + slope * (rawVal - pB.x);
    }

    // De weergavewaarde van een cirkel volgens de actieve modus (calMode). Gedeeld door de grid
    // (getDisplayValues) en de recording-grafiek (gridrecchart.js), zodat beide altijd dezelfde
    // omrekening tonen. count = aantal waarden in het frame (guard voor de handmatige tabel).
    //   autocal:  auto-PWL (Herkalibreer druksensoren) op de absolute raw. Zijn er offsets gemeten
    //             (Meting Voorbereiden, Remove Offset), dan wordt de raw eerst verschoven, zodat
    //             zijn nulpunt dat van de kalibratie is (calShift). 0 voor een cirkel zonder
    //             auto-kalibratie.
    //   indivcap: de handmatige 3-punts kalibratie op de geoffsette waarde.
    //   sumcap:   schaling naar calGrams via maxSumCaptured.
    //   raw:      volgens "Raw value Display" (rawView): de ruwe waarde zelf, min de offset, of
    //             verschoven naar het nulpunt van de kalibratie (wat Norm AutoCal binnenkrijgt).
    // "Raw value Display" is er voor een Admin en een Onderzoeker; een Gebruiker ziet onder Raw
    // altijd de ruwe waarde zelf. De compensatie in Norm AutoCal geldt voor elke rol; alleen een
    // Admin kan haar uitzetten (acCompOn), om te vergelijken.
    const RAW_VIEWS = ["orig", "minus", "cal"];
    var rawView = "orig";    // radiobuttons "Raw value Display"; niet bewaard
    var acCompOn = true;     // checkbox "AutoCal: offset compenseren" (Admin); niet bewaard
    function rawViewEff() { return (isAdmin || userRole === ROLE_ONDERZOEKER) ? rawView : "orig"; }
    // De weergave hangt van de offsets af: het filter opnieuw (anders loopt de weergave na) en
    // alles opnieuw tekenen.
    function offsetViewChanged() {
      SENSOR_IDS.forEach(id => { sensors[id].filteredValues = null; });
      recolorAll();
      updateRecChart();
    }
    // De keuze werkt alleen onder Sensor Value = Raw; anders zijn de radiobuttons grijs. Dan
    // toont de tooltip van de groep en van elke keuze (data-tip, grid.html) na RAW_VIEW_TIP_MS
    // waarom, in plaats van de gewone uitleg van die keuze; die komt terug zodra de groep werkt.
    const RAW_VIEW_OFF_TIP = "Raw value Display werkt alleen als Sensor Value op Raw staat. " +
      "Nu staat Sensor Value op een Norm-weergave: de cirkels tonen grammen in plaats van de ruwe waarde.";
    const RAW_VIEW_TIP_MS = 300;
    function syncRawView() {
      const off = (calMode !== "raw");
      const radios = document.querySelectorAll('input[name="rawView"]');
      radios.forEach(r => {
        r.checked = (r.value === rawView);
        r.disabled = off;
      });
      if (radios.length === 0) return;
      const group = radios[0].closest("fieldset");
      [group.querySelector("legend")].concat([...group.querySelectorAll("label")]).forEach(el => {
        if (el.dataset.tipOwn === undefined) el.dataset.tipOwn = el.dataset.tip || "";   // de gewone uitleg
        el.dataset.tip = off ? RAW_VIEW_OFF_TIP : el.dataset.tipOwn;
        if (off) el.dataset.tipMs = RAW_VIEW_TIP_MS; else delete el.dataset.tipMs;
      });
    }
    function setRawView(v) {
      rawView = RAW_VIEWS.includes(v) ? v : "orig";
      syncRawView();
      offsetViewChanged();
    }
    function setAcComp(on) {
      acCompOn = !!on;
      document.getElementById("chkAcComp").checked = acCompOn;
      offsetViewChanged();
    }
    // De offsets die nu gelden voor sensor s: bij het afspelen die van de recording (recOffsets,
    // gridrecplay.js) of van de getoonde snapshot (frame.offsets, gridsnapshot.js), anders de
    // laatst gemeten offsets. null = geen.
    function effOffsets(s) {
      if (snapReplaying && snapFrames.length > 0) {
        const f = snapFrames[Math.min(snapIdx, snapFrames.length - 1)];
        if (f && f.offsets) return f.offsets[s.id] || null;
      } else if ((recState === "playing" || recState === "playpaused") && recOffsets) {
        return recOffsets[s.id] || null;
      }
      return s.offsets;
    }
    function offsetOf(s, i) { const o = effOffsets(s); return o ? (o[i] || 0) : 0; }
    // De ruwe waarden min de offset, voor de handmatige kalibratie (Capture Sum).
    function offsettedValues(s) { return s.lastValues.map((v, i) => v - offsetOf(s, i)); }
    // Het nulpunt van de kalibratie van cirkel i: de ruwe waarde van de nul-trede, de eerste knoop
    // van zijn curve. null zonder auto-kalibratie.
    function calOffsetOf(s, i) {
      const pw = s.pwl && s.pwl[i];
      return (pw && pw.length >= 2) ? pw[0].raw : null;
    }
    // Wat bij de ruwe waarde van cirkel i moet worden opgeteld om zijn nulpunt (de gemeten offset)
    // op dat van de kalibratie te leggen. 0 zonder offset of zonder kalibratie.
    function calShift(s, i) {
      const o = effOffsets(s), c = calOffsetOf(s, i);
      return (o && typeof o[i] === "number" && c !== null) ? c - o[i] : 0;
    }
    // Wat de Raw-weergave bij de ruwe waarde optelt.
    function rawViewShift(s, i) {
      const view = rawViewEff();
      return view === "minus" ? -offsetOf(s, i) : (view === "cal" ? calShift(s, i) : 0);
    }
    function displayValueForCircle(s, id, i, rawValue, count) {
      const offsetted = rawValue - offsetOf(s, i);
      if (calMode === "autocal") {
        const pw = s.pwl && s.pwl[i];
        return (pw && pw.length >= 2) ? pwlLookup(rawValue + (acCompOn ? calShift(s, i) : 0), pw) : 0;
      }
      if (calMode === "indivcap" && s.indivCaps && s.indivCaps.length === count) {
        return indivLookup(offsetted, s.indivCaps[i]);
      }
      if (calMode === "sumcap" && s.maxSumCaptured != null) {
        const denom = s.maxSumCaptured - s.avResidualNoiseSum;
        if (denom > 0) {
          const cg = getCalGrams(id);
          return cg * offsetted / denom;
        }
      }
      return rawValue + rawViewShift(s, i);
    }

    function getDisplayValues(s, id) {
      if (s.lastValues.length === 0) return [];
      const count = s.lastValues.length;
      return s.lastValues.map((v, i) => displayValueForCircle(s, id, i, v, count));
    }

    function colorCells(s, id) {
      if (s.lastValues.length === 0) return;
      const displayValues = getDisplayValues(s, id);
      if (displayValues.length === 0) return;
      const [mn, mx] = minMax(visibleValues(s, displayValues));
      if (s.is3D && s.gl) {
        renderSurface(s, displayValues, mn, mx);
        return;
      }
      if (typeof acIsCheckPainting === "function" && acIsCheckPainting(s)) {
        acPaintCheckCells(s);
        return;
      }
      displayValues.forEach((v, i) => {
        if (i < s.cells.length) {
          const c = colorForValue(v, mn, mx);
          s.cells[i].style.background = c.bg;
          s.cells[i].textContent = Math.round(v);
          s.cells[i].style.color = c.dark ? "#ddd" : "#444";
        }
      });
    }

    function recolorAll() {
      if (typeof recInvalidateRange === "function") recInvalidateRange();   // kalibratie/modus gewijzigd
      SENSOR_IDS.forEach(id => colorCells(sensors[id], id));
    }
)rawliteral";

} // end namespace crt
