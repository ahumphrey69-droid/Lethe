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

/* ---------- The run in progress ----------
   Kept as two complete copies, written in turn, each with a checksum. A copy that cannot be read is skipped, never
   deleted: only a death (or giving up, or winning) ends a run, and that is written down the instant it happens. */

const RULES = 'RULES_NUMBER';                            // which version of the rules this build plays by
const checksum = bytes => { let h = 0x811c9dc5; for (let i = 0; i < bytes.length; i++) h = Math.imul(h ^ bytes[i], 0x01000193); return h >>> 0; };

const Run = {
  id: null, n: 0, rules: RULES, name: null, over: false,

  // The copies worth trying, best first.
  choices(meta) {
    return [meta.runA, meta.runB].filter(c => c && c.data && c.id !== meta.ended && checksum(c.data) === c.sum).sort((a, b) => b.time - a.time || b.n - a.n);
  },
  adopt(copy, name) { this.id = copy.id; this.n = copy.n; this.rules = copy.rules; this.name = name; this.over = false; },

  save(name, data) {
    if (this.over && !game.inGame) return;                // the dead stay dead
    if (!this.id || this.over) {
      this.id = Date.now().toString(36) + Math.random().toString(36).slice(2, 7); this.n = 0; this.rules = playing; this.over = false;
      if (unplayed) { Store.write([], [], { ['aside-' + unplayed.id]: unplayed }); unplayed = null; }      // never overwrite a run that is not over
    }
    this.name = name; this.n++;
    Store.write([], [], { [this.n % 2 ? 'runA' : 'runB']: { id: this.id, n: this.n, rules: this.rules, time: Date.now(), turn: game.turn, depth: game.depth, sum: checksum(data), data }, trying: null });
  },
  end(life) {
    this.over = true;
    life.time = Date.now(); life.id = this.id;
    Lives.list.unshift(life);
    Lives.fresh = life;
    Store.write([], [], { ended: this.id, lives: Lives.list.slice(0, 200) });
  }
};
let playing = RULES;      // the rules of the engine that is loaded
let unplayed = null;      // a run that is not over but could not be opened

const Lives = {
  list: [], fresh: null,
  // Scores kept by Brogue itself before the game remembered its dead.
  old(files) {
    const f = files.find(([name]) => /HighScores/i.test(name));
    if (!f) return [];
    return new TextDecoder().decode(f[1].data).split('\n').map(l => l.split('\t')).filter(l => l.length > 2 && +l[0] > 0)
      .map(([gold, date, how]) => { const d = / on depth (\d+)/.exec(how); return { how: how.replace(/ on depth.*$/, ''), depth: d ? +d[1] : 0, gold: +gold, time: +date * 1000, gear: [] }; }).sort((a, b) => b.time - a.time);
  }
};

/* ---------- What the C side calls ---------- */

const zero = new MessageChannel();
let zeroDone = null;
zero.port1.onmessage = () => { const f = zeroDone; zeroDone = null; if (f) f(); };

