import test from 'node:test';
import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { makeYard, stacks, official, unpack } from '../src/yard.js';
import { stages } from '../api/schedule.js';
import { handle } from '../api/verify.js';
import { listen } from '../tools/http.mjs';
const binary = await readFile(new URL('../core/yard.wasm', import.meta.url));
const fresh = () => makeYard(binary);

test('the 12 compiled shifts and server starts agree', () => {
  const g = fresh();
  assert.equal(g.shifts(), 12);
  assert.deepEqual(official(g), stages);
  let count = 0;
  for (let i = 1; i <= g.shifts(); i++) {
    const par = g.openShift(i, 0);
    if (i % 3 === 1) count += g.reachable();
    assert.equal(g.par(), par);
    assert.equal(g.remaining(), par);
    assert.equal(g.turns(), 0);
    const before = stacks(g);
    assert.equal(g.undo(), 0);
    assert.equal(g.moveCargo(0, 0), 0);
    assert.equal(g.moveCargo(-1, 1), 0);
    assert.equal(g.moveCargo(0, g.bays()), 0);
    assert.deepEqual(stacks(g), before);
    let path = '';
    while (!g.solved()) {
      assert.equal(g.remaining() + g.turns(), par);
      const m = g.hint();
      assert.equal(g.moveCargo(...unpack(m)), 1);
      path += String(m);
      assert.ok(g.turns() <= par);
    }
    assert.equal(g.hint(), 0);
    assert.equal(g.moveCargo(0, g.bays() - 1), 0);
    assert.deepEqual(handle({ shift: i, route: path }), {
      shift: i,
      lifts: par,
      par,
      optimal: true,
    });
    assert.throws(() => handle({ shift: i, route: path + '12' }));
    assert.throws(() => handle({ shift: i, route: path.slice(0, -2) }));
    g.restart();
    assert.deepEqual(stacks(g), before);
  }
  assert.equal(count, 72336);
});

test('native C++20 and Wasm match in 768 complete routes including every undo frame', async () => {
  const expected = (await readFile(new URL('./native.txt', import.meta.url), 'utf8'))
    .trim()
    .split(/\r?\n/);
  const g = fresh();
  for (let i = 1; i <= 12; i++) {
    let hash = 2166136261;
    const mix = (v) => {
      hash = Math.imul(hash ^ v, 16777619) >>> 0;
    };
    const frame = () => {
      for (let bay = 0; bay < g.bays(); bay++)
        for (let h = 0; h < g.depth(); h++) mix(g.cell(bay, h));
      mix(g.turns());
      mix(g.remaining());
    };
    for (let seed = 0; seed < 64; seed++) {
      assert.ok(g.openShift(i, seed) > 0);
      frame();
      while (!g.solved()) {
        const m = g.hint();
        mix(m);
        assert.equal(g.moveCargo(...unpack(m)), 1);
        assert.ok(g.turns() <= g.par());
        frame();
      }
      assert.equal(g.turns(), g.par());
      while (g.turns()) {
        mix(g.undo());
        frame();
      }
      assert.equal(g.remaining(), g.par());
    }
    assert.equal([i, g.par(), hash].join(' '), expected[i - 1]);
  }
});

test('bounded input, independent instances and invalid shifts', () => {
  const a = fresh(),
    b = fresh();
  assert.equal(a.openShift(13, 0), 0);
  assert.equal(a.openShift(1, 65536), 0);
  assert.equal(a.moveCargo(0, 1), 0);
  assert.equal(a.hint(), 0);
  a.openShift(2, 0);
  b.openShift(3, 0);
  while (a.turns() < a.capacity()) {
    assert.equal(a.moveCargo(0, 2), 1);
    assert.equal(a.moveCargo(2, 0), 1);
  }
  assert.equal(a.moveCargo(0, 2), 0);
  assert.equal(a.undo(), 13);
  assert.equal(b.turns(), 0);
  assert.equal(b.par(), 5);
});

test('server recomputes inefficient routes and rejects fabricated results', async (t) => {
  const s = await listen();
  t.after(() => s.close());
  const url = 'http://127.0.0.1:' + s.address().port + '/api/harbor';
  const post = (data, type = 'application/json') =>
    fetch(url, { method: 'POST', headers: { 'content-type': type }, body: JSON.stringify(data) });
  const win = { shift: 1, route: '32' };
  const r = await post(win);
  assert.equal(r.status, 200);
  assert.equal((await r.json()).optimal, true);
  assert.deepEqual(handle({ ...win, route: '122132' }), {
    shift: 1,
    lifts: 3,
    par: 1,
    optimal: false,
  });
  for (const bad of [
    { ...win, lifts: 1 },
    { ...win, shift: '1' },
    { ...win, shift: 0 },
    { ...win, shift: 13 },
    {},
    [],
    null,
    { ...win, route: 32 },
    ...['', '1', '13', '21', '22', '12', '32x', '3232', '51', '0a', '1221'.repeat(130)].map(
      (route) => ({ ...win, route })
    ),
  ]) {
    assert.equal((await post(bad)).status, 400);
  }
  assert.equal((await post(win, 'text/plain')).status, 415);
  assert.equal((await post({ input: 'x'.repeat(32768) })).status, 413);
});
