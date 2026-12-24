// FORMA Lab screens. Lines are computed on the page (a few milliseconds); the 200-person bands come from background workers.
import { USUAL_PHASE, stepFor, METRIC, Engine, valueAt, pairedDifference, type Phase, type Track, type Metric, type Band } from './engine.ts';
import { readCharacter, readExperiment, branchDiff, branched, PERSON, SETTINGS, hundredPeople, SCENARIO, type Num, type Own, type Branch, type Experiment, type Scenario } from './scenario.ts';
import { drawLines, niceStep, escape, platesFor, stackDots, type Series } from './chart.ts';
import { deleteAll, restore, save } from './save.ts';
declare const DATA: any;
declare const createForma: () => Promise<any>;

const store = (() => { try { return window.localStorage; } catch { return null; } })();
let S = restore(store);
let engine: Engine;
const el = <T extends HTMLElement = HTMLElement>(id: string) => document.getElementById(id) as T;
const use = (change: Partial<typeof S>) => { S = { ...S, ...change }; save(store, S); };

// ---------- text and numbers ----------
const T = (k: string, content: Record<string, string | number> = {}): string => (DATA.text[k] ?? k).replace(/\{(\w+)\}/g, (_: string, v: string) => String(content[v] ?? `{${v}}`));
const H = (k: string, content: Record<string, string | number> = {}) => escape(T(k, content));
const num = (x: number, d = 1, mark = false): string => {
  if (!Number.isFinite(x)) return '–';
  const zero = Math.abs(x) < 0.5 * 10 ** -d;
  return new Intl.NumberFormat('en-US', { minimumFractionDigits: d, maximumFractionDigits: d, signDisplay: zero ? 'never' : mark ? 'always' : 'auto' }).format(zero ? 0 : x).replace('-', '−');
};
const numText = (a: Num, mark = false) => Object.fromEntries(Object.entries(a).map(([k, [x, d]]) => [k, num(x, d, mark)]));
const INFO: Record<string, { unit: string; d: number; min: number; zero?: boolean; maxY?: number; times?: number }> = {
  muscle: { unit: 'kg', d: 1, min: 1, zero: true }, fat: { unit: 'kg', d: 1, min: 3 }, lean: { unit: 'kg', d: 1, min: 2 }, scale: { unit: 'kg', d: 1, min: 2 },
  strength: { unit: 'kg', d: 0, min: 30 }, vo2: { unit: 'vo2', d: 1, min: 6 }, fatigue: { unit: 'scale', d: 0, min: 50, zero: true, maxY: 100, times: 100 },
  injury: { unit: 'percent', d: 0, min: 10, zero: true, maxY: 100, times: 100 }, hours: { unit: 'hours', d: 0, min: 10, zero: true }, intake: { unit: 'kcal', d: 0, min: 600 },
};
/** Short experiments produce small changes, so masses are written with two decimals. */
const decimals = (m: Metric) => (B && B.p.day <= 28 && ['muscle', 'lean', 'fat'].includes(m) ? 2 : INFO[m].d);
const shownMetrics = (): Metric[] => [...(['muscle', 'lean', 'fat', 'scale', 'strength'] as Metric[]), ...(S.level === 'simple' ? [] : (['vo2', 'fatigue', 'injury', 'hours'] as Metric[])), ...(S.level === 'lab' ? (['intake'] as Metric[]) : [])];
/** Name of a day, as detailed as the length of the experiment needs. */
function dayName(h: number, max: number, brief = false): string {
  if (h === 0) return T('time.start');
  if (max <= 28) return T('time.day', { n: h });
  if (max <= 364) return T('time.week', { n: Math.round(h / 7) });
  const month = Math.round((h / 364) * 12), t = Math.floor(month / 12), b2 = month % 12;
  if (!t) return brief ? T('time.mo', { n: b2 }) : T('time.month', { n: b2 });
  if (!b2) return brief ? T('time.yr', { n: t }) : T('time.year', { n: t });
  return brief ? num(t + b2 / 12, 1) : T('time.yrMo', { t, b: b2 });
}

// ---------- background workers: one per plan, only the latest request is computed ----------
const workerUrl = () => URL.createObjectURL(new Blob([el('core').textContent!, '\n', el('engine').textContent!, '\n', el('worker').textContent!], { type: 'text/javascript' }));
type Job = { serial: number; spec: any; phase: Phase[]; day: number; person: number; seed: number; done: (p: Band | null) => void };
class Pool {
  slot: { w: Worker; run: Job | null; wait: Job | null }[] = [];
  request(i: number, t: Job) {
    if (!this.slot[i]) {
      const s = { w: new Worker(workerUrl()), run: null as Job | null, wait: null as Job | null };
      const proceed = (p: Band | null) => { const length = s.run; s.run = null; if (s.wait) { const n = s.wait; s.wait = null; this.send(s, n); } length?.done(p); };
      s.w.onmessage = (e) => proceed(e.data.band ?? null);
      s.w.onerror = () => proceed(null);
      this.slot[i] = s;
    }
    const s = this.slot[i];
    if (s.run) s.wait = t; else this.send(s, t);
  }
  send(s: Pool['slot'][number], t: Job) { s.run = t; const { done: _, ...content } = t; s.w.postMessage(content); }
}
const pool = new Pool();

// ---------- the open experiment ----------
type Open = { scn: Scenario | null; p: Experiment; round: 'guess' | 'result'; guess: number; metric: Metric; day: number; edit: boolean; changed: boolean; track: Track[]; band: (Band | null)[]; person: string; actual: boolean };
let B: Open | null = null;
let serial = 0, pauseBand = 0, pauseWhy = 0, playing = 0;
const copy = <X,>(x: X): X => JSON.parse(JSON.stringify(x));
const branchColour = (h: string) => 'ABCD'.indexOf(h);
const branchName = (c: Branch) => (B?.scn && !B.changed ? T(`${B.scn.id}.n${c.letter.toLowerCase()}`) : c.name || T('edit.name', { h: c.letter }));
const plate = (h: string) => `<span class="plate-chip w${branchColour(h)}" aria-hidden="true">${h}</span>`;

function compute() {
  if (!B) return;
  const { p } = B, current = ++serial, person = 200;
  B.track = p.branch.map((c) => engine.track(p.spec, c.phase, p.day, undefined, p.seed));
  B.band = p.branch.map(() => null);
  clearTimeout(pauseBand);
  pauseBand = window.setTimeout(() => p.branch.forEach((c, i) => pool.request(i, { serial: current, spec: p.spec, phase: c.phase, day: p.day, person, seed: p.seed, done: (band) => { if (current !== serial || !B) return; B.band[i] = band; refresh(); } })), 150);
}
function open(id: string) {
  const scn = SCENARIO.find((s) => s.id === id) ?? null;
  const length = scn ? null : readExperiment(S.sandbox);
  const p = scn ? copy(scn.experiment) : length ?? { spec: draft.spec, day: 364, seed: 1, branch: [{ letter: 'A', name: '', phase: [{ ...USUAL_PHASE }] }, { letter: 'B', name: '', phase: [{ ...USUAL_PHASE }] }] };
  B = { scn, p: copy(p), round: scn ? 'guess' : 'result', guess: -1, metric: scn?.metric ?? 'muscle', day: scn?.dayOpen ?? p.day, edit: !scn, changed: !scn, track: [], band: [], person: '', actual: false };
  B.person = personOf(B.p.spec);
  if (scn && !S.opened.includes(id)) use({ opened: [...S.opened, id] });
  if (scn?.shape !== 'dot') compute(); else ++serial;
}
function markChange() { if (!B) return; B.changed = true; if (!B.scn) { clearTimeout(pauseSave); const p = copy(B.p); pauseSave = window.setTimeout(() => use({ sandbox: p }), 400); } }
let pauseSave = 0;

