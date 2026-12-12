import test from 'node:test';
import assert from 'node:assert/strict';
import { chromium } from 'playwright';
import { listen } from '../tools/http.mjs';

const remote = process.env.QA_BASE?.replace(/\/$/, '');
async function withPage(options, run) {
  const srv = remote ? null : await listen(0);
  const base = remote
    ? remote + '/play/harbor-shift/'
    : 'http://127.0.0.1:' + srv.address().port + '/';
  const browser = await chromium.launch({
    channel: process.env.CHANNEL || undefined,
    args: ['--enable-unsafe-swiftshader'],
  });
  try {
    const p = await browser.newPage({
      viewport: { width: 1080, height: 960 },
      reducedMotion: 'reduce',
      ...options,
    });
    const errors = [];
    p.on('pageerror', (e) => errors.push(e.message));
    p.setDefaultTimeout(18000);
    const el = (s) => p.locator(s);
    const enter = async (q = '?lang=en') => {
      await p.goto(base + q, { waitUntil: 'domcontentloaded' });
      await el('[data-ready=true]').waitFor();
    };
    await run({
      p,
      el,
      base,
      enter,
      key: (k) => p.keyboard.press(k),
      tap: (id) => el('#' + id).click(),
      job: (id) =>
        el('[data-job="' + id + '"]')
          .first()
          .click(),
    });
    assert.deepEqual(errors, []);
  } finally {
    await browser.close();
    srv?.closeAllConnections();
    srv?.close();
  }
}
test('manual transfer, undo, record, server verification, shared replay, shuffle', () =>
  withPage({}, async ({ p, el, enter, key, tap, job }) => {
    await enter();
    assert.equal(await el('#app').getAttribute('data-mode'), '3d');
    await key('1');
    await key('2');
    assert.equal(await el('#count').textContent(), '1');
    await key('z');
    assert.equal(await el('#count').textContent(), '0');
    await el('[data-bay="2"]').click();
    const ok = p.waitForResponse((r) => r.url().endsWith('/api/harbor') && r.status() === 200);
    await el('[data-bay="1"]').click();
    assert.deepEqual(await (await ok).json(), { shift: 1, lifts: 1, par: 1, optimal: true });
    await job('copy');
    const url = new URL(await el('#solution').inputValue());
    assert.equal(url.searchParams.get('route'), '32');
    assert.equal(await p.evaluate(() => localStorage.getItem('harbor.shift.1')), '1');
    await enter(url.search);
    assert.equal(new URL(p.url()).searchParams.get('route'), '32');
    await job('replay');
    await el('[data-solved=true]').waitFor();
    assert.equal(await el('[data-job=copy]').count(), 0);
    await job('advance');
    await tap('menu');
    await job('shuffle');
    assert.equal(new URL(p.url()).searchParams.get('mix'), '1');
    await tap('demo');
    await el('[data-solved=true]').waitFor();
    assert.equal(await p.evaluate(() => localStorage.getItem('harbor.shift.2')), null);
    await enter('?lang=en&shift=1&route=12');
    assert.match(await el('#guide').textContent(), /Invalid route/);
    await key('v');
    assert.equal(await el('#app').getAttribute('data-mode'), 'plan');
    await key('v');
    assert.equal(await el('#app').getAttribute('data-mode'), '3d');
  }));
test('all 12 optimal paths by keyboard with server verification, no assisted records', () =>
  withPage({}, async ({ p, el, enter, key, job }) => {
    await enter('?lang=sk');
    for (let i = 1; i <= 12; i++) {
      const par = Number(await el('#par').textContent());
      assert.ok(par >= 1 && par <= 30);
      for (let j = 0; j < par; j++) {
        await key('h');
        await key('Enter');
      }
      await el('[data-job=copy]').waitFor();
      assert.equal(await el('#count').textContent(), String(par));
      assert.equal(await p.evaluate((n) => localStorage.getItem('harbor.shift.' + n), i), null);
      await job('advance');
    }
    assert.match(await el('#level').textContent(), /^01/);
  }));
