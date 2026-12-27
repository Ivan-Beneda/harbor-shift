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
    // Do not touch the system clipboard during a headless browser check.
    await p.addInitScript(() => Object.defineProperty(navigator, 'clipboard', {
      value: { writeText: async () => {} }, configurable: true,
    }));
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
    await job('verify');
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
      await job('verify');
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
    await el('[data-job=verify]').click();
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
    await el('[data-job=verify]').click();
    await el('[data-job=copy]').waitFor();
  }));

test('night closures, recoverable detours, parked layouts and demo return', () =>
  withPage({}, async ({ p, el, enter, key, tap }) => {
    await enter('?lang=en&shift=12&view=plan');
    await key('h');
    await key('Enter');
    const before = await el('[data-bay]').evaluateAll((els) => els.map((e) => e.getAttribute('aria-label')));
    await tap('watch');
    assert.equal(new URL(p.url()).searchParams.get('night'), '1');
    assert.equal(await el('#app').getAttribute('data-night'), 'true');
    assert.equal(await el('#signals [aria-current]').textContent(), '2');
    await key('2');
    assert.match(await el('#guide').textContent(), /closed/);
    await key('3');
    await key('2');
    assert.equal(await el('#count').textContent(), '0');
    await key('5');
    assert.equal(await el('#app').getAttribute('data-missed'), 'true');
    assert.equal(await el('#hint').isDisabled(), true);
    await key('Enter');
    assert.equal(await el('#count').textContent(), '0');
    await key('1');
    await key('5');
    assert.equal(await el('#signals [aria-current]').textContent(), '4');
    await key('n');
    assert.equal(new URL(p.url()).searchParams.has('night'), false);
    assert.deepEqual(await el('[data-bay]').evaluateAll((els) => els.map((e) => e.getAttribute('aria-label'))), before);
    await key('n');
    await key('ArrowLeft');
    await key('ArrowRight');
    assert.equal(await el('#count').textContent(), '1');
    assert.equal(await el('#signals [aria-current]').textContent(), '4');
    await key('d');
    await el('[data-busy=true]').waitFor();
    await key('d');
    assert.equal(await el('#count').textContent(), '1');
    await key('z');
    assert.equal(await el('#count').textContent(), '0');
  }));

test('all night watches finish in budget without sending a day replay or storing a record', () =>
  withPage({}, async ({ p, el, enter, key, job }) => {
    let posted = 0;
    p.on('request', (req) => { if (req.method() === 'POST') posted++; });
    await enter('?lang=sk&night=1&view=plan');
    let count = 0;
    for (let i = 1; i <= 12; i++) {
      const par = Number(await el('#par').textContent());
      for (let step = 0; step < par; step++) {
        const closed = Number(await el('#signals [aria-current]').textContent());
        await key('h');
        const from = await el('.target.from').getAttribute('data-bay');
        const to = await el('.target.to').getAttribute('data-bay');
        assert.ok(+from + 1 !== closed && +to + 1 !== closed);
        await key('Enter');
        count++;
      }
      await el('[data-solved=true]').waitFor();
      assert.equal(await el('#count').textContent(), String(par));
      assert.equal(await el('[data-job=copy]').count(), 0);
      assert.equal(await p.evaluate((n) => localStorage.getItem('harbor.shift.' + n), i), null);
      await job('advance');
    }
    assert.equal(count, 82);
    assert.equal(posted, 0);
  }));

test('night signals, view tools and controls fit at mobile and desktop widths', () =>
  withPage({}, async ({ p, enter, key }) => {
    await enter('?lang=sk&night=1&shift=12');
    for (let lang = 0; lang < 2; lang++) {
      if (lang) await key('l');
      for (const width of [320, 350, 375, 390, 426, 471, 535, 630, 631, 744, 891, 1001, 1440]) {
        await p.setViewportSize({ width, height: width < 620 ? 755 : 960 });
        await p.evaluate(() => new Promise((ok) => requestAnimationFrame(() => requestAnimationFrame(ok))));
        const bad = await p.evaluate(() => {
          const problems = [];
          if (document.documentElement.scrollWidth > innerWidth + 1) problems.push('scroll');
          for (const el of document.querySelectorAll('button:not([hidden]), #signals li')) {
            if (el.closest('[hidden]')) continue;
            const r = el.getBoundingClientRect();
            if (r.left < -0.5 || r.right > innerWidth + 0.5 || el.clientWidth + 1 < el.scrollWidth)
              problems.push(el.id || el.className || el.textContent);
          }
          const rect = (s) => document.querySelector(s).getBoundingClientRect();
          if (rect('#camera').left < rect('#viewTools').right) problems.push('toolbar overlap');
          return problems;
        });
        assert.deepEqual(bad, [], 'at width ' + width);
      }
    }
  }));