// ---------- screen parts ----------
const evidenceLabel = (l: string) => `<span class="label l${l}" title="${H('meaning.' + l)}">${H('label.' + l)}</span>`;
function sourceList(id: string[]): string {
  return id.map((s) => DATA.source[s]).filter(Boolean).map((s: any) => `<li><cite>${escape(s.title)}</cite><br>${escape(s.authors)} (${s.year}). ${escape(s.journal ?? '')}.${s.doi ? ` <a href="https://doi.org/${encodeURI(s.doi)}" target="_blank" rel="noopener noreferrer">doi:${escape(s.doi)}</a>` : ''}<br><b>${H('result.finding')}:</b> ${escape(s.finding)}. <b>${H('result.limitations')}:</b> ${escape(s.limitations)}.</li>`).join('');
}
function drawBarbell(kg: number): string {
  const HEIGHT: Record<number, number> = { 25: 150, 20: 150, 15: 150, 10: 150, 5: 84, 2.5: 66, 1.25: 54 }, THICK: Record<number, number> = { 25: 24, 20: 21, 15: 18, 10: 14, 5: 11, 2.5: 9, 1.25: 7 };
  const p = platesFor(kg);
  let s = '<svg class="barbell" viewBox="0 0 900 170" aria-hidden="true"><rect class="steel" x="20" y="80" width="860" height="10" rx="3"/><rect class="knurl" x="330" y="80" width="70" height="10"/><rect class="knurl" x="500" y="80" width="70" height="10"/>';
  for (const direction of [-1, 1]) {
    let x = 450 + direction * 215;
    s += `<rect class="collar" x="${x - 7}" y="66" width="14" height="38" rx="3"/>`;
    x += direction * 9;
    for (const q of p) { const w = THICK[q], h = HEIGHT[q]; s += `<rect class="p${String(q).replace('.', '_')}" x="${direction > 0 ? x : x - w}" y="${85 - h / 2}" width="${w - 2}" height="${h}" rx="4"/>`; x += direction * w; }
    s += `<rect class="collar" x="${direction > 0 ? x : x - 12}" y="72" width="12" height="26" rx="3"/>`;
  }
  return s + '</svg>';
}
function head() {
  const choose = (id: string, value: string, content: [string, string][]) => `<label>${H('menu.' + id)}<select data-menu="${id}">${content.map(([v, t]) => `<option value="${v}"${v === value ? ' selected' : ''}>${escape(t)}</option>`).join('')}</select></label>`;
  const wasOpen = document.querySelector<HTMLDetailsElement>('.settings')?.open;
  el('upper').innerHTML = `<a class="brand" href="#/">FORMA Lab</a><nav><details class="settings"${wasOpen ? ' open' : ''}><summary>${H('menu.settings')}</summary><div>${choose('level', S.level, [['simple', T('menu.simple')], ['coach', T('menu.coach')], ['lab', T('menu.lab')]])}${choose('theme', S.theme, [['system', T('menu.system')], ['light', T('menu.light')], ['dark', T('menu.dark')]])}${choose('motion', S.motion, [['system', T('menu.system')], ['full', T('menu.full')], ['reduced', T('menu.reduced')]])}</div></details><a href="#/engine">${H('menu.engine')}</a><a href="#/about">${H('menu.about')}</a></nav>`;
  document.documentElement.dataset.theme = S.theme;
  stage?.theme(isDark()); stage?.calm(isCalm());
}

// ---------- 3D stage ----------
const systemDark = matchMedia('(prefers-color-scheme: dark)'), systemCalm = matchMedia('(prefers-reduced-motion: reduce)');
const isDark = () => S.theme === 'dark' || (S.theme === 'system' && systemDark.matches);
const isCalm = () => S.motion === 'reduced' || (S.motion === 'system' && systemCalm.matches);
/** undefined = not tried yet, null = this browser has no usable WebGL and the page keeps its flat drawings. */
let stage: any;
function openStage() {
  if (stage !== undefined) return stage;
  stage = (globalThis as any).FormaStage?.openStage(isCalm()) ?? null;
  if (stage) { stage.theme(isDark()); stage.board(['Join the team']); stage.onError = () => { stage = null; route(false); }; }
  return stage;
}
const paramValue = (id: string): number => DATA.parameter.find((x: any) => x.id === id).value;
/** The body at one moment: growth of each muscle relative to its size on day one, and fat mass, all from the simulation. `times` enlarges the change for the eye only. */
function bodyLook(who: Pick<Own, 'spec' | 'girth'>, phase: Phase[], track: Track, day: number, seed = 1, times = 1) {
  const { spec } = who, h = Math.max(0, Math.min(day, track.end)), start = spec.weight * (1 - spec.fat) * paramValue(spec.sex ? 'muscle_lean_ratio_female' : 'muscle_lean_ratio_male'), fat0 = spec.weight * spec.fat;
  const kg = h > 0 ? engine.why(spec, phase, 0, h, seed).muscle : DATA.muscle.map(() => 0);
  return { growth: kg.map((x: number, i: number) => (times * x) / (start * DATA.muscle[i].share)), fatKg: Math.max(1, fat0 + times * (valueAt(track, h, 'fat') - fat0)), build: { female: spec.sex === 1, height: spec.height, weight: spec.weight, fat: spec.fat, girth: who.girth } };
}
const shapes = (): any => (globalThis as any).FormaStage;
/** How many times larger than the model predicts the change in shape is drawn. The page always says which one is on. */
let times = 3;
const timesButtons = () => `<div class="choices" role="group" aria-label="${H('shape.label')}">${[1, 3].map((n) => `<button data-times="${n}" aria-pressed="${times === n}">${H('shape.' + n)}</button>`).join('')}</div>`;
function refreshBodies() {
  if (!B || !stage || !el('bodies')) return;
  const { p } = B, css = getComputedStyle(document.documentElement), who = { spec: p.spec, girth: B.person === 'own' ? draft.girth : {} };
  const look = (n: number) => p.branch.map((c, i) => ({ ...bodyLook(who, c.phase, B!.track[i], B!.day, p.seed, n), colour: css.getPropertyValue('--w' + branchColour(c.letter)).trim(), letter: c.letter }));
  stage.compare(look(times));
  const gap = shapes().tapeGap(look(1));
  el('bodyTitle').textContent = T('body.title', { h: dayName(B.day, p.day).toLowerCase() });
  el('bodyNote').textContent = `${p.branch.length > 1 ? T('body.gap', { n: num(gap, 1) }) + ' ' : ''}${T(times > 1 ? 'shape.large' : 'shape.real')} ${T('body.note')}`;
}

