// How the player acts: fingers, mouse, keyboard, and the buttons drawn over the map.
// Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
'use strict';

// Values from Rogue.h
const EV = { KEY: 0, UP: 1, DOWN: 2, RIGHT_DOWN: 3, RIGHT_UP: 4, MOVE: 5 };
const KEYS = {
  ArrowUp: 63232, ArrowDown: 63233, ArrowLeft: 63234, ArrowRight: 63235,
  Escape: 27, Enter: 10, Backspace: 127, Delete: 127, Tab: 9
};
const ESC = 27, ENTER = 10, SPACE = 32;
const WALKS = [63232, 63233, 63234, 63235, 121, 98, 117, 110];      // in the order of the game's own directions

const Input = {
  queue: [], wake: null, shift: false, ctrl: false,

  // `only` names the moment a button was meant for. If the game has moved on to something else by the time it
  // looks, the press is dropped: the "up-left" arrow is also the letter y, and must never answer "Really? (y/n)".
  push(type, a, b, only = 0, shift = this.shift, ctrl = this.ctrl) {
    const q = this.queue, last = q[q.length - 1];
    if (type === EV.MOVE && last && last.e[0] === EV.MOVE) q.pop();
    q.push({ e: [type, a, b, ctrl ? 1 : 0, shift ? 1 : 0], only });
    if (this.wake && (type !== EV.MOVE || this.wake.onMotion)) this.wake.now();
  },
  key(code, only) { this.push(EV.KEY, code, 0, only, false, false); },
  tap(cell, only = 0) { if (cell) { this.push(EV.DOWN, ...cell, only, false, false); this.push(EV.UP, ...cell, only, false, false); } },

  next() {
    const q = this.queue;
    if (q.length && game.context === UI.DIALOG) setTimeout(() => Sheet.update(), 0);     // a question waits until what was pressed before it is through, or dropped
    while (q.length) {
      const i = q.shift();
      if (i.only && i.only !== game.context) continue;
      if (i.e[0] === EV.MOVE && q.length) continue;      // as on the desktop, only the last motion counts
      return i.e;
    }
    return null;
  },
  waiting(motionCounts) { return this.queue.some(i => i.e[0] !== EV.MOVE || motionCounts); }
};

/* ---------- Buttons over the map ---------- */

const Controls = {
  held: null,

  update() {
    if (this.exploring && game.context === UI.PLAY && !Input.queue.length) {
      const beside = game.seen && Side.data && Side.data.creatures.some(c => c.enemy && c.x === game.cursorX && c.y === game.cursorY && Math.max(Math.abs(c.x - game.x), Math.abs(c.y - game.y)) <= 1);
      if (performance.now() - this.exploring > 1500 || (game.cursorX >= 0 && beside)) this.exploring = 0;
      else if (game.cursorX >= 0) { this.exploring = 0; Input.key(120, UI.PLAY); }
    }
    const c = game.context, body = document.body.classList, page = View.page, pop = !!View.panel && !page;
    if (c !== UI.BUSY) this.context = c;                  // buttons do not flicker while things move
    else if (View.page) this.context = UI.DIALOG;         // the title screen, which never stops moving
    const now = this.context;
    if (this.held && c !== UI.BUSY && c !== this.held.context) this.release();
    body.toggle('page', page);
    body.toggle('titled', page && !game.inGame && c !== UI.ACK && c !== UI.DIALOG && !View.panel?.held);
    Title.show(body.contains('titled'));
    $('continue').hidden = !unplayed;
    if (unplayed) $('continue').textContent = 'Continue your run';
    body.toggle('play', !page && now === UI.PLAY);
    body.toggle('target', !page && now === UI.TARGET);
    body.toggle('ack', !page && now === UI.ACK);
    body.toggle('text', now === UI.TEXT);
    body.toggle('dialog', !page && (now === UI.DIALOG || now === UI.TEXT));
    body.toggle('panel', pop);
    body.toggle('covered', pop && (View.drawer || View.wide && View.panel.x - 9 < View.side));     // never let the sidebar hide part of a pop-up
    $('hide').hidden = !(Side.data && Side.data.you.hide);
    body.toggle('looking', !page && now === UI.PLAY && game.cursorX >= 0 && !(game.cursorX === game.x && game.cursorY === game.y));
    body.toggle('drawer', View.drawer && !page);
    $('level').lastChild.textContent = View.wholeLevel ? 'Zoom in' : 'Level';
    const health = game.maxHp ? clamp(game.hp / game.maxHp, 0, 1) : 0;
    $('hp').style.width = health * 100 + '%';
    $('hpText').textContent = `${Math.max(0, game.hp)} / ${game.maxHp}`;
    $('strip').classList.toggle('low', health <= 0.34);
    $('stripDepth').textContent = 'Depth ' + game.depth;
  },

  // Sends a move, then keeps walking while the button is held, until there is any reason to stop.
  press(key) {
    this.release();
    if (game.context === UI.ACK) return Input.key(SPACE);
    const context = this.context === UI.TARGET ? UI.TARGET : UI.PLAY;
    Input.key(key, context);
    this.held = { key, context, seen: game.seen, hp: game.hp, depth: game.depth, x: game.x, y: game.y, at: performance.now(), next: performance.now() + 280 };
    this.held.timer = setInterval(() => this.again(), 25);
  },
  again() {
    const h = this.held, now = performance.now();
    if (!h || now < h.next || game.context !== h.context || Input.queue.length) return;
    if (h.context === UI.PLAY) {
      const stuck = h.key !== 122 && game.x === h.x && game.y === h.y;
      if (game.hostiles || game.seen > h.seen || game.hp < h.hp || game.depth !== h.depth || stuck) return this.release();
    }
    if (h.context === UI.PLAY && game.blocked >> WALKS.indexOf(h.key) & 1 && WALKS.includes(h.key)) return this.release();      // only a fresh press knocks on a wall
    h.seen = game.seen; h.hp = game.hp; h.x = game.x; h.y = game.y; h.next = now + (game.song && game.song <= 100 ? 215 : 95);      // nobody runs at home
    Input.key(h.key, h.context);
  },
  release() {
    if (this.held) { clearInterval(this.held.timer); this.held = null; }
    for (const b of document.querySelectorAll('#pad .down')) b.classList.remove('down');
  },

  openMenu() {                                            // the game's own Menu button holds everything else
    const row = ROWS - 1;
    let text = '';
    for (let x = 0; x < COLS; x++) text += String.fromCharCode(View.cells[(row * COLS + x) * 8 + 3] || 32);
    const at = text.indexOf('Menu');
    if (at >= 0) Input.tap([at + 1, row]);
  }
};

