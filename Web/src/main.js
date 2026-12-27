import './style.css';
import { meter, workOrder, gridNavigation } from './station.js';
import { audio, icon } from './icons.js';
import { Harbour } from './scene.js';
import { makeYard, stacks, unpack } from './yard.js';
import { handle } from '../api/verify.js';
import { nightHint } from './watch.js';
import { compare, signed, instruction, projected, titles } from './balance.js';
import { readOffline, storeOffline } from './offline.js';

// The build reads the exact timetable compiled into the native client.
const watches = HARBOR_WATCHES;

const $ = (q) => document.querySelector(q);
const button = (id) => document.getElementById(id);
const app = button('app'),
  stage = $('.stage'),
  canvas = button('canvas'),
  panel = button('panel'),
  box = button('inside');
const labels = button('bayTags'),
  plan = button('plan');
const embed = window.parent !== window;
document.body.classList.toggle('embed', embed);
const music = audio(),
  reduced = matchMedia('(prefers-reduced-motion: reduce)');
const params = new URLSearchParams(location.search);
const clamp = (t, low, high) => Math.max(low, Math.min(high, t));
const pad = (i) => String(i).padStart(2, '0');
const local = readOffline();
const explicitShift = ['shift', 'night', 'balance', 'route', 'mix', 'model'].some((q) => params.has(q));
let sk = params.has('lang') ? params.get('lang') !== 'en' : (local.sk ?? true),
  quiet = local.quiet || false,
  large = local.large || false,
  soundWanted = local.sound || false,
  savedOK = true,
  planWanted = params.has('view') ? params.get('view') === 'plan' : !!local.chart,
  game,
  scene,
  chart = false,
  lost = false;
const t = (a, b) => (sk ? a : b);
let shift = 1,
  variant = 0,
  columns = [],
  actions = [],
  source = -1,
  tip = null,
  message = '',
  assisted = false;
let moving = null,
  run = null,
  echoing = '',
  pending = null,
  revision = 0,
  autoAt = 0,
  autoFinish = false;
let dtSinceDraw = 1,
  elapsed = 0,
  near = true,
  dirty = true,
  lastX = 0,
  lastY = 0;
let balance = params.get('balance') === '1' || (!explicitShift && local.service === 'balance'),
  night = !balance && (params.get('night') === '1' || (!explicitShift && local.service === 'night')),
  nextMove = 0,
  beforeDemo = null;
const nightScores = local.night;
const balanceScores = local.balance;
const bookmarks = local.bookmarks;
const markKey = (n = shift) => (balance ? 'balance-' : night ? 'watch-' : 'shift-') + n;
const still = () => reduced.matches || quiet;
function persist() {
  if (!game) return;
  if (!run && !autoFinish && !beforeDemo) {
    if (!game.solved() && (actions.length || variant)) bookmarks.set(markKey(), snapshot());
    else bookmarks.delete(markKey());
  }
  savedOK = storeOffline({
    bookmarks, night: nightScores, balance: balanceScores,
    shift, service: balance ? 'balance' : night ? 'night' : 'day',
    sk, chart: planWanted, quiet, sound: soundWanted, large,
  });
}
const timetable = () => watches[shift - 1].signals;
const blocked = () => (night ? Number(timetable()[game.turns()] || 0) - 1 : -1);
const missed = () => night && !game.solved() && !nextMove;
function updateAdvice() {
  nextMove = night ? nightHint(game, timetable()) : game.hint();
}
const record = (i) => {
  if (balance) return balanceScores.get(i);
  if (night) return nightScores.get(i);
  try {
    const n = Number(localStorage.getItem('harbor.shift.' + i));
    return Number.isSafeInteger(n) && n >= 1 && n <= 256 ? n : null;
  } catch {
    return null;
  }
};
function remember() {
  if (balance) {
    if (!autoFinish && game.solved() && game.turns() < (record(shift) || Infinity))
      balanceScores.set(shift, game.turns());
    return;
  }
  if (night) {
    if (!autoFinish && game.solved()) nightScores.set(shift, game.turns());
    return;
  }
  if (assisted || variant || !game.solved()) return;
  const prev = record(shift);
  if (prev && prev <= game.turns()) return;
  try {
    localStorage.setItem('harbor.shift.' + shift, String(game.turns()));
  } catch {}
}
const idColor = (id) => ['#e1e9e9', 'var(--red)', 'var(--teal)', 'var(--amber)', 'var(--blue)'][id];
const bars = (n) =>
  '<span class="bars" aria-hidden="true">' + (n ? '<b></b>'.repeat(n) : '<em></em>') + '</span>';
