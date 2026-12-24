// SVG charts: lines with bands, and the 100-people dots. Knows nothing about physiology.
export type Series = { letter: string; colour: number; x: number[]; y: number[]; lo?: number[]; hi?: number[] };
export type LineOptions = { width: number; height: number; series: Series[]; day: number; max: number; minRange: number; zero: boolean; maxY?: number; num: (x: number) => string; unit: string; time: (h: number) => string; title: string };
export const escape = (s: string) => s.replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' })[c]!);
const b = (x: number) => x.toFixed(1);

export function niceStep(range: number, target: number): number {
  const rough = range / target, p = 10 ** Math.floor(Math.log10(rough)), r = rough / p;
  return (r <= 1 ? 1 : r <= 2 ? 2 : r <= 5 ? 5 : 10) * p;
}
/** Time marks on the bottom axis, in days. */
export function timeMarks(max: number, width: number): number[] {
  const candidates = [1, 2, 7, 14, 28, 56, 84, 182, 364, 728], most = Math.max(2, Math.floor(width / 90));
  const l = candidates.find((c) => max / c <= most) ?? 728;
  return Array.from({ length: Math.floor(max / l) + 1 }, (_, i) => i * l);
}
export function limitY(o: Pick<LineOptions, 'series' | 'minRange' | 'zero' | 'maxY'>): [number, number] {
  let a = Infinity, z = -Infinity;
  for (const s of o.series) for (const v of [s.y, s.lo ?? [], s.hi ?? []]) for (const x of v) if (Number.isFinite(x)) { a = Math.min(a, x); z = Math.max(z, x); }
  if (a > z) return [0, 1];
  if (o.zero) { a = Math.min(a, 0); z = Math.max(z, 0); }
  if (z - a < o.minRange) { const t = o.zero ? a : (a + z) / 2 - o.minRange / 2; a = t; z = t + o.minRange; }
  const pad = (z - a) * 0.06;
  return [o.zero && a === 0 ? 0 : a - pad, Math.min(z + pad, o.maxY ?? Infinity)];
}
const trace = (x: number[], y: number[], sx: (n: number) => number, sy: (n: number) => number) => {
  let d = '', lift = true;
  for (let i = 0; i < x.length; i++) { if (!Number.isFinite(y[i])) { lift = true; continue; } d += `${lift ? 'M' : 'L'}${b(sx(x[i]))} ${b(sy(y[i]))}`; lift = false; }
  return d;
};
let clipSerial = 0;

export function drawLines(o: LineOptions): string {
  const left = 46, right = 30, upper = 12, lower = 26, w = Math.max(120, o.width - left - right), h = o.height - upper - lower;
  const [y0, y1] = limitY(o), sx = (x: number) => left + (x / o.max) * w, sy = (y: number) => upper + h - ((y - y0) / (y1 - y0)) * h;
  const l = niceStep(y1 - y0, Math.max(2, h / 55)), clip = `k${++clipSerial}`;
  let s = `<svg width="${o.width}" height="${o.height}" viewBox="0 0 ${o.width} ${o.height}" role="img" aria-label="${escape(o.title)}"><defs><clipPath id="${clip}"><rect x="0" y="0" width="${b(sx(o.day))}" height="${o.height}"/></clipPath></defs>`;
  for (let t = Math.ceil(y0 / l) * l; t <= y1 + 1e-9; t += l) s += `<line class="grid${Math.abs(t) < l / 1e6 && y0 < 0 ? ' zero' : ''}" x1="${left}" x2="${left + w}" y1="${b(sy(t))}" y2="${b(sy(t))}"/><text class="axis" x="${left - 8}" y="${b(sy(t) + 4)}" text-anchor="end">${escape(o.num(Math.abs(t) < l / 1e6 ? 0 : t))}</text>`;
  const tw = timeMarks(o.max, w);
  tw.forEach((t, i) => { s += `<text class="axis" x="${b(sx(t))}" y="${o.height - 6}" text-anchor="${i === 0 ? 'start' : t > o.max * 0.97 ? 'end' : 'middle'}">${escape(o.time(t))}</text>`; });
  for (const r of o.series) if (r.lo && r.hi) {
    const has = r.x.map((_, i) => i).filter((i) => Number.isFinite(r.lo![i]));
    if (has.length > 1) s += `<path class="band w${r.colour}" d="${has.map((i, k) => `${k ? 'L' : 'M'}${b(sx(r.x[i]))} ${b(sy(r.hi![i]))}`).join('')}${has.reverse().map((i) => `L${b(sx(r.x[i]))} ${b(sy(r.lo![i]))}`).join('')}Z"/>`;
  }
  const line = o.series.map((r) => `<path class="line w${r.colour}" d="${trace(r.x, r.y, sx, sy)}"/>`).join('');
  s += `<g class="later">${line}</g><g clip-path="url(#${clip})">${line}</g><line class="now" x1="${b(sx(o.day))}" x2="${b(sx(o.day))}" y1="${upper}" y2="${upper + h}"/>`;
  // Plan letters at the chosen day; overlapping ones are moved apart and joined with a line.
  const dot = o.series.map((r) => { let i = r.x.length - 1; while (i > 0 && (r.x[i] > o.day || !Number.isFinite(r.y[i]))) i--; return { r, x: sx(r.x[i]), y: sy(r.y[i]), ty: sy(r.y[i]) }; }).filter((t) => Number.isFinite(t.y)).sort((p, q) => p.y - q.y);
  for (let i = 1; i < dot.length; i++) dot[i].ty = Math.max(dot[i].ty, dot[i - 1].ty + 19);
  const via = dot.length ? Math.max(0, dot.at(-1)!.ty - (upper + h)) : 0;
  for (let i = dot.length - 1, limit = Infinity; i >= 0 && via; i--) { dot[i].ty = Math.min(dot[i].ty, upper + h, limit); limit = dot[i].ty - 19; }
  for (const t of dot) s += `<line class="link w${t.r.colour}" x1="${b(t.x)}" y1="${b(t.y)}" x2="${b(t.x + 15)}" y2="${b(t.ty)}"/><circle class="end-dot w${t.r.colour}" cx="${b(t.x)}" cy="${b(t.y)}" r="4"/><circle class="plate w${t.r.colour}" cx="${b(t.x + 17)}" cy="${b(t.ty)}" r="9"/><text class="letter" x="${b(t.x + 17)}" y="${b(t.ty + 4)}" text-anchor="middle">${t.r.letter}</text>`;
  return s + `<rect class="capture" x="${left}" y="0" width="${b(w)}" height="${o.height - lower}" data-left="${left}" data-width="${b(w)}"/></svg>`;
}

/** Dot stacks: one dot per person, grouped by whole percent. */
export function stackDots(value: number[], widthBox = 1): { box: number; order: number }[] {
  const content = new Map<number, number>(), result: { box: number; order: number }[] = new Array(value.length);
  value.map((v, i) => [v, i] as const).sort((p, q) => p[0] - q[0]).forEach(([v, i]) => { const k = Math.floor(v / widthBox), n = content.get(k) ?? 0; content.set(k, n + 1); result[i] = { box: k, order: n }; });
  return result;
}

/** Plates on one side of a 20 kg barbell, rounded down to 2.5 kg. */
export function platesFor(kg: number): number[] {
  let remaining = Math.max(0, Math.floor((kg - 20) / 2.5) * 2.5) / 2;
  const outgoing: number[] = [];
  for (const p of [25, 20, 15, 10, 5, 2.5, 1.25]) while (remaining >= p - 1e-9) { outgoing.push(p); remaining -= p; }
  return outgoing;
}