const Host = window.Host = {
  present(cells, layers, state) {
    View.update(M.HEAPU8.slice(cells, cells + COLS * ROWS * 8), M.HEAPU8.slice(layers, layers + COLS * ROWS), M.HEAP32.subarray(state >> 2, (state >> 2) + (playing === '1' ? 14 : FIELDS.length)));
  },
  report(json) { Side.report(JSON.parse(json)); },
  event(what, x0, y0, x1, y1, amount, glyph, rgb) {
    Fx.event(what, x0, y0, x1, y1, amount, glyph, rgb);
    Sound.play(what, amount);
  },
  // Something worth reading, that the game does not wait for.
  story(what) {
    Sound.play('story');
    const text = what.text.split(/\n+/).filter(Boolean).map(t => [{ text: t, color: '' }]);
    setTimeout(() => { if (game.inGame && !Page.shown) Page.open({ ...what, facts: [], story: text, told: true }); }, 380);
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
  saveRun(path, pointer, length) { Run.save(path.replace(/^.*\//, ''), M.HEAPU8.slice(pointer, pointer + length)); },
  runEnded(life) { Run.end(life); setTimeout(() => Sheet.grave(life), life.quit ? 150 : 1300); },

  // Everything else the game writes: finished recordings, scores, settings.
  syncFiles() {
    const now = new Map(), puts = [];
    for (const name of M.FS.readdir(DIR)) {
      if (name === '.' || name === '..' || name === Run.name) continue;
      const s = M.FS.stat(DIR + '/' + name), stamp = s.size + ':' + +s.mtime;
      now.set(name, stamp);
      if (known.get(name) !== stamp) puts.push([name, { data: M.FS.readFile(DIR + '/' + name), time: +s.mtime }]);
    }
    const gone = [...known.keys()].filter(name => !now.has(name));
    if (puts.length || gone.length) Store.write(puts, gone, {});
    known = now;
    // Back at the title with an older run finished: the next one plays by today's rules.
    if (!game.inGame && View.page && playing !== RULES && Run.over && !this.leaving) { this.leaving = true; location.reload(); }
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

// The engine that plays by the given rules. Older ones are kept so that a run finishes as it began.
function engine(rules) {
  const at = rules === RULES ? '' : 'engines/' + rules + '/', tag = rules === RULES ? '?v=' + VERSION : '';
  return new Promise((done, failed) => {
    const s = document.createElement('script');
    s.src = at + 'brogue.js' + tag;
    s.onload = () => done(name => at + name + tag);
    s.onerror = () => failed(new Error('The game could not be loaded. Check your connection and try again.'));
    document.head.append(s);
  });
}

async function boot() {
  const stored = await Store.open();
  const [files, meta] = await Promise.all([Store.all('files'), Store.all('meta').then(Object.fromEntries)]);
  Lives.list = meta.lives || Lives.old(files);

  // Runs saved before v0.7 were kept as an ordinary file.
  if (meta.running) {
    const f = files.find(([name]) => name === meta.running);
    if (f && !meta.runA && !meta.runB) {
      meta.runA = { id: 'old-' + f[1].time, n: 1, rules: '1', time: f[1].time, turn: 0, depth: 0, sum: checksum(f[1].data), data: f[1].data };
      Store.write([], [meta.running], { runA: meta.runA, running: null });
    } else Store.write([], [meta.running], { running: null });
  }
  for (let i = files.length - 1; i >= 0; i--) if (/\.broguesave$/.test(files[i][0])) files.splice(i, 1);

  // The newest copy first. If the game never got going with it last time, the one before; if neither, the title offers it again.
  const choices = Run.choices(meta), tried = meta.trying || [];
  const again = sessionStorage.getItem('lethe-continue');
  sessionStorage.removeItem('lethe-continue');
  const copy = choices.find(c => !tried.includes(c.id + c.n)) || (again && choices[0]) || null;
  if (choices.length && !copy) unplayed = choices[0];
  playing = copy ? copy.rules : RULES;

  const locate = await engine(playing);
  M = await createBrogue({
    locateFile: locate,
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
  View.start(); View.resize(); Sound.start(); Shot.start(); Ambience.start(); Music.start();
  new ResizeObserver(() => View.resize()).observe(stage);
  if (!stored) saveWarning();
  $('loading').hidden = true;
  canvas.focus({ preventScroll: true });

  // First visit starts with tiles; after that the game remembers the player's choice (G key).
  const args = files.length || copy ? [] : ['--graphics'];
  if (copy) {
    const name = 'LastGame.broguesave';
    M.FS.writeFile(DIR + '/' + name, copy.data);
    Run.adopt(copy, name);
    Store.write([], [], { trying: [...tried, copy.id + copy.n].slice(-4) });      // the first save after this clears it
    args.push('-o', name);
  }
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
