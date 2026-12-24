// The page's half of the browser version of Brogue CE. The C half is src/platform/wasm-platform.c.
// Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
'use strict';

const COLS = 100, ROWS = 34;
const $ = id => document.getElementById(id);

// Values from Rogue.h
const EV = { KEY: 0, UP: 1, DOWN: 2, RIGHT_DOWN: 3, RIGHT_UP: 4, MOVE: 5 };
const KEYS = {
  ArrowUp: 63232, ArrowDown: 63233, ArrowLeft: 63234, ArrowRight: 63235,
  Escape: 27, Enter: 10, Backspace: 127, Delete: 127, Tab: 9
};

let M;                    // the Emscripten module
const canvas = $('screen'), stage = $('stage');

/* ---------- Files: kept in the browser's IndexedDB, mirrored from the game's folder ---------- */

const DIR = '/brogue';
const Store = {
  db: null,
  open() {
    return new Promise(done => {
      let request;
      try { request = indexedDB.open('lethe', 1); } catch { return done(false); }
      request.onupgradeneeded = () => { request.result.createObjectStore('files'); request.result.createObjectStore('meta'); };
      request.onsuccess = () => { this.db = request.result; done(true); };
      request.onerror = request.onblocked = () => done(false);
    });
  },
  all(name) {
    return new Promise(done => {
      if (!this.db) return done([]);
      const out = [], cursor = this.db.transaction(name).objectStore(name).openCursor();
      cursor.onsuccess = () => { const c = cursor.result; if (!c) return done(out); out.push([c.key, c.value]); c.continue(); };
      cursor.onerror = () => done(out);
    });
  },
  // One transaction, so a closed tab leaves either the old state or the new one, never half.
  write(puts, deletes, meta) {
    if (!this.db) return;
    const tx = this.db.transaction(['files', 'meta'], 'readwrite');
    for (const [name, value] of puts) tx.objectStore('files').put(value, name);
    for (const name of deletes) tx.objectStore('files').delete(name);
    for (const key in meta) tx.objectStore('meta').put(meta[key], key);
    tx.onabort = tx.onerror = () => saveWarning();
  }
};

function saveWarning() {
  $('note').textContent = 'This browser is not letting the game save. Your run will be lost if you close the tab.';
  $('note').hidden = false;
}

let known = new Map();    // file name -> "size:time" as last stored
let running = null;       // name of the run in progress

/* ---------- Input ---------- */

let queue = [], wake = null;
const mods = { shift: false, ctrl: false };

function push(type, a, b, shift = mods.shift, ctrl = mods.ctrl) {
  const last = queue[queue.length - 1];
  if (type === EV.MOVE && last && last[0] === EV.MOVE) queue.pop();
  queue.push([type, a, b, ctrl ? 1 : 0, shift ? 1 : 0]);
  if (wake && (type !== EV.MOVE || wake.onMotion)) wake.now();
}

const zero = new MessageChannel();
let zeroDone = null;
zero.port1.onmessage = () => { const f = zeroDone; zeroDone = null; if (f) f(); };

/* ---------- What the C side calls ---------- */

