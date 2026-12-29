// The words around the map: the sidebar, the few lines over the map, and the full reading page.
// Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
'use strict';

const el = (tag, cls, ...kids) => { const e = document.createElement(tag); if (cls) e.className = cls; e.append(...kids.filter(k => k != null)); return e; };
const plural = (n, one) => `${n} ${one}${n === 1 ? '' : 's'}`;

// Brogue marks colors inside its text with a code and three numbers. Returns paragraphs of [{ text, color }].
function paragraphs(text) {
  const out = [[]];
  let color = null;
  const add = t => { if (t) out[out.length - 1].push({ text: t, color }); };
  for (let i = 0, from = 0; i <= text.length; i++) {
    const c = text.charCodeAt(i);
    if (i === text.length) add(text.slice(from));
    else if (c === 25) {
      add(text.slice(from, i));
      const v = [1, 2, 3].map(k => Math.round(clamp(text.charCodeAt(i + k) - 25, 0, 100) * 2.55));
      color = v.every(n => n > 250) ? null : `rgb(${v})`;
      i += 3; from = i + 1;
    } else if (c === 10) { add(text.slice(from, i)); out.push([]); from = i + 1; }
  }
  return out.map(p => {
    if (p.length) { p[0].text = p[0].text.trimStart(); p[p.length - 1].text = p[p.length - 1].text.trimEnd(); }
    return p.filter(r => r.text);
  }).filter(p => p.some(r => r.text.trim()));
}
const plain = p => p.map(r => r.text).join('').trim();
const paint = (tag, p) => el(tag, '', ...p.map(r => { const s = el('span', '', r.text); if (r.color) s.style.color = r.color; return s; }));

/* ---------- What the player is looking at, boiled down ---------- */

function understand(look, data) {
  const all = paragraphs(look.text), c = look.kind === 'creature' && data.creatures.find(m => m.x === look.x && m.y === look.y);
  if (look.kind === 'item') all.shift();                                     // its first line only repeats the name
  const facts = [], story = [];
  for (const p of all) {
    const t = plain(p);
    let m;
    if ((m = /has an? (\d+)% chance to hit you, typically hits for (\d+)%.*?in (\d+) hit/.exec(t))) facts.push({ cls: 'bad', text: `Hits you ${m[1]}% of the time and could kill you in ${plural(+m[3], 'hit')}` });
    else if ((m = /has an? (\d+)% chance to poison you.*?poison you in (\d+) hit/.exec(t))) facts.push({ cls: 'bad', text: `Poisons you ${m[1]}% of the time, fatally in ${plural(+m[2], 'hit')} at worst` });
    else if ((m = /You have an? (\d+)% chance to hit.*?in (\d+) hit/.exec(t))) facts.push({ cls: 'good', text: `You hit ${m[1]}% of the time and could kill in ${plural(+m[2], 'hit')}` });
    else if (c && /no direct damage|immune to your attacks|slay .* in one stroke|renders you immune|writhes helplessly|hits for \d+-\d+ damage/.test(t)) facts.push({ cls: '', text: t });
    else { story.push(p); continue; }
    if (c && !c.enemy) facts.pop(); else facts[facts.length - 1].full = p;        // how a friend might kill you is not worth knowing
  }
  return { ...look, creature: c || null, facts, story, all };
}

/* ---------- The sidebar ---------- */