function title(id, s) {
  const el = button(id);
  el.title = s;
  el.setAttribute('aria-label', s);
}
function reportHeight() {
  if (embed)
    parent.postMessage(
      { kind: 'lab-height', value: Math.ceil(app.getBoundingClientRect().height) },
      location.origin
    );
}
function localize() {
  document.documentElement.lang = sk ? 'sk' : 'en';
  button('lang').textContent = t('EN', 'SK');
  title('lang', t('English', 'Slovenčina'));
  button('sound').setAttribute('aria-keyshortcuts', 'S');
  button('view').setAttribute('aria-keyshortcuts', 'V');
  for (const [id, key] of Object.entries({menu:'Escape',undo:'Z',restart:'R',demo:'D',front:'C',turnLeft:'Q',turnRight:'E'}))
    button(id).setAttribute('aria-keyshortcuts',key);
  stage.setAttribute('aria-label', t('Prístav', 'Container yard'));
  for (const el of document.querySelectorAll('[data-icon]')) el.innerHTML = icon(el.dataset.icon);
  for (const [id, a, b] of [
    ['prev', 'Predchádzajúca zmena', 'Previous shift'],
    ['next', 'Ďalšia zmena', 'Next shift'],
    ['turnLeft', 'Otočiť pohľad doľava · Q', 'Orbit left · Q'],
    ['turnRight', 'Otočiť pohľad doprava · E', 'Orbit right · E'],
    ['front', 'Pohľad spredu · C', 'Front view · C'],
    ['menu', 'Pravidlá a možnosti · Esc', 'Rules and options · Esc'],
  ])
    title(id, t(a, b));
  button('levels').title = t('Vybrať zmenu', 'Select shift');
  button('levels').setAttribute('aria-description', button('levels').title);
  button('levelCaption').textContent = t('Denník', 'Logbook');
  button('countLabel').textContent = t('Ťahy', 'Lifts');
  button('parLabel').textContent = night ? 'Limit' : t('Minimum', 'Par');
  for (const [id, a, b, k] of [
    ['undo', 'Späť', 'Undo', 'Z'],
    ['restart', 'Odznova', 'Restart', 'R'],
  ]) {
    button(id).querySelector('span').textContent = t(a, b);
    button(id).title = t(a, b) + ' · ' + k;
  }
  updateSound();
}
function updateSound() {
  const selected = soundWanted || music.on;
  button('sound').innerHTML = icon(selected ? 'sound' : 'mute');
  button('sound').setAttribute('aria-pressed', String(selected));
  title('sound', soundWanted && !music.on ?
    t('Zvuk po prvom ovládaní · S', 'Sound after the first interaction · S') : t('Zvuk · S', 'Sound · S'));
}
function layout() {
  if (!game) return;
  const w = stage.clientWidth,
    h = stage.clientHeight;
  if (!w || !h) return;
  if (scene && !chart && (scene.width !== w || scene.height !== h)) scene.resize(w, h);
  const pos = chart ? [] : scene.labels();
  const gap = columns.length;
  Array.from(labels.children).forEach((el, i) => {
    const fallback = {
      left: w * (0.04 + (0.92 / gap) * (i + 0.5)),
      top: h * 0.884,
      width: (w * 0.72) / gap,
    };
    const { left, top, width } = pos[i] || fallback;
    const actual = clamp(width, Math.min(w < 390 ? 47 : 54, Math.floor(w / (gap + (balance && gap === 5 ? 2 : 1.7))) - 3), 118);
    el.style.width = actual + 'px';
    el.style.left = clamp(left, actual / 2 + 6, w - actual / 2 - 6) + 'px';
    el.style.top = clamp(top, 68, h - el.offsetHeight / 2 - 8) + 'px';
  });
  dirty = true;
  reportHeight();
}
function description(col, index) {
  const label =
    index === columns.length - 1
      ? t('Odkladacie miesto', 'Buffer')
      : t('Cieľ s počtom pruhov ', 'Target stripes ') + (index + 1);
  return (
    index +
    1 +
    '. ' +
    label +
    '. ' +
    (col.length ? t('Odspodu · ', 'Bottom to top · ') + col.join(', ') : t('Prázdne', 'Empty'))
  );
}
function createLabels() {
  labels.replaceChildren();
  plan.replaceChildren();
  plan.style.setProperty('--n', columns.length);
  for (let i = 0; i < columns.length; i++) {
    const id = (i + 1) % columns.length;
    const el = document.createElement('button');
    el.className = 'target';
    el.dataset.bay = i;
    el.style.setProperty('--color', idColor(id));
    el.innerHTML = '<span>' + (i + 1) + '</span>' + bars(id) + '<i class="flag" aria-hidden="true"></i>';
    el.addEventListener('click', () => pick(i));
    labels.append(el);
    const stack = document.createElement('button');
    stack.className = 'stack';
    stack.tabIndex = -1;
    stack.dataset.stack = i;
    stack.addEventListener('click', () => pick(i));
    plan.append(stack);
  }
  layout();
}
function line() {
  if (message) return message;
  if (run)
    return run.replay
      ? t('Prehráva sa zdieľané riešenie.', 'Playing a shared route.')
      : t('Žeriav ukazuje najkratšiu cestu.', 'Showing the shortest solution.');
  if (moving) return t('Presun ', 'Lifting ') + (moving.from + 1) + ' → ' + (moving.to + 1);
  if (game.solved()) return t('Loď môže odplávať.', 'Cleared for departure.');
  if (missed())
    return t('Do limitu sa už nezmestíš. Vráť ťah.', 'The route no longer fits. Undo the last lift.');
  if (tip && balance) {
    const next = projected(game.notch(), columns, ...tip);
    return t('Presuň ', 'Move ') + (tip[0] + 1) + ' → ' + (tip[1] + 1) +
      t(' · Výška ', ' · Height ') + game.notch() + ' ' + signed(next-game.notch()) +
      ' = ' + next + t(' · Potvrď ťah.', ' · Confirm the lift.');
  }
  if (tip)
    return (
      t('Presuň ', 'Move ') +
      (tip[0] + 1) +
      ' → ' +
      (tip[1] + 1) +
      t('. Potvrď ťah.', '. Confirm the lift.')
    );
  if (balance && source >= 0)
    return t('Doľava −', 'Left −') + columns[source].at(-1) +
      t(' · Doprava +', ' · Right +') + columns[source].at(-1) +
      t(' · Vyber cieľ.', ' · Choose a destination.');
  if (balance) return instruction(t, game, shift);
  if (source >= 0)
    return (
      t('Vyber cieľ pre kontajner zo stohu ', 'Select a destination for bay ') + (source + 1) + '.'
    );
  if (night)
    return t('Dodrž limit ťahov. Každý ťah má vlastnú uzáveru.',
      'Finish in exactly the allotted lifts. Watch the closures.');
  if (shift === 1 && !variant && game.turns() === 0)
    return t('Prázdne má zostať mólo 3. Vyber ho ako prvé.', 'Bay 3 must be empty. Pick it first.');
  return t(
    'Zoraď pruhy podľa móla. Posledné nechaj prázdne.',
    'Match the stripes to the quay. Leave the last bay empty.'
  );
}
function service() {
  app.dataset.night = String(night);
  app.dataset.still = String(still());
  app.dataset.large = String(large);
  app.dataset.alert = String((missed() && !moving) || (!!message && source >= 0));
  app.dataset.moving = String(!!moving && moving.duration > 0);
  app.style.setProperty('--travel-time', (moving?.duration || 0) + 'ms');
  button('station').textContent = balance ? t('Protiváha', 'Counterweight') :
    night ? t('Nočná služba', 'Night watch') :
    variant ? t('Obmena nákladu', 'Shuffled cargo') : t('Denná zmena', 'Day shift');
  button('order').hidden = night || balance;
  if (!night && !balance)
    button('order').innerHTML = workOrder(t, columns, game.depth(),
      moving || game.solved() ? 2 : source >= 0 ? 1 : 0);
  app.dataset.balance = String(balance);
  const next = balance ? t('Denná zmena', 'Day shift') : t('Protiváha', 'Counterweight');
  title('balance', next + ' · B');
  $('#balance i').innerHTML = icon(balance ? 'sun' : 'weight');
  $('#balance span').textContent = next;
  $('#balance b').textContent = balance ? t('Deň', 'Day') : t('Váha', 'Weight');
  button('gauge').hidden = !balance;
  if (balance) {
    $('.heightNow span').textContent = t('Výška', 'Height');
    $('.heightGoal span').textContent = t('Cieľ', 'Goal');
    button('notch').textContent = game.notch();
    button('stops').style.setProperty('--notch', String(game.notch()));
    button('goal').textContent = game.target();
    $('#compare span').textContent = t('Rozbor', 'Compare');
    title('compare', t('Rozbor ťahov', 'Compare lifts') + ' · F');
    button('compare').disabled = !!(moving || run || game.solved());
    button('stops').innerHTML = Array.from({length: 7}, (_, i) =>
      '<b class="' + (i === game.notch() ? 'here ' : '') + (i === game.target() ? 'goal' : '') + '">' + i + '</b>').join('');
  }
  app.dataset.missed = String(missed() && !moving);
  const target = night ? t('Denná zmena', 'Day shift') : t('Nočná služba', 'Night watch');
  title('watch', target + ' · N');
  $('#watch i').innerHTML = icon(night ? 'sun' : 'moon');
  $('#watch span').textContent = target;
  $('#watch b').textContent = night ? t('Deň', 'Day') : t('Noc', 'Night');
  button('signals').hidden = !night;
  if (night) {
    $('.signalLabel b').textContent = t('Uzávery', 'Closures');
    $('#signals ol').setAttribute('aria-label', t('Uzavreté mólo pri každom ťahu', 'Closed bay by lift'));
    $('#signals ol').innerHTML = [...timetable()].map((n, i) =>
      '<li' + (i < game.turns() ? ' class="past"' : i === game.turns() ? ' aria-current="step"' : '') +
        '>' + n + '</li>').join('');
  }
}
function render() {
  service();
  const busy = !!moving || !!run;
  app.dataset.busy = String(busy);
  app.dataset.mode = chart ? 'plan' : '3d';
  app.dataset.solved = String(!!game.solved());
  button('level').textContent = pad(shift) + ' / ' + game.shifts();
  button('count').textContent = game.turns();
  button('par').textContent = game.par();
  button('counter').innerHTML = meter(game.turns());
  button('minimum').innerHTML = meter(game.par());
  button('hint').setAttribute('aria-keyshortcuts', tip ? 'Enter' : 'H');
  $('#hint kbd').textContent = tip ? 'Enter' : 'H';
  const best = record(shift);
  button('kicker').textContent = balance
    ? t('Protiváha · ', 'Counterweight · ') + t(...titles[shift - 1]) + ' · 0–6'
    : night
    ? t('Nočná služba', 'Night watch') + (blocked() >= 0
      ? t(' · Uzavreté mólo ', ' · Bay closed ') + (blocked() + 1) : '')
    : variant
    ? t('Iné rozloženie ', 'Layout ') + variant
    : run
      ? t('Prehrávanie', 'Playback')
      : best
        ? t('Osobný rekord · ', 'Personal best · ') + best
        : t('Kontajnerové mólo', 'Container quay');
  button('guide').textContent = line();
  button('guide').setAttribute('aria-describedby', balance ? 'kicker gauge' : 'kicker');
  button('undo').disabled = busy || !game.turns() || !!game.solved();
  button('hint').disabled = busy || missed();
  $('#hint span').textContent = game.solved()
    ? t('Výsledok', 'Result')
    : tip
      ? t('Presunúť', 'Lift')
      : t('Tip', 'Hint');
  $('#hint i').innerHTML = icon(game.solved() || tip ? 'check' : 'hint');
  button('hint').title = tip ? 'Enter' : t('Nápoveda · H', 'Hint · H');
  $('#demo span').textContent = run ? t('Zastaviť', 'Stop') : t('Ukážka', 'Demo');
  $('#demo i').innerHTML = icon(run ? 'stop' : 'play');
  button('demo').disabled = !!moving && !run;
  button('view').hidden = !scene || lost;
  button('view').disabled = !!moving;
  $('#view span').textContent = chart ? '3D' : t('Plán', 'Plan');
  button('camera').hidden = chart;
  canvas.hidden = chart;
  plan.hidden = !chart;
  for (let i = 0; i < columns.length; i++) {
    const el = labels.children[i],
      stack = plan.children[i];
    const closed = i === blocked();
    const candidate = !closed && source >= 0 && source !== i;
    const full = candidate && columns[i].length >= game.depth();
    const preview = balance && candidate && !full;
    const next = preview ? projected(game.notch(), columns, source, i) : 0;
    const blockedByWeight = preview && (next < 0 || next > 6);
    const available = candidate && !full && !blockedByWeight;
    const label = description(columns[i], i) + (closed ? t('. Uzavreté', '. Closed') :
      blockedByWeight ? t('. Mimo rozsahu. Výška ', '. Outside range. Height ') + next :
      preview ? t('. Nová výška ', '. New height ') + next :
      available ? t('. Voľné miesto', '. Available') : full ? t('. Plné', '. Full') : '');
    const flag = el.querySelector('.flag');
    flag.innerHTML = closed ? icon('close') : full ? t('Plné', 'Full') :
      blockedByWeight ? '× ' + next : preview ? game.notch() + signed(next-game.notch()) + '=' + next :
      available ? icon('down') : '';
    for (const node of [el, stack]) {
      node.disabled = busy || !!game.solved() || missed();
      node.classList.toggle('closed', closed);
      node.classList.toggle('open', available);
      node.classList.toggle('over', blockedByWeight);
      node.setAttribute('aria-label', label);
      node.setAttribute('aria-pressed', String(source === i));
      node.classList.toggle('select', source === i);
    }
    el.title = label;
    el.classList.toggle('from', !!tip && tip[0] === i);
    el.classList.toggle('to', !!tip && tip[1] === i);
    if (chart)
      stack.innerHTML = columns[i]
        .map((c) => '<div class="bin" style="--hull:' + idColor(c) + '">' + bars(c) + '</div>')
        .join('');
  }
  if (!chart) {
    scene.mark(source);
    scene.service(night, moving ? -1 : blocked(), game.notch(), game.target());
  }
  dirty = true;
}
function snapshot() {
  return { variant, actions: actions.slice(), assisted };
}
function visit(level, change = false) {
  const saved = beforeDemo || (!run && !game.solved() ? snapshot() : null);
  if (saved) bookmarks.set(markKey(), saved);
  else bookmarks.delete(markKey());
  if (change) {
    balance = change === 'balance' && !balance;
    night = change === 'night' && !night;
    localize();
  }
  const returning = bookmarks.get(markKey(level));
  setup(level, returning?.variant || 0, false, returning);
}
function changeService() {
  visit(shift, 'night');
}
function changeBalance() {
  visit(shift, 'balance');
}
function resumeDemo() {
  const saved = beforeDemo;
  if (saved) setup(shift, saved.variant, false, saved);
}
function setup(level, shuffle = 0, keepLink = false, saved = null) {
  revision++;
  pending?.abort();
  pending = null;
  closeBox();
  shift = level;
  variant = balance ? 0 : night ? watches[shift - 1].variant : shuffle;
  beforeDemo = null;
  actions = [];
  source = -1;
  tip = null;
  message = '';
  assisted = false;
  moving = null;
  run = null;
  autoFinish = false;
  echoing = '';
  if (!(balance ? game.openBalance(shift) : game.openShift(shift, variant))) throw Error('invalid shift');
  // Park only the inputs. Restore through the exact Wasm operations so that
  // undo, hints and the solver continue from the same position.
  if (saved) {
    const valid = saved.variant === variant && (!night || saved.actions.length <= timetable().length) && saved.actions.every((move, i) => {
      const [a, b] = unpack(Number(move));
      if (a === blocked() || b === blocked() || !game.moveCargo(a, b) || game.solved()) return false;
      return !night || i === saved.actions.length - 1 || !!nightHint(game, timetable());
    });
    if (valid) {
      assisted = saved.assisted;
      actions = saved.actions.slice();
    } else {
      game.restart();
      bookmarks.delete(markKey());
      message = t('Uložené ťahy nesedia. Zmena začína odznova.',
        'Invalid saved route. This shift has restarted.');
    }
  }
  updateAdvice();
  columns = stacks(game);
  if (!chart) scene.setBoard(columns, game.depth(), balance);
  createLabels();
  if (!keepLink) persist();
  render();
  layout();
  if (!embed && !keepLink) {
    const u = new URL(location.href);
    u.searchParams.set('shift', shift);
    u.searchParams.set('lang', sk ? 'sk' : 'en');
    if (night) u.searchParams.set('night', '1');
    else u.searchParams.delete('night');
    if (balance) u.searchParams.set('balance', '1');
    else u.searchParams.delete('balance');
    if (!night && !balance && variant) u.searchParams.set('mix', variant);
    else u.searchParams.delete('mix');
    u.searchParams.delete('route');
    u.searchParams.delete('model');
    try {
      history.replaceState(null, '', u.href);
    } catch {}
  }
}
function pick(index) {
  if (!game) return;
  if (index < 0 || index >= columns.length || moving || run || game.solved() || panel.open || missed()) return;
  if (index === blocked()) {
    message = t('Toto mólo je teraz uzavreté.', 'That bay is closed for this lift.');
    music.play([155, 126]);
    render();
    return;
  }
  message = '';
  if (index === source) {
    source = -1;
    tip = null;
  } else if (source < 0) {
    if (columns[index].length) {
      source = index;
      music.play([370]);
    } else
      message = t(
        'Tu už nič nie je. Vyber stoh s nákladom.',
        'This bay is empty. Choose a loaded bay.'
      );
  } else {
    transfer(source, index);
    return;
  }
  render();
}
function transfer(from, to, back = false) {
  if (back) {
    const m = game.undo();
    if (!m) return;
    [from, to] = unpack(m);
    actions.pop();
  } else {
    if (balance && columns[to].length < game.depth()) {
      const n = projected(game.notch(), columns, from, to);
      if (n < 0 || n > 6) {
        message = t('Výsledok ', 'Notch ') + n + t(' je mimo rozsahu 0 – 6. Zmeň smer alebo náklad.',
          ' is outside 0–6. Change direction or cargo.');
        music.play([155, 126]);
        render();
        return;
      }
    }
    if (missed() || from === blocked() || to === blocked() || !game.moveCargo(from, to)) {
      message =
        game.turns() === game.capacity()
          ? t(
              'Limit ťahov. Vráť posledný ťah alebo začni znova.',
              'Lift limit. Undo a move or restart.'
            )
          : t('Mólo je plné. Vyber iné miesto.', 'That bay is full. Pick another bay.');
      if (run) run = null;
      music.play([155, 126]);
      render();
      return;
    }
    actions.push(String(from + 1) + String(to + 1));
  }
  source = -1;
  tip = null;
  message = '';
  updateAdvice();
  columns = stacks(game);
  moving = {
    from,
    to,
    started: performance.now(),
    duration: chart || still() ? 0 : run ? 865 : 1280,
  };
  if (!chart) scene.begin(from, to, columns);
  if (!run && !game.solved()) persist();
  music.crane(moving.duration);
  render();
  if (!moving.duration) finishLift();
}
function finishLift() {
  if (!moving) return;
  if (!chart) scene.slide(1);
  moving = null;
  if (game.solved()) {
    autoFinish = !!run;
    run = null;
    remember();
    persist();
    music.play([440, 554.365, 659.255, 880]);
    render();
    result();
  } else {
    if (balance && game.notch() === game.target()) music.play([659.26]);
    if (run) autoAt = performance.now() + (still() || chart ? 430 : 245);
    render();
  }
}
function hint(confirm = false) {
  if (moving || run || panel.open || missed()) return;
  if (game.solved()) {
    result();
    return;
  }
  if (confirm && tip) {
    transfer(...tip);
    return;
  }
  tip = unpack(nextMove);
  source = tip[0];
  assisted = true;
  message = '';
  persist();
  music.play([493.88]);
  render();
}
function play(path = '') {
  if (run) {
    if (beforeDemo) resumeDemo();
    else {
      run = null;
      message = '';
      render();
    }
    return;
  }
  if (moving) return;
  if (path) {
    // Following an old replay link must not consume the saved shift.
    beforeDemo = bookmarks.get(markKey()) || null;
  } else {
    const saved = beforeDemo || (game.solved() ? null : snapshot());
    if (saved) bookmarks.set(markKey(), saved);
    setup(shift, variant, true);
    beforeDemo = saved;
  }
  source = -1;
  tip = null;
  message = '';
  assisted = true;
  run = { path, replay: !!path };
  autoAt = performance.now() + 240;
  render();
}
function action(id, caption, style = '', glyph = '') {
  return (
    '<button data-job="' +
    id +
    '" class="' +
    style +
    '">' +
    (glyph ? icon(glyph) : '') +
    caption +
    '</button>'
  );
}
let exhibit;
function releasePreview() {
  exhibit?.close();
  exhibit = null;
}
function closeBox() {
  releasePreview();
  if (panel.open) panel.close();
}
function dialog(title, content, tag = (balance ? t('Protiváha ', 'Counterweight ') : night ? t('Nočná služba ', 'Night watch ') :
  t('Zmena ', 'Shift ')) + pad(shift)) {
  releasePreview();
  box.innerHTML =
    '<button data-job="close" class="icon" aria-label="' +
    t('Zavrieť', 'Close') +
    '">' +
    icon('close') +
    '</button><strong class="eyebrow">' +
    tag +
    '</strong><h2 id="modalHeading">' +
    title +
    '</h2>' +
    content;
  panel.dataset.face = box.querySelector('.grid') ? 'log' :
    box.querySelector('#turntable') ? 'vessel' : box.querySelector('.summary') ? 'ticket' :
    box.querySelector('#options') ? 'planner' : box.querySelector('[data-job=language]') ? 'manual' : 'message';
  if (!panel.open) panel.showModal();
  panel.scrollTop = 0;
  const first = box.querySelector('.cta') || box.querySelector('button');
  first?.focus({ preventScroll: true });
}
function selection() {
  const cells = Array.from({ length: game.shifts() }, (_, i) => {
    const num = i + 1,
      r = record(num);
    return action(
      'level-' + num,
      '<b>' + pad(num) + '</b>' + (balance ? '<span>' + t(...titles[i]) + '</span>' : '') +
        '<small>' + (r ? t('Rekord ', 'Best ') + r :
        num !== shift && bookmarks.get(markKey(num))?.actions.length ? t('Otvorené', 'Resume') : '—') + '</small>',
      num === shift ? 'cta' : r ? 'done' : ''
    );
  });
  const cleared = Array.from({ length: game.shifts() }, (_, i) => record(i + 1)).filter(
    Boolean
  ).length;
  dialog(
    balance ? t('Protiváha', 'Counterweight') :
    night ? t('Nočná služba', 'Night watch') : t('Vyber zmenu', 'Select a shift'),
    '<div class="grid">' +
      cells.join('') +
      '</div><p class="small">' +
      saveNote() +
      '</p>',
    (balance || night ? t('Hotovo · ', 'Cleared · ') : t('Hotovo bez pomoci · ', 'Unassisted clears · ')) +
      cleared + ' / ' + game.shifts()
  );
}
function vessel() {
  dialog(
    t('Remorkér Brízka', 'Brízka tugboat'),
    '<canvas id="turntable" tabindex="0" aria-label="' +
      t('3D model lode. Otáčaj šípkami.', '3D tugboat. Rotate with arrow keys.') +
      '"></canvas>' +
      '<p class="small">' +
      t('Potiahni prstom alebo použi šípky.', 'Drag or use the arrow keys.') +
      ' · 5 548 ' +
      t('trojuholníkov', 'triangles') +
      ' · 12 ' +
      t('materiálov', 'materials') +
      '</p>' +
      '<div class="menuOps">' +
      action('spinL', t('Doľava', 'Left'), '', 'orbitL') +
      action('spinR', t('Doprava', 'Right'), '', 'orbitR') +
      action('close', t('Späť k hre', 'Back to shift'), 'cta wide', 'play') +
      '</div>',
    t('Model z Blendera', 'Blender model')
  );
  try {
    exhibit = scene.inspect(button('turntable'));
    button('turntable').focus({ preventScroll: true });
  } catch {
    menu();
  }
}
function saveNote() {
  return savedOK
    ? t('Postup a nastavenia sa ukladajú iba v tomto prehliadači.',
      'Progress and settings are saved only in this browser.')
    : t('Ukladanie nie je dostupné. Postup zostane len v tejto karte.',
      'Storage unavailable. Progress lasts only in this tab.');
}

