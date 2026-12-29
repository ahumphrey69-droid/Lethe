// The windows: your pack, one item up close, the menu, and the game's questions. All real text and buttons.
// Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
'use strict';

const ICON = {
  explore: 'M12 2a10 10 0 1 0 0 20 10 10 0 0 0 0-20Zm0 2a8 8 0 1 1 0 16 8 8 0 0 1 0-16Zm4.500 3.500-6 2.500-3 6.500 6-2.500 3-6.500Zm-4.500 3.300a1.200 1.200 0 1 1 0 2.400 1.200 1.200 0 0 1 0-2.400Z',
  search: 'M10 3a7 7 0 1 0 4.200 12.600l4.900 4.900 1.900-1.900-4.900-4.900A7 7 0 0 0 10 3Zm0 2.500a4.500 4.500 0 1 1 0 9 4.500 4.500 0 0 1 0-9Z',
  pack: 'M9 3a3 3 0 0 0-3 3v.6A6 6 0 0 0 4 11v8a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2v-8a6 6 0 0 0-2-4.400V6a3 3 0 0 0-3-3H9Zm0 2h6a1 1 0 0 1 1 1H8a1 1 0 0 1 1-1Zm-1 8h8v2h-2.500v2h-3v-2H8v-2Z',
  stairs: 'M3 21v-4h4.500v-4H12V9h4.500V5H21v16H3Z',
  level: 'M9 4 3 6.500v14L9 18l6 2.500 6-2.500V4l-6 2.500L9 4Zm0 2.400 5 2.100v9.300l-5-2.100V6.400Z',
  more: 'M4 6h16v2.500H4V6Zm0 5h16v2.500H4V11Zm0 5h16v2.500H4V16Z',
  hide: 'M12 5C6.500 5 3 9.500 2 12c.6 1.500 2.100 3.700 4.400 5.300l1.500-1.500A9 9 0 0 1 4.300 12C5.400 10 8 7.300 12 7.300c.9 0 1.700.1 2.400.4l1.800-1.800A10.600 10.600 0 0 0 12 5Zm7.700-2.700L2.300 19.700l1.700 1.700L21.400 4l-1.700-1.700ZM18.800 8.900l-1.500 1.500c1.100.6 1.900 1.200 2.400 1.600-1.100 2-3.700 4.700-7.700 4.700l-1.900 1.900c.6.100 1.300.2 1.900.2 5.500 0 9-4.500 10-6.800-.5-1-1.500-2-3.200-3.100Z',
  strength: 'M5 9V7H3v10h2v-2h2v3h3v-5h4v5h3v-3h2v2h2V7h-2v2h-2V6h-3v5h-4V6H7v3H5Z',
  armor: 'M12 2 4 5v6c0 5 3.400 9 8 11 4.600-2 8-6 8-11V5l-8-3Zm0 2.600 5.500 2V11c0 3.600-2.200 6.600-5.500 8.300V4.600Z',
  visibility: 'M12 6C6.500 6 3 10 2 12c1 2 4.500 6 10 6s9-4 10-6c-1-2-4.500-6-10-6Zm0 2.200a3.800 3.800 0 1 1 0 7.600 3.800 3.800 0 0 1 0-7.600Zm0 2.200a1.600 1.600 0 1 0 0 3.200 1.600 1.600 0 0 0 0-3.200Z'
};
const icon = name => `<svg class="icon" viewBox="0 0 24 24" aria-hidden="true"><path d="${ICON[name]}"/></svg>`;
// One small white mark for every scroll of enchanting read over it.
const marks = i => i && i.marks > 0 ? el('i', 'marks', i.marks > 5 ? '✦×' + i.marks : '✦'.repeat(i.marks)) : null;
const bare = name => name.replace(/\x19.../g, '');

const WAYS = { equip: ['Equip', 'e'], remove: ['Take off', 'r'], eat: ['Eat', 'a'], drink: ['Drink', 'a'], read: ['Read', 'a'], zap: ['Zap', 'a'], use: ['Use', 'a'], throw: ['Throw', 't'], drop: ['Drop', 'd'], call: ['Name it', 'c'] };