const pad = $('pad');
pad.addEventListener('pointerdown', e => {
  const b = e.target.closest('button');
  if (!b) return;
  e.preventDefault();
  try { pad.setPointerCapture(e.pointerId); } catch {}
  Controls.press(+b.dataset.key || b.dataset.key.charCodeAt(0));
  b.classList.add('down');
});
// Sliding a thumb across the pad changes direction without lifting it.
pad.addEventListener('pointermove', e => {
  if (!Controls.held) return;
  const b = document.elementFromPoint(e.clientX, e.clientY)?.closest?.('#pad button');
  if (!b || b.classList.contains('down')) return;
  Controls.press(+b.dataset.key || b.dataset.key.charCodeAt(0));
  b.classList.add('down');
});
for (const t of ['pointerup', 'pointercancel', 'lostpointercapture']) pad.addEventListener(t, () => Controls.release());
addEventListener('blur', () => { Controls.release(); Input.shift = Input.ctrl = false; });
document.addEventListener('visibilitychange', () => Controls.release());

// Search: a tap is one search; holding goes on to the fifth, and stops if anything turns up.
{
  const b = $('search');
  let timer = 0, count = 0, from = null;
  const once = () => { Input.key(115, UI.PLAY); count++; };
  const stop = () => { clearInterval(timer); timer = 0; b.classList.remove('down'); };
  b.addEventListener('pointerdown', e => {
    if (game.context === UI.ACK) return Input.key(SPACE);
    e.preventDefault(); stop(); count = 0; Fx.found = 0; from = { hp: game.hp, seen: game.seen };
    b.classList.add('down'); once();
    let ready = performance.now() + 420;
    timer = setInterval(() => {
      if (count >= 5 || Fx.found || game.hp < from.hp || game.seen > from.seen || game.context === UI.ACK || game.context === UI.DIALOG) return stop();
      if (performance.now() < ready || game.context !== UI.PLAY || Input.queue.length) return;
      ready = performance.now() + 300; once();
    }, 30);
  });
  for (const t of ['pointerup', 'pointercancel', 'pointerleave']) b.addEventListener(t, stop);
  b.addEventListener('contextmenu', e => e.preventDefault());
}

