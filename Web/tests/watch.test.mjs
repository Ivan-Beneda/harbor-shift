import test from 'node:test';
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { makeYard, stacks, unpack } from '../src/yard.js';
import { stages } from '../api/schedule.js';
import { readWatches, nightHint } from '../src/watch.js';

const binary = await readFile(new URL('../core/yard.wasm', import.meta.url));
const file = new URL('../../Source/HarborShift/Watch.inc', import.meta.url);
const table = await readFile(file, 'utf8');
const watches = readWatches(table, stages);

// Tests/YardTests.cpp also pins these lifts in the C++ implementation.
const expected = [
  '31',
  '213132',
  '1321213232',
  '21321341',
  '141421314243',
  '3413123131234342',
  '132312434141',
  '1321313213424341',
  '1321212312121231434141',
  '43234234531451',
  '13414124142142325453',
  '15152121323213414324325354',
];

test('the 12 native night schedules agree on all 82 lifts, including every undo', () => {
  const g = makeYard(binary);
  let count = 0;
  let closures = 0;
  let traps = 0;
  for (const [i, watch] of watches.entries()) {
    g.openShift(i + 1, watch.variant);
    assert.notDeepEqual(stacks(g), stages[i].start);
    const frames = [];
    let path = '';
    while (!g.solved()) {
      const before = stacks(g);
      frames.push(before);
      const closed = Number(watch.signals[g.turns()]) - 1;
      const next = nightHint(g, watch.signals);
      assert.ok(next);
      assert.deepEqual(stacks(g), before);
      assert.equal(g.turns(), frames.length - 1);
      const [from, to] = unpack(next);
      assert.ok(from !== closed && to !== closed);
      for (let a = 0; a < g.bays(); a++) {
        for (let b = 0; b < g.bays(); b++) {
          if (!g.moveCargo(a, b)) continue;
          if (a === closed || b === closed) closures++;
          else if (!g.solved() && !nightHint(g, watch.signals)) traps++;
          assert.ok(g.undo());
          assert.deepEqual(stacks(g), before);
        }
      }
      assert.equal(g.moveCargo(from, to), 1);
      path += next;
      count++;
    }
    assert.equal(path, expected[i]);
    assert.equal(g.turns(), g.par());
    assert.equal(nightHint(g, watch.signals), 0);
    while (frames.length) {
      assert.ok(g.undo());
      assert.deepEqual(stacks(g), frames.pop());
    }
  }
  assert.equal(count, 82);
  assert.equal(closures, 183);
  assert.equal(traps, 211);
});

test('reject a missing shift, a second closure on lift one and an out-of-range bay', () => {
  for (const s of ['', table.replace('"2"', '"21"'), table.replace('"2"', '"5"')])
    assert.throws(() => readWatches(s, stages));
});

test('a remaining-distance hint alone can lead into a future closure', () => {
  const g = makeYard(binary);
  const watch = watches[11];
  g.openShift(12, watch.variant);
  assert.equal(g.moveCargo(2, 4), 1);
  assert.equal(g.remaining(), 12);
  assert.equal(nightHint(g, watch.signals), 0);
  assert.equal(g.undo(), 53);
  assert.equal(nightHint(g, watch.signals), 15);
});
