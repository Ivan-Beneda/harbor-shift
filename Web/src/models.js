import * as T from 'three';
export const paint = [0xc9d8d6, 0xf25538, 0x04a0a9, 0xffbd29, 0x5964cb];
const ink = 0x14344b,
  coal = 0x102536,
  yellow = 0xffb526,
  trim = 0xffda69,
  light = 0xfff8dd,
  metal = 0xaac7cf,
  sea = 0x128997,
  glass = 0x18546a,
  red = 0xe34c38;
export const space = 3.12,
  rise = 1.2;
export const slot = (i, n) => (i - (n - 1) / 2) * space;
export const levelY = (i) => 0.72 + i * rise;
export const beamY = (d) => rise * d + 2.86;
const unitBox = new T.BoxGeometry(1, 1, 1);
const column = new T.CylinderGeometry(0.5, 0.5, 1, 12);
const taper = new T.CylinderGeometry(0.36, 0.5, 1, 12);
const conic = new T.ConeGeometry(0.5, 1, 10);
const rock = new T.DodecahedronGeometry(0.5, 0);
// One tiny pair of local UV maps for the rig and all its freight. Mipmaps
// soften very small scuffs instead of sparkling when the camera rotates.
function enamel() {
  const size = 128, roll = random(7139);
  const color = new Uint8Array(size * size * 4);
  const response = new Uint8Array(color.length);
  const stains = Array.from({length:size}, () => roll());
  for (let y=0; y<size; ++y) {
    for (let x=0; x<size; ++x) {
      const k = (y*size+x)*4;
      const seam = Math.min(x,y,size-1-x,size-1-y);
      const runoff = (1 - y/size) * stains[x];
      const scuffed = roll() < (seam < 3 ? .31 : .022);
      const cut = Math.sin(.33*x + .84*y) + Math.cos(x*.17-y*.054);
      const steel = scuffed && cut > .15;
      const value = 246 - 20*roll() - 34*runoff + cut * 4;
      const base = steel ? 119 : scuffed ? 176 : value;
      color.set([base, scuffed ? base*.63 : base, scuffed ? base*.45 : base, 255], k);
      response.set([128, steel ? 65 : scuffed ? 228 : 146 + roll()*56, 128,255], k);
    }
  }
  const map = (bytes) => {
    const texture = new T.DataTexture(bytes,size,size,T.RGBAFormat);
    texture.generateMipmaps = true;
    texture.magFilter = T.LinearFilter;
    texture.minFilter = T.LinearMipmapLinearFilter;
    texture.needsUpdate = true;
    return texture;
  };
  return { map:map(color), roughnessMap:map(response) };
}
const worn = enamel();
const surfaces = new T.MeshStandardMaterial({
  ...worn, roughness:0.87, metalness:0.018, flatShading:true,
});
const steel = new T.MeshStandardMaterial({
  ...worn, roughness:0.51, metalness:0.79,
});
const tint = (v, f) => new T.Color(v).multiplyScalar(f);
const pick = (i, arr) => arr[i % arr.length];
// Batch by geometry, not by colour. Each batch has one transform per part.
// Millimetre-scale raised pieces are modelled on both sides of the container.
class Kit {
  groups = new Map();
  bare = new Map();
  part(g, c, x, y, z, w, h, d, az = 0, ay = 0, ax = 0) {
    const row = {
      matrix: new T.Matrix4().compose(
        new T.Vector3(x, y, z),
        new T.Quaternion().setFromEuler(new T.Euler(ax, ay, az)),
        new T.Vector3(w, h, d)
      ),
      color: new T.Color(c),
    };
    const batches = c === metal ? this.bare : this.groups;
    if (!batches.has(g)) batches.set(g, []);
    batches.get(g).push(row);
  }
  box(...args) {
    this.part(unitBox, ...args);
  }
  round(c, x, y, z, r, h, rot = 0) {
    this.part(column, c, x, y, z, r, h, r, 0, 0, rot);
  }
  rod(c, a, b, width) {
    const start = new T.Vector3(...a),
      end = new T.Vector3(...b),
      dir = end.clone().sub(start),
      mid = start.lerp(end, 0.5);
    const length = dir.length(),
      q = new T.Quaternion().setFromUnitVectors(new T.Vector3(0, 1, 0), dir.normalize());
    const rot = new T.Euler().setFromQuaternion(q);
    this.box(c, mid.x, mid.y, mid.z, width, length, width, rot.z, rot.y, rot.x);
  }
  join(shadows = true) {
    const parts = new T.Group();
    for (const batches of [this.groups, this.bare]) for (const [shape, rows] of batches) {
      const result = new T.InstancedMesh(shape, batches === this.bare ? steel : surfaces, rows.length);
      rows.forEach(({ matrix, color }, i) => {
        result.setMatrixAt(i, matrix);
        result.setColorAt(i, color);
      });
      result.castShadow = shadows;
      result.receiveShadow = true;
      result.computeBoundingSphere();
      parts.add(result);
    }
    return parts;
  }
}
function random(seed) {
  let x = seed;
  return () => {
    x = (Math.imul(x, 1664525) + 1013904223) >>> 0;
    return x / 4294967296;
  };
}