const actions = {
  // The game first shows where exploring would lead, and sets off on a second press. One tap does both, except
  // when it would mean attacking an enemy next to you: that deserves a deliberate Go.
  explore: () => { Input.key(120, UI.PLAY); Controls.exploring = performance.now(); },
  menu: () => Sheet.menu(),
  pack: () => Sheet.pack(),
  level: () => { View.wholeLevel = !View.wholeLevel; View.pan = null; View.jump = true; View.arrange(); },
  go: () => Input.key(ENTER, Controls.context),
  cancel: () => Input.key(ESC),
  enter: () => Input.key(ENTER),
  more: () => Input.key(SPACE),
  keyboard: () => { $('typing').value = ' '; $('typing').focus(); },
  strip: () => { View.drawer = !View.drawer; Side.shown = ''; View.arrange(); },
  read: () => Page.open(),
  begin: () => { if (unplayed) Sheet.confirm('Start again?', 'You have a run that could not be opened. It will be set aside, not deleted.', () => Input.key(110)); else Input.key(110); },
  resume: () => { sessionStorage.setItem('lethe-continue', '1'); location.reload(); },
  lives: () => Sheet.lives(),
  book: () => Sheet.book(),
  tune: () => Music.toggle(),
  seed: () => Input.key(115),
  history: () => Side.look ? Page.open() : Input.tap([MAP.x + 1, 0]),      // the game's own list of past messages
  about: () => $('about').showModal()
};
document.addEventListener('click', e => {
  const b = e.target.closest('[data-do], [data-send]');
  if (!b) return;
  if (b.dataset.do) actions[b.dataset.do]();
  else if (game.context === UI.ACK) Input.key(SPACE);
  else Input.key(b.dataset.send.charCodeAt(0), UI.PLAY);
  if (b.dataset.do !== 'keyboard') b.blur();
});
$('about').addEventListener('close', () => canvas.focus());

// Typing on a phone: letters arrive in a hidden field that always holds one space, so that deleting can be noticed.
$('typing').addEventListener('input', e => {
  const v = e.target.value;
  if (!v.length) Input.key(127); else for (const ch of v.slice(1)) if (ch.charCodeAt(0) < 128) Input.key(ch.charCodeAt(0));
  e.target.value = ' ';
});
$('typing').addEventListener('keydown', e => {
  if (e.key === 'Enter') { e.preventDefault(); Input.key(ENTER); e.target.blur(); }
  e.stopPropagation();
});

/* ---------- Keyboard ---------- */

addEventListener('keydown', e => {
  Input.shift = e.shiftKey; Input.ctrl = e.ctrlKey;
  if (Page.shown && !e.metaKey) { e.preventDefault(); Page.dismiss(); return; }
  if (Sheet.open && Sheet.open !== 'ask' && !e.metaKey) {
    const i = Side.data && Side.data.pack.find(p => String.fromCharCode(p.letter) === e.key);
    if (Sheet.open === 'grave' && performance.now() - Sheet.since < 1000) { e.preventDefault(); return; }
    if (e.key === 'Escape' || e.key === 'i') Sheet.back(); else if (Sheet.open === 'pack' && i) Sheet.item(i.letter, true);
    else if (e.key === 'Tab' || e.key === 'Enter' || e.key === ' ') return;
    e.preventDefault(); return;
  }
  if (e.key === 'i' && game.context === UI.PLAY && !e.metaKey && !e.ctrlKey) { e.preventDefault(); Sheet.pack(); return; }
  if (!M || $('about').open || e.metaKey || e.isComposing) return;
  let code = KEYS[e.key];
  const num = /^Numpad(\d)$/.exec(e.code);
  if (num && (e.shiftKey || e.ctrlKey || e.key.length > 1)) code = 48 + +num[1];
  if (code === undefined && e.key.length === 1 && e.key.charCodeAt(0) < 128) code = e.key.charCodeAt(0);
  if (code === undefined) return;
  if (game.context === UI.PLAY && 'SOV&'.includes(String.fromCharCode(code)) && code > 32) return;      // saves, recordings and easy mode have no place here
  e.preventDefault();
  if (e.repeat && WALKS.includes(code) && game.context === UI.PLAY && game.blocked >> WALKS.indexOf(code) & 1) return;
  Input.push(EV.KEY, code, 0);
});
addEventListener('keyup', e => { Input.shift = e.shiftKey; Input.ctrl = e.ctrlKey; });

/* ---------- Mouse ---------- */

const point = e => { const r = canvas.getBoundingClientRect(); return [e.clientX - r.left, e.clientY - r.top]; };
let lastCell = '';

