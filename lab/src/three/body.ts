// An illustrative figure: the 21 simulated muscles as ellipsoids, merged into one surface and given a skeleton.
// Muscle placement and shape are visual assumptions. What comes from the character and the simulation: total volume, muscle size and fat mass.
import * as THREE from 'three';

type V3 = [number, number, number];
export const BONE = ['pelvis', 'chest', 'head', 'armL', 'forearmL', 'armR', 'forearmR', 'thighL', 'calfL', 'footL', 'thighR', 'calfR', 'footR'] as const;
export const MUSCLE = ['chest', 'front_deltoid', 'side_deltoid', 'rear_deltoid', 'latissimus', 'trapezius', 'rhomboid', 'erector_spinae', 'biceps', 'brachialis', 'triceps', 'forearms', 'abs', 'oblique', 'gluteus_maximus', 'gluteus_medius', 'quadriceps', 'hamstring', 'adductor', 'calf', 'soleus'];

const S2 = Math.SQRT1_2;
const SHOULDER: V3 = [0.185, 1.43, -0.01], ELBOW: V3 = [0.39, 1.225, -0.01], HAND: V3 = [0.575, 1.04, 0];
const JOINT = { pelvis: [0.095, 0.93, 0] as V3, knee: [0.105, 0.5, 0.015] as V3, heel: [0.1, 0.08, 0] as V3 };

/** An ellipsoid along the axis a-b. w = radius to the side, d = radius in depth. */
type Shape = { a: V3; b: V3; w: number; d: number; bone: number; muscle: number; tip: number; fat: number };
const T = (n: (typeof BONE)[number]) => BONE.indexOf(n);
const arm = (t: number, z: number, outside = 0): V3 => [SHOULDER[0] + t * S2 + outside * S2, SHOULDER[1] - t * S2 + outside * S2, z];
const forearm = (t: number, z: number): V3 => [ELBOW[0] + t * S2, ELBOW[1] - t * S2, z];

