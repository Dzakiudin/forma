// The 3D stage: a small tropical gym with a breeze-block wall. One canvas is shared by the home page and the experiment page.
// Everything that carries meaning (plates, body shape, the 100 discs, the chalkboard) is set from simulation output.
import * as THREE from 'three';
import { RoomEnvironment } from 'three/addons/environments/RoomEnvironment.js';
import { Body, fitBuild, measure, tapeGap, type View } from './body.ts';

export type Look = View;
export type Figure = Look & { colour: string; letter: string };
type Vec3 = [number, number, number];
type Shot = { pos: Vec3; at: Vec3; shift: number; lift?: number };   // shift: to the side; lift: up, clear of the text on a phone

const PLATES: Record<number, { r: number; t: number; colour: string }> = {
  25: { r: 0.225, t: 0.056, colour: '#b93a2b' }, 20: { r: 0.225, t: 0.048, colour: '#2a66a8' }, 15: { r: 0.225, t: 0.04, colour: '#d9a52f' }, 10: { r: 0.225, t: 0.032, colour: '#2e7a4c' },
  5: { r: 0.115, t: 0.025, colour: '#e9ecea' }, 2.5: { r: 0.095, t: 0.018, colour: '#8b969a' }, 1.25: { r: 0.08, t: 0.014, colour: '#8b969a' },
};
const THEME = {
  light: { sky: '#eef1f0', fog: '#e4e8e6', wall: '#cfcdc6', floor: '#8b8f8e', sun: '#ffe2b4', sunPower: 5.2, hemi: ['#f3f7fa', '#a89f92', 1.25], key: 0.9, env: 0.42, exposure: 1.02, dust: 0.2 },
  dark: { sky: '#26384a', fog: '#14181b', wall: '#5b6064', floor: '#4a5053', sun: '#ffb978', sunPower: 6.5, hemi: ['#6d87a3', '#2b2420', 0.5], key: 0.55, env: 0.16, exposure: 1.0, dust: 0.55 },
} as const;
const HUNDRED = new THREE.Vector3(6.6, 0, 0.6), BIN = 0.2, DISC_H = 0.05;

function canvasTexture(w: number, h: number, draw: (c: CanvasRenderingContext2D) => void, colour = true) {
  const e = document.createElement('canvas'); e.width = w; e.height = h; draw(e.getContext('2d')!);
  const t = new THREE.CanvasTexture(e); if (colour) t.colorSpace = THREE.SRGBColorSpace; t.anisotropy = 8; return t;
}
let seed = 7;
const rand = () => ((seed = (seed * 16807) % 2147483647) - 1) / 2147483646;
/** Speckled rubber or rough plaster, depending on how strong the grains are. */
function grain(size: number, base: number, spread: number, dots: number) {
  return canvasTexture(size, size, (c) => {
    c.fillStyle = `rgb(${base},${base},${base})`; c.fillRect(0, 0, size, size);
    for (let i = 0; i < dots; i++) { const v = Math.round(base + (rand() - 0.5) * spread); c.fillStyle = `rgba(${v},${v},${v},${0.25 + rand() * 0.6})`; c.beginPath(); c.arc(rand() * size, rand() * size, 0.4 + rand() * rand() * 3, 0, 7); c.fill(); }
  });
}
const ease = (x: number) => x * x * (3 - 2 * x), clamp = (x: number, a = 0, b = 1) => Math.min(b, Math.max(a, x));