export function cargo(id) {
  const b = new Kit(),
    hue = paint[id];
  b.box(hue, 0, 0, 0, 2.44, 1.05, 1.48);
  for (const sign of [-1, 1]) {
    const z = sign * 0.76;
    for (let i = -7; i <= 7; i++)
      b.box(i % 2 ? tint(hue, 1.05) : hue, i * 0.15, 0, z, 0.061, 0.98, 0.088);
    b.box(hue, 0, sign * 0.537, 0, 2.52, 0.083, 1.585);
    for (let i = -8; i <= 8; i++)
      b.box(tint(hue, 0.91), i * 0.136, sign * 0.575, 0, 0.066, 0.029, 1.46);
    b.box(ink, 0, -0.03, sign * 0.812, 0.84, 0.59, 0.041);
    for (let i = 0; i < id; i++)
      b.box(light, (i - (id - 1) / 2) * 0.173, -0.03, sign * 0.842, 0.09, 0.347, 0.025);
    b.box(light, -0.868, 0.242, sign * 0.814, 0.29, 0.135, 0.036);
    b.box(ink, -0.868, 0.247, sign * 0.834, 0.184, 0.037, 0.018);
    b.box(yellow, 0.928, -0.32, sign * 0.814, 0.155, 0.14, 0.024);
    for (let i=0; i<4; ++i)
      b.box(light, .84, .34 - i*.055, sign*.812, .27 - (i%2)*.07, .021, .021);
    for (const end of [-1,1]) {
      b.box(ink, end*1.14, .44, sign*.818, .092, .041, .023);
      b.box(0x743c26, end*.79, -.493, sign*.818, .32, .024, .012);
    }
    b.box(ink, sign * 1.22, 0, 0, 0.055, 1.02, 1.44);
    for (const s of [-1, 1]) {
      b.box(hue, sign * 1.26, 0, s * 0.369, 0.07, 0.987, 0.704);
      b.box(metal, sign * 1.303, 0, s * 0.269, 0.036, 0.944, 0.048);
      b.box(ink, sign * 1.33, -0.184, s * 0.286, 0.026, 0.067, 0.25);
      b.box(hue, sign * 1.17, 0, s * 0.767, 0.16, 1.075, 0.11);
      for (const end of [-1, 1])
        b.box(ink, sign * 1.168, 0.52 * end, s * 0.767, 0.145, 0.105, 0.112);
    }
  }
  return b.join();
}

