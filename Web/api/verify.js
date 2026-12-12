import { stages } from './schedule.js';

// Never trust the client’s count or its final snapshot. Reconstruct the stacks
// from the 12 canonical starts extracted from the compiled C++ library.
export function handle(data) {
  if (
    !data ||
    typeof data !== 'object' ||
    Array.isArray(data) ||
    Object.keys(data).length !== 2 ||
    !Object.hasOwn(data, 'shift') ||
    !Object.hasOwn(data, 'route')
  )
    throw Error('format');
  const { shift, route } = data;
  if (
    !Number.isInteger(shift) ||
    shift < 1 ||
    shift > stages.length ||
    typeof route !== 'string' ||
    route.length > 512 ||
    !/^(?:[1-5][1-5])+$/.test(route)
  )
    throw Error('invalid');
  const { par, depth, start } = stages[shift - 1];
  const stacks = start.map((col) => col.slice());
  let done = false;
  for (let i = 0; i < route.length; i += 2) {
    const from = stacks[Number(route[i]) - 1],
      to = stacks[Number(route[i + 1]) - 1];
    if (done || !from?.length || !to || from === to || to.length >= depth)
      throw Error('illegal lift');
    to.push(from.pop());
    done = stacks.every((col, k) =>
      k === stacks.length - 1 ? !col.length : col.length === depth && col.every((x) => x === k + 1)
    );
  }
  if (!done) throw Error('incomplete');
  return { shift, lifts: route.length / 2, par, optimal: route.length === 2 * par };
}
