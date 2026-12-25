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

## Round 8, v0.12 (done)
- [x] A save holds only whole turns, so it can no longer be cut in the middle of one. Half turns in saves already made are repaired when loaded.
- [x] White means well made, color means magic: a plain plus gleams white on the piece itself, with a glint now and then; only runes burn. Reflection is icy blue, multiplicity violet-pink.
- [x] The figure fades with the stealth number: solid at 7 and up, a third gone at 1.
- [x] Enchanting is remembered: when and how often in the item's history, a small white mark for each scroll in the pack and the boxes.
- [x] "Forget, and begin again".

## Round 9, v0.13 (done, new runs only)
- [x] Wands can be used on yourself: tap yourself, and it asks once. Always identifies the wand. Polymorph ends the run: "You live out your new life as a ..."
- [x] You always make a little noise: walking 15, resting or dark 8, very dark 4.
- [x] Rune of silence for armor: lowers the stealth range by the armor's plus. Known as soon as you wear it. Deep blue aura.
- [x] Doors are heard: a third of the opener's stealth number, through walls. What is awake comes to look, sleepers wake one time in three; a monster's door near you creaks.
- [x] Shattering and tunneling open a chest instead of destroying it.
- [x] The last page mentions it when most of a run's scrolls of enchanting went into one thing.
- [x] Bug: automatic walking into something solid was replayed as a knock on the wall, which could break a save. Fixed for runs already begun too.
- [x] Bug: being interrupted while picking a lock was replayed as one turn too many, which could also break a save. Fixed for runs already begun too.

## Round 10, v0.14 (done)
- [x] Every known rune has an aura you can plainly see, whatever its plus; +8 still stands well above it.
- [x] A small pink heart on every ally's tile and beside their name, only while they are a friend. Fainter on conjured helpers.
- [x] Scroll of sanctuary: the full 3 by 3, whatever stands there is put outside, and it all goes out when you attack from inside or step off.
- [x] Key room: an old rope holds a weight that holds a cage down. Nothing names it or explains it.
- [x] Key room: one lever, the key beside it, and five cells with somebody in each.
- [x] Three times in four, a scroll in the writing room and a mango in the garden. The mango comes on top of the rationing.
- [x] Grass and dry grass are called that.
- [x] Old engines are gone: a change of rules ends an old run, and the page says so once.
- [x] "Forget, and begin again..."
- [ ] After playing: whether the five in the cells are a lot, or too much. How often both rooms turn up (now about one full dungeon in four has each, so they are rare to test).

## Round 11, v0.15 (done)
- [x] Chests (Arthur): picking is a roll against your own quiet hands: ring of stealth, rune of silence, heavy armor; not light or resting. 25% a try with nothing special, 75% at +5, between 5% and 90%. A failure slips, bites or jams, a third each; you can try again until it jams. A jammed one can only be smashed.
- [x] Smashing is loud, and each thing inside may break: 15%, potions 35%.
- [x] Three makes: a wooden box (easier, few traps), the iron chest, a fine chest (harder, always trapped, the best things of the level inside; from level 3).
- [x] Staffs on yourself. Healing, haste and protection take every charge at once (Claude's choice of price). The others do to you what they do to anybody.
- [x] Eight foods. A find is always worth about a ration, so small ones come by the handful. Measured on 40 dungeons: 9.5 finds and 9.2 rations' worth, the same as before.
- [x] Scroll of bounty: one to three things to eat, counted in the rationing.
- [ ] After playing: the list of foods is Claude's, for Arthur to change. Whether picking feels right at 25%.

## Still open

## Soon: the uniques
Arthur, 25 December: before the endgame and separate from it. The details are in [IDEAS.md](IDEAS.md).
- [ ] The uniques: one for each type of armor and weapon, all eighteen approved, announced as legends, remembered between runs, with a book in the menu. New runs only.
- [ ] While they are being tested they turn up far more often than they should. One number sets it; it goes back to about 0.7 for a full run, never more than 2, once each has been tried at least a little.

## Last: the endgame
Arthur, 25 December: no rush, and it may still need more discussion and balancing. Anything new on this list goes in front of it.
- [ ] The endgame: the crossing on level 25 and the ferryman's price; the far side, 26 to 30; its monsters; the Amulet on 30, three bosses, the stolen food and the climb out; more cursed and more powerful gear beyond the river. Released together. New runs only.

Ideas that are not decided yet live in [IDEAS.md](IDEAS.md). They move here only when Arthur says so.