function shapeLeft(female: boolean): Shape[] {
  const v: Shape[] = [];
  const o = (id: string | null, bone: (typeof BONE)[number], a: V3, b: V3, w: number, d: number, fat = 0.5, tip = 1.08) => v.push({ a, b, w, d, bone: T(bone), muscle: id ? MUSCLE.indexOf(id) : -1, tip, fat });
  const m = female ? 0.9 : 1;
  // legs
  o(null, 'thighL', [0.098, 0.97, 0.004], [0.105, 0.5, 0.01], 0.062, 0.064, 0.6, 1.1);
  o('quadriceps', 'thighL', [0.105, 0.92, 0.045], [0.107, 0.535, 0.045], 0.043 * m, 0.04 * m, 0.6);
  o('quadriceps', 'thighL', [0.15, 0.87, 0.012], [0.137, 0.55, 0.025], 0.036 * m, 0.045 * m, 0.6);
  o('quadriceps', 'thighL', [0.088, 0.74, 0.032], [0.076, 0.525, 0.036], 0.031 * m, 0.032 * m, 0.4);
  o('hamstring', 'thighL', [0.125, 0.87, -0.04], [0.128, 0.53, -0.028], 0.034 * m, 0.036 * m, 0.6);
  o('hamstring', 'thighL', [0.082, 0.87, -0.042], [0.08, 0.52, -0.028], 0.033 * m, 0.036 * m, 0.6);
  o('adductor', 'thighL', [0.052, 0.9, 0.004], [0.084, 0.62, 0.004], 0.04 * m, 0.05 * m, 0.7);
  o('gluteus_maximus', 'pelvis', [0.072, 1.0, -0.056], [0.1, 0.86, -0.052], 0.068, 0.06, 0.8, 1.15);
  o('gluteus_medius', 'pelvis', [0.108, 1.04, -0.018], [0.142, 0.9, -0.01], 0.032, 0.055, 0.7);
  o(null, 'thighL', [0.106, 0.535, 0.05], [0.106, 0.47, 0.048], 0.027, 0.02, 0.1);
  o(null, 'calfL', [0.104, 0.52, 0.01], [0.1, 0.07, -0.004], 0.036, 0.036, 0.2, 1.05);
  o(null, 'calfL', [0.112, 0.46, 0.022], [0.106, 0.16, 0.014], 0.022, 0.023, 0.2);
  o('calf', 'calfL', [0.079, 0.485, -0.026], [0.084, 0.29, -0.032], 0.033 * m, 0.037 * m, 0.25);
  o('calf', 'calfL', [0.128, 0.485, -0.026], [0.124, 0.31, -0.03], 0.031 * m, 0.034 * m, 0.25);
  o('soleus', 'calfL', [0.103, 0.42, -0.012], [0.1, 0.15, -0.02], 0.039 * m, 0.027 * m, 0.2);
  o(null, 'footL', [0.1, 0.1, -0.012], [0.1, 0.035, -0.03], 0.034, 0.038, 0, 1.2);
  o(null, 'footL', [0.1, 0.03, -0.045], [0.112, 0.022, 0.165], 0.043, 0.042, 0, 1.12);
  // trunk
  o('chest', 'chest', [0.014, 1.36, 0.075], [0.158, 1.39, 0.042], 0.055, 0.029, 0.4, 1.06);
  o('chest', 'chest', [0.016, 1.41, 0.062], [0.165, 1.415, 0.032], 0.032, 0.026, 0.3, 1.05);
  o(null, 'chest', [0.0, 1.435, 0.0], [0.172, 1.43, -0.012], 0.046, 0.056, 0.2, 1.1);
  o(null, 'chest', [0.115, 1.42, -0.012], [0.128, 1.2, -0.008], 0.036, 0.062, 0.5, 1.05);
  for (const [y, w] of [[1.215, 0.031], [1.15, 0.032], [1.085, 0.032]]) o('abs', y > 1.1 ? 'chest' : 'pelvis', [0.032, y + 0.03, 0.089], [0.032, y - 0.03, 0.089], w, 0.017, 1, 1.05);
  o('abs', 'pelvis', [0.03, 1.06, 0.08], [0.022, 0.93, 0.07], 0.034, 0.018, 1);
  o('oblique', 'chest', [0.108, 1.24, 0.035], [0.1, 1.08, 0.035], 0.03, 0.05, 1);
  o('oblique', 'pelvis', [0.105, 1.13, 0.02], [0.118, 1.0, 0.018], 0.032, 0.058, 1);
  o('latissimus', 'chest', [0.142, 1.375, -0.042], [0.07, 1.1, -0.055], 0.048 * m, 0.036 * m, 0.6);
  o('latissimus', 'chest', [0.15, 1.37, -0.02], [0.118, 1.19, -0.018], 0.03 * m, 0.05 * m, 0.6);
  o('trapezius', 'chest', [0.016, 1.55, -0.024], [0.165, 1.452, -0.02], 0.026, 0.032, 0.2);
  o('trapezius', 'chest', [0.022, 1.46, -0.075], [0.014, 1.22, -0.088], 0.036, 0.018, 0.4);
  o('rhomboid', 'chest', [0.035, 1.39, -0.082], [0.09, 1.31, -0.08], 0.042, 0.02, 0.4);
  o('erector_spinae', 'chest', [0.036, 1.27, -0.078], [0.036, 1.08, -0.074], 0.027, 0.025, 0.5);
  o('erector_spinae', 'pelvis', [0.036, 1.14, -0.076], [0.038, 0.99, -0.068], 0.028, 0.025, 0.5);
  // arms, in a pose opened 45 degrees
  o('front_deltoid', 'armL', arm(-0.02, 0.026), arm(0.125, 0.018), 0.029 * m, 0.028 * m, 0.4);
  o('side_deltoid', 'armL', arm(-0.03, -0.006, 0.012), arm(0.14, -0.006, 0.014), 0.033 * m, 0.037 * m, 0.4);
  o('rear_deltoid', 'armL', arm(-0.02, -0.042), arm(0.12, -0.034), 0.028 * m, 0.027 * m, 0.4);
  o(null, 'armL', arm(0, -0.01), arm(0.3, -0.01), 0.028, 0.028, 0.4);
  o('biceps', 'armL', arm(0.075, 0.014, -0.004), arm(0.265, 0.012, -0.004), 0.027 * m, 0.027 * m, 0.4);
  o('triceps', 'armL', arm(0.06, -0.034, -0.002), arm(0.255, -0.028, 0), 0.032 * m, 0.028 * m, 0.7);
  o('brachialis', 'armL', arm(0.15, -0.004, 0.016), arm(0.285, -0.002, 0.012), 0.019 * m, 0.022 * m, 0.4);
  o(null, 'forearmL', forearm(-0.01, -0.01), forearm(0.25, -0.002), 0.024, 0.024, 0.2, 1.05);
  o('forearms', 'forearmL', forearm(-0.005, 0.004), forearm(0.175, 0.004), 0.031 * m, 0.026 * m, 0.25);
  o('forearms', 'forearmL', forearm(0, -0.022), forearm(0.165, -0.014), 0.026 * m, 0.022 * m, 0.25);
  o(null, 'forearmL', forearm(0.255, 0.0), forearm(0.325, 0.004), 0.017, 0.038, 0, 1.15);
  o(null, 'forearmL', forearm(0.315, 0.0), forearm(0.405, 0.012), 0.013, 0.032, 0, 1.08);
  o(null, 'forearmL', forearm(0.265, 0.03), forearm(0.335, 0.06), 0.012, 0.013, 0, 1.1);
  return v;
}
function allShapes(female: boolean): Shape[] {
  const left = shapeLeft(female), flip = (p: V3): V3 => [-p[0], p[1], p[2]];
  const right = left.map((k) => { const n = BONE[k.bone]; return { ...k, a: flip(k.a), b: flip(k.b), bone: n.endsWith('L') ? T((n.slice(0, -1) + 'R') as any) : k.bone }; });
  const t = (bone: 'pelvis' | 'chest' | 'head', a: V3, b: V3, w: number, d: number, fat: number, tip = 1): Shape => ({ a, b, w, d, bone: T(bone), muscle: -1, tip, fat });
  const middle = [
    t('chest', [0, 1.49, -0.005], [0, 1.1, 0.005], 0.142, 0.1, 0.6), t('pelvis', [0, 1.2, 0.004], [0, 0.95, 0.004], 0.118, 0.086, 1), t('pelvis', [0, 1.05, 0], [0, 0.88, 0], 0.128, 0.08, 0.8, 1.05),
    t('chest', [0, 1.45, -0.02], [0, 1.57, 0], 0.05, 0.053, 0.3, 1.25), t('head', [0, 1.752, 0.008], [0, 1.545, 0.012], 0.074, 0.093, 0.1), t('head', [0, 1.65, 0.04], [0, 1.538, 0.05], 0.05, 0.047, 0.2), t('head', [0.074, 1.665, 0.0], [0.076, 1.615, 0.004], 0.008, 0.017, 0), t('head', [-0.074, 1.665, 0.0], [-0.076, 1.615, 0.004], 0.008, 0.017, 0), t('head', [0, 1.665, 0.098], [0, 1.628, 0.108], 0.011, 0.012, 0),
  ];
  const v = [...middle, ...left, ...right];
  if (!female) return v;
  // Narrower shoulders, wider hips; a simplified average, not anyone's measurements.
  const width = (p: V3): V3 => { const y = p[1], shoulder = Math.min(1, Math.max(0, (y - 1.12) / 0.2)), hip = Math.exp(-(((y - 0.95) / 0.13) ** 2)); return [p[0] * (1 - 0.09 * shoulder + 0.07 * hip), y, p[2]]; };
  return v.map((k) => ({ ...k, a: width(k.a), b: width(k.b), w: k.bone <= 1 && k.muscle < 0 ? k.w * ((k.a[1] + k.b[1]) / 2 > 1.12 ? 0.9 : (k.a[1] + k.b[1]) / 2 < 1 ? 1.06 : 0.94) : k.w }));
}

const basis = (from: any, to: any, front: any, m = new THREE.Matrix4()) => {
  const y = new THREE.Vector3().subVectors(to, from).normalize(), x = new THREE.Vector3().crossVectors(y, front).normalize(), z = new THREE.Vector3().crossVectors(x, y);
  return m.makeBasis(x, y, z).setPosition(from);
};
const vec = (p: V3, mirror = 1) => new THREE.Vector3(p[0] * mirror, p[1], p[2]);
const Z = new THREE.Vector3(0, 0, 1);

/** The pair of joints for each bone in the base pose. */
function skeletonBase(arm = 0, leg = 0): any[] {
  const v = (x: number, y: number, z: number) => new THREE.Vector3(x, y, z), out = (p: V3, c: number, d: number) => vec([p[0] + d, p[1], p[2]], c), foot = (c: number) => [
    basis(out(JOINT.pelvis, c, leg), out(JOINT.knee, c, leg), Z), basis(out(JOINT.knee, c, leg), out(JOINT.heel, c, leg), Z), basis(out(JOINT.heel, c, leg), out(JOINT.heel, c, leg).setY(0), Z)];
  const hand = (c: number) => [basis(out(SHOULDER, c, arm), out(ELBOW, c, arm), Z), basis(out(ELBOW, c, arm), out(HAND, c, arm), Z)];
  return [basis(v(0, 0.93, 0), v(0, 1.15, 0), Z), basis(v(0, 1.12, 0), v(0, 1.45, 0), Z), basis(v(0, 1.53, -0.01), v(0, 1.75, -0.01), Z), ...hand(1), ...hand(-1), ...foot(1), ...foot(-1)];
}

