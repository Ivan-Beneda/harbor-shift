import * as T from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import {
  slot,
  rise,
  levelY,
  beamY,
  cargo,
  quay,
  crane,
  barrier,
  winch,
  gulls,
  coast,
  tug,
  lights,
  water,
} from './models.js';

const clamp = (t, min = 0, max = 1) => Math.max(min, Math.min(max, t));
const ease = (t) => {
  t = clamp(t);
  return t * t * (3 - 2 * t);
};
const mix = (a, b, u) => a + (b - a) * ease(u);
const rad = (angle) => (angle * Math.PI) / 180;
function discard(scene, part) {
  if (!part) return;
  part.traverse((m) => {
    if (m.isInstancedMesh) m.dispose();
  });
  scene.remove(part);
}

export class Harbour {
  constructor(canvas, invalidate) {
    this.canvas = canvas;
    this.scene = new T.Scene();
    this.camera = new T.OrthographicCamera(-12, 12, 6, -6, 0.05, 110);
    this.renderer = new T.WebGLRenderer({
      canvas,
      antialias: true,
      alpha: false,
      powerPreference: 'low-power',
    });
    const render = this.renderer;
    render.shadowMap.enabled = true;
    render.shadowMap.type = T.PCFShadowMap;
    render.shadowMap.autoUpdate = false;
    this.scene.background = new T.Color(0x71bfc8);
    this.scene.fog = new T.Fog(0x9db9be, 35, 67);
    const hemisphere = new T.HemisphereLight(0xfffaf1, 0xacc9d8, 1.96),
      sun = new T.DirectionalLight(0xfff0d7, 2.38);
    sun.position.set(-11, 21, 9);
    sun.castShadow = true;
    Object.assign(sun.shadow.camera, {
      left: -14,
      right: 14,
      top: 15,
      bottom: -14,
      near: 1,
      far: 59,
    });
    sun.shadow.camera.updateProjectionMatrix();
    sun.shadow.mapSize.set(1536, 1536);
    sun.shadow.bias = -0.0002;
    sun.shadow.normalBias = 0.018;
    sun.shadow.radius = 1.8;
    this.sun = sun;
    this.hemisphere = hemisphere;
    this.night = false;
    this.dawn = false;
    this.heightNow = -1;
    this.gulls = gulls();
    this.gulls.root.visible = false;
    this.scene.add(this.gulls.root);
    this.gate = barrier();
    this.gate.visible = false;
    this.lamps = [-1, 0, 1].map(() => new T.PointLight(0xffdfad, 36, 8, 2));
    this.beacon = new T.PointLight(0xffb858, 5, 4, 2);
    this.beacon.position.set(8.42, 4.1, -10.09);
    this.cabin = new T.PointLight(0xffca76, 2.2, 3.2, 2);
    this.lanterns = new T.Group();
    this.lanterns.add(...this.lamps, this.beacon, this.cabin);
    this.lanterns.visible = false;
    this.ship = tug();
    this.ocean = water();
    this.pins = [lights(), lights(), lights()];
    this.rig = crane();
    this.scene.add(
      hemisphere,
      sun,
      this.gate,
      this.lanterns,
      coast(),
      this.ship,
      this.ocean,
      ...this.pins,
      ...Object.values(this.rig)
    );
    this.ship.rotation.y = 0.074;
    // The small instanced proxy remains usable if optional artwork fails to load.
    this.asset = new GLTFLoader()
      .loadAsync('./tug.glb')
      .then(({ scene: vessel }) => {
        if (this.disposed) return false;
        vessel.traverse((m) => {
          if (m.isMesh) {
            m.castShadow = true;
            m.receiveShadow = true;
          }
        });
        vessel.rotation.copy(this.ship.rotation);
        vessel.position.copy(this.ship.position);
        discard(this.scene, this.ship);
        this.scene.add(vessel);
        this.ship = vessel;
        render.shadowMap.needsUpdate = true;
        canvas.dataset.vessel = 'brizka';
        invalidate();
        return true;
      })
      .catch(() => false);
    this.angle = 9;
    this.elapsed = 0;
    this.shadowTick = -10;
    this.stacks = [];
    this.piles = [];
    this.count = 0;
    this.depth = 0;
    this.selected = -1;
    this.ready = false;
    this.hover = -1;
    this.width = 0;
    this.height = 0;
    this.halo = new T.Group();
    const mat = new T.MeshBasicMaterial({ color: 0xffe270, toneMapped: false });
    for (const s of [-1, 1]) {
      for (const [x, z, w, d] of [
        [1.387 * s, 0, 0.065, 1.862],
        [0, s * 0.939, 2.827, 0.063],
      ]) {
        const bar = new T.Mesh(new T.BoxGeometry(w, 0.044, d), mat);
        bar.position.set(x, 0, z);
        this.halo.add(bar);
      }
    }
    this.scene.add(this.halo);
  }
  service(night, closed, height, goal) {
    this.gate.visible = closed >= 0;
    if (closed >= 0) this.gate.position.x = slot(closed, this.count);
    const dawn = height >= 0;
    this.heightNow = height;
    this.goal = goal;
    if (this.winch && !this.flight) this.winch.set(height, goal);
    if (this.night === night && this.dawn === dawn) return;
    this.dawn = dawn;
    this.gulls.root.visible = dawn;
    this.ocean.material.uniforms.dawn.value = Number(dawn);
    this.night = night;
    this.lanterns.visible = night || dawn;
    this.sun.color.setHex(dawn ? 0xffb779 : night ? 0x94bbff : 0xfff0d7);
    this.scene.fog.color.setHex(dawn ? 0xb9967a : night ? 0x15344a : 0x9db9be);
    this.sun.position.set(-11, dawn ? 13 : 21, 9);
    this.sun.intensity = dawn ? 2.82 : night ? 0.85 : 2.38;
    this.hemisphere.color.setHex(dawn ? 0xffe6f4 : night ? 0x92b5ff : 0xfffaf1);
    this.hemisphere.groundColor.setHex(dawn ? 0x8c88c6 : night ? 0x5875c6 : 0xacc9d8);
    this.hemisphere.intensity = night ? 0.93 : dawn ? 1.52 : 1.78;
    this.ocean.material.uniforms.night.value = Number(night);
    this.renderer.shadowMap.needsUpdate = true;
  }
  setBoard(stacks, deep, balance) {
    const n = stacks.length;
    this.flight = null;
    this.selected = -1;
    this.hover = -1;
    if (this.count !== n || this.depth !== deep || !!this.winch !== balance) {
      discard(this.scene, this.deck);
      this.count = n;
      this.depth = deep;
      this.deck = quay(n, deep, balance);
      discard(this.scene, this.winch?.root);
      this.winch = balance ? winch(n, deep) : null;
      if (this.winch) this.scene.add(this.winch.root);
      this.scene.add(this.deck);
      this.ocean.material.uniforms.pierSpan.value = (n - 1) * 1.56 + 3.46;
      this.rig.truck.position.y = beamY(deep);
      this.lamps.forEach((lamp, i) => {
        lamp.position.set((i - 1) * (slot(n - 1, n) + 1.5) * 0.75, beamY(deep) - 0.84, 2.52);
      });
    }
    for (const row of this.piles) for (const m of row) discard(this.scene, m);
    this.piles = stacks.map((col, i) =>
      col.map((color, j) => {
        const m = cargo(color);
        m.position.set(slot(i, n), levelY(j), 0);
        this.scene.add(m);
        return m;
      })
    );
    this.stacks = stacks;
    this.carX = slot(n - 1, n) + 1.085;
    this.mark(-1);
    this.positionHook(this.carX, beamY(deep) - 0.935);
    this.setCamera();
    this.renderer.shadowMap.needsUpdate = true;
  }
  resize(width, height) {
    this.width = width;
    this.height = height;
    const ratio = Math.max(
      1,
      Math.min(window.devicePixelRatio || 1, Math.sqrt(1500000 / (height * width)), 2)
    );
    this.renderer.setPixelRatio(ratio);
    this.renderer.setSize(width, height, false);
    this.setCamera();
  }
  setCamera() {
    if (!this.height || !this.count) return;
    const a = rad(this.angle),
      aspect = this.width / this.height;
    const pitch = rad(28 + (aspect < 1.46 ? 4 : 0));
    const size = Math.max(
      (this.count - 1) * 3.12 + (this.winch && this.width < 630 ? 8.19 : 7.24),
      (10.16 + (this.depth - 2) * 1.3 + Math.abs(Math.sin(a)) * 1.86) * aspect
    );
    const centerY = this.depth === 2 ? 2.18 : 2.76;
    const target = new T.Vector3(0, centerY, 0.35);
    const c = this.camera;
    c.position
      .set(
        32 * Math.sin(a) * Math.cos(pitch),
        32 * Math.sin(pitch),
        32 * Math.cos(a) * Math.cos(pitch)
      )
      .add(target);
    c.lookAt(target);
    c.left = -size / 2;
    c.right = size / 2;
    c.top = size / 2 / aspect;
    c.bottom = -size / 2 / aspect;
    c.updateProjectionMatrix();
    c.updateMatrixWorld();
    this.ready = true;
  }
  project(x, y, z) {
    const v = new T.Vector3(x, y, z).project(this.camera);
    return [((v.x + 1) * this.width) / 2, ((1 - v.y) * this.height) / 2];
  }
  labels() {
    if (!this.ready) return [];
    return this.stacks.map((col, i) => {
      const x = slot(i, this.count);
      const [left, top] = this.project(x, 0.13, 2.36);
      return {
        left,
        top: top + Math.max(0, 51 - this.width * 0.058),
        width: this.project(x + 2.55, 0, 0)[0] - this.project(x, 0, 0)[0],
      };
    });
  }
  hit(left, top) {
    const r = this.canvas.getBoundingClientRect();
    const x = left - r.left,
      y = top - r.top;
    let closest = -1,
      score = Infinity;
    this.stacks.forEach((col, i) => {
      const center = slot(i, this.count);
      const roof = this.project(center, rise * col.length + 0.555, -1.27),
        base = this.project(center, -0.36, 2.9);
      let w = this.project(center + 1.55, 0, 0)[0] - this.project(center, 0, 0)[0];
      const cx = roof[0] + (base[0] - roof[0]) * clamp((y - roof[1]) / (base[1] - roof[1]));
      const distance = Math.abs(x - cx);
      if (distance <= w && y >= roof[1] - 5 && y <= base[1] && distance < score) {
        score = distance;
        closest = i;
      }
    });
    return closest;
  }
  positionHook(x, y) {
    this.carX = x;
    const top = beamY(this.depth);
    this.rig.truck.position.x = x;
    this.rig.hook.position.set(x, y, 0);
    this.rig.cables.position.set(x, top - 0.12, 0);
    this.rig.cables.scale.y = Math.max(0.08, top - y - 0.393);
  }
  mark(index) {
    this.selected = index;
    this.halo.visible = index >= 0 && !this.flight && !!this.piles[index];
    if (this.halo.visible)
      this.halo.position.set(slot(index, this.count), this.piles[index].length * rise + 0.147, 0);
  }
  rotate(delta) {
    this.angle = delta === 0 ? 0 : clamp(this.angle + delta, -22, 22);
    this.setCamera();
  }
  begin(from, to, stacks) {
    const crate = this.piles[from].pop(),
      layer = this.piles[to].length;
    if (!crate) throw Error('Missing container');
    this.piles[to].push(crate);
    this.stacks = stacks;
    this.flight = {
      crate,
      travelFrom: this.carX,
      startHeight: this.heightNow,
      x0: crate.position.x,
      y0: crate.position.y,
      x1: slot(to, this.count),
      y1: levelY(layer),
    };
    this.mark(-1);
    this.slide(0);
  }
  slide(t) {
    const f = this.flight;
    if (!f) return;
    // Empty approach, lower the spreader, lift clear, traverse, put down, retract.
    const up = beamY(this.depth) - 1.52,
      park = up + 0.585;
    const move = (t - 0.433) / 0.263,
      high = mix(f.y0, up, (t - 0.256) / 0.177);
    const cx = mix(f.x0, f.x1, move);
    const cy = mix(high, f.y1, (t - 0.696) / 0.165);
    const hookX = mix(mix(f.travelFrom, f.x0, t / 0.123), f.x1, move);
    const hookY =
      t < 0.256
        ? mix(park, f.y0 + 0.585, (t - 0.123) / 0.133)
        : mix(cy + 0.585, park, (t - 0.861) / 0.139);
    this.positionHook(hookX, hookY);
    this.winch?.set(mix(f.startHeight, this.heightNow, move), this.goal);
    f.crate.position.set(cx, cy, 0);
    if (t >= 1) {
      f.crate.position.set(f.x1, f.y1, 0);
      this.flight = null;
    }
    this.renderer.shadowMap.needsUpdate = true;
  }
  draw(time, reduced = false) {
    if (!this.ready) return;
    const t = reduced ? 0 : time;
    this.ocean.material.uniforms.time.value = t;
    if (this.dawn) this.gulls.fly(t);
    const px = ((t * 0.46 + 21.4) % 45) - 22.5;
    this.ship.position.set(
      px,
      -1.44 + 0.046 * Math.sin(t * 2.888),
      -7.37 + 0.36 * Math.sin(t * 0.16 + 0.21)
    );
    this.cabin.position.set(px - 0.26, this.ship.position.y + 1.78, this.ship.position.z + 0.87);
    this.ship.rotation.x = Math.sin(t * 1.83) * 0.034;
    this.ship.rotation.z = Math.sin(t * 1.12) * 0.015;
    this.ocean.material.uniforms.tug.value.set(px, this.ship.position.z);
    this.pins.forEach((v, i) => {
      const [x, z] = [
        [-5.62, -5.22],
        [5.3, 5.48],
        [-3.73, 6.21],
      ][i];
      v.position.set(x, -1.487 + 0.04 * Math.sin(t * 2.26 + i), z);
      v.rotation.z = Math.sin(2 * t + i * 1.71) * 0.05;
    });
    if (this.halo.visible)
      this.halo.position.y =
        this.piles[this.selected].length * rise + 0.164 + 0.053 * Math.sin(t * 4.5);
    if (t - this.shadowTick > 0.145) {
      this.renderer.shadowMap.needsUpdate = true;
      this.shadowTick = t;
    }
    this.renderer.render(this.scene, this.camera);
  }
  inspect(canvas) {
    const renderer = new T.WebGLRenderer({
      canvas,
      antialias: true,
      alpha: true,
      powerPreference: 'low-power',
    });
    renderer.setSize(928, 572, false);
    const gallery = new T.Scene();
    const eye = new T.OrthographicCamera(-2.87, 2.87, 1.77, -1.77, 0.01, 50);
    const key = new T.DirectionalLight(0xffefd7, 2.52),
      rim = new T.DirectionalLight(0xa6ddff, 1.6);
    key.position.set(-5, 9, 7);
    rim.position.set(6, 5, -4);
    const model = this.ship.clone();
    model.position.set(0, 0, 0);
    model.rotation.set(0, 0, 0);
    gallery.add(new T.HemisphereLight(0xfffaf0, 0xaccfe8, 1.96), key, rim, model);
    let angle = 0.61,
      pitch = 0.32,
      drag;
    const paint = () => {
      const r = 10 * Math.cos(pitch);
      eye.position.set(
        Math.sin(angle) * r + 0.08,
        1.05 + 10 * Math.sin(pitch),
        Math.cos(angle) * r
      );
      eye.lookAt(0.08, 1.05, 0);
      renderer.render(gallery, eye);
    };
    const rotate = (a = 0, b = 0) => {
      angle += a;
      pitch = clamp(pitch + b, -0.25, 1.35);
      paint();
    };
    canvas.onpointerdown = (e) => {
      canvas.setPointerCapture(e.pointerId);
      drag = [e.clientX, e.clientY];
    };
    canvas.onpointermove = (e) => {
      if (!drag || !canvas.hasPointerCapture(e.pointerId)) return;
      rotate((drag[0] - e.clientX) * 0.013, (e.clientY - drag[1]) * 0.011);
      drag = [e.clientX, e.clientY];
    };
    canvas.onlostpointercapture = () => {
      drag = null;
    };
    canvas.onkeydown = (e) => {
      const step = {
        ArrowLeft: [-0.29],
        ArrowRight: [0.29],
        ArrowDown: [0, -0.18],
        ArrowUp: [0, 0.18],
        Home: [0.61 - angle, 0.32 - pitch],
      };
      if (Object.hasOwn(step, e.key)) {
        e.preventDefault();
        rotate(...step[e.key]);
      }
    };
    paint();
    return {
      rotate,
      close() {
        renderer.dispose();
        renderer.forceContextLoss();
      },
    };
  }
  dispose() {
    this.disposed = true;
    this.scene.traverse((x) => {
      if (x.isInstancedMesh) x.dispose();
    });
    this.renderer.dispose();
  }
}
