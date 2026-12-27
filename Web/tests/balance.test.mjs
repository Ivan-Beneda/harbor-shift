import test from 'node:test';
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { makeYard, stacks, unpack } from '../src/yard.js';
import { compare, projected } from '../src/balance.js';
import { readOffline, storeOffline } from '../src/offline.js';

const wasm = await readFile(new URL('../core/yard.wasm', import.meta.url));
// Also pinned in Tests/YardTests.cpp. These paths include the sorted-start
// puzzle and an eight-lift gap between the ordinary and counterweight optima.
const paths = [
  '3132',
  '3213213231',
  '132132132132',
  '23413423124142',
  '234234321341132142',
  '4341242432321341132142',
  '234234312323414242',
  '432414321431314323431241',
  '43141421212342123231341341234243',
  '245251253235431421235252',
  '34513543134134535415153121235252',
  '354335431421142142124124321421321343145151',
];

test('the 12 native routes, every rail preview, every undo and every comparison', () => {
  const g = makeYard(wasm);
  let count = 0, limits = 0, legal = 0;
  assert.equal(g.openBalance(0), 0);
  assert.equal(g.openBalance(13), 0);
  assert.equal(g.notch(), -1);
  for (const [i, expected] of paths.entries()) {
    assert.equal(g.openBalance(i + 1), expected.length / 2);
    assert.equal(g.balancePar(i + 1), g.par());
    assert.equal(g.sorted(), Number(i === 2));
    const actions = [], frames = [];
    while (!g.solved()) {
      const before = stacks(g), notch = g.notch(), step = g.turns();
      frames.push({ before, notch });
      const { moves, log } = compare(g, before, actions);
      assert.ok(moves.length > 0 && moves.length <= 9);
      assert.equal(log.length, Math.min(5, step));
      for (const entry of log) {
        assert.equal(entry.before, frames[entry.index - 1].notch);
        assert.equal(entry.current, frames[entry.index].notch);
      }
      assert.equal(g.turns(), step);
      assert.equal(g.notch(), notch);
      assert.deepEqual(stacks(g), before);
      assert.ok(moves.some((m) => m.optimal && g.hint() === (m.from + 1) * 10 + m.to + 1));
      for (let a = 0; a < g.bays(); a++) {
        for (let b = 0; b < g.bays(); b++) {
          const preview = g.afterLift(a, b);
          const invalid = a === b || before[a].length === 0 || before[b].length === g.depth();
          const height = projected(notch, before, a, b);
          if (invalid || height < 0 || height > 6) {
            assert.equal(preview, -1);
            assert.equal(g.moveCargo(a, b), 0);
            if (!invalid) limits++;
          } else {
            assert.ok(g.moveCargo(a, b));
            assert.equal(g.notch(), height);
            assert.equal(g.remaining(), preview);
            assert.equal(g.undo(), (b + 1) * 10 + a + 1);
            legal++;
          }
          assert.equal(g.notch(), notch);
          assert.equal(g.turns(), step);
          assert.deepEqual(stacks(g), before);
        }
      }
      const lift = g.hint();
      actions.push(String(lift));
      assert.ok(g.moveCargo(...unpack(lift)));
      count++;
    }
    assert.equal(actions.join(''), expected);
    assert.equal(g.target(), g.notch());
    assert.ok(g.sorted() && g.solved());
    assert.equal(g.moveCargo(0, g.bays() - 1), 0);
    for (const f of frames.reverse()) {
      assert.ok(g.undo());
      assert.equal(g.notch(), f.notch);
      assert.deepEqual(stacks(g), f.before);
    }
    assert.equal(g.undo(), 0);
    assert.ok(g.moveCargo(...unpack(g.hint())));
    g.restart();
    assert.equal(g.turns(), 0);
    assert.equal(g.notch(), frames.at(-1).notch);
    assert.deepEqual(stacks(g), frames.at(-1).before);
    assert.ok(g.openShift(i+1, 0));
    assert.equal(g.notch(), -1);
    assert.equal(g.target(), -1);
  }
  assert.equal(count, 126);
  assert.ok(limits && legal);
  console.log({ count, limits, legal });
});

test('missing, old, partial and malformed saves cannot set arbitrary fields', () => {
  let data;
  globalThis.localStorage = { getItem: () => data, setItem: (_, v) => { data = v; } };
  try {
    for (data of [null, '{}', 'x'.repeat(65537), '[broken', '{"version":0,"shift":4}'])
      assert.equal(readOffline().shift, undefined);
    data = JSON.stringify({ version:1, sk:'1', service:'other', night:[[0,1],[4,2000],[2,3]],
      bookmarks:[['__proto__',{}], ['balance-3',{variant:0,assisted:false,actions:['77']}]],
    });
    const sample = readOffline();
    assert.equal(sample.service, undefined);
    assert.equal(sample.sk, undefined);
    assert.deepEqual([...sample.night], [[2,3]]);
    assert.equal(sample.bookmarks.size, 0);
    sample.shift = 3;
    sample.service = 'balance';
    sample.bookmarks.set('balance-3',{variant:0,assisted:false,actions:['13']});
    assert.ok(storeOffline(sample));
    assert.deepEqual(readOffline(),sample);
    globalThis.localStorage = { getItem: () => { throw Error('unavailable'); } };
    assert.deepEqual([...readOffline().bookmarks], []);
    assert.equal(storeOffline(sample), false);
  } finally { delete globalThis.localStorage; }
});
