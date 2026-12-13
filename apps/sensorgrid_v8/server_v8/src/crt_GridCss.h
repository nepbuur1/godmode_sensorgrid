// by Marius Versteegen, 2025
// CSS for the Grid visualization page, served separately to reduce HTML size.

#pragma once

namespace crt
{
	const char GRID_CSS[] = R"rawliteral(
    body {
      margin: 0;
      font-family: system-ui, sans-serif;
      background: #fafafa;
    }
    nav {
      background: #333;
      padding: 0.5rem 1rem;
      display: flex;
      gap: 1.5rem;
    }
    nav a {
      text-decoration: none;
      font-weight: 600;
    }
    .page {
      max-width: 1200px;
      margin: 1.5rem auto;
      padding: 1rem;
      background: #fff;
      border: 1px solid #ddd;
    }
    h1 {
      text-align: center;
      margin-bottom: 0.5rem;
    }
    .controls {
      margin-bottom: 1rem;
      display: flex;
      gap: 1rem;
      flex-wrap: wrap;
      justify-content: center;
      align-items: flex-start;
    }
    .ctrl-group {
      display: flex;
      flex-direction: column;
      gap: 0.25rem;
      margin: 0;
      padding: 0.3rem 0.7rem 0.5rem;
      border: 1px solid #bbb;
      border-radius: 6px;
      font-size: 0.85rem;
      font-weight: 600;
      color: #666;
    }
    .ctrl-group legend {
      padding: 0 0.3rem;
      font-size: 0.8rem;
      color: #333;
      cursor: help;
    }
    .ctrl-group label {
      display: flex;
      align-items: center;
      gap: 0.2rem;
      cursor: pointer;
    }
    .ctrl-group input[type="range"] {
      width: 130px;
      margin: 0.2rem 0 0;
    }
    .ctrl-group input[type="text"] {
      font-size: 0.75rem;
      padding: 0.15rem 0.3rem;
      border: 1px solid #999;
      border-radius: 3px;
      width: 70px;
    }
    .ctrl-group input:disabled {
      background: #eee;
      color: #aaa;
      border-color: #ccc;
    }
    .ctrl-group .fixed-max-field {
      cursor: default;
      font-size: 0.75rem;
      font-weight: 400;
    }
    .ctrl-group .fixed-max-field.disabled {
      color: #aaa;
    }
    body:not(.is-admin) .admin-only {
      display: none !important;
    }
    body.cal-autocal .hide-in-autocal {
      display: none !important;
    }
    /* Gebruiker en Onderzoeker: per keuze op de Home-pagina verborgen delen (applyUserMode,
       gridusermode.js). Wat een Onderzoeker in een modus wel ziet, heeft de klasse oz-<mode> en
       verliest bij hem zijn hide-klassen. */
    body.um-meten .hide-meten,
    body.um-bekijken .hide-bekijken,
    body.um-snapshots .hide-snapshots {
      display: none !important;
    }
    /* In elke modus: geen Download/Upload naar de pc, alleen Opslaan/Laden (SD-kaart) */
    body.um-meten .hide-gebruiker,
    body.um-bekijken .hide-gebruiker,
    body.um-snapshots .hide-gebruiker {
      display: none !important;
    }
    /* Checkboxes "Panels" (pnApply, gridusermode.js): een uitgevinkt paneel is verborgen */
    body.no-cal .ctrl-calfiles,
    body.no-cal .ctrl-meta,
    body.no-rec .rec-play-panel,
    body.no-snap .snapshot-panel,
    body.no-ss .sensor-status-bar,
    body.no-sv .sensor-layout,
    body.no-sv .selected-info-panel,
    body.no-sv .circle-info-panel {
      display: none !important;
    }
    .note-popup {
      position: fixed;
      z-index: 1000;
      max-width: 320px;
      padding: 0.5rem 0.7rem;
      background: #fff8e1;
      color: #333;
      border: 1px solid #e0b040;
      font-size: 0.8rem;
      line-height: 1.35;
      border-radius: 4px;
      box-shadow: 0 2px 8px rgba(0,0,0,0.3);
    }
    .tip-box {
      position: fixed;
      z-index: 1000;
      max-width: 280px;
      padding: 0.4rem 0.6rem;
      background: #333;
      color: #fff;
      font-size: 0.75rem;
      font-weight: 400;
      line-height: 1.3;
      border-radius: 4px;
      box-shadow: 0 2px 6px rgba(0,0,0,0.3);
      pointer-events: none;
      display: none;
    }
    .tip-box.visible {
      display: block;
    }
    .flash-popup {
      position: fixed;
      z-index: 1000;
      padding: 0.3rem 0.6rem;
      background: #2a7a2a;
      color: #fff;
      font-size: 0.75rem;
      font-weight: 600;
      border-radius: 4px;
      box-shadow: 0 2px 6px rgba(0,0,0,0.3);
      pointer-events: none;
    }
    .ctrl-fields {
      display: flex;
      flex-direction: column;
      gap: 0.3rem;
      font-size: 0.75rem;
    }
    .ctrl-fields label {
      display: flex;
      align-items: center;
      gap: 0.3rem;
    }
    .ctrl-fields input {
      font-size: 0.75rem;
      padding: 0.15rem 0.3rem;
      border: 1px solid #999;
      border-radius: 3px;
      width: 70px;
    }
    .ctrl-meta {
      display: flex;
      flex-direction: column;
      gap: 0.4rem;
      margin-left: auto;
    }
    /* Admin: de kalibratiebestanden (gridcalfiles.js), links van de meta-knoppen: per groep 2 knoppen.
       Zes groepen, vier naast elkaar: op de eerste rij de twee loadcell-kalibraties (voor de gridkalibratie en voor de patientmeting, elk pc en SD-kaart), op de tweede de sensorgrid-kalibratie;
       naast de andere controls is daar geen plaats voor, dus ze staan met de meta-knoppen op een
       eigen regel eronder. */
    .ctrl-calfiles {
      display: grid;
      grid-template-columns: repeat(4, auto);
      gap: 0.4rem 0.6rem;
    }
    .ctrl-calfiles .cal-group { display: flex; flex-direction: column; gap: 0.4rem; }
    .ctrl-calfiles .toggle-btn { padding: 0.4rem 0.6rem; font-size: 0.8rem; white-space: nowrap; }
    body.is-admin .ctrl-calfiles + .ctrl-meta { margin-left: 0; }
    .mi-box ul.cal-summary { margin: 0; padding-left: 1.2rem; font-size: 0.85rem; }
    /* Tot de rol bekend is (accPage zet sg-ready) blijft de pagina verborgen: anders is de
       volledige Grid View te zien zolang het antwoord van /api/me op zich laat wachten. */
    body:not(.sg-ready) .page { visibility: hidden; }
    /* rij onder de controls (gridprepare.js): Meting Voorbereiden met "?", rechts Kalibratie Details.
       De inspringing is die van de knoppen in de recording-balk. */
    .prep-row { display: flex; flex-wrap: wrap; align-items: center; gap: 0.5rem; margin: 0 0 0.6rem; padding: 0 calc(0.5rem + 2px); }
    .prep-row .prep-btn { padding: 0.4rem 1rem; border: 2px solid #2a2; border-radius: 4px; background: #fff; color: #666; font-size: 0.85rem; font-weight: 600; cursor: pointer; }
    .prep-row .prep-btn.prep-done { border-color: #999; }
    .prep-row .prep-btn:disabled { opacity: 0.6; cursor: default; }
    .mi-box p.prep-warn { color: #b71c1c; font-weight: 600; }
    .prep-row .prep-help { width: 1.8rem; height: 1.8rem; padding: 0; border: 2px solid #e65100; border-radius: 50%; background: #fff; color: #e65100; font-weight: 700; cursor: pointer; }
    /* knop rechts in die rij: de bij het openen geladen kalibratie (calAutoInfo, gridcalfiles.js) */
    .cal-auto-info { margin-left: auto; }
    .cal-auto-info button { padding: 0.15rem 0.6rem; border: 1px solid #999; border-radius: 3px; background: #fff; color: #555; font-size: 0.75rem; font-weight: 600; cursor: pointer; }
    .toggle-btn {
      padding: 0.4rem 1rem;
      border: 2px solid #999;
      border-radius: 4px;
      background: #fff;
      cursor: pointer;
      font-size: 0.85rem;
      font-weight: 600;
      color: #666;
    }
    .toggle-btn.active {
      background: #333;
      color: #fff;
      border-color: #333;
    }
    .sensor-layout {
      display: grid;
      grid-template-columns: 1fr 1fr 1fr 1fr;
      gap: 0.5rem;
    }
    .sensor-widget {
      border: 1px solid #ddd;
      border-radius: 6px;
      padding: 0.4rem;
      background: #fafafa;
    }
    .sensor-widget h3 {
      text-align: center;
      margin: 0 0 0.3rem;
      font-size: 0.8rem;
    }
    .offset-btn {
      display: block;
      margin: 0 auto 0.3rem;
      font-size: 0.7rem;
      padding: 0.2rem 0.5rem;
    }
    .sensor-widget .no-data {
      text-align: center;
      color: #999;
      padding: 2rem 0;
    }
    .grid-container {
      display: flex;
      flex-direction: column;
      align-items: flex-start;
      gap: 0;
      margin: 0 auto;
      width: fit-content;
    }
    .row {
      display: flex;
      gap: 2px;
      margin-top: -1px;
    }
    .row:first-child {
      margin-top: 0;
    }
    /* Mat-weergave (gridcircle.js): kolommen naast elkaar zoals op de mat; de oneven kolommen
       (C1, C3, ..) een halve steek lager */
    .grid-container.mat-grid {
      flex-direction: row;
      align-items: flex-start;
    }
    .matcol {
      display: flex;
      flex-direction: column;
      gap: 2px;
      margin-left: -1px;
    }
    .matcol:first-child {
      margin-left: 0;
    }
    .matcol.matcol-low {
      margin-top: 12px;
    }
    .cell {
      width: 22px;
      height: 22px;
      border-radius: 50%;
      border: 1px solid #ccc;
      display: flex;
      align-items: center;
      justify-content: center;
      font-size: 0.4rem;
      color: #888;
      transition: background 0.2s ease-out;
    }
    .histogram {
      max-width: 100%;
      margin: 0.3rem auto 0;
      display: flex;
      align-items: flex-end;
      gap: 1px;
      height: 40px;
    }
    .hist-bar {
      flex: 1;
      background: #555;
      border-radius: 1px 1px 0 0;
      transition: height 0.2s ease-out;
      min-height: 1px;
    }
    .hist-axis {
      margin: 2px auto 0;
      display: flex;
      justify-content: space-between;
      font-size: 0.55rem;
      color: #888;
    }
    .stats-table {
      margin: 0.3rem auto 0;
      border-collapse: collapse;
      width: 100%;
      font-size: 0.65rem;
    }
    .stats-table th, .stats-table td {
      border: 1px solid #ccc;
      padding: 0.15rem 0.3rem;
      text-align: center;
    }
    .stats-table th {
      background: #f0f0f0;
      font-weight: 600;
    }
    .surface-canvas {
      display: none;
      width: 100%;
      height: 200px;
      margin: 0 auto;
      border: 1px solid #ccc;
      background: #111;
    }
    .panel-buttons {
      display: flex;
      gap: 0.3rem;
      justify-content: center;
      margin-bottom: 0.3rem;
    }
    .running-plot {
      display: block;
      width: 100%;
      height: 120px;
      margin: 0.3rem auto 0;
      border: 1px solid #ccc;
      background: #111;
    }
    .loadcell-section {
      margin-top: 0.4rem;
      padding: 0.3rem;
      border: 1px solid #bcd;
      border-radius: 4px;
      background: #f0f5fa;
      font-size: 0.7rem;
      display: none;
    }
    .loadcell-section h4 {
      margin: 0 0 0.2rem;
      font-size: 0.75rem;
      text-align: center;
    }
    .lc-weight {
      text-align: center;
      font-size: 1.1rem;
      font-weight: 700;
      margin: 0.2rem 0;
    }
    .lc-row {
      display: flex;
      align-items: center;
      gap: 0.3rem;
      margin: 0.15rem 0;
      justify-content: center;
    }
    .lc-row label {
      font-size: 0.65rem;
    }
    .lc-row input {
      font-size: 0.65rem;
      padding: 0.1rem 0.2rem;
      border: 1px solid #999;
      border-radius: 3px;
      width: 60px;
    }
    .lc-row button {
      font-size: 0.7rem;
      padding: 0.2rem 0.5rem;
      border: 2px solid #999;
      border-radius: 4px;
      background: #fff;
      color: #666;
      font-weight: 600;
      cursor: pointer;
    }
    /* breedte = de Calibrate-regel; Tare in het midden, "?" rechts boven de Calibrate-knop */
    .lc-ctrl {
      display: table;
      margin: 0 auto;
    }
    .lc-tare-row {
      position: relative;
    }
    /* de "?" staat naast Calibrate; het veld ervoor wordt smaller zodat de rij op een regel past */
    .lc-row .lc-help { flex: 0 0 auto; }
    .mi-box ol { margin: 0.2rem 0; padding-left: 1.3rem; line-height: 1.4; }
    .mi-box ol li { margin-bottom: 0.3rem; }
    .mi-box p { margin: 0.2rem 0; line-height: 1.4; }
    .sensor-widget.selected {
      border-color: #2a2;
      border-width: 2px;
    }
    .selected-info-panel {
      display: none;
      border: 2px solid #2a2;
      border-radius: 6px;
      padding: 0.5rem;
      margin-bottom: 1rem;
      background: #f0faf0;
      font-size: 0.75rem;
    }
    .selected-info-panel.visible {
      display: flex;
      gap: 1rem;
      align-items: center;
      justify-content: center;
    }
    .selected-info-panel label {
      display: flex;
      align-items: center;
      gap: 0.3rem;
    }
    .selected-info-panel input {
      font-size: 0.75rem;
      padding: 0.15rem 0.3rem;
      border: 1px solid #999;
      border-radius: 3px;
      width: 70px;
    }
    .cell.cell-selected {
      border: 2px solid #22f;
    }
    .cell.cell-captured {
      border: 2px solid #000;
    }
    .circle-info-panel {
      display: none;
      border: 2px solid #c22;
      border-radius: 6px;
      padding: 0.5rem;
      margin-bottom: 1rem;
      background: #faf0f0;
      font-size: 0.75rem;
    }
    .circle-info-panel.visible {
      display: block;
    }
    .circle-info-row {
      display: flex;
      gap: 0.5rem;
      align-items: center;
      justify-content: center;
      margin: 0.2rem 0;
    }
    .circle-info-row label {
      display: flex;
      align-items: center;
      gap: 0.2rem;
    }
    .circle-info-row input {
      font-size: 0.75rem;
      padding: 0.15rem 0.3rem;
      border: 1px solid #999;
      border-radius: 3px;
      width: 60px;
    }
    #status {
      margin-top: 1rem;
      text-align: center;
      color: #666;
    }
    .rec-play-panel {
      margin-bottom: 1rem;
      padding: 0.5rem;
      border: 2px solid #aaa;
      border-radius: 6px;
      background: #f5f5f5;
      display: flex;
      flex-direction: column;
      gap: 0.4rem;
    }
    /* links uitgelijnd, zodat de Info-knop op de tweede regel onder Record staat */
    .rec-play-row {
      display: flex;
      flex-wrap: wrap;
      gap: 0.5rem;
      row-gap: 0.4rem;
      align-items: center;
      justify-content: flex-start;
    }
    .rec-play-panel button {
      padding: 0.4rem 1rem;
      border: 2px solid #999;
      border-radius: 4px;
      background: #fff;
      cursor: pointer;
      font-size: 0.85rem;
      font-weight: 600;
      color: #666;
    }
    /* grijze Herkalibreer- of Record-knop: de muis gaat naar de span eromheen, die de uitleg toont
       (acRecalibTip, prepSync) */
    #btnRecalib:disabled, #btnRecord:disabled {
      pointer-events: none;
    }
    .rec-play-panel button:disabled {
      opacity: 0.4;
      cursor: default;
    }
    .rec-play-panel button.rec-active {
      background: #d32f2f;
      color: #fff;
      border-color: #b71c1c;
    }
    .rec-play-panel button.pause-active {
      background: #f57c00;
      color: #fff;
      border-color: #e65100;
    }
    .rec-play-panel button.play-active {
      background: #2e7d32;
      color: #fff;
      border-color: #1b5e20;
    }
    .rec-play-panel .rec-vals {
      flex-direction: column;
      gap: 0.1rem;
      padding: 0.2rem 0.5rem;
      border: 1px solid #bbb;
      border-radius: 4px;
      background: #fff;
      font-size: 0.8rem;
      color: #666;
      white-space: nowrap;
    }
    .rec-play-panel .rec-info {
      font-size: 0.75rem;
      color: #666;
      min-width: 120px;
    }
    .ac-panel {
      margin-bottom: 1rem;
      padding: 0.5rem;
      border: 2px solid #80cbc4;
      border-radius: 6px;
      background: #e0f2f1;
      font-size: 0.8rem;
      color: #444;
    }
    .ac-row { display: flex; gap: 0.6rem; align-items: center; flex-wrap: wrap; margin: 0.2rem 0; }
    .ac-dim { color: #777; font-size: 0.75rem; }
    .ac-warn { color: #c00; font-weight: 600; }
    .ac-table { border-collapse: collapse; margin: 0.3rem 0; font-size: 0.75rem; }
    .ac-table th, .ac-table td { border: 1px solid #b2dfdb; padding: 0.15rem 0.4rem; text-align: left; }
    .ac-table tr.ac-ok td { background: #f1f8e9; }
    .ac-table tr.ac-skip td { background: #fff3e0; }
    /* Recording-snapshots: balk onder de grafiek van een afgespeelde recording, met de navigatie
       naar de snapshots die tijdens de opname zijn gemaakt (recSnapUpdateUI, gridrecplay.js) */
    .rec-snap-panel {
      margin-bottom: 1rem;
      padding: 0.4rem 0.5rem;
      border: 2px solid #b39ddb;
      border-radius: 6px;
      background: #f3e5f5;
      display: flex;
      flex-wrap: wrap;
      gap: 0.5rem;
      align-items: center;
    }
    .rec-snap-nav { display: inline-flex; flex-wrap: wrap; gap: 0.5rem; }
    .rec-snap-panel button {
      padding: 0.3rem 0.8rem;
      border: 2px solid #999;
      border-radius: 4px;
      background: #fff;
      cursor: pointer;
      font-size: 0.85rem;
      font-weight: 600;
      color: #666;
    }
    .rec-snap-panel button:disabled { opacity: 0.4; cursor: default; }
    .rec-snap-info { font-size: 0.8rem; font-weight: 600; color: #555; }
    .rec-snap-note { flex: 1; min-width: 12rem; font-size: 0.85rem; color: #222; }
    .snapshot-panel {
      margin-bottom: 1rem;
      padding: 0.5rem;
      border: 2px solid #b39ddb;
      border-radius: 6px;
      background: #f3e5f5;
      display: flex;
      flex-direction: column;
      gap: 0.4rem;
    }
    .snapshot-row {
      display: flex;
      flex-wrap: wrap;
      gap: 0.5rem;
      align-items: center;
      justify-content: center;
    }
    .snapshot-panel button {
      padding: 0.4rem 1rem;
      border: 2px solid #999;
      border-radius: 4px;
      background: #fff;
      cursor: pointer;
      font-size: 0.85rem;
      font-weight: 600;
      color: #666;
    }
    .snapshot-panel button:disabled {
      opacity: 0.4;
      cursor: default;
    }
    .snapshot-panel button.snap-replay-active {
      background: #7b1fa2;
      color: #fff;
      border-color: #4a148c;
    }
    /* notitie per snapshot (snapNoteSync, gridsnapshot.js) */
    /* De span om een knop of veld van het snapshot-paneel: een grijze knop krijgt zelf geen
       muis-events, de span toont waarom hij grijs is (snapLockSync, gridsnapshot.js). */
    .snap-wrap { display: inline-flex; }
    .snap-note-wrap { flex: 1; max-width: 44rem; }
    #snapNote {
      flex: 1;
      padding: 0.3rem 0.5rem;
      border: 1px solid #999;
      border-radius: 4px;
      font-size: 0.85rem;
    }
    #snapNote:disabled { background: #eee; border-color: #ccc; }
    #snapNote[readonly] { background: #f7f2f8; }
    .snapshot-panel .snap-info {
      font-size: 0.75rem;
      color: #666;
    }
    /* statusbalk Sensor 1..4 (gridstatus.js): Admin, Onderzoeker en Gebruiker in Patient meten
       (in Meting bekijken en Snapshots bekijken verborgen via hide-bekijken / hide-snapshots) */
    .sensor-status-bar {
      display: flex;
      margin-bottom: 1rem;
      padding: 0.5rem 0.8rem;
      border: 2px solid #e65100;
      border-radius: 6px;
      background: #ffe0b2;
      align-items: center;
      gap: 2rem;
    }
    .ss-item { display: flex; flex-direction: column; align-items: center; gap: 0.3rem; }
    .ss-label { font-size: 0.85rem; font-weight: 600; color: #444; }
    .ss-marks { display: flex; align-items: center; gap: 0.4rem; }
    .ss-mark { display: inline-block; width: 16px; height: 16px; border: 3px solid; box-sizing: border-box; }
    .ss-circle { border-radius: 50%; }
    .ss-on { border-color: #1b5e20; background: #81c784; }
    .ss-off { border-color: #b71c1c; background: #ef9a9a; }
    .sensor-status-bar button.ss-help {
      margin-left: auto;
      width: 1.8rem;
      height: 1.8rem;
      padding: 0;
      border: 2px solid #e65100;
      border-radius: 50%;
      background: #fff;
      color: #e65100;
      font-weight: 700;
      cursor: pointer;
    }
    /* download-dialogen en Info (gridmeasinfo.js) */
    .mi-overlay {
      position: fixed;
      inset: 0;
      z-index: 1100;
      background: rgba(0,0,0,0.35);
      display: flex;
      align-items: center;
      justify-content: center;
    }
    .mi-box {
      background: #fff;
      border: 2px solid #aaa;
      border-radius: 6px;
      padding: 1rem 1.2rem;
      width: 420px;
      max-width: calc(100vw - 2rem);
      box-sizing: border-box;
      box-shadow: 0 4px 16px rgba(0,0,0,0.35);
      font-size: 0.85rem;
      color: #333;
      display: flex;
      flex-direction: column;
      gap: 0.4rem;
    }
    .mi-box h3 { margin: 0 0 0.4rem; font-size: 1rem; }
    .mi-box label { font-weight: 600; color: #555; margin-top: 0.3rem; }
    .mi-box input[type=text], .mi-box textarea {
      width: 100%;
      box-sizing: border-box;
      font: inherit;
      padding: 0.3rem;
    }
    .mi-box textarea { resize: vertical; }
    .mi-box button {
      padding: 0.4rem 1rem;
      border: 2px solid #999;
      border-radius: 4px;
      background: #fff;
      cursor: pointer;
      font-size: 0.85rem;
      font-weight: 600;
      color: #666;
    }
    .mi-box button:disabled { opacity: 0.4; cursor: default; }
    .mi-buttons { display: flex; gap: 0.5rem; justify-content: flex-end; margin-top: 0.5rem; }
    .mi-choices { display: flex; flex-direction: column; gap: 0.5rem; align-items: flex-start; }
    .mi-choice-row { display: flex; gap: 0.5rem; align-items: center; color: #666; }
    .mi-err { color: #c00; font-weight: 600; font-size: 0.8rem; }
    /* plakveld "Naam plus patientID" en de bestandenlijst van Laden (gridsd.js) */
    .pid-head { display: flex; align-items: center; gap: 0.5rem; }
    .mi-box button.pid-help { padding: 0 0.45rem; margin-top: 0.3rem; font-size: 0.8rem; }
    .pid-out { font-weight: 600; color: #333; }
    .pid-note { color: #666; font-size: 0.8rem; }
    .sd-list { display: flex; flex-direction: column; gap: 0.3rem; max-height: 16rem; overflow-y: auto; }
    .mi-box button.sd-file { text-align: left; font-weight: 400; color: #333; }
    .mi-text {
      white-space: pre-wrap;
      background: #f5f5f5;
      border: 1px solid #ddd;
      border-radius: 4px;
      padding: 0.4rem;
      max-height: 16rem;
      overflow-y: auto;
    }
)rawliteral";

} // end namespace crt
