// Six opening questions. Every number in the conclusions comes from the simulation; none is written by hand.
import { USUAL_PHASE, METRIC, valueAt, type Phase, type Track, type Metric, type Engine, type Spec } from './engine.ts';

export type Branch = { letter: string; name: string; phase: Phase[] };
export type Experiment = { spec: Spec; branch: Branch[]; day: number; seed: number };
/** Values are formatted by the page; this holds only numbers and their decimals. */
export type Num = Record<string, [number, number]>;
export type Scenario = {
  id: string; experiment: Experiment; metric: Metric; dayOpen: number; source: string[]; shape?: 'dot';
  answer: (j: Track[], engine: Engine, p: Experiment) => { correct: 0 | 1 | 2; num: Num };
};
const f = (change: Partial<Phase>): Phase => ({ ...USUAL_PHASE, ...change });
export const PERSON: Record<string, Spec> = {
  bima: { sex: 0, age: 25, height: 175, weight: 75, fat: 0.2, activity: 1 },
  sari: { sex: 1, age: 29, height: 162, weight: 60, fat: 0.29, activity: 1 },
  tono: { sex: 0, age: 41, height: 172, weight: 84, fat: 0.3, activity: 0.9 },
  wulan: { sex: 1, age: 63, height: 156, weight: 62, fat: 0.37, activity: 0.9 },
  raka: { sex: 0, age: 22, height: 175, weight: 60, fat: 0.13, activity: 1 },
};
const chooseLimit = (x: number, a: boolean, b: boolean): 0 | 1 | 2 => (a ? 0 : b ? 1 : 2);

export function hundredPeople(engine: Engine, p: Experiment): { measured: number[]; actual: number[] } {
  const h = engine.many(p.spec, p.branch[0].phase, p.day, 100, p.day, p.seed), n = 2 * METRIC.length;
  const take = (m: number) => Array.from({ length: 100 }, (_, o) => h.data[o * n + METRIC.length + m]);
  return { measured: take(METRIC.indexOf('measuredMuscle')), actual: take(METRIC.indexOf('musclePercent')) };
}

export const SCENARIO: Scenario[] = [
  {
    id: 'twins', metric: 'muscle', dayOpen: 84, source: ['HYP-02'],
    experiment: { spec: PERSON.bima, day: 84, seed: 1, branch: [{ letter: 'A', name: '', phase: [f({ set: 5 })] }, { letter: 'B', name: '', phase: [f({ set: 20 })] }] },
    answer: ([a, b]) => {
      const x = valueAt(a, 84, 'muscle'), y = valueAt(b, 84, 'muscle'), r = y / x;
      return { correct: chooseLimit(r, r >= 3, r > 1.15), num: { a: [x, 1], b: [y, 1], times: [r, 1], ja: [valueAt(a, 84, 'hours'), 0], jb: [valueAt(b, 84, 'hours'), 0] } };
    },
  },
  {
    id: 'pause', metric: 'muscle', dayOpen: 210, source: ['DET-01', 'DET-02'],
    experiment: { spec: PERSON.bima, day: 210, seed: 1, branch: [{ letter: 'A', name: '', phase: [f({ set: 10 })] }, { letter: 'B', name: '', phase: [f({ set: 10 }), f({ begin: 70, set: 0 }), f({ begin: 140, set: 10 })] }] },
    answer: ([a, b]) => {
      const peak = valueAt(b, 70, 'muscle'), base = valueAt(b, 140, 'muscle'), remaining = base / peak;
      return { correct: chooseLimit(remaining, remaining < 0.35, remaining < 0.97), num: { peak: [peak, 1], base: [base, 1], remaining: [100 * remaining, 0], end: [valueAt(b, 210, 'muscle'), 1], equivalent: [valueAt(a, 140, 'muscle'), 1], always: [valueAt(a, 210, 'muscle'), 1] } };
    },
  },
  {
    id: 'hundred', metric: 'musclePercent', dayOpen: 168, source: ['HYP-10'], shape: 'dot',
    experiment: { spec: PERSON.bima, day: 168, seed: 3, branch: [{ letter: 'A', name: '', phase: [f({ set: 7 })] }] },
    answer: (_j, engine, p) => {
      const { measured, actual } = hundredPeople(engine, p), zero = (v: number[]) => v.filter((x) => x <= 0).length, s = zero(actual);
      return { correct: chooseLimit(s, s >= 20, s >= 4), num: { apparent: [zero(measured), 0], actual: [s, 0], mean: [actual.reduce((x, y) => x + y, 0) / 100, 1], min: [Math.min(...actual), 1], max: [Math.max(...actual), 1] } };
    },
  },
  {
    id: 'scale', metric: 'scale', dayOpen: 15, source: ['END-12', 'END-11'],
    experiment: { spec: PERSON.bima, day: 21, seed: 1, branch: [{ letter: 'A', name: '', phase: [f({ carb: 0.12 })] }, { letter: 'B', name: '', phase: [f({ carb: 0.12 }), f({ begin: 14, carb: 0.7, offset: 1500 }), f({ begin: 15, carb: 0.12 })] }] },
    answer: ([, b]) => {
      const d = (m: Metric) => valueAt(b, 15, m) - valueAt(b, 14, m), up = d('scale'), fat = d('fat');
      return { correct: chooseLimit(fat / up, fat / up > 0.75, fat / up > 0.25), num: { up: [up, 1], fat: [fat, 2], glycogen: [d('glycogenWater'), 1], remaining: [d('gutFluid'), 1], later: [valueAt(b, 18, 'scale') - valueAt(b, 14, 'scale'), 1] } };
    },
  },
  {
    id: 'deficit', metric: 'lean', dayOpen: 84, source: ['NUT-02', 'NUT-05'],
    experiment: { spec: { ...PERSON.tono, age: 30, height: 175, weight: 85, fat: 0.27, activity: 1 }, day: 84, seed: 1, branch: [{ letter: 'A', name: '', phase: [f({ set: 0, offset: -500 })] }, { letter: 'B', name: '', phase: [f({ set: 10, offset: -500 })] }] },
    answer: ([a, b]) => {
      const d = (j: Track, m: Metric) => valueAt(j, 84, m) - valueAt(j, 0, m), wa = d(a, 'weight'), wb = d(b, 'weight');
      return { correct: chooseLimit(wb - wa, wb < wa - 0.3, wb > wa + 0.3), num: { wa: [wa, 1], wb: [wb, 1], la: [d(a, 'lean'), 1], lb: [d(b, 'lean'), 1], fa: [d(a, 'fat'), 1], fb: [d(b, 'fat'), 1] } };
    },
  },
  {
    id: 'sleep', metric: 'lean', dayOpen: 14, source: ['SLP-03'],
    experiment: { spec: PERSON.tono, day: 14, seed: 1, branch: [{ letter: 'A', name: '', phase: [f({ set: 0, offset: -700, protein: 1, sleep: 8.5 })] }, { letter: 'B', name: '', phase: [f({ set: 0, offset: -700, protein: 1, sleep: 5.5 })] }] },
    answer: ([a, b]) => {
      const d = (j: Track) => valueAt(j, 0, 'lean') - valueAt(j, 14, 'lean'), x = d(a), y = d(b), more = 100 * (y / x - 1);
      return { correct: chooseLimit(more, more > 40, more > 2), num: { a: [x, 2], b: [y, 2], more: [more, 0] } };
    },
  },
];

