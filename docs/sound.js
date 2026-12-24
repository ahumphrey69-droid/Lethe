// Every sound is made here, from noise and simple tones, so there is nothing to download. Each varies a little.
// Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
'use strict';

const Sound = {
  on: true, ctx: null, out: null, last: {},

  start() {
    try { this.on = localStorage.getItem('lethe-sound') !== 'off'; } catch {}
    // Browsers allow sound only after a touch or key.
    const wake = () => { if (!this.on) return; this.open(); if (this.ctx && this.ctx.state !== 'running') this.ctx.resume().catch(() => {}); };
    for (const t of ['pointerup', 'touchend', 'keydown']) addEventListener(t, wake, { capture: true, passive: true });
    document.addEventListener('visibilitychange', () => { if (this.ctx) document.hidden ? this.ctx.suspend().catch(() => {}) : wake(); });
  },
  open() {
    if (this.ctx) return;
    try {
      if (navigator.audioSession) navigator.audioSession.type = 'ambient';      // obey the phone's silent switch, and let music play on
      const c = this.ctx = new (window.AudioContext || window.webkitAudioContext)();
      this.out = c.createGain(); this.out.gain.value = 0.5;
      const soft = c.createDynamicsCompressor(); soft.threshold.value = -14; soft.ratio.value = 5;
      this.out.connect(soft); soft.connect(c.destination);
      const n = this.hiss = c.createBuffer(1, c.sampleRate, c.sampleRate), d = n.getChannelData(0);
      for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1;
      // A stone room: a short, dark echo.
      const len = Math.floor(c.sampleRate * 1.1), room = c.createBuffer(2, len, c.sampleRate);
      for (let k = 0; k < 2; k++) { const r = room.getChannelData(k); let low = 0; for (let i = 0; i < len; i++) { low += ((Math.random() * 2 - 1) - low) * 0.35; r[i] = low * Math.pow(1 - i / len, 3.2); } }
      this.echo = c.createConvolver(); this.echo.buffer = room;
      const wet = c.createGain(); wet.gain.value = 0.35; this.echo.connect(wet); wet.connect(this.out);
    } catch { this.ctx = null; }
  },
  toggle() {
    this.on = !this.on;
    try { localStorage.setItem('lethe-sound', this.on ? 'on' : 'off'); } catch {}
    if (this.on) { this.open(); if (this.ctx) this.ctx.resume().catch(() => {}); this.play('pickup'); } else if (this.ctx) { this.ctx.suspend().catch(() => {}); Ambience.stop(); }
  },

  env(gain, at, attack, length, wet = 0.5) {
    const g = this.ctx.createGain();
    g.gain.setValueAtTime(0.0001, at); g.gain.exponentialRampToValueAtTime(Math.max(0.0002, gain), at + attack); g.gain.exponentialRampToValueAtTime(0.0001, at + attack + length);
    g.connect(this.out);
    if (wet) { const w = this.ctx.createGain(); w.gain.value = wet; g.connect(w); w.connect(this.echo); }
    return g;
  },
  noise(f0, f1, length, gain, { q = 1, type = 'bandpass', at = 0, attack = 0.002, wet } = {}) {
    const c = this.ctx, t = c.currentTime + at, s = c.createBufferSource(), f = c.createBiquadFilter(), v = 0.9 + Math.random() * 0.2;
    s.buffer = this.hiss; s.loop = true; f.type = type; f.Q.value = q;
    f.frequency.setValueAtTime(f0 * v, t); f.frequency.exponentialRampToValueAtTime(Math.max(20, f1 * v), t + length);
    s.connect(f); f.connect(this.env(gain, t, attack, length, wet));
    s.start(t, Math.random() * 0.5); s.stop(t + attack + length + 0.05);
  },
  tone(f0, f1, length, gain, { type = 'sine', at = 0, attack = 0.003, wet } = {}) {
    const c = this.ctx, t = c.currentTime + at, o = c.createOscillator(), v = 0.96 + Math.random() * 0.08;
    o.type = type; o.frequency.setValueAtTime(f0 * v, t); o.frequency.exponentialRampToValueAtTime(Math.max(20, f1 * v), t + length);
    o.connect(this.env(gain, t, attack, length, wet));
    o.start(t); o.stop(t + attack + length + 0.05);
  },

  play(name, amount = 0) {
    if (!this.on || !this.ctx || this.ctx.state !== 'running' || !this.make[name]) return;
    const now = this.ctx.currentTime;
    if (now - (this.last[name] || -1) < 0.045) return;           // five blades striking at once are one sound
    this.last[name] = now;
    this.make[name].call(this, amount);
  },

  make: {
    throw() { this.noise(700, 2600, 0.13, 0.22, { q: 2.5, attack: 0.03 }); },
    land(solid) { if (solid) { this.tone(2300, 1500, 0.06, 0.1, { type: 'triangle' }); this.noise(3000, 1500, 0.05, 0.14, { q: 3 }); } else this.noise(420, 160, 0.09, 0.25); },
    shatter() { for (let i = 0; i < 6; i++) this.tone(2200 + Math.random() * 3200, 1800, 0.08 + Math.random() * 0.12, 0.06, { type: 'triangle', at: Math.random() * 0.07 }); this.noise(5200, 2400, 0.22, 0.25, { q: 0.8 }); },
    hit(n) { const g = Math.min(0.5, 0.26 + n * 0.02); this.noise(1500, 260, 0.1, g, { q: 0.9 }); this.tone(170, 70, 0.11, g); },
    kill() { this.noise(1100, 120, 0.24, 0.45, { q: 0.7 }); this.tone(130, 38, 0.32, 0.5); this.noise(300, 90, 0.35, 0.2, { at: 0.07 }); },
    miss() { this.noise(900, 380, 0.13, 0.13, { q: 1.6, attack: 0.03 }); },
    block() { this.tone(1150, 900, 0.16, 0.14, { type: 'triangle' }); this.tone(1730, 1500, 0.12, 0.08, { type: 'triangle' }); this.noise(3600, 2000, 0.05, 0.15); },
    hurt(n) { const g = Math.min(0.6, 0.32 + n * 0.03); this.noise(640, 130, 0.15, g, { q: 0.8 }); this.tone(105, 46, 0.2, g); },
    sneak() { this.noise(5200, 1100, 0.2, 0.3, { q: 4, wet: 1 }); this.tone(92, 46, 0.45, 0.4, { at: 0.02, wet: 1 }); },
    die() { this.tone(196, 49, 2.2, 0.35, { type: 'triangle', wet: 1.4 }); this.tone(147, 37, 2.8, 0.35, { at: 0.12, wet: 1.4 }); this.noise(500, 60, 1.6, 0.25, { wet: 1.2 }); },
    notice() { this.tone(330, 392, 0.09, 0.13, { type: 'triangle', wet: 1 }); this.tone(466, 440, 0.24, 0.13, { type: 'triangle', at: 0.09, wet: 1 }); },
    low() { for (const at of [0, 0.19]) this.tone(62, 40, 0.15, 0.55, { at }); },
    trap() { this.tone(1900, 1200, 0.04, 0.22, { type: 'square', wet: 1 }); this.noise(420, 150, 0.25, 0.35, { at: 0.08 }); },
    door() { this.tone(118, 164, 0.17, 0.07, { type: 'sawtooth', attack: 0.04 }); this.noise(320, 140, 0.12, 0.22, { at: 0.13 }); },
    splash(deep) { this.noise(deep ? 700 : 1300, deep ? 260 : 700, deep ? 0.32 : 0.14, deep ? 0.26 : 0.1, { q: 0.8, attack: 0.02 }); },
    pickup(big) { this.tone(560, 580, 0.07, 0.1, { type: 'triangle' }); this.tone(840, 850, 0.14, 0.1, { type: 'triangle', at: 0.055 }); if (big) { this.tone(1120, 1130, 0.3, 0.11, { type: 'triangle', at: 0.12, wet: 1.2 }); this.tone(1400, 1410, 0.5, 0.08, { type: 'triangle', at: 0.2, wet: 1.2 }); } },
    gold() { for (let i = 0; i < 4; i++) this.tone(2100 + Math.random() * 1300, 2000, 0.09, 0.06, { type: 'triangle', at: i * 0.035 + Math.random() * 0.015 }); },
    stairs() { for (let i = 0; i < 4; i++) this.noise(260 - i * 30, 90, 0.09, 0.26, { at: i * 0.13, wet: 1.2 }); },
    drink() { for (let i = 0; i < 3; i++) this.tone(260 + i * 50, 420 + i * 60, 0.07, 0.14, { at: i * 0.12 }); },
    read() { this.noise(3200, 1700, 0.2, 0.09, { q: 0.8, attack: 0.05 }); this.tone(440, 660, 0.5, 0.05, { type: 'triangle', at: 0.12, attack: 0.1, wet: 1.4 }); },
    zap() { this.tone(980, 220, 0.24, 0.1, { type: 'sawtooth', wet: 1 }); this.noise(2600, 700, 0.22, 0.16, { q: 3 }); },
    equip() { this.noise(1900, 900, 0.08, 0.16, { q: 2 }); this.tone(620, 560, 0.1, 0.07, { type: 'triangle', at: 0.05 }); },
    search(n) { this.tone(392 * Math.pow(1.122, n), 392 * Math.pow(1.122, n), 0.35, 0.05, { type: 'triangle', attack: 0.06, wet: 1.5 }); },
    find() { [523, 659, 784].forEach((f, i) => this.tone(f, f, 0.4, 0.09, { type: 'triangle', at: i * 0.08, wet: 1.4 })); this.noise(300, 110, 0.4, 0.2, { at: 0.05 }); },
    knock() { this.noise(300, 170, 0.06, 0.35); this.tone(150, 110, 0.06, 0.3); },
    hollow() { this.tone(196, 176, 0.32, 0.4, { wet: 1.6 }); this.noise(420, 220, 0.09, 0.25, { wet: 1.6 }); },
    hide() { this.noise(900, 240, 0.4, 0.13, { q: 0.8, attack: 0.1 }); },
    tap() { this.noise(1500, 900, 0.025, 0.07, { q: 2, wet: 0 }); }
  }
};

