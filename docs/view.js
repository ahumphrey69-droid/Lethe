// What the player sees: the zoomed map, the sidebar, messages and pop-ups.
// The game draws one 100 x 34 grid of characters. This file takes that grid apart and lays the pieces out to suit the screen.
// Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
'use strict';

const COLS = 100, ROWS = 34;                       // the game's whole grid
const MAP = { x: 21, y: 3, w: 79, h: 29 };         // where the dungeon sits in it
const UI = { BUSY: 0, PLAY: 1, TARGET: 2, ACK: 3, TEXT: 4, DIALOG: 5 };
const POPUP = 1;
const $ = id => document.getElementById(id);
const clamp = (v, lo, hi) => Math.max(lo, Math.min(hi, v));

// The game's state, in the order of the enum in wasm-platform.c.
const game = { context: UI.DIALOG, inGame: 0, x: 0, y: 0, cursorX: -1, cursorY: -1, hp: 0, maxHp: 0, hostiles: 0, seen: 0, depth: 0, food: 0, maxFood: 1, turn: 0, blocked: 0, water: 99, fire: 99, lava: 99, chasm: 99, asking: 0, song: 0 };
const FIELDS = Object.keys(game);

const canvas = $('screen'), stage = $('stage');

const View = {
  gl: null, cells: null, layers: null,
  mapCells: new Uint8Array(MAP.w * MAP.h * 8),     // the dungeon as last seen, even where a pop-up covers it
  W: 0, H: 0, dpr: 1,
  wide: true, side: 0, drawer: false,
  tile: 26, wholeLevel: false,                     // width of a map square, in CSS pixels
  cam: { x: 0, y: 0 }, pan: null, last: { x: -1, y: -1, depth: -1 }, moving: false,
  panel: null,                                     // the pop-up being shown: { c, r, cols, rows, x, y, w, h }
  page: true,                                      // a page such as the title fills the whole screen

  /* ---- Drawing ---- */

  start() {
    const gl = this.gl = canvas.getContext('webgl2', { alpha: false, antialias: false });
    if (!gl) throw new Error('This browser does not support WebGL 2, which the game needs to draw.');
    const shader = (type, source) => {
      const s = gl.createShader(type);
      gl.shaderSource(s, source); gl.compileShader(s);
      if (!gl.getShaderParameter(s, gl.COMPILE_STATUS) && !gl.isContextLost()) throw new Error(gl.getShaderInfoLog(s));
      return s;
    };
    const p = gl.createProgram();
    gl.attachShader(p, shader(gl.VERTEX_SHADER, `#version 300 es
      void main() { gl_Position = vec4(vec2((gl_VertexID << 1) & 2, gl_VertexID & 2) * 2. - 1., 0., 1.); }`));
    gl.attachShader(p, shader(gl.FRAGMENT_SHADER, `#version 300 es
      precision highp float; precision highp int;
      uniform highp sampler2D cells, atlas;
      uniform float height;    // of the canvas
      uniform vec2 origin;     // where cell (0, 0) of the grid is on the canvas
      uniform vec2 size;       // of a cell on the canvas
      uniform ivec2 glyph;     // size of a glyph in the atlas
      uniform ivec4 range;     // first column and row to draw, and the ones to stop before
      out vec4 color;
      void main() {
        vec2 p = (vec2(gl_FragCoord.x, height - gl_FragCoord.y) - origin) / size;
        ivec2 cell = ivec2(floor(p));
        if (cell.x < range.x || cell.y < range.y || cell.x >= range.z || cell.y >= range.w) discard;
        ivec2 inside = min(ivec2(fract(p) * vec2(glyph)), glyph - 1);
        vec4 fore = texelFetch(cells, ivec2(cell.x * 2, cell.y), 0);
        vec4 back = texelFetch(cells, ivec2(cell.x * 2 + 1, cell.y), 0);
        int high = int(back.a * 255. + .5), g = int(fore.a * 255. + .5) + 256 * (high & 31);
        color = vec4(mix(back.rgb, fore.rgb, texelFetch(atlas, ivec2(g % 16, g / 16) * glyph + inside, 0).r), 1.);
        if ((high & 32) != 0) {  // bars
          vec2 b = fract(p); float across = abs(fract(b.x * 3. + .5) - .5) * 2., rail = min(abs(b.y - .06), abs(b.y - .94)) * size.y / size.x * 6.;
          float near = min(1. - across, rail) * size.x / 6., half_ = max(1., size.x * .021);
          color.rgb = mix(color.rgb, vec3(.03, .03, .05), smoothstep(half_ * 1.9, half_ * 1.2, near) * .8);
          vec3 lit = max(fore.rgb, back.rgb); color.rgb = mix(color.rgb, vec3(.60, .62, .68) * clamp(max(lit.r, max(lit.g, lit.b)) * 1.5 + .18, 0., 1.), smoothstep(half_ * 1.25, half_ * .75, near));
        }
        if (high > 63) {         // a friend: a small heart in the corner
          float z = max(.30 * size.x, 7.), px = 1. / z, much = (high & 128) != 0 ? 1. : .55;
          vec2 h = (vec2(size.x - z * .72, z * .62) - fract(p) * size) / z + vec2(0., .56); h.x = abs(h.x);
          float d = h.x + h.y > 1. ? length(h - vec2(.25, .75)) - .3536 : sqrt(min(dot(h - vec2(0., 1.), h - vec2(0., 1.)), dot(h - .5 * max(h.x + h.y, 0.), h - .5 * max(h.x + h.y, 0.)))) * sign(h.x - h.y);
          color.rgb = mix(color.rgb, vec3(.05, .02, .06), much * smoothstep(px, -px, d - .16));
          color.rgb = mix(color.rgb, vec3(1., .58, .78), much * smoothstep(px, -px, d));
        }
      }`));
    gl.linkProgram(p); gl.useProgram(p);
    this.u = {};
    for (const n of ['cells', 'atlas', 'height', 'origin', 'size', 'glyph', 'range']) this.u[n] = gl.getUniformLocation(p, n);
    gl.uniform1i(this.u.cells, 0); gl.uniform1i(this.u.atlas, 1);
    gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);
    gl.enable(gl.SCISSOR_TEST);
    this.grid = this.texture(); this.dungeon = this.texture();
    this.atlases = new Map();
    this.request();
  },

  texture() {
    const gl = this.gl, t = gl.createTexture();
    gl.bindTexture(gl.TEXTURE_2D, t);
    for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_2D, k, gl.NEAREST);
    for (const k of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T]) gl.texParameteri(gl.TEXTURE_2D, k, gl.CLAMP_TO_EDGE);
    return t;
  },

  // Glyphs are drawn afresh for each size in use, so they stay sharp. A few sizes are kept.
  atlas(w, h) {
    const key = w + 'x' + h, gl = this.gl;
    let a = this.atlases.get(key);
    if (a) { this.atlases.delete(key); this.atlases.set(key, a); return a; }
    const at = M._wasmBuildAtlas(w, h);
    a = { t: this.texture(), w, h };
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.R8, w * 16, h * 29, 0, gl.RED, gl.UNSIGNED_BYTE, M.HEAPU8.subarray(at, at + w * 16 * h * 29));
    this.atlases.set(key, a);
    if (this.atlases.size > 10) { const [k, old] = this.atlases.entries().next().value; gl.deleteTexture(old.t); this.atlases.delete(k); }
    return a;
  },

  upload(t, w, h, data) {
    const gl = this.gl;
    gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, t);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, w * 2, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, data);
  },

  // Draws part of a grid. Everything is in CSS pixels: ox, oy is where the grid's first cell would be.
  region(t, atlas, ox, oy, cw, ch, range, clip) {
    const gl = this.gl, d = this.dpr;
    gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, t);
    gl.activeTexture(gl.TEXTURE1); gl.bindTexture(gl.TEXTURE_2D, atlas.t);
    gl.uniform1f(this.u.height, canvas.height);
    gl.uniform2f(this.u.origin, Math.round(ox * d), Math.round(oy * d));
    gl.uniform2f(this.u.size, cw * d, ch * d);
    gl.uniform2i(this.u.glyph, atlas.w, atlas.h);
    gl.uniform4i(this.u.range, ...range);
    const [x, y, w, h] = clip.map(v => Math.round(v * d));
    gl.scissor(x, canvas.height - y - h, Math.max(0, w), Math.max(0, h));
    gl.drawArrays(gl.TRIANGLES, 0, 3);
  },

  fill(x, y, w, h, r, g, b) {
    const gl = this.gl, d = this.dpr;
    gl.scissor(Math.round(x * d), canvas.height - Math.round((y + h) * d), Math.round(w * d), Math.round(h * d));
    gl.clearColor(r, g, b, 1); gl.clear(gl.COLOR_BUFFER_BIT);
  },

  whole(v) { return Math.max(1, Math.round(v * this.dpr)) / this.dpr; },     // to whole device pixels

  // The game can update faster than the display; draw at most once per frame.
  request() {
    if (!this.frame) this.frame = requestAnimationFrame(t => { this.frame = 0; this.draw(t); });
  },

  draw(now) {
    const gl = this.gl;
    if (!this.cells || !this.W || gl.isContextLost()) return;
    const step = this.moving ? Math.min(60, now - this.lastFrame) : 16;
    this.lastFrame = now;
    this.upload(this.grid, COLS, ROWS, this.cells);
    this.fill(0, 0, this.W, this.H, 0, 0, 0);
    if (this.page) { this.drawPanel(); return; }

    this.follow(step);
    this.upload(this.dungeon, MAP.w, MAP.h, this.mapCells);
    const m = this.mapArea, s = this.square();
    const o = this.mapOrigin();
    // While pinching, the last sharp glyphs are stretched; new ones are made when the fingers lift.
    const a = this.pinching && this.sharp ? this.sharp : (this.sharp = this.atlas(Math.round(s.w * this.dpr), Math.round(s.h * this.dpr)));
    this.region(this.dungeon, a, o.x, o.y, s.w, s.h, [0, 0, MAP.w, MAP.h], [m.x, m.y, m.w, m.h]);

    this.drawPanel();
    if (this.moving) this.request();
  },

  drawPanel() {
    const p = this.panel;
    if (!p) return;
    const cw = p.w / p.cols, ch = p.h / p.rows;
    if (!this.page) {
      this.fill(p.x - 10, p.y - 10, p.w + 20, p.h + 20, 0.045, 0.03, 0.07);
    }
    const a = this.atlas(Math.round(cw * this.dpr), Math.round(ch * this.dpr));
    this.region(this.grid, a, p.x - p.c * cw, p.y - p.r * ch, cw, ch, [p.c, p.r, p.c + p.cols, p.r + p.rows], [p.x, p.y, p.w, p.h]);
  },

  /* ---- Camera ---- */

  square() {
    const m = this.mapArea;
    if (this.wholeLevel) {
      const w = Math.min(m.w / MAP.w, m.h / MAP.h / 1.2);
      return { w: this.whole(Math.max(2, w - 0.17)), h: this.whole(Math.min(m.h / MAP.h - 0.17, w * 1.8)) };
    }
    let w = this.tile;
    if (game.context === UI.TARGET && game.cursorX >= 0) {
      // A long shot: stand back until both ends fit between the messages and the arrows.
      w = Math.max(9, Math.min(w, m.w / (Math.abs(game.cursorX - game.x) + 3), (m.h - 130) / (Math.abs(game.cursorY - game.y) + 2) / 1.22));
    }
    return { w: this.whole(w), h: this.whole(w * 1.22) };
  },

  // The spot on the screen where the player's character is kept: the middle, a little away from the arrows.
  focus() {
    const m = this.mapArea;
    return { x: m.x + m.w * (this.wholeLevel ? 0.5 : 0.46), y: m.y + m.h * 0.5 };
  },

  mapOrigin() {
    const f = this.focus(), s = this.square(), c = this.wholeLevel ? { x: MAP.w / 2, y: MAP.h / 2 } : this.cam;
    return { x: f.x - c.x * s.w, y: f.y - c.y * s.h };
  },

  goal() {
    if (this.pan) return this.pan;
    const me = { x: game.x + 0.5, y: game.y + 0.5 };
    if (game.context === UI.TARGET && game.cursorX >= 0) {
      // Keep both ends of the shot in view and clear of the arrows.
      const s = this.square(), f = this.focus(), m = this.mapArea;
      const x = f.x + (game.cursorX - game.x) * s.w, y = f.y + (game.cursorY - game.y) * s.h;
      const out = x < m.x + s.w || y < m.y + 70 || x > m.x + m.w - s.w || y > m.y + m.h - s.h || (x > m.x + m.w - 215 && y > m.y + m.h - 270);
      if (out) return { x: (me.x + game.cursorX + 0.5) / 2 - 0.04 * m.w / s.w, y: (me.y + game.cursorY + 0.5) / 2 - 35 / s.h };
    }
    return me;
  },

  follow(ms) {
    const g = this.goal(), c = this.cam, dx = g.x - c.x, dy = g.y - c.y;
    if (this.jump || this.dragging || calm.matches || Math.hypot(dx, dy) < 0.02 || Math.hypot(dx, dy) > 30) {
      c.x = g.x; c.y = g.y; this.jump = this.moving = false;
      return;
    }
    const k = 1 - Math.exp(-ms / 70);
    c.x += dx * k; c.y += dy * k; this.moving = true;
  },

  setTile(w) { this.tile = clamp(w, 9, 64); this.wholeLevel = false; this.request(); },

  /* ---- Layout ---- */

  resize() {
    const dpr = this.dpr = window.devicePixelRatio || 1, W = stage.clientWidth, H = stage.clientHeight;
    if (!W || !H) return;
    this.W = W; this.H = H;
    canvas.width = Math.round(W * dpr); canvas.height = Math.round(H * dpr);
    canvas.style.width = W + 'px'; canvas.style.height = H + 'px';
    this.gl.viewport(0, 0, canvas.width, canvas.height);

    // Unfolded or on a computer there is room for a real sidebar. Folded, a strip across the top opens it.
    this.wide = W >= 600 && H >= 540;
    const strip = this.wide ? 0 : 36;
    this.side = this.wide ? Math.round(clamp(W * 0.36, 215, 340)) : Math.min(300, W * 0.7);
    this.mapArea = { x: this.wide ? this.side : 0, y: strip, w: W - (this.wide ? this.side : 0), h: H - strip };
    const css = document.body.style;
    css.setProperty('--map-left', this.mapArea.x + 'px');
    css.setProperty('--map-top', strip + 'px');
    css.setProperty('--side', this.side + 'px');
    document.body.classList.toggle('wide', this.wide);
    this.jump = true;
    this.arrange();
  },

  update(cells, layers, state) {
    this.cells = cells; this.layers = layers;
    FIELDS.forEach((f, i) => { if (i < state.length) game[f] = state[i]; });
    for (let y = 0; y < MAP.h; y++) for (let x = 0; x < MAP.w; x++) {
      const from = (y + MAP.y) * COLS + x + MAP.x;
      if (layers[from] !== POPUP) for (let k = 0, to = (y * MAP.w + x) * 8; k < 8; k++) this.mapCells[to + k] = cells[from * 8 + k];
    }
    const l = this.last;
    if (l.depth !== game.depth) { this.jump = true; this.pan = null; }
    if (l.x !== game.x || l.y !== game.y || (game.context === UI.TARGET && l.context !== UI.TARGET)) this.pan = this.dragging ? this.pan : null;
    if (l.depth > 0 && l.depth !== game.depth && game.inGame) Sound.play('stairs');
    this.last = { x: game.x, y: game.y, depth: game.depth, context: game.context };
    this.arrange();
  },

  // Finds the pop-up in the grid and decides where and how large to show it.
  arrange() {
    if (!this.cells || !this.W) return;
    let c0 = COLS, r0 = ROWS, c1 = -1, r1 = -1, n = 0;
    for (let y = 0; y < ROWS; y++) for (let x = 0; x < COLS; x++) if (this.layers[y * COLS + x] === POPUP) {
      n++; if (x < c0) c0 = x; if (x > c1) c1 = x; if (y < r0) r0 = y; if (y > r1) r1 = y;
    }
    const page = !game.inGame && n > COLS * ROWS * 0.5 || n > COLS * ROWS * 0.95 || !game.inGame && !this.hadGame;
    if (game.inGame) this.hadGame = true;
    if (page) { this.hadGame = false; [c0, r0, c1, r1] = [0, 0, COLS - 1, ROWS - 1]; }
    this.page = page;
    const asking = !page && game.context === UI.DIALOG && Side.data && Side.data.ask;       // shown as a window of our own instead
    // The game draws its own box under every question; while it is busy answering one, that box is not a new pop-up and stays unseen.
    const under = !page && (game.asking || game.context === UI.BUSY && !this.panel);
    if (!n && !page || asking || under) this.panel = null;
    else {
      const cols = c1 - c0 + 1, rows = r1 - r0 + 1, m = this.mapArea, pad = page ? 0 : 16;
      let area = page ? { x: 0, y: 0, w: this.W, h: this.H } : m;
      const fit = a => Math.min((a.w - pad * 2) / cols, (a.h - pad * 2) / rows / 1.45);
      if (!page && fit(area) < 10) area = { x: 0, y: m.y, w: this.W, h: m.h };       // too small beside the sidebar: go over it
      const cw = this.whole(Math.max(2, Math.min(fit(area), page ? 99 : 13.5) - 0.17));
      const ch = this.whole(Math.min(cw * (page ? 1.95 : 1.8), (area.h - pad * 2) / rows) - 0.17);
      const p = { c: c0, r: r0, cols, rows, w: cw * cols, h: ch * rows };
      p.x = Math.round(area.x + (area.w - p.w) / 2);
      p.y = Math.round(area.y + (area.h - p.h) / 2);
      if (!page) p.y = Math.max(area.y + 9, Math.min(p.y, this.H - 72 - p.h));                 // clear of the Back button
      this.panel = p;
    }
    const f = $('frame'), q = this.panel;
    f.hidden = !q || page;
    if (q) { f.style.left = q.x - 12 + 'px'; f.style.top = q.y - 12 + 'px'; f.style.width = q.w + 24 + 'px'; f.style.height = q.h + 24 + 'px'; }
    Sheet.update();
    Controls.update();                                   // first: it shows and hides what the others measure
    Side.update();
    Words.update();
    Shot.update();
    this.request();
  },

  /* ---- From a point on the screen to a cell of the game's grid ---- */

  // Returns { cell: [x, y], on: 'panel' | 'map' } or null.
  hit(x, y) {
    const p = this.panel;
    if (p && x >= p.x && y >= p.y && x < p.x + p.w && y < p.y + p.h) {
      return { on: 'panel', cell: [p.c + Math.floor((x - p.x) / p.w * p.cols), p.r + Math.floor((y - p.y) / p.h * p.rows)] };
    }
    if (this.page) return null;
    const o = this.mapOrigin(), s = this.square(), cx = Math.floor((x - o.x) / s.w), cy = Math.floor((y - o.y) / s.h);
    return { on: 'map', cell: cx >= 0 && cy >= 0 && cx < MAP.w && cy < MAP.h ? [cx + MAP.x, cy + MAP.y] : null };
  },

  // A cell that no pop-up covers, for "tapped somewhere else".
  elsewhere() {
    for (let y = ROWS - 2; y >= 0; y--) for (const x of [20, 0, COLS - 1]) if (this.layers[y * COLS + x] !== POPUP) return [x, y];
    return [0, 0];
  }
};