function rails(b, half) {
  for (const s of [-1, 1]) {
    b.box(0x728a92, 0, 0.019, s * 1.73, half * 2, 0.036, 0.48);
    b.box(ink, 0, 0.056, s * 1.73, half * 2, 0.08, 0.113);
    b.box(metal, 0, 0.1, s * 1.73, half * 2, 0.026, 0.095);
    b.box(yellow, 0, 0.032, s * 2.88, half * 2, 0.041, 0.09);
    const count = Math.floor((2 * half) / 0.44);
    for (let i = 0; i < count; i++)
      b.box(i % 2 ? ink : trim, (i - (count - 1) / 2) * 0.44, -0.061, s * 3.13, 0.442, 0.18, 0.13);
    for (let x = 1 - half; x < half; x += 2.05) {
      b.box(coal, x, -0.785, s * 3.21, 0.524, 1.19, 0.25);
      b.box(ink, x, -0.746, s * 3.365, 0.355, 1, 0.07);
      b.box(light, x, -0.357, s * 3.409, 0.34, 0.067, 0.03);
      b.round(ink, x, 0.095, s * 2.94, 0.18, 0.22);
      b.round(yellow, x, 0.24, s * 2.94, 0.27, 0.078);
    }
  }
}
function gantry(b, half, top, dawn) {
  const yellow = dawn ? 0xf05a3d : 0xffb526;
  const trim = dawn ? 0xff956b : 0xffda69;
  for (const s of [-1, 1]) {
    const x = s * (half - 0.91);
    b.box(ink, x, 0.33, 0, 0.73, 0.45, 4.48);
    b.box(yellow, x, 0.62, 0, 0.8, 0.19, 4.49);
    for (const dir of [-1, 1]) {
      const z = dir * 1.76;
      for (const n of [-1, 1]) {
        b.round(coal, x + n * 0.22, 0.28, z, 0.45, 0.37, Math.PI / 2);
        b.round(metal, x + n * 0.22, 0.28, z + dir * 0.2, 0.213, 0.058, Math.PI / 2);
      }
      b.rod(yellow, [x, 0.61, z], [x, top + 0.12, 0.5 * dir], 0.39);
      b.rod(trim, [x - s * 0.203, 0.68, z], [x - s * 0.203, top, 0.5 * dir], 0.076);
      b.rod(ink, [x, 0.65, z], [x, 0.9, dir * 1.697], 0.43);
      for (let i = 0; i <= 3; i++)
        b.rod(
          ink,
          [x, 1 + i * 0.29, dir * (1.76 - ((0.38 + i * 0.29) * 1.26) / (top - 0.5))],
          [x, 1.12 + i * 0.29, dir * (1.76 - ((0.5 + i * 0.29) * 1.26) / (top - 0.5))],
          0.405
        );
    }
    b.box(yellow, x, top + 0.25, 0, 0.72, 0.68, 2.096);
    b.box(ink, x, top + 0.65, 0, 0.725, 0.123, 2.114);
    for (let j=0; j<12; ++j)
      b.box(metal,x,1.08+j*(top-1.42)/11,0,.62,.034,.045);
    for (const side of [-1,1])
      b.box(ink,x+side*.27,top*.53,0,.053,top-.99,.052);
    b.box(ink, x, top + 0.77, 0.49, 0.18, 0.24, 0.18);
    b.round(0xff3527, x, top + 0.942, 0.49, 0.178, 0.14);
    b.box(yellow, x, top * 0.56, 0, 0.178, 0.263, 2.26);
    if (s === -1) {
      const y = top - 0.94;
      b.box(ink, x, y, 1.16, 1.53, 1.13, 1.28);
      b.box(light, x, y + 0.55, 1.16, 1.745, 0.165, 1.42);
      b.box(yellow, x, y - 0.45, 1.16, 1.635, 0.35, 1.36);
      b.box(0x568395, x, y + 0.087, 1.804, 1.293, 0.529, 0.045);
      for (let k = -1; k <= 1; k++) b.box(ink, x + k * 0.628, y + 0.079, 1.85, 0.052, 0.65, 0.062);
      b.rod(ink,[x-.56,y-.17,1.875],[x-.29,y+.15,1.88],.047);
      b.rod(metal,[x-.44,y+.08,1.887],[x-.19,y+.18,1.89],.024);
      for (let i=0;i<5;++i) b.box(ink,x+.21+i*.052,y-.46,1.849,.026,.13,.025);
      b.box(glass, x + 0.77, y + 0.057, 1.155, 0.054, 0.525, 0.92);
      b.box(ink, x, y - 0.75, 1.34, 2.063, 0.16, 1.77);
      for (let k = 0; k < 8; k++)
        b.box(trim, x - 0.404, y - 0.12 - k * 0.485, 1.432 + k * 0.093, 0.42, 0.045, 0.099);
    }
  }
  const length = half * 2 - 0.42;
  b.box(yellow, 0, top + 0.26, 0, length, 0.54, 1.12);
  b.box(trim, 0, top + 0.58, 0, length + 0.095, 0.123, 1.15);
  b.box(ink, 0, top + 0.05, 0.584, length, 0.102, 0.069);
  b.box(ink, 0, top + 0.721, -0.29, length, 0.204, 0.174);
  b.box(metal, 0, top + 0.859, -0.29, length, 0.072, 0.149);
  const count = Math.floor(length / 0.71);
  b.box(yellow,0,top+.87,.51,length,.043,.045);
  for (let i=0; i<count; ++i) {
    const x=(i-(count-1)/2)*.71;
    b.box(yellow,x,top+.74,.51,.034,.3,.04);
    b.box(ink,x,top+.31,.607,.07,.45,.049);
    b.box(metal,x,top+.42,.64,.04,.05,.02);
    b.box(metal,x,top+.15,.64,.04,.05,.02);
  }
  for (let i = 0; i < count; i++)
    b.box(
      dawn ? 0xdb442e : 0xc97c28,
      (i - (count - 1) / 2) * 0.71,
      top + 0.33,
      0.568,
      0.076,
      0.412,
      0.046,
      i % 2 ? 0.67 : -0.67
    );
  for (let i = 1; i <= 5; i++)
    b.box(ink, half - 1.6 - i * 0.178, top + 0.317, 0.61, 0.082, 0.388, 0.055, -0.45);
  for (let i = 0; i < 3; i++)
    b.box(light, (-1 + i) * length * 0.3, top - 0.045, 0.417, 0.33, 0.105, 0.255);
}