function compareLifts() {
  if (!balance || moving || run || game.solved()) return;
  const { moves, log } = compare(game, columns, actions);
  const route = (m) => (m.from + 1) + ' → ' + (m.to + 1);
  const cards = moves.map((m) =>
    action('preview-' + (m.from + 1) + (m.to + 1),
      '<b>' + route(m) + (m.optimal ? ' ✓' : '') + '</b><span>' +
      t('Výška ', 'Height ') + m.height + '</span><small>' +
      t('Ostáva ', 'Left ') + m.after + '</small>', m.optimal ? 'ideal' : '')).join('');
  const history = log.map((m) => '<li><span>' + pad(m.index) + '</span><b>' + route(m) +
    '</b><span>' + m.before + ' ' + signed(m.current - m.before) + ' = ' + m.current + '</span></li>').join('');
  dialog(
    t('Rozbor ťahov', 'Compare lifts'),
    '<p class="small">' + t('✓ označuje najkratšiu cestu. Číslo pod výškou udáva počet ďalších ťahov po presune.',
      '✓ marks a shortest route. The number below the height counts the lifts after this one.') +
    '</p><div id="options">' + cards + '</div><p class="small">' +
    t('Vyber presun. Potom ho potvrď na móle.', 'Choose a lift, then confirm it on the quay.') +
    '</p>' + (log.length ? '<h3>' + t('Posledné ťahy', 'Recent lifts') +
      '</h3><ol id="recent">' + history + '</ol>' : '') +
    '<div class="menuOps">' + action('close', t('Späť na mólo', 'Back to quay'), 'wide', 'back') + '</div>',
    t('Výška ', 'Height ') + game.notch() + ' · ' + t('Cieľ ', 'Goal ') + game.target()
  );
  const first = moves.findIndex((m) => m.from === source);
  button('options').children[Math.max(0, first)]?.focus({ preventScroll: true });
}