const cacheGeometry = new Map<boolean, any>();
/** A smooth surface around all shapes, with skeleton and muscle weights per vertex. */
export function bodyGeometry(female: boolean): any {
  const has = cacheGeometry.get(female);
  if (has) return has;
  const S = 0.0115, origin: V3 = [-0.72, -0.03, -0.17], n: V3 = [Math.ceil(1.44 / S), Math.ceil(1.86 / S), Math.ceil(0.41 / S)], K = 0.0085, margin = 0.042;
  const total = new Float32Array(n[0] * n[1] * n[2]), shape = allShapes(female);
  const ready = shape.map((q) => {
    const a = vec(q.a), b = vec(q.b), h = (a.distanceTo(b) / 2) * q.tip, m = basis(a, b, Z).setPosition(a.clone().add(b).multiplyScalar(0.5)).invert();
    return { q, e: m.elements, r: [q.w, h, q.d] as V3, c: a.add(b).multiplyScalar(0.5), far: Math.max(q.w, h, q.d) + margin };
  });
  const distance = (s: (typeof ready)[number], x: number, y: number, z: number) => {
    const e = s.e, px = e[0] * x + e[4] * y + e[8] * z + e[12], py = e[1] * x + e[5] * y + e[9] * z + e[13], pz = e[2] * x + e[6] * y + e[10] * z + e[14], [rx, ry, rz] = s.r;
    const k0 = Math.hypot(px / rx, py / ry, pz / rz), k1 = Math.hypot(px / (rx * rx), py / (ry * ry), pz / (rz * rz));
    return k1 < 1e-6 ? -Math.min(rx, ry, rz) : (k0 * (k0 - 1)) / k1;
  };
  for (const s of ready) {
    const lo = [0, 1, 2].map((i) => Math.max(0, Math.floor((s.c.getComponent(i) - s.far - origin[i]) / S))), hi = [0, 1, 2].map((i) => Math.min(n[i] - 1, Math.ceil((s.c.getComponent(i) + s.far - origin[i]) / S)));
    for (let k = lo[2]; k <= hi[2]; k++) for (let j = lo[1]; j <= hi[1]; j++) for (let i = lo[0]; i <= hi[0]; i++) {
      const d = distance(s, origin[0] + i * S, origin[1] + j * S, origin[2] + k * S);
      if (d < margin) total[i + n[0] * (j + n[1] * k)] += Math.exp(-d / K);
    }
  }
  const field = (i: number, j: number, k: number) => { const s = total[i + n[0] * (j + n[1] * k)], d = s > 0 ? -K * Math.log(s) : 0.05; return Math.max(Math.min(d, 0.05), -(origin[1] + j * S)); };
  // Surface nets: one vertex per cell the surface passes through.
  const serial = new Int32Array(total.length).fill(-1), pos: number[] = [], index: number[] = [], corner = new Float32Array(8);
  for (let k = 0; k < n[2] - 1; k++) for (let j = 0; j < n[1] - 1; j++) for (let i = 0; i < n[0] - 1; i++) {
    let mask = 0;
    for (let c = 0; c < 8; c++) { corner[c] = field(i + (c & 1), j + ((c >> 1) & 1), k + (c >> 2)); if (corner[c] < 0) mask |= 1 << c; }
    if (mask === 0 || mask === 255) continue;
    let x = 0, y = 0, z = 0, m = 0;
    for (let c = 0; c < 8; c++) for (const b of [1, 2, 4]) if (!(c & b)) { const p = corner[c], q = corner[c | b]; if (p < 0 === q < 0) continue; const t = p / (p - q); x += (c & 1) + (b === 1 ? t : 0); y += ((c >> 1) & 1) + (b === 2 ? t : 0); z += (c >> 2) + (b === 4 ? t : 0); m++; }
    serial[i + n[0] * (j + n[1] * k)] = pos.length / 3;
    pos.push(origin[0] + (i + x / m) * S, Math.max(0, origin[1] + (j + y / m) * S), origin[2] + (k + z / m) * S);
  }
  const no = (i: number, j: number, k: number) => serial[i + n[0] * (j + n[1] * k)], box = (a: number, b: number, c: number, d: number, flip: boolean) => { if (a < 0 || b < 0 || c < 0 || d < 0) return; flip ? index.push(a, c, b, a, d, c) : index.push(a, b, c, a, c, d); };
  for (let k = 1; k < n[2] - 1; k++) for (let j = 1; j < n[1] - 1; j++) for (let i = 1; i < n[0] - 1; i++) {
    const p = field(i, j, k) < 0;
    if (p !== field(i + 1, j, k) < 0) box(no(i, j - 1, k - 1), no(i, j, k - 1), no(i, j, k), no(i, j - 1, k), !p);
    if (p !== field(i, j + 1, k) < 0) box(no(i - 1, j, k - 1), no(i - 1, j, k), no(i, j, k), no(i, j, k - 1), !p);
    if (p !== field(i, j, k + 1) < 0) box(no(i - 1, j - 1, k), no(i, j - 1, k), no(i, j, k), no(i - 1, j, k), !p);
  }
  const many = pos.length / 3, si = new Uint16Array(many * 4), sw = new Float32Array(many * 4), oi = new Float32Array(many * 2), ow = new Float32Array(many * 2), or = new Float32Array(many * 2), fat = new Float32Array(many);
  const bt = new Float32Array(BONE.length), bo = new Float32Array(MUSCLE.length), br = new Float32Array(MUSCLE.length);
  for (let v = 0; v < many; v++) {
    bt.fill(0); bo.fill(0); br.fill(0); let tl = 0, wl = 0, to = 0;
    const x = pos[3 * v], y = pos[3 * v + 1], z = pos[3 * v + 2];
    for (const s of ready) {
      if (Math.abs(x - s.c.x) > s.far + 0.05 || Math.abs(y - s.c.y) > s.far + 0.05 || Math.abs(z - s.c.z) > s.far + 0.05) continue;
      const d = Math.max(0, distance(s, x, y, z)), w = Math.exp(-d / 0.017), t = Math.exp(-d / 0.007);
      bt[s.q.bone] += w; tl += w * s.q.fat; wl += w; to += t;
      if (s.q.muscle >= 0) { bo[s.q.muscle] += t; br[s.q.muscle] += t * Math.min(s.q.w, s.q.d); }
    }
    const order = [...bt.keys()].sort((p, q) => bt[q] - bt[p]).slice(0, 4), jw = order.reduce((p, q) => p + bt[q], 0) || 1;
    order.forEach((q, i) => { si[4 * v + i] = q; sw[4 * v + i] = bt[q] / jw; });
    const uo = [...bo.keys()].sort((p, q) => bo[q] - bo[p]).slice(0, 2);
    uo.forEach((q, i) => { oi[2 * v + i] = q; ow[2 * v + i] = bo[q] / (to || 1); or[2 * v + i] = br[q] / (to || 1); });
    fat[v] = wl ? tl / wl : 0;
  }
  const g = new THREE.BufferGeometry();
  g.setAttribute('position', new THREE.Float32BufferAttribute(pos, 3));
  g.setAttribute('skinIndex', new THREE.Uint16BufferAttribute(si, 4)); g.setAttribute('skinWeight', new THREE.Float32BufferAttribute(sw, 4));
  g.setIndex(index); g.computeVertexNormals(); g.userData.shape = prepare(new Float32Array(pos), g.index.array, g.attributes.normal.array, si, sw, oi, ow, or, fat, female);
  cacheGeometry.set(female, g);
  return g;
}

