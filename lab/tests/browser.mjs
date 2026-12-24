// Tests the finished file in a real browser without a window, opened straight from disk like a double click.
// Run: node lab/tests/browser.mjs [screenshot folder]. Uses an installed Edge or Chrome with a temporary profile.
import { spawn } from 'node:child_process';
import { existsSync, mkdirSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import assert from 'node:assert/strict';

const candidates = [process.env.FORMA_BROWSER, 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe', 'C:/Program Files/Google/Chrome/Application/chrome.exe'];
const program = candidates.find((p) => p && existsSync(p));
if (!program) { console.error('Edge or Chrome not found. Set FORMA_BROWSER.'); process.exit(2); }
const address = pathToFileURL(resolve('build/lab/forma-lab.html')).href, picture = process.argv[2];
if (picture) mkdirSync(picture, { recursive: true });
const profile = mkdtempSync(join(tmpdir(), 'forma-lab-'));
const p = spawn(program, ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--no-first-run', '--disable-extensions', '--disable-sync', '--enable-unsafe-swiftshader', 'about:blank'], { stdio: ['ignore', 'ignore', 'pipe'] });
const ws = new WebSocket(await new Promise((ya, no) => { let s = ''; p.stderr.on('data', (d) => { s += d; const m = s.match(/ws:\/\/\S+/); if (m) ya(m[0]); }); setTimeout(() => no(new Error('the browser did not start')), 20000).unref(); }));
await new Promise((ya) => { ws.onopen = ya; });
let serial = 0; const wait = new Map(), error = [], outside = [], allowed = new Map();
ws.onmessage = (e) => {
  const m = JSON.parse(e.data);
  if (m.id) { const t = wait.get(m.id); wait.delete(m.id); m.error ? t[1](new Error(m.error.message)) : t[0](m.result); return; }
  if (m.method === 'Runtime.exceptionThrown') error.push(m.params.exceptionDetails.exception?.description ?? m.params.exceptionDetails.text);
  if (allowed.get(m.sessionId)?.test(JSON.stringify(m.params))) return;
  if (m.method === 'Runtime.consoleAPICalled' && m.params.type === 'error') error.push(JSON.stringify(m.params.args.map((a) => a.value ?? a.description)));
  if (m.method === 'Log.entryAdded' && m.params.entry.level === 'error') error.push(m.params.entry.text);
  if (m.method === 'Network.requestWillBeSent' && !/^(file|blob|data):/.test(m.params.request.url)) outside.push(m.params.request.url);
};
const send = (method, params = {}, sessionId) => new Promise((ya, no) => { wait.set(++serial, [ya, no]); ws.send(JSON.stringify({ id: serial, method, params, sessionId })); });
const pause = (ms) => new Promise((r) => setTimeout(r, ms));

/** A new tab with a given size and setup. */
async function tab({ width = 1280, height = 900, dark = false, ready = '', calm = false, allow = null } = {}) {
  const { browserContextId } = await send('Target.createBrowserContext');
  const { targetId } = await send('Target.createTarget', { url: 'about:blank', browserContextId });
  const { sessionId } = await send('Target.attachToTarget', { targetId, flatten: true });
  if (allow) allowed.set(sessionId, allow);
  const k = (m, q) => send(m, q, sessionId);
  await Promise.all([k('Runtime.enable'), k('Log.enable'), k('Network.enable'), k('Page.enable')]);
  await k('Emulation.setDeviceMetricsOverride', { width: width, height: height, deviceScaleFactor: 1, mobile: width < 600 });
  await k('Emulation.setEmulatedMedia', { features: [{ name: 'prefers-color-scheme', value: dark ? 'dark' : 'light' }, { name: 'prefers-reduced-motion', value: calm ? 'reduce' : 'no-preference' }] });
  if (ready) await k('Page.addScriptToEvaluateOnNewDocument', { source: ready });
  const js = async (script) => { const r = await k('Runtime.evaluate', { expression: `(async () => { ${script} })()`, awaitPromise: true, returnByValue: true }); if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description); return r.result.value; };
  const t = {
    k, js,
    load: async () => { await k('Page.navigate', { url: address }); await t.to("document.querySelector('h1')"); },
    to: async (condition, ms = 15000) => { const t0 = Date.now(); while (!(await js(`return !!(${condition})`))) { if (Date.now() - t0 > ms) throw new Error('waited too long: ' + condition); await pause(40); } },
    open: async (id, guess = 0) => { await js(`location.hash = '#/${id}'`); await t.to(`location.hash === '#/${id}' && document.title.startsWith(document.querySelector('h1').textContent)`); await pause(60); if (await js("return !!document.querySelector('[data-guess]')")) await js(`document.querySelector('[data-guess="${guess}"]').click()`); },
    band: () => t.to("document.querySelector('#value li') && document.querySelectorAll('#chart .band').length === document.querySelectorAll('#value li').length"),
    offset: (sel, v) => js(`const e = document.querySelector('${sel}'); e.value = ${v}; e.dispatchEvent(new Event('input', { bubbles: true })); e.dispatchEvent(new Event('change', { bubbles: true }));`),
    choose: (sel, v) => js(`const e = document.querySelector('${sel}'); e.value = '${v}'; e.dispatchEvent(new Event('change', { bubbles: true }));`),
    button: async (key, code, script, n = 1) => { for (let i = 0; i < n; ++i) { await k('Input.dispatchKeyEvent', { type: 'keyDown', key, code, windowsVirtualKeyCode: script, text: key === 'Enter' ? '\r' : undefined }); await k('Input.dispatchKeyEvent', { type: 'keyUp', key, code, windowsVirtualKeyCode: script }); } },
    photo: async (name, full = false) => { if (!picture) return; const { data } = await k('Page.captureScreenshot', { format: 'png', captureBeyondViewport: full }); writeFileSync(join(picture, name + '.png'), Buffer.from(data, 'base64')); },
    close: () => send('Target.disposeBrowserContext', { browserContextId }),
  };
  return t;
}
const UNDERSTOOD = `if (!localStorage.getItem('forma-lab')) localStorage.setItem('forma-lab', JSON.stringify({ version: 1, motion: 'system', theme: 'system', level: 'simple', understood: true, opened: [], sandbox: null }));`;
/** Keeps a reference to the 3D stage for the tests. */
const SPY = `let F; Object.defineProperty(window, 'FormaStage', { get: () => F, set: (v) => { F = { ...v, openStage: (c) => (window.STAGE = v.openStage(c)) }; } });`;
const ID = ['twins', 'pause', 'hundred', 'scale', 'deficit', 'sleep'];
const test = {
  async 'the result fingerprint in the browser matches Windows'() {
    const t = await tab({ ready: UNDERSTOOD }); await t.load(); await t.open('about');
    assert.equal(await t.js("return document.querySelector('#fingerprint').dataset.match"), 'true'); await t.close();
  },
  async 'all six questions open, their bands finish, and no text is empty'() {
    const t = await tab({ ready: UNDERSTOOD }); await t.load(); await t.photo('home');
    for (const id of ID) {
      await t.open(id); if (id !== 'hundred') await t.band(); await pause(200);
      const text = await t.js("return document.querySelector('#content').innerText");
      assert.doesNotMatch(text, /NaN|undefined|\{\w+\}|\[object/, id); assert.ok(await t.js("return document.querySelector('.large').textContent.length > 10"), id);
      await t.photo(id);
    }
    await t.close();
  },
  async 'no text key leaks into the page'() {
    const t = await tab({ ready: UNDERSTOOD, dark: true }); await t.load(); await t.choose('[data-menu=level]', 'lab');
    for (const id of [...ID, 'sandbox', 'engine', 'about']) { await t.open(id); await pause(250); const text = await t.js("return document.querySelector('#content').innerText"); assert.doesNotMatch(text, /\b[a-z]+\.[a-z]+\.[a-z]+\b(?<!\.doi\.org)|NaN|undefined/, id); }
    await t.open('deficit'); await t.band(); await t.photo('dark-lab', true); await t.close();
  },
  async '375-pixel screens and 200 percent text do not overflow'() {
    const t = await tab({ ready: UNDERSTOOD, width: 375, height: 812 }); await t.load(); const more = [];
    for (const large of ['', '212%']) {
      await t.js(`document.documentElement.style.fontSize = '${large}'`);
      for (const id of ['', ...ID, 'sandbox', 'engine', 'about']) {
        await t.open(id); await pause(150);
        const [w, culprit] = await t.js("return [document.documentElement.scrollWidth, [...document.querySelectorAll('body *')].filter((e) => e.getBoundingClientRect().right > 376 && !e.closest('.scroll,svg')).slice(0, 3).map((e) => e.outerHTML.slice(0, 120))]");
        if (w > 376) more.push(`${id || 'home'} ${large}: ${w} px, ${culprit.slice(0, 2)}`);
        if (['', 'pause', 'sandbox'].includes(id)) await t.photo(`phone${large ? '-large' : ''}-${id || 'home'}`, true);
      }
    }
    assert.deepEqual(more, []); await t.close();
  },
  async 'from home to moving time with only the keyboard'() {
    const t = await tab({ ready: UNDERSTOOD }); await t.load();
    const focus = (sel) => t.js(`return document.activeElement.matches('${sel}')`);
    const tabTo = async (sel) => { for (let i = 0; i < 60; ++i) { if (await focus(sel)) return; await t.button('Tab', 'Tab', 9); } throw new Error('not reachable with Tab: ' + sel); };
    await tabTo('a[href="#/pause"]'); await t.button('Enter', 'Enter', 13); await t.to("document.querySelector('[data-guess]')");
    await tabTo('[data-guess="1"]'); await t.button('Enter', 'Enter', 13); await t.to("document.querySelector('#day')");
    await tabTo('#day'); await t.button('ArrowLeft', 'ArrowLeft', 37, 10);
    assert.equal(await t.js("return document.querySelector('#dayName').textContent"), 'Week 20');
    assert.ok(await focus('#day')); assert.equal(await t.js("return document.querySelector('#day').getAttribute('aria-valuetext')"), 'Week 20');
    await t.photo('keyboard'); await t.close();
  },
  async 'changing sliders quickly ends on the latest result'() {
    const t = await tab({ ready: UNDERSTOOD }); await t.load(); await t.open('sandbox');
    await t.js("const e = document.querySelector('#g-B-set'); for (let i = 0; i <= 60; ++i) { e.value = i % 31; e.dispatchEvent(new Event('input', { bubbles: true })); await new Promise((r) => setTimeout(r, 12)); } e.value = 20; e.dispatchEvent(new Event('input', { bubbles: true }));");
    await t.band(); const fast = await t.js("return document.querySelector('#value').innerText"); await pause(1500);
    assert.equal(await t.js("return document.querySelector('#value').innerText"), fast);
    const u = await tab({ ready: UNDERSTOOD }); await u.load(); await u.open('sandbox'); await u.offset('#g-B-set', 20); await pause(200); await u.band();
    assert.equal(await u.js("return document.querySelector('#value').innerText"), fast); await t.close(); await u.close();
  },
  async 'a branch from today keeps the past and survives a reload'() {
    const t = await tab({ ready: UNDERSTOOD }); await t.load(); await t.open('sandbox'); await t.offset('#g-B-set', 20); await t.offset('#day', 182);
    await t.js("document.querySelector('[data-split=\"1\"]').click()"); await t.offset('#g-C-set', 0); await pause(200); await t.band();
    const v = () => t.js("return [...document.querySelectorAll('#value b')].map((b) => b.textContent)");
    const middle = await v(); assert.equal(middle[1], middle[2]); await t.offset('#day', 364); const end = await v(); assert.notEqual(end[1], end[2]);
    await t.photo('branch', true); await pause(600); await t.load(); await t.open('sandbox'); await t.band(); assert.deepEqual(await v(), end);
    await t.js("location.hash = '#/about'"); await t.to("document.querySelector('[data-action=delete_]')"); await t.js("document.querySelector('[data-action=delete_]').click()");
    assert.equal(await t.js("return localStorage.getItem('forma-lab')"), null); assert.ok(await t.js("return document.querySelector('#deleteMessage').textContent.length > 10")); await t.close();
  },
  async 'leaving the range of the model explains itself instead of showing broken numbers'() {
    const t = await tab({ ready: UNDERSTOOD }); await t.load(); await t.choose('[data-menu=level]', 'lab'); await t.open('sandbox');
    for (const person of ['bima', 'sari', 'tono', 'wulan']) { await t.choose('#person', person); await t.choose('#length', 1820); for (const [k, v] of [['offset', -750], ['cardio', 300], ['sleep', 4.5]]) await t.offset('#g-B-' + k, v); await pause(200); await t.band(); const s = await t.js("return document.querySelector('#content').innerText"); assert.doesNotMatch(s, /NaN|undefined|Infinity/, person); assert.ok(await t.js("return document.querySelectorAll('.remark').length > 0"), person); }
    await t.photo('limit', true); await t.close();
  },
  async 'damaged or blocked storage still works'() {
    for (const ready of ["localStorage.setItem('forma-lab', '{broken');", "localStorage.setItem('forma-lab', JSON.stringify({ version: 1, motion: 'xx', theme: 3, level: null, opened: 'a', sandbox: { day: -5, branch: [] } }));", "Object.defineProperty(window, 'localStorage', { get() { throw new DOMException('blocked', 'SecurityError'); } });"]) {
      const t = await tab({ ready }); await t.load(); await t.js("document.querySelector('dialog button')?.click()"); await t.open('sandbox'); await t.band(); await t.open('pause'); await t.band(); await t.close();
    }
  },
  async 'the 3D gym opens, follows the scroll and the slider, and stays within its budget'() {
    const t = await tab({ ready: UNDERSTOOD + SPY }); await t.load(); await t.to("document.querySelector('.scene canvas.ready')", 30000);
    assert.equal(await t.js("return document.querySelectorAll('canvas.stage').length"), 1);
    const text = () => t.js("return document.querySelector('#homeNumber').textContent + document.querySelector('#homeMuscle').textContent");
    const before = await text(); await t.js("const e = document.querySelector('[data-home-day]'); e.value = 1820; e.dispatchEvent(new Event('input', { bubbles: true }))"); await pause(300); assert.notEqual(await text(), before);
    const i = await t.js("return window.STAGE.info()"); assert.ok(i.triangles > 50000 && i.triangles < 400000, 'triangles ' + i.triangles); assert.ok(i.calls < 350, 'draw calls ' + i.calls);
    await t.js("document.querySelector('[data-jump=team]').click()"); await t.to("window.STAGE.info().scroll > 4.8", 20000); assert.equal(await t.js("return document.activeElement.textContent"), 'This gym needs a team');
    await t.photo('team'); await t.open('twins'); await t.to("document.querySelector('#bodies canvas.ready')"); assert.equal(await t.js("return window.STAGE.info().mode"), 'compare');
    await t.js("location.hash = '#/'"); await t.to("document.querySelector('#scene canvas')"); await t.close();
  },
  async 'your own character changes the simulation, explains impossible bodies, survives a reload and can be deleted'() {
    const t = await tab({ ready: UNDERSTOOD, calm: true }); await t.load(); await t.to("document.querySelector('.scene canvas.ready')", 30000);
    const out = (k) => t.js(`return document.querySelector('[data-shows="${k}"]').textContent`), kept = () => t.js("return JSON.parse(localStorage.getItem('forma-lab')).character"); await t.js("location.hash = '#/character'"); await t.to("document.activeElement.textContent === 'Make your own character'");
    const waist = await out('waist'); await t.offset('#own-weight', 90); await t.offset('#own-fat', 25); await t.to(`document.querySelector('[data-shows="waist"]').textContent !== '${waist}'`); assert.equal(await t.js("return document.querySelector('#ownFrom').value"), 'own');
    await t.offset('#own-waist', 105); await pause(500); assert.equal(await out('waist'), '105 cm'); assert.match(await t.js("return document.querySelector('#ownVolume').textContent"), /simulation still uses 90 kg/); assert.equal((await kept()).girth.waist, 105);
    await t.offset('#own-weight', 41); await pause(500); assert.match(await t.js("return document.querySelector('#ownProblem').textContent"), /starts at 49 kg/); assert.ok(await t.js("return document.querySelector('[data-action=try]').disabled")); assert.equal((await kept()).spec.weight, 90);
    await t.offset('#own-weight', 90); await pause(500); assert.ok(await t.js("return document.querySelector('#ownProblem').hidden")); await t.photo('character');
    await t.load(); await t.to("document.querySelector('.scene canvas.ready')", 30000); await pause(400); assert.equal(await out('weight'), '90 kg'); assert.equal(await out('waist'), '105 cm');
    await t.js("document.querySelector('[data-action=try]').click()"); await t.to("document.querySelector('#person')"); assert.equal(await t.js("return document.querySelector('#person').value"), 'own'); await t.band(); await t.js("document.querySelector('[data-times=\"1\"]').click()"); assert.match(await t.js("return document.querySelector('#bodyNote').textContent"), /drawn at its real size/);
    await t.js("location.hash = '#/about'"); await t.to("document.querySelector('[data-action=delete_]')"); await t.js("document.querySelector('[data-action=delete_]').click()"); await pause(500); assert.equal(await t.js("return localStorage.getItem('forma-lab')"), null);
    await t.js("location.hash = '#/'"); await t.to("document.querySelector('#ownFrom')?.value === 'raka'"); await t.close();
  },
  async 'without WebGL the page keeps the flat barbell and every section'() {
    const t = await tab({ ready: UNDERSTOOD + "HTMLCanvasElement.prototype.getContext = ((f) => function (k, ...a) { return /webgl/.test(k) ? null : f.call(this, k, ...a); })(HTMLCanvasElement.prototype.getContext);", allow: /WebGL/ }); await t.load();
    await t.to("!document.querySelector('.journey.live') && document.querySelector('#flat svg')"); assert.equal(await t.js("return document.querySelectorAll('canvas').length"), 0); assert.equal(await t.js("return document.querySelectorAll('.step h1, .step h2').length"), 6);
    await t.photo('no-webgl', true); await t.open('twins'); await t.band(); assert.ok(await t.js("return document.querySelector('#bodies').hidden")); await t.close();
  },
  async 'reduced motion: the camera cuts between sections and nothing moves on its own'() {
    const t = await tab({ ready: UNDERSTOOD + SPY, calm: true }); await t.load(); await t.to("document.querySelector('.scene canvas.ready')", 30000); await pause(500);
    const frames = await t.js("let n = 0; const f = window.STAGE.canvas.getContext('webgl2'), d = f.drawElements; f.drawElements = function (...a) { n++; return d.apply(this, a); }; await new Promise((r) => setTimeout(r, 700)); return n"); assert.equal(frames, 0); await t.close();
  },
  async 'reduced motion: Play jumps to the end'() {
    const t = await tab({ ready: UNDERSTOOD, calm: true }); await t.load(); await t.open('twins'); await t.offset('#day', 0); assert.equal(await t.js("return document.querySelector('#dayName').textContent"), 'Start');
    await t.js("document.querySelector('.play').click()"); await pause(120); assert.equal(await t.js("return document.querySelector('#dayName').textContent"), 'Week 12'); await t.close();
  },
};
let failed = 0;
const result = (name, e, t0) => { if (e) failed++; console.log(e ? `FAILED  ${name}\n       ${String(e.message).slice(0, 700)}` : `passed  ${name}${t0 ? ` (${((Date.now() - t0) / 1000).toFixed(1)} secs)` : ''}`); };
const queue = Object.entries(test);
// Three tests at a time; each has its own browser storage.
await Promise.all([1, 2, 3].map(async () => { for (let u; (u = queue.shift());) { const t0 = Date.now(); try { await u[1](); result(u[0], null, t0); } catch (e) { result(u[0], e); } } }));
for (const [name, content] of [['no console errors during the whole run', error], ['no network requests during the whole run', outside.filter((u) => u !== 'about:blank')]]) result(name, content.length ? new Error(content.slice(0, 3).join('\n')) : null);
console.log(failed ? `${failed} failed` : 'all passed');
await send('Browser.close').catch(() => {}); await Promise.race([new Promise((r) => p.once('exit', r)), pause(4000)]);
try { rmSync(profile, { recursive: true, force: true, maxRetries: 5, retryDelay: 200 }); } catch { console.log('Temporary profile not deleted yet: ' + profile); }
process.exit(failed ? 1 : 0);