export const SETTINGS = ['set', 'offset', 'protein', 'sleep', 'cardio'] as const;
/** What makes two branches differ, used for the reminder to change one thing at a time. */
export function branchDiff(a: Branch, b: Branch): string[] {
  const dot = [...new Set([...a.phase, ...b.phase].map((x) => x.begin))];
  const at = (c: Branch, h: number) => c.phase.filter((x) => x.begin <= h).at(-1)!;
  return (Object.keys(USUAL_PHASE) as (keyof Phase)[]).filter((k) => k !== 'begin' && dot.some((h) => at(a, h)[k] !== at(b, h)[k]));
}
/** A new branch that is identical until day `day` and can be edited afterwards. */
export function branched(origin: Branch, day: number, letter: string): Branch {
  const earlier = origin.phase.filter((x) => x.begin < day).map((x) => ({ ...x }));
  const now = origin.phase.filter((x) => x.begin <= day).at(-1)!;
  return { letter, name: '', phase: [...earlier, { ...now, begin: day }] };
}
/** An experiment from storage; null when its shape is not recognised. */
const within = (v: unknown, a: number, b: number) => typeof v === 'number' && v >= a && v <= b;
const goodSpec = (s: any): boolean => (s.sex === 0 || s.sex === 1) && within(s.age, 18, 80) && within(s.height, 145, 205) && within(s.weight, 40, 180) && within(s.fat, 0.05, 0.6) && within(s.activity, 0.5, 2);
/** The character on the home page. `girth` holds only the tape measurements a person set by hand; they shape the figure, never the simulation. */
export type Own = { spec: Spec; girth: Partial<Record<'chest' | 'waist' | 'hips' | 'arm' | 'thigh', number>>; from: string };
export function readCharacter(x: any): Own | null {
  try {
    if (!goodSpec(x.spec)) return null;
    const girth: Own['girth'] = {}, { sex, age, height, weight, fat, activity } = x.spec;
    for (const k of ['chest', 'waist', 'hips', 'arm', 'thigh'] as const) if (within(x.girth?.[k], 10, 250)) girth[k] = x.girth[k];
    return { spec: { sex, age, height, weight, fat, activity }, girth, from: x.from in PERSON ? x.from : 'own' };
  } catch { return null; }
}
export function readExperiment(x: any): Experiment | null {
  try {
    const s = x.spec, good = goodSpec(s)
      && within(x.day, 14, 1820) && within(x.seed, 1, 1e9) && x.branch.length >= 1 && x.branch.length <= 4
      && x.branch.every((c: any, i: number) => 'ABCD'.includes(c.letter) && c.letter.length === 1 && x.branch.findIndex((d: any) => d.letter === c.letter) === i && typeof c.name === 'string' && c.phase.length >= 1 && c.phase.length <= 12 && c.phase[0].begin === 0
        && c.phase.every((h: any, k: number) => (k === 0 || h.begin > c.phase[k - 1].begin) && within(h.begin, 0, 1820) && within(h.set, 0, 30) && within(h.load, 0.3, 1) && within(h.offset, -750, 1500) && within(h.carb, 0, 0.9) && within(h.protein, 0, 4) && within(h.sleep, 0, 12) && within(h.cardio, 0, 420) && within(h.intensity, 0, 1)));
    return good ? { spec: { ...s }, day: x.day, seed: x.seed, branch: x.branch.map((c: any) => ({ letter: c.letter, name: c.name.slice(0, 40), phase: c.phase.map((h: any) => ({ ...h })) })) } : null;
  } catch { return null; }
}