// ---------- from numbers to a shape ----------
export const GIRTH = ['chest', 'waist', 'hips', 'arm', 'thigh'] as const;
export type Girth = Record<(typeof GIRTH)[number], number>;
export type Build = { female: boolean; height: number; weight: number; fat: number; girth?: Partial<Girth> };
/** `growth` is the change of each muscle relative to day one; `fatKg` is the fat mass now. */
export type View = { growth: number[]; fatKg: number; build: Build };
/** The mesh is modelled at 175 cm. Densities are the usual two-compartment values for fat and fat-free tissue, in kg per cubic metre. */
const MESH_CM = 175, FAT_DENSITY = 900, LEAN_DENSITY = 1100, SKIN_M2 = 1.9, MESH_FAT_KG = 5;
const clamp = (x: number, a = 0, b = 1) => Math.min(b, Math.max(a, x)), smooth = (x: number) => { const t = clamp(x); return t * t * (3 - 2 * t); };
type State = { muscle: Float32Array; fat: number; frame: number; soft: number; scale: Girth };
type Base = ReturnType<typeof prepare>;

/** Everything about a vertex that never changes: which limb it follows, how much muscle lies under it, and where fat settles. */
function prepare(pos: Float32Array, index: ArrayLike<number>, normal: ArrayLike<number>, si: Uint16Array, sw: Float32Array, muscle: Float32Array, weight: Float32Array, radius: Float32Array, fat: Float32Array, female: boolean) {
  const n = pos.length / 3, limb = new Int8Array(n), share = new Float32Array(n), axis = new Float32Array(3 * n), along = new Float32Array(n), reach = new Float32Array(n), body = new Float32Array(n);
  const LINE: Record<string, [V3, V3, number]> = { arm: [SHOULDER, ELBOW, 0], forearm: [ELBOW, HAND, 1], thigh: [JOINT.pelvis, JOINT.knee, 2], calf: [JOINT.knee, JOINT.heel, 3], foot: [JOINT.heel, [JOINT.heel[0], 0, 0], 4] };
  for (let v = 0; v < n; v++) {
    const w = new Float32Array(BONE.length); for (let q = 0; q < 4; q++) w[si[4 * v + q]] += sw[4 * v + q];
    let best = -1, top = 0, total = 0; for (let b = 3; b < BONE.length; b++) { total += w[b]; if (w[b] > top) { top = w[b]; best = b; } }
    share[v] = total; body[v] = clamp(1 - w[2] * 1.4);
    const thick = weight[2 * v] * radius[2 * v] + weight[2 * v + 1] * radius[2 * v + 1], held = weight[2 * v] + weight[2 * v + 1]; reach[v] = held > 0 ? 2.2 * (thick / held) * (1 - total) : 0;
    if (best < 0) { limb[v] = -1; continue; }
    const name = BONE[best], side = name.endsWith('L') ? 1 : -1, [a, b, kind] = LINE[name.slice(0, -1)], ax = a[0] * side, bx = b[0] * side;
    const d = [bx - ax, b[1] - a[1], b[2] - a[2]], t = clamp(((pos[3 * v] - ax) * d[0] + (pos[3 * v + 1] - a[1]) * d[1] + (pos[3 * v + 2] - a[2]) * d[2]) / (d[0] ** 2 + d[1] ** 2 + d[2] ** 2));
    limb[v] = side * (kind + 1); along[v] = t; axis.set([ax + d[0] * t, a[1] + d[1] * t, a[2] + d[2] * t], 3 * v);
    // In a limb all muscles lie around one bone, so growing volume pushes the surface out over the whole radius.
    reach[v] += total * Math.hypot(pos[3 * v] - axis[3 * v], pos[3 * v + 1] - axis[3 * v + 1], pos[3 * v + 2] - axis[3 * v + 2]) * (kind < 4 ? 1 : 0);
  }
  // Fat pattern: more on the belly in men, more on hips and thighs in women. A visual assumption, scaled so its mean over the skin is 1.
  const area = new Float32Array(n); let sum = 0, all = 0;
  for (let f = 0; f < index.length; f += 3) { const [a, b, c] = [3 * index[f], 3 * index[f + 1], 3 * index[f + 2]], ux = pos[b] - pos[a], uy = pos[b + 1] - pos[a + 1], uz = pos[b + 2] - pos[a + 2], wx = pos[c] - pos[a], wy = pos[c + 1] - pos[a + 1], wz = pos[c + 2] - pos[a + 2], s = Math.hypot(uy * wz - uz * wy, uz * wx - ux * wz, ux * wy - uy * wx) / 6; for (const q of [a, b, c]) area[q / 3] += s; }
  const pattern = fat.map((x, v) => {
    const y = pos[3 * v + 1], z = normal[3 * v + 2], belly = Math.exp(-(((y - 1.08) / 0.13) ** 2)) * (1 - share[v]), low = Math.exp(-(((y - 0.86) / 0.16) ** 2));
    return Math.max(0, x) * (1 + (female ? 0.35 : 0.9) * belly * (0.45 + 0.55 * z) + (female ? 0.8 : 0.1) * low);
  });
  // Fat and the muscle under it change gradually along the skin, so neither may jump from one muscle to the next.
  const even = (x: Float32Array, rounds: number) => { const add = new Float32Array(n), many = new Float32Array(n); for (let k = 0; k < rounds; k++) { add.fill(0); many.fill(0); for (let f = 0; f < index.length; f += 3) for (let q = 0; q < 3; q++) { const a = index[f + q]; add[a] += x[index[f + ((q + 1) % 3)]]; many[a]++; } for (let v = 0; v < n; v++) x[v] = (x[v] + (many[v] ? add[v] / many[v] : x[v])) / 2; } };
  even(pattern, 60);
  for (let v = 0; v < n; v++) { sum += pattern[v] * area[v]; all += area[v]; } for (let v = 0; v < n; v++) pattern[v] *= all / sum;
  // The same surface with the grooves between muscles smoothed away, for people with little muscle or more fat over it.
  let soft = pos.slice(); const add = new Float32Array(3 * n), many = new Float32Array(n);
  for (let round = 0; round < 240; round++) {
    add.fill(0); many.fill(0);
    for (let f = 0; f < index.length; f += 3) for (let q = 0; q < 3; q++) { const a = index[f + q], b = index[f + ((q + 1) % 3)]; for (let c = 0; c < 3; c++) add[3 * a + c] += soft[3 * b + c]; many[a]++; }
    const k = round % 2 ? -0.67 : 0.63, next = soft.slice(); for (let v = 0; v < n; v++) for (let c = 0; c < 3; c++) next[3 * v + c] += k * (add[3 * v + c] / (many[v] || 1) - (many[v] ? soft[3 * v + c] : 0)); soft = next;
  }
  // Only the depth changes, so clothes painted on the surface keep straight edges.
  const flat = new Float32Array(3 * n); normals(soft, index, flat);
  for (let v = 0; v < n; v++) { const i = 3 * v, d = (soft[i] - pos[i]) * flat[i] + (soft[i + 1] - pos[i + 1]) * flat[i + 1] + (soft[i + 2] - pos[i + 2]) * flat[i + 2]; for (let c = 0; c < 3; c++) soft[i + c] = pos[i + c] + flat[i + c] * d; }
  // Around the belly, fat bridges the steps between muscles: every height becomes one smooth closed curve without hollows.
  const NY = 40, NA = 60, Y0 = 0.9, DY = 0.0125, ring = new Float32Array(NY * NA), turn = (v: number) => ((Math.atan2(pos[3 * v], pos[3 * v + 2]) / (2 * Math.PI) + 1) % 1) * NA, trunk = (v: number) => share[v] < 0.5 && pos[3 * v + 1] > Y0 && pos[3 * v + 1] < Y0 + DY * (NY - 1);
  for (let v = 0; v < n; v++) if (trunk(v)) { const i = Math.round((pos[3 * v + 1] - Y0) / DY) * NA + (Math.round(turn(v)) % NA); ring[i] = Math.max(ring[i], Math.hypot(pos[3 * v], pos[3 * v + 2])); }
  for (let y = 0; y < NY; y++) {
    const r = ring.subarray(y * NA, (y + 1) * NA), angle = (2 * Math.PI) / NA;
    for (let round = 0; round < 3; round++) for (let k = 0; k < NA; k++) for (let p = 1; p < 16; p++) for (let q = 1; q < 16; q++) { const a = r[(k - p + NA) % NA], c = r[(k + q) % NA]; if (a && c && p + q < NA / 2) r[k] = Math.max(r[k], (a * c * Math.sin((p + q) * angle)) / (a * Math.sin(p * angle) + c * Math.sin(q * angle))); }
  }
  for (let round = 0; round < 6; round++) { const old = ring.slice(), at = (y: number, k: number) => old[Math.min(NY - 1, Math.max(0, y)) * NA + ((k + NA) % NA)]; for (let y = 0; y < NY; y++) for (let k = 0; k < NA; k++) ring[y * NA + k] = (4 * at(y, k) + at(y, k - 1) + at(y, k + 1) + at(y - 1, k) + at(y + 1, k)) / 8; }
  for (let v = 0; v < n; v++) if (trunk(v)) {
    const h = (pos[3 * v + 1] - Y0) / DY, y = Math.floor(h), k = turn(v), a = Math.floor(k), at = (i: number, j: number) => ring[Math.min(NY - 1, i) * NA + (j % NA)], goal = (at(y, a) * (1 - k + a) + at(y, a + 1) * (k - a)) * (1 - h + y) + (at(y + 1, a) * (1 - k + a) + at(y + 1, a + 1) * (k - a)) * (h - y);
    const f = smooth((pos[3 * v + 1] - 0.93) / 0.07) * (1 - smooth((pos[3 * v + 1] - 1.16) / 0.16)) * (1 - smooth(share[v] * 2)), w = 1 + f * (goal / (Math.hypot(soft[3 * v], soft[3 * v + 2]) || 1) - 1); soft[3 * v] *= w; soft[3 * v + 2] *= w; soft[3 * v + 1] += f * (pos[3 * v + 1] - soft[3 * v + 1]);
  }
  normals(soft, index, flat);
  // A knee is bone and tendon, so it hardly grows.
  const knee = share.map((w, v) => (Math.abs(limb[v]) >= 3 ? w : 0) * Math.exp(-(((pos[3 * v + 1] - JOINT.knee[1]) / 0.055) ** 2)));
  for (let v = 0; v < n; v++) reach[v] *= 1 - 0.75 * knee[v];
  // The abdominal wall is a thin sheet, so it thickens less than a limb.
  for (let v = 0; v < n; v++) reach[v] *= 1 - 0.6 * (1 - share[v]) * Math.exp(-(((pos[3 * v + 1] - 1.08) / 0.12) ** 2));
  even(reach, 10);
  const covered = pattern.map((x, v) => smooth(x * 1.6) * smooth((pos[3 * v + 1] - 0.09) / 0.05) * body[v]);
  // The waistband always lies smoothly over the hips, and a bent knee must not fold.
  const band = share.map((w, v) => knee[v] + 0.8 * (1 - w) * Math.exp(-(((pos[3 * v + 1] - 1.03) / 0.045) ** 2)));
  even(covered, 20);
  return { pos, soft, flat, covered, band, normal: Float32Array.from(normal), index, limb, share, axis, along, reach, body, muscle, weight, pattern, female };
}

