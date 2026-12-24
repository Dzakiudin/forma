// An illustrative figure: the 21 simulated muscles as ellipsoids, merged into one surface and given a skeleton.
// Muscle placement and shape are visual assumptions. What comes from the simulation: growth of each muscle and fat mass.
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
function skeletonBase(): any[] {
  const v = (x: number, y: number, z: number) => new THREE.Vector3(x, y, z), foot = (c: number) => [
    basis(vec(JOINT.pelvis, c), vec(JOINT.knee, c), Z), basis(vec(JOINT.knee, c), vec(JOINT.heel, c), Z), basis(vec(JOINT.heel, c), vec(JOINT.heel, c).setY(0), Z)];
  const hand = (c: number) => [basis(vec(SHOULDER, c), vec(ELBOW, c), Z), basis(vec(ELBOW, c), vec(HAND, c), Z)];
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
  g.setAttribute('aMuscle', new THREE.BufferAttribute(oi, 2)); g.setAttribute('aWeighting', new THREE.BufferAttribute(ow, 2)); g.setAttribute('aRadius', new THREE.BufferAttribute(or, 2)); g.setAttribute('aFat', new THREE.BufferAttribute(fat, 1));
  g.setIndex(index); g.computeVertexNormals();
  cacheGeometry.set(female, g);
  return g;
}