// ---------- the character ----------
const LIMIT = { age: [18, 80], height: [145, 205], weight: [40, 180], fat: [6, 60] } as const, TAPE = ['chest', 'waist', 'hips', 'arm', 'thigh'] as const;
const preset = (k: string): Own => ({ spec: { ...PERSON[k] }, girth: {}, from: k });
/** What the controls show. A body the model cannot run stays here and is never simulated or stored. */
let draft: Own = readCharacter(S.character) ?? preset('raka');
const same = (a: unknown, b2: unknown) => JSON.stringify(a) === JSON.stringify(b2);
const personOf = (spec: Experiment['spec']): string => (draft.from === 'own' && same(spec, draft.spec) ? 'own' : Object.keys(PERSON).find((k) => same(PERSON[k], spec)) ?? '');
const fieldValue = (k: string) => (k === 'fat' ? Math.round(draft.spec.fat * 100) : (draft.spec as any)[k]);
const fieldText = (k: string, x: number) => T('own.' + k + '.value', { n: num(x, 0) });
const ownRow = (kind: string, k: string, min: number, max: number, value: number) => `<div class="row"><label for="own-${k}">${H('own.' + k)}</label><output data-shows="${k}">${escape(fieldText(kind === 'girth' ? 'girth' : k, value))}</output><input type="range" id="own-${k}" data-${kind}="${k}" min="${min}" max="${max}" step="1" value="${value}"></div>`;
const personOptions = (at: string) => `${at === 'own' || draft.from === 'own' ? `<option value="own"${at === 'own' ? ' selected' : ''}>${H('person.own')}</option>` : ''}${Object.keys(PERSON).map((k) => `<option value="${k}"${k === at ? ' selected' : ''}>${H('person.' + k)}</option>`).join('')}`;
function characterPanel(): string {
  return `<h2 tabindex="-1">${H('own.title')}</h2><p>${H('own.content')}</p><div class="pair"><label>${H('own.from')}<select id="ownFrom">${personOptions(draft.from)}</select></label><label>${H('own.sex')}<select id="ownSex">${[0, 1].map((x) => `<option value="${x}"${x === draft.spec.sex ? ' selected' : ''}>${H('own.sex.' + x)}</option>`).join('')}</select></label></div>
    <div class="own-grid">${(Object.keys(LIMIT) as (keyof typeof LIMIT)[]).map((k) => ownRow('own', k, LIMIT[k][0], LIMIT[k][1], fieldValue(k))).join('')}</div><p class="remark" id="ownProblem" role="alert" hidden></p>
    <details class="tape" id="ownTape"${innerWidth > 760 || tapeIsOpen ? ' open' : ''}><summary>${H('own.tape')}</summary><div class="own-grid">${TAPE.map((k) => ownRow('girth', k, 0, 1, 0)).join('')}</div><p class="note" id="ownVolume"></p><button class="plain" data-action="tape">${H('own.tape.reset')}</button></details>
    <div class="actions"><button data-action="try">${H('own.try')}</button></div><p class="note">${H('own.note')}</p>`;
}
let tapeIsOpen = false;
/** Why the model refuses a body, in words. */
function bodyProblem(s: Own['spec']): string {
  const bmi = s.weight / (s.height / 100) ** 2, low = paramValue(s.sex ? 'fat_min_female' : 'fat_min_male') + paramValue('start_fat_margin');
  if (bmi < paramValue('bmi_start_min')) return T('own.light', { h: s.height, w: num(Math.ceil(paramValue('bmi_start_min') * (s.height / 100) ** 2), 0) });
  if (bmi > paramValue('bmi_max')) return T('own.heavy', { h: s.height, w: num(Math.floor(paramValue('bmi_max') * (s.height / 100) ** 2), 0) });
  return s.fat < low ? T('own.lean', { n: num(100 * low, 0) }) : T('own.cannot');
}
function refreshCharacter() {
  if (!el('ownTape')) return;
  for (const k of Object.keys(LIMIT)) { const v = fieldValue(k), g = el<HTMLInputElement>('own-' + k), t = fieldText(k, v); g.value = String(v); g.setAttribute('aria-valuetext', t); document.querySelector(`[data-shows="${k}"]`)!.textContent = t; }
  el<HTMLSelectElement>('ownSex').value = String(draft.spec.sex); el('ownFrom').innerHTML = personOptions(draft.from);
  const problem = engine.track(draft.spec, HOME_PHASE, 14).end < 0; el('ownProblem').hidden = !problem; el('ownProblem').textContent = problem ? bodyProblem(draft.spec) : '';
  document.querySelector<HTMLButtonElement>('[data-action="try"]')!.disabled = problem;
  if (problem || !shapes()) { el('ownTape').hidden = !shapes(); return; }
  const w = { female: draft.spec.sex === 1, height: draft.spec.height, weight: draft.spec.weight, fat: draft.spec.fat }, auto = shapes().fitBuild(w).girth;
  for (const k of TAPE) {
    const min = Math.round(auto[k] * 0.75), max = Math.round(auto[k] * 1.25), g = el<HTMLInputElement>('own-' + k); if (draft.girth[k]) draft.girth[k] = Math.min(max, Math.max(min, draft.girth[k]!));
    const v = Math.round(draft.girth[k] ?? auto[k]), t = fieldText('girth', v); g.min = String(min); g.max = String(max); g.value = String(v); g.setAttribute('aria-valuetext', t); document.querySelector(`[data-shows="${k}"]`)!.textContent = t;
  }
  const set = Object.keys(draft.girth).length > 0, kg = shapes().fitBuild({ ...w, girth: draft.girth }).looksLikeKg;
  document.querySelector<HTMLButtonElement>('[data-action="tape"]')!.hidden = !set;
  el('ownVolume').textContent = set && Math.abs(kg / w.weight - 1) > 0.03 ? T('own.volume', { a: num(kg, 0), b: num(w.weight, 0) }) : T('own.tape.note');
  const now = readCharacter(draft)!; if (!same(now.spec, star.spec) || !homeTrack) homeTrack = engine.track(now.spec, HOME_PHASE, HOME_DAYS);
  star = now; clearTimeout(pauseOwn); pauseOwn = window.setTimeout(() => use({ character: now }), 300); refreshHome();
}
let star: Own = readCharacter(draft)!, pauseOwn = 0, frameOwn = 0;
const changeCharacter = () => { cancelAnimationFrame(frameOwn); frameOwn = requestAnimationFrame(refreshCharacter); };

// ---------- home ----------
const REPO = 'https://github.com/Dzakiudin/forma';
const HOME_DAYS = 1820, HOME_PHASE: Phase[] = [{ ...USUAL_PHASE, set: 12 }];
let homeTrack: Track | null = null, homeDay = 0, homePause = 0, editing = false, introRun = 0, introSeen = false;
const starName = () => (star.from === 'own' ? T('person.own') : T('person.' + star.from).split(',')[0]);
function homeScreen() {
  homeTrack ??= engine.track(star.spec, HOME_PHASE, HOME_DAYS);
  const slider = `<input class="time" type="range" data-home-day min="0" max="${HOME_DAYS}" step="7" value="${homeDay}" aria-label="${H('time.label')}">`, away = 'target="_blank" rel="noopener noreferrer"', known = S.opened.includes('hundred');
  el('content').innerHTML = `<div class="journey${stage !== null && 'WebGL2RenderingContext' in window ? ' live' : ''}" id="journey"><div class="scene" id="scene"><div class="flat" id="flat"></div></div><div class="steps">
    <section class="step hero"><div class="panel"><h1>${H('title.home')}</h1><p class="lead" id="homeLead"></p><div class="offset"><output id="homeNumber"></output>${slider}</div><p class="note" data-shape></p><p class="purpose">${H('home.purpose')} <a href="#team" data-jump="team">${H('home.purpose.link')}</a></p></div></section>
    <section class="step right" id="character"><div class="panel">${characterPanel()}</div></section>
    <section class="step"><div class="panel"><h2>${H('home.muscle.title')}</h2><p id="homeMuscle"></p><ul class="grown" id="homeGrown"></ul><p id="homeTape"></p>${slider}${timesButtons()}<p class="note"><span data-shape></span> ${H('home.shape.note')} ${H('home.muscle.note')}</p></div></section>
    <section class="step"><div class="panel"><h2>${H('home.hundred.title')}</h2><p id="homeHundred" role="status"></p>${known ? `<div class="choices" role="group"><button data-truth="0" aria-pressed="true">${H('hundred.measured')}</button><button data-truth="1" aria-pressed="false">${H('hundred.actual')}</button></div>` : ''}<a class="button${known ? ' secondary' : ''}" href="#/hundred">${H(known ? 'home.hundred.again' : 'home.hundred.link')}</a></div></section>
    <section class="step"><div class="panel"><h2>${H('home.choose')}</h2><ul class="question">${SCENARIO.map((s) => `<li><a href="#/${s.id}"><span class="q">${H(s.id + '.question')}</span><span class="note">${H(s.id + '.length')}${S.opened.includes(s.id) ? `, ${H('home.opened').toLowerCase()}` : ''}</span></a></li>`).join('')}</ul>
      <a class="own" href="#/sandbox"><b>${H('home.sandbox')}</b><span>${H('home.sandbox.content')}</span></a></div></section>
    <section class="step" id="team"><div class="panel"><h2 tabindex="-1">${H('home.team.title')}</h2><p>${H('home.team.1')}</p><p>${H('home.team.2')}</p><p>${H('home.team.list')}</p><ul class="roles">${['a', 'b', 'c', 'd'].map((x) => `<li>${H('home.team.' + x)}</li>`).join('')}</ul><div class="actions"><a class="button" href="${REPO}/discussions" ${away}>${H('home.team.join')}</a><a class="button secondary" href="${REPO}" ${away}>${H('home.team.source')}</a></div><p class="note">${H('home.team.dev')}</p></div></section></div></div>`;
  document.querySelectorAll<HTMLInputElement>('[data-home-day]').forEach((g) => { g.onpointerdown = stopIntro; g.oninput = () => { stopIntro(); homeDay = Number(g.value); refreshHome(); }; });
  refreshHome();
  // The text and the flat barbell are on screen first; the 3D gym takes about a second to build.
  requestAnimationFrame(() => setTimeout(() => {
    if (!el('journey')) return;
    if (openStage()) { stage.attach(el('scene'), 'home'); } else el('journey').classList.remove('live');
    refreshCharacter(); refreshHome(); refreshHomeHundred(false); journey(); intro();
  }));
}
function refreshHome() {
  const now = () => { const at = Math.min(homeDay, homeTrack!.end); return { at, kg: valueAt(homeTrack!, at, 'squat') }; }, time = dayName(homeDay, HOME_DAYS), t = T('home.num', { year: homeDay === 0 ? T('home.start') : time, kg: num(now().kg, 0) });
  el('homeNumber').textContent = t; el('homeLead').textContent = star.from === 'own' ? T('home.content.own') : T('home.content', { name: starName() });
  document.querySelectorAll<HTMLInputElement>('[data-home-day]').forEach((g) => { g.value = String(homeDay); g.setAttribute('aria-valuetext', t); g.style.setProperty('--content', String(homeDay / HOME_DAYS)); });
  if (!stage) el('flat').innerHTML = drawBarbell(now().kg);
  if (homePause) return;
  homePause = window.setTimeout(() => {
    homePause = 0; if (!el('homeGrown')) return;
    const { at, kg } = now();
    const look = (n: number, d = at) => bodyLook(star, HOME_PHASE, homeTrack!, d, 1, n);
    // While the character is being set up, the figure shows day one, which is what the controls describe.
    stage?.lifter(platesFor(editing ? valueAt(homeTrack!, 0, 'squat') : kg), look(times, editing ? 0 : at));
    el('homeMuscle').textContent = at < homeDay ? T('home.stopped', { time: duration(at) }) : homeDay ? T('home.muscle', { name: starName(), time: duration(homeDay), kg: num(valueAt(homeTrack!, at, 'muscle'), 1) }) : T('home.muscle.empty');
    if (shapes()) { const a = shapes().measure(look(1, 0)), z = shapes().measure(look(1)), cm = (k: string) => ({ ['a' + k]: num(a[k], 0), ['b' + k]: num(z[k], 0) }); el('homeTape').textContent = homeDay ? T('home.tape', { ...cm('arm'), ...cm('thigh'), ...cm('chest') }) : ''; }
    document.querySelectorAll('[data-shape]').forEach((q) => { q.textContent = stage ? T(times > 1 ? 'shape.large' : 'shape.real') : ''; });
    el('homeGrown').innerHTML = [1, 2, 3, 4, 5].map((y) => {
      const from = (y - 1) * 364, to = Math.min(at, y * 364), kg = to > from ? valueAt(homeTrack!, to, 'muscle') - valueAt(homeTrack!, from, 'muscle') : NaN;
      return `<li${to > from ? '' : ' class="ahead"'}><span>${H('time.year', { n: y })}</span><b>${num(kg, 1, true)}${to > from ? ' kg' : ''}</b></li>`;
    }).join('');
  }, 60);
}
/** Once per visit the slider runs from day one to year three, so the change is seen before anyone touches it. */
function intro() {
  if (introSeen || !stage || isCalm() || !el('journey') || el<HTMLDialogElement>('dialog').open) return;
  introSeen = true; const t0 = performance.now(), length = 4500;
  const step = (t: number) => { if (!el('journey')) return; const x = Math.min(1, Math.max(0, (t - t0 - 600) / length)); homeDay = Math.round((1092 * x * x * (3 - 2 * x)) / 7) * 7; refreshHome(); introRun = x < 1 ? requestAnimationFrame(step) : 0; };
  introRun = requestAnimationFrame(step);
}
const stopIntro = () => { introSeen = true; cancelAnimationFrame(introRun); introRun = 0; };
/** A length of time in words, such as "1 year and 3 months". */
function duration(day: number): string {
  if (day < 84) return T('for.week', { n: Math.round(day / 7) }).replace(/^1 weeks/, '1 week');
  const m = Math.round((day / 364) * 12), y = Math.floor(m / 12), r = m % 12, part = (n: number, k: string) => (n ? [T(`for.${k}${n === 1 ? '1' : ''}`, { n })] : []);
  return [...part(y, 'year'), ...part(r, 'month')].join(' and ');
}
let homePeople: { measured: number[]; actual: number[] } | null = null;
function refreshHomeHundred(actual: boolean) {
  homePeople ??= hundredPeople(engine, SCENARIO.find((s) => s.id === 'hundred')!.experiment);
  const v = actual ? homePeople.actual : homePeople.measured;
  el('homeHundred').textContent = actual ? `${T('hundred.minus', { n: v.filter((x) => x <= 0).length })}.` : T('home.hundred', { n: v.filter((x) => x <= 0).length });
  document.querySelectorAll<HTMLElement>('[data-truth]').forEach((q) => q.setAttribute('aria-pressed', String((q.dataset.truth === '1') === actual)));
  if (stage) { stage.hundred(homePeople.measured, homePeople.actual); stage.truth(actual); }
}
/** The camera follows the section in the middle of the window, and holds still while a section is being read. */
function journey() {
  if (!stage || !el('journey')) return;
  const middle = innerHeight / 2, at = [...document.querySelectorAll<HTMLElement>('.step')].map((s) => { const r = s.getBoundingClientRect(); return r.top + r.height / 2; });
  let i = 0; while (i < at.length - 1 && at[i + 1] <= middle) i++;
  const f = i === at.length - 1 ? 0 : Math.min(1, Math.max(0, ((middle - at[i]) / (at[i + 1] - at[i]) - 0.28) / 0.44));
  stage.scroll(isCalm() ? Math.round(i + f) : i + f);
  if ((Math.round(i + f) === 1) !== editing) { editing = !editing; refreshHome(); }
}

