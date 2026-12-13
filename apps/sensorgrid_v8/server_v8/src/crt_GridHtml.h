// by Marius Versteegen, 2025
// Grid visualization page: shows sensors 1-4 measurements as circles
// arranged in diamond patterns, with histograms and statistics tables.

#pragma once

#include "crt_PageGuard.h"

namespace crt
{
	const char GRID_HTML[] = R"rawliteral(<!doctype html>
<html lang="nl">
<head>
  <meta charset="utf-8" />
  <title>ESP32-S3 Grid View</title>
  <meta name="viewport" content="width=device-width, initial-scale=1" />
)rawliteral" CRT_PAGE_GUARD R"rawliteral(
  <link rel="stylesheet" href="/grid.css">
  <script src="/grid3d.js"></script>
  <script src="/gridrecplay.js"></script>
  <script src="/gridrecchart.js"></script>
  <script src="/gridsnapshot.js"></script>
  <script src="/gridmeasinfo.js"></script>
  <script src="/gridsd.js"></script>
  <script src="/gridstatus.js"></script>
  <script src="/gridcalfiles.js"></script>
  <script src="/gridusermode.js"></script>
  <script src="/gridprepare.js"></script>
  <script src="/gridhistogram.js"></script>
  <script src="/gridplot.js"></script>
  <script src="/gridcircle.js"></script>
  <script src="/gridloadcell.js"></script>
  <script src="/gridautocalib.js"></script>
  <script src="/gridautocalibui.js"></script>
  <script src="/account.js"></script>
</head>
<body data-page="grid">
  <nav>
    <span id="navLinks"><a href="/" style="color:#ccc;">Home</a></span>
    <span id="userMenu"></span>
  </nav>
  <div class="page">
    <h1 id="pageTitle">Grid View</h1>
    <div class="controls">
      <fieldset class="ctrl-group hide-gebruiker oz-meten oz-bekijken oz-snapshots">
        <legend data-tip="Hoe Sensor Value = Raw de ruwe waarde toont. De offset van een cirkel is zijn waarde zonder belasting, gemeten met Meting Voorbereiden of Remove Offset.">Raw value Display</legend>
        <label data-tip="De ruwe sensorwaarde zelf."><input type="radio" name="rawView" value="orig" onchange="setRawView(this.value)" checked/> Origineel</label>
        <label data-tip="De ruwe waarde min de offset: zonder belasting is dat 0."><input type="radio" name="rawView" value="minus" onchange="setRawView(this.value)"/> Met offset afgetrokken</label>
        <label data-tip="De ruwe waarde, verschoven zodat de offset gelijk is aan die tijdens de kalibratie. Dat is de waarde waarmee Norm AutoCal rekent. Een cirkel zonder kalibratie of zonder offset toont de ruwe waarde zelf."><input type="radio" name="rawView" value="cal" onchange="setRawView(this.value)"/> Met offset aangepast naar kalibratie-offset</label>
      </fieldset>
      <fieldset class="ctrl-group hide-meten hide-bekijken hide-snapshots oz-meten oz-bekijken oz-snapshots">
        <legend data-tip="Welke waarde de cirkels tonen: ruwe sensorwaarde of omgerekend naar grammen.">Sensor Value</legend>
        <label data-tip="Ruwe sensorwaarde (0..65535), getoond volgens Raw value Display."><input type="radio" name="calMode" value="raw" onchange="setCalMode(this.value)" checked/> Raw</label>
        <label class="admin-only" data-tip="Grammen via de som-kalibratie per sensor (Capture Sum): één schaalfactor voor alle cirkels."><input type="radio" name="calMode" value="sumcap" onchange="setCalMode(this.value)"/> Norm SumCap</label>
        <label class="admin-only" data-tip="Grammen via de handmatige kalibratie per cirkel (tot 3 capture-punten, stuksgewijs lineair)."><input type="radio" name="calMode" value="indivcap" onchange="setCalMode(this.value)"/> Norm IndivCap</label>
        <label id="lblAutoCal" data-tip="Grammen via de automatische kalibratie (Herkalibreer druksensoren). Zijn er offsets gemeten (Meting Voorbereiden), dan wordt gecompenseerd voor een nulpunt dat sinds de kalibratie verschoven is. Cirkels zonder kalibratie tonen 0."><input type="radio" name="calMode" value="autocal" onchange="setCalMode(this.value)"/> Norm AutoCal</label>
        <label class="admin-only" data-tip="Aan (standaard): Norm AutoCal compenseert met de gemeten offsets voor een verschoven nulpunt. Uit: Norm AutoCal rekent met de ruwe waarde zelf, om te vergelijken."><input type="checkbox" id="chkAcComp" checked onchange="setAcComp(this.checked)"/> AutoCal: offset compenseren</label>
      </fieldset>
      <fieldset class="ctrl-group hide-meten hide-bekijken hide-snapshots oz-meten oz-bekijken oz-snapshots">
        <legend data-tip="Welk waardebereik op de volle grijs- of kleurschaal wordt afgebeeld.">Kleurnormalisatie</legend>
        <label data-tip="Per sensor van de laagste tot de hoogste waarde in het huidige frame. Laat altijd contrast zien, maar geen absolute niveaus."><input type="radio" name="colorNorm" value="norm" onchange="setColorNorm(this.value)"/> Normalised</label>
        <label data-tip="Van 0 tot een vaste maximumwaarde (slider/veld hieronder). Bij Raw in ruwe eenheden (1..65535), anders in grammen (1..3500)."><input type="radio" name="colorNorm" value="fixed" onchange="setColorNorm(this.value)" checked/> MaxFixed</label>
        <input type="range" id="sldFixedMax" min="1" max="65535" step="1" value="65535" oninput="fixedMaxSliderInput(this.value)"/>
        <label class="fixed-max-field"><input type="text" id="fldFixedMax" value="65535" size="8" onchange="fixedMaxFieldChange(this.value)"/> <span id="fixedMaxUnit">raw</span></label>
      </fieldset>
      <fieldset class="ctrl-group hide-meten oz-meten">
        <legend data-tip="Hoe een waarde in de cirkels en het 3D-oppervlak wordt getoond.">Display</legend>
        <label data-tip="Grijstinten: van middengrijs (laag) naar wit (hoog)."><input type="radio" name="colorized" value="0" onchange="setColorized(false)" checked/> Grays</label>
        <label data-tip="Kleurverloop: grijs, blauw, groen, geel naar rood (hoog)."><input type="radio" name="colorized" value="1" onchange="setColorized(true)"/> Colors</label>
      </fieldset>
      <fieldset class="ctrl-group hide-snapshots hide-bekijken">
        <legend data-tip="Welke delen van de pagina zichtbaar zijn.">Panels</legend>
        <label class="admin-only"><input type="checkbox" id="pnCal" checked onchange="pnChange()"/> Kalibratie / Meta</label>
        <label class="admin-only"><input type="checkbox" id="pnRec" checked onchange="pnChange()"/> Recording</label>
        <label><input type="checkbox" id="pnSnap" checked onchange="pnChange()"/> Snapshots</label>
        <label class="hide-bekijken"><input type="checkbox" id="pnSs" checked onchange="pnChange()"/> Stoplichten</label>
        <label class="hide-bekijken hide-gebruiker oz-meten"><input type="checkbox" id="pnSv" checked onchange="pnChange()"/> Sensor View</label>
      </fieldset>
      <div class="ctrl-fields admin-only">
        <label>Stats Filter <input type="text" id="fldStatsFilter" value="0.9" size="8" onchange="setCookie('gvStatsFilter',this.value,365)"/></label>
        <label>Value Filter <input type="text" id="fldValueFilter" value="0.5" size="8" onchange="setCookie('gvValueFilter',this.value,365);updateRecChart()"/></label>
      </div>
      <div class="ctrl-calfiles admin-only" id="calFiles"></div>
      <div class="ctrl-meta admin-only">
        <button class="toggle-btn" id="btnUploadMeta" onclick="document.getElementById('metaFileInput').click()">Upload Meta</button>
        <button class="toggle-btn" id="btnDownloadMeta" onclick="metaDownload()">Download Meta</button>
        <input type="file" id="metaFileInput" accept=".json" style="display:none" onchange="metaUpload(event)"/>
      </div>
    </div>
    <div class="rec-play-panel hide-snapshots">
      <div class="rec-play-row">
        <button id="btnRecord" class="hide-bekijken" onclick="recRecord()">Record</button>
        <button id="btnPause" class="hide-bekijken" onclick="recPause()" disabled>Pause</button>
        <button id="btnStop" class="hide-bekijken" onclick="recStop()" disabled>Stop</button>
        <button id="btnPlay" class="hide-meten oz-kalibreren" onclick="recPlay()" disabled style="margin-left:1rem;">Play</button>
        <button id="btnPlayPause" class="hide-meten oz-kalibreren" onclick="recPlayPause()" disabled>Pause</button>
        <button id="btnDownload" class="hide-bekijken hide-gebruiker" onclick="recDownload()" disabled style="margin-left:1rem;">Download</button>
        <button id="btnRecUpload" class="hide-meten hide-gebruiker" onclick="miUploadClick(MI_REC)">Upload</button>
        <button id="btnRecSave" class="hide-bekijken" onclick="miSaveClick(MI_REC)" disabled title="Opslaan op de SD-kaart">Opslaan</button>
        <button id="btnRecLoad" class="hide-meten" onclick="miLoadClick(MI_REC)" title="Laden van de SD-kaart">Laden</button>
        <input type="file" id="recFileInput" accept=".json" style="display:none" onchange="recUpload(event)"/>
        <span class="hide-meten hide-bekijken oz-kalibreren" style="margin-left:1rem;" data-tip-ms="300" onmouseover="acRecalibTip(this)"><button id="btnRecalib" onclick="acRunRecalibrate()" disabled>Herkalibreer druksensoren</button></span>
        <span class="rec-info" id="recInfo">Ready</span>
        <span id="recCircleVal" class="rec-vals" style="display:none;"><span id="recSensorVal"></span><span id="recLcVal"></span></span>
        <span id="recZoomRow" style="display:none;margin-left:auto;align-items:center;gap:0.3rem;">
          <span id="recSingleYRow" style="display:inline-flex;align-items:center;gap:0.3rem;">
            <label class="hide-bekijken" style="font-size:0.75rem;color:#666;" title="Beide curves op dezelfde y-as (bereik = grootste van loadcell en alle cirkels van de module)"><input type="checkbox" id="chkSingleY" onchange="recSingleYChange(this.checked)"/> single y-axis</label>
            <span id="recClipRow" style="display:none;align-items:center;gap:0.3rem;" title="y-clip: de getoonde y-range wordt tot deze grenzen beperkt; waarden erbuiten worden op de rand getekend">
              <label style="font-size:0.75rem;color:#666;">y-clip</label>
              <input type="text" id="fldClipLo" value="0" size="5" onchange="recClipChange()" title="lower bound"/>
              <label style="font-size:0.75rem;color:#666;">..</label>
              <input type="text" id="fldClipHi" value="3000" size="5" onchange="recClipChange()" title="upper bound"/>
            </span>
          </span>
          <label style="font-size:0.75rem;color:#666;margin-left:0.6rem;">Zoom</label>
          <input type="range" id="recZoomSlider" min="0" max="100" value="0" style="width:80px;" oninput="recZoomChange(this.value)"/>
          <span id="recZoomVal" style="font-size:0.75rem;color:#666;min-width:2.5rem;">10x</span>
        </span>
      </div>
      <div class="rec-play-row" id="recRow2" style="display:none;">
        <button id="btnRecInfo" onclick="miShowInfo(MI_REC)" title="Patient-id en aantekening van deze recording">Info</button>
      </div>
    </div>
    <div id="recSliderRow" style="display:none;padding:0 0.5rem;">
      <input type="range" id="recSlider" min="0" max="0" value="0" style="width:100%;" oninput="recSliderChange(this.value)"/>
    </div>
    <canvas id="recChart" width="800" height="250" style="display:none;width:100%;background:#1a1a1a;border-radius:6px;margin:0.3rem 0;"></canvas>
    <div class="rec-snap-panel" id="recSnapRow" style="display:none;">
      <span class="rec-snap-info" id="recSnapCount"></span>
      <span class="rec-snap-nav" id="recSnapNav">
        <button id="btnRsBack" onclick="recSnapGoto('back')" title="Naar de vorige snapshot van deze recording">Step Back</button>
        <button id="btnRsFwd" onclick="recSnapGoto('forward')" title="Naar de volgende snapshot van deze recording">Step Forward</button>
        <button id="btnRsFirst" onclick="recSnapGoto('first')" title="Naar de eerste snapshot van deze recording">Goto First</button>
        <button id="btnRsLast" onclick="recSnapGoto('last')" title="Naar de laatste snapshot van deze recording">Goto Last</button>
      </span>
      <span class="rec-snap-info" id="recSnapPos"></span>
      <span class="rec-snap-note" id="recSnapNote"></span>
    </div>
    <div class="ac-panel" id="acResultPanel" style="display:none;"></div>
    <div class="snapshot-panel hide-bekijken">
      <div class="snapshot-row">
        <span class="snap-wrap hide-snapshots" data-tip-ms="300"><button id="btnSnapshot" onclick="snapTake()">Snapshot</button></span>
        <span class="snap-wrap hide-snapshots" data-tip-ms="300"><button id="btnSnapClear" onclick="snapClear()" disabled>Clear Snapshots</button></span>
        <button id="btnSnapDownload" class="hide-snapshots hide-gebruiker" onclick="snapDownload()" disabled>Download</button>
        <button id="btnSnapUpload" class="hide-meten hide-bekijken hide-gebruiker" onclick="miUploadClick(MI_SNAP)">Upload</button>
        <button id="btnSnapSave" class="hide-meten hide-bekijken hide-snapshots" onclick="miSaveClick(MI_SNAP)" disabled title="Opslaan op de SD-kaart">Opslaan</button>
        <button id="btnSnapLoad" class="hide-meten hide-bekijken" onclick="miLoadClick(MI_SNAP)" title="Laden van de SD-kaart">Laden</button>
        <input type="file" id="snapFileInput" accept=".json" style="display:none" onchange="snapUpload(event)"/>
        <span class="snap-info" id="snapInfo">Snapshots: 0</span>
        <button id="btnSnapInfo" onclick="miShowInfo(MI_SNAP)" style="display:none;" title="Patient-id en aantekening van deze snapshots">Snapshots Info</button>
      </div>
      <div class="snapshot-row hide-meten hide-bekijken hide-snapshots" id="snapReplayRow">
        <button id="btnSnapReplay" onclick="snapReplayStart()" disabled>Snapshot Replay</button>
      </div>
      <div class="snapshot-row" id="snapControlRow" style="display:none;">
        <button onclick="snapStepBack()">Step Back</button>
        <button onclick="snapStepForward()">Step Forward</button>
        <button onclick="snapGotoFirst()">Goto First</button>
        <button onclick="snapGotoLast()">Goto Last</button>
        <button class="hide-snapshots" onclick="snapReplayStop()">Stop Snapshot Replay</button>
        <span class="snap-info" id="snapIdxInfo">Index: 0</span>
      </div>
      <div class="snapshot-row" id="snapSliderRow" style="display:none;">
        <input type="range" id="snapSlider" min="0" max="0" value="0" style="flex:1;" oninput="snapSliderChange(this.value)"/>
      </div>
      <div class="snapshot-row">
        <label for="snapNote" id="snapNoteLbl" class="snap-info">Notitie bij laatste snapshot:</label>
        <span class="snap-wrap snap-note-wrap" data-tip-ms="300"><input type="text" id="snapNote" maxlength="200" disabled placeholder="Maak eerst een snapshot" oninput="snapNoteInput(this.value)"/></span>
      </div>
    </div>
    <div class="sensor-status-bar hide-bekijken hide-snapshots" id="sensorStatusBar"></div>
    <div class="sensor-layout hide-meten oz-meten">
      <div class="sensor-widget" id="sw1" onclick="onSensorPanelClick(1, event)">
        <h3>Sensor 1</h3>
        <div class="panel-buttons">
          <button class="toggle-btn offset-btn" id="btn3d1" onclick="toggle3D(1)">3D Surface</button>
        </div>
        <div class="grid-container" id="grid1"></div>
        <canvas class="surface-canvas" id="surface1" width="250" height="200"></canvas>
        <div class="histogram" id="hist1"></div>
        <div class="hist-axis"><span>0</span><span>32768</span><span>65535</span></div>
        <table class="stats-table"><tr><th>sum</th><th>max</th></tr><tr><td id="sum1">-</td><td id="max1">-</td></tr></table>
        <canvas class="running-plot" id="plot1" width="250" height="120"></canvas>
        <div class="loadcell-section" id="lc1">
          <h4>Loadcell</h4>
          <div class="lc-weight" id="lcWeight1">- g</div>
          <div class="lc-ctrl hide-bekijken hide-snapshots">
            <div class="lc-row lc-tare-row">
              <button id="btnLcTare1" onclick="lcTare(1)">Tare</button>
            </div>
            <div class="lc-row">
              <label>Known weight (g):</label>
              <input type="text" id="lcKnown1" value="500"/>
              <button id="btnLcCal1" onclick="lcCalibrate(1)">Calibrate</button>
              <button class="lc-help" onclick="lcHelp()" title="Hoe kalibreer ik de loadcell?">?</button>
            </div>
          </div>
        </div>
      </div>
      <div class="sensor-widget" id="sw2" onclick="onSensorPanelClick(2, event)">
        <h3>Sensor 2</h3>
        <div class="panel-buttons">
          <button class="toggle-btn offset-btn" id="btn3d2" onclick="toggle3D(2)">3D Surface</button>
        </div>
        <div class="grid-container" id="grid2"></div>
        <canvas class="surface-canvas" id="surface2" width="250" height="200"></canvas>
        <div class="histogram" id="hist2"></div>
        <div class="hist-axis"><span>0</span><span>32768</span><span>65535</span></div>
        <table class="stats-table"><tr><th>sum</th><th>max</th></tr><tr><td id="sum2">-</td><td id="max2">-</td></tr></table>
        <canvas class="running-plot" id="plot2" width="250" height="120"></canvas>
        <div class="loadcell-section" id="lc2">
          <h4>Loadcell</h4>
          <div class="lc-weight" id="lcWeight2">- g</div>
          <div class="lc-ctrl hide-bekijken hide-snapshots">
            <div class="lc-row lc-tare-row">
              <button id="btnLcTare2" onclick="lcTare(2)">Tare</button>
            </div>
            <div class="lc-row">
              <label>Known weight (g):</label>
              <input type="text" id="lcKnown2" value="500"/>
              <button id="btnLcCal2" onclick="lcCalibrate(2)">Calibrate</button>
              <button class="lc-help" onclick="lcHelp()" title="Hoe kalibreer ik de loadcell?">?</button>
            </div>
          </div>
        </div>
      </div>
      <div class="sensor-widget" id="sw3" onclick="onSensorPanelClick(3, event)">
        <h3>Sensor 3</h3>
        <div class="panel-buttons">
          <button class="toggle-btn offset-btn" id="btn3d3" onclick="toggle3D(3)">3D Surface</button>
        </div>
        <div class="grid-container" id="grid3"></div>
        <canvas class="surface-canvas" id="surface3" width="250" height="200"></canvas>
        <div class="histogram" id="hist3"></div>
        <div class="hist-axis"><span>0</span><span>32768</span><span>65535</span></div>
        <table class="stats-table"><tr><th>sum</th><th>max</th></tr><tr><td id="sum3">-</td><td id="max3">-</td></tr></table>
        <canvas class="running-plot" id="plot3" width="250" height="120"></canvas>
        <div class="loadcell-section" id="lc3">
          <h4>Loadcell</h4>
          <div class="lc-weight" id="lcWeight3">- g</div>
          <div class="lc-ctrl hide-bekijken hide-snapshots">
            <div class="lc-row lc-tare-row">
              <button id="btnLcTare3" onclick="lcTare(3)">Tare</button>
            </div>
            <div class="lc-row">
              <label>Known weight (g):</label>
              <input type="text" id="lcKnown3" value="500"/>
              <button id="btnLcCal3" onclick="lcCalibrate(3)">Calibrate</button>
              <button class="lc-help" onclick="lcHelp()" title="Hoe kalibreer ik de loadcell?">?</button>
            </div>
          </div>
        </div>
      </div>
      <div class="sensor-widget" id="sw4" onclick="onSensorPanelClick(4, event)">
        <h3>Sensor 4</h3>
        <div class="panel-buttons">
          <button class="toggle-btn offset-btn" id="btn3d4" onclick="toggle3D(4)">3D Surface</button>
        </div>
        <div class="grid-container" id="grid4"></div>
        <canvas class="surface-canvas" id="surface4" width="250" height="200"></canvas>
        <div class="histogram" id="hist4"></div>
        <div class="hist-axis"><span>0</span><span>32768</span><span>65535</span></div>
        <table class="stats-table"><tr><th>sum</th><th>max</th></tr><tr><td id="sum4">-</td><td id="max4">-</td></tr></table>
        <canvas class="running-plot" id="plot4" width="250" height="120"></canvas>
        <div class="loadcell-section" id="lc4">
          <h4>Loadcell</h4>
          <div class="lc-weight" id="lcWeight4">- g</div>
          <div class="lc-ctrl hide-bekijken hide-snapshots">
            <div class="lc-row lc-tare-row">
              <button id="btnLcTare4" onclick="lcTare(4)">Tare</button>
            </div>
            <div class="lc-row">
              <label>Known weight (g):</label>
              <input type="text" id="lcKnown4" value="500"/>
              <button id="btnLcCal4" onclick="lcCalibrate(4)">Calibrate</button>
              <button class="lc-help" onclick="lcHelp()" title="Hoe kalibreer ik de loadcell?">?</button>
            </div>
          </div>
        </div>
      </div>
    </div>
    <div class="selected-info-panel hide-meten oz-meten" id="selectedInfoPanel" onclick="onInfoPanelClick(event)">
      <button class="toggle-btn admin-only hide-in-autocal" onclick="doRemoveOffset()">Remove Offset</button>
      <button class="toggle-btn admin-only" onclick="doCapture()">Capture Sum</button>
      <label class="admin-only">maxSumCaptured <input type="text" id="fldSumCap" readonly value="-" size="8"/></label>
      <label class="admin-only">avResidualNoiseSum <input type="text" id="fldResNoise" readonly value="-" size="8"/></label>
      <label class="admin-only">Calibrate Sum Grams <input type="text" id="fldCalGrams" value="1000" size="8" onchange="onCalGramsChange()"/></label>
      <button class="toggle-btn admin-only" onclick="resetIndivCaps()">Reset Indiv Caps</button>
      <button class="toggle-btn" id="btnCalibCheck" onmousedown="acCheckStart(event)" onmouseup="acCheckStop()" onmouseleave="acCheckStop()" ontouchstart="acCheckStart(event)" ontouchend="acCheckStop()" title="Ingedrukt houden: per cirkel de kalibratie-versie. zwart = nooit, groen = actueel, oranje = 1 ronde gemist, rood = 2 of meer">kalibratie_check</button>
      <label class="hide-bekijken hide-snapshots" style="font-size:0.8rem;display:flex;align-items:center;gap:0.3rem;margin-left:0.5rem;"><input type="checkbox" id="chkEnableSensor" checked onchange="toggleEnableSensor()"/> Enable Sensor</label>
      <span id="captureError" class="admin-only" style="color:#c00;font-weight:600;font-size:0.8rem;display:none;"></span>
    </div>
    <div class="circle-info-panel hide-meten hide-bekijken hide-snapshots" id="circleInfoPanel" onclick="onCircleInfoPanelClick(event)">
      <div class="circle-info-row admin-only">
        <button class="toggle-btn" onclick="captureIndiv(0)">Capture Indiv 1</button>
        <label>cap <input type="text" id="ciCap0" readonly value="-" size="6"/></label>
        <label>grams <input type="text" id="ciGrams0" readonly value="-" size="6"/></label>
        <label>Calibrate Grams Indiv <input type="text" id="ciCalGrams0" value="0" size="6"/></label>
      </div>
      <div class="circle-info-row admin-only">
        <button class="toggle-btn" onclick="captureIndiv(1)">Capture Indiv 2</button>
        <label>cap <input type="text" id="ciCap1" readonly value="-" size="6"/></label>
        <label>grams <input type="text" id="ciGrams1" readonly value="-" size="6"/></label>
        <label>Calibrate Grams Indiv <input type="text" id="ciCalGrams1" value="0" size="6"/></label>
      </div>
      <div class="circle-info-row admin-only">
        <button class="toggle-btn" onclick="captureIndiv(2)">Capture Indiv 3</button>
        <label>cap <input type="text" id="ciCap2" readonly value="-" size="6"/></label>
        <label>grams <input type="text" id="ciGrams2" readonly value="-" size="6"/></label>
        <label>Calibrate Grams Indiv <input type="text" id="ciCalGrams2" value="0" size="6"/></label>
      </div>
      <span id="captureIndivError" class="admin-only" style="color:#c00;font-weight:600;font-size:0.8rem;display:none;"></span>
      <div class="circle-info-row"><span id="ciAuto" style="font-size:0.75rem;color:#555;"></span></div>
    </div>
    <div id="status" class="hide-bekijken hide-snapshots">...</div>
  </div>
  <div id="tipBox" class="tip-box"></div>

  <script>
    const MAX_VALUE = 65535;
    const POLL_MS = 100;
    const NUM_BINS = 50;
    const SENSOR_IDS = [1, 2, 3, 4];

    let normalized = false;
    let maxFixed = true;
    let colorized = false;
    // Weergave van de cirkelwaarden: 'raw' | 'sumcap' | 'indivcap' | 'autocal' (zie displayValueForCircle).
    const CAL_MODES = ["raw", "sumcap", "indivcap", "autocal"];
    let calMode = "raw";
    let selectedSensorId = null;
    let selectedCircleIdx = null;
    // Ruismeting na het meten van de offsets (1 s, na offStore in gridprepare.js), per sensor-id
    // {start, samples}; meerdere sensoren tegelijk kan (Meting Voorbereiden).
    const residual = {};

    // Per-sensor state
    const sensors = {};
    SENSOR_IDS.forEach(id => {
      sensors[id] = {
        id: id,
        gridEl: document.getElementById("grid" + id),
        histEl: document.getElementById("hist" + id),
        sumEl: document.getElementById("sum" + id),
        maxEl: document.getElementById("max" + id),
        cells: [],
        histBars: [],
        currentCount: 0,
        lastValues: [],
        offsets: null,
        filteredSum: null,
        filteredMax: null,
        plotCanvas: document.getElementById("plot" + id),
        plotHistory: [],
        is3D: false,
        surfaceCanvas: document.getElementById("surface" + id),
        gl: null, glProg: null, glAPos: -1, glANor: -1, glACol: -1, glUMVP: null,
        glVtxBuf: null, glIdxBuf: null, glIdxCount: 0,
        meshRows: 0, meshCols: 0,
        // Mat-weergave (gridcircle.js): rows/cols van de sensor, 0 = oude weergave
        matRows: 0, matCols: 0, usedIdx: null,
        // Loadcell state
        lcEl: document.getElementById("lc" + id),
        lcWeightEl: document.getElementById("lcWeight" + id),
        lcKnownEl: document.getElementById("lcKnown" + id),
        lcTareOffset: 0,
        lcScale: 1,
        lcCalAt: null,   // ISO-tijd van de laatste Calibrate (null = onbekend; lcIsCalibrated, gridloadcell.js)
        lcVisible: false,
        lcLastRaw: 0,
        lcRawHist: [],
        filteredWeight: null,
        filteredValues: null,
        maxSumCaptured: null,
        avResidualNoiseSum: 0,
        calGrams: 1000,
        // Per-circle indiv captures: array of [{cap,grams},{cap,grams},{cap,grams}] per circle
        indivCaps: [],
        // Auto-kalibratie (Herkalibreer druksensoren, meta v2): per cirkel de PWL-knopen
        // [{raw,gram} x 6] of [], de versie-byte 0..255 en het logje van de laatste run.
        pwl: [],
        calVer: [],
        calLog: [],
        calAt: null,     // ISO-tijd van de laatste herkalibratie die deze module bijwerkte
        enabled: true,
        emaRawValues: null
      };
    });
    const statusEl = document.getElementById("status");
    // Auto-kalibratie, globaal (meta v2): datum van de laatste run en de globale versie-byte.
    let calibDate = null;
    let calibVersion = 0;
    const AC_EMPTY_LOG = {status: "skipped", reason: "", nTreads: 0};
    function saveCalibGlobals() {
      try {
        localStorage.setItem("gvCalibDate", calibDate === null ? "" : calibDate);
        localStorage.setItem("gvCalibVersion", String(calibVersion));
      } catch (e) {}
    }
    function saveCalibSensor(id) {
      const s = sensors[id];
      try {
        localStorage.setItem("gvPwl" + id, JSON.stringify(s.pwl));
        localStorage.setItem("gvCalVer" + id, JSON.stringify(s.calVer));
        localStorage.setItem("gvCalLog" + id, JSON.stringify(s.calLog));
        localStorage.setItem("gvCalAt" + id, s.calAt || "");
      } catch (e) {}
    }

    // Rol van de ingelogde gebruiker (via account.js -> window.accPage). Tot die bekend is blijft
    // de pagina verborgen (body.sg-ready, grid.css): anders is de volledige Grid View te zien
    // zolang het antwoord van /api/me op zich laat wachten.
    const ROLE_ADMIN = 2;
    const STATS_FILTER_DEFAULT = 0.9;
    const VALUE_FILTER_DEFAULT = 0.5;
    let isAdmin = false;
    // Gebruikersmodus van een Gebruiker of Onderzoeker ('meten' | 'bekijken' | 'snapshots'); Admin: null.
    // pageReady: de rol is bekend (accPage); pas dan worden live metingen opgehaald, zodat in
    // Meting bekijken en Snapshots bekijken nooit live data op de sensoren verschijnt.
    let userMode = null;
    let pageReady = false;
    let userRole = null;   // rol van de ingelogde gebruiker (0..2), null tot accPage
    window.accPage = function(me) {
      if (!me || me.mustChange) { location.href = "/login"; return; }
      isAdmin = me.role === ROLE_ADMIN;
      document.body.classList.toggle("is-admin", isAdmin);
      if (!isAdmin) {
        // niet in de cookies: die horen bij wat een Admin in deze browser heeft ingesteld
        document.getElementById("fldStatsFilter").value = STATS_FILTER_DEFAULT;
        document.getElementById("fldValueFilter").value = VALUE_FILTER_DEFAULT;
        if (!calModeAllowed(calMode)) {
          calMode = "raw";
          clearCaptureErrors();
          syncCalModeRadios();
          syncDisplayControls();
          recolorAll();
        }
      }
      userRole = me.role;
      if (me.role < ROLE_ADMIN) applyUserMode();
      pnInit();
      prepInit();   // rij met Meting Voorbereiden (gridprepare.js)
      calAutoLoad(() => { pageReady = true; });   // Patient Meten, Kalibreren: eerst de kalibratie van de SD-kaart
      if (selectedSensorId !== null && selectedCircleIdx !== null) acUpdateCircleInfo(selectedSensorId, selectedCircleIdx);
      updateRecChart();
      document.body.classList.add("sg-ready");
    };
    // applyUserMode, enforceUserMode en unsavedText staan in gridusermode.js.
    // Een link in de navigatiebalk (ook het gebruikersmenu) met niet-opgeslagen data: eerst vragen
    // (leaveAsk, gridusermode.js). Na Ja wordt dezelfde link opnieuw geklikt. Verversen of sluiten
    // geeft de vraag van de browser.
    let leaveConfirmed = false;
    document.querySelector("nav").addEventListener("click", ev => {
      const a = ev.target.closest("a");
      // een link naar een nieuw tabblad (Quickstart Guide, User Manual) verlaat de pagina niet
      if (!a || leaveConfirmed || a.classList.contains("nav-active") || a.target === "_blank") return;
      if (!leaveAsk(() => { leaveConfirmed = true; a.click(); })) return;
      ev.preventDefault();
      ev.stopPropagation();
    }, true);
    window.addEventListener("beforeunload", ev => {
      if (leaveConfirmed || leaveLines().length === 0) return;
      ev.preventDefault();
      ev.returnValue = "";
    });

    // Kleurnormalisatie: precies een van normalized/maxFixed staat aan (radiobuttons Normalised /
    // MaxFixed). Bij MaxFixed is het bereik 0..getFixedMax(); die maximumwaarde bestaat twee keer:
    // in ruwe eenheden (Sensor Value = Raw) en in grammen (alle andere Sensor Value-modi).
    const FIXED_MAX_RAW_LIMIT = MAX_VALUE;
    const FIXED_MAX_GRAMS_LIMIT = 3500;
    let fixedMaxRaw = MAX_VALUE;
    let fixedMaxGrams = FIXED_MAX_GRAMS_LIMIT;

    function saveToggleStates() {
      setCookie("gvColorized", colorized ? "1" : "0", 365);
      setCookie("gvFixedMaxRaw", fixedMaxRaw, 365);
      setCookie("gvFixedMaxGrams", fixedMaxGrams, 365);
      if (umForced) return;   // opgelegd door enforceUserMode: niet bewaren
      setCookie("gvColorNorm", normalized ? "norm" : "fixed", 365);
      setCookie("gvCalMode", calMode, 365);
    }
    function fixedMaxIsGrams() {
      return calMode !== "raw";
    }
    function fixedMaxLimit() {
      return fixedMaxIsGrams() ? FIXED_MAX_GRAMS_LIMIT : FIXED_MAX_RAW_LIMIT;
    }
    function clampFixedMax(v, limit) {
      const n = Math.round(parseFloat(v));
      return isNaN(n) ? null : Math.max(1, Math.min(limit, n));
    }
    // Zet radiobuttons, slider en veld gelijk aan de toestand.
    function syncDisplayControls() {
      document.querySelectorAll('input[name="colorNorm"]').forEach(r => { r.checked = (r.value === (normalized ? "norm" : "fixed")); });
      document.querySelectorAll('input[name="colorized"]').forEach(r => { r.checked = (r.value === (colorized ? "1" : "0")); });
      const sld = document.getElementById("sldFixedMax");
      const fld = document.getElementById("fldFixedMax");
      sld.max = fixedMaxLimit();
      sld.value = getFixedMax();
      fld.value = getFixedMax();
      sld.disabled = normalized;
      fld.disabled = normalized;
      document.getElementById("fixedMaxUnit").textContent = fixedMaxIsGrams() ? "g" : "raw";
      document.querySelector(".fixed-max-field").classList.toggle("disabled", normalized);
      document.body.classList.toggle("cal-autocal", calMode === "autocal");   // verbergt .hide-in-autocal
    }
    function setColorNorm(mode) {
      normalized = (mode === "norm");
      maxFixed = !normalized;
      syncDisplayControls();
      saveToggleStates();
      recolorAll();
    }
    function setColorized(on) {
      colorized = !!on;
      syncDisplayControls();
      saveToggleStates();
      recolorAll();
    }
    function setFixedMax(v) {
      const c = clampFixedMax(v, fixedMaxLimit());
      if (c !== null) {
        if (fixedMaxIsGrams()) fixedMaxGrams = c; else fixedMaxRaw = c;
        saveToggleStates();
        recolorAll();
      }
      syncDisplayControls();
    }
    function fixedMaxSliderInput(v) {
      setFixedMax(v);
    }
    function fixedMaxFieldChange(v) {
      setFixedMax(v);
    }
    // Neemt de oude toestand over (knoppen Norm Display / MaxFixed Display, een enkele Fixed Max
    // Display-waarde). "Beide knoppen uit" was het bereik 0..65535: dat wordt MaxFixed met 65535.
    function adoptOldColorNorm(oldNorm, oldMaxFixed, oldFixedMax) {
      normalized = !!oldNorm;
      maxFixed = !normalized;
      const old = clampFixedMax(oldFixedMax, MAX_VALUE);
      if (oldMaxFixed && old !== null) {
        fixedMaxRaw = old;
        fixedMaxGrams = Math.min(old, FIXED_MAX_GRAMS_LIMIT);
      } else {
        fixedMaxRaw = MAX_VALUE;
        fixedMaxGrams = FIXED_MAX_GRAMS_LIMIT;
      }
    }
    function getCalGrams(id) {
      return sensors[id].calGrams || 1000;
    }
    function getFixedMax() {
      return fixedMaxIsGrams() ? fixedMaxGrams : fixedMaxRaw;
    }

    function deselectCircle() {
      selectedCircleIdx = null;
      document.getElementById("circleInfoPanel").classList.remove("visible");
      SENSOR_IDS.forEach(id => updateCircleBorders(sensors[id]));
      updateRecChart();
    }

    function deselectSensor() {
      deselectCircle();
      if (selectedSensorId !== null) {
        document.getElementById("sw" + selectedSensorId).classList.remove("selected");
      }
      selectedSensorId = null;
      document.getElementById("selectedInfoPanel").classList.remove("visible");
    }

    function onSensorPanelClick(id, ev) {
      if (ev.target.closest('button, input, .cell')) return;
      if (selectedSensorId === id) {
        deselectSensor();
      } else {
        selectSensor(id);
      }
    }

    function onInfoPanelClick(ev) {
      if (ev.target.closest('button, input')) return;
      deselectSensor();
    }

    function onCircleInfoPanelClick(ev) {
      if (ev.target.closest('button, input')) return;
      deselectCircle();
    }

    function selectSensor(id) {
      if (selectedSensorId === id) return;
      deselectCircle();
      if (selectedSensorId !== null) {
        document.getElementById("sw" + selectedSensorId).classList.remove("selected");
      }
      selectedSensorId = id;
      document.getElementById("sw" + id).classList.add("selected");
      document.getElementById("selectedInfoPanel").classList.add("visible");
      const s = sensors[id];
      document.getElementById("fldSumCap").value = s.maxSumCaptured != null ? s.maxSumCaptured : "-";
      document.getElementById("fldResNoise").value = s.avResidualNoiseSum ? s.avResidualNoiseSum.toFixed(1) : "-";
      document.getElementById("fldCalGrams").value = s.calGrams;
      document.getElementById("chkEnableSensor").checked = s.enabled;
    }

    function toggleEnableSensor() {
      if (selectedSensorId === null) return;
      const s = sensors[selectedSensorId];
      s.enabled = document.getElementById("chkEnableSensor").checked;
      setCookie("gvEnabled" + selectedSensorId, s.enabled ? "1" : "0", 365);
      if (!s.enabled) {
        s.gridEl.innerHTML = '<div class="no-data">Disabled</div>';
        s.cells = [];
        s.currentCount = 0;
        s.lastValues = [];
        s.filteredValues = null;
        s.filteredSum = null;
        s.filteredMax = null;
        s.plotHistory = [];
        s.sumEl.textContent = "-";
        s.maxEl.textContent = "-";
        if (s.lcVisible) { s.lcEl.style.display = "none"; s.lcVisible = false; }
        s.histBars.forEach(b => b.style.height = "1px");
        const ctx = s.plotCanvas.getContext("2d");
        ctx.clearRect(0, 0, s.plotCanvas.width, s.plotCanvas.height);
        if (s.is3D && s.gl) {
          s.gl.clearColor(0.067, 0.067, 0.067, 1);
          s.gl.clear(s.gl.COLOR_BUFFER_BIT | s.gl.DEPTH_BUFFER_BIT);
        }
      }
    }

    function onCalGramsChange() {
      if (selectedSensorId === null) return;
      const val = parseFloat(document.getElementById("fldCalGrams").value) || 1000;
      sensors[selectedSensorId].calGrams = val;
      setCookie("gvCalGrams" + selectedSensorId, val, 365);
      recolorAll();
    }

    function doCapture() {
      if (selectedSensorId === null) return;
      if (calMode !== "raw") {
        var msg = "Please first select Raw mode and wait a few seconds.";
        var el = document.getElementById("captureError");
        el.textContent = msg; el.style.display = "inline";
        return;
      }
      const s = sensors[selectedSensorId];
      if (s.lastValues.length === 0) return;
      const displayValues = offsettedValues(s);
      let sum = 0;
      for (const v of displayValues) sum += v;
      s.maxSumCaptured = sum;
      document.getElementById("fldSumCap").value = sum.toFixed(1);
      setCookie("gvMaxSumCaptured" + selectedSensorId, sum, 365);
      recolorAll();
    }
    function clearCaptureErrors() {
      document.getElementById("captureError").style.display = "none";
      document.getElementById("captureIndivError").style.display = "none";
    }
    // Zet de weergavemodus (radiobuttons Raw / Norm SumCap / Norm IndivCap / Norm AutoCal).
    function syncCalModeRadios() {
      document.querySelectorAll('input[name="calMode"]').forEach(r => { r.checked = (r.value === calMode); });
      syncRawView();   // Raw value Display werkt alleen onder Raw (gridcircle.js)
    }
    // Norm SumCap en Norm IndivCap zijn alleen voor een Admin.
    function calModeAllowed(mode) {
      return isAdmin || (mode !== "sumcap" && mode !== "indivcap");
    }
    // Auto-PWL-knopen aanwezig, uit een (gedeeltelijk) geslaagde herkalibratie of een upload?
    function hasAutoCalData() {
      return SENSOR_IDS.some(id => (sensors[id].pwl || []).some(k => Array.isArray(k) && k.length >= 2));
    }
    const AUTOCAL_NO_DATA_MSG = "Norm AutoCal kan pas worden gekozen als er kalibratiedata is. " +
      "Voer eerst een (her-)kalibratie van de druksensoren uit (Herkalibreer druksensoren), " +
      "of laad kalibratiedata via Upload van een eerdere recording of via Upload Meta.";
    function setCalMode(mode) {
      mode = CAL_MODES.includes(mode) && calModeAllowed(mode) ? mode : "raw";
      if (mode === "autocal" && !hasAutoCalData()) {
        syncCalModeRadios();   // de vorige modus blijft geselecteerd
        notePopup("lblAutoCal", AUTOCAL_NO_DATA_MSG);
        return;
      }
      calMode = mode;
      if (calMode === "raw") clearCaptureErrors();
      syncCalModeRadios();
      syncDisplayControls();
      saveToggleStates();
      recolorAll();
      updateRecChart();
    }

    function doRemoveOffset() {
      if (selectedSensorId === null) return;
      removeOffset(selectedSensorId);
    }

    // De offsets van sensor id meten: het gemiddelde van de ruwe waarden over 1 s (offCapture,
    // gridprepare.js). done(ok) (optioneel) na afloop.
    function removeOffset(id, done) {
      offCapture(id, done);
    }

    // Breng pwl/calVer/calLog op de lengte van de grid (bestaande waarden blijven staan).
    function ensurePwl(s, count) {
      if (count <= 0) return;
      if (s.pwl.length === count && s.calVer.length === count && s.calLog.length === count) return;
      const pwl = [], ver = [], log = [];
      for (let i = 0; i < count; i++) {
        pwl.push(i < s.pwl.length && Array.isArray(s.pwl[i]) ? s.pwl[i] : []);
        ver.push(i < s.calVer.length ? (s.calVer[i] | 0) : 0);
        log.push(i < s.calLog.length && s.calLog[i] ? s.calLog[i] : AC_EMPTY_LOG);
      }
      s.pwl = pwl; s.calVer = ver; s.calLog = log;
    }

    function ensureIndivCaps(s, count) {
      ensurePwl(s, count);
      if (count <= 0) return;
      if (s.indivCaps.length === count) return;
      const old = s.indivCaps;
      s.indivCaps = [];
      for (let i = 0; i < count; i++) {
        s.indivCaps.push(i < old.length ? old[i] : [{cap:0,grams:0},{cap:0,grams:0},{cap:0,grams:0}]);
      }
    }

    function isCircleFullyCaptured(tuples) {
      return tuples.every(t => t.cap !== 0 || t.grams !== 0);
    }

    function updateCircleBorders(s) {
      ensureIndivCaps(s, s.cells.length);
      s.cells.forEach((cell, i) => {
        cell.classList.remove("cell-selected", "cell-captured");
        if (selectedSensorId !== null && sensors[selectedSensorId] === s && selectedCircleIdx === i) {
          cell.classList.add("cell-selected");
        } else if ((s.pwl && s.pwl[i] && s.pwl[i].length >= 2) || isCircleFullyCaptured(s.indivCaps[i])) {
          cell.classList.add("cell-captured");
        }
      });
    }

    function selectCircle(sensorId, circleIdx, ev) {
      ev.stopPropagation();
      if (selectedSensorId === sensorId && selectedCircleIdx === circleIdx) {
        deselectCircle();
        return;
      }
      selectSensor(sensorId);
      selectedCircleIdx = circleIdx;
      SENSOR_IDS.forEach(id => updateCircleBorders(sensors[id]));
      const panel = document.getElementById("circleInfoPanel");
      panel.classList.add("visible");
      const s = sensors[sensorId];
      ensureIndivCaps(s, s.cells.length);
      const tuples = s.indivCaps[circleIdx];
      for (let t = 0; t < 3; t++) {
        document.getElementById("ciCap" + t).value = tuples[t].cap ? Math.round(tuples[t].cap) : "-";
        document.getElementById("ciGrams" + t).value = tuples[t].grams || "-";
      }
      if (typeof acUpdateCircleInfo === "function") acUpdateCircleInfo(sensorId, circleIdx);
      updateRecChart();
    }

    function captureIndiv(tupleIdx) {
      if (selectedSensorId === null || selectedCircleIdx === null) return;
      if (calMode !== "raw") {
        var msg = "Please first select Raw mode and wait a few seconds.";
        var el = document.getElementById("captureIndivError");
        el.textContent = msg; el.style.display = "inline";
        return;
      }
      const s = sensors[selectedSensorId];
      if (s.filteredValues === null || selectedCircleIdx >= s.filteredValues.length) return;
      ensureIndivCaps(s, s.cells.length);
      // altijd de waarde min de offset, wat Raw value Display nu ook toont
      const circleValue = s.filteredValues[selectedCircleIdx] - rawViewShift(s, selectedCircleIdx) - offsetOf(s, selectedCircleIdx);
      const calGrams = parseFloat(document.getElementById("ciCalGrams" + tupleIdx).value) || 0;
      s.indivCaps[selectedCircleIdx][tupleIdx] = {cap: circleValue, grams: calGrams};
      if (typeof recInvalidateRange === "function") recInvalidateRange();
      document.getElementById("ciCap" + tupleIdx).value = Math.round(circleValue);
      document.getElementById("ciGrams" + tupleIdx).value = calGrams;
      try { localStorage.setItem("gvIndivCaps" + selectedSensorId, JSON.stringify(s.indivCaps)); } catch(e) {}
      updateCircleBorders(s);
    }

    function resetIndivCaps() {
      if (selectedSensorId === null) return;
      const s = sensors[selectedSensorId];
      s.indivCaps = [];
      ensureIndivCaps(s, s.cells.length);
      if (typeof recInvalidateRange === "function") recInvalidateRange();
      try { localStorage.setItem("gvIndivCaps" + selectedSensorId, JSON.stringify(s.indivCaps)); } catch(e) {}
      if (selectedCircleIdx !== null) {
        for (let t = 0; t < 3; t++) {
          document.getElementById("ciCap" + t).value = "-";
          document.getElementById("ciGrams" + t).value = "-";
        }
      }
      updateCircleBorders(s);
    }

    // Uitleg bij elementen met data-tip: verschijnt pas na 1,5 s stilhangen met de muis
    // (de browser-title laat zich niet vertragen, vandaar een eigen tooltip); data-tip-ms = eigen wachttijd.
    const TIP_DELAY_MS = 1500;
    (function initTips() {
      const box = document.getElementById("tipBox");
      let timer = null, current = null;
      function hide() {
        clearTimeout(timer);
        timer = null;
        current = null;
        box.classList.remove("visible");
      }
      document.addEventListener("mouseover", ev => {
        const el = ev.target.closest("[data-tip]");
        if (el === current) return;
        hide();
        if (!el) return;
        current = el;
        timer = setTimeout(() => {
          const r = el.getBoundingClientRect();
          box.textContent = el.dataset.tip;
          box.style.left = Math.max(4, Math.min(r.left, window.innerWidth - 284)) + "px";
          box.style.top = (r.bottom + 4) + "px";
          box.classList.add("visible");
        }, el.dataset.tipMs || TIP_DELAY_MS);
      });
      document.addEventListener("mousedown", hide);
      document.addEventListener("scroll", hide, true);
    })();

    // Korte melding vlak onder een knop, bv. na een download.
    function flashPopup(anchorId, text, ms) {
      const anchor = document.getElementById(anchorId);
      if (!anchor) return;
      const r = anchor.getBoundingClientRect();
      const pop = document.createElement("div");
      pop.className = "flash-popup";
      pop.textContent = text;
      pop.style.left = r.left + "px";
      pop.style.top = (r.bottom + 4) + "px";
      document.body.appendChild(pop);
      setTimeout(() => pop.remove(), ms || 1000);
    }
    // Melding onder een element die blijft staan tot de volgende muisklik (of na 8 s).
    function notePopup(anchorId, text) {
      const anchor = document.getElementById(anchorId);
      if (!anchor) return;
      document.querySelectorAll(".note-popup").forEach(p => p.remove());
      const r = anchor.getBoundingClientRect();
      const pop = document.createElement("div");
      pop.className = "note-popup";
      pop.textContent = text;
      pop.style.left = Math.max(4, Math.min(r.left, window.innerWidth - 334)) + "px";
      pop.style.top = (r.bottom + 4) + "px";
      document.body.appendChild(pop);
      let timer = null;
      const close = () => {
        clearTimeout(timer);
        pop.remove();
        document.removeEventListener("mousedown", close);
      };
      timer = setTimeout(close, 8000);
      setTimeout(() => document.addEventListener("mousedown", close), 0);
    }

    function setCookie(name, value, days) {
      const d = new Date();
      d.setTime(d.getTime() + days * 86400000);
      document.cookie = name + "=" + encodeURIComponent(value) + ";expires=" + d.toUTCString() + ";path=/";
    }
    function getCookie(name) {
      const prefix = name + "=";
      const parts = document.cookie.split(";");
      for (let p of parts) {
        p = p.trim();
        if (p.startsWith(prefix)) return decodeURIComponent(p.substring(prefix.length));
      }
      return null;
    }

    SENSOR_IDS.forEach(id => {
      const s = sensors[id];
      const savedTare = getCookie("lcTare" + id);
      const savedScale = getCookie("lcScale" + id);
      const savedKnown = getCookie("lcKnown" + id);
      if (savedTare !== null) s.lcTareOffset = parseFloat(savedTare) || 0;
      if (savedScale !== null) s.lcScale = parseFloat(savedScale) || 1;
      if (savedKnown !== null) s.lcKnownEl.value = savedKnown;
      s.lcCalAt = getCookie("lcCalAt" + id) || null;
    });

    (function restoreSettings() {
      const sv = (key, elId) => {
        const v = getCookie(key);
        if (v !== null) document.getElementById(elId).value = v;
      };
      sv("gvStatsFilter", "fldStatsFilter");
      sv("gvValueFilter", "fldValueFilter");

      SENSOR_IDS.forEach(id => {
        const s = sensors[id];
        const ms = getCookie("gvMaxSumCaptured" + id);
        if (ms !== null) s.maxSumCaptured = parseFloat(ms);
        const rn = getCookie("gvResNoise" + id);
        if (rn !== null) s.avResidualNoiseSum = parseFloat(rn);
        const cg = getCookie("gvCalGrams" + id);
        if (cg !== null) s.calGrams = parseFloat(cg) || 1000;
        try { const ic = localStorage.getItem("gvIndivCaps" + id); if (ic) s.indivCaps = JSON.parse(ic); } catch(e) {}
        try {
          const pw = localStorage.getItem("gvPwl" + id); if (pw) s.pwl = JSON.parse(pw);
          const cv = localStorage.getItem("gvCalVer" + id); if (cv) s.calVer = JSON.parse(cv);
          const cl = localStorage.getItem("gvCalLog" + id); if (cl) s.calLog = JSON.parse(cl);
          s.calAt = localStorage.getItem("gvCalAt" + id) || null;
        } catch(e) {}
        const en = getCookie("gvEnabled" + id);
        if (en === "0") s.enabled = false;
      });
      try {
        const cd = localStorage.getItem("gvCalibDate"); if (cd !== null) calibDate = cd === "" ? null : cd;
        const cv = localStorage.getItem("gvCalibVersion"); if (cv !== null) calibVersion = parseInt(cv) || 0;
      } catch(e) {}

      colorized = getCookie("gvColorized") === "1";
      const cn = getCookie("gvColorNorm");
      if (cn !== null) {
        normalized = (cn === "norm");
        maxFixed = !normalized;
        const fr = clampFixedMax(getCookie("gvFixedMaxRaw"), FIXED_MAX_RAW_LIMIT);
        if (fr !== null) fixedMaxRaw = fr;
        const fg = clampFixedMax(getCookie("gvFixedMaxGrams"), FIXED_MAX_GRAMS_LIMIT);
        if (fg !== null) fixedMaxGrams = fg;
      } else {   // cookies van voor de radiobuttons Normalised / MaxFixed
        adoptOldColorNorm(getCookie("gvNormalized") === "1", getCookie("gvMaxFixed") === "1", getCookie("gvFixedMax"));
      }
      const cm = getCookie("gvCalMode");
      if (cm !== null) calMode = CAL_MODES.includes(cm) ? cm : "raw";
      else if (getCookie("gvNormSumCap") === "1") calMode = "sumcap";       // cookies van voor de radiobuttons
      else if (getCookie("gvNormIndivCap") === "1") calMode = "indivcap";
      syncCalModeRadios();
      syncDisplayControls();
    })();

    // ---- Page metadata (settings/calibrations) download & upload (phase 6w) ----
    // Captures everything that defines the page state EXCEPT recorded sensor
    // values and snapshots, so the state can be restored later.
    function buildMetaState() {
      const meta = { version: 2, global: {}, sensors: {} };
      meta.global.calibDate = calibDate;
      meta.global.calibVersion = calibVersion;
      meta.global.normalized = normalized;
      meta.global.maxFixed = maxFixed;
      meta.global.colorized = colorized;
      meta.global.calMode = calMode;
      meta.global.fixedMaxRaw = fixedMaxRaw;
      meta.global.fixedMaxGrams = fixedMaxGrams;
      meta.global.statsFilter = document.getElementById("fldStatsFilter").value;
      meta.global.valueFilter = document.getElementById("fldValueFilter").value;
      if (typeof recZoomFactor !== "undefined") meta.global.recZoomFactor = recZoomFactor;
      if (typeof recSingleY !== "undefined") meta.global.recSingleY = recSingleY;
      if (typeof recClipLo !== "undefined") { meta.global.recClipLo = recClipLo; meta.global.recClipHi = recClipHi; }
      SENSOR_IDS.forEach(id => {
        const s = sensors[id];
        meta.sensors[id] = {
          enabled: s.enabled,
          calGrams: s.calGrams,
          maxSumCaptured: s.maxSumCaptured,
          avResidualNoiseSum: s.avResidualNoiseSum,
          indivCaps: s.indivCaps,
          pwl: s.pwl,
          calVer: s.calVer,
          calLog: s.calLog,
          calibratedAt: s.calAt,
          offsets: s.offsets,
          lcTareOffset: s.lcTareOffset,
          lcScale: s.lcScale,
          lcKnown: s.lcKnownEl.value,
          lcCalibratedAt: s.lcCalAt
        };
      });
      return meta;
    }

    function applyMetaState(meta) {
      if (!meta || typeof meta !== "object") throw new Error("expected a JSON object");
      const g = meta.global || {};
      if ("fixedMaxRaw" in g || "fixedMaxGrams" in g) {
        if ("normalized" in g) { normalized = !!g.normalized; maxFixed = !normalized; }
        const fr = clampFixedMax(g.fixedMaxRaw, FIXED_MAX_RAW_LIMIT);
        if (fr !== null) fixedMaxRaw = fr;
        const fg = clampFixedMax(g.fixedMaxGrams, FIXED_MAX_GRAMS_LIMIT);
        if (fg !== null) fixedMaxGrams = fg;
      } else if ("normalized" in g || "maxFixed" in g) {   // meta van voor de radiobuttons Normalised / MaxFixed
        adoptOldColorNorm(g.normalized, g.maxFixed, g.fixedMax);
      }
      if ("colorized" in g) colorized = !!g.colorized;
      if ("calMode" in g) calMode = CAL_MODES.includes(g.calMode) ? g.calMode : "raw";
      else if ("normSumCap" in g || "normIndivCap" in g)   // meta van voor de radiobuttons
        calMode = g.normSumCap ? "sumcap" : (g.normIndivCap ? "indivcap" : "raw");
      if (!calModeAllowed(calMode)) calMode = "raw";
      syncCalModeRadios();
      syncDisplayControls();
      if (calMode === "raw") clearCaptureErrors();
      if ("statsFilter" in g) document.getElementById("fldStatsFilter").value = g.statsFilter;
      if ("valueFilter" in g) document.getElementById("fldValueFilter").value = g.valueFilter;
      saveToggleStates();
      setCookie("gvStatsFilter", document.getElementById("fldStatsFilter").value, 365);
      setCookie("gvValueFilter", document.getElementById("fldValueFilter").value, 365);
      if ("recZoomFactor" in g && typeof recZoomFactor !== "undefined") {
        recZoomFactor = Math.max(10, Math.min(1000, parseFloat(g.recZoomFactor) || 10));
        setCookie("gvRecZoom", recZoomFactor, 365);
        initRecZoom();
      }
      if ("recSingleY" in g && typeof recSingleY !== "undefined") {
        recSingleY = !!g.recSingleY;
        setCookie("gvRecSingleY", recSingleY ? "1" : "0", 365);
        const chk = document.getElementById("chkSingleY");
        if (chk) chk.checked = recSingleY;
        if (typeof recShowClipRow === "function") recShowClipRow();
      }
      if (("recClipLo" in g || "recClipHi" in g) && typeof recSetClip === "function") {
        recSetClip("recClipLo" in g ? g.recClipLo : recClipLo, "recClipHi" in g ? g.recClipHi : recClipHi);
      }
      if ("calibDate" in g) calibDate = (typeof g.calibDate === "string" && g.calibDate) ? g.calibDate : null;
      if ("calibVersion" in g) calibVersion = Math.max(0, Math.min(255, parseInt(g.calibVersion) || 0));
      if ("calibDate" in g || "calibVersion" in g) saveCalibGlobals();
      const sm = meta.sensors || {};
      SENSOR_IDS.forEach(id => {
        const m = sm[id] || sm[String(id)];
        if (!m) return;
        const s = sensors[id];
        if ("enabled" in m) { s.enabled = !!m.enabled; setCookie("gvEnabled" + id, s.enabled ? "1" : "0", 365); }
        if ("calGrams" in m) { s.calGrams = parseFloat(m.calGrams) || 1000; setCookie("gvCalGrams" + id, s.calGrams, 365); }
        if ("maxSumCaptured" in m) {
          s.maxSumCaptured = (m.maxSumCaptured == null) ? null : parseFloat(m.maxSumCaptured);
          if (s.maxSumCaptured != null) setCookie("gvMaxSumCaptured" + id, s.maxSumCaptured, 365);
        }
        if ("avResidualNoiseSum" in m) { s.avResidualNoiseSum = parseFloat(m.avResidualNoiseSum) || 0; setCookie("gvResNoise" + id, s.avResidualNoiseSum, 365); }
        if ("indivCaps" in m && Array.isArray(m.indivCaps)) {
          s.indivCaps = m.indivCaps;
          try { localStorage.setItem("gvIndivCaps" + id, JSON.stringify(s.indivCaps)); } catch (e) {}
        }
        if ("offsets" in m) { s.offsets = Array.isArray(m.offsets) ? m.offsets : null; }
        let calChanged = false;
        if (Array.isArray(m.pwl)) { s.pwl = m.pwl; calChanged = true; }
        if (Array.isArray(m.calVer)) { s.calVer = m.calVer.map(v => Math.max(0, Math.min(255, parseInt(v) || 0))); calChanged = true; }
        if (Array.isArray(m.calLog)) { s.calLog = m.calLog; calChanged = true; }
        // de tijdstempels horen bij de kalibratiewaarden: een ouder bestand zonder = onbekend
        if (calChanged) {
          s.calAt = (typeof m.calibratedAt === "string" && m.calibratedAt) ? m.calibratedAt : null;
          if (s.cells.length > 0) ensurePwl(s, s.cells.length);
          saveCalibSensor(id);
        }
        if ("lcTareOffset" in m) { s.lcTareOffset = parseFloat(m.lcTareOffset) || 0; setCookie("lcTare" + id, s.lcTareOffset, 365); }
        if ("lcScale" in m) { s.lcScale = parseFloat(m.lcScale) || 1; setCookie("lcScale" + id, s.lcScale, 365); }
        if ("lcTareOffset" in m || "lcScale" in m) {
          s.lcCalAt = (typeof m.lcCalibratedAt === "string" && m.lcCalibratedAt) ? m.lcCalibratedAt : null;
          setCookie("lcCalAt" + id, s.lcCalAt || "", 365);
        }
        if ("lcKnown" in m) { s.lcKnownEl.value = m.lcKnown; setCookie("lcKnown" + id, m.lcKnown, 365); }
      });
      enforceUserMode();
      // Refresh UI to reflect the restored state.
      SENSOR_IDS.forEach(id => updateCircleBorders(sensors[id]));
      recolorAll();
      updateRecChart();
      if (selectedSensorId !== null) {
        const s = sensors[selectedSensorId];
        document.getElementById("fldSumCap").value = s.maxSumCaptured != null ? s.maxSumCaptured : "-";
        document.getElementById("fldResNoise").value = s.avResidualNoiseSum ? s.avResidualNoiseSum.toFixed(1) : "-";
        document.getElementById("fldCalGrams").value = s.calGrams;
        document.getElementById("chkEnableSensor").checked = s.enabled;
        if (selectedCircleIdx !== null && s.indivCaps[selectedCircleIdx]) {
          const tuples = s.indivCaps[selectedCircleIdx];
          for (let t = 0; t < 3; t++) {
            document.getElementById("ciCap" + t).value = tuples[t].cap ? Math.round(tuples[t].cap) : "-";
            document.getElementById("ciGrams" + t).value = tuples[t].grams || "-";
          }
        }
      }
    }

    // Append the page metadata as a tagged trailing array element, so recording
    // and snapshot files carry it at the end (phase 6x). Backward compatible:
    // older files simply lack the trailing {__meta__:...} element.
    // 'recording' (optioneel): het tag-blok van een recording (B8): {kind, calibratedAt, tool,
    // version}; snapshots en losse meta-bestanden krijgen geen recording-blok.
    // 'measurement' (optioneel): soort meting, patient-id en aantekening (gridmeasinfo.js);
    // alleen in recording- en snapshot-downloads, niet in Download Meta.
    // 'fileType' (optioneel): 'recording' | 'snapshots', voor de controle bij upload (miFileKind).
    function metaAppendForExport(frames, recording, measurement, fileType) {
      const meta = buildMetaState();
      // een recording draagt de offsets van zijn eigen voorbereiding (recOffsets, gridrecplay.js)
      if (fileType === "recording" && recOffsets) SENSOR_IDS.forEach(id => { meta.sensors[id].offsets = recOffsets[id] || null; });
      if (fileType) meta.fileType = fileType;
      if (recording) meta.recording = recording;
      // de snapshots die tijdens de opname zijn gemaakt: het nummer van de meting en de notitie
      // (recSnapsExport, gridrecplay.js)
      if (fileType === "recording") { const rs = recSnapsExport(); if (rs.length > 0) meta.recordingSnapshots = rs; }
      if (measurement) meta.measurement = measurement;
      return frames.concat([{ __meta__: meta }]);
    }
    // Split an imported array into {frames, meta}, stripping a trailing
    // {__meta__:...} element if present (returns meta=null otherwise).
    function metaSplitFromImport(arr) {
      if (Array.isArray(arr) && arr.length > 0) {
        const last = arr[arr.length - 1];
        if (last && typeof last === "object" && last.__meta__) {
          return { frames: arr.slice(0, -1), meta: last.__meta__ };
        }
      }
      return { frames: arr, meta: null };
    }

    function metaDownload() {
      const json = JSON.stringify(buildMetaState(), null, 2);
      const blob = new Blob([json], {type: "application/json"});
      const url = URL.createObjectURL(blob);
      const a = document.createElement("a");
      a.href = url;
      a.download = "gridmeta_" + recLocalStamp() + ".json";
      a.click();
      URL.revokeObjectURL(url);
    }

    function metaUpload(event) {
      const file = event.target.files[0];
      if (!file) return;
      const reader = new FileReader();
      reader.onload = function(e) {
        try {
          applyMetaState(JSON.parse(e.target.result));
        } catch (err) {
          alert("Failed to parse meta file: " + err.message);
        }
      };
      reader.readAsText(file);
      event.target.value = "";
    }

    function updateSensor(id, data, quiet) {
      const s = sensors[id];
      if (!s.enabled) return;
      if (data.count === 0) {
        s.gridEl.innerHTML = '<div class="no-data">No data</div>';
        s.cells = [];
        s.currentCount = 0;
        s.lastValues = [];
        return;
      }
      // rows/cols ontbreken bij oudere sensoren en in eerder opgeslagen bestanden: oude weergave
      const matChanged = setMatSize(s, data.rows, data.cols);
      if (s.currentCount !== data.count || matChanged) {
        createGrid(s, data.count, id);
      }
      s.lastValues = data.values;
      const vf = getValueFilter();
      if (s.emaRawValues === null || s.emaRawValues.length !== data.values.length) {
        s.emaRawValues = [...data.values];
      } else {
        for (let i = 0; i < data.values.length; i++) {
          s.emaRawValues[i] = s.emaRawValues[i] * vf + data.values[i] * (1 - vf);
        }
      }
      const displayValues = getDisplayValues(s, id);
      if (displayValues.length === 0) return;
      if (s.filteredValues === null || s.filteredValues.length !== displayValues.length) {
        s.filteredValues = [...displayValues];
      } else {
        for (let i = 0; i < displayValues.length; i++) {
          s.filteredValues[i] = s.filteredValues[i] * vf + displayValues[i] * (1 - vf);
        }
      }
      const filteredDisplay = s.filteredValues;
      if (quiet) return;   // alleen de filtertoestand bijwerken (warm-up bij pauze/seek, gridrecplay.js)
      const shown = visibleValues(s, filteredDisplay);   // alleen de cirkels op het scherm
      const [mn, mx] = minMax(shown);
      if (s.is3D && s.gl) {
        renderSurface(s, filteredDisplay, mn, mx);
      } else if (typeof acIsCheckPainting === "function" && acIsCheckPainting(s)) {
        acPaintCheckCells(s);
      } else {
        filteredDisplay.forEach((v, i) => {
          if (i < s.cells.length) {
            const c = colorForValue(v, mn, mx);
            s.cells[i].style.background = c.bg;
            s.cells[i].textContent = Math.round(v);
            s.cells[i].style.color = c.dark ? "#ddd" : "#444";
          }
        });
      }
      updateHistogram(s, shown);
      updateStats(s, shown);
      updatePlot(s, shown);
      updateCircleBorders(s);
    }

    // quiet: alleen de filtertoestand (EMA) bijwerken, niets tekenen (warm-up bij pauze/seek).
    function applyFrame(all, quiet) {
      let snapshotTriggered = false;
      for (const data of all.sensors) {
        updateSensor(data.id, data, quiet);
        if (quiet) continue;
        updateLoadcell(data.id, data.hasLoadcell, data.loadcellRaw, data.loadcellGram);
        if (data.snapshotRequested) snapshotTriggered = true;
      }
      if (snapshotTriggered) snapTake(true);
    }

    async function fetchAll() {
      try {
        const all = await ssFetchMeasurements();   // met tijdslimiet (gridstatus.js)
        if (!all) return;
        ssUpdate(all);   // statusbalk (gridstatus.js)
        calMultiCheck(); // Grid Kalibreren: meer dan een sensor bij "dezelfde loadcell" (gridcalfiles.js)
        applyFrame(all);
        offFrame();      // lopende offsetmetingen (gridprepare.js)
        if (recState === 'recording') {
          const filtered = {sensors: all.sensors.map(d => {
            const s = sensors[d.id];
            if (s && !s.enabled) return {id: d.id, count: 0, values: [], hasLoadcell: false, loadcellRaw: 0};
            // Alleen de ruwe loadcellwaarde wordt opgeslagen (sinds 2026-09-18 geen loadcellGram meer);
            // de gram volgt bij weergave en kalibratie uit (loadcellRaw - lcTareOffset) / lcScale
            // met de parameters in de meta.
            // rows/cols (mat-weergave) alleen als de sensor ze opgeeft; zonder blijft het frame als voorheen
            const fr = {id: d.id, count: d.count, values: d.values, hasLoadcell: d.hasLoadcell, loadcellRaw: d.loadcellRaw};
            if (d.rows !== undefined) { fr.rows = d.rows; fr.cols = d.cols; }
            return fr;
          })};
          recFrames.push(filtered);
          recUpdateInfo();
        }
        Object.keys(residual).forEach(rid => {
          const r = residual[rid], s = sensors[rid];
          if (s.lastValues.length > 0 && s.offsets) {
            let sum = 0;
            for (let i = 0; i < s.lastValues.length; i++) sum += s.lastValues[i] - (s.offsets[i] || 0);
            r.samples.push(sum);
          }
          if (Date.now() - r.start < 1000) return;
          delete residual[rid];
          s.avResidualNoiseSum = r.samples.length > 0 ? r.samples.reduce((a, b) => a + b, 0) / r.samples.length : 0;
          setCookie("gvResNoise" + rid, s.avResidualNoiseSum, 365);
          if (String(selectedSensorId) === rid) document.getElementById("fldResNoise").value = s.avResidualNoiseSum.toFixed(1);
        });
      } catch (e) {
      }
      statusEl.textContent = "Laatste update: " + new Date().toLocaleTimeString();
    }

    SENSOR_IDS.forEach(id => {
      createGrid(sensors[id], 0, id);
      createHistogram(sensors[id]);
    });
    initRecZoom();
    async function pollLoop() {
      const start = Date.now();
      if (snapReplaying && snapFrames.length > 0) {
        snapApplyFrame(snapIdx);
      } else if (recState === 'playing') {
        if (playIdx < recFrames.length) {
          recApplyFrame(playIdx);
          playIdx++;
          recUpdateInfo();
          updateRecChart();
        }
        if (playIdx >= recFrames.length) { playIdx = 0; recResetFilters(); }
      } else if (recState === 'playpaused') {
        if (playIdx > 0) recShowFrame(playIdx - 1);
      } else {
        if (pageReady && userMode !== "bekijken" && userMode !== "snapshots") await fetchAll();   // bekijken: geen live data
      }
      offTick();   // offsetmetingen afronden (gridprepare.js)
      const remaining = Math.max(0, POLL_MS - (Date.now() - start));
      setTimeout(pollLoop, remaining);
    }
    pollLoop();

    // Test-hook: leesbare paginastaat voor geautomatiseerde tests (TmpWindowsWebsiteTest).
    // Onschadelijk op de ESP. loadRecordingText() vervangt de upload-dialoog.
    window.__ac = {
      meta: function() { return buildMetaState(); },
      exportRecordingJson: function() { return JSON.stringify(metaAppendForExport(recFrames, recExportTag(), null, 'recording')); },
      recordingTag: function() { return recordingTag; },
      lastRun: function() { return acLastRun; },
      checkMode: function() { return acCheckMode; },
      loadRecordingText: function(text, name) {
        recUpload({target: {files: [new File([text], name || 'upload.json')], value: ''}});
      },
      recState: function() { return recState; },
      frames: function() { return recFrames.length; }
    };
  </script>
</body>
</html>)rawliteral";

} // end namespace crt
