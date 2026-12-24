// Wrapper around the simulation core. Used by the page, the background workers and the Node tests.
export type Spec = { sex: 0 | 1; age: number; height: number; weight: number; fat: number; activity: number };
export type Phase = { begin: number; set: number; load: number; offset: number; carb: number; protein: number; sleep: number; cardio: number; intensity: number };
export type Track = { end: number; error: string; step: number; data: Float64Array };
export type Band = { person: number; step: number; data: Float64Array; p10: Float64Array; p90: Float64Array; done: number };
export type Why = { end: number; mechanism: number[]; muscle: number[]; lift: { rmStart: number; rmEnd: number; skillStart: number; skillEnd: number }[] };

/** Same order as LabMetric in lab/wasm/bridge.hpp. */
export const METRIC = ['weight', 'scale', 'fat', 'lean', 'muscle', 'musclePercent', 'strength', 'vo2', 'fatigue', 'injury', 'hours', 'held', 'intake', 'measuredMuscle', 'glycogenWater', 'gutFluid', 'squat'] as const;
export type Metric = (typeof METRIC)[number];
export const M = Object.fromEntries(METRIC.map((m, i) => [m, i])) as Record<Metric, number>;
export const TOTAL = { mechanism: 16, muscle: 21, lift: 6, phase: 9 };

export const USUAL_PHASE: Phase = { begin: 0, set: 10, load: 0.75, offset: 0, carb: 0.5, protein: 1.6, sleep: 0, cardio: 0, intensity: 0.7 };
const specArray = (s: Spec) => [s.sex, s.age, s.height, s.weight, s.fat, s.activity];
const phaseArray = (f: Phase[]) => f.flatMap((x) => [x.begin, x.set, x.load, x.offset, x.carb, x.protein, x.sleep, x.cardio, x.intensity]);

/** Percentile of an already sorted array. */
export function percentile(order: ArrayLike<number>, q: number): number {
  return order.length ? order[Math.floor(Math.min(1, Math.max(0, q)) * (order.length - 1))] : NaN;
}
/** Recording step: daily up to 30 weeks, weekly for anything longer. */
export const stepFor = (day: number) => (day <= 210 ? 1 : 7);

export class Engine {
  m: any;
  constructor(module: any) {
    this.m = module;
    if (module._lab_metric() !== METRIC.length || module._lab_phase() !== TOTAL.phase || module._lab_reason() !== TOTAL.mechanism + TOTAL.muscle + 4 * TOTAL.lift)
      throw new Error('The core and the page versions do not match');
  }
  #call<T>(spec: Spec, phase: Phase[], outgoing: number, work: (s: number, f: number, k: number) => T): { result: T; data: Float64Array } {
    const a = specArray(spec), b = phaseArray(phase), m = this.m;
    const p = m._malloc((a.length + b.length + outgoing) * 8);
    if (!p) throw new Error('Not enough memory');
    try {
      m.HEAPF64.set(a, p / 8);
      m.HEAPF64.set(b, p / 8 + a.length);
      const k = p + (a.length + b.length) * 8;
      const result = work(p, p + a.length * 8, k);
      return { result, data: m.HEAPF64.slice(k / 8, k / 8 + outgoing) };
    } finally { m._free(p); }
  }
  error(): string { return this.m.UTF8ToString(this.m._lab_error()); }
  fingerprint(which: 0 | 1): string { return this.m.UTF8ToString(this.m._lab_fingerprint(which)); }
  track(spec: Spec, phase: Phase[], day: number, step = stepFor(day), seed = 1): Track {
    const { result, data } = this.#call(spec, phase, (Math.floor(day / step) + 1) * METRIC.length, (s, f, k) => this.m._lab_track(s, f, phase.length, day, step, seed, 1, k));
    data[M.intake] = NaN; // day 0 has not been lived yet, so it has no intake
    return { end: result, error: this.error(), step, data };
  }
  many(spec: Spec, phase: Phase[], day: number, person: number, step = stepFor(day), seed = 1): Band {
    const row = Math.floor(day / step) + 1, n = row * METRIC.length;
    const { result, data } = this.#call(spec, phase, n * person, (s, f, k) => this.m._lab_many(s, f, phase.length, day, step, seed, person, k));
    for (let o = 0; o < person; o++) data[o * n + M.intake] = NaN;
    const p10 = new Float64Array(n).fill(NaN), p90 = new Float64Array(n).fill(NaN);
    for (let i = 0; i < n; i++) {
      const v: number[] = [];
      for (let o = 0; o < person; o++) { const x = data[o * n + i]; if (!Number.isNaN(x)) v.push(x); }
      if (v.length < person * 0.9) continue; // no band is drawn when too many characters leave the model's range
      const order = Float64Array.from(v).sort();
      p10[i] = percentile(order, 0.1); p90[i] = percentile(order, 0.9);
    }
    return { person, step, data, p10, p90, done: result };
  }
  why(spec: Spec, phase: Phase[], from: number, to: number, seed = 1): Why {
    const { result, data } = this.#call(spec, phase, TOTAL.mechanism + TOTAL.muscle + 4 * TOTAL.lift, (s, f, k) => this.m._lab_why(s, f, phase.length, from, to, seed, k));
    const g = TOTAL.mechanism + TOTAL.muscle;
    return {
      end: result, mechanism: [...data.slice(0, TOTAL.mechanism)], muscle: [...data.slice(TOTAL.mechanism, g)],
      lift: Array.from({ length: TOTAL.lift }, (_, i) => ({ rmStart: data[g + 4 * i], rmEnd: data[g + 4 * i + 1], skillStart: data[g + 4 * i + 2], skillEnd: data[g + 4 * i + 3] })),
    };
  }
}

/** Value of one metric on one day; the day is rounded to the nearest recorded row. */
export function valueAt(j: { data: Float64Array; step: number }, day: number, m: Metric, person = 0, rowPerPerson = 0): number {
  return j.data[(person * rowPerPerson + Math.round(day / j.step)) * METRIC.length + M[m]];
}
/** Paired difference (same person, different plan): percentiles 10, 50, 90. */
export function pairedDifference(a: Band, b: Band, day: number, m: Metric): [number, number, number] | null {
  const n = Math.min(a.person, b.person), ba = a.data.length / a.person / METRIC.length, bw = b.data.length / b.person / METRIC.length;
  const d: number[] = [];
  for (let o = 0; o < n; o++) { const x = valueAt(b, day, m, o, bw) - valueAt(a, day, m, o, ba); if (!Number.isNaN(x)) d.push(x); }
  if (d.length < n * 0.9) return null;
  const u = Float64Array.from(d).sort();
  return [percentile(u, 0.1), percentile(u, 0.5), percentile(u, 0.9)];
}