export function quay(n, d, dawn = false) {
  const half = (n - 1) * space * 0.5 + 3.46;
  const b = new Kit();
  b.box(0x5b747b, 0, -0.925, 0, half * 2, 1.6, 6.17);
  b.box(0xadb9b3, 0, -0.116, 0, half * 2 + 0.128, 0.225, 6.24);
  for (let i = -n; i <= n; i++) b.box(0x809896, i * space * 0.5, 0.007, 0, 0.027, 0.014, 6.12);
  rails(b, half);
  for (let i = 0; i < n; i++) {
    const x = slot(i, n),
      id = (i + 1) % n,
      stripe = paint[id];
    b.box(ink, x, 0.036, 0, 2.814, 0.067, 1.993);
    b.box(0x506774, x, 0.076, 0, 2.7, 0.035, 1.88);
    for (const s of [-1, 1]) {
      b.box(stripe, x, 0.087, s * 1.212, 2.78, 0.086, 0.34);
      b.box(ink, x, 0.065, s * 2.334, 2.717, 0.104, 0.723);
      for (const side of [-1, 1]) {
        b.box(stripe, x + side * 1.321, 0.122, s * 0.772, 0.12, 0.109, 0.438);
        b.box(stripe, x + side * 0.988, 0.12, s * 2.348, 0.66, 0.03, 0.567);
      }
      if (id)
        for (let k = 0; k < id; k++)
          b.box(light, x + (k - (id - 1) / 2) * 0.219, 0.13, s * 2.348, 0.109, 0.035, 0.43);
      else b.box(light, x, 0.13, s * 2.348, 0.569, 0.035, 0.077);
    }
  }
  gantry(b, half, beamY(d), dawn);
  return b.join();
}

// The forward-facing winch is made of independent rigid groups. The wire
// changes length as the coloured block moves between seven physical stops.
export function winch(n, depth) {
  const frame = new Kit(), wheel = new Kit(), cable = new Kit(), mass = new Kit(), flag = new Kit();
  const top = beamY(depth), brass = 0xffab2e, navy = 0x182338;
  const at = (notch) => 0.81 + ((top - 2.04) * notch) / 6;
  frame.box(navy, 0, top / 2, 0, 1.49, top - 0.57, 0.36);
  frame.box(ink, 0, top / 2, 0.19, 1.28, top - 0.88, 0.06);
  frame.box(navy, 0, 0.29, 0, 1.65, 0.34, 1);
  frame.box(brass, 0, 0.52, 0, 1.67, 0.11, 1);
  for (const sign of [-1, 1]) {
    frame.box(brass, sign * 0.7, top / 2, 0.21, 0.095, top - 0.69, 0.15);
    frame.box(metal, -0.2 + sign * 0.32, top / 2, 0.26, 0.05, top - 1.21, 0.06);
    frame.rod(navy, [sign * 0.5, top - 0.51, 0], [sign * 0.4, top + 0.26, -1.88], 0.235);
  }
  for (let i = 0; i <= 6; i++)
    frame.box(light, 0.42, at(i), 0.255, i % 3 ? 0.28 : 0.41, 0.064, 0.09);
  wheel.round(navy, 0, 0, 0, 1.34, 0.43, Math.PI / 2);
  wheel.round(brass, 0, 0, 0.22, 1.23, 0.23, Math.PI / 2);
  wheel.round(0x9c4330, 0, 0, 0.34, 0.94, 0.09, Math.PI / 2);
  for (let i = 0; i < 12; i++) {
    const a = i * Math.PI / 6, c = Math.cos(a), s = Math.sin(a);
    wheel.box(brass, c * 0.65, s * 0.65, 0.19, 0.16, 0.14, 0.3, a);
    if (!(i % 2)) wheel.rod(brass, [0, 0, 0.39], [0.51 * c, 0.51 * s, 0.39], 0.108);
    wheel.round(light, 0.54 * c, 0.54 * s, 0.34, 0.064, 0.055, Math.PI / 2);
  }
  wheel.round(navy, 0, 0, 0.41, 0.39, 0.19, Math.PI / 2);
  wheel.round(light, 0, 0, 0.55, 0.19, 0.09, Math.PI / 2);
  mass.box(navy, 0, 0, 0, 0.95, 0.47, 0.58);
  mass.box(brass, 0, 0, 0.03, 1.01, 0.304, 0.62);
  for (let i = -1; i <= 1; i++)
    mass.box(navy, i * 0.266, 0, 0.347, 0.115, 0.313, 0.028, 0.48);
  for (const s of [-1, 1]) {
    mass.rod(light, [0.25 * s, 0.25, 0], [0, 0.41, 0], 0.063);
    cable.box(s > 0 ? metal : navy, s * 0.038, 0.5, 0, 0.047, 1, 0.054);
  }
  flag.box(navy, 0, 0, 0, 0.49, 0.41, 0.23);
  flag.box(0x68f5db, 0, 0, 0.15, 0.42, 0.33, 0.09);
  flag.rod(navy, [-0.08, 0, 0.2], [0, -0.07, 0.2], 0.045);
  flag.rod(navy, [0, -0.07, 0.2], [0.119, 0.091, 0.2], 0.045);
  const root = new T.Group(), gear = wheel.join(), block = mass.join(),
    wire = cable.join(), goal = flag.join();
  gear.position.set(0.13, top - 0.36, 0.51);
  root.add(frame.join(), gear, block, wire, goal);
  root.position.set(slot(n - 1, n) + 2.56, 0, 2.27);
  return {
    root,
    set(notch, target) {
      const y = at(notch);
      block.position.set(-0.25, y, 0.62);
      gear.rotation.z = -y / 0.615;
      wire.position.set(-0.25, y + 0.34, 0.59);
      wire.scale.y = top - 0.7 - y;
      goal.position.set(0.67, at(target), 0.38);
    },
  };
}

