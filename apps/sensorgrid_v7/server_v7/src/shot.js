const { chromium } = require('C:/Users/mariu/AppData/Local/hermes/hermes-agent/node_modules/playwright-core');
const path = require('path');
(async () => {
  const browser = await chromium.launch({ executablePath: 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe', headless: true, args: ['--allow-file-access-from-files'] });
  const [file, role, mode, out, w] = process.argv.slice(2);
  const page = await browser.newPage({ viewport: { width: parseInt(w || '1400'), height: 600 } });
  const errors = [];
  page.on('pageerror', e => errors.push(e.message));
  await page.goto('file:///' + path.join(__dirname, file).split(path.sep).join('/') + '?role=' + role + '&mode=' + mode);
  await page.waitForTimeout(2000);
  await page.screenshot({ path: path.join(__dirname, out) });
  if (errors.length) console.log('page errors:', errors.join(' | '));
  await browser.close();
})();
