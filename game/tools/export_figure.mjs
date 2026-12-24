// Writes game/Content/Data/figure.bin: the same procedural figure as FORMA Lab, shaped by the prototype's lifter.
// Usage: node game/tools/export_figure.mjs lifter.json      (lifter.json comes from print_lifter.cpp)
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
import { Body } from '../../lab/src/three/body.ts';

const who = JSON.parse(readFileSync(process.argv[2], 'utf8'));
const body = new Body(false);
body.edit({ growth: who.growth, fatKg: who.fatKg, build: { female: false, height: who.height, weight: who.startWeight, fat: who.startFatKg / who.startWeight } }, true);
const g = body.mesh.geometry, n = g.attributes.position.count, scale = body.group.scale.x;
const bind = body.mesh.skeleton.boneInverses.flatMap((m) => { const e = m.clone().invert().elements; return [0, 1, 2, 4, 5, 6, 8, 9, 10].map((i) => e[i]).concat([12, 13, 14].map((i) => e[i] * scale)); });
const f32 = (a, k = 1) => Buffer.from(Float32Array.from(a, (x) => x * k).buffer);
const head = Buffer.alloc(16); head.write('FRM1', 0, 'latin1'); head.writeInt32LE(n, 4); head.writeInt32LE(g.index.count, 8); head.writeInt32LE(body.bone.length, 12);
mkdirSync(new URL('../Content/Data/', import.meta.url), { recursive: true });
writeFileSync(new URL('../Content/Data/figure.bin', import.meta.url), Buffer.concat([
  head, Buffer.from(Float64Array.from([scale, who.height, who.weight, who.oneRm]).buffer), f32(bind),
  f32(g.attributes.position.array, scale), f32(g.attributes.aBase.array), f32(g.attributes.skinWeight.array),
  Buffer.from(Uint8Array.from(g.attributes.skinIndex.array)), Buffer.from(Uint32Array.from(g.index.array).buffer)]));
console.log(`figure.bin: ${n} points, ${g.index.count / 3} triangles, scale ${scale}`);