const Host = window.Host = {
  present(pointer) { Screen.cells = M.HEAPU8.slice(pointer, pointer + COLS * ROWS * 8); Screen.request(); },

  poll(out) {
    // As on the desktop, a mouse move followed by a click or key is dropped.
    let e = queue.shift();
    if (!e) return 0;
    if (e[0] === EV.MOVE && queue.length) e = queue.shift();
    M.HEAP32.set(e, out >> 2);
    return 1;
  },

  modifier(which) { return (which ? mods.ctrl : mods.shift) ? 1 : 0; },

  wait(ms, onMotion) {
    if (queue.some(e => e[0] !== EV.MOVE || onMotion)) ms = 0;
    return new Promise(done => {
      if (ms <= 0) { zeroDone = done; zero.port2.postMessage(0); return; }
      const finish = () => { clearTimeout(timer); wake = null; done(); };
      const timer = setTimeout(finish, ms);
      wake = { now: finish, onMotion };
    });
  },

  // A complete save of the run in progress, made once per turn.
  saveRun(path, pointer, length) {
    const name = path.replace(/^.*\//, '');
    running = name;
    Store.write([[name, { data: M.HEAPU8.slice(pointer, pointer + length), time: Date.now() }]], [], { running: name, resuming: false });
  },

  // Everything else the game writes: finished saves, recordings, high scores, settings.
  syncFiles() {
    const now = new Map(), puts = [];
    for (const name of M.FS.readdir(DIR)) {
      if (name === '.' || name === '..') continue;
      const s = M.FS.stat(DIR + '/' + name), stamp = s.size + ':' + +s.mtime;
      now.set(name, stamp);
      if (known.get(name) !== stamp && name !== running) puts.push([name, { data: M.FS.readFile(DIR + '/' + name), time: +s.mtime }]);
    }
    const gone = [...known.keys()].filter(name => !now.has(name));
    const ended = running && !now.has(running);
    if (ended) { if (!gone.includes(running)) gone.push(running); running = null; }
    if (puts.length || gone.length) Store.write(puts, gone, ended ? { running: null } : {});
    known = now;
  }
};

/* ---------- Screen: one full-canvas quad; the shader looks up each cell's glyph and colors ---------- */

const Screen = {
  gl: null, cells: null, cw: 0, ch: 0,

  start() {
    const gl = this.gl = canvas.getContext('webgl2', { alpha: false, antialias: false, preserveDrawingBuffer: true });
    if (!gl) throw new Error('This browser does not support WebGL 2, which the game needs to draw.');
    const shader = (type, source) => {
      const s = gl.createShader(type);
      gl.shaderSource(s, source); gl.compileShader(s);
      if (!gl.getShaderParameter(s, gl.COMPILE_STATUS) && !gl.isContextLost()) throw new Error(gl.getShaderInfoLog(s));
      return s;
    };
    const program = gl.createProgram();
    gl.attachShader(program, shader(gl.VERTEX_SHADER, `#version 300 es
      void main() { gl_Position = vec4(vec2((gl_VertexID << 1) & 2, gl_VertexID & 2) * 2. - 1., 0., 1.); }`));
    gl.attachShader(program, shader(gl.FRAGMENT_SHADER, `#version 300 es
      precision highp float; precision highp int;
      uniform highp sampler2D cells, atlas;
      uniform ivec2 size;      // of one cell, in pixels
      out vec4 color;
      void main() {
        ivec2 p = ivec2(gl_FragCoord.xy);
        p.y = size.y * ${ROWS} - 1 - p.y;
        ivec2 cell = p / size, inside = p - cell * size;
        vec4 fore = texelFetch(cells, ivec2(cell.x * 2, cell.y), 0);
        vec4 back = texelFetch(cells, ivec2(cell.x * 2 + 1, cell.y), 0);
        int glyph = int(fore.a * 255. + .5) + 256 * int(back.a * 255. + .5);
        float cover = texelFetch(atlas, ivec2(glyph % 16, glyph / 16) * size + inside, 0).r;
        color = vec4(mix(back.rgb, fore.rgb, cover), 1.);
      }`));
    gl.linkProgram(program); gl.useProgram(program);
    gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);
    for (const unit of [0, 1]) {
      gl.activeTexture(gl.TEXTURE0 + unit);
      gl.bindTexture(gl.TEXTURE_2D, gl.createTexture());
      for (const k of [gl.TEXTURE_MIN_FILTER, gl.TEXTURE_MAG_FILTER]) gl.texParameteri(gl.TEXTURE_2D, k, gl.NEAREST);
      for (const k of [gl.TEXTURE_WRAP_S, gl.TEXTURE_WRAP_T]) gl.texParameteri(gl.TEXTURE_2D, k, gl.CLAMP_TO_EDGE);
    }
    gl.uniform1i(gl.getUniformLocation(program, 'cells'), 0);
    gl.uniform1i(gl.getUniformLocation(program, 'atlas'), 1);
    this.size = gl.getUniformLocation(program, 'size');
    this.cw = this.ch = 0;
  },

  // Cells are whole device pixels, so glyphs stay sharp.
  fit() {
    const dpr = window.devicePixelRatio || 1, W = stage.clientWidth * dpr, H = stage.clientHeight * dpr;
    if (!W || !H) return;
    let cw = Math.floor(W / COLS), ch = Math.floor(H / ROWS);
    cw = Math.max(5, Math.min(cw, Math.floor(ch / 1.5)));       // letters between 1.5 and 1.95 times as tall as wide
    ch = Math.max(7, Math.min(ch, Math.floor(cw * 1.95)));
    const least = Math.round(8 * dpr);                          // small touch screens scroll instead of shrinking further
    if (cw < least && matchMedia('(pointer: coarse)').matches) { cw = least; ch = Math.max(Math.min(ch, Math.floor(cw * 1.95)), Math.round(cw * 1.6)); }
    if (cw === this.cw && ch === this.ch) return;
    this.cw = cw; this.ch = ch;
    canvas.width = cw * COLS; canvas.height = ch * ROWS;
    canvas.style.width = canvas.width / dpr + 'px'; canvas.style.height = canvas.height / dpr + 'px';
    const gl = this.gl, at = M._wasmBuildAtlas(cw, ch);
    gl.viewport(0, 0, canvas.width, canvas.height);
    gl.activeTexture(gl.TEXTURE1);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.R8, cw * 16, ch * 24, 0, gl.RED, gl.UNSIGNED_BYTE, M.HEAPU8.subarray(at, at + cw * 16 * ch * 24));
    gl.uniform2i(this.size, cw, ch);
    this.draw();
  },

  // The game can update faster than the display; draw at most once per frame.
  request() {
    if (!this.frame) this.frame = requestAnimationFrame(() => { this.frame = 0; this.draw(); });
  },

  draw() {
    const gl = this.gl;
    if (!this.cells || !this.cw || gl.isContextLost()) return;
    gl.activeTexture(gl.TEXTURE0);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, COLS * 2, ROWS, 0, gl.RGBA, gl.UNSIGNED_BYTE, this.cells);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
  }
};

