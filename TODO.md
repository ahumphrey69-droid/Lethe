# Lethe: what comes next

Nothing here is built until Arthur says "go". "Go" means the next round; "go through round 3" means all of them up to that one.
Each round is tested at both Duo sizes and uploaded on its own, so a problem in one never holds up another.

Rules for every round: a run in progress must survive the update; add sideways, not upward (new ways to play, not bigger numbers);
no levels or experience; the game must be fully playable muted, on a phone, with one thumb.
Everything applies to everything, whenever it is possible, makes sense and is not undue work (Arthur). A new thing should use the numbers and systems that already exist before it gets a rule of its own.
An item that turns out too strong is not weakened first: it can be moved beyond level 25, where it is only found late (Arthur, 27 December).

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

## Round 12, v0.16 (done, new runs only)
- [x] The eighteen uniques, one for each type of weapon and armor, with their legends, powers and prices. All of it is in `src/brogue/Legends.c`.
- [x] Orange on the floor, a full page when first picked up, everything about them known at once. The most dangerous creature on the level carries it.
- [x] They remember earlier runs: how the last one to carry them ended.
- [x] The book of legends, in the title screen and the menu, with blanks for those never found.
- [x] Each has its own look on the figure and its own picture.
- [x] Their auras are those of their runes; the Serpent and the Long Memory have no rune and gleam white.
- [ ] After playing: the numbers. Which of them are too strong, which prices do not hurt.

What Claude decided where nothing was settled:
- They are +3 when found, +4 from level 8 and so on, need at most 15 strength, and cannot be corroded or negated.
- Nobody's Coat: companions stay where they are and stay friends, and leave with you again once it is off.
- Chiron's Wound: 5 turns of poison a stab, 5 times the strength from hiding.
- The Leash: takes hold below a quarter of its health. Not on lifeless or rooted things.
- Duelist's Vow: the creatures that only lose half are those with 120 health or more.
- Pendulum: a quarter more for each step, up to three times at eight steps. Stopping costs 1% of your health for each of those steps. Hitting something uses them up instead.
- The Bell: the stunned lose about a turn and a half. Within two steps.
- The Serpent: 54 health and 6 to 14 damage at +3. Dead, it sleeps for 150 turns. Two steps count as near enough for the stairs.
- Long Memory: normal damage from the first kill of a kind, then 20% more for each, up to three times.
- The Harvest: a fifteenth of your health for each enemy hit.
- The Headsman: hungry after 250 turns without a kill, takes 1 health every 5 turns from 350 on.
- Debtor's Harness: only blows are put on credit, not poison or fire. Taking it off settles nothing.

## Round 13, v0.17 (done, new runs only)
- [x] The title screen: the crossing. The name in broken stone in the river, the cave with its light, the ferryman going by with a lantern that lights the letters as he passes. The reflection forgets the last letters. A finger on the water makes rings. Unfolded, folded and tall screens each have their own framing. Where it cannot run, the old flames are still there, centered.
- [x] The uniques held back before anyone tests them (the numbers are in IDEAS.md under "Holding the uniques back"; they replace those of round 12).
- [x] Uniques at their real rarity: about 0.7 in a full run, never more than two. The book starts empty. For a testing phase set `EVERY` in `src/brogue/Legends.c` to 2 (one for every two levels) and empty the book again afterwards.

## Round 14, v0.18 (done, new runs only)
- [x] Doors as a gamble. Each door has a voice of its own that it keeps for the whole run: 25% silent (no sound in the game either), 45% a slight creak heard within 2 squares, 30% a loud one heard within 5, each with its own sound. The opener's stealth no longer changes the distance; silence armor still keeps doors quiet for the wearer. The same doors speak for monsters, so a silent one gives no warning. Who comes to look and who wakes (one in three) stays as it is. Changes the rules: ends runs in progress.
- [x] New words at the start of a game: "You need to cross the Lethe to recover what has been forgotten." instead of the Dungeons of Doom and the Amulet of Yendor. The amulet itself stays in the game until the endgame replaces it.
- [x] The staffs of healing, haste and protection say what they do when pointed at yourself: one use, for every charge. Arthur agrees with that price.