// What a life is counted by, in the order of enum tallies in src/brogue/Lethe.h: how to say it, and how rare it is. The last two are kept for the full list.
const times = n => n === 1 ? 'once' : n === 2 ? 'twice' : n + ' times', some = (n, one, more = one + 's') => `${n} ${n === 1 ? one : more}`;
const TALLY = [[n => 'nearly died ' + times(n), 9], [n => 'on fire ' + times(n), 5], [n => 'poisoned ' + times(n), 3], [n => 'paralyzed ' + times(n), 6], [n => 'fell ' + times(n), 5], [n => 'robbed ' + times(n), 8],
  [n => some(n, 'thing') + ' lost to the water', 7], [n => 'cursed ' + times(n), 8], [n => some(n, 'bad potion'), 5], [n => some(n, 'bad scroll'), 5], [n => some(n, 'kill'), 4], [n => some(n, 'sneak attack'), 5], [n => n + ' killed by throwing', 6],
  null, [n => some(n, 'chest') + ' opened', 4], [n => some(n, 'potion or scroll', 'potions and scrolls') + ' tried unknown', 2], [n => some(n, 'secret') + ' found', 5], [n => `hardest blow struck: ${n}`, 0], [n => `hardest blow taken: ${n}`, 0]];
const tallied = (t, all) => (t || []).map((n, i) => ({ n, i, worth: TALLY[i] ? TALLY[i][1] + Math.log2(n || 1) : 0 })).filter(x => x.n > 0 && TALLY[x.i] && (all || TALLY[x.i][1])).sort((a, b) => all ? a.i - b.i : b.worth - a.worth)
  .slice(0, all ? 99 : 6).map(x => TALLY[x.i][0](x.n)).join(' \u00b7 ');