function gridCell(e) {
  const h = View.hit(...point(e));
  if (h && h.cell && !(h.on !== 'panel' && View.panel && Controls.context === UI.DIALOG)) return h.cell;
  return View.page ? null : View.elsewhere();
}
canvas.addEventListener('pointermove', e => {
  if (e.pointerType === 'touch') return;
  const h = View.hit(...point(e)), c = h && h.cell;
  if (!c || c.join() === lastCell) return;
  lastCell = c.join();
  Input.push(EV.MOVE, ...c);
});
canvas.addEventListener('pointerdown', e => {
  canvas.focus({ preventScroll: true });
  if (e.pointerType === 'touch' || e.button === 1) return;
  const c = gridCell(e);
  if (c) Input.push(e.button === 2 ? EV.RIGHT_DOWN : EV.DOWN, ...c);
});
canvas.addEventListener('pointerup', e => {
  if (e.pointerType === 'touch' || e.button === 1) return;
  const c = gridCell(e);
  if (c) Input.push(e.button === 2 ? EV.RIGHT_UP : EV.UP, ...c);
});
canvas.addEventListener('wheel', e => {
  e.preventDefault();
  const h = View.hit(...point(e));
  if (!View.page) { View.setTile(View.tile * Math.exp(-clamp(e.deltaY, -60, 60) / 300)); saveTile(); }
}, { passive: false });
canvas.addEventListener('contextmenu', e => e.preventDefault());

/* ---------- Fingers: tap to look, drag to look around, pinch to zoom ---------- */

// Taps are recognised here rather than left to the browser's click event, which iPhones label differently.
const fingers = new Map();
let gesture = null;

function saveTile() { try { localStorage.setItem('lethe-tile', View.tile.toFixed(1)); } catch {} }

function twoFingers() {
  const [a, b] = [...fingers.values()];
  return { d: Math.hypot(a[0] - b[0], a[1] - b[1]) || 1 };
}

canvas.addEventListener('pointerdown', e => {
  if (e.pointerType !== 'touch') return;
  e.preventDefault();
  const p = point(e);
  fingers.set(e.pointerId, p);
  if (fingers.size === 1) gesture = { kind: 'tap', id: e.pointerId, from: p, hit: View.hit(...p) };
  else if (fingers.size === 2 && !View.page) { gesture = { kind: 'pinch', d: twoFingers().d, tile: View.wholeLevel ? View.square().w : View.tile }; View.pinching = true; }
  else gesture = { kind: 'none' };
});
canvas.addEventListener('pointermove', e => {
  if (e.pointerType !== 'touch' || !fingers.has(e.pointerId)) return;
  const p = point(e);
  fingers.set(e.pointerId, p);
  const g = gesture;
  if (!g) return;
  if (g.kind === 'pinch' && fingers.size === 2) { View.setTile(g.tile * twoFingers().d / g.d); return; }
  if (g.kind === 'tap' && Math.hypot(p[0] - g.from[0], p[1] - g.from[1]) > 12) {
    const on = g.hit && g.hit.on;
    g.kind = on === 'map' && !View.wholeLevel && !View.page ? 'pan' : 'none';
    g.cam = { ...View.cam };
  }
  if (g.kind === 'pan') {
    const s = View.square();
    View.dragging = true;
    View.pan = { x: clamp(g.cam.x - (p[0] - g.from[0]) / s.w, 0, MAP.w), y: clamp(g.cam.y - (p[1] - g.from[1]) / s.h, 0, MAP.h) };
    View.request();
  }
});
function lift(e, cancelled) {
  if (e.pointerType !== 'touch' || !fingers.delete(e.pointerId)) return;
  const g = gesture;
  View.dragging = false;
  if (g && g.kind === 'pinch') { View.pinching = false; saveTile(); View.request(); }
  if (!fingers.size || (g && g.kind === 'pinch')) gesture = null;
  if (!cancelled && g && g.kind === 'tap' && g.id === e.pointerId) tapped(g.hit);
}
canvas.addEventListener('pointerup', e => lift(e, false));
canvas.addEventListener('pointercancel', e => lift(e, true));

function tapped(hit) {
  if (View.drawer && !View.wide) { actions.strip(); return; }
  if (game.context === UI.ACK) { Input.key(SPACE); return; }
  if (document.body.classList.contains('river')) return;
  if (View.page) { if (hit) Input.tap(hit.cell); return; }
  if (Controls.context === UI.DIALOG || Controls.context === UI.TEXT) {
    Input.tap(hit && hit.on === 'panel' ? hit.cell : View.elsewhere());
    return;
  }
  // Looking around: a description on screen is not in the way of the next tap.
  if (hit && hit.on === 'panel') { Input.key(ESC, Controls.context); return; }
  if (hit && hit.cell) Input.tap(hit.cell, Controls.context);      // meant for the map: never to answer a question that opens on the way
}
for (const t of ['gesturestart', 'gesturechange', 'dblclick']) document.addEventListener(t, e => e.preventDefault());