// ---------- experiment ----------
function experimentScreen() {
  const { scn, p } = B!;
  const heading = `<a class="back" href="#/">${H('general.back')}</a><h1>${scn ? H(scn.id + '.question') : H('sandbox.title')}</h1>${scn ? `<p class="lead">${H(scn.id + '.situation')}</p>` : ''}`;
  if (B!.round === 'guess') {
    el('content').innerHTML = `${heading}<section class="guess"><h2>${H('guess.question')}</h2>${[0, 1, 2].map((i) => `<button data-guess="${i}">${H(`${scn!.id}.t${i}`)}</button>`).join('')}<button class="plain" data-guess="-1">${H('guess.skip')}</button></section>`;
    return;
  }
  const dot = scn?.shape === 'dot';
  const body = dot
    ? `<section class="dot"><div class="choices" role="group"><button data-actual="0">${H('hundred.measured')}</button><button data-actual="1">${H('hundred.actual')}</button></div><div class="chart" id="dot"></div><p id="dotNote" role="status"></p><div class="actions"><button data-action="other">${H('hundred.other')}</button><span id="actions"></span></div></section>`
    : `<section class="desk"><div class="primary"><fieldset class="chip"><legend>${H('metric.choose')}</legend>${shownMetrics().map((m) => `<label><input type="radio" name="metric" value="${m}"${m === B!.metric ? ' checked' : ''}><span>${H('metric.' + m)}</span></label>`).join('')}</fieldset>
      <p class="note" id="metricNote"></p><div class="chart" id="chart"></div><div class="tip" id="tip" hidden></div>
      <div class="lanes" id="lanes"></div><div class="offset"><input class="time" type="range" id="day" min="0" max="${p.day}" step="${p.day <= 28 ? 1 : 7}" value="${B!.day}" aria-label="${H('time.label')}"><button class="play" data-action="play">${H('time.play')}</button><output id="dayName"></output></div><div id="guard"></div><div class="actions" id="actions"></div><div id="edit"></div></div>
      <aside><div class="bodies" id="bodies" hidden><h2 id="bodyTitle"></h2><div class="scene"></div>${timesButtons()}<p class="note" id="bodyNote"></p></div><div id="value"></div><div id="why"></div></aside></section>`;
  el('content').innerHTML = `<div class="start"><div>${heading}</div><div id="conclusion"></div></div>${body}<div id="all"></div><section class="certainty" id="certainty"></section>`;
  if (dot) refreshDot(); else { if (openStage()) { el('bodies').hidden = false; stage.attach(document.querySelector('#bodies .scene'), 'compare'); } editScreen(); refresh(); }
  refreshText();
}
function refreshText() {
  const { scn, p } = B!;
  const button = scn ? `${scn.shape ? '' : `<button class="${B!.edit ? 'secondary' : ''}" data-action="edit" aria-expanded="${B!.edit}">${H(B!.edit ? 'general.close' : 'result.change')}</button>`}<a class="button secondary" href="#/${SCENARIO[(SCENARIO.indexOf(scn) + 1) % SCENARIO.length].id}">${H('result.next')}</a>${B!.changed && !scn.shape ? `<button class="plain" data-action="reset">${H('edit.reset')}</button>` : ''}` : `<button class="plain" data-action="reset">${H('edit.reset')}</button>`;
  el('actions').innerHTML = button;
  if (!scn) { el('certainty').innerHTML = `<h2>${H('result.limit')}</h2><p>${H('result.band')}</p>`; return; }
  if (B!.changed && !scn.shape) el('conclusion').innerHTML = `<p class="note">${H('result.changed')}</p>`;
  else {
    const h = scn.answer(B!.track, engine, p), a = numText(h.num, scn.id === 'deficit'), key = scn.id === 'deficit' && h.correct !== 1 ? 'deficit.conclusion.other' : scn.id + '.conclusion';
    const t = B!.guess < 0 ? '' : `<p class="guess-line">${H(B!.guess === h.correct ? 'guess.match' : 'guess.diff', { t: T(`${scn.id}.t${B!.guess}`), b: T(`${scn.id}.t${h.correct}`) })}</p>`;
    el('conclusion').innerHTML = `${t}<p class="large">${H(key, a)}</p><p class="detail">${H(scn.id + '.detail', a)}</p>`;
  }
  const [x, y] = B!.band, s = !scn.shape && !B!.changed && x && y ? pairedDifference(x, y, B!.day, B!.metric) : null, i = INFO[B!.metric];
  el('certainty').innerHTML = `<h2>${H('result.limit')}</h2><p>${H(scn.id + '.limit')}</p>${s && i ? `<p>${H('result.eight', { a: num(s[0] * (i.times ?? 1), Math.max(1, decimals(B!.metric)), true), b: num(s[2] * (i.times ?? 1), Math.max(1, decimals(B!.metric)), true), unit: T('unit.' + i.unit) })}</p>` : ''}${scn.shape ? '' : `<p>${H('result.band')}</p>`}<details><summary>${H('result.source')}</summary><ul class="source">${sourceList(scn.source)}</ul></details>`;
}
function series(m: Metric): Series[] {
  const k = INFO[m].times ?? 1, i = METRIC.indexOf(m);
  return B!.p.branch.map((c, n) => {
    const j = B!.track[n], q = B!.band[n], row = j.data.length / METRIC.length, take = (d: Float64Array) => Array.from({ length: row }, (_, r) => d[r * METRIC.length + i] * k);
    return { letter: c.letter, colour: branchColour(c.letter), x: Array.from({ length: row }, (_, r) => r * j.step), y: take(j.data), lo: q ? take(q.p10) : undefined, hi: q ? take(q.p90) : undefined };
  });
}
function line(m: Metric, width: number, height: number): string {
  const i = INFO[m], max = B!.p.day;
  const s = series(m), range = Math.max(i.min, ...s.flatMap((x) => x.y).filter(Number.isFinite).map(Math.abs));
  return drawLines({ width, height, series: s, day: B!.day, max, minRange: i.min, zero: !!i.zero, maxY: i.maxY, unit: T('unit.' + i.unit), title: `${T('metric.' + m)}, ${T('unit.' + i.unit)}`, num: (x) => num(x, niceStep(range, 5) < 1 || (!i.zero && i.min <= 3 && Math.abs(x % 1) > 0.01) ? 1 : 0), time: (h) => dayName(h, max, true) });
}
/** Redraws everything that depends on the day and the results. A control being dragged is not rebuilt. */
function refresh() {
  if (!B || !el('chart')) return;
  const { p } = B, i = INFO[B.metric], k = i.times ?? 1, sat = T('unit.' + i.unit), holder = el('chart');
  el('metricNote').textContent = `${T('note.' + B.metric)}, ${sat}.`;
  holder.innerHTML = line(B.metric, Math.max(260, holder.clientWidth), holder.clientWidth < 520 ? 260 : 340);
  const g = el<HTMLInputElement>('day'), name = dayName(B.day, p.day);
  g.value = String(B.day); g.style.setProperty('--content', String(B.day / p.day)); g.setAttribute('aria-valuetext', name); el('dayName').textContent = name;
  el('lanes').innerHTML = lanes();
  const r = Math.round(B.day / B.track[0].step) * METRIC.length + METRIC.indexOf(B.metric);
  el('value').innerHTML = `<h2>${H('result.at', { h: name.toLowerCase() })}</h2><ul class="value">${p.branch.map((c, n) => {
    const x = valueAt(B!.track[n], B!.day, B!.metric) * k, a = valueAt(B!.track[n], 0, B!.metric) * k, q = B!.band[n];
    return `<li>${plate(c.letter)}<span class="name">${escape(branchName(c))}</span><b>${num(x, decimals(B!.metric))} ${escape(sat)}</b><small>${i.zero ? '' : `${num(x - a, decimals(B!.metric), true)} ${H('result.since')}. `}${q && Number.isFinite(q.p10[r]) ? H('result.range', { a: num(q.p10[r] * k, decimals(B!.metric)), b: num(q.p90[r] * k, decimals(B!.metric)) }) : q ? '' : H('general.computing')}</small></li>`;
  }).join('')}</ul>`;
  const remark: string[] = [];
  p.branch.forEach((c, n) => {
    const j = B!.track[n], hold = valueAt(j, Math.max(0, Math.min(B!.day, j.end)), 'held');
    if (hold > 0) remark.push(T('guard.held', { h: c.letter, n: num(hold, 0) }));
    if (j.end < p.day) remark.push(T('guard.stopped', { h: c.letter, day: dayName(Math.max(0, j.end), p.day).toLowerCase() }));
  });
  if (B.day > 150 && p.branch.some((c) => c.phase.some((x) => x.set > 0))) remark.push(T('guard.length'));
  if (p.spec.fat < (p.spec.sex ? 0.27 : 0.18) && p.branch.some((c) => c.phase.some((x) => x.offset < 0))) remark.push(T('guard.thin'));
  el('guard').innerHTML = remark.map((x) => `<p class="remark">${escape(x)}</p>`).join('');
  if (S.level !== 'simple') {
    const s = el('all'), column = s.clientWidth < 560 ? 1 : s.clientWidth < 900 ? 2 : 3, l = Math.floor((s.clientWidth - (column - 1) * 28) / column);
    s.innerHTML = `<h2>${H('result.all')}</h2><div class="small" style="grid-template-columns:repeat(${column},1fr)">${shownMetrics().map((m) => `<figure><figcaption>${H('metric.' + m)}, ${H('unit.' + INFO[m].unit)}</figcaption>${line(m, l, 190)}</figure>`).join('')}</div><p class="note">${H('note.none')}</p>${table()}`;
  } else el('all').innerHTML = table();
  clearTimeout(pauseWhy); pauseWhy = window.setTimeout(() => { refreshWhy(); refreshBodies(); }, p.day > 400 ? 120 : 0);
}
let tableIsOpen = false;
function table(): string {
  const { p } = B!, m = B!.metric, i = INFO[m], k = i.times ?? 1, l = stepFor(p.day), n = Math.min(8, p.day), day = [...new Set(Array.from({ length: n + 1 }, (_, q) => Math.round((q * p.day) / n / Math.max(l, p.day > 28 ? 7 : 1)) * Math.max(l, p.day > 28 ? 7 : 1)))].filter((h) => h <= p.day);
  return `<details class="table"${tableIsOpen ? ' open' : ''}><summary>${H('result.table')}</summary><div class="scroll"><table><caption>${H('metric.' + m)}, ${H('unit.' + i.unit)}</caption><thead><tr><th></th>${p.branch.map((c) => `<th scope="col">${c.letter}. ${escape(branchName(c))}</th>`).join('')}</tr></thead><tbody>${day.map((h) => `<tr><th scope="row">${escape(dayName(h, p.day))}</th>${p.branch.map((_, c) => {
    const q = B!.band[c], r = Math.round(h / l) * METRIC.length + METRIC.indexOf(m);
    return `<td>${num(valueAt(B!.track[c], h, m) * k, decimals(B!.metric))}${q && Number.isFinite(q.p10[r]) ? ` <small>(${num(q.p10[r] * k, decimals(B!.metric))}–${num(q.p90[r] * k, decimals(B!.metric))})</small>` : ''}</td>`;
  }).join('')}</tr>`).join('')}</tbody></table></div></details>`;
}
function settingText(k: string, x: number): string {
  if (k === 'set') return x > 0 ? T('time.set', { n: num(x, 0) }) : T('time.off');
  if (k === 'offset') return x > 625 ? T('edit.offset.other') : T('edit.offset.' + Math.max(-750, Math.round(x / 250) * 250 || 0));
  if (k === 'protein') return T(x < 1.2 ? 'edit.protein.short_' : x <= 1.8 ? 'edit.protein.enough' : 'edit.protein.more');
  if (k === 'sleep') return x > 0 ? T('edit.sleep.value', { n: num(x, 1) }) : T('edit.sleep.0');
  if (k === 'cardio') return x > 0 ? T('edit.cardio.value', { n: num(x, 0) }) : T('edit.cardio.zero');
  return `${num(x * 100, 0)}%`;
}
/** Each branch's plan as blocks above the time barbell; only what differs is written out. */
function lanes(): string {
  const { p } = B!, all = p.branch.flatMap((c) => c.phase), diff = SETTINGS.filter((k) => all.some((x) => x[k] !== all[0][k])), write = diff.length ? diff : (['set'] as const);
  return p.branch.map((c) => `<div class="one">${plate(c.letter)}<div class="blocks">${c.phase.filter((x) => x.begin < p.day).map((x, i, v) => {
    const content = write.map((k) => settingText(k, x[k])).join(', '), l = ((v[i + 1]?.begin ?? p.day) - x.begin) / p.day;
    return `<span class="w${branchColour(c.letter)}${x.set === 0 ? ' empty' : ''}" style="flex:${l} 1 0" title="${escape(content)}">${l > 0.12 ? escape(content) : ''}</span>`;
  }).join('')}</div></div>`).join('');
}

