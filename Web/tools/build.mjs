import { build } from 'esbuild';
import { copyFile, readFile, mkdir, stat } from 'node:fs/promises';
import assert from 'node:assert/strict';
import { official, makeYard, stacks } from '../src/yard.js';
import { stages } from '../api/schedule.js';
import { readWatches, nightHint } from '../src/watch.js';
const game = makeYard(await readFile('core/yard.wasm'));
assert.deepEqual(official(game), stages);
const timetable = readWatches(await readFile('../Source/HarborShift/Watch.inc', 'utf8'), stages);
for (const [i, watch] of timetable.entries()) {
  game.openShift(i + 1, watch.variant);
  assert.notDeepEqual(stacks(game), stages[i].start);
  assert.ok(nightHint(game, watch.signals), 'Unsolvable night watch ' + (i + 1));
}
for (let i = 1; i <= game.shifts(); i++) {
  const par = game.openBalance(i);
  assert.equal(par, game.balancePar(i));
  for (let j = 0; j < par; j++) {
    const move = game.hint();
    const pair = [Math.floor(move / 10) - 1, (move % 10) - 1];
    assert.equal(game.afterLift(...pair), par - j - 1);
    assert.ok(game.moveCargo(...pair));
  }
  assert.ok(game.solved() && game.notch() === game.target());
}
await mkdir('dist', { recursive: true });
await build({
  entryPoints: ['src/main.js'],
  format: 'esm',
  define: { HARBOR_WATCHES: JSON.stringify(timetable) },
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
