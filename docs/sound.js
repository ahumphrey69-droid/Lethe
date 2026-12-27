// Every sound is made here, from noise and simple tones, so there is nothing to download. Each varies a little.
// Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
'use strict';

const Sound = {
  on: true, ctx: null, out: null, last: {}, seen: null, stuck: false, left: 0,

  start() {
    try { this.on = localStorage.getItem('lethe-sound') !== 'off'; } catch {}
    // Browsers allow sound only after a touch or key.
    const wake = () => {
      if (!this.on) return;
      if (this.stuck) this.renew();
      this.open();
      if (this.ctx && this.ctx.state !== 'running') this.ctx.resume().catch(() => {});
    };
    for (const t of ['pointerup', 'touchend', 'keydown']) addEventListener(t, wake, { capture: true, passive: true });
    document.addEventListener('visibilitychange', () => {
      if (!this.ctx) return;
      if (document.hidden) { this.left = performance.now(); this.ctx.suspend().catch(() => {}); return; }
      if (performance.now() - this.left > 5000) this.stuck = true;         // after a while away it can come back mute without saying so: start afresh at the next touch
      this.ctx.resume().catch(() => {});
    });
    setInterval(() => this.watch(), 250);
  },
  // An iPhone can say that sound is running while its clock stands still (WebKit bugs 263627, 276016). Whatever is
  // asked for then would pile up and go off all at once later, so nothing is asked for, and the next touch starts afresh.
  watch() {
    const c = this.ctx, now = performance.now();
    if (!this.on || !c || document.hidden) { this.seen = null; return; }
    if (!this.seen || now - this.seen.now < 200) { this.seen = this.seen || { now, clock: c.currentTime, still: 0 }; return; }
    const still = c.currentTime - this.seen.clock < 0.01 ? this.seen.still + 1 : 0;
    this.seen = { now, clock: c.currentTime, still };
    if (still >= (c.state === 'running' ? 2 : 8)) this.stuck = true;
  },
  renew() {
    const old = this.ctx;
    this.ctx = this.out = this.echo = this.hiss = this.seen = null; this.stuck = false; this.last = {};
    Ambience.beds = null; Music.level = null; Music.source = null; Music.waves = {}; Music.playing = false;
    if (old) old.close().catch(() => {});             // and with it everything still waiting to be heard
  },
  alive() { return this.on && !!this.ctx && this.ctx.state === 'running' && !this.stuck && !(this.seen && this.seen.still) && !document.hidden; },
  open() {
    if (this.ctx) return;
    try {
      if (navigator.audioSession) navigator.audioSession.type = 'ambient';      // obey the phone's silent switch, and let music play on
      const c = this.ctx = new (window.AudioContext || window.webkitAudioContext)();
      this.out = c.createGain(); this.out.gain.value = 1.9;
      const soft = c.createDynamicsCompressor(); soft.threshold.value = -12; soft.ratio.value = 6; soft.attack.value = 0.002; soft.release.value = 0.12;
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
    g.gain.setValueAtTime(0.0001, at); g.gain.exponentialRampToValueAtTime(Math.max(0.0002, gain), at + attack); g.gain.exponentialRampToValueAtTime(Math.max(0.0001, gain * 0.012), at + attack + length); g.gain.linearRampToValueAtTime(0, at + attack + length + 0.03);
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
    if (!this.alive() || !this.make[name]) return;
    const now = this.ctx.currentTime;
    if (now - (this.last[name] || -1) < 0.045) return;           // five blades striking at once are one sound
    this.last[name] = now;
    this.make[name].call(this, amount);
  },

  make: {
    throw() { this.noise(700, 2600, 0.15, 0.8, { q: 2.5, attack: 0.03 }); },
    land(solid) { if (solid) { this.tone(2300, 1500, 0.06, 0.1, { type: 'triangle' }); this.noise(3000, 1500, 0.05, 0.14, { q: 3 }); } else this.noise(420, 160, 0.09, 0.5); },
    shatter() { for (let i = 0; i < 6; i++) this.tone(2200 + Math.random() * 3200, 1800, 0.08 + Math.random() * 0.12, 0.06, { type: 'triangle', at: Math.random() * 0.07 }); this.noise(5200, 2400, 0.22, 0.25, { q: 0.8 }); },
    hit(n) { const g = Math.min(0.5, 0.26 + n * 0.02); this.noise(1500, 260, 0.11, g * 1.7, { q: 0.9 }); this.tone(170, 70, 0.11, g); },
    kill() { this.noise(1100, 120, 0.24, 0.45, { q: 0.7 }); this.tone(130, 38, 0.32, 0.5); this.noise(300, 90, 0.35, 0.2, { at: 0.07 }); },
    miss() { this.noise(900, 380, 0.15, 0.6, { q: 1.6, attack: 0.03 }); },
    block() { this.tone(1150, 900, 0.16, 0.14, { type: 'triangle' }); this.tone(1730, 1500, 0.12, 0.08, { type: 'triangle' }); this.noise(3600, 2000, 0.05, 0.15); },
    hurt(n) { const g = Math.min(0.6, 0.32 + n * 0.03); this.noise(640, 130, 0.15, g, { q: 0.8 }); this.tone(105, 46, 0.2, g); },
    sneak() { this.noise(5200, 1100, 0.2, 0.3, { q: 4, wet: 1 }); this.tone(92, 46, 0.45, 0.4, { at: 0.02, wet: 1 }); },
    die() { this.tone(196, 49, 2.2, 0.16, { type: 'triangle', wet: 1.4 }); this.tone(147, 37, 2.8, 0.16, { at: 0.12, wet: 1.4 }); this.noise(500, 60, 1.6, 0.25, { wet: 1.2 }); },
    notice() { this.tone(330, 392, 0.09, 0.13, { type: 'triangle', wet: 1 }); this.tone(466, 440, 0.24, 0.13, { type: 'triangle', at: 0.09, wet: 1 }); },
    low() { for (const at of [0, 0.19]) this.tone(66, 42, 0.16, 0.34, { at }); },
    trap() { this.tone(1900, 1200, 0.04, 0.22, { type: 'square', wet: 1 }); this.noise(420, 150, 0.25, 0.35, { at: 0.08 }); },
    // Two kinds of door: a short soft creak, and a long ugly one. The third kind says nothing.
    door(reach) { this.make.hinge.call(this, reach > 2, 1); },
    creak(reach) { this.make.hinge.call(this, reach > 2, 0.55, 1.4); },
    hinge(loud, g, wet = 0.5) {
      const cry = (f0, f1, long, gain, at) => { this.tone(f0, f1, long, gain * g, { type: 'sawtooth', at, attack: long * 0.25, wet }); this.tone(f0 * 2.03, f1 * 2.07, long, gain * g * 0.45, { type: 'sawtooth', at, attack: long * 0.3, wet }); };
      if (!loud) { cry(118, 160, 0.17, 0.06, 0); this.noise(320, 140, 0.12, 0.4 * g, { at: 0.13, wet }); return; }
// One long groan in the same voice: it climbs, strains and gives, without a break.
      const c = this.ctx, t = c.currentTime, long = 1.35, v = 0.95 + Math.random() * 0.1, e = this.env(0.175 * g, t, 0.2, long, wet), wood = c.createBiquadFilter();
      wood.type = 'peaking'; wood.frequency.value = 950; wood.Q.value = 1.2; wood.gain.value = 9; wood.connect(e);
      for (const [k, part] of [[1, 1], [2.04, 0.45]]) {
        const o = c.createOscillator(), a = c.createGain(); o.type = 'sawtooth'; a.gain.value = part; o.connect(a); a.connect(wood);
        o.frequency.setValueAtTime(112 * k * v, t); o.frequency.exponentialRampToValueAtTime(205 * k * v, t + 0.5); o.frequency.exponentialRampToValueAtTime(168 * k * v, t + 0.2 + long);
        o.start(t); o.stop(t + long + 0.3);
      }
      this.noise(420, 700, 0.7, 0.16 * g, { q: 2, at: 0.02, attack: 0.2, wet });
    },
    snuff() { this.noise(900, 220, 0.28, 0.3, { q: 1.2, wet: 1.2 }); this.tone(520, 300, 0.4, 0.05, { type: 'triangle', wet: 1.4 }); },
    splash(deep) { this.noise(deep ? 700 : 1300, deep ? 260 : 700, deep ? 0.32 : 0.14, deep ? 0.55 : 0.28, { q: 0.8, attack: 0.02 }); },
    pickup(big) { this.tone(560, 580, 0.07, 0.1, { type: 'triangle' }); this.tone(840, 850, 0.14, 0.1, { type: 'triangle', at: 0.055 }); if (big) { this.tone(1120, 1130, 0.3, 0.11, { type: 'triangle', at: 0.12, wet: 1.2 }); this.tone(1400, 1410, 0.5, 0.08, { type: 'triangle', at: 0.2, wet: 1.2 }); } },
    gold() { for (let i = 0; i < 4; i++) this.tone(2100 + Math.random() * 1300, 2000, 0.09, 0.06, { type: 'triangle', at: i * 0.035 + Math.random() * 0.015 }); },
    stairs() { for (let i = 0; i < 4; i++) this.noise(260 - i * 30, 90, 0.09, 0.6, { at: i * 0.13, wet: 1.2 }); },
    drink() { for (let i = 0; i < 3; i++) this.tone(260 + i * 50, 420 + i * 60, 0.07, 0.14, { at: i * 0.12 }); },
    read() { this.noise(3200, 1700, 0.2, 0.2, { q: 0.8, attack: 0.05 }); this.tone(440, 660, 0.5, 0.05, { type: 'triangle', at: 0.12, attack: 0.1, wet: 1.4 }); },
    zap() { this.tone(980, 220, 0.24, 0.13, { type: 'sawtooth', wet: 1 }); this.noise(2600, 700, 0.22, 0.4, { q: 3 }); },
    equip() { this.noise(1900, 900, 0.09, 0.4, { q: 2 }); this.tone(620, 560, 0.1, 0.07, { type: 'triangle', at: 0.05 }); },
    search(n) { this.tone(392 * Math.pow(1.122, n), 392 * Math.pow(1.122, n), 0.35, 0.05, { type: 'triangle', attack: 0.06, wet: 1.5 }); },
    find() { [523, 659, 784].forEach((f, i) => this.tone(f, f, 0.4, 0.09, { type: 'triangle', at: i * 0.08, wet: 1.4 })); this.noise(300, 110, 0.4, 0.2, { at: 0.05 }); },
    knock() { this.noise(300, 170, 0.07, 0.9); this.tone(150, 110, 0.06, 0.3); },
    hollow() { this.tone(196, 176, 0.32, 0.4, { wet: 1.6 }); this.noise(420, 220, 0.09, 0.25, { wet: 1.6 }); },
    unlock() { this.noise(3400, 2100, 0.03, 0.4, { q: 3 }); this.tone(1300, 900, 0.05, 0.1, { type: 'triangle', at: 0.05 }); this.tone(130, 190, 0.3, 0.09, { type: 'sawtooth', at: 0.12, attack: 0.08, wet: 1 }); },
    smash() { this.noise(700, 160, 0.3, 0.8, { q: 0.7 }); this.tone(120, 48, 0.28, 0.5); for (let i = 0; i < 5; i++) this.noise(1500 + i * 400, 700, 0.05, 0.3, { at: 0.06 + i * 0.05, wet: 1.2 }); },
    fireball() { this.noise(900, 90, 0.7, 0.9, { q: 0.6, wet: 1.2 }); this.tone(95, 32, 0.6, 0.6, { wet: 0.8 }); this.noise(2600, 500, 0.35, 0.3, { q: 0.8, at: 0.03 }); },
    arc() { for (let i = 0; i < 6; i++) { this.noise(4200 - i * 200, 1500, 0.08, 0.32 - i * 0.03, { q: 3, at: i * 0.045 }); this.tone(1500 + i * 90, 300, 0.1, 0.07, { type: 'sawtooth', at: i * 0.045, wet: 1 }); } },
    burst() { this.noise(2400, 600, 0.22, 0.25, { q: 0.8, attack: 0.02, wet: 1.4 }); },
    pick(n) { this.noise(3600 + (n % 3) * 500, 2600, 0.025, 0.28, { q: 4 }); this.tone(1700 + (n % 4) * 140, 1600, 0.03, 0.05, { type: 'triangle', at: 0.05 }); },
    paid() { this.make.gold.call(this); this.tone(98, 96, 2.2, 0.2, { at: 0.35, wet: 1.5 }); },
    toll() { this.tone(98, 96, 2.4, 0.3, { wet: 1.5 }); this.tone(233, 230, 1.8, 0.1, { type: 'triangle', at: 0.02, wet: 1.5 }); },
    bell() { for (const [f, l, g] of [[131, 5, .34], [262, 3.8, .22], [311, 3, .16], [393, 2.6, .13], [524, 2.2, .12], [786, 1.2, .07], [1310, .5, .05]]) this.tone(f, f * .995, l, g, { wet: 1.6 }); this.noise(2400, 700, 0.06, 0.6, { q: 1 }); },
    legend() { [147, 220, 294, 370, 440].forEach((f, i) => this.tone(f, f, 2.6, 0.075, { type: 'triangle', at: i * 0.22, attack: 0.08, wet: 1.6 })); this.tone(73, 73, 3.4, 0.2, { attack: 0.3, wet: 1.2 }); },
    story() { [220, 262, 330].forEach((f, i) => this.tone(f, f, 1.6, 0.06, { type: 'triangle', at: i * 0.16, attack: 0.12, wet: 1.6 })); },
    grow() { [294, 370, 440, 587].forEach((f, i) => this.tone(f, f, 0.5, 0.08, { type: 'triangle', at: i * 0.09, wet: 1.2 })); },
    grudge() { this.tone(98, 92, 1.2, 0.2, { type: 'sawtooth', attack: 0.05, wet: 1.2 }); this.tone(139, 130, 1.2, 0.14, { type: 'sawtooth', attack: 0.05, at: 0.18, wet: 1.2 }); },
    hide() { this.noise(900, 240, 0.4, 0.4, { q: 0.8, attack: 0.1 }); },
    tap() { this.noise(1500, 900, 0.03, 0.3, { q: 2, wet: 0 }); }
  }
};

// The cave itself: water dripping, a creek somewhere, air moving, stone settling. Louder near water, stranger with depth.
const Ambience = {
  on: true, timer: 0, beds: null,

  start() {
    try { this.on = localStorage.getItem('lethe-cave') !== 'off'; } catch {}
    this.later(2500);
    setInterval(() => this.flow(), 700);
  },
  toggle() {
    this.on = !this.on;
    try { localStorage.setItem('lethe-cave', this.on ? 'on' : 'off'); } catch {}
    this.flow(); if (this.on) this.later(400);
  },
  ready() { return this.on && Sound.alive(); },
  later(ms) { clearTimeout(this.timer); this.timer = setTimeout(() => this.now(), ms); },
  stop() { for (const b of Object.values(this.beds || {})) b.gain.value = 0; },

  // Eleven seconds of noise. A short loop is heard as a shuffle.
  long() {
    const c = Sound.ctx; if (this.hush && this.hush.c === c) return this.hush.b;
    const r = c.sampleRate, n = r * 11, b = c.createBuffer(1, n, r), d = b.getChannelData(0);
    for (let i = 0; i < n; i++) d[i] = Math.random() * 2 - 1;
    this.hush = { c, b }; return b;
  },
  // One steady sound: noise through a filter whose pitch and strength wander, never in time. Returns its volume.
  bed(type, f, q, sway, pace, rate = 1, wet = 0.7) {
    const c = Sound.ctx, level = c.createGain(), noise = c.createBufferSource(), filter = c.createBiquadFilter(), breath = c.createGain();
    noise.buffer = this.long(); noise.loop = true; noise.playbackRate.value = rate;
    filter.type = type; filter.frequency.value = f; filter.Q.value = q; breath.gain.value = 0.7;
    noise.connect(filter); filter.connect(breath); breath.connect(level); level.gain.value = 0; level.connect(Sound.out);
    const w = c.createGain(); w.gain.value = wet; level.connect(w); w.connect(Sound.echo);
    noise.start(0, Math.random() * 10);
    level.drift = { pitch: filter.frequency, f, sway, breath: breath.gain, pace, next: 0 };
    return level;
  },
  build() {
    this.beds = {                                          // the fifth is how many seconds a change takes
      creek: this.bed('lowpass', 420, 0.7, 0.3, 1.4, 0.7), lap: this.bed('bandpass', 950, 3, 0.3, 1.2, 0.8),
      fire: this.bed('lowpass', 330, 0.5, 0.25, 0.35, 0.8, 0.3), lava: this.bed('lowpass', 95, 1.5, 0.3, 1.8, 0.35, 1),
      wind: this.bed('bandpass', 260, 5, 0.4, 2.6, 0.6, 1.5)
    };
  },
  // Moves every bed on to somewhere new, after an uneven wait. A steady swing sounds like machinery.
  wander(t) {
    for (const { drift: d } of Object.values(this.beds)) {
      if (t < d.next) continue;
      d.next = t + d.pace * (0.6 + Math.random() * 2);
      d.breath.setTargetAtTime(0.6 + Math.random() * 0.35, t, d.pace * (0.5 + Math.random() * 0.5));
      d.pitch.setTargetAtTime(d.f * (1 + (Math.random() * 2 - 1) * d.sway), t, d.pace * (0.5 + Math.random() * 0.5));
    }
  },
  // Everything with a voice, louder the closer you are.
  flow() {
    if (!Sound.ctx || Sound.stuck) return;
    if (!this.beds) { if (!this.ready()) return; this.build(); }
    const live = this.ready() && game.inGame && !View.page, t = Sound.ctx.currentTime;
    const near = (away, reach, power = 1.6) => live && away < reach ? Math.pow(1 - away / reach, power) : 0;
    const water = near(game.water, 17), fire = near(game.fire, 13), lava = near(game.lava, 17), wind = near(game.chasm, 15);
    this.wander(t);
    const set = (bed, v) => this.beds[bed].gain.setTargetAtTime(v, t, 0.8);
    set('creek', water * 0.17); set('lap', water * 0.12); set('fire', fire * 0.06); set('lava', lava * 0.3); set('wind', wind * 0.3);
    if (water > 0.08 && Math.random() < 0.6) this.bubble(water * 0.07);
    if (fire > 0.03) for (let i = 0; i < 1 + fire * 5; i++) Sound.noise(1800 + Math.random() * 3500, 900, 0.008 + Math.random() * 0.02, fire * (0.04 + Math.random() * 0.1), { at: Math.random() * 0.7, q: 1.5, attack: 0.001, wet: 0.4 });
    if (lava > 0.05 && Math.random() < 0.4) { const f = 70 + Math.random() * 60; Sound.tone(f, f * 1.7, 0.18, lava * 0.14, { at: Math.random() * 0.5, attack: 0.04, wet: 1 }); }
  },
  // Each gurgle is a bubble: a tone that rises quickly as it closes.
  bubble(loud) { for (let i = 0; i < 1 + Math.random() * 3; i++) { const f = 380 + Math.random() * 700; Sound.tone(f, f * (1.35 + Math.random() * 0.5), 0.05 + Math.random() * 0.05, loud * 0.55, { at: Math.random() * 0.6, attack: 0.008, wet: 1 }); } },
  // A drop into a pool: a tick, then the ring of the bubble under it, then the cave's answer.
  drip(at, loud, f = 700 + Math.random() * 900) {
    Sound.noise(f * 3, f * 2, 0.012, loud * 0.5, { at, q: 2, wet: 2 });
    Sound.tone(f, f * 1.9, 0.055, loud, { at: at + 0.012, attack: 0.002, wet: 3.5 });
    Sound.tone(f * 0.98, f * 1.7, 0.05, loud * 0.28, { at: at + 0.3 + Math.random() * 0.08, wet: 4 });
  },
  now() {
    this.later(3500 + Math.random() * 9000);
    if (!this.ready() || !game.inGame || View.page) return;
    const deep = clamp(game.depth / 26, 0, 1), calmNow = !game.hostiles, r = Math.random(), s = Sound;
    if (r < 0.58) {                                         // drip, drip… one spot, falling at its own pace
      const f = 1500 - deep * 500 - Math.random() * 700, gap = 0.55 + Math.random() * 0.9, n = 1 + Math.floor(Math.random() * 4), loud = 0.06 + Math.random() * 0.09;
      for (let i = 0; i < n; i++) this.drip(i * gap * (0.95 + Math.random() * 0.1), loud, f * (0.97 + Math.random() * 0.06));
    } else if (r < 0.76) s.noise(210 - deep * 90, 90, 2.6, 0.05, { attack: 1.4, q: 1.1, wet: 1.5 });      // air
    else if (!calmNow) return;
    else if (r < 0.88) s.tone(74 - deep * 24, 60 - deep * 22, 3.4, 0.055, { type: 'triangle', attack: 1.3, wet: 2 });     // the deep
    else if (r < 0.95) for (let i = 0; i < 2 + Math.random() * 3; i++) s.noise(900 + Math.random() * 900, 300, 0.04, 0.03, { at: i * (0.08 + Math.random() * 0.12), q: 2, wet: 3 });      // pebbles
    else for (let i = 0; i < 4; i++) s.noise(170, 80, 0.09, 0.045, { at: i * 0.46, wet: 3 });      // steps, somewhere
  }
};