const Side = {
  data: null, look: null, shown: '',

  report(data) {
    this.notice(data);
    this.data = data;
    Fx.pointed = data.you.arms;
    this.look = data.look ? understand(data.look, data) : null;
    if (!this.look && Page.shown && !Page.told) Page.close();
  },

  // Things worth a sound that the report shows better than the game says.
  notice(data) {
    const old = this.data, hp = game.maxHp ? game.hp / game.maxHp : 1;
    if (!old || old.depth !== data.depth) { this.wasLow = hp <= 0.34; return; }
    const hunting = d => d.creatures.filter(c => c.enemy && !c.minor && c.mood === 'hunting');
    const now = hunting(data), before = hunting(old).length;
    if (now.length > before) {
      const was = new Set(hunting(old).map(c => c.name + c.maxHp));
      for (const c of now.filter(c => !was.has(c.name + c.maxHp)).slice(0, 3)) Fx.alarm(c.x, c.y);
      Sound.play('notice');
    }
    if (hp <= 0.34 && !this.wasLow && hp > 0) Sound.play('low');
    this.wasLow = hp <= 0.34;
  },

  // Rebuilt only when something in it has changed.
  update() {
    const d = this.data, visible = !View.page && d && (View.wide || View.drawer);
    document.body.classList.toggle('reading', !!(this.look && !View.page && Controls.context === UI.PLAY));
    if (d && !View.wide) {
      const some = [...(d.you.hunger ? [{ name: d.you.hunger, kind: 'bad' }] : []), ...d.you.states].slice(0, 2);
      $('stripStates').replaceChildren(...some.map(s => el('span', s.kind, s.name)));
    }
    if (!visible) return;
    const stub = this.look && View.wide && game.context !== UI.DIALOG ? this.look : null;
    const key = JSON.stringify([d.you, d.gear, d.creatures, d.things, stub && [stub.x, stub.y, stub.text], game.hp, game.maxHp, game.food, game.depth, game.cursorX, game.cursorY, View.W, View.H, View.drawer]);
    if (key === this.shown) return;
    this.shown = key;
    const side = $('side');
    side.replaceChildren(stub ? this.stub(stub) : this.avatar(d), this.vitals(d), this.stats(d), this.states(d.you.states, d.you.hunger));
    this.others(side, d);
  },

  avatar(d) {
    const gear = el('div', 'gear', el('span', 'depth', 'Depth ', el('b', '', String(game.depth))));
    if (d.you.gold) gear.append(el('span', 'coin', d.you.gold + ' gold'));
    const slot = (label, g, none) => {
      const b = el(g ? 'button' : 'div', 'slot' + (g && g.cursed ? ' bad' : ''), el('small', '', label), el('span', g ? '' : none === 'Unarmed' ? 'bad' : 'dim', g ? bare(g.name).replace(/\s*[<[][^>\]]*[>\]]\??/g, '') : none), marks(g));
      if (g) { const l = Avatar.glow(g, g.slot === 'weapon' ? Avatar.W_RUNE : Avatar.A_RUNE); if (l) b.style.setProperty('--glow', l.color); b.onclick = () => { if (game.context === UI.PLAY) Sheet.item(g.letter); }; }
      gear.append(b);
    };
    slot('In hand', d.gear.find(g => g.slot === 'weapon'), 'Unarmed');
    slot('Worn', d.gear.find(g => g.slot === 'armor'), 'No armor');
    // The small things: a line each, by what they do.
    const small = d.gear.filter(g => !['weapon', 'armor'].includes(g.slot)), box = el('div', 'small');
    for (const g of small) {
      const b = el('button', 'slot tiny' + (g.slot === 'ring' ? '' : ' whole') + (g.cursed ? ' bad' : ''), el('span', '', bare(g.name).replace(/\s*[<[][^>\]]*[>\]]\??/g, '').replace(/ring of /, '').replace(/ ring$/, '')));
      b.onclick = () => { if (game.context === UI.PLAY) Sheet.item(g.letter); };
      box.append(b);
    }
    if (small.length) gear.append(box);
    if (small.length > 3) gear.classList.add('tight');
    const arch = el('div', 'arch figure');
    arch.append(Avatar.draw(d.you, d.gear, game.maxHp ? game.hp / game.maxHp : 1));
    arch.setAttribute('role', 'button'); arch.setAttribute('aria-label', 'You: tap what you wear or hold');
    arch.onclick = e => this.touch(e, d);
    return el('section', 'top', arch, gear);
  },

  // Tapping the figure: a piece opens that piece, an empty place what could go there, anywhere else the whole pack.
  touch(e, d) {
    if (game.context !== UI.PLAY || View.page) return;
    const box = e.currentTarget.getBoundingClientRect(), k = Math.max(box.width / 500, box.height / 722);
    const what = Avatar.hit(((e.clientX - box.left - box.width / 2) / k + 250) / 500, 1 - (box.bottom - e.clientY) / k / 722);
    const mine = d.gear.filter(g => g.slot === what);
    if (what) Avatar.press(what);
    setTimeout(() => { if (game.context === UI.PLAY && !View.page) mine.length === 1 ? Sheet.item(mine[0].letter) : Sheet.pack(what); }, what ? 130 : 0);
  },

  stub(look) {
    const b = el('button', 'more', 'More');
    b.dataset.do = 'read';
    const first = look.story[0] ? paint('p', look.story[0]) : el('p', '', '');
    const s = el('section', 'top stub', el('div', 'arch small', Sprite.draw(look.glyph, look.color, 62)), el('h2', '', look.name), first, b);
    s.dataset.do = 'read';
    return s;
  },

  vitals(d) {
    const bar = (cls, part, text) => { const i = el('i'); i.style.width = clamp(part, 0, 1) * 100 + '%'; return el('div', 'bar ' + cls, i, el('span', '', text)); };
    const hp = game.maxHp ? game.hp / game.maxHp : 0;
    // What the Debtor's Harness is still going to take: the dark end of what you have.
    const owed = b => { if (d.you.debt) { const o = el('i', 'owed'), part = Math.min(1, d.you.debt / Math.max(1, game.hp)); o.style.left = hp * (1 - part) * 100 + '%'; o.style.width = hp * part * 100 + '%'; b.insertBefore(o, b.lastChild); } return b; };
    return el('section', 'vitals',
      owed(bar('hp' + (hp <= 0.34 ? ' low' : ''), hp, `Health ${Math.max(0, game.hp)} / ${game.maxHp}${d.you.debt ? `, owing ${d.you.debt}` : ''}`)),
      bar('food' + (d.you.hunger ? ' low' : ''), game.food / game.maxFood, d.you.hunger || 'Food ' + Math.round(100 * game.food / game.maxFood) + '%'));
  },

  stats(d) {
    const y = d.you, one = (name, value, cls) => { const e = el('div', cls || '', el('b', '', String(value)), el('span', '', name)); e.insertAdjacentHTML('afterbegin', icon(name.toLowerCase())); return e; };
    return el('section', 'stats', one('Strength', y.strength, y.weak ? 'bad' : ''), one('Armor', y.armor + (y.armorKnown ? '' : '?')), one('Visibility', y.stealth, y.stealth <= 8 ? 'good' : y.stealth > 15 ? 'bad' : ''));
  },

  states(list) {
    const s = el('section', 'states');
    for (const x of list) {
      const i = el('i'), t = el('span', 'tag ' + x.kind, i, el('span', '', x.name));
      i.style.width = clamp(x.left / Math.max(1, x.of), 0, 1) * 100 + '%';
      s.append(t);
    }
    return s;
  },

  // Everyone in sight, most pressing first; then, only if there is room to spare, what is lying around.
  others(side, d) {
    const far = m => Math.max(Math.abs(m.x - game.x), Math.abs(m.y - game.y)), rank = m => (m.enemy || m.stranger ? (m.mood === 'asleep' ? 100 : 0) : 200) + far(m);
    const list = [...d.creatures].filter(c => !c.minor).sort((a, b) => rank(a) - rank(b));
    // Conjured blades and their like share one row, just after whoever is nearest.
    for (const name of new Set(d.creatures.filter(c => c.minor).map(c => c.name))) {
      const all = d.creatures.filter(c => c.minor && c.name === name).sort((a, b) => far(a) - far(b)), sum = k => all.reduce((n, c) => n + c[k], 0);
      list.splice(Math.min(1, list.length), 0, { ...all[0], name: all.length > 1 ? `${name}s ×${all.length}` : name, hp: sum('hp'), maxHp: sum('maxHp'), mood: all[0].enemy ? '' : 'ally', states: [] });
    }
    const foes = el('section', 'foes');
    side.append(foes);
    const room = () => side.clientHeight - parseFloat(getComputedStyle(side).paddingBottom) - foes.offsetTop, ROW = 50, LINE = 25;
    let fit = View.wide ? Math.max(1, Math.floor(room() / ROW)) : list.length;      // the folded drawer scrolls instead
    if (list.length > fit) fit = Math.max(1, Math.floor((room() - LINE) / ROW));
    for (const m of list.slice(0, fit)) {
      const i = el('i'), b = el('button', 'foe' + (m.enemy || m.stranger ? '' : ' friend') + (m.grudge ? ' grudge' : '') + (m.x === game.cursorX && m.y === game.cursorY ? ' chosen' : ''));
      i.style.width = m.maxHp ? clamp(m.hp / m.maxHp, 0, 1) * 100 + '%' : '100%';
      const moods = [m.grudge ? 'after you' : m.mood, m.trait, m.mutation, ...m.states.map(s => s.name.toLowerCase())].filter(Boolean).join(', ');
      b.append(Sprite.draw(m.glyph, m.color, 34), el('span', 'who', el('span', 'name', m.name, !m.enemy && !m.stranger && m.mood !== 'captive' ? el('i', 'heart', '♥') : null), el('span', 'mood', moods)), el('span', 'life', i));
      b.onclick = () => this.lookAt(m);
      foes.append(b);
    }
    if (list.length > fit) foes.append(el('p', 'extra', `+${list.length - fit} more`));

    const spare = View.wide ? Math.floor((side.clientHeight - 10 - (foes.offsetTop + foes.offsetHeight)) / LINE) - 2 : 8;
    const things = [...d.things].sort((a, b) => (a.kind === 'item' ? 0 : 100) + far(a) - (b.kind === 'item' ? 0 : 100) - far(b));
    if (spare < 1 || !things.length) return;
    const also = el('section', 'also', el('p', 'extra', 'Also here'));
    for (const t of things.slice(0, Math.min(spare, 8))) {
      const b = el('button', '', t.name.replace(/\x19.../g, ''));
      b.onclick = () => this.lookAt(t);
      also.append(b);
    }
    side.append(also);
  },

  lookAt(t) {
    if (Controls.context !== UI.PLAY && Controls.context !== UI.TARGET) return;
    if (game.cursorX === t.x && game.cursorY === t.y) { if (this.look) Page.open(); return; }    // a second tap would mean "go there"
    Input.tap([t.x + MAP.x, t.y + MAP.y]);
    if (!View.wide) View.drawer = false;
    const o = View.mapOrigin(), s = View.square(), m = View.mapArea, x = o.x + (t.x + 0.5) * s.w, y = o.y + (t.y + 0.5) * s.h;
    if (x < m.x + 20 || y < m.y + 110 || x > m.x + m.w - 20 || y > m.y + m.h - 40) { View.pan = { x: t.x + 0.5, y: t.y + 0.5 }; View.request(); }
  }
};