// Now and then, when nothing else is going on: water, stone, something far off. Deeper is lower and stranger.
const Ambience = {
  timer: 0,
  later() { clearTimeout(this.timer); this.timer = setTimeout(() => this.now(), 9000 + Math.random() * 22000); },
  stop() { clearTimeout(this.timer); this.timer = 0; },
  now() {
    this.later();
    const s = Sound;
    if (!s.on || !s.ctx || s.ctx.state !== 'running' || document.hidden || !game.inGame || game.context !== UI.PLAY || game.hostiles) return;
    const deep = clamp(game.depth / 26, 0, 1), r = Math.random();
    if (r < 0.45) for (let i = 0; i < 1 + Math.random() * 2; i++) s.tone(1300 - deep * 500 + Math.random() * 300, 700, 0.06, 0.035, { at: i * (0.3 + Math.random() * 0.4), wet: 3 });
    else if (r < 0.7) s.noise(150, 70, 1.4, 0.07, { attack: 0.5, wet: 2, q: 0.8 });
    else if (r < 0.88) s.tone(70 - deep * 22, 58 - deep * 20, 3.2, 0.07, { type: 'triangle', attack: 1.2, wet: 2 });
    else for (let i = 0; i < 3; i++) s.noise(190, 90, 0.08, 0.05, { at: i * 0.42, wet: 3 });
  }
};
