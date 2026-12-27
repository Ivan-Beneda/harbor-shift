const paths = {
  weight: 'M8 6a4 4 0 1 1 8 0M5 8h14l3 13H2L5 8zM8 14h8m-4-3v6',
  ledger: 'M4 2h16v20H4zM2 7h4M2 12h4M2 17h4M10 7h6M10 12h6M10 17h6',
  moon: 'M20.9 13A9 9 0 0 1 11 3a9 9 0 1 0 9.9 10ZM17 2v6m-3-3h6',
  sun: 'M7 12a5 5 0 1 0 10 0 5 5 0 0 0-10 0ZM12 1v3m0 16v3M1 12h3m16 0h3M4 4l2 2m12 12 2 2M4 20l2-2M18 6l2-2',
  left: 'M14 5l-7 7 7 7',
  right: 'M10 5l7 7-7 7',
  down: 'm6 9 6 6 6-6',
  orbitL: 'M4 10Q11 -1 19 9Q22 14 18 18Q12 23 6 18M4 4v6h6',
  orbitR: 'M20 10Q13 -1 5 9Q2 14 6 18Q12 23 18 18M20 4v6h-6',
  focus: 'M9 3H4v5m11-5h5v5M4 16v5h5m6 0h5v-5M9 12a3 3 0 1 1 6 0 3 3 0 1 1-6 0',
  layer: 'm12 3 10 5-10 5L2 8zM3 12l9 5 9-5M3 16l9 5 9-5',
  back: 'M8 5 3 10l5 5M3 10h12a6 6 0 0 1 0 12h-2',
  restart: 'M3 11a9 9 0 1 1 2.2 7.3M3 4v7h7',
  play: 'M6 4v16l14-8z',
  stop: 'M5 5h14v14H5z',
  hint: 'M9 17c0-4-4-4-4-9a7 7 0 0 1 14 0c0 5-4 5-4 9ZM10 21h4',
  menu: 'M3 5h18M3 12h18M3 19h18',
  close: 'M5 5l14 14m0-14L5 19',
  mute: 'M3 9h4l5-4v14l-5-4H3zM16 9l5 6m0-6-5 6',
  sound: 'M3 9h4l5-4v14l-5-4H3zM16 9a5 5 0 0 1 0 6m3-9a9 9 0 0 1 0 12',
  check: 'M4 13l5 5L20 6',
  link: 'M8 10l-3 3a4 4 0 0 0 6 6l3-3M10 8l3-3a4 4 0 0 1 6 6l-3 3M8 16l8-8',
  swap: 'M4 6h2q3 0 6 6t6 6h3M17 14l4 4-4 4M4 18h2q2 0 4-3M14 9q2-3 4-3h3M17 2l4 4-4 4',
};
export function icon(name) {
  return (
    '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="' +
    paths[name] +
    '"/></svg>'
  );
}
export function audio() {
  let context,
    enabled = false;
  return {
    get on() {
      return enabled;
    },
    async toggle() {
      if (enabled) {
        enabled = false;
        return false;
      }
      try {
        context ??= new AudioContext();
        if (context.state !== 'running') await context.resume();
        enabled = true;
        this.play([293.66, 440]);
        return true;
      } catch {
        return false;
      }
    },
    crane(durationMs) {
      if (!enabled) return;
      // The brake, gear and impact each follow the current lift duration.
      // No audio files, microphone access or music playback are involved.
      const duration = Math.max(.19, durationMs / 1000);
      const rate = context.sampleRate;
      const buffer = context.createBuffer(1, Math.ceil(rate * (duration + .13)), rate);
      const samples = buffer.getChannelData(0);
      let air = 0;
      for (let i=0; i<samples.length; ++i) {
        const sec = i / rate, f = sec / duration;
        const hiss = 2 * Math.random() - 1;
        air += .2 * (hiss - air);
        const drive = f > 1 || durationMs === 0 ? 0 : .055 * Math.sin(Math.PI * f) *
          (Math.sin(570 * sec - 6 * Math.sin(6.28 * f)) + air +
           .4 * Math.sin(1810 * sec - 2 * Math.sin(12.56 * f)));
        const impact = (at, freq) => {
          const time = sec - duration * at;
          if (time < 0) return 0;
          return .115 * (hiss + Math.sin(freq * time)) * Math.exp(-34 * time) +
            .097 * Math.sin(530 * time) * Math.exp(-20 * time);
        };
        samples[i] = drive + impact(.24, 1670) + impact(.85, 920);
      }
      const effect = context.createBufferSource();
      effect.buffer = buffer;
      effect.connect(context.destination);
      effect.start();
    },
    play(notes) {
      if (!enabled) return;
      notes.forEach((f, i) => {
        const osc = context.createOscillator(),
          gain = context.createGain(),
          t = context.currentTime + i * 0.088;
        osc.type = 'sine';
        osc.frequency.setValueAtTime(f, t);
        osc.frequency.exponentialRampToValueAtTime(f * 0.976, t + 0.19);
        gain.gain.setValueAtTime(0.0001, t);
        gain.gain.exponentialRampToValueAtTime(0.079, t + 0.008);
        gain.gain.exponentialRampToValueAtTime(0.0001, t + 0.257);
        osc.connect(gain);
        gain.connect(context.destination);
        osc.start(t);
        osc.stop(t + 0.266);
      });
    },
  };
}