// ---------- Why? ----------
const openWhy = new Set<string>();
function refreshWhy() {
  if (!B || !el('why')) return;
  const { p, metric, day } = B, from = metric === 'scale' && p.day <= 28 ? Math.max(0, day - 1) : 0;
  const title = `<h2>${H('why.title')}</h2>`;
  if (day === 0) { el('why').innerHTML = `${title}<p class="note">${H('why.empty')}</p>`; return; }
  const w = p.branch.map((c) => engine.why(p.spec, c.phase, from, day, p.seed)), idx = (id: string) => DATA.mechanism.findIndex((m: any) => m.id === id);
  type Row = { mech: string; name: string; value: number[] };
  const fromMech = (...id: string[]): Row[] => id.map((x) => ({ mech: x, name: T('mech.' + x), value: w.map((v) => v.mechanism[idx(x)]) }));
  let row: Row[] = [], d = 2, sat = 'kg', remark = '';
  if (metric === 'scale') row = fromMech('energy_fat', 'energy_lean', 'hypertrophy', 'muscle_loss', 'glycogen_water', 'gut_content', 'fluid', 'scale_error');
  else if (metric === 'fat') row = fromMech('energy_fat');
  else if (metric === 'lean') row = fromMech('energy_lean', 'hypertrophy', 'muscle_loss');
  else if (metric === 'muscle') row = fromMech('hypertrophy', 'muscle_loss');
  else if (metric === 'vo2') { row = fromMech('vo2max_up', 'vo2max_down'); sat = 'L/min'; }
  else if (metric === 'strength') {
    // 1RM = base x size x (1 + skill); the difference is split by the logarithm of each factor.
    const split = w.map((v) => v.lift.slice(0, 3).reduce((t, g) => { const l = Math.log(g.rmEnd / g.rmStart), s = Math.log((1 + g.skillEnd) / (1 + g.skillStart)), diff = g.rmEnd - g.rmStart, a = Math.abs(l) < 1e-9 ? 0 : (diff * s) / l; return [t[0] + a, t[1] + diff - a]; }, [0, 0]));
    row = [{ mech: 'skill', name: T('why.skilled'), value: split.map((x) => x[0]) }, { mech: 'hypertrophy', name: T('why.large'), value: split.map((x) => x[1]) }]; d = 0; remark = T('why.combine');
  } else { el('why').innerHTML = `${title}<p class="note">${H('why.other')}</p>`; return; }
  row = row.filter((b2) => b2.value.some((x) => Math.abs(x) >= 0.5 * 10 ** -d));
  const max = Math.max(1e-9, ...row.flatMap((b2) => b2.value.map(Math.abs)));
  const content = (n: number[]) => p.branch.map((c, i) => `<div class="measure">${plate(c.letter)}<span class="gauge"><i class="w${branchColour(c.letter)}" style="${n[i] < 0 ? 'right' : 'left'}:50%;width:${(50 * Math.abs(n[i])) / max}%"></i></span><span class="n">${num(n[i], d, true)} ${sat}</span></div>`).join('');
  const muscle = metric === 'muscle' ? (() => {
    const mean = DATA.muscle.map((o: any, i: number) => ({ name: o.name, x: w.map((v) => v.muscle[i]) })).sort((x: any, y: any) => Math.max(...y.x.map(Math.abs)) - Math.max(...x.x.map(Math.abs))).slice(0, S.level === 'simple' ? 4 : 8);
    return `<h3>${H('why.muscle')}, kg</h3><div class="scroll"><table class="by-muscle"><thead><tr><th></th>${p.branch.map((c) => `<th scope="col">${c.letter}</th>`).join('')}</tr></thead><tbody>${mean.map((r: any) => `<tr><th scope="row">${escape(r.name)}</th>${r.x.map((x: number) => `<td>${num(x, 2, true)}</td>`).join('')}</tr>`).join('')}</tbody></table></div>`;
  })() : '';
  el('why').innerHTML = `${title}<p class="note">${H('why.range', { a: dayName(from, p.day).toLowerCase(), b: dayName(day, p.day).toLowerCase() })}</p>${row.map((r) => {
    const m = DATA.mechanism[idx(r.mech)], source = sourceList(m.source);
    return `<details class="reason" data-mech="${r.mech}"${openWhy.has(r.mech) ? ' open' : ''}><summary><span class="name">${escape(r.name)}</span>${evidenceLabel(m.label)}${content(r.value)}</summary><p>${escape(m.explanation)} ${H('meaning.' + m.label)}</p>${source ? `<h3>${H('why.source')}</h3><ul class="source">${source}</ul>` : `<p>${H('why.noSource', { reason: m.reason })}</p>`}</details>`;
  }).join('')}${remark ? `<p class="note">${escape(remark)}</p>` : ''}${muscle}`;
}