const TORSO: [number, (s: Girth) => number][] = [[0.93, (s) => s.hips], [1.1, (s) => s.waist], [1.31, (s) => s.chest], [1.43, (s) => 1 + (s.chest - 1) * 0.6], [1.54, () => 1]];
const torso = (y: number, s: Girth): number => {
  if (y <= TORSO[0][0]) return TORSO[0][1](s);
  for (let i = 1; i < TORSO.length; i++) if (y < TORSO[i][0]) { const a = TORSO[i - 1], b = TORSO[i]; return a[1](s) + (b[1](s) - a[1](s)) * smooth((y - a[0]) / (b[0] - a[0])); }
  return 1;
};
/** How far the shoulder and hip joints move outward when the trunk becomes wider. */
const jointShift = (s: State) => ({ arm: SHOULDER[0] * (torso(SHOULDER[1], s.scale) * (1 + (s.frame - 1) * 0.6) - 1), leg: JOINT.pelvis[0] * (1 + (s.scale.hips * s.frame - 1) * 0.6) - JOINT.pelvis[0] });

/** Writes the surface for one state into `out`. */
function deform(b: Base, s: State, out: Float32Array) {
  const root = Float32Array.from(s.muscle, (m) => Math.sqrt(Math.max(0.2, m)) - 1), fat = (s.fat - MESH_FAT_KG) / FAT_DENSITY / SKIN_M2, move = jointShift(s), g = s.scale;
  for (let v = 0; v < b.limb.length; v++) {
    const i = 3 * v, m = Math.max(s.soft * b.covered[v], b.band[v]), push = b.reach[v] * (b.weight[2 * v] * root[b.muscle[2 * v]] + b.weight[2 * v + 1] * root[b.muscle[2 * v + 1]]) + Math.max(-0.006, fat * b.pattern[v]);
    const at = (c: number) => b.pos[i + c] + (b.soft[i + c] - b.pos[i + c]) * m + (b.normal[i + c] + (b.flat[i + c] - b.normal[i + c]) * m) * push, x = at(0), y = at(1), z = at(2);
    const t = torso(y, g) * (1 - (b.female ? 0.11 : 0.08) * Math.exp(-(((y - 1.11) / 0.09) ** 2))) * (1 + (s.frame - 1) * b.body[v] * (1 - smooth((y - 1.4) / 0.14))), w = b.share[v]; let px = x * t, py = y, pz = z * t;
    if (w > 0) {
      const k = Math.abs(b.limb[v]) - 1, side = Math.sign(b.limb[v]), h = b.along[v];
      const f = k === 0 ? g.arm : k === 1 ? 1 + (g.arm - 1) * 0.6 * (1 - h) : k === 2 ? (h < 0.35 ? g.hips + (g.thigh - g.hips) * smooth(h / 0.35) : 1 + (g.thigh - 1) * (1 - 0.6 * smooth((h - 0.5) / 0.5))) : k === 3 ? 1 + (g.thigh - 1) * 0.4 * (1 - smooth(h)) : 1;
      const lx = b.axis[i] + (x - b.axis[i]) * f + side * (k < 2 ? move.arm : move.leg), ly = b.axis[i + 1] + (y - b.axis[i + 1]) * f, lz = b.axis[i + 2] + (z - b.axis[i + 2]) * f;
      px += (lx - px) * w; py += (ly - py) * w; pz += (lz - pz) * w;
    }
    out[i] = px; out[i + 1] = Math.max(0, py); out[i + 2] = pz;
  }
}
function normals(p: Float32Array, index: ArrayLike<number>, out: Float32Array) {
  out.fill(0);
  for (let f = 0; f < index.length; f += 3) {
    const a = 3 * index[f], b = 3 * index[f + 1], c = 3 * index[f + 2], ux = p[b] - p[a], uy = p[b + 1] - p[a + 1], uz = p[b + 2] - p[a + 2], wx = p[c] - p[a], wy = p[c + 1] - p[a + 1], wz = p[c + 2] - p[a + 2];
    const x = uy * wz - uz * wy, y = uz * wx - ux * wz, z = ux * wy - uy * wx;
    out[a] += x; out[a + 1] += y; out[a + 2] += z; out[b] += x; out[b + 1] += y; out[b + 2] += z; out[c] += x; out[c + 1] += y; out[c + 2] += z;
  }
  for (let i = 0; i < out.length; i += 3) { const l = Math.hypot(out[i], out[i + 1], out[i + 2]) || 1; out[i] /= l; out[i + 1] /= l; out[i + 2] /= l; }
}
function volume(p: Float32Array, index: ArrayLike<number>): number {
  let v = 0;
  for (let f = 0; f < index.length; f += 3) { const a = 3 * index[f], b = 3 * index[f + 1], c = 3 * index[f + 2]; v += p[a] * (p[b + 1] * p[c + 2] - p[b + 2] * p[c + 1]) + p[a + 1] * (p[b + 2] * p[c] - p[b] * p[c + 2]) + p[a + 2] * (p[b] * p[c + 1] - p[b + 1] * p[c]); }
  return Math.abs(v) / 6;
}
/** Length of a tape around the points, which is the edge of their convex hull. */
function tape(q: [number, number][]): number {
  q.sort((a, b) => a[0] - b[0] || a[1] - b[1]); const half = (v: [number, number][]) => { const h: [number, number][] = []; for (const p of v) { while (h.length > 1) { const [a, b] = [h[h.length - 2], h[h.length - 1]]; if ((b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0]) > 0) break; h.pop(); } h.push(p); } return h; };
  const h = [...half(q).slice(0, -1), ...half(q.slice().reverse()).slice(0, -1)]; let l = 0; h.forEach((a, i) => { const b = h[(i + 1) % h.length]; l += Math.hypot(a[0] - b[0], a[1] - b[1]); }); return l;
}
/** Tape measurements on the mesh, in metres at mesh size. */
function measureMesh(b: Base, p: Float32Array, move: { arm: number }): Girth {
  const cut: Record<string, [number, number][]> = { chest: [], waist: [], hips: [], arm: [], thigh: [] }, level = { chest: 1.31, waist: 1.1, hips: 0.93, thigh: 0.76 }, at = SHOULDER[0] + move.arm + 0.17 * S2, ay = SHOULDER[1] - 0.17 * S2;
  const slice = (list: [number, number][], f: number, h: (i: number) => number, u: (i: number) => [number, number]) => { for (let q = 0; q < 3; q++) { const a = 3 * b.index[f + q], c = 3 * b.index[f + ((q + 1) % 3)], x = h(a), y = h(c); if (x < 0 === y < 0) continue; const t = x / (x - y), [m, n] = u(a), [k, l] = u(c); list.push([m + (k - m) * t, n + (l - n) * t]); } };
  for (let f = 0; f < b.index.length; f += 3) {
    const v = b.index[f], k = Math.abs(b.limb[v]) - 1, arm = k >= 0 && k < 2 && b.share[v] > 0.5, y = p[3 * v + 1], flat = (i: number): [number, number] => [p[i], p[i + 2]];
    if (arm) { if (b.limb[v] > 0) slice(cut.arm, f, (i) => (p[i] - at) * S2 - (p[i + 1] - ay) * S2, (i) => [(p[i] - at) * S2 + (p[i + 1] - ay) * S2, p[i + 2]]); continue; }
    if (y < 0.7 || y > 1.36) continue;
    for (const id of ['chest', 'waist', 'hips'] as const) if (Math.abs(y - level[id]) < 0.03) slice(cut[id], f, (i) => p[i + 1] - level[id], flat);
    if (p[3 * v] > 0 && Math.abs(y - level.thigh) < 0.03) slice(cut.thigh, f, (i) => p[i + 1] - level.thigh, flat);
  }
  return Object.fromEntries(GIRTH.map((g) => [g, tape(cut[g])])) as Girth;
}