const calm = matchMedia('(prefers-reduced-motion: reduce)');
canvas.addEventListener('webglcontextlost', e => e.preventDefault());
canvas.addEventListener('webglcontextrestored', () => { View.sharp = null; View.start(); View.resize(); });

/* ---------- Pictures of single tiles, for the sidebar ---------- */

const Sprite = {
  cache: new Map(),
  // A canvas holding one glyph in one color, `h` CSS pixels tall.
  draw(glyph, color, h) {
    // The original pictures are 128 wide; beyond that, enlarge smoothly instead.
    const H = Math.min(150, Math.round(h * View.dpr)), W = Math.round(H / 1.25), key = [glyph, color, H].join();
    let c = this.cache.get(key);
    if (!c) {
      if (this.cache.size > 200) this.cache.clear();
      const size = W + 'x' + H;
      this.sheets = this.sheets || {};
      if (!this.sheets[size]) { const at = M._wasmBuildAtlas(W, H); this.sheets[size] = M.HEAPU8.slice(at, at + W * 16 * H * 29); }
      const sheet = this.sheets[size], px = new ImageData(W, H), x0 = glyph % 16 * W, y0 = Math.floor(glyph / 16) * H;
      for (let y = 0, k = 0; y < H; y++) for (let x = 0; x < W; x++, k += 4) {
        px.data[k] = color[0]; px.data[k + 1] = color[1]; px.data[k + 2] = color[2];
        px.data[k + 3] = sheet[(y0 + y) * W * 16 + x0 + x];
      }
      c = document.createElement('canvas'); c.width = W; c.height = H;
      c.getContext('2d').putImageData(px, 0, 0);
      this.cache.set(key, c);
    }
    const copy = document.createElement('canvas');
    copy.width = W; copy.height = H; copy.style.width = h / 1.25 + 'px'; copy.style.height = h + 'px';
    copy.getContext('2d').drawImage(c, 0, 0);
    copy.className = 'sprite';
    return copy;
  }
};