// ---------- editing plans ----------
const currentPhase = (c: Branch) => c.phase.filter((x) => x.begin <= Math.min(B!.day, B!.p.day - 1)).at(-1)!;
const SLIDERS: Record<string, [number, number, number]> = { set: [0, 30, 1], offset: [-750, 500, 250], sleep: [4.5, 9, 0.5], protein: [0.8, 2.4, 0.2], cardio: [0, 300, 15], load: [0.4, 0.95, 0.05], carb: [0.1, 0.7, 0.05], intensity: [0.5, 0.95, 0.05] };
function settingValueText(k: string, x: number): string {
  if (k === 'set') return x > 0 ? T('edit.set.value', { n: num(x, 0) }) : T('edit.set.zero');
  if (k === 'offset') return settingText(k, x) + (S.level === 'lab' && x ? ` (${num(x, 0, true)} ${T('unit.kcal')})` : '');
  if (k === 'protein' && S.level !== 'simple') return T('edit.protein.value', { n: num(x, 1) });
  return settingText(k, x);
}
function editScreen() {
  const w = el('edit');
  if (!B!.edit) { w.innerHTML = ''; return; }
  const { p } = B!, key = ['set', 'offset', 'sleep', ...(S.level === 'simple' ? [] : ['protein', 'cardio']), ...(S.level === 'lab' ? ['load', 'carb', 'intensity'] : [])];
  const length = [...new Set([84, 168, 364, 1092, 1820, p.day])].sort((x, y) => x - y);
  w.innerHTML = `<section class="edit"><div class="upper"><label>${H('person.title')}<select id="person">${B!.person ? '' : `<option value="" selected>${p.spec.age}, ${num(p.spec.weight, 0)} kg</option>`}${personOptions(B!.person)}</select></label><label>${H('edit.length')}<select id="length">${length.map((h) => `<option value="${h}"${h === p.day ? ' selected' : ''}>${H('edit.length.' + h)}</option>`).join('')}</select></label><p class="note">${H('person.content', { t: p.spec.height, b: p.spec.weight, f: num(100 * p.spec.fat, 0) })} <a href="#/character">${H('own.link')}</a></p></div>
    <p id="diff" role="status"></p><div class="plan">${p.branch.map((c, n) => {
      const x = currentPhase(c);
      return `<fieldset data-branch="${n}"><legend>${plate(c.letter)} ${escape(branchName(c))}</legend><p class="note" data-applies></p>${key.map((k) => { const [a, z, l] = SLIDERS[k], v = k === 'sleep' && !(x.sleep > 0) ? 8 : (x as any)[k], id = `g-${c.letter}-${k}`; return `<div class="row"><label for="${id}">${H('edit.' + k)}</label><output data-value="${k}">${escape(settingValueText(k, (x as any)[k]))}</output><input type="range" id="${id}" data-edit="${k}" min="${a}" max="${z}" step="${l}" value="${v}" aria-valuetext="${escape(settingValueText(k, (x as any)[k]))}"></div>`; }).join('')}
      <div class="foot">${p.branch.length < 4 ? `<button class="secondary" data-clone="${n}">${H('edit.add', { h: c.letter })}</button><button class="secondary" data-split="${n}">${H('time.branch')}</button>` : ''}${p.branch.length > 1 ? `<button class="plain" data-remove="${n}">${H('edit.delete_', { h: c.letter })}</button>` : ''}</div></fieldset>`;
    }).join('')}</div></section>`;
  refreshEdit();
}
function refreshEdit() {
  if (!B!.edit || !el('diff')) return;
  const { p } = B!, a = p.branch[0], other = p.branch.slice(1).map((c) => [c.letter, branchDiff(a, c)] as const), name = (k: string[]) => k.map((x) => T('edit.' + x).toLowerCase()).join(', ');
  const many = other.find(([, k]) => k.length > 1), one = other.length === 1 && other[0][1].length === 1;
  el('diff').textContent = many ? T('edit.many', { h: many[0], x: name(many[1]) }) : one ? T('edit.one', { x: name(other[0][1]) }).replace(/\bB\b/, other[0][0]).replace(/\bA\b/, a.letter) : other.length && other.every(([, k]) => !k.length) ? T('edit.same') : '';
  document.querySelectorAll<HTMLElement>('[data-branch]').forEach((q) => {
    const c = p.branch[Number(q.dataset.branch)], x = currentPhase(c), end = c.phase[c.phase.indexOf(x) + 1]?.begin ?? p.day;
    q.querySelector('[data-applies]')!.textContent = c.phase.length > 1 ? T('edit.to', { a: dayName(x.begin, p.day).toLowerCase(), b: dayName(end, p.day).toLowerCase() }) : '';
    q.querySelectorAll<HTMLInputElement>('[data-edit]').forEach((g) => { const k = g.dataset.edit!, v = (x as any)[k], t = settingValueText(k, v); if (document.activeElement !== g) g.value = String(k === 'sleep' && !(v > 0) ? 8 : v); g.setAttribute('aria-valuetext', t); q.querySelector(`[data-value="${k}"]`)!.textContent = t; });
  });
}
function changeDay(h: number) { if (!B) return; const l = B.p.day <= 28 ? 1 : 7; B.day = Math.min(B.p.day, Math.max(0, Math.round(h / l) * l)); refresh(); refreshEdit(); }
function stopPlay() { if (playing) cancelAnimationFrame(playing); playing = 0; const t = document.querySelector('.play'); if (t) t.textContent = T('time.play'); }
function play() {
  if (playing) { stopPlay(); return; }
  const begin = B!.day >= B!.p.day ? 0 : B!.day, length = isCalm() ? 0 : 5000 * (1 - begin / B!.p.day), t0 = performance.now();
  document.querySelector('.play')!.textContent = T('time.pause');
  const step = (t: number) => { const x = length ? Math.min(1, (t - t0) / length) : 1; changeDay(begin + (B!.p.day - begin) * x); if (x < 1) playing = requestAnimationFrame(step); else { stopPlay(); refreshText(); } };
  playing = requestAnimationFrame(step);
}