const ONE: Girth = { chest: 1, waist: 1, hips: 1, arm: 1, thigh: 1 };
const stateOf = (q: number, fatKg: number, shrink: number, growth: ArrayLike<number> | null, scale: Girth): State => {
  const fat = fatKg * shrink, mean = growth ? Array.from(growth).reduce((a, b) => a + b, 0) / growth.length : 0;
  return { muscle: Float32Array.from(MUSCLE, (_, i) => q * (1 + (growth?.[i] || 0))), fat, frame: 1 + (Math.sqrt(q) - 1) * 0.45, soft: clamp(smooth((fat - 7) / 16) + clamp((1 - q * (1 + mean)) * 1.5, 0, 0.7), 0, 1), scale };
};
export type Fit = { q: number; shrink: number; scale: Girth; girth: Girth; looksLikeKg: number };
const fits = new Map<string, Fit>();
/** Finds the starting muscle size that gives the mesh the volume of this person, then applies any tape measurements. */
export function fitBuild(w: Build): Fit {
  const key = JSON.stringify([w.female, w.height, w.weight, w.fat, w.girth ?? 0]), known = fits.get(key); if (known) return known;
  const b: Base = bodyGeometry(w.female).userData.shape, out = new Float32Array(b.pos.length), shrink = (MESH_CM / w.height) ** 3, fatKg = w.weight * w.fat, goal = (fatKg / FAT_DENSITY + (w.weight - fatKg) / LEAN_DENSITY) * shrink;
  let lo = 0.25, hi = 3.2; const at = (q: number, scale = ONE) => { const s = stateOf(q, fatKg, shrink, null, scale); deform(b, s, out); return s; };
  for (let i = 0; i < 11; i++) { const q = (lo + hi) / 2; at(q); if (volume(out, b.index) < goal) lo = q; else hi = q; }
  const q = (lo + hi) / 2, cm = w.height / MESH_CM * 100, scale = { ...ONE };
  let s = at(q), girth = measureMesh(b, out, jointShift(s));
  if (w.girth && Object.keys(w.girth).length) for (let i = 0; i < 4; i++) { for (const g of GIRTH) { const t = w.girth[g]; if (t) scale[g] = clamp(scale[g] * (t / (girth[g] * cm)), 0.55, 1.9); } s = at(q, scale); girth = measureMesh(b, out, jointShift(s)); }
  const f: Fit = { q, shrink, scale, girth: Object.fromEntries(GIRTH.map((g) => [g, girth[g] * cm])) as Girth, looksLikeKg: (w.weight * volume(out, b.index)) / goal };
  if (fits.size > 60) fits.clear(); fits.set(key, f); return f;
}
/** Largest difference between two figures that a tape would show, in centimetres. */
export function tapeGap(list: View[]): number { const g = list.map(measure); let m = 0; for (const a of g) for (const b of g) for (const k of GIRTH) m = Math.max(m, Math.abs(a[k] - b[k])); return m; }
/** Tape measurements of the figure at any moment of the simulation, in centimetres. */
export function measure(t: View): Girth {
  const f = fitBuild(t.build), b: Base = bodyGeometry(t.build.female).userData.shape, out = new Float32Array(b.pos.length), s = stateOf(f.q, t.fatKg, f.shrink, t.growth, f.scale);
  deform(b, s, out); const g = measureMesh(b, out, jointShift(s)); return Object.fromEntries(GIRTH.map((k) => [k, (g[k] * t.build.height) / 1.75 ])) as Girth;
}