export function gulls() {
  const root = new T.Group(), pairs = [];
  for (let i = 0; i < 3; i++) {
    const bird = new T.Group();
    bird.position.set(1.33 * i, 0.16 * i, -i);
    for (const s of [-1, 1]) {
      const wing = new Kit();
      wing.rod(light, [0,0,0], [-0.04,0.12,s*0.32], 0.078);
      wing.rod(light, [-0.04,0.12,s*0.32], [-0.16,0.04,s*0.59], 0.063);
      wing.rod(ink, [-0.16,0.04,s*0.59], [-0.24,-0.02,s*0.7], 0.04);
      if (s > 0) {
        wing.box(light, 0,0,0,0.39,0.105,0.096);
        wing.box(yellow,0.208,0,0,0.087,0.049,0.048);
      }
      const part = wing.join(false);
      pairs.push({part, i, s});
      bird.add(part);
    }
    root.add(bird);
  }
  return {
    root,
    fly(t) {
      root.position.set(((t*0.89+14)%40)-20, 0.51+0.29*Math.sin(t*0.57), -7.5+0.58*Math.sin(t*0.34));
      for (const {part, i, s} of pairs) part.rotation.x = s*Math.sin(t*4.2 + i*1.7)*0.27;
    },
  };
}

export function barrier() {
  const b = new Kit();
  b.box(light, 0, 0.53, 1.49, 2.49, 0.24, 0.11);
  for (let i = -2; i <= 2; i++)
    b.box(red, i * 0.44, 0.53, 1.49, 0.205, 0.258, 0.135, -0.35);
  for (const sign of [-1, 1]) {
    b.box(ink, sign * 1.21, 0.39, 1.49, 0.132, 0.78, 0.17);
    b.round(yellow, sign * 1.21, 0.8, 1.49, 0.143, 0.118);
  }
  return b.join(false);
}