function toggleMotion() {
  if (reduced.matches) return;
  quiet = !quiet;
  app.dataset.still = String(still());
  if (still() && moving) finishLift();
  dirty = true;
  persist();
}

function toggleType() {
  large = !large;
  app.dataset.large = String(large);
  persist();
  layout();
}
function menu() {
  dialog(
    t('Ako hrať', 'How to play'),
    '<section class="bookLeaf"><p>' +
      t(
        'Vyber stoh a potom cieľ. Presunieš iba vrchný kontajner. Každé mólo zaplň podľa počtu pruhov. Posledné slúži na dočasné odkladanie.',
        'Pick a stack and then a destination. Only the top container moves. Match every bay to its stripes. Leave the last bay empty when finished.'
      ) +
      '</p><p class="small">' +
      t(
        'Čísla 1 až 5 vyberajú mólo. H ukáže tip, Enter ho vykoná. Z vráti ťah, R obnoví zmenu. Šípky menia zmeny. Q a E otáčajú pohľad, C ho vycentruje.',
        '1 to 5 select bays. H shows a hint and Enter plays it. Z undoes, R restarts, arrows change shift. Q and E orbit the scene and C recentres it.'
      ) +
      '</p><p class="small">' +
      (balance
        ? t('Vpravo k výške pripočítaj počet pruhov, vľavo ich odčítaj. Neprekroč rozsah 0 – 6. Zoraď náklad a skonči na označenej výške. F otvorí rozbor ťahov.',
          'Right adds the stripe count to the height. Left subtracts it. Stay in 0–6. Sort the cargo and finish at the marked notch. Press F to compare lifts.')
        : night
        ? t('Dodrž limit. Čísla nad mólom určujú uzávery zľava doprava. Označené mólo v danom ťahu neprijíma ani nevydáva náklad.',
          'Meet the limit. Read the closures from left to right. The marked bay cannot send or receive cargo on that lift.')
        : t('Tipy, ukážka a premiešané zmeny sa do rekordov nepočítajú.',
          'Hints, demos and shuffled shifts do not count for records.')) +
      '</p><p class="small">' + saveNote() + '</p></section><div class="menuOps">' +
      action('close', t('Pokračovať', 'Resume'), 'cta wide', 'play') +
      action('service', night ? t('Denná zmena', 'Day shift') : t('Nočná služba', 'Night watch'),
        'wide', night ? 'sun' : 'moon') +
      action('balance', balance ? t('Denná zmena', 'Day shift') : t('Protiváha', 'Counterweight'),
        'wide', balance ? 'sun' : 'weight') +
      (night || balance ? '' : action('shuffle', t('Premiešať', 'Shuffle'), '', 'swap') +
        action('initial', t('Pôvodná zmena', 'Original layout'))) +
      action('language', t('English', 'Slovenčina')) +
      action('type', t('Väčšie písmo · ', 'Large text · ') + (large ? t('Zap.', 'On') : t('Vyp.', 'Off')), 'wide') +
      action('motion', t('Obmedziť pohyb · ', 'Reduce motion · ') +
        (reduced.matches ? t('Systém', 'System') : quiet ? t('Zap.', 'On') : t('Vyp.', 'Off')), 'wide') +
      action('levels', t('Zmeny', 'Shifts')) +
      (canvas.dataset.vessel && !lost
        ? action('vessel', t('3D model · Brízka', '3D model · Brízka'), 'wide', 'focus')
        : '') +
      '</div>'
  );
  box.querySelector('[data-job=type]').setAttribute('aria-pressed',String(large));
  box.querySelector('[data-job=motion]').setAttribute('aria-pressed',String(still()));
  if (reduced.matches) box.querySelector('[data-job=motion]').disabled = true;
}
async function confirmPath() {
  if (balance || night || variant || autoFinish || !game.solved() || !panel.open || !button('verify')) return;
  const round = revision;
  pending?.abort();
  const request = new AbortController();
  pending = request;
  const timeout = setTimeout(() => request.abort(), 7900);
  const route = actions.join('');
  const valid = () => round === revision && request === pending && panel.open && button('verify') && !balance && !night;
  try {
    const req = await fetch('/api/harbor', {
      method: 'POST',
      headers: { 'content-type': 'application/json' },
      body: JSON.stringify({ shift, route }),
      signal: request.signal,
    });
    if (!req.ok) throw Error('replay');
    const data = await req.json();
    if (!valid()) return;
    if (data.shift !== shift || data.lifts !== game.turns() || data.par !== game.par())
      throw Error('mismatch');
    const url = new URL(location.pathname, location.origin);
    url.searchParams.set('lang', sk ? 'sk' : 'en');
    url.searchParams.set('shift', shift);
    url.searchParams.set('route', route);
    echoing = url.href;
    button('verify').textContent = t(
      'Server overil každý presun.',
      'All lifts verified on the server.'
    );
    const copy = box.querySelector('[data-job=copy]');
    if (copy) copy.hidden = false;
  } catch {
    if (valid()) {
      button('verify').textContent = t(
        'Hra je dokončená. Nepodarilo sa overiť odkaz.',
        'Shift complete. Link verification is unavailable.'
      );
      box.querySelector('[data-job=retry]').hidden = false;
    }
  } finally {
    clearTimeout(timeout);
  }
}
function result() {
  const perfect = game.turns() === game.par();
  const info = balance && !autoFinish
    ? t('Náklad sedí. Protiváha je na cieli ', 'Cargo sorted. Counterweight on target ') + game.target() + '.'
    : night && !autoFinish
    ? t('Všetky presuny sa zmestili do limitu.', 'All closures cleared within the lift limit.')
    : autoFinish
    ? t(
        'Ukážka je hotová. Skús túto zmenu samostatne.',
        'Demo complete. Try this shift on your own.'
      )
    : assisted
      ? t(
          'Riešenie s pomocou. Osobný rekord zostáva nezmenený.',
          'Assisted solution. Personal record unchanged.'
        )
      : variant
        ? t('Premiešaná zmena je dokončená.', 'Shuffled shift complete.')
        : perfect
          ? t('Žiadne zbytočné presuny.', 'No spare lifts.')
          : t('Dá sa to aj kratšie. Skús ušetriť pár ťahov.', 'Can you reach par in fewer lifts?');
  const stat = (l, v) => '<span><b>' + v + '</b>' + l + '</span>';
  dialog(
    autoFinish
      ? t('Koniec ukážky', 'End of demo')
      : t('Loď môže odplávať', 'Cleared for departure'),
    '<p>' +
      info +
      '</p><div class="summary">' +
      stat(t('Ťahy', 'Lifts'), game.turns()) +
      stat(t('Minimum', 'Par'), game.par()) +
      stat(t('Rekord', 'Best'), record(shift) || '—') +
      '</div>' +
      '<div class="menuOps">' +
      action(
        'advance',
        shift === 12 ? t('Prvá zmena', 'First shift') : t('Ďalšia zmena', 'Next shift'),
        'cta wide',
        'right'
      ) +
      (beforeDemo ? action('resume', t('Späť k vlastnej hre', 'Return to my position'), 'wide', 'back') : '') +
      action('again', t('Znova', 'Try again'), '', 'restart') +
      action('levels', t('Zmeny', 'Shifts')) +
      (balance || night || variant || autoFinish
        ? ''
        : '<button data-job="verify" class="wide">' +
          t('Odoslať ťahy na overenie odkazu', 'Send lifts to verify a link') +
          '</button><button hidden data-job="copy" class="wide">' +
          icon('link') +
          t('Kopírovať riešenie', 'Copy solution link') +
          '</button><button hidden class="wide" data-job="retry">' +
          t('Skúsiť overiť znova', 'Retry verification') +
          '</button>') +
      '</div><input id="solution" hidden readonly aria-label="' +
      t('Odkaz na riešenie', 'Solution link') +
      '">' +
      (balance || night || variant || autoFinish
        ? ''
        : '<p id="verify" role="status">' + t('Iba na požiadanie sa odošle číslo zmeny a poradie presunov.',
            'Only the shift number and lifts are sent, on request.') + '</p>')
  );
  // Replay verification is opt-in. Saves and settings never leave the browser.
}
async function copyResult() {
  if (!echoing) return;
  const field = button('solution');
  field.value = echoing;
  field.hidden = false;
  field.select();
  try {
    await navigator.clipboard.writeText(echoing);
    if (button('verify')) button('verify').textContent = t('Odkaz je skopírovaný.', 'Link copied.');
  } catch {
    if (button('verify'))
      button('verify').textContent = t('Skopíruj označený odkaz.', 'Copy the selected link.');
  }
}
function useLanguage() {
  sk = !sk;
  persist();
  closeBox();
  message = '';
  localize();
  render();
  layout();
  if (!embed) {
    const url = new URL(location.href);
    url.searchParams.set('lang', sk ? 'sk' : 'en');
    history.replaceState(null, '', url.href);
  }
}
function switchView() {
  if (!scene || lost || moving) return;
  chart = !chart;
  planWanted = chart;
  if (!embed) {
    const url = new URL(location.href);
    if (chart) url.searchParams.set('view', 'plan');
    else url.searchParams.delete('view');
    try { history.replaceState(null, '', url.href); } catch {}
  }
  persist();
  if (!chart) scene.setBoard(columns, game.depth(), balance);
  render();
  layout();
}
function orbit(delta) {
  if (!chart) {
    scene.rotate(delta);
    layout();
  }
}
function changeShift(delta) {
  visit(((shift - 1 + delta + game.shifts()) % game.shifts()) + 1);
}
function goBack() {
  if (!moving && !run && !game.solved() && game.turns()) transfer(-1, -1, true);
}
function keyboard(e) {
  if (e.altKey || e.ctrlKey || e.metaKey || e.repeat || panel.open || !game) return;
  const key = e.key.toLowerCase();
  const binds = {
    n: changeService,
    b: changeBalance,
    f: compareLifts,
    m: toggleMotion,
    t: toggleType,
    s: () => button('sound').click(),
    d: () => play(),
    z: goBack,
    r: () => setup(shift, variant),
    h: () => hint(),
    q: () => orbit(-7),
    e: () => orbit(7),
    c: () => orbit(0),
    v: switchView,
    arrowleft: () => changeShift(-1),
    arrowright: () => changeShift(1),
    escape: menu,
    l: useLanguage,
  };
  if (key === 'enter' && missed()) {
    e.preventDefault();
    goBack();
    return;
  }
  if (key === 'enter' && tip) {
    e.preventDefault();
    hint(true);
    return;
  }
  if (/^[1-5]$/.test(key)) {
    e.preventDefault();
    pick(Number(key) - 1);
    return;
  }
  if (Object.hasOwn(binds, key)) {
    e.preventDefault();
    binds[key]();
  }
}
function controls() {
  button('prev').onclick = () => changeShift(-1);
  button('next').onclick = () => changeShift(1);
  button('levels').onclick = selection;
  button('lang').onclick = useLanguage;
  reduced.addEventListener('change', () => {
    app.dataset.still = String(still());
    if (still() && moving) finishLift();
    if (panel.open && panel.dataset.face === 'manual') menu();
  });
  button('watch').onclick = changeService;
  button('balance').onclick = changeBalance;
  button('compare').onclick = compareLifts;
  button('menu').onclick = menu;
  button('sound').onclick = async () => {
    // After a reload browsers defer playback until the first gesture.
    // S or a tap on this switch must be able to cancel the pending choice.
    soundWanted = soundWanted && !music.on ? false : await music.toggle();
    updateSound();
    persist();
  };
  const awaken = async (e) => {
    if (!soundWanted || music.on || e.target.closest?.('#sound') || e.key?.toLowerCase() === 's') return;
    removeEventListener('keydown', awaken);
    removeEventListener('pointerdown', awaken);
    soundWanted = await music.toggle();
    updateSound();
  };
  if (soundWanted) {
    addEventListener('keydown', awaken);
    addEventListener('pointerdown', awaken);
  }
  button('undo').onclick = goBack;
  button('restart').onclick = () => setup(shift, variant);
  button('hint').onclick = () => hint(!!tip);
  button('demo').onclick = () => play();
  button('view').onclick = switchView;
  button('turnLeft').onclick = () => orbit(-7);
  button('turnRight').onclick = () => orbit(7);
  button('front').onclick = () => orbit(0);
  panel.addEventListener('close', () => {
    if (!panel.open) releasePreview();
  });
  panel.addEventListener('keydown', (event) => {
    const choices = button('options');
    if (!choices) {
      const shifts = box.querySelector('.grid');
      if (shifts) gridNavigation(event, shifts);
      return;
    }
    if (event.key.toLowerCase() === 'f') {
      event.preventDefault();
      event.stopPropagation();
      closeBox();
      return;
    }
    gridNavigation(event, choices);
  });
  panel.addEventListener('click', (e) => {
    const job = e.target.closest('[data-job]')?.dataset.job;
    if (e.target === panel || job === 'close') {
      closeBox();
      return;
    }
    if (!job) return;
    if (job.startsWith('preview-')) {
      const pair = unpack(Number(job.slice(8)));
      if (!balance || game.afterLift(...pair) < 0) return;
      closeBox();
      tip = pair;
      source = pair[0];
      assisted = true;
      message = '';
      render();
      button('hint').focus({ preventScroll: true });
      return;
    }
    if (job.startsWith('level-')) {
      const level = Number(job.slice('level-'.length));
      if (level === shift) closeBox();
      else visit(level);
      return;
    }
    switch (job) {
      case 'resume':
        resumeDemo();
        break;
      case 'balance':
        changeBalance();
        break;
      case 'type':
      case 'motion':
        if (job === 'type') toggleType();
        else toggleMotion();
        menu();
        box.querySelector('[data-job=' + job + ']')?.focus();
        break;
      case 'service':
        changeService();
        break;
      case 'vessel':
        vessel();
        break;
      case 'spinL':
        exhibit?.rotate(-0.47);
        break;
      case 'spinR':
        exhibit?.rotate(0.47);
        break;
      case 'advance':
        changeShift(1);
        break;
      case 'again':
        setup(shift, variant);
        break;
      case 'initial':
        setup(shift);
        break;
      case 'shuffle':
        setup(shift, (variant % 65535) + 1);
        break;
      case 'levels':
        selection();
        break;
      case 'language':
        useLanguage();
        break;
      case 'copy':
        copyResult();
        break;
      case 'verify':
      case 'retry':
        e.target.closest('button').hidden = true;
        button('verify').textContent = t('Kontrolujem presuny…', 'Verifying route…');
        confirmPath();
        break;
      case 'replay': {
        const route = echoing;
        echoing = '';
        closeBox();
        play(route);
        break;
      }
    }
  });
  addEventListener('keydown', keyboard);
  canvas.addEventListener('pointerdown', (e) => {
    lastX = e.clientX;
    lastY = e.clientY;
  });
  canvas.addEventListener('click', (e) => {
    if (chart || Math.hypot(lastX - e.clientX, lastY - e.clientY) > 14) return;
    pick(scene.hit(e.clientX, e.clientY));
  });
  let prev = -1;
  function hover(index) {
    if (prev === index) return;
    prev = index;
    document.body.classList.toggle('edge', index >= 0);
    Array.from(labels.children).forEach((el, i) => el.classList.toggle('forceHover', index === i));
  }
  canvas.addEventListener('pointermove', (e) => {
    if (!chart && e.pointerType !== 'touch') hover(scene.hit(e.clientX, e.clientY));
  });
  canvas.addEventListener('pointerleave', () => hover(-1));
  canvas.addEventListener('webglcontextlost', (event) => {
    event.preventDefault();
    chart = lost = true;
    message = t('3D je nedostupné. Pokračuj na pláne.', '3D is unavailable. Use the plan.');
    if (moving) finishLift();
    render();
    layout();
  });
  canvas.addEventListener('webglcontextrestored', () => {
    lost = false;
    message = '';
    render();
    layout();
  });
  new ResizeObserver(layout).observe(stage);
  new ResizeObserver(reportHeight).observe(app);
  new IntersectionObserver(([s]) => {
    near = s.isIntersecting;
    dirty = true;
  }).observe(app);
  addEventListener('pageshow', layout);
}
let last = 0;
function tick(now) {
  const delta = Math.min(100, Math.max(0, now - last));
  last = now;
  if (document.hidden || panel.open || !near) {
    if (moving) moving.started += delta;
    if (run) autoAt += delta;
  } else {
    elapsed += delta * 0.001;
    dtSinceDraw += delta;
    if (moving) {
      const x = Math.min(1, (now - moving.started) / Math.max(1, moving.duration));
      if (x >= 1 || still()) finishLift();
      else {
        if (!chart) scene.slide(x);
        dirty = true;
      }
    } else if (run && now >= autoAt) {
      let move = nextMove;
      if (run.replay) {
        move = Number(run.path.slice(0, 2));
        run.path = run.path.slice(2);
      }
      transfer(...unpack(move));
    }
  }
  if (
    !chart &&
    near &&
    !document.hidden &&
    (dirty || (!panel.open && !still() && dtSinceDraw >= 32))
  ) {
    scene.draw(elapsed, still());
    dtSinceDraw = 0;
    dirty = false;
  }
  requestAnimationFrame(tick);
}
async function start() {
  localize();
  $('#intro span').textContent = t('Pripravujem mólo…', 'Preparing the quay…');
  const response = await fetch('./yard.wasm');
  if (!response.ok) throw Error('rules');
  game = makeYard(await response.arrayBuffer());
  try {
    if (
      canvas.getContext('webgl2', { antialias: true, alpha: false, powerPreference: 'low-power' })
    )
      scene = new Harbour(canvas, () => {
        dirty = true;
      });
  } catch {
    scene = null;
  }
  chart = !scene || planWanted;
  const choose = (key, max, otherwise) => {
    const n = Number(params.get(key));
    return Number.isSafeInteger(n) && n >= 1 && n <= max ? n : otherwise;
  };
  controls();
  for (const [i, n] of nightScores) if (n !== watches[i - 1].signals.length) nightScores.delete(i);
  for (const [i, n] of balanceScores) if (n < game.balancePar(i)) balanceScores.delete(i);
  const startLevel = choose('shift', game.shifts(), explicitShift ? 1 : (local.shift || 1));
  const saved = bookmarks.get(markKey(startLevel));
  const mix = choose('mix', 65535, params.has('route') ? 0 : saved?.variant || 0);
  const restore = !params.has('route') && (!params.has('mix') || mix === saved?.variant) ? saved : null;
  setup(startLevel, mix, params.has('route'), restore);
  button('intro').hidden = true;
  if (params.has('route')) {
    try {
      if (night || balance || variant) throw Error('variation');
      const route = params.get('route');
      const summary = handle({ shift, route });
      echoing = route;
      dialog(
        t('Zdieľané riešenie', 'Shared solution'),
        '<p>' +
          t('Počet ťahov', 'Number of lifts') +
          ' · ' +
          summary.lifts +
          ' / ' +
          t('Minimum', 'Par') +
          ' · ' +
          summary.par +
          '</p><div class="menuOps">' +
          action('replay', t('Prehrať riešenie', 'Watch route'), 'cta', 'play') +
          action('close', t('Hrať sám', 'Play myself')) +
          '</div>'
      );
    } catch {
      message = t(
        'Tento postup nie je platný. Môžeš hrať od začiatku.',
        'Invalid route. You can play from the start.'
      );
      render();
    }
  }
  if (!scene) {
    message = t(
      'Zobrazený je plán bez 3D akcelerácie.',
      'Showing the map without 3D acceleration.'
    );
    render();
  }
  if (!chart) scene.draw(0, still());
  document.body.dataset.ready = 'true';
  if (params.get('model') === 'brizka' && scene && !params.has('route')) {
    const round = revision;
    scene.asset.then((ok) => {
      if (ok && !lost && !panel.open && !actions.length && !run && revision === round) vessel();
    });
  }
  requestAnimationFrame(tick);
  layout();
}
start().catch(() => {
  button('intro').hidden = false;
  $('#intro span').textContent = t('Hru sa nepodarilo načítať.', 'Could not load the game.');
  $('#intro i').innerHTML = '<button>' + t('Obnoviť', 'Retry') + '</button>';
  $('#intro button').onclick = () => location.reload();
  reportHeight();
});
