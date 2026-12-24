// The only place that touches browser storage. No data leaves the computer.
export type Cache = { version: 1; theme: 'system' | 'light' | 'dark'; motion: 'system' | 'full' | 'reduced'; level: 'simple' | 'coach' | 'lab'; understood: boolean; opened: string[]; sandbox: unknown; character: unknown };
export const KEY = 'forma-lab';
type Store = Pick<Storage, 'getItem' | 'setItem' | 'removeItem'>;
const choose = <T,>(x: unknown, list: readonly T[], default_: T): T => (list.includes(x as T) ? (x as T) : default_);

/** Damaged or blocked storage never stops the Lab. */
export function restore(store: Store | null): Cache {
  let x: any = {};
  try { x = JSON.parse(store?.getItem(KEY) ?? '{}') ?? {}; } catch { x = {}; }
  if (typeof x !== 'object' || Array.isArray(x)) x = {};
  return {
    version: 1,
    theme: choose(x.theme, ['system', 'light', 'dark'] as const, 'system'),
    motion: choose(x.motion, ['system', 'full', 'reduced'] as const, 'system'),
    level: choose(x.level, ['simple', 'coach', 'lab'] as const, 'simple'),
    understood: x.understood === true,
    opened: Array.isArray(x.opened) ? x.opened.filter((s: unknown) => typeof s === 'string').slice(0, 20) : [],
    sandbox: x.sandbox ?? null,
    character: x.character ?? null,
  };
}
export function save(store: Store | null, s: Cache): boolean {
  try { if (!store) return false; store.setItem(KEY, JSON.stringify(s)); return true; } catch { return false; }
}
export function deleteAll(store: Store | null): boolean {
  try { store?.removeItem(KEY); return store ? store.getItem(KEY) === null : true; } catch { return false; }
}
