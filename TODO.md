# Lethe: what comes next

Nothing here is built until Arthur says "go". "Go" means the next round; "go through round 3" means all of them up to that one.
Each round is tested at both Duo sizes and uploaded on its own, so a problem in one never holds up another.

Rules for every round: a run in progress must survive the update; add sideways, not upward (new ways to play, not bigger numbers);
no levels or experience; the game must be fully playable muted, on a phone, with one thumb.
Everything applies to everything, whenever it is possible, makes sense and is not undue work (Arthur). A new thing should use the numbers and systems that already exist before it gets a rule of its own.

## Round 1, v0.6: fighting feels right (done)
- [x] Throw button beside Go when looking at an enemy: "Throw dart (15)". Remembers the last choice; hold to pick another.
- [x] Same button for staffs and wands. Says why when it can't work (too far, blocked).
- [x] Throwing the weapon in your hand asks first: "You'll be unarmed."
- [x] Thrown things glide, turned the way they fly; targets flash and flinch; misses skid past.
- [x] Generated sounds: throw, hit, miss, being hit, kill. Short, dry, slightly varied.
- [x] Warning sounds: noticed by something, low health, trap. Never the only sign.
- [x] Then doors, water, pickups, stairs. Sound on/off in the menu. Check silent mode on the Duo.
- [x] Announce the sneak attack, rules unchanged (triple damage, five times with a dagger, never misses). Looking at an enemy that hasn't noticed you says "Unaware: your first blow does 5x damage"; landing it gets its own message, flash and sound.
- [x] Sidebar: one row for summoned blades ("Spectral blades x5"); "Unarmed" in red when no weapon is held.
- [x] Item window: remove Relabel; Call only on unidentified items.

## Round 2, v0.7: saves that cannot glitch (done)
- [x] Two alternating, checked copies. A failed load never deletes anything.
- [x] Death is recorded the moment it happens; closing the game cannot undo it.
- [x] A run finishes on the rules it began with, so later rounds never break it.
- [x] Title is New Game / Continue only. No Save, Load or "save recording" prompts.

## Round 3, v0.8: searching and hiding (done)
- [x] Search ramps over five turns (reach 3, 6, 9, 12, 15; certain within 3 on the 4th, 6 on the 5th). Same odds for doors, traps, levers.
- [x] Hold Search to keep going; stops when something turns up. A ring of light shows the reach. Searching is quiet, like resting.
- [x] Bumping a wall searches that spot, one turn, fresh taps only. Odds climb until certain.
- [x] Hints when a secret is near but missed ("It sounds hollow", "Something seems not right"...). Always true; silence proves nothing.
- [x] Sneak attacks count at range: thrown weapons do triple damage to anything that hasn't noticed you (today they get nothing). Never 5x, and they can still miss. The announcement covers the Throw button too.
- [x] Hide: needs cover, must be unseen, ends on moving; hunters come to where they lost you.

## Round 4, the avatar (done in v0.6, apart from the legendaries)
The map keeps its current look. The detail goes into the sidebar.
- [x] A large drawn figure in the arch, built in layers so it always shows what is really worn and held.
- [x] Each of the 6 armors and every weapon has its own drawing; rings show on the hand. No weapon: empty hands.
- [x] Enchanted armor and weapons glow, stronger with each plus: +1 a faint edge, +3 a clear sheen, +5 a steady glow, +8 and up it lights the arch. Runics glow in their own color. Only what the player already knows: unidentified items look plain, even if cursed; known cursed ones look wrong. Legendaries get their own art.
- [x] It reacts: hurt, poisoned, burning, hasted, hidden, shielded. Lit by the torchlight where you stand.
- [x] Tap a worn item to see it large, with its text and (later) its history.
- [ ] The first few legendaries: one of a kind, powerful with a cost, each with its own drawing on the avatar. Agree on them with Arthur first.
- [x] Show one armor and three weapons first, before drawing the rest.