const Sheet = {
  open: null, asked: '',

  show(kind, title, body, foot, cls = '') {
    const back = el('button', 'round', '✕'); back.setAttribute('aria-label', 'Close'); back.onclick = () => this.back();
    const box = el('div', 'card ' + cls, el('header', '', el('h2', '', title), back), body);
    if (foot) box.append(foot);
    $('sheet').replaceChildren(box);
    if (!this.open) Sound.play('tap');
    this.open = kind; this.since = performance.now();
    document.body.classList.add('sheeted');
    Controls.release();
  },
  hide() {
    this.open = null; this.from = null;
    document.body.classList.remove('sheeted');
    $('sheet').replaceChildren();
    canvas.focus({ preventScroll: true });
  },
  back() {
    if (this.open === 'grave') return this.leave();
    if (this.open === 'ask') { this.hide(); Input.key(ESC, UI.DIALOG); return; }
    if (this.open === 'legend') return this.book();
    if (this.open === 'item' && this.from) return this.pack(this.from === true ? null : this.from);
    this.hide();
  },

  // Called whenever the game pauses for the player: opens and closes the windows the game itself asks for.
  update() {
    // Between the last page of a life and the title there is nothing worth stopping for.
    if (this.leaving) {
      if (View.page && !game.inGame && document.body.classList.contains('titled') || performance.now() - this.leaving > 9000) { this.leaving = 0; document.body.classList.remove('leaving'); }
      else if (game.context === UI.ACK && !Input.queue.length) Input.key(32, UI.ACK);
      return;
    }
    if (this.open === 'grave') return;
    const ask = !View.page && game.context === UI.DIALOG && Side.data && Side.data.ask, key = ask ? JSON.stringify(ask) : '';
    if (ask && Input.queue.length) return;                    // the answer is already on its way
    if (key !== this.asked || ask && this.open !== 'ask' && this.told !== Side.data) {       // the same question again, a moment later, is a new one
      this.asked = key; this.told = Side.data;
      if (ask) this.ask(ask); else if (this.open === 'ask') this.hide();
    }
    if (this.open && this.open !== 'ask' && !['lives', 'book', 'legend'].includes(this.open) && this.open !== 'confirm' && this.open !== 'passed' && (View.page || game.context === UI.ACK || game.context === UI.TARGET)) this.hide();
  },

  ask(q) {
    if (q.items) {
      const title = bare(q.text).replace(/\s*\([^)]*\)\s*$/, '').trim() || 'Which item?';
      this.show('ask', title, this.list(Side.data.pack.filter(i => q.items.includes(String.fromCharCode(i.letter))), i => { this.hide(); Input.key(i.letter, UI.DIALOG); }), null, 'tall');
    } else {
      const b = (text, key, cls) => { const x = el('button', cls, text); x.onclick = () => { this.hide(); Input.key(key, UI.DIALOG); }; return x; };
      const body = el('div', 'question', ...paragraphs(q.text).map(p => paint('p', p)));
      if (q.choices) {
        const parts = paragraphs(q.text).map(p => paint('p', p));
        const keys = q.choices.map((c, n) => n === q.choices.length - 1 ? 27 : 49 + n);
        this.show('ask', /^The ferryman/.test(q.text) ? 'The ferryman' : /^(Your|She|The child)/.test(q.text) ? 'Home' : /^The door/.test(q.text) ? 'A barred door' : /^A plain/.test(q.text) ? 'A wooden box' : /^A fine/.test(q.text) ? 'A fine chest' : 'A locked chest', el('div', 'question long', ...parts), el('footer', 'choices', ...q.choices.map((c, n) => b(c, keys[n], n ? '' : 'gold'))), 'small');
        return;
      }
      this.show('ask', /Free the captive/.test(q.text) ? 'A prisoner' : 'Are you sure?', body, el('footer', '', b('No', 110, ''), b('Yes', 121, 'gold')), 'small');
    }
  },

  tile(i) {
    const t = el('span', 'tile'), picture = i.slot && Avatar.piece(i);
    if (picture) t.innerHTML = picture; else t.append(Sprite.draw(i.glyph, i.color, 34));
    return t;
  },

  list(items, pick) {
    const box = el('div', 'items');
    const worn = items.filter(i => i.worn), rest = items.filter(i => !i.worn);
    const add = (title, some) => {
      if (!some.length) return;
      box.append(el('h3', '', title));
      for (const i of some) {
        const b = el('button', 'item' + (i.magic < 0 ? ' foul' : i.magic > 0 ? ' fine' : ''), this.tile(i), el('span', '', bare(i.name)), marks(i));
        b.onclick = () => pick(i);
        box.append(b);
      }
    };
    add('Worn and wielded', worn);
    for (const g of [...new Set(rest.map(i => i.group))].sort((a, b) => ORDER.indexOf(a) - ORDER.indexOf(b))) add(g, rest.filter(i => i.group === g));
    if (!items.length) box.append(el('p', 'dim', 'Nothing here yet.'));
    return box;
  },

  // All of it, or only what fits one place on the body.
  pack(only = null) {
    const d = Side.data;
    if (!d || View.page) return;
    if (only) {
      const some = d.pack.filter(i => only === 'ring' ? /^rings?$/i.test(i.group) : i.slot === only), all = el('button', '', 'Whole pack'); all.onclick = () => this.pack();
      const none = { weapon: 'You carry no weapon.', armor: 'You carry no armor.', ring: 'You carry no rings.', cloak: 'You carry no cloak.' }[only];
      this.show('pack', { weapon: 'Your weapons', armor: 'Your armor', ring: 'Your rings', cloak: 'Your cloaks' }[only], some.length ? this.list(some, i => this.item(i.letter, only)) : el('div', 'items', el('p', 'dim', none)), el('footer', '', all), 'tall');
      return;
    }
    const foot = el('footer', 'note', el('span', 'dim', d.room > 0 ? `Room for ${plural(d.room, 'more item')}`.replace('items', 'items') : 'Your pack is full'), d.you.gold ? el('span', 'coin', d.you.gold + ' gold') : null);
    this.show('pack', 'Your pack', this.list(d.pack, i => this.item(i.letter, true)), foot, 'tall');
  },

  item(letter, from = false) {
    const i = Side.data.pack.find(p => p.letter === letter);
    if (!i) return;
    const text = paragraphs(M.UTF8ToString(M._wasmItemDetails(letter)));
    if (text.length > 1) text.shift();                       // the first line repeats the name
    const art = el('div', 'arch art');
    const picture = i.slot && Avatar.piece(i);
    if (picture) art.innerHTML = picture; else art.append(Sprite.draw(i.glyph, i.color, 96));
    const before = i.legend ? Book.before(i.legend) : '';
    const body = el('div', 'detail', art, el('div', 'text', ...text.map(p => paint('p', p)), before ? el('p', 'dim', before) : null));
    const foot = el('footer', '');
    const ways = [...(i.use ? [i.worn ? 'remove' : i.use] : []), 'throw', 'drop', ...(i.call ? ['call'] : [])];
    ways.forEach((w, n) => { const b = el('button', n ? '' : 'gold', w === 'remove' && i.slot === 'weapon' ? 'Put away' : WAYS[w][0]); b.onclick = () => this.act(w, letter); foot.append(b); });
    this.show('item', bare(i.name), body, foot, 'tall');
    this.from = from;
  },

  act(way, letter) {
    this.hide();
    if (game.context !== UI.PLAY) return;
    if (way === 'equip' || way === 'remove') Sound.play('equip');
    Input.key(WAYS[way][1].charCodeAt(0), UI.PLAY);
    Input.key(letter, UI.DIALOG);
  },

  confirm(title, text, yes) {
    const b = (t, run, cls) => { const x = el('button', cls, t); x.onclick = () => { this.hide(); if (run) run(); }; return x; };
    this.show('confirm', title, el('div', 'question', el('p', '', text)), el('footer', '', b('No', null, ''), b('Yes', yes, 'gold')), 'small');
  },

  // The end of a run: how it went, before anything else can be tapped.
  grave(life) {
    const now = /^Became (.*)/.exec(life.how), tale = life.story || [];
    const [line, ...rest] = life.end ? [life.end, ...tale] : now ? [`He lives on as ${now[1]}.`, ...tale.slice(1)] : tale.length ? tale : [life.how + (life.depth ? `, on depth ${life.depth}` : '') + '.'];
    const bits = [`Depth ${life.depth}`, `${life.turns.toLocaleString()} turns`, life.gold ? `${life.gold.toLocaleString()} gold` : ''].filter(Boolean).join(' · ');
    const count = tallied(life.tally);
    const body = el('div', 'grave', el('p', 'line', line), rest.length ? el('ul', '', ...rest.map(t => el('li', '', t))) : null, el('p', 'dim', bits), count ? el('p', 'dim', count[0].toUpperCase() + count.slice(1)) : null);
    if (life.gear.length) body.append(el('p', 'dim', 'Carrying ' + life.gear.map(g => bare(g).replace(/\s*[<[][^>\]]*[>\]]\??/g, '')).join(', ')));
    const go = el('button', 'gold', life.won === 2 ? 'Remember, and begin again...' : 'Forget, and begin again...'); go.onclick = () => this.leave();
    this.show('grave', life.won === 2 ? 'Home' : life.won ? 'Back in the light' : life.quit ? 'Gave up' : now ? 'A new life' : bare(life.how), body, el('footer', 'slow', go));
  },
  passed(run) {
    const ok = el('button', 'gold', 'Forget, and begin again...'); ok.onclick = () => this.hide();
    this.show('passed', 'The dungeon has changed', el('div', 'question', el('p', '', `The run you had in progress${run.depth ? `, on depth ${run.depth},` : ''} belongs to an earlier version and cannot go on. Your past lives are all still here.`)), el('footer', '', ok), 'small');
  },
  leave() { this.hide(); this.leaving = performance.now(); document.body.classList.add('leaving'); this.update(); },

  // The eighteen, with blanks for those nobody has found.
  book() {
    const box = el('div', 'items book'), all = Array.from({ length: Book.COUNT }, (_, i) => Book.about(i + 1)), have = all.filter(b => Book.seen[b.legend]).length;
    for (const [title, slot] of [['Armor', 'armor'], ['Weapons', 'weapon']]) {
      box.append(el('h3', '', title));
      for (const it of all.filter(b => b.slot === slot)) {
        const known = Book.seen[it.legend], t = el('span', 'tile');
        if (known) t.innerHTML = Avatar.piece(it); else t.textContent = '?';
        const b = el(known ? 'button' : 'div', 'item' + (known ? '' : ' blank'), t, el('span', '', known ? it.name : 'Never found', el('small', '', it.what)));
        if (known) b.onclick = () => this.legend(it);
        box.append(b);
      }
    }
    this.show('book', 'The book of legends', box, el('footer', 'note', el('span', 'dim', `${have} of ${Book.COUNT} found`)), 'tall');
  },
  legend(it) {
    const art = el('div', 'arch art'), known = Book.seen[it.legend], before = Book.before(it.legend);
    art.innerHTML = Avatar.piece(it);
    this.show('legend', it.name, el('div', 'detail', art, el('div', 'text', el('p', '', it.told), el('p', 'legendary', it.plain), before ? el('p', 'dim', before) : null, el('p', 'dim', `You have found it ${known.times === 1 ? 'once' : known.times + ' times'}${known.depth ? `, last on depth ${known.depth}` : ''}.`))), null, 'tall');
  },

  lives() {
    const box = el('div', 'lives');
    if (!Lives.list.length) box.append(el('p', 'dim', 'No one has died here yet.'));
    const counted = Lives.list.filter(l => l.tally), best = (name, of, list = counted) => { const n = Math.max(0, ...list.map(of)); return n ? `${name} ${n.toLocaleString()}` : ''; };
    if (counted.length > 1) box.append(el('p', 'records', [best('deepest', l => l.depth || 0, Lives.list), best('most gold', l => l.gold || 0, Lives.list), best('most turns', l => l.turns || 0, Lives.list), best('most kills', l => l.tally[10]), best('most sneak attacks', l => l.tally[11]), best('hardest blow', l => l.tally[17])].filter(Boolean).join(' \u00b7 ')));
    for (const l of Lives.list) {
      const when = new Date(l.time), bits = [l.depth ? `Depth ${l.depth}` : '', l.turns ? `${l.turns.toLocaleString()} turns` : '', l.gold ? `${l.gold.toLocaleString()} gold` : '', when.toLocaleDateString(undefined, { day: 'numeric', month: 'short', year: 'numeric' })];
      const e = el('div', 'life' + (l.won ? ' won' : ''), el('p', '', el('b', '', l.how)), el('p', 'dim', bits.filter(Boolean).join(' · ')));
      if (l.end) e.append(el('p', 'end', l.end));
      const brief = tallied(l.tally), full = tallied(l.tally, true), up = t => t[0].toUpperCase() + t.slice(1);
      if (brief) { const c = el('p', 'dim count', up(brief)); let open = false; e.append(c); if (full !== brief) e.onclick = () => { open = !open; c.textContent = up(open ? full : brief); }; }
      if (l.gear.length) e.append(el('p', 'dim', 'Carrying ' + l.gear.map(g => bare(g).replace(/\s*[<[][^>\]]*[>\]]\??/g, '')).join(', ')));
      if (l.story && l.story.length) e.append(el('ul', '', ...l.story.map(t => el('li', '', t))));
      box.append(e);
    }
    this.show('lives', 'Past lives', box, null, 'tall');
  },

  menu() {
    const box = el('div', 'menu');
    const add = (title, note, run, cls = '') => { const b = el('button', cls, el('b', '', title), note ? el('span', '', note) : null); b.onclick = () => { this.hide(); run(); }; box.append(b); };
    const key = k => () => Input.key(k.charCodeAt(0), UI.PLAY);
    add('Rest until better', 'Until you are healed or something comes', key('Z'));
    add('Throw again', 'The same thing at the same enemy', key('T'));
    add('Discoveries', 'Every kind of item, and what you know of it', key('D'));
    add('Book of legends', 'The famous things, and which of them you have held', () => this.book());
    add('Past messages', 'Everything that has happened', key('M'));
    add('Feats', 'What this run could be remembered for', key('F'));
    add('Visibility', 'Show on the map how far away you can be noticed', key(']'));
    add(Sound.on ? 'Sound: on' : 'Sound: off', Sound.on ? 'Tap to play in silence' : 'Tap to hear the dungeon', () => Sound.toggle());
    if (Sound.on) add(Ambience.on ? 'Cave sounds: on' : 'Cave sounds: off', 'Drips, creeks, fire and moving air', () => Ambience.toggle());
    add('About Lethe', 'How to play, credits and license', () => $('about').showModal());
    add('Dungeon seed', 'The number this dungeon grew from', key('~'));
    add('Give up this run', 'Death is final, and so is this', key('Q'), 'grave');
    this.show('menu', 'Menu', box, null, 'tall');
  }
};
const ORDER = ['Weapons', 'Armor', 'Food', 'Potions', 'Scrolls', 'Staffs and wands', 'Cloaks', 'Rings', 'Amulets', 'Charms', 'Treasures'];
// A window can open while the thumb that opened it is still down. When that thumb lifts, the browser calls it a tap on
// whatever lies there now: the window's edge, which would close it, or one of its answers. Only a tap that began on it counts,
// and a question is not answered in its first moment, by a thumb that was still walking.
// The end of a life stays for a second at least, and until the tapping pauses; and then only its button or its cross will do.
let lastDown = 0, downBefore = 0;
document.addEventListener('pointerdown', e => { downBefore = lastDown; lastDown = e.timeStamp; }, true);      // when it was pressed, however late we hear of it
const tooSoon = () => {
  if (Sheet.open === 'grave') return lastDown < Sheet.since + 1000 || lastDown - downBefore < 400;
  return lastDown < Sheet.since + (Sheet.open === 'ask' ? 400 : 0);
};
$('sheet').addEventListener('click', e => { if (e.detail && (tooSoon() || Sheet.open === 'grave' && e.target === $('sheet'))) { e.stopPropagation(); e.preventDefault(); } }, true);
$('sheet').addEventListener('click', e => { if (e.target === $('sheet')) Sheet.back(); });