// ---------- 100 people ----------
function refreshDot() {
  const { p } = B!, w = el('dot'), width = Math.max(280, w.clientWidth), height = 300, h = hundredPeople(engine, p), v = B!.actual ? h.actual : h.measured;
  const lo = Math.floor(Math.min(...h.measured, -4)) - 1, hi = Math.ceil(Math.max(...h.measured, ...h.actual)) + 1, sx = (x: number) => 12 + ((x - lo) / (hi - lo)) * (width - 24), base = height - 34;
  const place = stackDots(v), stack = Math.max(...stackDots(h.measured).map((x) => x.order), ...stackDots(h.actual).map((x) => x.order)) + 1;
  const r = Math.min(11, (width - 24) / (hi - lo) / 2 - 0.6, ((base - 24) / stack - 1.2) / 2);
  if (!w.querySelector('svg') || w.dataset.key !== `${width}/${p.seed}`) {
    w.dataset.key = `${width}/${p.seed}`;
    let s = `<svg width="${width}" height="${height}" viewBox="0 0 ${width} ${height}" role="img" aria-label="${H('hundred.axis')}"><line class="grid" x1="0" x2="${width}" y1="${base + 2}" y2="${base + 2}"/><line class="ref" x1="${sx(0)}" x2="${sx(0)}" y1="18" y2="${base + 2}"/><text class="axis" x="${sx(0)}" y="12" text-anchor="middle">${H('hundred.zero')}</text>`;
    for (let t = Math.ceil(lo / 5) * 5; t <= hi; t += 5) s += `<text class="axis" x="${sx(t)}" y="${height - 14}" text-anchor="middle">${num(t, 0)}</text>`;
    w.innerHTML = s + h.measured.map((x, i) => `<circle r="${r}" data-person="${i}"><title>${H('hundred.measured')}: ${num(x)}%. ${H('hundred.actual')}: ${num(h.actual[i])}%</title></circle>`).join('') + '</svg>';
  }
  w.querySelectorAll<SVGCircleElement>('circle').forEach((c, i) => { c.style.transform = `translate(${sx(place[i].box + 0.5)}px, ${base - r - place[i].order * (2 * r + 1.2)}px)`; c.classList.toggle('zero', v[i] <= 0); });
  document.querySelectorAll<HTMLElement>('[data-actual]').forEach((q) => q.setAttribute('aria-pressed', String((q.dataset.actual === '1') === B!.actual)));
  el('dotNote').textContent = `${T('hundred.minus', { n: v.filter((x) => x <= 0).length })}. ${T('hundred.axis')}.`;
}

// ---------- engine and about ----------
function engineScreen() {
  const n = (l: string) => DATA.parameter.filter((x: any) => x.label === l).length;
  el('content').innerHTML = `<a class="back" href="#/">${H('general.back')}</a><h1>${H('engine.title')}</h1><p class="lead">${H('engine.content', { n: DATA.parameter.length, b: n('Evidence'), e: n('Estimate'), a: n('Assumption'), p: n('Simplification') })}</p><div class="filter"><label>${H('engine.search')}<input type="search" id="search" autocomplete="off"></label><label>${H('engine.label')}<select id="filterLabel"><option value="">${H('engine.all')}</option>${['Evidence', 'Estimate', 'Assumption', 'Simplification'].map((l) => `<option value="${l}">${H('label.' + l)}</option>`).join('')}</select></label></div><ul class="parameter" id="list"></ul>`;
  const show = () => {
    const q = el<HTMLInputElement>('search').value.trim().toLowerCase(), l = el<HTMLSelectElement>('filterLabel').value;
    const v = DATA.parameter.filter((x: any) => (!l || x.label === l) && `${x.id.replace(/_/g, ' ')} ${x.group} ${x.reason} ${x.source.join(' ')}`.toLowerCase().includes(q));
    const f2 = (x: number) => new Intl.NumberFormat('en-US', { maximumSignificantDigits: 5 }).format(x);
    el('list').innerHTML = v.map((x: any) => `<li><details><summary><span class="name">${escape(x.id.replace(/_/g, ' '))}</span><b>${f2(x.value)}${x.unit === '1' ? '' : ' ' + escape(x.unit)}</b>${evidenceLabel(x.label)}<span class="scale" role="img" aria-label="${H('engine.limit', { a: f2(x.min), b: f2(x.max) })}"><i style="left:${(100 * (x.value - x.min)) / (x.max - x.min || 1)}%"></i></span></summary><p>${H('engine.limit', { a: f2(x.min), b: f2(x.max) })}. ${escape(x.reason)}</p>${x.source.length ? `<ul class="source">${sourceList(x.source)}</ul>` : ''}</details></li>`).join('') || `<li class="note">${H('engine.empty')}</li>`;
  };
  el('search').oninput = show; el('filterLabel').onchange = show; show();
}
function aboutScreen(message = '') {
  const s = [engine.fingerprint(0), engine.fingerprint(1)], match = s[0] === DATA.fingerprint[0] && s[1] === DATA.fingerprint[1];
  el('content').innerHTML = `<a class="back" href="#/">${H('general.back')}</a><h1>${H('about.title')}</h1><div class="reading"><p>${H('understood.content')}</p><p>${H('about.healthy')}</p><h2>${H('about.project')}</h2><p>${H('about.project.content')} <a href="${REPO}" target="_blank" rel="noopener noreferrer">${H('home.team.join')}</a></p><h2>${H('about.privacy')}</h2><p>${H('about.privacy.content')}</p><button class="secondary" data-action="delete_">${H('about.delete_')}</button><p role="status" id="deleteMessage">${escape(message)}</p><h2>${H('about.label')}</h2><dl>${['Evidence', 'Estimate', 'Assumption', 'Simplification'].map((l) => `<dt>${evidenceLabel(l)}</dt><dd>${H('meaning.' + l)}</dd>`).join('')}</dl><h2>${H('about.licence')}</h2><p>${H('about.licence.content')}</p><details><summary>${H('about.licence.text')}</summary><pre class="licence">${escape(DATA.licence)}</pre></details><p class="note" id="fingerprint" data-match="${match}">${H('about.version', { v: DATA.version, h: s[0], match: T(match ? 'about.match' : 'about.mismatch') })}</p></div>`;
}