/* ---------- Four lines over the map ---------- */

const Words = {
  shown: '', log: '', since: 0,

  // One row of the grid as [{ text, color }], runs of one color together.
  read(row, from, to) {
    const runs = [];
    for (let x = from; x < to; x++) {
      const i = (row * COLS + x) * 8, c = View.cells, g = c[i + 3] + 256 * c[i + 7];
      const ch = g >= 32 && g < 127 ? String.fromCharCode(g) : g ? '•' : ' ';
      const color = `rgb(${c[i]},${c[i + 1]},${c[i + 2]})`, last = runs[runs.length - 1];
      if (last && (last.color === color || ch === ' ')) last.text += ch; else runs.push({ text: ch, color });
    }
    if (runs.length) runs[runs.length - 1].text = runs[runs.length - 1].text.trimEnd();
    for (const r of runs) r.text = r.text.replace(/ ?\(<hjklyubn>[^)]*\)| ?\(press 'i' to view your inventory\)/, '');       // advice for keyboards
    return runs.filter(r => r.text);
  },

  update() {
    let lines = [];
    if (!View.page) {
      for (let r = 0; r < MAP.y; r++) lines.push(this.read(r, MAP.x, COLS));
      // The "--MORE--" sign becomes the button that says so.
      const last = lines[lines.length - 1], more = plain(last).indexOf('--MORE--');
      if (more >= 0) { let n = 0; for (const r of last) { r.text = r.text.slice(0, Math.max(0, more - n)); n += r.text.length; } }
      // Old news leaves the map after a few steps.
      const log = lines.map(plain).join('\n');
      if (log !== this.log || game.turn < this.since) { this.log = log; this.since = game.turn; }
      if (game.turn - this.since > 8 && game.context !== UI.ACK) lines = [];
    }
    const look = !View.page && Controls.context === UI.PLAY && Side.look;
    const box = [];
    if (look) {
      const c = look.creature, who = el('p', 'seen');
      who.append(el('b', '', look.name), c ? [c.mood, c.trait, c.mutation, ...c.states.map(s => s.name.toLowerCase())].filter(Boolean).map(s => ', ' + s).join('') : '');
      if (look.sneak) who.append(el('em', 'sneak', ` Unaware: strike first for ${look.sneak}× damage${look.fatal ? ', enough to kill' : ''}${look.sneak > 3 ? ', or throw for 3×' : ''}`));
      box.push(who, ...look.facts.slice(0, 2).map(f => el('p', f.cls, f.text)));
      if (!c) { const p = this.read(ROWS - 2, MAP.x, COLS); if (p.length) box.splice(0, 1, paint('p', p)); }
      if (!View.wide) { const b = el('button', 'more', 'More'); b.dataset.do = 'read'; box.push(b); }
    } else if (!View.page) {
      box.push(...lines.filter(l => plain(l)).map(l => paint('p', l)));
      const seen = this.read(ROWS - 2, MAP.x, COLS);
      if (seen.length && plain(seen)) { const p = paint('p', seen); p.classList.add('seen'); box.push(p); }
    }
    const key = box.map(b => b.outerHTML).join('');
    const w = $('words');
    if (key === this.shown && w.clientWidth === this.width) return;
    this.shown = key; this.width = w.clientWidth;
    w.replaceChildren(...box);
    w.classList.toggle('empty', !box.length);
    // Never more than four lines: the oldest go first.
    const max = 4 * parseFloat(getComputedStyle(w).lineHeight) + 24;
    while (w.childElementCount > 1 && w.offsetHeight > max && !look) w.firstElementChild.remove();
  }
};

