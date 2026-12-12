import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';
import { handle } from '../api/verify.js';
const types = {
  'index.html': 'text/html;charset=UTF-8',
  'app.js': 'text/javascript',
  'app.css': 'text/css',
  'yard.wasm': 'application/wasm',
  'tug.glb': 'model/gltf-binary',
  'three-license.txt': 'text/plain',
  'wasm-notices.txt': 'text/plain',
};
export function listen(port = 0) {
  const http = createServer(async (req, res) => {
    const send = (status, body, type = 'application/json') => {
      res.writeHead(status, {
        'Content-Type': type,
        'X-Content-Type-Options': 'nosniff',
        'Cache-Control': 'no-store',
      });
      res.end(body);
    };
    try {
      const path = (req.url || '/').split('?')[0];
      if (path === '/api/harbor' && req.method === 'POST') {
        if (req.headers['sec-fetch-site'] === 'cross-site') return send(403, '{}');
        if (req.headers['content-type']?.split(';')[0] !== 'application/json')
          return send(415, '{}');
        const parts = [];
        let bytes = 0;
        for await (const part of req) {
          if ((bytes += part.length) > 32768) return send(413, '{}');
          parts.push(part);
        }
        const data = JSON.parse(
          new TextDecoder('utf-8', { fatal: true }).decode(Buffer.concat(parts))
        );
        return send(200, JSON.stringify(handle(data)));
      }
      const filename = path === '/' ? 'index.html' : path.slice(1);
      if (!['GET', 'HEAD'].includes(req.method) || !Object.hasOwn(types, filename))
        return send(404, '{}');
      send(200, await readFile(new URL('../dist/' + filename, import.meta.url)), types[filename]);
    } catch {
      send(400, '{}');
    }
  });
  return new Promise((ok, fail) => {
    http.once('error', fail);
    http.listen(port, '127.0.0.1', () => ok(http));
  });
}
