// Watch.inc also supplies Unreal's constexpr array. Reject any malformed row
// before play, including a closure beyond the capacity of that shift.
export function readWatches(text, stages) {
  const rows = text.split(/\r?\n/).map((s) => s.trim()).filter((s) => s && !s.startsWith('//'));
  if (rows.length !== stages.length) throw Error('Incomplete night watch');
  return rows.map((row, i) => {
    const m = /^HARBOR_WATCH\(([1-9]\d*), "([1-5]+)"\)$/.exec(row);
    const stage = stages[i];
    if (!m || +m[1] > 65535 || m[2].length !== stage.par ||
        [...m[2]].some((c) => +c > stage.start.length)) throw Error('Invalid night watch ' + (i + 1));
    return { variant: +m[1], signals: m[2] };
  });
}

// Walk only edges that can finish at par. The Wasm chart handles legality,
// distance and inverse transfers. Every speculative move is undone, including
// the successful branch, so requesting advice never changes the live board.
export function nightHint(game, signals) {
  const turn = game.turns();
  const remaining = signals.length - turn;
  if (remaining <= 0 || game.remaining() !== remaining) return 0;
  const block = +signals[turn] - 1;
  for (let a = 0; a < game.bays(); a++) {
    for (let b = 0; b < game.bays(); b++) {
      if (a === b || a === block || b === block || !game.moveCargo(a, b)) continue;
      try {
        if (game.remaining() === remaining - 1 && (remaining === 1 || nightHint(game, signals))) {
          return (a + 1) * 10 + b + 1;
        }
      } finally {
        game.undo();
      }
    }
  }
  return 0;
}
