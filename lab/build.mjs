// Assembles FORMA Lab into one HTML file. Usage: npm ci --prefix lab, then node lab/build.mjs
// Modules are joined in the order below, so top-level names must be unique; a duplicate makes the syntax check fail the build.
import { mkdirSync, readFileSync, readdirSync, writeFileSync } from 'node:fs';
import { stripTypeScriptTypes } from 'node:module';
import { fileURLToPath } from 'node:url';
import vm from 'node:vm';
import { buildSync } from 'esbuild';

const root = fileURLToPath(new URL('../', import.meta.url));
const read = (p) => readFileSync(root + p, 'utf8');
const json = (p) => JSON.parse(read(p));
const module = (...name) => name.map((n) => stripTypeScriptTypes(read(`lab/src/${n}.ts`)).replace(/^import .*$/gm, '').replace(/^export (?=(?:const|let|function|class|async) )/gm, '').replace(/^export .*$/gm, '')).join('\n');
const key = (o, k) => Object.fromEntries(k.map((x) => [x, o[x]]));

const register = json('docs/research/evidence-register.json').entries;
const data = {
  text: json('lab/text.json'),
  muscle: json('data/content/muscles.json').muscle, lift: json('data/content/lifts.json').lift, mechanism: json('data/content/mechanisms.json').mechanism,
  parameter: readdirSync(root + 'data/params').filter((f) => f.endsWith('.json')).flatMap((f) => json('data/params/' + f).parameter.map((p) => ({ group: f.replace('.json', ''), ...key(p, ['id', 'value', 'unit', 'min', 'max', 'label', 'source', 'reason']) }))),
  source: Object.fromEntries(register.map((s) => [s.id, key(s, ['authors', 'year', 'title', 'journal', 'doi', 'design', 'population', 'finding', 'limitations', 'grade', 'access'])])),
  fingerprint: read('core/tests/hash_reference.txt').trim().split(/\s+/),
  version: Number(/kModelVersion = (\d+)/.exec(read('core/include/forma/character.hpp'))[1]),
};
data.licence = read('lab/node_modules/three/LICENSE').trim();
const stage = buildSync({ entryPoints: [root + 'lab/src/three/gym.ts'], bundle: true, format: 'iife', minify: true, target: 'es2022', legalComments: 'none', write: false }).outputFiles[0].text;
const parts = {
  STYLE: read('lab/src/style.css'),
  CORE: read('build/wasm/forma_lab.js'),
  ENGINE: `'use strict';\n${module('engine')}`,
  WORKER: module('worker'),
  STAGE: stage,
  APP: `(() => { 'use strict';\nconst DATA = ${JSON.stringify(data).replace(/</g, '\\u003c')};\n${module('save', 'scenario', 'chart', 'app')}\n})();`,
};
new vm.Script(parts.ENGINE + '\n' + parts.APP, { filename: 'forma-lab.js' });
new vm.Script(parts.ENGINE + '\n' + parts.WORKER, { filename: 'worker.js' });
let html = read('lab/page.html');
for (const [k, v] of Object.entries(parts)) {
  if (/<\/(script|style)/i.test(v)) throw new Error(`${k} contains a closing tag`);
  html = html.replace(`/*${k}*/`, () => v);
}
mkdirSync(root + 'build/lab', { recursive: true });
writeFileSync(root + 'build/lab/forma-lab.html', html);
console.log(`build/lab/forma-lab.html  ${(html.length / 1024).toFixed(0)} KB, ${data.parameter.length} parameters, ${register.length} sources`);