/* ---------- Throwing and zapping straight from a look ---------- */

const Shot = {
  last: '',
  start() { try { this.last = localStorage.getItem('lethe-shot') || ''; } catch {} },
  title: s => bare(s.name).replace(/\s*[<[(].*$/, '').replace(/^[+-]\d+ /, ''),
  // The last thing used if there is any left, else plain throwing weapons, then staffs.
  best() {
    const all = Side.data ? Side.data.shots.filter(s => s.charges !== 0) : [];
    const ready = all.find(s => this.title(s) === this.last);
    return ready || all.find(s => s.weapon) || all.find(s => s.way === 'zap') || null;
  },
  update() {
    const b = $('shoot'), l = Side.look, s = l && l.creature && l.creature.enemy && l.creature.mood !== 'caged' ? this.best() : null;
    b.hidden = !s;
    if (!s) return;
    const why = l.shot === 'far' ? 'too far to throw' : l.shot === 'blocked' ? 'something in the way' : '';
    const key = [s.letter, s.count, s.charges, why].join();
    b.classList.toggle('no', !!why);
    if (key === this.shown) return;
    this.shown = key;
    const count = s.way === 'zap' ? (s.charges > 0 ? s.charges : '') : s.count > 1 ? s.count : '';
    b.replaceChildren(Sprite.draw(s.glyph, s.color, 30), el('span', '', `${s.way === 'zap' ? 'Zap' : 'Throw'} ${this.title(s)}${count ? ` (${count})` : ''}`, why ? el('small', '', why) : null));
  },
  fire(s = this.best()) {
    const l = Side.look;
    if (!s || !l || game.context !== UI.PLAY) return;
    this.last = this.title(s);
    try { localStorage.setItem('lethe-shot', this.last); } catch {}
    const cell = [l.x + MAP.x, l.y + MAP.y];
    Input.key((s.way === 'zap' ? 'a' : 't').charCodeAt(0), UI.PLAY);
    Input.key(s.letter, UI.DIALOG);
    Input.tap(cell, UI.TARGET);
    Input.key(ENTER, UI.TARGET);
  },
  choose() {
    const box = el('div', 'items');
    for (const s of Side.data.shots) {
      const b = el('button', 'item', el('span', 'tile', Sprite.draw(s.glyph, s.color, 34)), el('span', '', `${s.way === 'zap' ? 'Zap' : 'Throw'} ${bare(s.name)}${s.count > 1 ? ` (${s.count})` : ''}`));
      b.disabled = s.charges === 0;
      b.onclick = () => { Sheet.hide(); this.fire(s); };
      box.append(b);
    }
    const other = el('button', 'item', el('span', 'tile', '…'), el('span', '', 'Throw something else'));
    other.onclick = () => { Sheet.hide(); Input.key(116, UI.PLAY); };
    box.append(other);
    Sheet.show('shots', 'Throw or zap', box, null, 'small');
  }
};
{ // A tap shoots; holding the button offers everything else.
  const b = $('shoot');
  let timer = 0, held = false;
  b.addEventListener('pointerdown', () => { held = false; timer = setTimeout(() => { held = true; Shot.choose(); }, 420); });
  for (const t of ['pointerup', 'pointerleave', 'pointercancel']) b.addEventListener(t, () => clearTimeout(timer));
  b.addEventListener('contextmenu', e => e.preventDefault());
  b.addEventListener('click', () => { if (!held) { if (b.classList.contains('no')) Shot.choose(); else Shot.fire(); } held = false; });
}
for (const b of document.querySelectorAll('[data-icon]')) b.insertAdjacentHTML('afterbegin', icon(b.dataset.icon));