test('counterweight desk, rail limit, service isolation, undo, demo and local restart', () =>
  withPage({ viewport: { width:390, height:760 }, hasTouch:true, isMobile:true },
    async ({ p, el, enter, key }) => {
      let sent = 0;
      p.on('request', (req) => { if (req.method() === 'POST') sent++; });
      await enter('?lang=en&balance=1&shift=2');
      assert.equal(await el('#notch').textContent(), '5');
      assert.equal(await el('#goal').textContent(), '2');
      await el('[data-bay="0"]').tap();
      assert.match(await el('[data-bay="1"]').getAttribute('aria-label'), /Outside range/);
      await el('[data-bay="1"]').tap();
      assert.match(await el('#guide').textContent(), /outside 0/);
      assert.equal(await el('#count').textContent(), '0');
      await el('[data-bay="0"]').tap();
      await el('[data-bay="2"]').tap();
      await el('[data-bay="1"]').tap();
      assert.equal(await el('#notch').textContent(), '4');
      await key('f');
      await el('#options').waitFor();
      assert.match(await el('#recent').textContent(), /5 -1 = 4/);
      await key('ArrowRight');
      await key('Enter');
      await el('#panel').waitFor({state:'hidden'});
      assert.equal(await el('#count').textContent(), '1');
      await key('Enter');
      assert.equal(await el('#count').textContent(), '2');
      await key('z');
      await key('d');
      await el('[data-busy=true]').waitFor();
      await key('d');
      assert.equal(await el('#notch').textContent(), '4');
      await key('n');
      await key('h');
      await key('Enter');
      await key('n');
      await key('h');
      await key('Enter');
      await key('b');
      assert.equal(await el('#notch').textContent(), '4');
      await key('l');
      await key('v');
      await enter('?resume=1');
      assert.equal(await el('#app').getAttribute('data-balance'), 'true');
      assert.equal(await el('#app').getAttribute('data-mode'), 'plan');
      assert.equal(await el('#notch').textContent(), '4');
      assert.equal(await el('html').getAttribute('lang'), 'sk');
      await key('n');
      assert.equal(await el('#count').textContent(), '1');
      await key('n');
      assert.equal(await el('#count').textContent(), '1');
      await key('b');
      await key('z');
      assert.equal(await el('#notch').textContent(), '5');
      await key('ArrowRight');
      assert.equal(await el('#count').textContent(), '0');
      assert.equal(await el('#app').getAttribute('data-solved'), 'false');
      assert.match(await el('#guide').textContent(), /Náklad sedí/);
      assert.equal(sent, 0);
    }));

test('all 126 counterweight lifts, zero submissions and independent local scores', () =>
  withPage({}, async ({ p, el, enter, key, job }) => {
    let posted = 0;
    p.on('request', (req) => { if (req.method() === 'POST') posted++; });
    await enter('?lang=sk&balance=1&view=plan');
    let count = 0;
    for (let i=1; i<=12; i++) {
      const par = Number(await el('#par').textContent());
      for (let j=0; j<par; j++) {
        await key('h');
        const next = await el('.target.to').getAttribute('aria-label');
        assert.match(next, /Nová výška [0-6]/);
        await key('Enter');
        count++;
      }
      assert.equal(await el('#count').textContent(), String(par));
      assert.equal(await el('#notch').textContent(), await el('#goal').textContent());
      assert.equal(await el('[data-job=verify], [data-job=copy]').count(), 0);
      assert.equal(await p.evaluate((i) => localStorage.getItem('harbor.shift.' + i), i), null);
      await job('advance');
    }
    assert.equal(count,126);
    assert.equal(posted,0);
    await p.reload();
    await el('[data-ready=true]').waitFor();
    await el('#levels').click();
    assert.match(await el('.eyebrow').textContent(), /12 \/ 12/);
  }));

test('invalid saved moves, unavailable storage, no WebGL and a sorted start', () =>
  withPage({}, async ({ p, el, enter, key }) => {
    await p.addInitScript(() => {
      const get = HTMLCanvasElement.prototype.getContext;
      HTMLCanvasElement.prototype.getContext = function(k, ...args) {
        return k.startsWith('webgl') ? null : get.call(this, k, ...args);
      };
      localStorage.setItem('harbor.offline.1', JSON.stringify({
        version:1, service:'balance', shift:2, balance:[[2,1]],
        bookmarks:[['balance-2',{variant:0,assisted:false,actions:['12']}]],
      }));
    });
    await enter();
    assert.equal(await el('#app').getAttribute('data-mode'), 'plan');
    assert.equal(await el('#notch').textContent(),'5');
    assert.equal(await el('#count').textContent(),'0');
    await key('h');
    await key('Enter');
    assert.equal(await el('#notch').textContent(),'4');
    await p.evaluate(() => Object.defineProperty(window, 'localStorage', {
      get() { throw Error('storage disabled'); },
    }));
    await key('z');
    await key('Escape');
    assert.match(await el('#inside').textContent(),/Storage unavailable/);
  }));