## Round 15, v0.19 (done, new runs only)
- [x] Water spoils dodging, for you and for them: a third less in shallow water and mud, half in deep water. Not for what lives there, flies or floats, nor for the Drowned Man's Scales (which do not help in mud).
- [x] v0.20: deep water hides you from arrows, darts and thrown things: a quarter of the usual chance to hit. The same for monsters in it, except those that live there. Hand to hand and spells are as before.
- [ ] After playing: is deep water too safe against archers, or is losing your pack price enough?
- [ ] After playing: is it too much, above all with eels and in the rooms that flood? If the eels are too nasty, first trim their bite from 3-7 to 3-6.

## Round 16, v0.21 (done, runs go on)
- [x] Twelve things on the floor that borrowed a picture have their own: glowing fungus, fungus forest and the same trampled, withered fungus, dry grass, trampled bush, dead bush, hay, broken glass, filthy junk, worm entrails, unicorn droppings. Lichen, spirit grass and shallow water stay as they were. Sources in `art/floor`.
- [x] v0.22: the dead bush redrawn as a dense dry thicket, because it blocks the view and has to look like it.
- [x] v0.23: "The Crossing" plays on the title screen, a slow ground for strings. The first tune is kept in `art/music` and still plays if the recording cannot be fetched.
- [x] v0.24: the loud door is one long groan instead of three creaks in a row.
- [x] v0.25: our own home screen icon: the @ over the river, the banks in fog, the ferryman. Sources in `art/icon`. A new picture needs a new file name, because phones keep the old one.
- [x] v0.26: the number is called visibility now (from how many squares away you can be noticed), lower is better. Things keep the name stealth: stealth makes you less visible.
- [x] v0.27 (new rules): fewer loud doors: 25% silent, 60% small creak, 15% loud (was 25, 45, 30).
- [x] v0.28 (runs go on): the obituary. The last turns are kept, and a death is told from them in the third person: how it began, what he did about it, what killed him, what might have been. On the death screen and in Past lives. Nearly dying is remembered whatever the cause, but only once back above half health. `src/brogue/Ending.c`.
- [x] v0.29 (runs go on): what a life is counted by: nineteen counts, the six rarest shown on the death screen and in Past lives, all of them when a life is tapped, and records on top once two lives have been counted. New About text.
- [x] v0.30 (runs go on): answering a question no longer flashes the game's own raw box, and a question is never left without its window when an old tap was still waiting.
- [x] v0.31 (runs go on): the final words look at the last fifty turns, always: an earlier fight, what acid ate, what the water and thieves took, stairs and who followed, allies lost, being back from the brink. Test: Arthur's five acid mounds and the eel.
- [x] v0.32 (new rules): every story room may hold something small, three times in four: old bread by the cell, dried meat or apples by the two bedrolls, dried meat for the dog, darts or javelins at the last watch, a potion in the shop, coins by the small altar. Garden and writing room as before.
- [x] v0.32: a box could hold the same item twice, which gave "ERROR: An item was supposed to be here" when opened, and could crash if smashed.
- [x] v0.32: the end of a companion's long name ("Sister Teeth the ogre") no longer spills onto the left edge of the map.
- [x] v0.32: Search and Explore have changed places, so Search is in the corner under the left thumb.
- [x] v0.32: a plain plus shows as white light around the piece, on the dark behind him: a little at +1, plain at +3, wider with every scroll. The piece keeps its own color. No flames and no color: those are for runes.
- [x] v0.32: final words count every turn that goes by while you lie paralyzed. Six bites are no longer told as one.
- [x] v0.33: a page that opens by itself (a room's story, a unique) stays for at least one second, and until the tapping pauses, then says "Tap to go on".
- [x] v0.34: the first press on a chest always brings up its question. The thumb that opened it, lifting, used to close it again. A question cannot be answered or closed by a tap in its first moment, or by one meant for the map, and the game's own raw box can never show under one.
- [x] v0.34: the obituary stays for at least a second and until the tapping pauses, and closes only by its button or its cross.
- [x] v0.34: healing, haste and protection on yourself do as much as the charges they take. One charge used to buy the full effect.
- [x] v0.34: whoever hears a door you open, and you can see, shows a question mark.
- [x] v0.34: messages when deep water swallows a shot, and when water or mud cost you a dodge.

## Still open
- [x] v0.36: the river on level 25 lifts curses like a scroll of remove curse, and no longer raises a minus to 0 or costs memory (Arthur, 27 December).
- [ ] After playing: which endings read badly or say something untrue?
- [x] v0.36: Staff of fireball (Arthur, 27 December). Bursts on the first thing it hits: fire and damage in a small circle, and a blast that throws creatures back a square or two, harder against walls. It lights grass and gas like any fire. It catches you and your companions if you are too close. New runs only. To settle: the numbers, and how rare it is beside the staff of firebolt.
- [x] v0.36: Staff of chain lightning (Arthur, 27 December). **What it is for: wiping out jellies and anything else that splits.** Beside the staff of lightning, which stays a straight line. Hits one target, then jumps, about three squares at a time and further over water. Never onto whoever cast it; onto companions, yes. New runs only.
  - Arthur: it ALWAYS jumps to the same kind first, if it can. It should take out five jellies. Otherwise 3 to 6 creatures (random), one roll of damage split between them, so a lone enemy takes all of it.
  - Claude, to make both work: creatures of the same kind as the first do not share the damage. Each takes the full roll, and there is no limit to how many. Only other kinds split it. The roll is twice a bolt of lightning. It never makes a jelly divide.
  - Tried on 20,000 pink jellies cut into five (staff at /2, as found): with a dagger all five die to one charge 46% of the time, to two 87%; with a sword 82% and 98%. Split evenly instead, it would need about 8 times a bolt to do the same, and a lone enemy would take 48.
  - Arthur: all of that is fine, packs of jackals included, but it is clearly potent, so it is rare. Weight 4, where lightning and firebolt have 15 each.
- [x] v0.36: Ring of Gyges (Arthur, 27 December; the name is Claude's, from Plato). True invisibility, for 50 turns at most, then a long recharge. Every turn it works there is a 1.4% chance that a monster from five floors deeper arrives somewhere on the level, never beside you: about every other full use has a bill. An ordinary ring, not a unique, but on the rare side: the eight rings there are now are all equally common, so it comes half as often as any one of them (1 ring in 17). New runs only.
  - Claude: what comes can see you, and heads for where you were when it arrived. Nothing announces it. Recharge about 1,000 turns. Taken off early, it keeps the turns that are left. From about level 20 the visitors are from beyond the river.
  - Arthur: it works by being put on. Enchanting shortens the recharge and nothing else. A cursed one is stuck on, as cursed rings are, and turns itself on and off whenever it feels like it.
  - Claude: a good one works once each time it is put on, and never starts again by itself while worn. A cursed one comes on for 5 to 20 turns at a time, with the same 1.4% a turn. How often is its minus: about every 300 turns at -1, 200 at -2, 100 at -3 (about one visitor in two levels, one a level, nearly two a level). Cured, the minus stays and makes the recharge longer, until it is enchanted away. It always says so ("you cannot see your own hands."). It takes up a finger until a scroll of remove curse, a scroll of enchanting or the river takes the curse off, and then it is an ordinary Ring of Gyges.
  - Recharge, first try (Claude; Arthur likes that a cured one is still bad): 1,000 turns at +0, 15% less for each plus (+1 850, +3 610, +5 440, +10 200), 40% more for each minus (-1 1,400, -2 2,000, -3 2,700).
  - To settle: striking somebody shows you for about five turns (Claude's suggestion).
- [x] v0.36: Two more ways out of a cursed ring, any cursed ring (Arthur, 27 December). New runs only.
  - Cut it off, at any time, no scroll needed. The finger is gone for the rest of the run: one ring instead of two. It costs health and bleeds for a while. The ring falls to the floor, still cursed. The obituary remembers it. Asks first.
  - Negation, by scroll or by the wand on yourself, burns out rings you are wearing. You are free, and the ring is a plain band with no power left.
- [x] v0.36: Scroll of illusion (Arthur, 27 December). Not rare: as common as an ordinary useful scroll (weight 10, like teleportation). 2 to 4 decoys that look exactly like you step into the fight, move around and distract. Fragile: any hit ends one. They must really draw the monsters, or the scroll is useless: force it, or make everything lose you. New runs only.
  - Arthur: they last 40 turns, since they are so fragile. Arrows, thrown things and bolts go right through them and hit the next target in line.
  - Claude: an enemy's shot bursts the decoy as it goes through; yours do not touch it.
  - Agreed: a shot that goes through a decoy hits whatever stands behind it, their own side included, and an archer does not look past the decoy before shooting. A decoy does not set off a fireball, but the blast bursts any it catches. Chain lightning never jumps to one.
  - Claude: do both. Everything that is after you, or can see you, loses you at once and is given one of the decoys as its target. When that one bursts it takes the next. With none left it has to notice you again, as if you had just come in. Striking something, or bumping into it, gives you away to that one only.
  - Claude: the decoys look like fighting and do no damage. They keep moving, away from you. A monster cannot tell them from you; you can, by a mark on the map. The river's own, and whatever the Ring of Gyges called, are fooled like the rest. Bosses are fooled once, by the first decoy only.

- [ ] Settled by Claude while building v0.36, for Arthur to keep or throw out:
  - Fireball: weight 6 (firebolt 15). Damage as a firebolt of the same level, to everything within two squares; thrown against something hard, up to twice that. Creatures that do not burn still take half.
  - Chain lightning: other kinds, two to five of them, share a second stroke; the first creature and all its kin take the full one.
  - Ring of Gyges: striking somebody, or hurting them in any way, shows you for five turns. The far side's bosses see you anyway. What the ring calls is always something that does not live on your own floor. None come on level 30.
  - A finger costs a quarter of your full health at once and about ten points more over twenty turns. A healing potion stops the bleeding. A second finger can go too, and then there are no rings at all.
  - Negation destroying the rings you wear was in v0.36 and is out again in v0.37 (Arthur, 27 December). The finger stays.

- [x] v0.38: Walls 4c (Arthur, 27 December): three rows of soft dark bricks, a few a little lighter, a plain dark top instead of the stripes. The present walls look like written music when a piece stands alone. Looks only, so it reaches running games.
- Dropped (Arthur, 27 December): an aura on armor and weapons that are not identified yet. It gives too much away. The auras stay as they are.
- [x] v0.38: The obituary no longer counts loud doors (Arthur, 27 December).

- [x] v0.39: The honest dead, TAKE ONE (Arthur, 28 December): never four items, always three. As now: the first is free, the second lets out the gas, the third rings the bell and brings the hunters. Nothing sinks into the floor. Changes the rules: new runs only.

- [x] v0.39: Scroll of illusion (Arthur, 28 December): the copies stay within 5 squares of you; now each one walks off on its own, up to 8 squares and more. They still keep moving. Changes the rules: new runs only.
  - Claude, not decided: 5 squares from where you read the scroll instead, so that you can slip away while they hold the crowd there. If they follow you, whatever chases them follows too.

- [x] v0.39: Turn the rune aura down a bit (Arthur, 28 December): +1 barely visible, +2 more easily, and what +3 looks like now is right for about +5. Now `level` in web/avatar.js is 5 + 0.6 per plus: 6.8 at +3. Aim: +1 2.2, +2 3.2, +3 4.1, +5 5.8, +8 7.4, +10 8.3, +15 10. His main concern: there must be somewhere left to go at +8 and beyond. So past about +5 the light on the armor itself stops growing, and the plates stay readable; the flames, the halo and the sparks around him grow instead. Show him a row of pictures before it goes in. Looks only, so it reaches running games.
  - The plain white gleam (its level is the plus, 3 at +3): he still has to see it. Leave it alone until then.

- [x] v0.39: The obituary tells a fall in the wrong place (seen by Claude in Arthur's run to depth 9, 28 December): "He fell to depth 9. He killed it." In `whatCameBefore` (Ending.c) the fall is always told before the kill, whichever came first. Tell them in the order in which they happened, and say "the ogre" when "it" is a sentence away. Check too that "killed it" means the one that hurt him: an ogre was still standing beside the obituary.
  - What really happened, from Arthur: he drank all his unknown potions while the ogre was on him, confusion took them both, incineration set him on fire, he killed the ogre with a staff of lightning while he burned, and then burned to death. The obituary says that he killed it first and "then drank". `won` in `letheEnding` assumes that a kill with nobody left near came before the potions. Tell the last fight in the order of the turns, and say what the killing was done with when it was a staff or a wand. Something like: "He drank whatever was left: two unknown potions, the last of them incineration. Burning, and no longer knowing which way was which, he killed the ogre with lightning. The fire did not go out."
  - Make this run a test, with the others like it: potion before the kill, kill before the potion, fall before and after.

- [x] v0.39: Potion of healing (Arthur, 28 December): heals 15 to 35. Common, but nothing else may become rarer because of it. About one every three levels (Arthur); keep some for the messes. Changes the rules: new runs only.
  - Arthur: it also stops any bleeding, and cures poison.
  - Raising the potion rate does not do it: a level has about 4.5 items whatever they are, so more potions means fewer scrolls, weapons and armor (a weight of 30 needs potions at 52 -> 60, and costs everything else about 6%).
  - Claude: lay it down as an extra item, outside the draw, as gold is. Then every other item is exactly as common as before. One in every three levels (1-3, 4-6, ...), on a random one of the three: three by depth 9, eight by depth 24.
  - Claude: it makes the game easier, most at depths 3 to 10. The amount is flat, so it fades by itself lower down. Watch how it feels before anything else is made easier.

## Last: the endgame (built in v0.35; to be tested part by part when Arthur asks)
Arthur, 25 December: no rush, and it may still need more discussion and balancing. Anything new on this list goes in front of it.
- [x] v0.35: the endgame, as written in [ENDGAME.md](ENDGAME.md). New runs only.
- [ ] Test each boss and event on its own, when Arthur asks.

Ideas that are not decided yet live in [IDEAS.md](IDEAS.md). They move here only when Arthur says so.

- [x] v0.40: Potion of petrification (Arthur, 28 Dec; not built, wait for "go"): turns you to stone for 25 turns, invulnerable but unable to act, cannot be ended early. Puts out fire on you, clears poison and bleeding. Two uses: the trap (throw caustic, fire or methane first, then drink) and the pinch (burning to death, dying of poison). Medium rare, about like descent or fire immunity. Proposed by Claude, not yet confirmed: monsters do not lose interest; counts as a good potion; grey stone figure; an obituary line. Test first whether monsters back out of the gas. Confirmed by Arthur: no health back while stone, and no hunger either (the body stops). Drunk as an unknown it can go badly, and that is intended. What you wear turns to stone with you (acid cannot touch armor, weapon or rings); what you carry does not, so monkeys can steal from the pack. It identifies itself when drunk: "Your skin turns to stone. You cannot move, and nothing can hurt you."

- [x] v0.40: Potion of Lethe water (Arthur, 28 Dec; not built, wait for "go"): everything on the level forgets you and is confused for about 10 turns, and cannot notice you again until that wears off. You are never confused. Cost: the level's map goes blank, stairs and seen items too. That is when THROWN. DRUNK, only you forget: it is identified and the map goes blank, nothing else (Arthur). Proposed by Claude: detect magic shows it as a bad potion, like the other ones for throwing. A companion is confused too, but stays a companion and keeps his heart. Message when drunk (Arthur): "It tastes of nothing. You look around... have you been here before?"
- [x] v0.41: Scroll of regret (Arthur, 28 Dec; not built, wait for "go"; name confirmed): takes the whole world back 10 turns, monsters, doors, items, health and level all as they were; only the scroll is gone, and what you learned (identified kinds) stays known. Rare. Likely way: cut the end off the recording, add one event (scroll gone, kinds known), rebuild as when loading. Must work when the scroll was picked up within those 10 turns. Build on its own and test saves hardest.

- [x] v0.42: Rune glow back to how it was before v0.39 (Arthur, 28 Dec, changed his mind after looking at the picture; queued, wait for "go"): the top row, "Now", of rune-glow.png. Take the old rune level formula, FAINT and the light on the armor itself from web/avatar.js as of v0.38 (4fc1644), and keep the stone figure added in v0.40. Looks only: no new rules number.

- [x] v0.43: The climax, kinder (Arthur, 29 Dec; agreed, wait for "go"). Reason: the game is hard enough, and yanking away the prize at its climax is frustrating, not hard.
  - Hecatoncheir: health 300 to 180, damage 14-22 to 10-16, walks at half the player's speed. Hands from turn 15 (was 5), two at most (was three).
  - Thanatos: a step every 8 turns while the giant lives (was 4), every 4 afterwards (was 2), on every level.
  - The child or wife is no longer an ally but goes with you: wanders freely within 2 squares, is put beside you if left behind, changes places instead of blocking, cannot be hurt or targeted, always takes the stairs with you.
  - Taking their hand heals you completely.
  - Agreed too: above level 30, being caught by Thanatos does not send you back down to 30; they wait at the stairs you came up on that same level.
- [x] v0.43: Gear for the far side (Arthur, 29 Dec; agreed in outline, wait for "go"; build and balance together with "The climax, kinder"). Not Monty Haul: it goes on scaling where Brogue stops. Levels 1 to 24 are not touched.
  - River bank, before the ferry: three uniques, choose one (heroes left them on the shore).
  - Levels 26 to 29 now: two enchanting, one weapon or armor at +2 to +4 (38% cursed), one ring or staff, four small things, life on 27 and 29. New: one weapon AND one armor on each level, about +5 on 26 rising to about +8 on 29, one of them always for whichever of the two you are worse off in; rings +4 to +6; staffs about /5 to /7; wands with more charges; about 20% cursed.
  - Maximum health up at the crossing (Claude's proposal: double, or less if the gear does enough; not confirmed).
  - Target for an ordinary character (90 health, strength 20, about 13 enchants, finds of +2): ordinary monsters about 10% of health each, bosses 40 to 50%. The earlier endgame tests used 170 to 490 health and were far too kind.
- [x] v0.43: Food at Cerberus (Claude's proposals, not confirmed): on the way in one head smells your pack for a long time, and yawns; on the climb, the first time you are weak from hunger, the child gives you an apple from the table at home (the wife: bread), once, about 900 turns.

## Spicing up the gear (talked through with Arthur, 29 Dec; go on 29 Dec 07:39; built as v0.43)
Three rounds, with a few of his runs in between: (1) scaled gear and lesser runes, (2) rings and amulet, (3) cloaks and remembrance.
- [x] v0.43: Gear scales with depth, and the range widens at the top. Finds: levels 1-7 +1 to +3 as now, 8-13 +1 to +4, 14-19 +1 to +5, 20-25 +2 to +6, far side +3 to +8. Swapping gear is fun; enchant scrolls stay, and may be hoarded for later gear.
- [x] v0.43: MINOR RUNES (talked through with Arthur, 29 Dec). From level 8 on about half of all weapons and armor, so about one every 2 to 3 levels. One per item, on top of its +x, never together with a big rune, never on a cursed item. Known as soon as the piece is put on. An enchant scroll adds +1 as always and leaves the minor rune as it is.
  - Weapons: Bane (double damage to one kind of creature), Mending (3 health per kill), Keen (sneak attacks five times instead of three).
  - Armor: Escape (a blow takes you under 25% health: haste for 10 turns), Soft step (noticed from 11 squares instead of 14), Footing (cannot be grabbed or held), Antivenom (poison lasts half as long).
  - Dropped: Light, and anything like grudge.
  - On the ground they are purple instead of gold (Arthur). Proposed by Claude: purple means "it has a rune", big or minor, good or bad, so that the big ones are not overlooked and there is still a risk. Plain +x stays gold, because a color would give away the cursed ones. Uniques dark orange (Arthur), well apart from the gold; they are plain orange today.
- [x] v0.43: RINGS (settled with Arthur, 29 Dec). Four fingers, never two of the same kind at once, 50% more of them. Cutting off a finger costs one of the four. New kinds, all in the ring system as it is: Protection (+1 armor per plus), Might (+1 strength per plus, +1 or +2 when found), Thrift (hunger slower), Knowledge (what you pick up is identified; rare, no cursed version). Cursed is simply a minus, never below -3, on the far side too.
- [x] v0.43: AMULETS (listed for Arthur, 29 Dec; taken as agreed). A new slot. Few and rare, one effect each, unknown until worn. Second chance (a killing blow leaves you at 1 health, and the amulet breaks), Ethereality (through walls for 10 turns, then a long recharge), Life (+10 maximum health while worn), Quickening (you move faster, but do not attack faster). Rarely cursed: a minus that turns the effect around, never below -3; second chance and ethereality are never cursed.
- [x] v0.43: CLOAKS (settled with Arthur, 29 Dec). One slot, no pluses, no enchanting. None at the start (the bare figure). From level 4, about two or three in a full dungeon, never the same twice. Unknown until worn ("a long dark cloak"). Changing takes a few turns. Each is painted on its own (cloth, color, cut), as a layer that fits every armor; the 13 figures have to be cooked again without a cloak.
  - Ashes: fire cannot burn you (explosions still hurt). Charred, embers along the hem.
  - Silver mantle: swallows one hostile spell, then needs 50 turns. Short, pale, metal sheen.
  - Ferryman's cloak: deep water never takes your pack. Long, dark, dripping.
  - Shroud: stand still for two turns and only what is next to you notices you. Near-black, thin, frayed.
  - Oilskin: acid cannot touch armor or weapon. Heavy, waxed, greenish.
  - Lion skin (Arthur: one that just boosts armor; name and +3 are Claude's proposal).
  - Plain wool cloak (Arthur): not magic, +1 armor. About one cloak in three. It gets the cloak that is painted on every figure today.
  - Every kind looks different on the figure: its own color, cloth and cut (Arthur). Before it is worn it is only called "a cloak", so that the look does not give it away.
  - Cursed cloaks (Arthur, 29 Dec; replaces the Shirt of Nessus, which is dropped): rarely, any cloak can be -1 to -3 and does not come off until the curse is lifted. A minus turns the effect around, it never helps: ashes, fire hurts more; silver mantle, hostile spells hit harder and last longer; ferryman's, deep water takes your things faster; shroud, you are noticed from further away; oilskin, acid eats more; lion skin, armor down. About one in six, like the rings (Claude). Good cloaks have no plus.
  - Rule for this whole wave: one item, one effect, no one-offs.
- [?] Proposed by Claude, not yet confirmed: scroll of remembrance (what killed one of your past lives protects you for the rest of the run).
- [x] v0.43: WANDS AND STAFFS (Arthur, 29 Dec). New: staff of force (throws the target back), staff of webs (pins it), wand of petrification (a monster is stone for 25 turns, cannot act or be hurt), wand of fear (it runs from you). All out of things the game can do already. Scaling: staffs /2 to /3 on levels 1-7, /2 to /4 on 8-13, /3 to /4 on 14-19, /3 to /5 on 20-25, /5 to /7 on the far side; wands one more charge from 14, two more on the far side. No more attack staffs. Slowing: the wand of slowness exists already (see the chat about its length: at least 40 turns).
- [x] v0.43: HOW MUCH OF IT (Arthur, 29 Dec: item spawns are a small bit thin). Now, as in Brogue: about 18 loose weapons and armors in 24 levels, about five items a level in all. Everything new comes on top, nothing is taken from potions and scrolls: about 8 more weapons and armors in a full dungeon, from level 5 on; two or three cloaks from level 4 and one or two amulets from level 6, planned at the start from the seed, never the same twice; 50% more rings. About 13 or 14 extra items in 24 levels, and no more than that. Minor runes then on about 40% of weapons and armor instead of half.
- [x] v0.43: The text of the wand of slowness is wrong: it says 30 turns and only movement; it is 50 turns, movement and attacks.
- Not wanted: changing the body by eating corpses.

### v0.43 as built, and what was decided on the way (Claude)
- The whole wave in one go, rules 22, runs of rules 21 finish on docs/old/21. `src/brogue/Gear.c` has all of it.
- Maximum health at the crossing: NOT raised. With real finds an ordinary character arrives at 26 paying about 5 to 25% of his health a fight, and about half that at 30. Open.
- An amulet of second chance also ends poison, fire and bleeding, and nothing else can touch you until you have moved; without that the next bat would finish the job.
- Ethereality starts when you put it on (like Gyges), rests 1000 turns, and does not pass walls that no magic can dig (vaults, the edge). Quickening: four steps in the time of three. Life when cursed: 5 less for each minus.
- Nothing can be enchanted on amulets and cloaks. Remove curse and the water of the Lethe free you from a cursed one. Negation on the floor makes a cloak plain wool.
- Bosses ignore petrification and fear.
- A ring of knowledge also names what you already carry when you put it on.
- Being healed by their hand works once.
- Cursed chance: rings as before (16%), cloaks and amulets 20% of those that can be cursed.
### Balance, measured (29 Dec)
- 80 real dungeons of each version, finds picked by a sensible character, every group of monsters of each level fought at full health. Share of health a fight costs, 0.42 / 0.43: level 5 13/13, level 7 27/24, level 9 17/13, level 13 34/27, level 17 40/29, level 24 57/39.
- The wall is levels 6 to 8 (packs of goblins and monkeys, ogres, 30 starting health) and the new gear starts at 8, so it hardly touches it. Starting with 40 health instead of 30 is worth as much there as the whole wave is further down. Not done: Arthur decides.

### Queued 29 Dec, after the balance tests
- [x] Cloak pictures (Arthur: go ahead and queue it up): the ferryman's cloak a clear river blue, the shroud stays torn and grey, so that ferryman's, shroud and oilskin are easy to tell apart.
- [x] Eels (Arthur: should strike from deep into shallow, not sure they should move into shallow): original Brogue lets them swim into shallow water. Done: an eel in the deep never leaves it, and bites whoever stands next to it.
- [x] Gear cards (Arthur): every two levels a weapon and a piece of armor lie about. What the dungeon placed itself counts. Down to level 6 only what can be used counts and is dealt: at most 2 strength over yours, no dagger, no leather, nothing below +0. No card twice while others are left. Replaces the 40% from level 5. About one in ten ends up inside a chest, because chests take things off the floor.
- [x] 40 health to start with.
- Measured, 100 dungeons each, same test player (hero3): v0.43 before: depth 4.1, 6+ 17%, 8+ 0%. With 40 health alone: 4.6, 26%, 4%. With cards, 40 health and the eel rule: 5.1, 41%, 8% (a first run with eels that could not bite: 5.3, 48%, 11%). Still the dagger at 4+: 63% before, 9% now. Loose weapons and armor per dungeon: 12.7 in 0.42, 20 before, 28 now.