const skinCloth = (female: boolean) => { const m = new THREE.MeshStandardMaterial({ color: '#c8b7a4', roughness: 0.6, metalness: 0 }), u = { uTop: { value: female ? 1 : 0 }, uCloth: { value: new THREE.Color('#2a3136') } };
  m.onBeforeCompile = (s: any) => {
    Object.assign(s.uniforms, u);
    s.vertexShader = s.vertexShader.replace('#include <common>', '#include <common>\nattribute vec3 aBase; varying vec3 vBase;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvBase = aBase;');
    s.fragmentShader = s.fragmentShader.replace('#include <common>', '#include <common>\nvarying vec3 vBase; uniform vec3 uCloth; uniform float uTop;')
      .replace('#include <color_fragment>', `#include <color_fragment>
        { float x = abs(vBase.x), y = vBase.y;
          float shorts = smoothstep(.738, .742, y) * (1. - smoothstep(1.028, 1.032, y)) * step(x, .24);
          float neck = 1.385 + .5 * max(0., x - .03), strap = smoothstep(.076, .078, x) * (1. - smoothstep(.112, .114, x));
          float upper = uTop * smoothstep(1.098, 1.102, y) * (1. - smoothstep(.183, .186, x)) * max(1. - smoothstep(-.002, .002, y - min(neck, 1.41)), strap);
          float shoe = 1. - smoothstep(.083, .087, y);
          diffuseColor.rgb = mix(diffuseColor.rgb, uCloth, max(max(shorts, upper), shoe));
          diffuseColor.rgb = mix(diffuseColor.rgb, vec3(.86), (1. - smoothstep(.017, .021, y)) * shoe); }`);
  }; return m; };

