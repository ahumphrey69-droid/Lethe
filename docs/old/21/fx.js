// What happens on the map, shown as it happens: things in flight, blows, sparks and numbers.
// It draws on a clear sheet over the map and never touches the game.
// Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
'use strict';

const Fx = {
  sheet: $('fx'), list: [], frame: 0,

  add(length, draw, delay = 0) {
    this.list.push({ from: performance.now() + delay, length, draw });
    if (this.list.length > 60) this.list.shift();
    if (!this.frame) this.frame = requestAnimationFrame(t => this.step(t));
  },
  step() {
    this.frame = 0;
    const c = this.sheet, d = View.dpr, W = Math.round(View.W * d), H = Math.round(View.H * d), g = this.pen = this.pen || c.getContext('2d'), now = performance.now();
    if (c.width !== W || c.height !== H) { c.width = W; c.height = H; c.style.width = View.W + 'px'; c.style.height = View.H + 'px'; }
    g.setTransform(1, 0, 0, 1, 0, 0); g.clearRect(0, 0, W, H);
    this.list = this.list.filter(f => now < f.from + f.length);
    if (!this.list.length) return;
    this.frame = requestAnimationFrame(t => this.step(t));
    if (View.page || View.panel || Sheet.open) return;
    const m = View.mapArea, o = View.mapOrigin(), s = View.square();
    g.setTransform(d, 0, 0, d, 0, 0);
    g.save(); g.beginPath(); g.rect(m.x, m.y, m.w, m.h); g.clip();
    const at = (x, y) => [o.x + (x + 0.5) * s.w, o.y + (y + 0.5) * s.h];
    for (const f of this.list) if (now >= f.from) { g.save(); f.draw(g, (now - f.from) / f.length, at, s, m); g.restore(); }
    g.restore();
  },

  word(x, y, text, color, size = 0.62, length = 750, delay = 0) {
    const side = (Math.random() - 0.5) * 0.35;
    this.add(length, (g, k, at, s) => {
      const [px, py] = at(x + side, y), pop = k < 0.15 ? 0.6 + k / 0.15 * 0.55 : 1.15 - Math.min(0.15, (k - 0.15) * 1.2);
      g.globalAlpha = k > 0.6 ? (1 - k) / 0.4 : 1;
      g.font = `bold ${Math.max(15, s.w * size) * pop}px Georgia, serif`; g.textAlign = 'center';
      g.lineWidth = 4; g.strokeStyle = '#0a0610'; g.lineJoin = 'round'; g.fillStyle = color;
      const ty = py - s.h * (0.35 + 0.9 * (1 - (1 - k) * (1 - k)));
      g.strokeText(text, px, ty); g.fillText(text, px, ty);
    }, delay);
  },
  sparks(x, y, color, n, far = 1, length = 420) {
    if (calm.matches) return;
    const bits = Array.from({ length: n }, () => [Math.random() * 6.283, (0.4 + Math.random() * 0.8) * far, 1.5 + Math.random() * 2.2]);
    this.add(length, (g, k, at, s) => {
      const [px, py] = at(x, y), e = 1 - (1 - k) * (1 - k);
      g.fillStyle = color; g.globalAlpha = 1 - k * k;
      for (const [a, r, z] of bits) { g.beginPath(); g.arc(px + Math.cos(a) * r * s.w * e, py + Math.sin(a) * r * s.w * e + k * k * s.h * 0.35, z * (1 - k * 0.6), 0, 7); g.fill(); }
    });
  },
  ring(x, y, color, r0, r1, length = 420, width = 2.5) {
    this.add(length, (g, k, at, s) => {
      const [px, py] = at(x, y), r = (r0 + (r1 - r0) * (1 - (1 - k) * (1 - k)));
      g.globalAlpha = 1 - k; g.strokeStyle = color; g.lineWidth = width; g.beginPath(); g.ellipse(px, py, r * s.w, r * s.h, 0, 0, 7); g.stroke();
    });
  },
  // A jump of the lightning, crooked, and never twice the same.
  arc(from, to, n) {
    const bends = Array.from({ length: 7 }, (_, i) => i && i < 6 ? (Math.random() - 0.5) * 0.55 : 0);
    this.add(340, (g, k, at, s) => {
      const a = at(...from), b = at(...to), dx = b[0] - a[0], dy = b[1] - a[1], l = Math.hypot(dx, dy) || 1;
      g.globalAlpha = 1 - k * k; g.lineCap = g.lineJoin = 'round';
      for (const [color, w] of [['#5a7dff', 7], ['#eef3ff', 2.5]]) {
        g.strokeStyle = color; g.lineWidth = w * (1 - k * 0.6); g.beginPath();
        bends.forEach((v, i) => { const x = a[0] + dx * i / 6 - dy / l * v * s.w, y = a[1] + dy * i / 6 + dx / l * v * s.w; i ? g.lineTo(x, y) : g.moveTo(x, y); });
        g.stroke();
      }
    }, Math.min(10, n - 1) * 45);
  },
  slash(from, to, color) {
    const turn = Math.atan2(to[1] - from[1], to[0] - from[0]), flip = Math.random() < 0.5 ? 1 : -1;
    this.add(170, (g, k, at, s) => {
      const [px, py] = at(...to);
      g.translate(px, py); g.rotate(turn); g.scale(1, flip);
      g.globalAlpha = 1 - k; g.strokeStyle = color; g.lineCap = 'round'; g.lineWidth = s.w * 0.13 * (1 - k * 0.5);
      g.beginPath(); g.arc(-s.w * 0.45, 0, s.w * 0.72, -1.1 + k * 0.9, -0.5 + k * 1.7); g.stroke();
    });
  },

  // Things that point (darts, javelins, daggers) fly tip first; everything else tumbles.
  fly(from, to, length, glyph, rgb) {
    const color = [rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255].map(v => Math.min(255, Math.round(v * 0.8 + 50)));
    const turn = Math.atan2(to[1] - from[1], to[0] - from[0]), points = glyph === this.pointed;
    let picture = null, size = 0;
    this.add(length, (g, k, at, s) => {
      if (!picture || size !== s.h) { picture = Sprite.draw(glyph, color, s.h); size = s.h; }
      const a = at(...from), b = at(...to), far = Math.hypot(b[0] - a[0], b[1] - a[1]), lift = Math.sin(k * Math.PI) * Math.min(14, far * 0.06);
      const x = a[0] + (b[0] - a[0]) * k, y = a[1] + (b[1] - a[1]) * k - lift, w = s.h / 1.25;
      g.strokeStyle = `rgba(${color},.35)`; g.lineWidth = 2.5; g.lineCap = 'round';
      const t = Math.max(0, k - 0.22); g.beginPath(); g.moveTo(a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t - Math.sin(t * Math.PI) * Math.min(14, far * 0.06)); g.lineTo(x, y); g.stroke();
      g.translate(x, y); g.rotate(points ? turn + Math.PI / 4 : k * far / 28); g.drawImage(picture, -w / 2, -s.h / 2, w, s.h);
    });
  },

  event(what, x0, y0, x1, y1, amount, glyph, rgb) {
    const from = [x0, y0], to = [x1, y1];
    switch (what) {
      case 'throw': this.fly(from, to, amount, glyph, rgb); break;
      case 'land': if (amount) this.sparks(x1, y1, '#cfc7b8', 5, 0.5, 260); break;
      case 'shatter': this.sparks(x1, y1, '#cfe8ff', 14, 1.1); break;
      case 'hit': this.slash(from, to, '#fff3da'); this.word(x1, y1, String(amount), '#ffe9c0'); this.sparks(x1, y1, '#d8383a', 4 + Math.min(8, amount), 0.7); break;
      case 'kill': this.slash(from, to, '#fff3da'); this.word(x1, y1, String(amount), '#ffb14d', 0.74); this.sparks(x1, y1, '#c42c34', 18, 1.3, 560); this.ring(x1, y1, '#ffb14d', 0.2, 1.1, 300); break;
      case 'sneak': this.word(x1, y1 - 0.75, `×${amount}`, '#c9a2ff', 0.95, 1100); this.ring(x1, y1, '#c9a2ff', 0.1, 1.7, 480, 3.5); break;
      case 'miss': this.word(x1, y1, 'miss', '#a79db0', 0.42, 520); if (!amount) this.slash(from, to, '#a79db077'); break;
      case 'block': this.word(x1, y1, 'no effect', '#9fb2d8', 0.42, 700); break;
      case 'hurt': case 'die': {
        this.word(x1, y1, '−' + amount, '#ff7b66', 0.7, 850); this.sparks(x1, y1, '#d8383a', 6, 0.7);
        const force = clamp(amount / Math.max(6, game.maxHp * 0.4), 0.25, 1);
        this.add(380, (g, k, at, s, m) => {
          const r = Math.hypot(m.w, m.h) / 2, c = g.createRadialGradient(m.x + m.w / 2, m.y + m.h / 2, r * 0.45, m.x + m.w / 2, m.y + m.h / 2, r);
          c.addColorStop(0, 'rgba(180,20,24,0)'); c.addColorStop(1, `rgba(190,20,24,${0.62 * force * (1 - k)})`); g.fillStyle = c; g.fillRect(m.x, m.y, m.w, m.h);
        });
        break;
      }
      case 'gold': this.word(x1, y1, `+${amount} gold`, '#ffd76a', 0.46, 900); this.sparks(x1, y1, '#ffd76a', 8, 0.8); break;
      case 'pickup': this.ring(x1, y1, '#ffe2a0', 0.2, 0.8, 320); if (amount) this.sparks(x1, y1, '#ffe2a0', 16, 1.4, 700); break;
      case 'trap': this.ring(x1, y1, '#ff8a4d', 0.2, 1.8, 420, 3.5); break;
      case 'splash': if (amount) this.ring(x1, y1, '#8fc8ff', 0.2, 0.9, 420); break;
      case 'search': this.ring(x1, y1, '#ffe2a0', 0.3, amount * 3, 620, 2); break;
      case 'find': this.found = performance.now(); this.ring(x1, y1, '#ffe2a0', 0.1, 1.5, 700, 4); this.sparks(x1, y1, '#ffe2a0', 14, 1.2, 700); break;
      case 'hollow': this.ring(x1, y1, '#c9a2ff', 0.1, 0.9, 600, 3); break;
      case 'knock': this.sparks(x1, y1, '#8d8594', 4, 0.4, 260); break;
      case 'unlock': this.ring(x1, y1, '#ffe2a0', 0.2, 1.1, 420, 3); this.sparks(x1, y1, '#ffe2a0', 10, 0.9, 520); break;
      case 'smash': this.sparks(x1, y1, '#b98a52', 22, 1.5, 560); this.ring(x1, y1, '#ffb14d', 0.3, 3.2, 600, 4); break;
      case 'fireball': this.sparks(x1, y1, '#ff8a2e', 34, 2.6, 620); this.sparks(x1, y1, '#ffe08a', 16, 1.6, 420); this.ring(x1, y1, '#ffb14d', 0.2, 2.5, 420, 7); this.ring(x1, y1, '#ff5a2a', 0.1, 2.9, 620, 3); break;
      case 'arc': this.arc(from, to, amount); break;
      case 'burst': this.ring(x1, y1, '#c9d2ff', 0.2, 1, 380, 2.5); this.sparks(x1, y1, '#c9d2ff', 14, 0.9, 520); break;
      case 'pick': this.word(x1, y1, '·'.repeat(1 + (amount - 1) % 3), '#ffe2a0', 0.5, 340); break;
      case 'paid': this.word(x1, y1, `−${amount.toLocaleString()} gold`, '#ffd76a', 0.5, 1500); this.sparks(x1, y1, '#ffd76a', 12, 1); break;
      case 'snap': Snap.flash(); break;
      case 'toll': this.word(x1, y1, `−${amount} for good`, '#7fd6a0', 0.6, 1600); this.ring(x1, y1, '#7fd6a0', 1.6, 0.1, 900, 4); break;
      case 'door': this.ring(x1, y1, '#cdbb9a', 0.4, amount, amount > 2 ? 620 : 380, amount > 2 ? 2.6 : 1.5); break;       // as far as it was heard
      case 'heard': this.alarm(x1, y1, '?', '#cfe0ff'); break;
      case 'bell': for (const [r, t] of [[2.6, 420], [7, 900], [14, 1500]]) this.ring(x1, y1, '#ffd98a', 0.3, r, t, 4); break;
      case 'grow': this.ring(x1, y1, '#7fd08a', 0.2, 1.4, 700, 4); this.sparks(x1, y1, '#a9f0b2', 14, 1.1, 700); break;
      case 'grudge': this.ring(x1, y1, '#ff5a3c', 2.4, 0.4, 800, 5); break;
      case 'snuff': this.ring(x1, y1, '#ffe2a0', 1.5, 0.2, 420, 3); break;
      case 'hide': this.ring(x1, y1, '#8f7ad0', 1.4, 0.2, 480, 3); break;
    }
  },

  // Someone has just noticed you; or, with a question mark, only heard something.
  alarm(x, y, mark = '!', color = '#ffcf4d') {
    this.add(900, (g, k, at, s) => {
      const [px, py] = at(x, y), up = k < 0.2 ? k / 0.2 : 1, z = Math.max(20, s.h * 0.85);
      g.globalAlpha = k > 0.7 ? (1 - k) / 0.3 : 1; g.font = `bold ${z}px Georgia, serif`; g.textAlign = 'center'; g.lineWidth = 5; g.strokeStyle = '#0a0610'; g.fillStyle = color;
      g.strokeText(mark, px, py - s.h * 0.3 - up * s.h * 0.3); g.fillText(mark, px, py - s.h * 0.3 - up * s.h * 0.3);
    });
  }
};

// One flash of white over everything, and nothing can be tapped until a moment after it.
const Snap = {
  until: 0,
  flash() {
    Music.cut(); Controls.release(); Input.queue.length = 0;
    this.until = performance.now() + 1000;
    const w = document.createElement('div');
    w.style.cssText = 'position:fixed;inset:0;background:#fff;z-index:9999;touch-action:none';
    document.body.append(w);
    setTimeout(() => { w.style.transition = 'opacity .16s linear'; w.style.opacity = 0; }, 240);
    setTimeout(() => w.remove(), 460);
  }
};
for (const kind of ['pointerdown', 'pointerup', 'click', 'touchstart', 'touchend', 'keydown']) addEventListener(kind, e => { if (performance.now() < Snap.until) { e.preventDefault(); e.stopImmediatePropagation(); } }, { capture: true, passive: false });