test('counterweight controls, badges and the comparison desk fit 14 widths in SK and EN', () =>
  withPage({}, async ({ p, enter, key }) => {
    await enter('?lang=sk&balance=1&shift=12');
    for (let lang=0;lang<2;lang++) {
      if (lang) await key('l');
      for (const width of [320,350,375,390,424,425,470,535,556,630,631,744,891,1440]) {
        await p.setViewportSize({width,height:width<620?755:960});
        await key('c');
        await key('h');
        await p.evaluate(() => new Promise((ok) => requestAnimationFrame(() => requestAnimationFrame(ok))));
        const bad = await p.evaluate(() => {
          const problems = [];
          if (document.documentElement.scrollWidth > innerWidth+1) problems.push('scroll');
          for (const el of document.querySelectorAll('button:not([hidden]), #gauge b, .flag:not(:empty)')) {
            if (el.closest('[hidden], dialog:not([open])')) continue;
            const r = el.getBoundingClientRect();
            if (r.left < -0.5 || r.right > innerWidth+0.5 || el.clientWidth+1<el.scrollWidth)
              problems.push(el.id||el.className||el.textContent);
          }
          const rect = (s) => document.querySelector(s).getBoundingClientRect();
          if (rect('#camera').left < rect('#viewTools').right) problems.push('toolbar overlap');
          return problems;
        });
        assert.deepEqual(bad, [], 'at width ' + width + ': '+bad.join(', '));
        await key('f');
        const fits = await p.locator('#options').evaluate((o) => o.scrollWidth<=o.clientWidth+1);
        assert.ok(fits);
        await key('Escape');
      }
    }
  }));

test('finishing an ordinary day sends no automatic verification request', () =>
  withPage({}, async ({ p, enter, key, el }) => {
    let posted = 0;
    p.on('request', (req) => { if (req.method() === 'POST') posted++; });
    await enter('?lang=en&view=plan');
    await key('3');
    await key('2');
    await el('[data-job=verify]').waitFor();
    assert.equal(posted, 0);
  }));

test('following a shared day route preserves the parked shift and undo trail', () =>
  withPage({}, async ({ p, enter, key, job, el }) => {
    await enter('?lang=en&shift=1&view=plan');
    await key('1');
    await key('2');
    assert.equal(await el('#count').textContent(), '1');
    const before = await el('[data-bay]').evaluateAll((els) => els.map((e) => e.title));
    await enter('?lang=en&shift=1&route=32');
    await job('replay');
    await el('[data-solved=true]').waitFor();
    await job('resume');
    assert.deepEqual(await el('[data-bay]').evaluateAll((els) => els.map((e) => e.title)), before);
    assert.equal(await el('#count').textContent(), '1');
    await key('z');
    assert.equal(await el('#count').textContent(), '0');
    await key('v');
    await p.reload();
    await el('[data-ready=true]').waitFor();
    assert.equal(await el('#app').getAttribute('data-mode'), '3d');
  }));

test('animated weight travel, reduced motion and keyboard desk toggle', () =>
  withPage({ reducedMotion:'no-preference', viewport:{width:980,height:775} },
    async ({ p, enter, key, el }) => {
      await enter('?lang=en&balance=1&shift=9');
      await key('h');
      await key('Enter');
      await el('[data-busy=true]').waitFor();
      assert.equal(await el('#compare').isDisabled(), true);
      await el('[data-busy=false]').waitFor();
      assert.equal(await el('#notch').textContent(), '2');
      await key('f');
      await el('#options').waitFor();
      await key('f');
      await el('#panel').waitFor({state:'hidden'});
      await key('m');
      await key('z');
      assert.equal(await el('#notch').textContent(), '5');
      assert.equal(await el('#app').getAttribute('data-busy'), 'false');
      await p.reload();
      await el('[data-ready=true]').waitFor();
      await key('h');
      await key('Enter');
      assert.equal(await el('#app').getAttribute('data-busy'), 'false');
    }));