/* ---------- The reading page ---------- */

const Page = {
  shown: false,
  picture(what, size) {
    if (!what.legend) return Sprite.draw(what.glyph, what.color, size);
    const box = el('span', 'legendArt'); box.innerHTML = Avatar.piece(what); return box;
  },

  // `what` is { name, glyph, color, facts: [{ cls, text }], story: [paragraphs] }. Anything worth reading can use it.
  open(what = Side.look) {
    if (!what || this.shown) return;
    const c = what.creature, head = el('header', '', el('div', 'arch small' + (what.legend ? ' art' : ''), Page.picture(what, 92)), el('div', '', el('h1', '', what.name)));
    if (c) head.lastChild.append(el('p', 'dim', [c.mood, c.trait, c.mutation, ...c.states.map(s => s.name.toLowerCase()), c.maxHp ? `health ${c.hp} of ${c.maxHp}` : ''].filter(Boolean).join(', ')));
    const body = el('article', '', head, ...what.story.slice(0, 1).map(p => paint('p', p)));
    if (what.facts.length) body.append(el('div', 'facts', ...what.facts.map(f => { const p = f.full ? paint('p', f.full) : el('p', '', f.text); p.className = f.cls; return p; })));
    body.append(...what.story.slice(1).map(p => paint('p', p)));
    if (what.told) body.append(el('p', 'goOn', 'Tap to go on'));
    $('page').replaceChildren(body);
    $('page').scrollTop = 0;
    $('page').style.setProperty('--from', View.wide ? `inset(0 ${View.W - View.side}px ${View.H - 240}px 0)` : `inset(36px 0 ${View.H - 160}px 0)`);
    document.body.classList.add('paged');
    this.shown = true; this.told = !!what.told;
    // One that opened by itself, perhaps under a thumb already coming down, stays for at least a second.
    this.since = this.told ? performance.now() : -1e9;
    $('page').classList.toggle('held', this.told); clearTimeout(this.timer);
    if (this.told) this.timer = setTimeout(() => $('page').classList.remove('held'), 1000);
  },
  // By the player. A thumb that was hammering at the arrows has to pause first, or the first tap after the second would do it.
  dismiss() {
    const now = performance.now(), paused = now - (this.tapped || -1e9) >= 400;
    this.tapped = now;
    if (now - this.since >= 1000 && (paused || !this.told)) this.close();
  },
  close() { document.body.classList.remove('paged'); this.shown = false; canvas.focus({ preventScroll: true }); }
};
$('page').addEventListener('click', () => Page.dismiss());
