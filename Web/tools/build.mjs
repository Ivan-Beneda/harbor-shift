import { build } from 'esbuild';
import { copyFile, readFile, mkdir, stat } from 'node:fs/promises';
import assert from 'node:assert/strict';
import { official, makeYard } from '../src/yard.js';
import { stages } from '../api/schedule.js';
const game = makeYard(await readFile('core/yard.wasm'));
assert.deepEqual(official(game), stages);
await mkdir('dist', { recursive: true });
await build({
  entryPoints: ['src/main.js'],
  format: 'esm',
  target: 'es2022',
  bundle: true,
  minify: true,
  legalComments: 'inline',
  outfile: 'dist/app.js',
});
for (const [src, file] of [
  ['index.html', 'index.html'],
  ['core/yard.wasm', 'yard.wasm'],
  ['art/tug.glb', 'tug.glb'],
  ['node_modules/three/LICENSE', 'three-license.txt'],
  ['core/NOTICES.txt', 'wasm-notices.txt'],
]) {
  const target = 'dist/' + file;
  await copyFile(src, target);
  assert.deepEqual(await readFile(src), await readFile(target));
}
let size = 0;
for (const f of ['app.js', 'app.css', 'yard.wasm', 'tug.glb', 'index.html'])
  size += (await stat('dist/' + f)).size;
console.log('Harbor Shift', size, 'bytes before compression');
