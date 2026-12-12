import './build.mjs';
import { listen } from './http.mjs';
const app = await listen(Number(process.env.PORT ?? 4194));
console.log('Open http://127.0.0.1:' + app.address().port + '/');