/** One figure with a skeleton. Its shape moves smoothly toward the numbers it is given. */
export class Body {
  group = new THREE.Group(); mesh: any; bone: any[]; bar = new THREE.Vector3(); female: boolean;
  #base: Base; #geo: any; #now: Float32Array | null = null; #goal: Float32Array | null = null; #move = { arm: 0, leg: 0 }; #wide = 0.17;
  constructor(female: boolean) {
    this.female = female; const from = bodyGeometry(female), g = (this.#geo = new THREE.BufferGeometry()); this.#base = from.userData.shape;
    for (const k of ['skinIndex', 'skinWeight']) g.setAttribute(k, from.attributes[k]); g.setAttribute('aBase', from.attributes.position); g.setIndex(from.index);
    g.setAttribute('position', from.attributes.position.clone().setUsage(THREE.DynamicDrawUsage)); g.setAttribute('normal', from.attributes.normal.clone().setUsage(THREE.DynamicDrawUsage));
    this.bone = skeletonBase().map((m) => { const b = new THREE.Bone(); b.matrixAutoUpdate = false; b.matrix.copy(m); return b; });
    this.mesh = new THREE.SkinnedMesh(g, skinCloth(female));
    this.mesh.castShadow = this.mesh.receiveShadow = true; this.mesh.frustumCulled = false;
    this.mesh.add(...this.bone); this.group.add(this.mesh);
    this.mesh.bind(new THREE.Skeleton(this.bone, skeletonBase().map((m) => m.invert())), new THREE.Matrix4());
  }
  edit(t: View, direct = false) {
    const f = fitBuild(t.build), s = stateOf(f.q, t.fatKg, f.shrink, t.growth, f.scale);
    this.#goal = Float32Array.from([...s.muscle, s.fat, s.frame, s.soft, ...GIRTH.map((g) => s.scale[g]), t.build.height / MESH_CM]);
    if (direct || !this.#now) { this.#now = this.#goal.slice(); this.#shape(); }
  }
  /** Returns true while the shape is still changing. */
  motion(dt: number): boolean {
    const now = this.#now, goal = this.#goal; if (!now || !goal) return false;
    const a = 1 - Math.exp(-dt * 7); let gap = 0;
    for (let i = 0; i < now.length; i++) gap = Math.max(gap, Math.abs(goal[i] - now[i]) / (i === MUSCLE.length ? 20 : 1));
    if (gap === 0) return false;
    if (gap < 0.0015) now.set(goal); else for (let i = 0; i < now.length; i++) now[i] += (goal[i] - now[i]) * a;
    this.#shape(); return gap >= 0.0015;
  }
  #shape() {
    const v = this.#now!, n = MUSCLE.length, s: State = { muscle: v.subarray(0, n), fat: v[n], frame: v[n + 1], soft: v[n + 2], scale: Object.fromEntries(GIRTH.map((g, i) => [g, v[n + 3 + i]])) as Girth };
    const p = this.#geo.attributes.position, q = this.#geo.attributes.normal; deform(this.#base, s, p.array); normals(p.array, this.#base.index, q.array); p.needsUpdate = q.needsUpdate = true;
    this.#move = jointShift(s); this.mesh.skeleton.boneInverses = skeletonBase(this.#move.arm, this.#move.leg).map((m) => m.invert()); this.group.scale.setScalar(v[v.length - 1]);
    this.#wide = 0; for (let i = 0; i < this.#base.limb.length; i++) { const y = p.array[3 * i + 1]; if (y > 0.8 && y < 1.0 && Math.abs(this.#base.limb[i]) !== 1 && Math.abs(this.#base.limb[i]) !== 2) this.#wide = Math.max(this.#wide, p.array[3 * i]); }
  }
  #place(i: number, from: any, to: any, front: any) { basis(from, to, front, this.bone[i].matrix); this.bone[i].matrixWorldNeedsUpdate = true; }
  /** The middle joint of two segments of fixed length; the pole sets which way it bends. */
  #bend(a: any, c: any, l1: number, l2: number, pole: any): any {
    const ac = new THREE.Vector3().subVectors(c, a), d = Math.min(ac.length(), (l1 + l2) * 0.9995); ac.normalize(); c.copy(a).addScaledVector(ac, d);
    const x = (l1 * l1 - l2 * l2 + d * d) / (2 * d), h = Math.sqrt(Math.max(0, l1 * l1 - x * x)), p = pole.clone().addScaledVector(ac, -pole.dot(ac)).normalize();
    return a.clone().addScaledVector(ac, x).addScaledVector(p, h);
  }
  /** s = squat depth 0-1. The trunk leans just enough to keep the bar over mid-foot. */
  pose(s: number, barbel: boolean, time = 0) {
    const r = Math.PI / 180, l1 = vec(JOINT.knee).distanceTo(vec(JOINT.heel)), l2 = vec(JOINT.pelvis).distanceTo(vec(JOINT.knee)), open = barbel ? 22 * r : 10 * r, width = (barbel ? 0.185 : 0.125) + this.#move.leg;
    const a = 34 * r * s, th = 100 * r * s, breath = Math.sin(time * 1.5) * 0.004;
    const hy = 0.08 + l1 * Math.cos(a) + l2 * Math.cos(th) - (barbel ? 0.012 : 0.004), hz = 0.02 * (1 - s) + (l1 * Math.sin(a) - l2 * Math.sin(th)) * 0.9;
    let lean = 2 * r;
    if (barbel) { lean = 5 * r; for (let i = 0; i < 12; i++) lean += (0.045 - (hz + 0.53 * Math.sin(lean) - 0.105 * Math.cos(lean))) * 1.3; }
    const chest = new THREE.Matrix4().makeRotationX(lean).setPosition(0, hy, hz), in_ = (x: number, y: number, z: number) => new THREE.Vector3(x, y - 0.93, z).applyMatrix4(chest), direction = (x: number, y: number, z: number) => new THREE.Vector3(x, y, z).transformDirection(chest), front = direction(0, 0, 1);
    this.#place(0, in_(0, 0.93, 0), in_(0, 1.15, 0), front); this.#place(1, in_(0, 1.12, 0), in_(0, 1.45, breath * 2), front);
    const neck = in_(0, 1.53, -0.01), upright = new THREE.Vector3(0, Math.cos(lean * 0.4), Math.sin(lean * 0.4)); this.#place(2, neck, neck.clone().add(upright), new THREE.Vector3(0, -upright.z, upright.y));
    if (barbel) this.bar.copy(in_(0, 1.46, -0.105));
    for (const [c, il, ik] of [[1, 3, 7], [-1, 5, 10]]) {
      const hip = in_((JOINT.pelvis[0] + this.#move.leg) * c, 0.93, 0), heel = new THREE.Vector3(width * c, 0.08, 0), to = new THREE.Vector3(Math.sin(open) * c, 0, Math.cos(open)), knee = this.#bend(heel, hip.clone(), l1, l2, to);
      this.#place(ik, hip, knee, to); this.#place(ik + 1, knee, heel, to); this.#place(ik + 2, heel, heel.clone().setY(0), to);
      const shoulder = in_((SHOULDER[0] + this.#move.arm) * c, SHOULDER[1] + breath, SHOULDER[2]), u1 = vec(SHOULDER).distanceTo(vec(ELBOW)), u2 = vec(ELBOW).distanceTo(vec(HAND));
      const hand = barbel ? new THREE.Vector3(0.43 * c, this.bar.y - 0.05, this.bar.z + 0.025) : new THREE.Vector3(Math.max(0.3, this.#wide + 0.085) * c, hy - 0.06 + breath, hz + 0.05), pole = barbel ? new THREE.Vector3(0.25 * c, -1, -0.45) : new THREE.Vector3(0.5 * c, 0, -1);
      const elbow = this.#bend(shoulder, hand, u1, u2, pole), dp = barbel ? new THREE.Vector3(-0.2 * c, 0.3, 1) : new THREE.Vector3(0.35 * c, 0, 1); this.#place(il, shoulder, elbow, dp); this.#place(il + 1, elbow, hand, dp);
    }
  }
  remove() { this.#geo.dispose(); this.mesh.material.dispose(); this.mesh.skeleton.dispose(); this.group.removeFromParent(); }
}