// ---------- routing and events ----------
function route(move = true) {
  stopPlay(); el('tip')?.setAttribute('hidden', '');
  const id = location.hash.replace(/^#\/?/, '');
  head();
  if (id === 'engine' || id === 'about') { B = null; ++serial; id === 'engine' ? engineScreen() : aboutScreen(); }
  else if (id === 'sandbox' || SCENARIO.some((s) => s.id === id)) { if (move || !B) open(id); experimentScreen(); }
  else { B = null; ++serial; editing = false; homeScreen(); }
  el('content').classList.toggle('home', !B && !!el('journey'));
  document.title = el('content').querySelector('h1')!.textContent + ' | FORMA Lab';
  if (move) { scrollTo(0, 0); el('content').focus({ preventScroll: true }); }
  if (move && id === 'character') { const to = el('character'); to.scrollIntoView({ block: 'center' }); to.querySelector<HTMLElement>('h2')!.focus({ preventScroll: true }); }
}
function click(e: Event) {
  const jump = (e.target as HTMLElement).closest<HTMLElement>('[data-jump]');
  if (jump) { e.preventDefault(); const to = el(jump.dataset.jump!); to.scrollIntoView({ behavior: isCalm() ? 'auto' : 'smooth', block: 'center' }); to.querySelector<HTMLElement>('h2')!.focus({ preventScroll: true }); return; }
  const t = (e.target as HTMLElement).closest<HTMLElement>('button');
  if (!t) return;
  const d = t.dataset;
  if (d.truth !== undefined) { refreshHomeHundred(d.truth === '1'); return; }
  if (d.times !== undefined) { times = Number(d.times); document.querySelectorAll<HTMLElement>('[data-times]').forEach((q) => q.setAttribute('aria-pressed', String(q.dataset.times === d.times))); B ? refreshBodies() : refreshHome(); return; }
  if (d.action === 'tape') { draft.girth = {}; refreshCharacter(); el('own-chest').focus(); return; }
  if (d.action === 'try') { const p = readExperiment(S.sandbox) ?? copy(SCENARIO[0].experiment); use({ sandbox: { ...p, spec: star.spec }, character: star }); location.hash = '#/sandbox'; return; }
  if (d.guess !== undefined) { B!.guess = Number(d.guess); B!.round = 'result'; experimentScreen(); el('conclusion').scrollIntoView({ block: 'nearest' }); return; }
  if (d.actual !== undefined) { B!.actual = d.actual === '1'; refreshDot(); return; }
  if (d.clone !== undefined || d.split !== undefined) {
    const p = B!.p, origin = p.branch[Number(d.clone ?? d.split)], letter = [...'ABCD'].find((h) => !p.branch.some((c) => c.letter === h))!;
    p.branch.push(d.clone !== undefined ? { letter, name: '', phase: copy(origin.phase) } : branched(origin, Math.min(B!.day, p.day - (p.day <= 28 ? 1 : 7)), letter));
  } else if (d.remove !== undefined) B!.p.branch.splice(Number(d.remove), 1);
  else if (d.action === 'play') { play(); return; }
  else if (d.action === 'edit') { B!.edit = !B!.edit; editScreen(); refreshText(); if (B!.edit) el('edit').scrollIntoView({ block: 'nearest', behavior: isCalm() ? 'auto' : 'smooth' }); return; }
  else if (d.action === 'reset') { const id = B!.scn?.id ?? 'sandbox', guess = B!.guess; if (!B!.scn) use({ sandbox: null }); open(id); Object.assign(B!, { round: 'result', guess, edit: true }); experimentScreen(); return; }
  else if (d.action === 'other') { B!.p.seed++; refreshDot(); refreshText(); return; }
  else if (d.action === 'delete_') { clearTimeout(pauseSave); clearTimeout(pauseOwn); const ok = deleteAll(store); if (ok) { S = restore(null); draft = preset('raka'); star = preset('raka'); homeTrack = null; head(); } aboutScreen(T(ok ? 'about.deleted' : 'about.deleteFailed')); return; }
  else return;
  markChange(); compute(); editScreen(); refresh(); refreshText();
}
function incoming(e: Event) {
  const t = e.target as HTMLInputElement;
  if (t.id === 'day') { stopPlay(); changeDay(Number(t.value)); }
  else if (t.dataset.own) { const k = t.dataset.own, v = Number(t.value); (draft.spec as any)[k] = k === 'fat' ? v / 100 : v; draft.from = 'own'; changeCharacter(); }
  else if (t.dataset.girth) { (draft.girth as any)[t.dataset.girth] = Number(t.value); draft.from = 'own'; changeCharacter(); }
  else if (t.name === 'metric') { B!.metric = t.value as Metric; refresh(); refreshText(); }
  else if (t.dataset.edit) {
    const c = B!.p.branch[Number(t.closest<HTMLElement>('[data-branch]')!.dataset.branch)];
    (currentPhase(c) as any)[t.dataset.edit] = Number(t.value);
    const start = !B!.changed; markChange(); compute(); refresh(); refreshEdit(); if (start) { refreshText(); document.querySelectorAll('[data-branch] legend').forEach((l, i) => { l.innerHTML = `${plate(B!.p.branch[i].letter)} ${escape(branchName(B!.p.branch[i]))}`; }); }
  }
}
function onChange(e: Event) {
  const t = e.target as HTMLSelectElement;
  if (t.dataset.menu) { use({ [t.dataset.menu]: t.value } as any); if (B && !shownMetrics().includes(B.metric) && B.scn?.shape !== 'dot') B.metric = 'muscle'; route(false); document.querySelector<HTMLElement>(`[data-menu="${t.dataset.menu}"]`)?.focus(); return; }
  if (t.id === 'ownFrom') { if (t.value !== 'own') { draft = preset(t.value); refreshCharacter(); } return; }
  if (t.id === 'ownSex') { draft = { spec: { ...draft.spec, sex: Number(t.value) as 0 | 1 }, girth: {}, from: 'own' }; refreshCharacter(); return; }
  if (t.id === 'day') refreshText();
  if (t.id === 'person' && t.value) { B!.p.spec = { ...(t.value === 'own' ? draft.spec : PERSON[t.value]) }; B!.person = t.value; }
  else if (t.id === 'length') { B!.p.day = Number(t.value); B!.day = B!.p.day; B!.p.branch.forEach((c) => { c.phase = c.phase.filter((x) => x.begin < B!.p.day); }); }
  else return;
  markChange(); compute(); experimentScreen(); el(t.id)?.focus();
}
/** Pointing at the chart shows the values of every plan; pressing or dragging moves the day. */
function point(e: PointerEvent) {
  const r = (e.target as Element).closest<SVGRectElement>('.capture'), tip = el('tip');
  if (!r || !B || !tip) { tip?.setAttribute('hidden', ''); return; }
  const k = r.getBoundingClientRect(), l = B.p.day <= 28 ? 1 : 7, h = Math.min(B.p.day, Math.max(0, Math.round((((e.clientX - k.left) / k.width) * B.p.day) / l) * l));
  if ((e.type === 'pointerdown' || e.buttons === 1) && h !== B.day) { stopPlay(); changeDay(h); }
  const primary = r.closest('#chart');
  if (!primary) { tip.hidden = true; return; }
  const i = INFO[B.metric];
  tip.innerHTML = `<b>${escape(dayName(h, B.p.day))}</b>${B.p.branch.map((c, n) => `<span>${plate(c.letter)}${num(valueAt(B!.track[n], h, B!.metric) * (i.times ?? 1), decimals(B!.metric))} ${H('unit.' + i.unit)}</span>`).join('')}`;
  tip.hidden = false;
  const w = tip.parentElement!.getBoundingClientRect(), x = e.clientX - w.left;
  tip.style.left = `${Math.min(w.width - tip.offsetWidth, x + 14)}px`; tip.style.top = `${e.clientY - w.top - tip.offsetHeight - 14}px`;
}

(async () => {
  try { engine = new Engine(await createForma()); } catch (g) { console.error(g); head(); el('content').innerHTML = `<h1>FORMA Lab</h1><p>${H('general.failed')}</p>`; return; }
  document.addEventListener('click', click); document.addEventListener('input', incoming); document.addEventListener('change', onChange);
  document.addEventListener('pointermove', point); document.addEventListener('pointerdown', point);
  document.addEventListener('toggle', (e) => { const t = e.target as HTMLDetailsElement; if (t.classList?.contains('table')) tableIsOpen = t.open; if (t.id === 'ownTape') tapeIsOpen = t.open; if (t.dataset?.mech) t.open ? openWhy.add(t.dataset.mech) : openWhy.delete(t.dataset.mech); }, true);
  addEventListener('hashchange', () => route());
  addEventListener('scroll', journey, { passive: true });
  for (const m of [systemDark, systemCalm]) m.addEventListener('change', () => { stage?.theme(isDark()); stage?.calm(isCalm()); });
  let width = innerWidth, delay = 0;
  addEventListener('resize', () => { if (innerWidth === width) return; width = innerWidth; clearTimeout(delay); delay = window.setTimeout(() => { if (!B || B.round !== 'result') return; B.scn?.shape === 'dot' ? refreshDot() : refresh(); }, 80); });
  route();
  if (!S.understood) {
    const d = el<HTMLDialogElement>('dialog');
    d.innerHTML = `<h2>${H('understood.title')}</h2><p>${H('understood.content')}</p><form method="dialog"><button autofocus>${H('understood.button')}</button></form>`;
    d.onclose = () => { use({ understood: true }); intro(); };
    d.showModal();
  }
  setTimeout(() => { const u = el('announce'); u.className = 'rest'; u.textContent = T('general.rest'); }, 3600000);
})();
