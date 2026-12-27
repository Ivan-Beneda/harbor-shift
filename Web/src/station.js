// Instrument faces are drawn in project vectors. Screen readers retain
// ordinary numeric text in the adjacent label, including the actual lift count.
const digits = [63,6,91,79,102,109,125,7,127,111];
const tubes = ['M2.8 2H11.2', 'M12 3V11.1', 'M12 12.9V21', 'M2.8 22H11.2',
  'M2 12.9V21', 'M2 3V11.1', 'M2.8 12H11.2'];
export function meter(n, min = 2) {
  const count = String(n).padStart(min, '0');
  const lamps = [...count].map((c, i) => {
    const mask = digits[Number(c)] || 64;
    const paths = [[], []];
    tubes.forEach((s, j) => paths[(mask >> j) & 1].push(s));
    if (c === '1') paths[1].push('M4 6L12 2M4 22H13');
    return '<g transform="translate(' + 16 * i + ' 0)">' +
      '<path stroke="#193337" d="' + paths[0].join('') + '"/>' +
      '<path stroke="currentColor" d="' + paths[1].join('') + '"/></g>';
  });
  return '<svg fill="none" stroke-width="2.6" viewBox="0 0 ' +
    (count.length * 16 - 2) + ' 24">' + lamps.join('') + '</svg>';
}

export function workOrder(t, columns, depth, step) {
  const max = columns.length - 1;
  const sorted = columns.slice(0, max).filter((stack, index) =>
    stack.length === depth && stack.every((box) => box === index + 1)).length;
  return [t('Vyber náklad', 'Pick cargo'), t('Vyber cieľ', 'Place cargo'),
    t('Zoradené ', 'Sorted ') + sorted + ' / ' + max].map((caption, i) =>
      '<span' + (i === step ? ' aria-current="step"' : '') + '><b aria-hidden="true">' +
      (i === 2 || i < step ? '✓' : i + 1) + '</b>' + caption + '</span>').join('');
}

// Esc and Tab retain native dialog behaviour. Grid navigation adapts to
// actual rendered columns on tablets and when the page is zoomed.
export function gridNavigation(event, grid) {
  const cells = Array.from(grid.children);
  const index = cells.indexOf(document.activeElement);
  if (index < 0 || !cells.length) return;
  const cols = getComputedStyle(grid).gridTemplateColumns.split(' ').length;
  const steps = { ArrowLeft:-1, ArrowRight:1, ArrowUp:-cols, ArrowDown:cols,
    Home:-index, End:cells.length - index - 1 };
  if (!Object.hasOwn(steps, event.key)) return;
  event.preventDefault();
  cells[Math.max(0, Math.min(cells.length - 1, index + steps[event.key]))].focus();
}
