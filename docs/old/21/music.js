// The title music. "The Crossing", a recording (its sources are in art/music), and the first tune, which plays only where the recording
// cannot be had: a small tune in D minor for four voices of the kind old machines had. Two pulse waves, a triangle and some noise,
// played note by note from the score below, so there is nothing to download.
// Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
'use strict';

const Music = {
  on: true, file: '../../music/crossing-1.mp3', heard: null, loading: false, missing: false, from: 0, began: 0, source: null, level: null, waves: {}, bar: 0, next: 0, playing: false,
  BEAT: 60 / 92,                                   // four beats to a bar

  // [chord, bass, melody]. A melody is notes and their lengths in eighths; "." is a rest.
  A: [['D3 A3 D4 F4', 'D2', 'D5 3 E5 1 F5 2 A5 2'], ['C3 A3 D4 F4', 'C2', 'G5 3 F5 1 E5 2 C5 2'], ['Bb2 F3 Bb3 D4', 'Bb1', 'D5 3 F5 1 Bb5 2 A5 2'], ['A2 E3 A3 C#4', 'A1', 'G5 2 F5 2 E5 2 C#5 2'],
      ['D3 A3 D4 F4', 'D2', 'D5 3 E5 1 F5 2 A5 2'], ['G2 D3 G3 Bb3', 'G1', 'Bb5 3 A5 1 G5 2 D5 2'], ['Eb3 Bb3 Eb4 G4', 'Eb2', 'Bb5 4 G5 2 Eb5 2'], ['A2 E3 A3 C#4', 'A1', 'E5 3 C#5 1 A4 4']],
  B: [['F3 C4 F4 A4', 'F2', 'F5 2 A5 2 C6 4'], ['C3 G3 C4 E4', 'C2', 'Bb5 2 A5 2 G5 4'], ['G2 D3 G3 Bb3', 'G1', 'Bb5 3 A5 1 G5 2 D5 2'], ['D3 A3 D4 F4', 'D2', 'F5 6 E5 2'],
      ['Bb2 F3 Bb3 D4', 'Bb1', 'D5 2 F5 2 Bb5 4'], ['A2 F3 C4 F4', 'A1', 'A5 3 G5 1 F5 2 C5 2'], ['G2 D3 G3 Bb3', 'G1', 'G5 3 A5 1 Bb5 2 G5 2'], ['A2 E3 A3 C#4', 'A1', 'A5 4 E5 2 C#5 2']],
  C: [['D3 A3 D4 F4', 'D2', 'D5 3 E5 1 F5 2 A5 2'], ['C3 A3 D4 F4', 'C2', 'G5 3 F5 1 E5 2 C5 2'], ['Bb2 F3 Bb3 D4', 'Bb1', 'D5 3 F5 1 Bb5 2 A5 2'], ['A2 E3 A3 C#4', 'A1', 'G5 2 F5 2 E5 2 C#5 2'],
      ['G2 D3 G3 Bb3', 'G1', 'D5 3 G5 1 Bb5 4'], ['Eb3 Bb3 Eb4 G4', 'Eb2', 'G5 4 Eb5 4'], ['A2 E3 A3 C#4', 'A1', 'E5 4 C#5 4'], ['D3 A3 D4 F4', 'D2', 'D5 8']],
  score() {
    if (this.all) return this.all;
    const quiet = b => ({ b, lead: 0, drum: 0 }), sung = b => ({ b, lead: 1, drum: 0 }), full = b => ({ b, lead: 1, drum: 1 });
    return this.all = [...this.A.slice(0, 4).map(quiet), ...this.A.map(sung), ...this.B.map(full), ...this.C.map(full), ...this.C.slice(4).map(quiet)];
  },

  hz(name) { const m = /^([A-G])([#b]?)(\d)$/.exec(name); return 440 * Math.pow(2, ({ C: -9, D: -7, E: -5, F: -4, G: -2, A: 0, B: 2 }[m[1]] + (m[2] === '#' ? 1 : m[2] ? -1 : 0)) / 12 + (+m[3] - 4)); },

  start() {
    try { this.on = localStorage.getItem('lethe-music') !== 'off'; } catch {}
    this.mark();
    setInterval(() => this.keep(), 120);
  },
  toggle() {
    this.on = !this.on;
    try { localStorage.setItem('lethe-music', this.on ? 'on' : 'off'); } catch {}
    if (this.on && !Sound.on) Sound.toggle();
    this.mark();
  },
  mark() { const b = $('tune'); if (b) { b.textContent = this.on && Sound.on ? '♪ Music on' : '♪ Music off'; b.classList.toggle('dim', !(this.on && Sound.on)); } },

  // A wave that is up for only part of its cycle: the sound of a small game machine.
  pulse(duty) {
    if (this.waves[duty]) return this.waves[duty];
    const n = 28, re = new Float32Array(n), im = new Float32Array(n);
    for (let k = 1; k < n; k++) { re[k] = Math.sin(2 * Math.PI * k * duty) / (k * Math.PI); im[k] = (1 - Math.cos(2 * Math.PI * k * duty)) / (k * Math.PI); }
    return this.waves[duty] = Sound.ctx.createPeriodicWave(re, im);
  },
  // Volume comes down in steps, as it did when there were only sixteen of them.
  note(f, at, length, loud, wave, { hold = 0.4, sway = 0, echo = 0 } = {}) {
    const c = Sound.ctx, o = c.createOscillator(), g = c.createGain(), steps = 8;
    if (wave === 'triangle') o.type = wave; else o.setPeriodicWave(this.pulse(wave));
    o.frequency.value = f;
    if (sway && length > 0.5) { const l = c.createOscillator(), d = c.createGain(); l.frequency.value = 5.6; d.gain.setValueAtTime(0, at); d.gain.linearRampToValueAtTime(f * 0.008, at + 0.5); l.connect(d); d.connect(o.frequency); l.start(at); l.stop(at + length); }
    g.gain.setValueAtTime(0, at); g.gain.linearRampToValueAtTime(loud, at + 0.004);
    for (let i = 1; i <= steps; i++) g.gain.setTargetAtTime(i === steps ? 0 : loud * (hold + (1 - hold) * (1 - i / steps)), at + length * i / steps * 0.94, 0.004);
    o.connect(g); g.connect(this.level);
    if (echo) { const w = c.createDelay(1), e = c.createGain(); w.delayTime.value = this.BEAT * 0.75; e.gain.value = echo; g.connect(w); w.connect(e); e.connect(this.level); }
    o.start(at); o.stop(at + length + 0.05);
  },
  tick(at, f, length, loud) {
    const c = Sound.ctx, s = c.createBufferSource(), b = c.createBiquadFilter(), g = c.createGain();
    s.buffer = Sound.hiss; s.loop = true; b.type = 'bandpass'; b.frequency.value = f; b.Q.value = 0.8;
    g.gain.setValueAtTime(loud, at); g.gain.exponentialRampToValueAtTime(0.0005, at + length);
    s.connect(b); b.connect(g); g.connect(this.level); s.start(at, Math.random() * 0.5); s.stop(at + length + 0.02);
  },

  measure({ b: [chord, bass, tune], lead, drum }, at) {
    const E = this.BEAT / 2, tones = chord.split(' ').map(n => this.hz(n)), climb = [0, 1, 2, 3, 2, 1, 2, 1];
    for (let i = 0; i < 16; i++) this.note(tones[climb[i % 8]] * (i === 11 ? 2 : 1), at + i * E / 2, E * 0.48, i % 4 ? 0.05 : 0.066, 0.125, { hold: 0.15, echo: 0.3 });
    const low = this.hz(bass);
    if (lead) for (const [i, n, k] of drum ? [[0, 3, 1], [3, 1, 1], [4, 2, 1.5], [6, 2, 1]] : [[0, 6, 1], [6, 2, 1.5]]) this.note(low * 2 * k, at + i * E, n * E * 0.92, 0.3, 'triangle', { hold: 0.8 });
    else this.note(low * 2, at, 8 * E, 0.24, 'triangle', { hold: 0.5 });
    if (lead) { const t = tune.split(' '); for (let i = 0, p = 0; i < t.length; i += 2) { const n = +t[i + 1]; if (t[i] !== '.') this.note(this.hz(t[i]), at + p * E, n * E * 0.95, 0.105, 0.25, { hold: 0.55, sway: 1, echo: 0.28 }); p += n; } }
    if (drum) for (let i = 0; i < 8; i++) this.tick(at + i * E, i === 4 ? 1700 : i ? 7000 : 170, i === 4 ? 0.13 : i ? 0.03 : 0.12, i === 4 ? 0.09 : i ? 0.028 : 0.3);
  },

  // Kept at 32 kHz, to be easy on the phone's memory, and let go of a while after a game has begun.
  async load() {
    this.loading = true;
    try {
      const got = await fetch(this.file); if (!got.ok) throw Error(got.status);
      const data = await got.arrayBuffer(), C = window.OfflineAudioContext || window.webkitOfflineAudioContext;
      this.heard = await new C(2, 1, 32000).decodeAudioData(data);
    } catch { this.missing = true; setTimeout(() => this.missing = false, 300000); }
    this.loading = false;
  },

  // Called a few times a second.
  keep() {
    const c = Sound.ctx, home = game.inGame && game.song > 0, title = this.on && (View.page && !game.inGame || home), want = title && Sound.alive();
    if (this.on && Sound.on && game.inGame && game.depth >= 29 && !this.heard && !this.loading && !this.missing) this.load();      // so that it is there when the gate opens
    if (home) { if (!this.kept) { this.kept = true; this.from = game.song > 100 ? this.stopped || 0 : 0; } }
    else if (game.inGame && game.depth >= 29) { if (this.kept) { this.kept = false; } }
    else if (game.inGame) { this.from = 0; if (this.heard && !this.free) this.free = setTimeout(() => { this.free = 0; if (game.inGame) this.heard = null; }, 15000); }
    if (title && Sound.on && !this.heard && !this.loading && !this.missing) this.load();
    if (!want) {
      if (this.playing) { this.playing = false; const old = this.level, was = this.source; this.source = null; const slow = game.inGame && game.depth >= 25 ? 3 : 1; if (was) this.stopped = Math.max(0, c.currentTime - this.began); if (was) setTimeout(() => { try { was.stop(); } catch {} }, 3000 * slow); old.gain.cancelScheduledValues(c.currentTime); old.gain.setTargetAtTime(0, c.currentTime, 0.45 * slow); setTimeout(() => old.disconnect(), 4000 * slow); this.level = null; }
      return;
    }
    if (this.heard) return this.cross(c);
    if (!this.missing || home) return;
    if (!this.playing) {
      this.playing = true; this.bar = 0; this.next = c.currentTime + 0.15;
      this.level = c.createGain(); this.level.gain.setValueAtTime(0, c.currentTime); this.level.gain.linearRampToValueAtTime(0.42, c.currentTime + 1.2); this.level.connect(Sound.out);
    }
    if (this.next < c.currentTime) this.next = c.currentTime + 0.05;
    const all = this.score();
    while (this.next < c.currentTime + 0.7) { this.measure(all[this.bar++ % all.length], this.next); this.next += this.BEAT * 4; }     // each bar a little before it is due
  },

  // From the gate it is a tune in somebody's kitchen; by the fire it is all there.
  clear() { return game.inGame && game.song && game.song <= 100 ? 380 * Math.pow(48, (game.song - 10) / 90) : 20000; },
  // Stopped in the middle of a note.
  cut() {
    if (!this.source) return;
    this.stopped = Math.max(0, Sound.ctx.currentTime - this.began); this.playing = false; this.kept = false;
    try { this.source.stop(); } catch {}
    this.level.disconnect(); this.source = this.level = null;
  },

  // The recording: from the top after a game, from where it was after a look at something else, and again after a silence.
  cross(c) {
    if (this.playing && this.veil) this.veil.frequency.setTargetAtTime(this.clear(), c.currentTime, 0.4);
    if (this.playing && this.source) { this.from = Math.max(0, c.currentTime - this.began); if (this.from < this.heard.duration + 5) return; this.from = 0; this.playing = false; }
    if (this.playing) return;                            // the first tune is on: let it be
    if (this.from >= this.heard.duration) this.from = 0;
    const s = this.source = c.createBufferSource(), g = this.level = c.createGain(), t = c.currentTime + 0.05;
    const v = this.veil = c.createBiquadFilter(); v.type = 'lowpass'; v.Q.value = 0.3; v.frequency.value = this.clear();
    s.buffer = this.heard; s.connect(v); v.connect(g); g.connect(c.destination);             // past the limiter, which would flatten the swell
    g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(0.9, t + (this.from ? 1.5 : 0.05));
    s.start(t, this.from); this.began = t - this.from; this.playing = true;
  }
};
