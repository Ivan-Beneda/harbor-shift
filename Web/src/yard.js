// The C++ chart has no I/O. libc++ retains three WASI dependencies for
// diagnostics. Return WASI EBADF, keeping the module isolated from the host.
export function makeYard(bytes) {
  const module = new WebAssembly.Module(bytes);
  const closed = () => 8;
  const wasi = { fd_write: closed, fd_close: closed, fd_seek: closed };
  for (const entry of WebAssembly.Module.imports(module)) {
    if (
      entry.module !== 'wasi_snapshot_preview1' ||
      !Object.hasOwn(wasi, entry.name) ||
      entry.kind !== 'function'
    )
      throw Error('Unsupported runtime import');
  }
  const api = new WebAssembly.Instance(module, { wasi_snapshot_preview1: wasi }).exports;
  api._initialize();
  return api;
}

export function stacks(game) {
  return Array.from({ length: game.bays() }, (_, i) =>
    Array.from({ length: game.depth() }, (_, j) => game.cell(i, j)).filter(Boolean)
  );
}

export function official(game) {
  return Array.from({ length: game.shifts() }, (_, i) => {
    game.openShift(i + 1, 0);
    return { par: game.par(), depth: game.depth(), start: stacks(game) };
  });
}
export function unpack(move) {
  return [Math.floor(move / 10) - 1, (move % 10) - 1];
}
