// by Marius Versteegen, 2026
// Page guard of server_v7: an inline script for the <head> of every page that needs a login. When
// the page does not arrive in full, it goes to the page /oeps ("Oeps, het navigeren mislukte"),
// which has a button to Home. Also that page itself (OOPS_HTML).

#pragma once

// Why: a page consists of several requests (the Grid page: 18 scripts and a stylesheet) and the
// server handles one connection at a time. Now and then one of them gets no connection: the
// browser gives up after about 21 s. Without this guard the result was an empty page with only
// Home in the navigation bar and the tab title "Grid View" (account.js missing), or a page that
// does not fit the role.
// The guard has to be inline, because it must work when the other files do not arrive. It is
// pasted into the page literals with C++ string concatenation:
//     ...<meta name="viewport" ... />
//   )rawliteral" CRT_PAGE_GUARD R"rawliteral(
//     <link rel="stylesheet" ...
// It goes to /oeps when
//   - a script or stylesheet of the page fails to load (error event), or
//   - the page is not built SG_GUARD_MS after it started loading, or
//   - account.js gets no answer about who is logged in, or the page script fails (accNoServer).
// account.js sets sgPageOk once the page is built for the logged-in user. From then on the guard
// does nothing: the page may hold a recording or snapshots that are not saved yet.
// Each time is noted in this browser (localStorage sgNavFail), shown in the ? of the status bar.
// SG_GUARD_MS is 25 s on purpose: longer than the 21 s after which Windows gives up on a
// connection. Then the error event comes first and names the file. With 15 s the guard came
// first, but the connection attempt lived on in the browser for 6 s more and was handed to a
// request of the next page, which failed too (seen on the device, 2026-11-14).
// Going to another page (instead of drawing the message in the broken one) ends everything the
// broken page was still doing: a script the parser waits for, a stylesheet that holds up the
// drawing, timers. (window.stop() in the page itself left Chrome with a page that was never drawn.)
#define CRT_PAGE_GUARD R"rawliteral(<script>
    // Paginawacht (crt_PageGuard.h): komt de pagina niet volledig binnen, dan naar de pagina
    // /oeps ("Oeps, het navigeren mislukte", met een knop naar Home).
    var sgPageOk = false;      // true zodra de pagina is opgebouwd (account.js)
    var sgOopsShown = false;
    var SG_GUARD_MS = 25000;
    function sgOopsGo(url) { location.replace(url); }
    function sgOops(why) {
      if (sgPageOk || sgOopsShown) return;
      sgOopsShown = true;
      try {
        var log = JSON.parse(localStorage.getItem('sgNavFail') || '[]');
        log.push({at: new Date().toISOString(), page: location.pathname + location.search, why: why});
        localStorage.setItem('sgNavFail', JSON.stringify(log.slice(-20)));
      } catch (e) {}
      sgOopsGo('/oeps?why=' + encodeURIComponent(why));
    }
    window.addEventListener('error', function(ev) {
      var t = ev.target;
      if (t && t !== window && (t.tagName === 'SCRIPT' || t.tagName === 'LINK')) {
        sgOops('niet geladen: ' + (t.getAttribute('src') || t.getAttribute('href')));
      }
    }, true);
    setTimeout(function() { sgOops('de pagina was na ' + (SG_GUARD_MS / 1000) + ' s nog niet opgebouwd'); }, SG_GUARD_MS);
  </script>)rawliteral"

namespace crt
{
	// The page /oeps. Everything inline: it has to arrive in one request. No login needed (it
	// shows nothing of the system); Home leads to the login page when nobody is logged in.
	const char OOPS_HTML[] = R"rawliteral(<!doctype html>
<html lang="nl">
<head>
  <meta charset="utf-8" />
  <title>Oeps</title>
  <meta name="viewport" content="width=device-width, initial-scale=1" />
  <style>
    body { margin: 0; min-height: 100vh; display: flex; flex-direction: column; align-items: center;
           justify-content: center; font-family: system-ui, sans-serif; background: #fafafa; color: #222;
           text-align: center; padding: 1rem; box-sizing: border-box; }
    h1 { margin: 0 0 0.6rem; font-size: 1.6rem; }
    p { margin: 0 0 1.4rem; font-size: 1.05rem; }
    a { padding: 0.6rem 2.2rem; border-radius: 4px; background: #333; color: #fff; font-weight: 600;
        text-decoration: none; }
    #oopsWhy { margin: 1.6rem 0 0; font-size: 0.8rem; color: #888; }
  </style>
</head>
<body>
  <h1>Oeps, het navigeren mislukte.</h1>
  <p>Klik op Home om te herstellen.</p>
  <a href="/" id="oopsHome">Home</a>
  <div id="oopsWhy"></div>
  <script>
    // de reden, voor wie het probleem wil melden (ook in de ? van de statusbalk)
    var why = new URLSearchParams(location.search).get('why');
    if (why) document.getElementById('oopsWhy').textContent = '(' + why + ')';
  </script>
</body>
</html>)rawliteral";

} // end namespace crt
