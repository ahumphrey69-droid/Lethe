# Lethe: what comes next

Nothing here is built until Arthur says "go". "Go" means the next round; "go through round 3" means all of them up to that one.
Each round is tested at both Duo sizes and uploaded on its own, so a problem in one never holds up another.

Rules for every round: a run in progress must survive the update; add sideways, not upward (new ways to play, not bigger numbers);
no levels or experience; the game must be fully playable muted, on a phone, with one thumb.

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

## Still open
- [ ] Bug: shattering (scroll or charm) and tunneling treat an unopened chest as a wall and destroy it, contents and all. They should open it instead. Changes the rules, so it only helps new runs.
- [ ] Tappable figure in the sidebar. Armor, weapon or a ringed hand opens that item; an empty hand or bare body opens the pack showing only what fits there; anywhere else on the figure opens the whole pack. The piece touched glows briefly. Touch areas larger than the drawing, nearest piece wins. The "In hand" and "Worn" boxes stay. Screen only, so it works in a run already begun.
- [ ] Enchantment glow on the figure, turned up across the board. Plain enchantment glows blue (icy, brighter than the violet edge of the ordinary lighting) instead of gold. Each rune, weapon or armor, glows in a color of its own, no two alike and none that could be taken for the plain blue. Brightness follows the plus: visible at +1, a real glow at +2 and +3, wild at +8 (arch flooded with light, rays, arcs, light spilling onto the sidebar). Weapon and armor each on their own scale. Cursed stays sickly green. Shows only what the player has learned: no color before the rune is known. Fix the light cut off at the top of the arch at +8. Screen only.
- [ ] **Cooking the whole batch**: the painted paper doll, replacing the drawn one. About 4 hours in one go; Arthur will ask for it when he is busy or asleep. Until then we keep testing and changing it on the side. Look approved: second draft of the figure, stealth fade, glow mockups (all in `art/paperdoll`). Screen only, so a run in progress survives.
  - Figure: painted, torchlit, against the stone wall, full length, face vague and anonymous. Fix the pale patch at the collar and the striped sword; more light on the boots.
  - All 6 armors, plus none, and all 12 weapons, in one shared pose, each painted apart and combined by the game.
  - Aura: animated, slow, rising off the piece itself, drawn by the game from the piece's outline, its plus and its color. Weapon and armor separate. It lights him and the wall, and swells and dims with them. The figure himself stays still. Slower frame rate than the map; stops when hidden or when nothing glows. Dims as he fades. Check the battery on the Duo.
  - Aura fixes: leather stays brown at the middle strengths with the glow at its edges, full wash only from about +7; at +8 the flames peel off the whole blade, not only the hilt; cursed sinks and drips, dim and uneven; nothing brighter than both at +8 in the mockup.
  - Stealth fade: only when hidden or invisible, a third transparent at most.
  - Includes the tappable figure and the enchantment glow, both above.
- [ ] More kinds of food, each filling you by a different amount. Thematic: things that could plausibly be found in a dungeon (an old piece of bread, not a burger). No more frequent than now, and the same nourishment overall. Brogue places food by nourishment owed, not by count, so small items would turn up more often unless large ones balance them. List of foods to be agreed with Arthur. New runs only.

## After the paper doll
Arthur, 25 December: these count as todo, but only after "Cooking the whole batch" is done. The details are in [IDEAS.md](IDEAS.md).
- [ ] The endgame: the crossing on level 25 and the ferryman's price; the far side, 26 to 30; its monsters; the Amulet on 30, three bosses, the stolen food and the climb out. Released together. New runs only.
- [ ] Hunger and items: varied food, scroll of bounty, more cursed and more powerful gear beyond the river. Hunger stays tight.
- [ ] The uniques: one for each type of armor and weapon, announced as legends, remembered between runs, with a book in the menu. The six armors are settled; the weapons are under review by Arthur.

Ideas that are not decided yet live in [IDEAS.md](IDEAS.md). They move here only when Arthur says so.
