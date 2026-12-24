// FORMA Lab tests in Node: WASM results, scenarios, storage and text.
import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { fileURLToPath } from 'node:url';
import { drawLines, platesFor } from '../src/chart.ts';
import { USUAL_PHASE, M, Engine, METRIC, valueAt, pairedDifference } from '../src/engine.ts';
import { fitBuild, GIRTH, measure } from '../src/three/body.ts';
import { readCharacter, readExperiment, branchDiff, branched, PERSON, hundredPeople, SCENARIO } from '../src/scenario.ts';
import { deleteAll, KEY, restore, save } from '../src/save.ts';

const root = fileURLToPath(new URL('../../', import.meta.url));
const read = (p: string) => readFileSync(root + p, 'utf8');
const engine = new Engine(await createRequire(import.meta.url)(root + 'build/wasm/forma_lab.js')());
const text: Record<string, string> = JSON.parse(read('lab/text.json'));

test('WASM results match the Windows reference', () => {
  const [core, lab] = read('core/tests/hash_reference.txt').trim().split(/\s+/);
  assert.equal(engine.fingerprint(0), core);
  assert.equal(engine.fingerprint(1), lab);
});
test('metric order matches the C++ bridge', () => {
  const enumCpp = /enum LabMetric \{([^}]*)\}/.exec(read('lab/wasm/bridge.hpp'))![1].split(',').map((x) => x.trim()).filter((x) => x !== 'kLabMetrics');
  const name: Record<string, string> = { mMuscleKg: 'muscle' };
  assert.deepEqual(enumCpp.map((x) => name[x] ?? x[1].toLowerCase() + x.slice(2)), [...METRIC]);
});
test('every scenario runs to the end and its answer matches the lesson in the GDD', () => {
  const expected: Record<string, number> = { twins: 1, pause: 1, hundred: 2, scale: 2, deficit: 1, sleep: 1 };
  for (const s of SCENARIO) {
    const p = s.experiment, j = p.branch.map((c) => engine.track(p.spec, c.phase, p.day, undefined, p.seed));
    j.forEach((x) => { assert.equal(x.end, p.day, s.id); assert.equal(valueAt(x, p.day, 'held'), 0, s.id); });
    const h = s.answer(j, engine, p);
    assert.equal(h.correct, expected[s.id], s.id);
    for (const [k, [x]] of Object.entries(h.num)) assert.ok(Number.isFinite(x), `${s.id}.${k}`);
    for (const k of ['question', 'length', 'situation', 't0', 't1', 't2', 'conclusion', 'detail', 'limit', ...p.branch.map((c) => 'n' + c.letter.toLowerCase())]) assert.ok(text[`${s.id}.${k}`], `${s.id}.${k}`);
    for (const k of ['conclusion', 'detail']) for (const [, v] of text[`${s.id}.${k}`].matchAll(/\{(\w+)\}/g)) assert.ok(v in h.num, `${s.id}.${k} uses {${v}}`);
    console.log(s.id, h.correct, JSON.stringify(Object.fromEntries(Object.entries(h.num).map(([k, [x, d]]) => [k, x.toFixed(d)]))));
  }
});
test('conclusions that state a direction stay true', () => {
  const num = (id: string) => { const s = SCENARIO.find((x) => x.id === id)!, p = s.experiment; return s.answer(p.branch.map((c) => engine.track(p.spec, c.phase, p.day)), engine, p).num; };
  const d = num('deficit'); assert.ok(d.wb[0] > d.wa[0] && d.lb[0] > -0.5 && d.la[0] < -1);
  const j = num('pause'); assert.ok(Math.abs(j.end[0] - j.equivalent[0]) < 0.2 * j.equivalent[0]);
  const t = num('scale'); assert.ok(t.later[0] < t.up[0] / 2 + 0.2 && t.glycogen[0] > t.remaining[0] * 0.8);
});
test('branching does not change the past', () => {
  const a = SCENARIO[1].experiment.branch[1], b = branched(a, 100, 'C'); b.phase.at(-1)!.set = 20;
  const x = engine.track(PERSON.bima, a.phase, 210), y = engine.track(PERSON.bima, b.phase, 210), n = 101 * METRIC.length;
  assert.deepEqual(x.data.slice(0, n), y.data.slice(0, n));
  assert.ok(valueAt(y, 210, 'muscle') > valueAt(x, 210, 'muscle'));
  assert.deepEqual(branchDiff(a, b), ['set']);
  assert.equal(branched(a, 70, 'D').phase.length, 2, 'branching at the start of a phase does not duplicate it');
  assert.equal(branched(a, 0, 'D').phase.length, 1);
});
test('the band contains the average line and twins are compared in pairs', () => {
  const p = SCENARIO[0].experiment, a = engine.many(p.spec, p.branch[0].phase, 84, 200), b = engine.many(p.spec, p.branch[1].phase, 84, 200);
  const middle = valueAt(engine.track(p.spec, p.branch[1].phase, 84), 84, 'muscle'), i = 84 * METRIC.length + METRIC.indexOf('muscle');
  assert.ok(b.p10[i] < middle && middle < b.p90[i]);
  const s = pairedDifference(a, b, 84, 'muscle')!; assert.ok(s[0] > 0 && s[0] < s[1] && s[1] < s[2]);
  assert.deepEqual(engine.many(p.spec, p.branch[0].phase, 84, 200).data, a.data, 'a rerun must be identical');
});
test('another 100 people always teach the same lesson', () => {
  for (let seed = 1; seed <= 20; seed++) { const { measured, actual } = hundredPeople(engine, { ...SCENARIO[2].experiment, seed }); assert.ok(measured.filter((x) => x <= 0).length >= 3); assert.equal(actual.filter((x) => x <= 0).length, 0); }
});
test('the reasons explain the change on the scale', () => {
  const p = SCENARIO[3].experiment, f = p.branch[1].phase, w = engine.why(p.spec, f, 14, 15), j = engine.track(p.spec, f, 21);
  const kg = [0, 1, 2, 3, 6, 7, 8, 9].reduce((x, i) => x + w.mechanism[i], 0);
  assert.ok(Math.abs(kg - (valueAt(j, 15, 'scale') - valueAt(j, 14, 'scale'))) < 1e-9);
});
test('input outside the model gives a message, not fake numbers', () => {
  assert.equal(engine.track({ ...PERSON.bima, age: 17 }, [USUAL_PHASE], 30).end, -1);
  assert.match(engine.error(), /age/);
  const j = engine.track(PERSON.bima, [{ ...USUAL_PHASE, offset: 6000 }], 1820);
  assert.ok(j.end > 0 && j.end < 1820); assert.ok(Number.isNaN(valueAt(j, 1820, 'fat')));
});
test('every setting on screen is safe for every character over five years', () => {
  for (const spec of Object.values(PERSON)) for (const offset of [-750, 0, 500]) for (const set of [0, 30]) for (const sleep of [0, 4.5]) for (const cardio of [0, 300]) {
    const j = engine.track(spec, [{ ...USUAL_PHASE, offset, set, sleep, cardio, protein: 0.8 }], 1820);
    assert.equal(j.end, 1820, JSON.stringify({ spec, offset, set, sleep, cardio }) + engine.error());
  }
});
test('damaged or blocked storage does not stop the Lab', () => {
  const store = (content: string | null) => { let x = content; return { getItem: () => x, setItem: (_: string, v: string) => { x = v; }, removeItem: () => { x = null; } }; };
  for (const content of ['{', '[]', 'null', '"x"', '{"motion":5,"opened":"x","level":"adult"}']) { const s = restore(store(content)); assert.equal(s.motion, 'system'); assert.deepEqual(s.opened, []); assert.equal(s.level, 'simple'); }
  const block = { getItem() { throw new Error('x'); }, setItem() { throw new Error('x'); }, removeItem() { throw new Error('x'); } };
  assert.equal(restore(block).theme, 'system'); assert.equal(save(block, restore(null)), false); assert.equal(deleteAll(block), false);
  const r = store(null); save(r, { ...restore(null), understood: true }); assert.equal(restore(r).understood, true); assert.ok(deleteAll(r)); assert.equal(restore(r).understood, false); assert.equal(KEY, 'forma-lab');
});
test('stored experiments are checked before use', () => {
  const p = SCENARIO[1].experiment; assert.deepEqual(readExperiment(JSON.parse(JSON.stringify(p))), p);
  for (const bad of [null, {}, { ...p, day: 1e9 }, { ...p, branch: [] }, { ...p, spec: { ...p.spec, age: 12 } }, { ...p, branch: [{ letter: 'A', name: '', phase: [{ ...USUAL_PHASE, offset: -5000 }] }] }, { ...p, branch: [p.branch[0], p.branch[0]] }]) assert.equal(readExperiment(bad), null);
});
test('a stored character is checked, keeps only known fields, and never runs when impossible', () => {
  const own = { spec: { ...PERSON.sari, weight: 71 }, girth: { waist: 80 }, from: 'own' }; assert.deepEqual(readCharacter(JSON.parse(JSON.stringify(own))), own);
  assert.deepEqual(readCharacter({ ...own, girth: { waist: 'x', arm: 4, nose: 9 }, from: 'zzz' }), { ...own, girth: {} });
  for (const bad of [null, {}, 5, { spec: { ...own.spec, age: 12 } }, { spec: { ...own.spec, height: NaN } }, { spec: { ...own.spec, fat: 0.9 } }]) assert.equal(readCharacter(bad), null);
  assert.equal(engine.track({ ...PERSON.raka, weight: 45 }, [USUAL_PHASE], 30).end, -1);
});
const build = (s: (typeof PERSON)[string], girth = {}) => ({ female: s.sex === 1, height: s.height, weight: s.weight, fat: s.fat, girth });
test('the figure has the volume of its weight, and tape measurements land where they are set', () => {
  for (const s of [...Object.values(PERSON), { ...PERSON.bima, weight: 110, fat: 0.36 }, { ...PERSON.raka, height: 195, weight: 68 }, { ...PERSON.wulan, height: 150, weight: 85, fat: 0.45 }]) {
    const f = fitBuild(build(s)); assert.ok(Math.abs(f.looksLikeKg / s.weight - 1) < 0.02, JSON.stringify(s) + f.looksLikeKg); for (const k of GIRTH) assert.ok(f.girth[k] > 15 && f.girth[k] < 200, k);
    const set = Object.fromEntries(GIRTH.map((k, i) => [k, f.girth[k] * (i % 2 ? 0.8 : 1.2)])), g = fitBuild(build(s, set)); for (const k of GIRTH) assert.ok(Math.abs(g.girth[k] / set[k] - 1) < 0.02, `${k} ${g.girth[k]} ${set[k]}`);
  }
});
test('muscle and fat change the shape in the right direction', () => {
  const at = (grow: number, fatKg: number) => measure({ growth: Array(21).fill(grow), fatKg, build: build(PERSON.bima) }), a = at(0, 15), m = at(0.25, 15), f = at(0, 22);
  for (const k of GIRTH) { assert.ok(m[k] > a[k], 'muscle ' + k); assert.ok(f[k] > a[k], 'fat ' + k); } assert.ok(m.arm - a.arm > 1 && f.waist - a.waist > f.arm - a.arm);
});
test('texts are complete, in English, and never praise body weight', () => {
  for (const [k, v] of Object.entries(text)) assert.ok(typeof v === 'string' && v.trim(), k);
  assert.doesNotMatch(JSON.stringify(text), /ideal|\bslim\b|congrat|great|kcal per|\d+ kcal/i);
  assert.doesNotMatch(JSON.stringify(text), /\b(yang|dan|dengan|untuk|tidak|adalah|dari|otot|latihan|orang)\b/i);
});
test('every text key used by the page exists', () => {
  const app = read('lab/src/app.ts');
  for (const [, k] of app.matchAll(/\b[TH]\('([\w.]+)'[,)]/g)) assert.ok(text[k], k);
});