class Barbell {
  group = new THREE.Group(); #plates: { kg: number; side: number; mesh: any; target: number; x: number; leaving: boolean }[] = []; #cache = new Map<number, any>();
  constructor(steel: any) {
    const rod = (r: number, len: number, x: number, m = steel) => { const g = new THREE.Mesh(new THREE.CylinderGeometry(r, r, len, 28), m); g.rotation.z = Math.PI / 2; g.position.x = x; g.castShadow = g.receiveShadow = true; this.group.add(g); return g; };
    const knurl = steel.clone(); knurl.roughness = 0.55; knurl.color.set('#7a8388');
    rod(0.0142, 1.31, 0); rod(0.0148, 0.42, 0.36, knurl); rod(0.0148, 0.42, -0.36, knurl);
    for (const s of [1, -1]) { rod(0.025, 0.415, s * 0.875); rod(0.04, 0.026, s * 0.66); }
  }
  #plate(kg: number) {
    let m = this.#cache.get(kg);
    if (!m) {
      const { r, t, colour } = PLATES[kg], h = t / 2, p = (x: number, y: number) => new THREE.Vector2(x, y);
      const outline = r > 0.2 ? [p(0.026, -h), p(0.075, -h), p(0.08, -h * 0.55), p(r * 0.8, -h * 0.55), p(r * 0.84, -h), p(r - 0.006, -h), p(r, -h + 0.006), p(r, h - 0.006), p(r - 0.006, h), p(r * 0.84, h), p(r * 0.8, h * 0.55), p(0.08, h * 0.55), p(0.075, h), p(0.026, h)] : [p(0.026, -h), p(r - 0.005, -h), p(r, -h + 0.005), p(r, h - 0.005), p(r - 0.005, h), p(0.026, h)];
      const body = new THREE.LatheGeometry(outline, 72), face = canvasTexture(512, 512, (c) => {
        c.clearRect(0, 0, 512, 512); c.fillStyle = kg === 15 || kg === 5 ? '#1b2023' : '#f7f9f8'; c.font = '700 62px Bahnschrift, "DIN Alternate", "Arial Narrow", sans-serif'; c.textAlign = 'center'; c.textBaseline = 'middle';
        for (const [a, s] of [[0, `${kg} KG`], [Math.PI, 'FORMA']] as const) { c.save(); c.translate(256, 256); c.rotate(a); c.fillText(s, 0, r > 0.2 ? -148 : -170); c.restore(); }
      });
      m = { body, paint: new THREE.MeshStandardMaterial({ color: colour, roughness: 0.48 }), face: new THREE.CircleGeometry(r * 0.96, 64), label: new THREE.MeshStandardMaterial({ map: face, transparent: true, roughness: 0.6, depthWrite: false, polygonOffset: true, polygonOffsetFactor: -2 }), t };
      this.#cache.set(kg, m);
    }
    const g = new THREE.Group(), body = new THREE.Mesh(m.body, m.paint); body.rotation.z = Math.PI / 2; body.castShadow = body.receiveShadow = true; g.add(body);
    for (const s of [1, -1]) { const f = new THREE.Mesh(m.face, m.label); f.rotation.y = (s * Math.PI) / 2; f.position.x = s * (m.t / 2 + (PLATES[kg].r > 0.2 ? -m.t * 0.2 : 0) + 0.0012); f.receiveShadow = true; g.add(f); }
    return g;
  }
  /** Plates for one side, heaviest first. New plates slide in from the ends; removed plates slide off. */
  load(plates: number[]) {
    for (const side of [1, -1]) {
      const have = this.#plates.filter((p) => p.side === side && !p.leaving); let x = 0.674;
      plates.forEach((kg, i) => {
        const t = PLATES[kg].t, target = x + t / 2; x += t + 0.0015;
        let p = have[i];
        if (p && p.kg !== kg) { for (const q of have.splice(i)) { q.leaving = true; q.target = 1.9; } p = undefined as any; }
        if (!p) { p = { kg, side, mesh: this.#plate(kg), target, x: 1.75 + i * 0.12, leaving: false }; p.mesh.rotation.x = rand() * 6; this.group.add(p.mesh); this.#plates.push(p); }
        p.target = target;
      });
      for (const q of have.slice(plates.length)) { q.leaving = true; q.target = 1.9; }
    }
  }
  move(dt: number, snap: boolean): boolean {
    let busy = false;
    for (const p of this.#plates) { const d = p.target - p.x; p.x = snap ? p.target : p.x + d * (1 - Math.exp(-dt * 8)); if (Math.abs(d) > 0.001) busy = true; p.mesh.position.x = p.x * p.side; p.mesh.rotation.x += d * dt * 5; p.mesh.scale.setScalar(clamp((1.9 - p.x) / 0.25, 0.001)); }
    this.#plates = this.#plates.filter((p) => { const gone = p.leaving && p.x > 1.87; if (gone) p.mesh.removeFromParent(); return !gone; });
    return busy;
  }
}

export class Stage {
  canvas: HTMLCanvasElement; #r: any; #scene = new THREE.Scene(); #cam = new THREE.PerspectiveCamera(34, 1, 0.05, 60); #t: any = {}; #calm: boolean; #dark = false;
  #lifter: any; #bar: Barbell; #home = new THREE.Group(); #compare = new THREE.Group(); #figures: { body: any; key: string; plate: any; spin: number }[] = []; #fan: any; #dust: any; #board: any; #discs: any; #hundred: { a: any[]; b: any[] } | null = null;
  #mode: 'home' | 'compare' = 'home'; #scroll = 0; #goal = 0; #ptr = new THREE.Vector2(); #ptrGoal = new THREE.Vector2(); #turn = 0; #turnGoal = 0.35; #time = 0; #last = 0; #frame = 0; #seen = false; #slow: number[] = []; #ratio: number; #watch: IntersectionObserver; #size: ResizeObserver; #truth = 0; #truthGoal = 0; #dirty = 3; #span = [HUNDRED.x - 1, HUNDRED.x + 1.6];
  onError: (() => void) | null = null;

  constructor(calm: boolean) {
    this.#calm = calm;
    this.canvas = document.createElement('canvas'); this.canvas.className = 'stage'; this.canvas.setAttribute('aria-hidden', 'true');
    this.#r = new THREE.WebGLRenderer({ canvas: this.canvas, antialias: true, powerPreference: 'high-performance' });
    this.#ratio = Math.min(devicePixelRatio || 1, 1.75); this.#r.setPixelRatio(this.#ratio);
    this.#r.shadowMap.enabled = true; this.#r.shadowMap.type = THREE.PCFShadowMap; this.#r.toneMapping = THREE.NeutralToneMapping;
    const pm = new THREE.PMREMGenerator(this.#r); this.#scene.environment = pm.fromScene(new RoomEnvironment(), 0.04).texture; pm.dispose();
    this.#scene.fog = new THREE.Fog('#fff', 7, 22); this.#scene.background = new THREE.Color();
    const steel = new THREE.MeshStandardMaterial({ color: '#aab2b5', roughness: 0.3, metalness: 0.95 });
    this.#room(steel); this.#bar = new Barbell(steel); this.#home.add(this.#bar.group);
    this.#lifter = new Body(false); this.#home.add(this.#lifter.group); this.#scene.add(this.#home, this.#compare); this.#compare.visible = false;
    this.#watch = new IntersectionObserver((e) => { this.#seen = e.at(-1)!.isIntersecting; this.wake(); }); this.#watch.observe(this.canvas);
    this.#size = new ResizeObserver(() => { this.#fit(); this.wake(); }); this.#size.observe(this.canvas);
    document.addEventListener('visibilitychange', () => this.wake());
    addEventListener('pointermove', (e) => { if (this.#calm || e.pointerType === 'touch') return; this.#ptrGoal.set((e.clientX / innerWidth) * 2 - 1, (e.clientY / innerHeight) * 2 - 1); this.wake(); }, { passive: true });
    let from = 0; this.canvas.addEventListener('pointerdown', (e) => { if (this.#mode === 'compare') { from = e.clientX; this.canvas.setPointerCapture(e.pointerId); } });
    this.canvas.addEventListener('pointermove', (e) => { if (this.#mode === 'compare' && this.canvas.hasPointerCapture(e.pointerId)) { this.#turnGoal += (e.clientX - from) * 0.011; from = e.clientX; this.wake(); } });
    this.canvas.addEventListener('webglcontextlost', (e) => { e.preventDefault(); this.stop(); this.onError?.(); });
    this.theme(false);
  }

  #room(steel: any) {
    const s = this.#scene, t = this.#t, plaster = grain(512, 205, 60, 5000), rubber = grain(1024, 120, 210, 16000);
    for (const m of [plaster, rubber]) m.wrapS = m.wrapT = THREE.RepeatWrapping; plaster.repeat.set(5, 2); rubber.repeat.set(9, 7);
    t.wall = new THREE.MeshStandardMaterial({ map: plaster, bumpMap: plaster, bumpScale: 0.6, roughness: 0.95 }); t.floor = new THREE.MeshStandardMaterial({ map: rubber, roughness: 0.86 });
    const add = (g: any, m: any, x = 0, y = 0, z = 0, cast = true, to: any = s) => { const e = new THREE.Mesh(g, m); e.position.set(x, y, z); e.castShadow = cast; e.receiveShadow = true; to.add(e); return e; };
    add(new THREE.PlaneGeometry(34, 26), t.floor, 3, 0, 3, false).rotation.x = -Math.PI / 2;
    const seam = new THREE.MeshStandardMaterial({ color: '#1d2224', roughness: 1 }); for (let i = -6; i <= 13; i++) add(new THREE.PlaneGeometry(0.008, 16), seam, i, 0.0015, 3, false).rotation.x = -Math.PI / 2; for (let i = -3; i < 9; i++) { const e = add(new THREE.PlaneGeometry(0.008, 20), seam, 3.5, 0.0016, i, false); e.rotation.set(-Math.PI / 2, 0, Math.PI / 2); }
    // Breeze-block wall: one block with four petal openings, repeated. The sun shines through it.
    const B = 0.34, block = new THREE.Shape([[-1, -1], [1, -1], [1, 1], [-1, 1]].map(([x, y]) => new THREE.Vector2((x * B) / 2, (y * B) / 2)));
    for (const [cx, cy] of [[1, 1], [1, -1], [-1, 1], [-1, -1]]) { const h = new THREE.Path(), a = 0.02, b = 0.148; h.moveTo(cx * a, cy * a); h.quadraticCurveTo(cx * b, cy * a * 0.9, cx * b, cy * b); h.quadraticCurveTo(cx * a * 0.9, cy * b, cx * a, cy * a); block.holes.push(h); }
    const Zw = -2.7, blockGeo = new THREE.ExtrudeGeometry(block, { depth: 0.09, bevelEnabled: false, curveSegments: 7 }), cols = 19, rows = 9, x0 = -0.9, y0 = 0.52, fanAt = new THREE.Vector2(x0 + B * 13.5, y0 + B * 5.5), at: any[] = [], m4 = new THREE.Matrix4();
    for (let j = 0; j < rows; j++) for (let i = 0; i < cols; i++) { const x = x0 + (i + 0.5) * B, y = y0 + (j + 0.5) * B; if (Math.abs(x - fanAt.x - B / 2) < B * 1.6 && Math.abs(y - fanAt.y - B / 2) < B * 1.6) continue; at.push([x, y]); }
    t.block = new THREE.MeshStandardMaterial({ roughness: 0.92 }); const wall = new THREE.InstancedMesh(blockGeo, t.block, at.length); at.forEach(([x, y], i) => wall.setMatrixAt(i, m4.makeTranslation(x, y, Zw - 0.09))); wall.castShadow = wall.receiveShadow = true; s.add(wall);
    // Exhaust fan in the wall; its blades sweep shadows across the floor.
    const fx = fanAt.x + B / 2, fy = fanAt.y + B / 2, frame = new THREE.Shape([[-1.5, -1.5], [1.5, -1.5], [1.5, 1.5], [-1.5, 1.5]].map(([x, y]) => new THREE.Vector2(x * B, y * B))), hole = new THREE.Path(); hole.absarc(0, 0, B * 1.36, 0, Math.PI * 2, true); frame.holes.push(hole);
    add(new THREE.ExtrudeGeometry(frame, { depth: 0.12, bevelEnabled: false, curveSegments: 40 }), t.block, fx, fy, Zw - 0.1);
    this.#fan = new THREE.Group(); this.#fan.position.set(fx, fy, Zw - 0.05); s.add(this.#fan); const iron = new THREE.MeshStandardMaterial({ color: '#3a4246', roughness: 0.6, metalness: 0.5 }); t.iron = iron;
    for (let i = 0; i < 5; i++) { const blade = new THREE.Shape(); blade.moveTo(0.04, -0.02); blade.quadraticCurveTo(0.25, -0.12, 0.43, -0.07); blade.quadraticCurveTo(0.45, 0.05, 0.4, 0.1); blade.quadraticCurveTo(0.2, 0.06, 0.04, 0.02); const e = add(new THREE.ExtrudeGeometry(blade, { depth: 0.006, bevelEnabled: false }), iron, 0, 0, 0, true, this.#fan); e.rotation.set(0.35, 0, 0); const arm = new THREE.Group(); arm.rotation.z = (i * Math.PI * 2) / 5; arm.add(e); this.#fan.add(arm); }
    add(new THREE.CylinderGeometry(0.075, 0.075, 0.09, 24), iron, 0, 0, 0.01, true, this.#fan).rotation.x = Math.PI / 2;
    // Solid wall around the blocks.
    const solid = (x: number, y: number, w: number, h: number) => add(new THREE.BoxGeometry(w, h, 0.14), t.wall, x, y, Zw - 0.05), right = x0 + cols * B, top = y0 + rows * B;
    solid(x0 - 4.5, 2.2, 9, 4.4); solid((x0 + right) / 2, y0 / 2, right - x0, y0); solid((x0 + right) / 2, (top + 4.4) / 2, right - x0, 4.4 - top); solid(right + 5, 2.2, 10, 4.4);
    // Side wall with a half-open roller door.
    const side = new THREE.Group(); side.position.set(-5.2, 0, 1); side.rotation.y = Math.PI / 2; s.add(side); const panel = (w: number, h: number, x: number, y: number) => add(new THREE.BoxGeometry(w, h, 0.14), t.wall, x, y, 0, true, side);
    panel(2.4, 4.4, 2.6, 2.2); panel(8, 4.4, -5.6, 2.2); panel(3, 1.5, -0.1, 3.65); t.door = new THREE.MeshStandardMaterial({ roughness: 0.5, metalness: 0.4 }); const slat = new THREE.InstancedMesh(new THREE.CylinderGeometry(0.055, 0.055, 3, 10), t.door, 14), turn = new THREE.Matrix4().makeRotationZ(Math.PI / 2); for (let i = 0; i < 14; i++) slat.setMatrixAt(i, new THREE.Matrix4().makeTranslation(-0.1, 1.52 + i * 0.1, 0.02).multiply(turn)); slat.castShadow = slat.receiveShadow = true; side.add(slat);
    // Squat rack behind the lifter.
    t.rack = new THREE.MeshStandardMaterial({ color: '#2f3a40', roughness: 0.45, metalness: 0.45 }); const rack = new THREE.Group(); rack.position.set(0, 0, -0.62); this.#home.add(rack); const box = (w: number, h: number, d: number, x: number, y: number, z: number, m = t.rack) => add(new THREE.BoxGeometry(w, h, d), m, x, y, z, true, rack);
    for (const x of [-0.6, 0.6]) { box(0.07, 2.25, 0.07, x, 1.125, 0); box(0.07, 0.06, 1.25, x, 0.03, 0.12); box(0.05, 0.05, 0.13, x, 1.36, 0.09, iron); box(0.05, 0.1, 0.018, x, 1.4, 0.15, iron); for (let i = 0; i < 17; i++) add(new THREE.CylinderGeometry(0.0125, 0.0125, 0.072, 12), seam, x, 0.45 + i * 0.1, 0, false, rack).rotation.x = Math.PI / 2; }
    box(1.27, 0.09, 0.05, 0, 2.2, 0); box(1.27, 0.06, 0.05, 0, 0.22, -0.02);
    // Plates leaning on the wall and a flat bench give the room scale and parallax.
    const lean = (kg: number, x: number, z: number, a: number) => { const g = new THREE.Mesh(new THREE.CylinderGeometry(PLATES[kg].r, PLATES[kg].r, PLATES[kg].t, 48), new THREE.MeshStandardMaterial({ color: PLATES[kg].colour, roughness: 0.55 })); g.rotation.set(Math.PI / 2 - 0.2, 0, a); g.position.set(x, PLATES[kg].r * 0.98, z); g.castShadow = g.receiveShadow = true; s.add(g); };
    lean(20, 1.75, Zw + 0.13, 0.1); lean(20, 2.05, Zw + 0.14, -0.1); lean(25, 2.55, Zw + 0.13, 0); lean(10, -1.5, Zw + 0.12, 0); lean(15, -1.22, Zw + 0.14, 0.2);
    const bench = new THREE.Group(); bench.position.set(3.1, 0, -0.9); bench.rotation.y = 0.5; s.add(bench); add(new THREE.BoxGeometry(0.3, 0.07, 1.2), new THREE.MeshStandardMaterial({ color: '#23292c', roughness: 0.7 }), 0, 0.42, 0, true, bench); for (const z of [-0.45, 0.45]) { add(new THREE.BoxGeometry(0.06, 0.38, 0.06), t.rack, 0, 0.2, z, true, bench); add(new THREE.BoxGeometry(0.42, 0.04, 0.06), t.rack, 0, 0.02, z, true, bench); }
    // Chalkboard. Its text always repeats something that is also written in the page.
    const wood = new THREE.MeshStandardMaterial({ color: '#7b5b3c', roughness: 0.7 }); add(new THREE.BoxGeometry(1.72, 1.16, 0.05), wood, -2.35, 1.72, Zw + 0.05);
    this.#board = add(new THREE.PlaneGeometry(1.6, 1.04), new THREE.MeshStandardMaterial({ roughness: 0.95 }), -2.35, 1.72, Zw + 0.078, false);
    // A roof that is never drawn but keeps the sun off the floor, so light only enters through the wall and the door.
    add(new THREE.BoxGeometry(34, 0.1, 20), new THREE.MeshBasicMaterial({ colorWrite: false, depthWrite: false }), 3, 4.45, 7.2).receiveShadow = false;
    // Lights
    t.sun = new THREE.DirectionalLight('#fff', 4); t.sun.position.set(3.6, 6.4, -7.4); t.sun.target.position.set(1.6, 0, 0.9); t.sun.castShadow = true; t.sun.shadow.mapSize.set(2048, 2048); const c = t.sun.shadow.camera; c.left = -10; c.right = 10; c.top = 8; c.bottom = -8; c.near = 0.5; c.far = 26; t.sun.shadow.bias = -0.0004; t.sun.shadow.normalBias = 0.018; t.sun.shadow.radius = 3; s.add(t.sun, t.sun.target);
    t.hemi = new THREE.HemisphereLight('#fff', '#888', 1); t.key = new THREE.DirectionalLight('#fff4e4', 1); t.key.position.set(-3, 3.2, 5); t.rim = new THREE.PointLight('#ffb978', 0, 9, 1.6); t.rim.position.set(-1.5, 2.9, -1.2); t.lamp = new THREE.PointLight('#ffd9ad', 0, 12, 1.4); t.lamp.position.set(HUNDRED.x + 0.6, 2.9, 3.4); s.add(t.hemi, t.key, t.rim, t.lamp);
    // Dust in the light
    const n = 420, p = new Float32Array(n * 3), k = new Float32Array(n); for (let i = 0; i < n; i++) { p.set([-2.5 + rand() * 10, rand() * 3, -2.4 + rand() * 5.4], 3 * i); k[i] = rand(); }
    const g = new THREE.BufferGeometry(); g.setAttribute('position', new THREE.BufferAttribute(p, 3)); g.setAttribute('aK', new THREE.BufferAttribute(k, 1));
    t.dust = new THREE.ShaderMaterial({ transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, uniforms: { uT: { value: 0 }, uA: { value: 0.4 }, uP: { value: 1 } },
      vertexShader: 'attribute float aK; uniform float uT,uP; varying float vA; void main(){ vec3 p=position; p.x+=sin(uT*.12+aK*40.)*.3; p.y=mod(p.y+uT*(.015+aK*.03),3.); p.z+=cos(uT*.1+aK*70.)*.25; vA=smoothstep(0.,.4,p.y)*smoothstep(3.,2.3,p.y)*(.4+.6*sin(uT*.7+aK*90.)); vec4 m=modelViewMatrix*vec4(p,1.); gl_Position=projectionMatrix*m; gl_PointSize=uP*(3.+aK*5.)/-m.z; }',
      fragmentShader: 'uniform float uA; varying float vA; void main(){ float d=length(gl_PointCoord-.5); gl_FragColor=vec4(1.,.9,.72,smoothstep(.5,.05,d)*max(vA,0.)*uA); }' });
    this.#dust = new THREE.Points(g, t.dust); this.#dust.frustumCulled = false; s.add(this.#dust);
    // One disc per person for the 100-people scene.
    this.#discs = new THREE.InstancedMesh(new THREE.CylinderGeometry(0.088, 0.088, DISC_H - 0.007, 36), new THREE.MeshStandardMaterial({ roughness: 0.5 }), 100); this.#discs.castShadow = this.#discs.receiveShadow = true; this.#discs.frustumCulled = false; this.#discs.visible = false; s.add(this.#discs);
    t.line = add(new THREE.PlaneGeometry(0.022, 1.1), new THREE.MeshStandardMaterial({ color: '#f7f9f8', roughness: 1, transparent: true, opacity: 0.9 }), HUNDRED.x, 0.004, HUNDRED.z, false); t.line.rotation.x = -Math.PI / 2; t.line.visible = false; void steel;
  }

  theme(dark: boolean) {
    const c = THEME[dark ? 'dark' : 'light'], t = this.#t; this.#dark = dark;
    this.#scene.background.set(c.sky); this.#scene.fog.color.set(c.fog); t.wall.color.set(c.wall); t.block.color.set(c.wall); t.floor.color.set(c.floor); t.door.color.set(dark ? '#55616a' : '#9fb0b8'); t.sun.color.set(c.sun); t.sun.intensity = c.sunPower;
    t.hemi.color.set(c.hemi[0]); t.hemi.groundColor.set(c.hemi[1]); t.hemi.intensity = c.hemi[2]; t.key.intensity = c.key; t.rim.intensity = dark ? 9 : 0; t.lamp.intensity = dark ? 16 : 0; this.#scene.environmentIntensity = c.env; this.#r.toneMappingExposure = c.exposure; t.dust.uniforms.uA.value = c.dust; this.wake();
  }
  board(lines: string[]) {
    this.#board.material.map?.dispose();
    this.#board.material.map = canvasTexture(1024, 666, (c) => {
      c.fillStyle = '#26332e'; c.fillRect(0, 0, 1024, 666);
      for (let i = 0; i < 46; i++) { c.strokeStyle = `rgba(225,235,228,${rand() * 0.045})`; c.lineWidth = 18 + rand() * 60; c.beginPath(); c.moveTo(rand() * 1024, rand() * 666); c.lineTo(rand() * 1024, rand() * 666); c.stroke(); }
      c.fillStyle = 'rgba(240,244,238,.93)'; c.textBaseline = 'middle';
      lines.forEach((l, i) => { let px = 150; do c.font = `600 ${px}px Bahnschrift, "DIN Alternate", "Arial Narrow", sans-serif`; while (c.measureText(l).width > 890 && (px -= 4) > 30); c.textAlign = 'center'; c.fillText(l, 512, 333 + (i - (lines.length - 1) / 2) * 160); });
      c.globalCompositeOperation = 'destination-out'; for (let i = 0; i < 2600; i++) { c.fillStyle = `rgba(0,0,0,${rand() * 0.35})`; c.fillRect(rand() * 1024, rand() * 666, 1 + rand() * 3, 1 + rand() * 2); }
      c.globalCompositeOperation = 'destination-over'; c.fillStyle = '#26332e'; c.fillRect(0, 0, 1024, 666);
    });
    this.#board.material.needsUpdate = true; this.wake();
  }
  lifter(plates: number[], look: Look) { 
    this.#bar.load(plates); const fresh = this.#lifter.female !== look.build.female;
    if (fresh) { this.#lifter.remove(); this.#lifter = new Body(look.build.female); this.#home.add(this.#lifter.group); }
    this.#lifter.edit(look, fresh || this.#calm); this.wake();
  }
  /** Two results for the same 100 people, in percent. Discs stack up in columns two percent wide. */
  hundred(measured: number[], actual: number[]) {
    const stack = (v: number[]) => { const h = new Map<number, number>(); return v.map((x) => { const b = Math.floor(x / 2), k = h.get(b) ?? 0; h.set(b, k + 1); return new THREE.Vector3(HUNDRED.x + (b + 0.5) * BIN - 0.9, DISC_H * (k + 0.5), HUNDRED.z); }); };
    this.#hundred = { a: stack(measured), b: stack(actual) }; const x = [...this.#hundred.a, ...this.#hundred.b].map((p) => p.x); this.#span = [Math.min(...x) - 0.15, Math.max(...x) + 0.15]; this.#t.line.position.x = HUNDRED.x - 0.9; this.#t.line.visible = this.#discs.visible = true;
    measured.forEach((x, i) => this.#discs.setColorAt(i, new THREE.Color(x <= 0 ? '#f7f9f8' : '#2a66a8'))); this.#discs.instanceColor.needsUpdate = true; this.wake();
  }
  truth(on: boolean) { this.#truthGoal = on ? 1 : 0; this.wake(); }
  calm(on: boolean) { this.#calm = on; this.wake(); }
  scroll(section: number) { this.#goal = section; this.wake(); }

  compare(list: Figure[]) {
    list.forEach((f, i) => {
      const key = `${f.build.female}/${f.colour}`; let e = this.#figures[i];
      if (e && e.key !== key) { e.body.remove(); e.plate.removeFromParent(); e = undefined as any; }
      if (!e) {
        const body = new Body(f.build.female), plate = new THREE.Mesh(new THREE.CylinderGeometry(0.34, 0.34, 0.035, 64), new THREE.MeshStandardMaterial({ color: f.colour, roughness: 0.55 })); plate.receiveShadow = plate.castShadow = true;
        const top = new THREE.Mesh(new THREE.CircleGeometry(0.31, 48), new THREE.MeshStandardMaterial({ transparent: true, depthWrite: false, roughness: 0.7, map: canvasTexture(256, 256, (c) => { c.fillStyle = '#f7f9f8'; c.font = '700 74px Bahnschrift, "DIN Alternate", "Arial Narrow", sans-serif'; c.textAlign = 'center'; c.textBaseline = 'middle'; c.fillText(f.letter, 128, 214); }) })); top.rotation.x = -Math.PI / 2; top.position.y = 0.0185; top.receiveShadow = true; plate.add(top);
        body.group.position.y = 0.035; this.#compare.add(body.group, plate); e = this.#figures[i] = { body, key, plate, spin: 0 }; body.edit(f, true);
      }
      const x = (i - (list.length - 1) / 2) * 0.98; e.body.group.position.x = e.plate.position.x = x; e.plate.position.y = 0.0175; e.body.edit(f, this.#calm);
    });
    for (const e of this.#figures.splice(list.length)) { e.body.remove(); e.plate.removeFromParent(); }
    this.wake();
  }
  attach(parent: HTMLElement, mode: 'home' | 'compare') { this.#mode = mode; parent.prepend(this.canvas); this.#home.visible = mode === 'home'; this.#compare.visible = mode === 'compare'; this.#t.line.visible = this.#discs.visible = mode === 'home' && !!this.#hundred; this.canvas.style.touchAction = mode === 'home' ? 'auto' : 'pan-y'; if (mode === 'home') { this.#scroll = this.#goal = 0; } this.#fit(); this.wake(); }
  #fit() { const w = this.canvas.clientWidth, h = this.canvas.clientHeight; if (!w || !h) return; this.#r.setSize(w, h, false); this.#cam.aspect = w / h; this.#t.dust.uniforms.uP.value = h / 260; this.#dirty = 3; }
  stop() { cancelAnimationFrame(this.#frame); this.#frame = 0; }
  wake() { this.#dirty = 3; if (!this.#frame && this.#seen && !document.hidden) { this.#last = performance.now(); this.#frame = requestAnimationFrame((t) => this.#tick(t)); } }
  info() { return { triangles: this.#r.info.render.triangles, calls: this.#r.info.render.calls, ratio: this.#ratio, scroll: this.#scroll, frameMs: this.#slow.reduce((a, b) => a + b, 0) / (this.#slow.length || 1), mode: this.#mode }; }

  #shots(narrow: boolean): Shot[] {
    // The camera backs away until every disc fits beside the text (or above it on a narrow screen).
    const x = (this.#span[0] + this.#span[1]) / 2, far = (this.#span[1] - this.#span[0]) / (narrow ? 1.76 * Math.tan((21 * Math.PI) / 180) : 1.0 * Math.tan((17 * Math.PI) / 180)) / this.#cam.aspect;
    // Hero, the character standing, the body from the side, 100 discs, the whole room, the chalkboard. The first three follow the height of the lifter.
    const k = this.#lifter.group.scale.x, tall = (s: Shot): Shot => ({ ...s, pos: s.pos.map((v) => v * k) as Vec3, at: s.at.map((v) => v * k) as Vec3 });
    return narrow
      ? [tall({ pos: [-2.5, 1.3, 6.3], at: [0, 0.95, 0], shift: 0, lift: 0.225 }), tall({ pos: [0.9, 1.15, 9.2], at: [0, 0.92, 0], shift: 0, lift: 0.325 }), tall({ pos: [3.9, 1.25, 5.6], at: [0, 0.9, 0], shift: 0, lift: 0.29 }), { pos: [x + 0.2, 2.1, HUNDRED.z + far], at: [x, 0.5 - far * 0.13, 0], shift: 0 }, { pos: [2.6, 2.3, 7.2], at: [1.2, 0.8, -1], shift: 0 }, { pos: [-2.35, 1.6, 1.6], at: [-2.35, 1.15, -2.7], shift: 0 }]
      : [tall({ pos: [-1.75, 1.22, 3.75], at: [0, 0.98, 0], shift: 0.21 }), tall({ pos: [0.7, 1.15, 3.7], at: [0, 0.93, 0], shift: -0.2 }), tall({ pos: [1.75, 1.2, 2.75], at: [0, 0.95, 0], shift: 0.2 }), { pos: [x + 0.2, 1.5, HUNDRED.z + far], at: [x, 0.5, 0], shift: 0.22 }, { pos: [3.4, 2.5, 7.4], at: [2.2, 1.15, -1], shift: 0.2 }, { pos: [-1.95, 1.62, 0.75], at: [-2.3, 1.62, -2.7], shift: 0.23 }];
  }
  #tick(now: number) {
    this.#frame = 0; if (!this.#seen || document.hidden) return;
    const raw = now - this.#last, dt = clamp(raw / 1000, 0, 0.05), calm = this.#calm; this.#last = now; if (!calm) this.#time += dt;
    const k = (s: number) => (calm ? 1 : 1 - Math.exp(-dt * s)), w = this.canvas.clientWidth, h = this.canvas.clientHeight, narrow = w < 760 || w / h < 1.05;
    this.#ptr.lerp(this.#ptrGoal, k(3.5)); let busy = this.#bar.move(dt, calm);
    if (this.#mode === 'home') {
      this.#scroll += (this.#goal - this.#scroll) * k(4.5); busy = busy || Math.abs(this.#goal - this.#scroll) > 0.001;
      const shots = this.#shots(narrow), i = clamp(Math.floor(this.#scroll), 0, shots.length - 2), f = ease(clamp(this.#scroll - i)), a = shots[i], b = shots[i + 1], mix = (p: Vec3, q: Vec3) => new THREE.Vector3(...p).lerp(new THREE.Vector3(...q), f);
      const pos = mix(a.pos, b.pos), at = mix(a.at, b.at); if (i === 0) pos.addScaledVector(new THREE.Vector3(0.6, 0.1, 1.1), Math.sin(f * Math.PI)); if (i === 2) pos.addScaledVector(new THREE.Vector3(0, 0.4, 2), Math.sin(f * Math.PI));
      const side = new THREE.Vector3().subVectors(at, pos).cross(new THREE.Vector3(0, 1, 0)).normalize(); pos.addScaledVector(side, this.#ptr.x * 0.32 + (calm ? 0 : Math.sin(this.#time * 0.23) * 0.05)); pos.y += -this.#ptr.y * 0.16 + (calm ? 0 : Math.sin(this.#time * 0.31) * 0.025);
      this.#cam.fov = narrow ? 42 : 34; this.#cam.position.copy(pos); this.#cam.lookAt(at); const shift = a.shift + (b.shift - a.shift) * f; const lift = (a.lift ?? 0) + ((b.lift ?? 0) - (a.lift ?? 0)) * f; this.#cam.setViewOffset(w, h, -shift * w, lift * h, w, h);
      // One squat: down in 1.6 s, up in 1.4 s, then a pause.
      const c = this.#time % 4.2, move = calm ? 0.62 : c < 1.6 ? ease(c / 1.6) : c < 3 ? 1 - ease((c - 1.6) / 1.4) : 0, s = move * ease(clamp(Math.abs(this.#scroll - 1) * 2.2 - 0.6)); busy = this.#lifter.motion(dt) || busy; this.#lifter.pose(s, true, this.#time); this.#bar.group.position.copy(this.#lifter.bar).multiplyScalar(this.#lifter.group.scale.x);
      if (this.#hundred) {
        this.#truth += (this.#truthGoal - this.#truth) * k(1.7); busy = busy || Math.abs(this.#truthGoal - this.#truth) > 0.001; const drop = calm ? 1 : clamp((this.#scroll - 2.15) / 0.75), m = new THREE.Matrix4(), v = new THREE.Vector3();
        for (let n = 0; n < 100; n++) { const p = this.#hundred.a[n], q = this.#hundred.b[n], z = ease(clamp(this.#truth * 1.6 - (n / 100) * 0.6)), d = ease(clamp(drop * 1.9 - (n / 100) * 0.9)); v.copy(p).lerp(q, z); v.y += Math.sin(z * Math.PI) * 0.35 + (1 - d) * (1.6 + (n % 7) * 0.2); this.#discs.setMatrixAt(n, m.makeTranslation(v.x, v.y, v.z).scale(new THREE.Vector3(1, d > 0 ? 1 : 0, 1))); }
        this.#discs.instanceMatrix.needsUpdate = true;
      }
      busy = busy || !calm;
    } else {
      this.#turn += (this.#turnGoal - this.#turn) * k(6); const n = Math.max(1, this.#figures.length), across = 0.98 * n + 0.5, dist = Math.max(2.28 / (2 * Math.tan((13 * Math.PI) / 180)), across / (2 * Math.tan((13 * Math.PI) / 180) * this.#cam.aspect));
      this.#cam.fov = 26; this.#cam.clearViewOffset(); this.#cam.position.set(this.#ptr.x * 0.3, 1.25 - this.#ptr.y * 0.1, dist); this.#cam.lookAt(0, 0.9, 0);
      for (const e of this.#figures) { busy = e.body.motion(dt) || busy; e.body.pose(0, false, this.#time); e.body.group.rotation.y = this.#turn; }
      busy = busy || !calm;
    }
    this.#cam.updateProjectionMatrix(); this.#fan.rotation.z = -this.#time * 1.1; this.#t.dust.uniforms.uT.value = this.#time;
    this.#r.render(this.#scene, this.#cam); this.canvas.classList.add('ready');
    // Lower the resolution when the computer cannot keep up.
    if (raw < 400) this.#slow.push(raw); if (this.#slow.length > 45) { const mean = this.#slow.reduce((x, y) => x + y, 0) / this.#slow.length; this.#slow = []; if (mean > 27 && this.#ratio > 0.6) { this.#ratio *= 0.8; this.#r.setPixelRatio(this.#ratio); this.#fit(); if (this.#ratio < 1) this.#t.sun.shadow.mapSize.set(1024, 1024), this.#t.sun.shadow.map?.dispose(), (this.#t.sun.shadow.map = null); } }
    if (busy || --this.#dirty > 0) this.#frame = requestAnimationFrame((t) => this.#tick(t));
  }
}
/** null when the browser has no usable WebGL; the page then keeps its flat drawing. */
export function openStage(calm: boolean): Stage | null { try { return new Stage(calm); } catch (e) { console.warn('3D stage unavailable:', e); return null; } }
(globalThis as any).FormaStage = { openStage, Stage, fitBuild, measure, tapeGap };