canvas.addEventListener('webglcontextlost', e => e.preventDefault());
canvas.addEventListener('webglcontextrestored', () => { Screen.start(); Screen.fit(); });

async function loadTiles() {
  const blob = await (await fetch('tiles.png?v=' + VERSION)).blob();
  const image = await createImageBitmap(blob, { colorSpaceConversion: 'none' });
  const W = 2048, STRIP = 232, strip = new OffscreenCanvas(W, STRIP), c = strip.getContext('2d', { willReadFrequently: true });
  const to = M._wasmTileSource();
  for (let y = 0; y < 5568; y += STRIP) {
    c.drawImage(image, 0, -y);
    const px = c.getImageData(0, 0, W, STRIP).data, out = M.HEAPU8.subarray(to + y * W, to + (y + STRIP) * W);
    for (let i = 0, j = 2; i < out.length; i++, j += 4) out[i] = px[j];
  }
  image.close();
  M._wasmTilesReady();
}

/* ---------- Keyboard, mouse, touch ---------- */

const panelOpen = () => $('about').open;

addEventListener('keydown', e => {
  mods.shift = e.shiftKey; mods.ctrl = e.ctrlKey;
  if (!M || panelOpen() || e.metaKey || e.isComposing) return;
  let code = KEYS[e.key];
  const pad = /^Numpad(\d)$/.exec(e.code);
  if (pad && (e.shiftKey || e.ctrlKey)) code = 48 + +pad[1];
  else if (pad && e.key.length > 1) code = 48 + +pad[1];      // NumLock off: still move
  if (code === undefined && e.key.length === 1 && e.key.charCodeAt(0) < 128) code = e.key.charCodeAt(0);
  if (code === undefined) return;
  e.preventDefault();
  push(EV.KEY, code, 0);
});
addEventListener('keyup', e => { mods.shift = e.shiftKey; mods.ctrl = e.ctrlKey; });
addEventListener('blur', () => { mods.shift = mods.ctrl = false; });