test('day zero has no intake yet, so it is empty rather than zero', () => {
  const f = [{ ...USUAL_PHASE }], j = engine.track(PERSON.bima, f, 84), b = engine.many(PERSON.bima, f, 84, 5);
  assert.ok(Number.isNaN(valueAt(j, 0, 'intake')) && Number.isNaN(b.p10[M.intake]));
  assert.ok(valueAt(j, 1, 'intake') > 1000 && b.p10[METRIC.length + M.intake] > 1000);
});
test('charts never contain broken coordinates and plan letters do not overlap', () => {
  const x = [0, 1, 2, 3], series = [[NaN, 5, 5, 5], [NaN, 5, 5, NaN], [1, 5, 5, 5]].map((y, i) => ({ letter: 'ABC'[i], colour: i, x, y }));
  const svg = drawLines({ width: 375, height: 200, series, day: 3, max: 3, minRange: 2, unit: 'kg', title: '<b>', num: String, time: String } as any);
  assert.doesNotMatch(svg, /NaN|Infinity|<b>/);
  const y = [...svg.matchAll(/class="plate[^"]*" cx="[^"]*" cy="([^"]+)"/g)].map((m) => Number(m[1])).sort((a, c) => a - c);
  assert.equal(y.length, 3); assert.ok(y[1] - y[0] >= 18.9 && y[2] - y[1] >= 18.9);
});
test('plates on the barbell match the load to within 1.25 kg per side', () => {
  for (const kg of [20, 60, 102, 122, 187.5]) assert.ok(Math.abs(20 + 2 * platesFor(kg).reduce((a, c) => a + c, 0) - kg) <= 2.5, String(kg));
});
