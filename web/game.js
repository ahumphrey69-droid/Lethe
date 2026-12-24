// Lethe, in the browser: starts the game, and keeps its files safe. See also view.js and controls.js.
// The C half is src/platform/wasm-platform.c.
// Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
'use strict';

var M;                    // the Emscripten module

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

/* ---------- What the C side calls ---------- */

const zero = new MessageChannel();
let zeroDone = null;
zero.port1.onmessage = () => { const f = zeroDone; zeroDone = null; if (f) f(); };

const Host = window.Host = {
  present(cells, layers, state) {
    View.update(M.HEAPU8.slice(cells, cells + COLS * ROWS * 8), M.HEAPU8.slice(layers, layers + COLS * ROWS), M.HEAP32.subarray(state >> 2, (state >> 2) + FIELDS.length));
  },
  report(json) { Side.report(JSON.parse(json)); },
  event(what, x0, y0, x1, y1, amount, glyph, rgb) {
    Fx.event(what, x0, y0, x1, y1, amount, glyph, rgb);
    Sound.play(what, amount);
  },
  poll(out) {
    const e = Input.next();
    if (!e) return 0;
    M.HEAP32.set(e, out >> 2);
    return 1;
  },
  hasInput(motionCounts) { return Input.waiting(motionCounts) ? 1 : 0; },
  modifier(which) { return (which ? Input.ctrl : Input.shift) ? 1 : 0; },
  wait(ms, onMotion) {
    if (Input.waiting(onMotion)) ms = 0;
    return new Promise(done => {
      if (ms <= 0) { zeroDone = done; zero.port2.postMessage(0); return; }
      const finish = () => { clearTimeout(timer); Input.wake = null; done(); };
      const timer = setTimeout(finish, ms);
      Input.wake = { now: finish, onMotion };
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
  try { const t = +localStorage.getItem('lethe-tile'); if (t) View.tile = clamp(t, 9, 64); } catch {}
  View.start(); View.resize(); Sound.start(); Shot.start(); Ambience.later();
  new ResizeObserver(() => View.resize()).observe(stage);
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