export type View = { growth: number[]; fatKg: number };
/** One figure with a skeleton. Muscle size and fat move smoothly toward the simulated values. */
export class Body {
  group = new THREE.Group(); mesh: any; bone: any[]; bind: any[]; shared: any;
  target: View = { growth: MUSCLE.map(() => 0), fatKg: 15 }; bar = new THREE.Vector3(); playBar = 0;
  constructor(female: boolean, colour: string) {
    this.shared = { uGrowth: { value: new Float32Array(MUSCLE.length) }, uFat: { value: 15 }, uColour: { value: new THREE.Color(colour) }, uScale: { value: 0.3 }, uTop: { value: female ? 1 : 0 }, uCloth: { value: new THREE.Color('#2a3136') } };
    const material = new THREE.MeshStandardMaterial({ color: '#c9c1b4', roughness: 0.62, metalness: 0 });
    material.onBeforeCompile = (s: any) => {
      Object.assign(s.uniforms, this.shared);
      s.vertexShader = s.vertexShader.replace('#include <common>', `#include <common>
        attribute vec2 aMuscle; attribute vec2 aWeighting; attribute vec2 aRadius; attribute float aFat; uniform float uGrowth[${MUSCLE.length}]; uniform float uFat; uniform float uScale; varying float vHot; varying vec3 vBase;`)
        .replace('#include <begin_vertex>', `#include <begin_vertex>
        { float ga = uGrowth[int(aMuscle.x + .5)], gb = uGrowth[int(aMuscle.y + .5)];
          // Muscle length stays fixed, so the radius grows with the square root of volume. Fat is spread over 1.9 m2 of skin.
          float advance = aRadius.x * (sqrt(1. + max(ga, -.5)) - 1.) + aRadius.y * (sqrt(1. + max(gb, -.5)) - 1.) + (uFat - 5.) / 900. / 1.9 * aFat * 1.7;
          transformed += objectNormal * advance; vHot = clamp((aWeighting.x * ga + aWeighting.y * gb) / uScale, 0., 1.); vBase = position; }`);
      s.fragmentShader = s.fragmentShader.replace('#include <common>', '#include <common>\nvarying float vHot; varying vec3 vBase; uniform vec3 uColour; uniform vec3 uCloth; uniform float uTop;')
        .replace('#include <color_fragment>', `#include <color_fragment>
        { float x = abs(vBase.x), y = vBase.y;
          diffuseColor.rgb = mix(diffuseColor.rgb, uColour, smoothstep(.02, 1., vHot) * .88);
          float shorts = smoothstep(.738, .742, y) * (1. - smoothstep(1.028, 1.032, y)) * step(x, .24);
          float neck = 1.385 + .5 * max(0., x - .03), strap = smoothstep(.076, .078, x) * (1. - smoothstep(.112, .114, x));
          float upper = uTop * smoothstep(1.098, 1.102, y) * (1. - smoothstep(.183, .186, x)) * max(1. - smoothstep(-.002, .002, y - min(neck, 1.41)), strap);
          float shoe = 1. - smoothstep(.083, .087, y);
          diffuseColor.rgb = mix(diffuseColor.rgb, uCloth, max(max(shorts, upper), shoe));
          diffuseColor.rgb = mix(diffuseColor.rgb, vec3(.86), (1. - smoothstep(.017, .021, y)) * shoe); }`);
    };
    this.bind = skeletonBase();
    this.bone = this.bind.map((m) => { const b = new THREE.Bone(); b.matrixAutoUpdate = false; b.matrix.copy(m); return b; });
    this.mesh = new THREE.SkinnedMesh(bodyGeometry(female), material);
    this.mesh.castShadow = this.mesh.receiveShadow = true; this.mesh.frustumCulled = false;
    this.mesh.add(...this.bone); this.group.add(this.mesh);
    this.mesh.bind(new THREE.Skeleton(this.bone, this.bind.map((m) => m.clone().invert())), new THREE.Matrix4());
  }
  edit(t: View, direct = false) { this.target = t; if (direct) this.motion(1e3); }
  /** Returns true while the shape is still changing. */
  motion(dt: number): boolean {
    const a = 1 - Math.exp(-dt * 7), u = this.shared; let remaining = Math.abs(this.target.fatKg - u.uFat.value) / 20;
    u.uFat.value += (this.target.fatKg - u.uFat.value) * a;
    for (let i = 0; i < MUSCLE.length; i++) { const s = this.target.growth[i] || 0, k = u.uGrowth.value[i]; remaining = Math.max(remaining, Math.abs(s - k)); u.uGrowth.value[i] = k + (s - k) * a; }
    return remaining > 0.002;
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
    const r = Math.PI / 180, l1 = vec(JOINT.knee).distanceTo(vec(JOINT.heel)), l2 = vec(JOINT.pelvis).distanceTo(vec(JOINT.knee)), open = barbel ? 22 * r : 10 * r, width = barbel ? 0.185 : 0.125;
    const a = 34 * r * s, th = 100 * r * s, breath = Math.sin(time * 1.5) * 0.004;
    const hy = 0.08 + l1 * Math.cos(a) + l2 * Math.cos(th) - (barbel ? 0.012 : 0.004), hz = 0.02 * (1 - s) + (l1 * Math.sin(a) - l2 * Math.sin(th)) * 0.9;
    let lean = 2 * r;
    if (barbel) { lean = 5 * r; for (let i = 0; i < 12; i++) lean += (0.045 - (hz + 0.53 * Math.sin(lean) - 0.105 * Math.cos(lean))) * 1.3; }
    const chest = new THREE.Matrix4().makeRotationX(lean).setPosition(0, hy, hz), in_ = (x: number, y: number, z: number) => new THREE.Vector3(x, y - 0.93, z).applyMatrix4(chest), direction = (x: number, y: number, z: number) => new THREE.Vector3(x, y, z).transformDirection(chest), front = direction(0, 0, 1);
    this.#place(0, in_(0, 0.93, 0), in_(0, 1.15, 0), front); this.#place(1, in_(0, 1.12, 0), in_(0, 1.45, breath * 2), front);
    const neck = in_(0, 1.53, -0.01), upright = new THREE.Vector3(0, Math.cos(lean * 0.4), Math.sin(lean * 0.4)); this.#place(2, neck, neck.clone().add(upright), new THREE.Vector3(0, -upright.z, upright.y));
    if (barbel) this.bar.copy(in_(0, 1.46, -0.105));
    for (const [c, il, ik] of [[1, 3, 7], [-1, 5, 10]]) {
      const hip = in_(JOINT.pelvis[0] * c, 0.93, 0), heel = new THREE.Vector3(width * c, 0.08, 0), to = new THREE.Vector3(Math.sin(open) * c, 0, Math.cos(open)), knee = this.#bend(heel, hip.clone(), l1, l2, to);
      this.#place(ik, hip, knee, to); this.#place(ik + 1, knee, heel, to); this.#place(ik + 2, heel, heel.clone().setY(0), to);
      const shoulder = in_(SHOULDER[0] * c, SHOULDER[1] + breath, SHOULDER[2]), u1 = vec(SHOULDER).distanceTo(vec(ELBOW)), u2 = vec(ELBOW).distanceTo(vec(HAND));
      const hand = barbel ? new THREE.Vector3(0.43 * c, this.bar.y - 0.05, this.bar.z + 0.025) : new THREE.Vector3(0.3 * c, hy - 0.06 + breath, hz + 0.05), pole = barbel ? new THREE.Vector3(0.25 * c, -1, -0.45) : new THREE.Vector3(0.5 * c, 0, -1);
      const elbow = this.#bend(shoulder, hand, u1, u2, pole), dp = barbel ? new THREE.Vector3(-0.2 * c, 0.3, 1) : new THREE.Vector3(0.35 * c, 0, 1); this.#place(il, shoulder, elbow, dp); this.#place(il + 1, elbow, hand, dp);
    }
  }
  remove() { this.mesh.material.dispose(); this.mesh.skeleton.dispose(); this.group.removeFromParent(); }
}
