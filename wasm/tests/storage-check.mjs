import chromium from '@sparticuz/chromium';
import puppeteer from 'puppeteer-core';
const sleep = ms => new Promise(r => setTimeout(r, ms));
const browser = await puppeteer.launch({ executablePath: await chromium.executablePath(), args: [...chromium.args, '--enable-unsafe-swiftshader'], headless: true, defaultViewport: { width: 960, height: 600 } });
const page = await browser.newPage();
const logs = [];
page.on('console', m => logs.push(`[${m.type()}] ${m.text()}`));
page.on('pageerror', e => logs.push(`[pageerror] ${e.message}\n${e.stack}`));
await page.goto('http://127.0.0.1:8080/enginegl.html', { waitUntil: 'load' });
await sleep(4000);
// Pick the game folder the way a user would (directory input).
const input = await page.$('#pick');
await input.uploadFile('/tmp/fakegame/HLAlpha');
await page.evaluate(() => document.getElementById('pick').dispatchEvent(new Event('change')));
await sleep(4000);
console.log('AFTER UPLOAD:', await page.$eval('#status', e => e.textContent));
// Reload: the files should come back from IndexedDB.
await page.reload({ waitUntil: 'load' });
await sleep(4000);
console.log('AFTER RELOAD:', await page.$eval('#status', e => e.textContent));
const files = await page.evaluate(() => { const out=[]; (function w(d){ FS.readdir(d).forEach(n=>{ if(n==='.'||n==='..')return; const p=d+'/'+n; if(FS.isDir(FS.stat(p).mode)) w(p); else out.push(p); }); })('/valve'); return out; });
console.log('FILES IN /valve:', JSON.stringify(files));
await page.click('#start');
await sleep(6000);
await page.screenshot({ path: '/tmp/pw/shot2.png' });
console.log('LOGS:\n' + logs.slice(-40).join('\n'));
await browser.close();
