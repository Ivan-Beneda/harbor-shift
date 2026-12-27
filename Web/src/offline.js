// Day records keep their original keys. This versioned save is local only.
// Persist inputs and preferences, never derived container or solver state.
export const offlineKey = 'harbor.offline.1';
const level = (n) => Number.isInteger(n) && n >= 1 && n <= 12;

export function readOffline() {
  const clean = { bookmarks: new Map(), night: new Map(), balance: new Map() };
  try {
    const raw = localStorage.getItem(offlineKey);
    if (!raw || raw.length > 65536) return clean;
    const o = JSON.parse(raw);
    if (!o || o.version !== 1) return clean;
    if (level(o.shift)) clean.shift = o.shift;
    if (['day', 'night', 'balance'].includes(o.service)) clean.service = o.service;
    for (const key of ['sk', 'chart', 'quiet', 'sound', 'large']) {
      if (typeof o[key] === 'boolean') clean[key] = o[key];
    }
    for (const service of ['night', 'balance']) {
      if (!Array.isArray(o[service])) continue;
      for (const item of o[service]) {
        if (!Array.isArray(item)) continue;
        const [i, n] = item;
        if (level(i) && Number.isInteger(n) && n > 0 && n <= 256) clean[service].set(i, n);
      }
    }
    for (const entry of Array.isArray(o.bookmarks) ? o.bookmarks : []) {
      if (!Array.isArray(entry) || entry.length !== 2) continue;
      const [id, item] = entry;
      if (typeof id !== 'string' || !/^(?:shift|watch|balance)-(?:[1-9]|1[0-2])$/.test(id)) continue;
      if (!item || !Number.isInteger(item.variant) || item.variant < 0 || item.variant > 65535 ||
          typeof item.assisted !== 'boolean' || !Array.isArray(item.actions) || item.actions.length > 256 ||
          !item.actions.every((m) => typeof m === 'string' && /^[1-5]{2}$/.test(m))) continue;
      clean.bookmarks.set(id, { variant: item.variant, assisted: item.assisted, actions: item.actions });
    }
  } catch {
    // Invalid or unavailable data leaves a playable session.
  }
  return clean;
}

export function storeOffline({ bookmarks, night, balance, shift, service, sk, chart, quiet, sound, large }) {
  try {
    const value = JSON.stringify({
      version: 1, bookmarks: [...bookmarks], night: [...night], balance: [...balance],
      shift, service, sk, chart, quiet, sound, large,
    });
    localStorage.setItem(offlineKey, value);
    return localStorage.getItem(offlineKey) === value;
  } catch {
    return false;
  }
}