export function crane() {
  const t = new Kit(),
    g = new Kit(),
    c = new Kit();
  t.box(ink, 0, 0.259, 0, 1.34, 1.116, 1.434);
  t.box(yellow, 0, 0.282, 0, 1.202, 0.92, 1.49);
  t.box(trim, 0, 0.91, 0, 1.538, 0.222, 1.573);
  t.box(ink, 0, 1.091, 0, 0.762, 0.165, 0.754);
  t.box(red, 0, 1.185, 0, 0.43, 0.048, 0.449);
  for (const s of [-1, 1]) {
    t.round(coal, s * 0.47, 0.712, 0.685, 0.409, 0.281, Math.PI / 2);
    t.round(metal, s * 0.47, 0.712, 0.838, 0.196, 0.045, Math.PI / 2);
    t.box(light, s * 0.459, 0.33, 0.79, 0.167, 0.098, 0.058);
    c.box(coal, 0.42 * s, -0.5, 0.098, 0.04, 1, 0.04);
    g.box(ink, s * 1.098, 0.124, 0, 0.149, 0.206, 1.339);
    for (const u of [-1, 1]) g.box(yellow, s * 1.175, 0.113, u * 0.629, 0.21, 0.23, 0.18);
  }
  g.box(yellow, 0, 0.188, 0, 2.362, 0.22, 0.35);
  for (let k = -5; k <= 5; k++) g.box(ink, k * 0.19, 0.19, 0.181, 0.086, 0.205, 0.048, -0.31);
  g.box(ink, 0, 0.34, 0, 1.174, 0.142, 0.289);
  return { truck: t.join(), hook: g.join(), cables: c.join(false) };
}
function tree(b, x, y, z, k) {
  b.round(0x714734, x, y + 0.38 * k, z, 0.16 * k, 0.76 * k);
  b.part(conic, 0x276d63, x, y + 0.954 * k, z, 0.98 * k, 1.368 * k, 0.98 * k);
  b.part(conic, 0x669451, x, y + 1.236 * k, z, 0.734 * k, 1.144 * k, 0.734 * k);
}
function wharf(b, x, z) {
  b.box(0x597782, x, -1, z, 14, 1.068, 5.7);
  b.box(0xc0c4ae, x, -0.411, z, 14, 0.187, 5.76);
  for (let i = 0; i < 30; i++)
    b.box(i % 2 ? ink : yellow, x + (i - 14.5) * 0.4667, -0.43, z + 2.882, 0.467, 0.19, 0.055);
  for (let i = -3; i <= 3; i++) b.box(ink, x + i * 2, -0.927, z + 2.91, 0.39, 0.85, 0.29);
  for (let i = 0; i < 6; i++)
    for (let row = 0; row < (i % 3) + 1; row++) {
      const px = x + (i - 2.5) * 1.864,
        py = 0.122 + row * 0.917;
      const color = pick(i * 7 + row, [0x57b8b2, 0xec6a41, 0x41658b, 0xffb94a, 0x087989]);
      b.box(color, px, py, z, 1.733, 0.862, 1.258);
      for (let j = -3; j <= 3; j++) b.box(color, px + j * 0.22, py, z + 0.656, 0.093, 0.704, 0.058);
      b.box(tint(color, 0.855), px, py + 0.39, z, 1.791, 0.08, 1.328);
      b.box(light, px - 0.58, py + 0.194, z + 0.69, 0.328, 0.157, 0.028);
    }
}
export function coast() {
  const b = new Kit(),
    dice = random(7824);
  wharf(b, -10.33, -13.1);
  wharf(b, 19, -13.94);
  // A navigational light on the breakwater, with an enamel rail and access ladder.
  const x = 8.575,
    z = -10.64;
  for (let i = 0; i < 25; i++) {
    const a = (i / 25) * Math.PI * 2;
    b.part(
      rock,
      pick(i, [0x647d74, 0x8e9b91, 0x536e6c, 0x3c5960]),
      x + 2.06 * Math.cos(a),
      -1.42 + 0.26 * dice(),
      z + 1.89 * Math.sin(a),
      1.17 + dice(),
      1.82 * dice(),
      1.51,
      0.21,
      a,
      0.39
    );
  }
  b.round(0x899583, x, -0.813, z, 4.15, 1.134);
  b.round(0xacc17c, x, -0.255, z, 4.1, 0.217);
  for (let i = 0; i < 3; i++) {
    const h = 1.28;
    b.part(
      taper,
      i === 1 ? red : light,
      x,
      -0.14 + h * (i + 0.5),
      z,
      1.76 - i * 0.29,
      h,
      1.76 - i * 0.29
    );
  }
  b.round(ink, x, 3.682, z, 1.574, 0.172);
  b.round(yellow, x, 4.075, z, 0.792, 0.719);
  b.round(ink, x, 4.473, z, 1.242, 0.108);
  b.part(conic, red, x, 4.783, z, 1.347, 0.67, 1.347);
  b.round(ink, x, 5.219, z, 0.066, 0.542);
  for (let i = 0; i < 8; i++) {
    const a = i * Math.PI * 0.25;
    b.round(ink, x + Math.cos(a) * 0.444, 4.055, z + Math.sin(a) * 0.444, 0.074, 0.738);
    b.round(ink, x + Math.cos(a) * 0.729, 3.914, z + Math.sin(a) * 0.729, 0.052, 0.418);
  }
  b.box(ink, x, 0.359, z + 0.791, 0.48, 0.919, 0.087);
  b.box(glass, x, 2.994, z + 0.574, 0.227, 0.393, 0.07);
  tree(b, x - 1.321, -0.155, z + 0.41, 0.77);
  tree(b, x + 1.162, -0.171, z - 0.129, 0.58);
  for (let i = 0; i < 28; i++) {
    const px = 19 - 1.38 * i,
      rad = 3.6 + dice() * 3.2;
    b.part(
      rock,
      pick(i, [0x698d82, 0x679885, 0x6a949b]),
      px,
      -0.69,
      -22 - dice() * 4,
      rad,
      rad * 1.14,
      rad,
      0.11,
      0.44,
      0.24
    );
  }
  // A side pontoon, kept outside the playable quay.
  for (const s of [-1, 1]) {
    const side = s * 15;
    b.box(0x657876, side, -0.84, 2, 4, 1.27, 19);
    b.box(0xd0bea1, side, -0.245, 2, 4.16, 0.23, 19.01);
    for (let i = 0; i < 8; i++) {
      const u = i * 2.186 - 5.67;
      b.box(coal, side - s * 2, -0.77, u, 0.39, 1.276, 0.469);
      b.box(yellow, side - s * 1.78, -0.032, u, 0.373, 0.225, 0.32);
      b.box(
        pick(i, [0xcc5b32, 0xc0a354, 0x25868e]),
        side + s * 0.563,
        0.42,
        u,
        1.474,
        1.124,
        2.063
      );
    }
  }
  return b.join();
}
export function tug() {
  const b = new Kit();
  b.box(0xd0442f, 0, 0.082, 0, 3.781, 0.412, 1.433);
  b.box(ink, 0, 0.313, 0, 3.883, 0.305, 1.493);
  b.box(0xd1ae75, 0, 0.483, 0, 3.75, 0.095, 1.389);
  b.box(light, -0.158, 0.915, 0, 1.572, 0.836, 1.266);
  b.box(glass, -0.026, 1.249, 0, 1.513, 0.435, 1.385);
  b.box(light, -0.018, 1.505, 0, 1.689, 0.135, 1.548);
  for (const dir of [-1, 1]) {
    b.box(ink, 1.974, 0.24, dir * 0.436, 0.75, 0.469, 0.604, 0, 0.668 * dir);
    for (let i = 0; i < 3; i++)
      b.box(light, -0.68 + 0.639 * i, 1.226, dir * 0.687, 0.07, 0.45, 0.065);
    for (let i = 0; i < 5; i++) {
      const x = -1.551 + i * 0.809;
      b.round(coal, x, 0.361, dir * 0.77, 0.372, 0.138, Math.PI / 2);
      b.round(0x405060, x, 0.361, dir * 0.849, 0.175, 0.057, Math.PI / 2);
    }
    b.box(light, 1.311, 0.707, dir * 0.621, 0.971, 0.037, 0.037);
    b.box(light, 1.643, 0.597, dir * 0.621, 0.038, 0.247, 0.038);
  }
  b.round(ink, -1.295, 1.138, 0, 0.42, 1.189);
  b.round(red, -1.295, 1.535, 0, 0.444, 0.228);
  b.round(yellow, -0.373, 1.929, 0, 0.081, 0.866);
  b.box(ink, -0.372, 2.193, 0, 0.701, 0.094, 0.1);
  b.box(red, -0.573, 2.298, 0, 0.315, 0.176, 0.038);
  return b.join();
}