## Round 5, v0.9: rooms with a purpose (done)
- [x] Secret rooms on about 4 levels in 10, never more than one: twice as often a story as a treasure, and nothing outside says which. Eight kinds of story, each put together from hand-written pieces in 64 ways, with a name. A treasure room counts as one of the level's usual treasure rooms, so there is not more treasure overall.
- [x] Choices with teeth: the honest dead (take one), the scales (leave as much as you take), the boatman's toll (10 health for good, for something fine), and the barred door with a voice behind it (some voices lie, and it can be told).
- [x] Several prisoners and one choice was already in Brogue (its kennels).
- [x] Chests on about 1 level in 3, holding what the level would have given anyway. Pick (8 quiet turns) or smash (loud, may break potions). Some are trapped, a few are alive, some belong to somebody. The description always holds a hint, and searching beside one finds the trap.
- [x] What comes out of a chest scatters.
- [x] Atmosphere: drips, creeks, fire, lava, moving air, louder when close.
- [x] Title music, made in the game out of four old-machine voices. Starts at the first touch, because browsers insist.
- [x] Checked by machine: thousands of generated levels, every room complete and reachable, and nothing else shut in behind it.

## Round 6, v0.10: the dungeon remembers (done)
- [x] Event memory, and a last page that tells the run: first the one line you would read aloud at dinner, then what it leaves out. Kept in Past lives.
- [x] Grudges: someone you left alive (or who robbed you) gets a name, helps itself to armor or a weapon you left behind, and finds you one to three levels down. One at a time, five at most in a run.
- [x] Weapons, armor, rings, staffs, wands and charms carry their past: where you found them, what they have killed or turned aside, who stole them, what you paid.
- [x] Companions: a name, a line of past and exactly one trait (coward, vengeful, loyal, hungry for glory, quiet, curious), hinted at in what the prisoner says and named once you have seen it. They grow by deeds, three steps at most. No requests, loot shares or moral objections.
- [x] Checked by machine: long random games compared turn by turn with their own replays, so that a saved run always comes back as it was.

## Round 7, v0.11: the painted figure (done)
- [x] A painted, torchlit figure in place of the drawn one: no armor, the 6 armors, the 12 weapons, darts and javelins, any of them together.
- [x] A moving aura, drawn by the game from the outline of the piece, its plus and its color; it lights him and the wall. Icy blue for plain enchantment, a color of its own for each rune, cursed sinks and drips in sickly green. Only what the player has learned.
- [x] Fades a third into the wall while hidden or invisible. Poison, fire, shield, haste, floating, darkness and low health show on him too.
- [x] Tap a piece to open it, an empty place for what fits there, anywhere else for the pack.
- [ ] After playing: aura speed, height and brightness, and what it costs the battery (one line of settings at the top of web/avatar.js).