test('SK and EN, narrow displays, both orbit stops and model viewer', () =>
  withPage({}, async ({ p, el, enter, key, tap, job }) => {
    await enter('?lang=sk&shift=12&model=brizka');
    await el('#turntable').waitFor();
    await key('Escape');
    await el('[data-vessel=brizka]').waitFor();
    const assertFits = async (width, lang) => {
      const flaws = await p.evaluate(() => {
        const bad = [],
          r = (s) => document.querySelector(s).getBoundingClientRect();
        const bounds = r('#app');
        if (bounds.width > innerWidth + 1 || document.documentElement.scrollWidth > innerWidth + 1)
          bad.push('width');
        const tags = Array.from(document.querySelectorAll('[data-bay]'), (x) =>
          x.getBoundingClientRect()
        );
        for (let i = 0; i < tags.length; i++) {
          const a = tags[i],
            b = tags[i + 1];
          if (
            a.left < 0 ||
            a.right > innerWidth ||
            a.width < 40 ||
            a.top < r('.stage').top ||
            a.bottom > r('.stage').bottom
          )
            bad.push('off ' + i);
          if (b && a.right > b.left + 0.1) bad.push('overlap ' + i + ' ' + (a.right - b.left));
        }
        for (const btn of document.querySelectorAll('header button, footer button')) {
          const box = btn.getBoundingClientRect();
          if (
            box.left < -0.1 ||
            box.right > innerWidth + 0.1 ||
            btn.scrollWidth > btn.clientWidth + 1
          )
            bad.push(btn.id);
        }
        return bad;
      });
      assert.deepEqual(flaws, [], lang + ' / ' + width + ': ' + flaws.join(', '));
    };
    for (const lang of ['sk', 'en']) {
      if (lang === 'en') await key('l');
      for (const w of [320, 350, 375, 390, 426, 535, 630, 631, 744, 891, 1001, 1440]) {
        await p.setViewportSize({ width: w, height: w < 620 ? 755 : 960 });
        await p.evaluate(
          () => new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(() => r())))
        );
        for (const direction of ['c', 'q', 'e']) {
          if (direction !== 'c') await key('c');
          for (let i = 0; i < (direction === 'c' ? 1 : 4); i++) await key(direction);
          await assertFits(w, lang);
        }
      }
    }
    for (const width of [320, 1040]) {
      await p.setViewportSize({ width, height: 790 });
      await tap('menu');
      await job('vessel');
      await el('#turntable').waitFor();
      await key('ArrowRight');
      await job('spinL');
      const box = await el('#turntable').boundingBox();
      assert.ok(
        box.width > 200 && box.width <= width && box.y > (await el('#modalHeading').boundingBox()).y
      );
      assert.ok(box.y + box.height <= (await el('[data-job=spinL]').boundingBox()).y + 1);
      await key('Escape');
    }
  }));
test('real-time animation completes and the 2D plan works without WebGL', () =>
  withPage({ reducedMotion: 'no-preference' }, async ({ p, el, enter, key }) => {
    await enter('?lang=en&shift=1');
    await key('3');
    await key('2');
    await el('[data-busy=true]').waitFor();
    await el('[data-solved=true][data-busy=false]').waitFor();
    await el('[data-job=copy]').waitFor();
    await p.addInitScript(() => {
      const get = HTMLCanvasElement.prototype.getContext;
      HTMLCanvasElement.prototype.getContext = function (k, ...args) {
        return k.startsWith('webgl') ? null : get.call(this, k, ...args);
      };
    });
    await enter('?lang=sk');
    assert.equal(await el('#app').getAttribute('data-mode'), 'plan');
    await el('[data-stack="2"]').click();
    await el('[data-stack="1"]').click();
    await el('[data-job=copy]').waitFor();
  }));