const cellAt = e => {
  const r = canvas.getBoundingClientRect(), clamp = (v, n) => Math.max(0, Math.min(n - 1, Math.floor(v)));
  return [clamp((e.clientX - r.left) / r.width * COLS, COLS), clamp((e.clientY - r.top) / r.height * ROWS, ROWS)];
};
let lastCell = '';
function hover(e) {
  const [x, y] = cellAt(e);
  if (x + ',' + y !== lastCell) { lastCell = x + ',' + y; push(EV.MOVE, x, y, e.shiftKey, e.ctrlKey); }
}
canvas.addEventListener('pointermove', e => { if (e.pointerType !== 'touch') hover(e); });
canvas.addEventListener('pointerdown', e => {
  canvas.focus({ preventScroll: true });
  if (e.pointerType === 'touch' || e.button === 1) return;
  hover(e);
  push(e.button === 2 ? EV.RIGHT_DOWN : EV.DOWN, ...cellAt(e), e.shiftKey, e.ctrlKey);
});
canvas.addEventListener('pointerup', e => {
  if (e.pointerType === 'touch' || e.button === 1) return;
  push(e.button === 2 ? EV.RIGHT_UP : EV.UP, ...cellAt(e), e.shiftKey, e.ctrlKey);
});
// Taps are recognised here rather than left to the browser's own click event, which iPhones label differently.
// A finger that moves or is taken over by scrolling or zooming is not a tap.
let touch = null;
canvas.addEventListener('pointerdown', e => {
  if (e.pointerType !== 'touch') return;
  touch = touch || !e.isPrimary ? null : { id: e.pointerId, x: e.clientX, y: e.clientY, at: cellAt(e) };
});
canvas.addEventListener('pointercancel', () => { touch = null; });
canvas.addEventListener('pointerup', e => {
  if (!touch || e.pointerId !== touch.id) return;
  const { x, y, at } = touch;
  touch = null;
  if (Math.hypot(e.clientX - x, e.clientY - y) > 14) return;
  push(EV.DOWN, ...at); push(EV.UP, ...at);
});
canvas.addEventListener('contextmenu', e => e.preventDefault());

$('keys').addEventListener('click', e => {
  const b = e.target.closest('button[data-key]');
  if (b) push(EV.KEY, +b.dataset.key || b.dataset.key.charCodeAt(0), 0, false, false);
});
$('aboutOpen').onclick = () => $('about').showModal();
$('about').addEventListener('close', () => canvas.focus());

/* ---------- Start ---------- */

function fail(error) {
  console.error(error);
  $('loading').hidden = false;
  $('loadingText').textContent = 'The game stopped: ' + (error && error.message || error) + ' Your run was saved at your last turn.';
  $('reload').hidden = false;
}
$('reload').onclick = () => location.reload();

async function boot() {
  const stored = await Store.open();
  const [files, meta] = await Promise.all([Store.all('files'), Store.all('meta').then(Object.fromEntries)]);
  M = await createBrogue({
    locateFile: name => name + '?v=' + VERSION,
    print: console.log, printErr: console.warn,
    onAbort: reason => fail(new Error(reason || 'unexpected error.'))
  });
  M.FS.mkdir(DIR); M.FS.chdir(DIR);
  for (const [name, f] of files) {
    M.FS.writeFile(DIR + '/' + name, f.data);
    M.FS.utime(DIR + '/' + name, f.time, f.time);
    const s = M.FS.stat(DIR + '/' + name);
    known.set(name, s.size + ':' + +s.mtime);
  }
  await loadTiles();
  Screen.start(); Screen.fit();
  new ResizeObserver(() => Screen.fit()).observe(stage);
  if (!stored) saveWarning();
  $('loading').hidden = true;
  canvas.focus({ preventScroll: true });

  // First visit starts with tiles; after that the game remembers the player's choice (G key).
  const args = files.length ? [] : ['--graphics'];
  // Pick an interrupted run up where it was. If that failed last time, go to the title instead.
  const resume = meta.running && known.has(meta.running) && !meta.resuming;
  Store.write([], [], { resuming: !!resume });   // saveRun clears it once the run is back
  if (resume) args.push('-o', meta.running);
  M.callMain(args);
}
// On its own site the game installs like an app and works offline. Inside claude.ai this quietly does nothing.
if (location.protocol === 'https:' || location.hostname === 'localhost') {
  try { navigator.serviceWorker.register('sw.js').catch(() => {}); } catch {}
  try { navigator.storage.persist().catch(() => {}); } catch {}      // ask the browser not to clear saves
}
const site = /^([\w-]+)\.github\.io$/.exec(location.hostname);
if (site) {
  const a = $('ourSource').querySelector('a');
  a.href = 'https://github.com/' + site[1] + '/' + location.pathname.split('/')[1];
  a.textContent = a.href.replace('https://', '');
  $('ourSource').hidden = false;
}

addEventListener('unhandledrejection', e => fail(e.reason));
boot().catch(fail);