## Still open
- [ ] Bug, cause found (waiting for "go"): a save taken during an animation inside a turn holds half a turn. The turn counter goes up at the start, the dice check is written at the end, and the save is not replaced until the next turn. Loading it fails with "Event type mismatch in RNG check"; the next launch falls back to the turn before, unless that one was cut short too. Fix: save only whole turns (picking a lock is several turns on one key), never the key of a question still open, and let the loader finish a half turn, which also repairs saves already made. No change to the dice, so it works in runs already begun. Test by cutting saves at every possible point.
- [ ] Bug: shattering (scroll or charm) and tunneling treat an unopened chest as a wall and destroy it, contents and all. They should open it instead. Changes the rules, so it only helps new runs.
- [ ] You always make a little noise: +1 to the stealth range, added after everything else (halving, armor, resting, hiding). Walking 15, resting or dark 8, very dark 4. Floors stay: 2 walking, 1 resting; invisible stays 1. The sidebar should call 8 good, as it does 7 now. New runs only.
- [ ] Rune of silence: a ninth good rune for armor. Lowers the stealth range by the armor's plus, one for one, like the ring of stealth, down to the same floors. It needs a color of its own for the aura. New runs only.
- [ ] White means well made, color means magic (Arthur). A plain plus gives a pure white gleam on the piece itself and never flames: a thin polished edge at +1 to +3; at +8 a clean gleam with a soft halo, a slow glint along the edges now and then, and a little light on the stones right behind. It tops out at about a third of what +8 shows in v0.11. Flames only for runes, in the rune's own color, small at a low plus and the full aura at +8. Cursed stays as it is. Reflection moves from white to icy blue, multiplicity from pale lilac to violet-pink; silence gets a color of its own. The boxes and item windows follow the same colors. Show a picture first: plain +3, plain +8, rune +3, rune +8. Screen only.
- [ ] An item remembers being enchanted (Arthur: the game may stay coy about the numbers, but there must be some sign of it). In its history: "You enchanted it on the third level, and again on the fourth." In the pack and the "In hand" and "Worn" boxes: a small white mark for each scroll. Numbers stay hidden as they are. The last page may mention it when most of a run's scrolls went into one thing. Runs already begun get it too, scrolls already read included, because a run is replayed from its start. Screen only.
- [ ] The button on the last page, "Back to the river", becomes "Forget, and begin again" (Arthur: it reinforces the theme). One button only, and it goes to the main menu as now. Must fit on one line on the folded screen. Screen only.
- [ ] The figure fades with the stealth number itself, not only while hidden or invisible: solid at 7 and up, about 15% at 4, 20% at 3, 28% at 2, a third at 1. Eases in and out over about half a second. Screen only, so it works in a run already begun.
- [ ] Wands can be used on yourself (Arthur: the old rule makes no sense and limits creativity). Aim as usual and tap yourself; pressing Go alone never counts, and it asks once: "Point it at yourself?" Doing so always identifies the wand. Teleportation: elsewhere on the level. Invisibility: 30 turns. Slowness: you are slow. Negation: strips the magic on you. Empowerment: +1 strength for good. Beckoning and domination: nothing, with a line of text. Plenty: nothing for now; a second you, once the eidolon exists.
  - Polymorph ends the run (Arthur): "You live out your new life as a <creature>." and the button "Forget, and begin again". Shown on the last page, above the story of the run. A random creature, any of them. Past lives says what you became, and where.
  - Staffs later: healing, haste and protection recharge, so on yourself they need a price.
  - New runs only.
- [ ] Doors make a noise when opened. It carries a third of the opener's stealth number, through walls and doors: 5 squares at the normal 15, 2 or 3 in the dark, less with a ring of stealth or the rune of silence, more in heavy armor. Whatever is awake in range comes to look at the door, curious and still unaware of you; sleepers wake one time in three and do the same. It works both ways: a monster opening a door near you, out of sight, is heard and told in text ("a door creaks, somewhere east"). Doors already open are silent. New runs only.
- [ ] More kinds of food, each filling you by a different amount. Thematic: things that could plausibly be found in a dungeon (an old piece of bread, not a burger). No more frequent than now, and the same nourishment overall. Brogue places food by nourishment owed, not by count, so small items would turn up more often unless large ones balance them. List of foods to be agreed with Arthur. New runs only.

## After the paper doll
Arthur, 25 December: these count as todo, but only after "Cooking the whole batch" is done. The details are in [IDEAS.md](IDEAS.md).
- [ ] The endgame: the crossing on level 25 and the ferryman's price; the far side, 26 to 30; its monsters; the Amulet on 30, three bosses, the stolen food and the climb out. Released together. New runs only.
- [ ] Hunger and items: varied food, scroll of bounty, more cursed and more powerful gear beyond the river. Hunger stays tight.
- [ ] The uniques: one for each type of armor and weapon, announced as legends, remembered between runs, with a book in the menu. The six armors are settled; the weapons are under review by Arthur.

Ideas that are not decided yet live in [IDEAS.md](IDEAS.md). They move here only when Arthur says so.