test('console grid navigation, modal return, sound and larger text after a reload', () =>
  withPage({reducedMotion:'no-preference'}, async ({p,enter,tap,job,key,el}) => {
    await enter('?lang=en&view=plan&balance=1');
    await tap('levels');
    await key('End');
    assert.equal(await p.evaluate(() => document.activeElement.dataset.job),'level-12');
    await key('ArrowUp');
    assert.equal(await p.evaluate(() => document.activeElement.dataset.job),'level-9');
    await key('Enter');
    assert.match(await el('#level').textContent(), /^09 /);
    await tap('compare');
    await key('End');
    assert.equal(await p.evaluate(() => document.activeElement === document.querySelector('#options').lastElementChild),true);
    await key('Home');
    await key('Escape');
    assert.equal(await p.evaluate(() => document.activeElement.id),'compare');
    await tap('menu');
    await job('type');
    await job('motion');
    assert.equal(await p.evaluate(() => document.activeElement.dataset.job),'motion');
    assert.equal(await el('[data-job=type]').getAttribute('aria-pressed'),'true');
    await key('Escape');
    await key('s');
    await el('#sound[aria-pressed=true]').waitFor();
    await key('3');
    await key('1');
    await p.reload();
    await el('[data-ready=true]').waitFor();
    assert.equal(await el('#app').getAttribute('data-large'),'true');
    assert.equal(await el('#app').getAttribute('data-still'),'true');
    await key('s');
    await el('#sound[aria-pressed=false]').waitFor();
    await key('t');
    assert.equal(await el('#app').getAttribute('data-large'),'false');
    await p.emulateMedia({reducedMotion:'reduce'});
    await tap('menu');
    assert.equal(await el('[data-job=motion]').isDisabled(),true);
  }));

test('coarse touch, 44 px keys, local restart and real lift confirmation at phone width', () =>
  withPage({hasTouch:true, isMobile:true, deviceScaleFactor:2, viewport:{width:360,height:770}},
    async ({p,enter,el,base}) => {
      const external = [];
      const posted = [];
      p.on('request',req => {
        if (new URL(req.url()).origin !== new URL(base).origin) external.push(req.url());
        if (req.method() === 'POST') posted.push(req.method());
      });
      await enter('?lang=sk&shift=1&balance=1');
      await el('[data-vessel=brizka]').waitFor();
      const small = await p.evaluate(() => Array.from(
        document.querySelectorAll('header button, .rail button, footer button, [data-bay]'),
        (node) => [node.id || node.dataset.bay,node.getBoundingClientRect()]).filter(
          ([,r]) => r.width && (r.width < 43.9 || r.height < 43.9)).map(([id]) => id));
      assert.deepEqual(small,[]);
      const bay = n => el('[data-bay="' + (n-1) + '"]').tap();
      await bay(3);
      await bay(1);
      assert.equal(await el('#notch').textContent(),'4');
      await p.reload();
      await el('[data-ready=true]').waitFor();
      assert.equal(await el('#notch').textContent(),'4');
      await el('#compare').tap();
      await el('[data-job=preview-32]').tap();
      assert.equal(await el('#count').textContent(),'1');
      await el('#hint').tap();
      await el('#panel[data-face=ticket]').waitFor();
      assert.equal(await el('#notch').textContent(),'2');
      assert.equal(await el('[data-job=verify]').count(),0);
      await el('[data-job=advance]').tap();
      await el('#lang').tap();
      assert.equal(await el('html').getAttribute('lang'),'en');
      assert.deepEqual(posted,[]);
      assert.deepEqual(external,[]);
    }));

test('large printer labels and narrow shifts stay inside the instrument rail', () =>
  withPage({}, async ({p,enter,key,tap,el}) => {
    await enter('?lang=sk&view=plan&shift=12');
    await key('t');
    for (const service of ['day','night','balance']) {
      if (service !== 'day') await key(service === 'night' ? 'n' : 'b');
      for (const width of [320,360,411,620,740,768,900,1011,1090,1180,1260,1360,1536]) {
        await p.setViewportSize({width,height:width < 700 ? 740 : 910});
        const flaws = await p.evaluate(() => {
          const names = ['header','.rail','#order','#signals','#gauge','#stops','.metric','.message','.actions'];
          const bad = names.filter(s => [...document.querySelectorAll(s)].some(n =>
            n.clientWidth && n.scrollWidth > n.clientWidth+1));
          const visible = [...document.querySelectorAll('.rail button,.rail .instrument')].filter(n => n.offsetWidth);
          for (let i=0; i<visible.length; ++i) {
            const a = visible[i].getBoundingClientRect();
            for (const other of visible.slice(i+1)) {
              if (other.contains(visible[i]) || visible[i].contains(other)) continue;
              const b = other.getBoundingClientRect();
              if (a.right>b.left+1 && b.right>a.left+1 && a.bottom>b.top+1 && b.bottom>a.top+1)
                bad.push(visible[i].id+' over '+other.id);
            }
          }
          return bad;
        });
        assert.deepEqual(flaws,[],service + ' at ' + width + ' ' + flaws.join(', '));
      }
    }
    await p.setViewportSize({width:320,height:640});
    await tap('menu');
    assert.ok(await el('#inside').evaluate(n => n.scrollWidth <= n.clientWidth+1));
    await key('Escape');
  }));
