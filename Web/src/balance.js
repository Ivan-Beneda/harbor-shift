import { unpack } from './yard.js';

export function signed(n) {
  return n > 0 ? '+' + n : String(n);
}

export function projected(height, columns, from, to) {
  return height + columns[from].at(-1) * (to > from ? 1 : -1);
}

// The distance comes from the same C++ search as the PC comparison desk.
// No mutation of the actual game, even to reconstruct the previous five lifts.
export function compare(game, columns, actions) {
  const moves = [], log = [];
  for (let a = 0; a < game.bays(); a++) {
    for (let b = 0; b < game.bays(); b++) {
      const after = game.afterLift(a, b);
      if (after < 0) continue;
      const height = projected(game.notch(), columns, a, b);
      moves.push({ from: a, to: b, height, after, optimal: after + 1 === game.remaining() });
    }
  }
  const state = columns.map((col) => col.slice());
  let current = game.notch();
  for (let i = actions.length - 1; i >= Math.max(0, actions.length - 5); i--) {
    const [from, to] = unpack(Number(actions[i]));
    const before = projected(current, state, to, from);
    log.push({ index: i + 1, from, to, current, before });
    state[from].push(state[to].pop());
    current = before;
  }
  return { moves, log };
}

export const titles = [
  ['Prvý zdvih','First lift'],
  ['Horný doraz','Upper stop'],
  ['Okruh','Round trip'],
  ['Prvý stupeň','First notch'],
  ['Od nuly','From zero'],
  ['Plný bubon','Full drum'],
  ['Tri vrstvy','Three tiers'],
  ['Úzka medzera','Narrow gap'],
  ['Dvojité zlato','Twin gold'],
  ['V strede','Dead centre'],
  ['Ťažká dvojica','Heavy pair'],
  ['Odchod lode','Departure'],
];

export function instruction(t, g, shift) {
  if (g.sorted())
    return t('Náklad sedí. Presúvaj ho cez rezervu a skonči na ',
      'Sorted. Route cargo via the spare to finish at ') + g.target() + '.';
  if (!g.turns() && shift === 1)
    return t('Začni na móle 3. Doľava odčítaj pruhy, doprava ich pripočítaj.',
      'Start at bay 3. Left subtracts stripes, right adds them.');
  if (!g.turns()) {
    switch (shift) {
      case 2: return t('Z výšky 5 sa doprava zmestí len jeden pruh. Skús ísť doľava.',
        'At 5, only one stripe fits to the right. Try moving left.');
      case 4: return t('Na výške 1 nemôžu dva pruhy ísť doľava. Najprv získaj výšku.',
        'At 1, two stripes cannot move left. Gain height first.');
      case 7: return t('Pod hornou vrstvou hľadaj náklad pre tretie mólo.',
        'Look under the top tier for cargo bound for bay 3.');
      case 8: return t('Uvoľni miesto nad dvojicou na druhom móle.',
        'Make room above the pair in bay 2.');
      case 9: return t('Zlaté kontajnery na štvrtom móle potrebujú miesto na treťom.',
        'The gold pair at bay 4 needs space in bay 3.');
      case 12: return t('Na rezervu zdvihneš len jeden pruh. Rozbor porovná obe možnosti.',
        'Only one stripe can move to the spare. Compare both options.');
    }
  }
  if (g.notch() === 0)
    return t('Si na nule. Presuň náklad doprava, aby sa závažie zdvihlo.',
      'At zero. Move right to raise the weight.');
  if (g.notch() === 6)
    return t('Si na hornom doraze. Závažie spustíš presunom doľava.',
      'At the upper stop. Move left to lower the weight.');
  if (shift >= 10 && g.notch() === 3)
    return t('Zo stredu štyri pruhy nepresunieš. Najprv skús ľahší náklad.',
      'Four stripes cannot move from 3. Shift a lighter box first.');
  if (g.notch() === g.target())
    return t('Výška sedí. Zoraď náklad a vráť sa sem.',
      'On target. Sort the cargo and come back to this notch.');
  return t('Zoraď pruhy a traf cieľ. Vľavo odčítaj pruhy, vpravo pripočítaj.',
    'Sort and reach the goal. Left subtracts stripes, right adds them.');
}