export function lights() {
  const b = new Kit();
  b.round(0xff5243, 0, 0.117, 0, 0.644, 0.246);
  b.part(taper, 0xff4930, 0, 0.374, 0, 0.389, 0.39, 0.389);
  b.round(light, 0, 0.49, 0, 0.31, 0.095);
  b.round(ink, 0, 0.758, 0, 0.082, 0.44);
  b.round(yellow, 0, 0.965, 0, 0.205, 0.152);
  return b.join(false);
}

export function water() {
  const ocean = new T.Mesh(
    new T.PlaneGeometry(200, 150),
    new T.ShaderMaterial({
      uniforms: {
        time: { value: 0 },
        tug: { value: new T.Vector2() },
        pierSpan: { value: 7 },
        night: { value: 0 },
        dawn: { value: 0 },
      },
      vertexShader: `varying vec2 world;
 void main(){vec4 p=modelMatrix*vec4(position,1.0);world=p.xz;gl_Position=projectionMatrix*viewMatrix*p;}`,
      fragmentShader: `varying vec2 world;
 uniform float time;
 uniform float pierSpan;
 uniform float night;
 uniform float dawn;
 uniform vec2 tug;
 float hash(vec2 p){return fract(sin(dot(mod(p,91.),vec2(71.37,63.15)))*3584.15);}
 float line(float d,float size){return 1.-smoothstep(size,size+0.022,abs(d));}
 void main(){
   vec2 p=world;
   float t=time;
   float surf=sin(p.x*.62+sin(p.y*.59+.45*t)+t*.39)+cos(p.y*1.3+.36*t);
   float glint=sin(.4*p.x+4.4*p.y+.4*surf+1.1*t);
   vec3 deep=mix(vec3(.012,.065,.103),vec3(.004,.012,.055),night);
   vec3 shallow=mix(vec3(.018,.256,.242),vec3(.013,.083,.167),night);
   vec3 c=mix(deep,shallow,clamp(.7+.07*surf+.045*glint+.024*p.y,0.,1.));
   vec2 uv=vec2(p.x*.62+.55*t,p.y*5.7+.24*sin(.61*p.x+t));
   uv.x+=hash(vec2(floor(uv.y),3.))*13.;
   vec2 cell=floor(uv);
   vec2 r=fract(uv)-.5;
   float chance=hash(cell);
   float flicker=.55+.45*sin(t*1.45+13.*chance+glint*.28);
   float flecks=line(r.y,.062+.075*chance)*(1.-smoothstep(.067,.119+flicker*.279,abs(r.x)));
   c+=mix(vec3(.54,.784,.814),vec3(.07,.33,.79),night)*flecks*(chance>.79?flicker:.0);
   if(dawn>.5){
     // Warm broken reflections stretch away from the rising sun.
     float stripe=exp(-abs(p.x+pierSpan+1.6-.41*surf-.31*glint)*.53);
     float sunstrip=smoothstep(.35,1.,glint*.52+surf*.25+.26);
     c=mix(vec3(.021,.057,.091),vec3(.087,.132,.149),clamp(.5+.18*surf+.026*p.y,0.,1.));
     c+=vec3(.85,.297,.12)*stripe*(.32+.34*sunstrip+.148*flicker+.61*flecks);
     c+=vec3(.91,.42,.26)*flecks*(chance>.68?flicker:.0);
   }
   if(night>.5){
     // Broken amber streaks below the tug, lantern and pier lights.
     vec2 a=p-tug;
     float y=p.y+.17*surf;
     float lantern=exp(-abs(p.x-8.575+.3*surf)*1.6-.39*abs(y+8.1));
     float ship=exp(-abs(a.x+.16*surf)*1.6-1.6*abs(a.y-1.13));
     float dock=exp(-1.85*abs(y-3.2))*smoothstep(.2,.8,cos(p.x*1.25+.32*surf));
     c+=vec3(.97,.41,.062)*(lantern+ship+dock)*(.16+.48*flecks+.09*glint);
   }
   c*=1.-.22*flecks*step(chance,.22);
   float edge=length(max(abs(p-vec2(.34,-.6))-vec2(pierSpan,3.23),vec2(0.)));
   c*=mix(.53,1.,smoothstep(.0,.63,edge));
   float contact=length(max(abs(p)-vec2(pierSpan,3.17),vec2(0.)));
   float foam=line(contact-.18-surf*.091,.052)*smoothstep(.25,1.6,surf+glint);
   vec2 wake=p-tug;
   float w=abs(wake.y)-.24+.307*(wake.x-2.)-.096*sin(wake.x*3.+t*3.+surf);
   foam+=line(w,.113)*smoothstep(-6.1,-.8,wake.x)*(1.-smoothstep(1.44,2.22,wake.x))*(.62+.31*glint);
   c=mix(c,mix(vec3(.77,.94,.892),vec3(.13,.41,.56),night),clamp(foam,0.,1.));
   gl_FragColor=vec4(c,1.);
   #include <colorspace_fragment>
 }`,
    })
  );
  ocean.rotation.x = -Math.PI * 0.5;
  ocean.position.y = -1.464;
  return ocean;
}
