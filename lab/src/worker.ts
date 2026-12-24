// Computes the bands in the background so the page never freezes.
import { Engine } from './engine.ts';
declare const createForma: () => Promise<any>;
const ready = createForma().then((m) => new Engine(m));
self.onmessage = async (e: MessageEvent) => {
  const { serial, spec, phase, day, person, seed } = e.data;
  try {
    const p = (await ready).many(spec, phase, day, person, undefined, seed);
    (self as any).postMessage({ serial, band: p }, [p.data.buffer, p.p10.buffer, p.p90.buffer]);
  } catch (g) { self.postMessage({ serial, error: String(g) }); }
};
