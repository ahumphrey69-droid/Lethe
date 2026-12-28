/*
 *  Lethe.c
 *  Rooms with a purpose: places where someone was, and places where something is kept.
 *
 *  Everything here is part of the rules, so it must play out the same way every time a run is replayed:
 *  chances use the game's own dice, and everything remembered lives in `lethe`, which is wiped for each new game.
 *  Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
 */
#include "Rogue.h"
#include "GlobalsBase.h"
#include "Globals.h"
#include "Lethe.h"

letheState lethe;
const color tellingColor = {64, 72, 100, 0, 0, 0, 0, false};
char uiChoices[3][40];
#ifdef LETHE_TEST
short lethe_force = 0;       // the test page can ask for a room
boolean lethe_trace = false;
#endif

#define HERE (&lethe.levels[rogue.depthLevel])

static uint64_t hash(short depth, short salt) {     // the same answer every time for one place, without touching the dice
    uint64_t h = levels[depth - 1].levelSeed + (uint64_t) salt * 0x9E3779B97F4A7C15ULL;
    h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ULL;
    h = (h ^ (h >> 27)) * 0x94D049BB133111EBULL;
    return h ^ (h >> 31);
}
#define PICK(list, salt) (list[hash(rogue.depthLevel, salt) % (sizeof(list) / sizeof(*(list)))])

void letheNewGame(void) {
    memset(&lg, 0, sizeof(lg));
    extern short letheHold;
    letheHold = 0; memset(&lethe, 0, sizeof(lethe)); letheEndingBegins(); }

/* ---------- Someone was here ---------- */

static const char *const names[] = {
    "Orla", "Bettan", "Tamsin", "Corvo", "Iset", "Halvard", "Mirelle", "Doran", "Ysolde", "Pell", "Anselm", "Brannoch", "Cosima", "Edda", "Ferrin",
    "Gisla", "Hesper", "Ivo", "Jorun", "Kestrel", "Liesl", "Matteo", "Nerys", "Osric", "Petra", "Quill", "Rosalba", "Sorrel", "Tobiah", "Ulla",
    "Vesna", "Wendel", "Xanthe", "Yorick", "Zdenka", "Aldous", "Bruna", "Cato", "Delphine", "Emeric" };

typedef struct tale { const char *title, *who[4], *what[4], *left[4]; } tale;

// Each person is one of the four in every row, so every kind of room can be met sixty-four ways. %s is the name.
static const tale tales[LR_STORIES + 1] = {
    [LR_KEEPER] = { "The shop",
        { "%s kept a shop here. The counter is still square to the door, and there is a bell on it.",
          "A painted board says %s, PROVISIONS. The paint is good work. It was meant to last.",
          "%s sold rope and lamp oil to people going down. The prices are chalked on the wall, and every one has been lowered twice.",
          "This was a shop. %s ran it from a stool behind the counter, facing the only door." },
        { "Fewer and fewer customers came back up. The last line in the ledger is a sale on credit.",
          "The door was closed from inside, from the day the noises in the corridor stopped sounding like people.",
          "When the food was gone there was still plenty to sell, and nobody to sell it to.",
          "The dust says that nobody robbed the place. Nobody came at all." },
        { "The shelves are bare, or nearly. The bell still rings.",
          "There is a key, for a shop on a street in a town. The name of the town has been rubbed away by a thumb.",
          "Under the counter is one child's shoe, wrapped in clean cloth. There is not much to buy.",
          "The till holds a handful of buttons, sorted by size." } },
    [LR_SOLDIERS] = { "The last watch",
        { "Five soldiers held this room. %s was in command: the stripes are on the sleeve nearest the door.",
          "A company went down, and this much of it came back this far. %s wrote the watch list on the wall.",
          "They were soldiers, or had bought the coats. The one by the door was called %s.",
          "%s had them stack the furniture against the door, and it was done properly, by people who had done it before." },
        { "The watch list goes on for eleven nights. The names get fewer. The handwriting stays the same.",
          "Whatever they were waiting for did come in, but not through the door.",
          "They drew lots, by the look of the straws. Then it seems that they drew them again.",
          "They fought here, and not against anything from outside." },
        { "The swords are gone. Somebody thought to take those, and not much else.",
          "On the wall, low down: WE HELD.",
          "A set of dice lies on the blanket, in the middle of a game. Someone was winning.",
          "Every canteen is empty, and every one has been put back on its hook." } },
    [LR_PAIR] = { "Two bedrolls",
        { "Two people slept here for a long time. One of them was %s, whose name is sewn into the blanket.",
          "Two bedrolls, two cups, two spoons. One spoon is marked for %s.",
          "%s and another made a home of this room. There is even a shelf.",
          "Somebody carved %s into the wall here, and somebody else carved a small, bad picture of a bird beside it." },
        { "One went out for water. One waited. There are marks on the wall for the days.",
          "One was ill, and the other did not leave. You can tell which was which from the blankets.",
          "They meant to go back up in the spring. There is no spring here, so they never knew when.",
          "They seem to have stopped going out, a little at a time, and then altogether." },
        { "There is only one body.",
          "They are still holding hands.",
          "One of the bedrolls is neatly tied, ready to be carried.",
          "The second cup has been set out, full of dust." } },
    [LR_WORSHIPPER] = { "The small altar",
        { "%s came down to pray where no one else would hear it.",
          "Somebody carried this altar down in pieces, on their back. A sling lies next to it, with %s stitched on the strap.",
          "The candles are new. The bones in front of them are not. A ring on the hand says %s.",
          "%s knelt here often enough to wear two hollows into the stone." },
        { "The prayer is written on the altar, over and over, and each time there is one word fewer.",
          "To begin with they asked for something. Later on, going by the marks, they only counted.",
          "Something answered. The scorching is very even.",
          "The offerings were bread, then hair, then teeth." },
        { "The last word left is PLEASE.",
          "Whatever stood on the altar is gone. The dust has kept its shape: it had too many arms.",
          "The candles lean toward you when you come close, though there is no wind.",
          "In the ash, one line is fresh: AND THEN I COULD NOT REMEMBER ITS NAME." } },
    [LR_PRISONER] = { "The cell",
        { "%s was kept here. The name is on the outside of the cage, on a tag, as you would label a jar.",
          "There is a cage. There is a chair outside the cage, facing it. The scratches inside spell %s.",
          "Somebody was held here for years. They were called %s, and they made sure that you would know it.",
          "%s, says the tag. Under that is a list of dates, and beside each date a small tick." },
        { "The lock was never broken. It was opened from outside, a long time after it mattered.",
          "The keeper brought food every day, and one day did not. The tray is still outside the bars.",
          "The cage door is open. The prisoner stayed.",
          "The bones are in the chair. The cage is empty." },
        { "The key is on a hook, one arm's length and a hand from the bars.",
          "On the floor of the cage somebody drew a window, and the view from it.",
          "There is a second tag, with a string ready to tie, and nothing written on it yet.",
          "The scratches count to nine hundred. After that they are only scratches." } },
    [LR_SCRIBE] = { "The writing room",
        { "%s was writing down everything that happened here, so that somebody would know.",
          "Every wall is covered in small, careful writing. The first line reads: MY NAME IS %s.",
          "A desk, a chair, a great many pages. %s has signed each of them.",
          "%s was sent to make a map. The early pages are very good." },
        { "Farther along, the same day is described again and again, a little differently each time.",
          "The writer began leaving gaps for words to be filled in later. By the end there are mostly gaps.",
          "One page says: I went to the river to drink. The next page starts to learn the alphabet.",
          "The writing turns at the corner and goes on into places where nobody could have reached to write." },
        { "The last page is blank, except for the signature, which is a different name.",
          "The final line is addressed to you, and describes what you are wearing.",
          "The ink is gone. Something else was used for the end of it.",
          "In the margin, much underlined: IT DOES NOT TAKE THINGS. IT ONLY FORGETS WHERE THEY GO." } },
    [LR_COMPANION] = { "Good dog",
        { "The large bones have a name on the belt buckle, %s. The small bones have a better collar.",
          "%s came down here with a dog. There are two bowls. The dog's is bigger.",
          "Two of them camped here: somebody called %s, and a dog called Captain.",
          "There is a blanket with hair on it, of two colors. One of the colors belonged to %s." },
        { "The person died first. The dog has not gone far.",
          "The dog was hurt. You can see where the shirt was torn up to make bandages.",
          "The last of the food was divided. Going by the bones, it was not divided evenly.",
          "Something came to the door. There are tooth marks on it, and on the door." },
        { "The smaller skull is resting on the larger foot.",
          "On the wall, in charcoal: HE WAS A GOOD DOG. In another place: HE STILL IS.",
          "There is a stick here, well chewed, put away safely on a ledge.",
          "Both bowls are clean." } },
    [LR_GARDENER] = { "The garden",
        { "%s had a garden here, without any sun.",
          "Things grow in this room, in rows. Each row has a little sign, and each sign is signed %s.",
          "%s brought soil down, one hat at a time. The hat is here too.",
          "Somebody had green hands. %s, says the watering can." },
        { "It did well. It did so well that the gardener stopped going up to eat.",
          "The signs give names to the plants. After a while they are the names of people.",
          "Nothing here is a plant that you know. They have been bred for something, patiently.",
          "The gardener lay down between the rows. The rows closed up." },
        { "It is the only place down here that smells of anything good.",
          "One sign has been prepared and not yet planted. It says TOMORROW.",
          "The roots have been through every pocket.",
          "Somebody has been watering it since." } },
};

typedef struct notice { const char *title, *text; } notice;
static const notice notices[LR_COUNT] = {
    [LR_VAULT] = { "The honest dead", "A skeleton sits against the wall by the door with its hands folded round a ring. Above it, cut deep and in some haste:\n\nTAKE ONE.\n\nIt had taken two." },
    [LR_SCALES] = { "The scales", "Two pans hang in balance, one laden and one empty. Whoever built this had views about fairness.\n\nA weapon or armor is weighed against a weapon or armor, and magic against magic; a handful of darts will not fool it. Lay something of yours in the empty pan before you take what is in the other. The scales keep what they are given.\n\nThe skeleton beside them kept both." },
    [LR_PRICE] = { "The toll", "THE BOATMAN IS PAID IN ADVANCE, says the altar.\n\nThe bones in front of it are old, and they are smaller than they should be, as if a little had been taken from every one.\n\nWhoever takes what lies here gives up 10 health, for good." },
    [LR_CACHE] = { "Somebody's savings", "A blanket, a cold lamp, and a skeleton lying across a heap of things worth having. It got everything it wanted into this room, and then it closed the door.\n\nNobody is left to mind." },
};

static void tellRoom(char *title, char *text, short depth) {
    const short room = lethe.levels[depth].room;
    title[0] = text[0] = '\0';
    if (room >= 1 && room <= LR_STORIES) {
        const tale *t = &tales[room];
        const char *name = names[hash(depth, 1) % (sizeof(names) / sizeof(*names))];
        strcpy(title, t->title);
        sprintf(text, t->who[hash(depth, 2) % 4], name);
        strcat(text, "\n\n");
        strcat(text, t->what[hash(depth, 3) % 4]);
        strcat(text, "\n\n");
        strcat(text, t->left[hash(depth, 4) % 4]);
    } else if (room < LR_COUNT && notices[room].title) {
        strcpy(title, notices[room].title);
        strcpy(text, notices[room].text);
    }
}

/* ---------- Digging them ---------- */

static boolean isEquipment(const item *theItem) { return (theItem->category & (WEAPON | ARMOR)) != 0; }

static void summonBehindDoor(void) {
    pos where = INVALID_POS;
    short count = 0;
    for (short i = 0; i < DCOLS; i++) {
        for (short j = 0; j < DROWS; j++) {
            if (pmap[i][j].machineNumber == rogue.machineNumber && !cellHasTerrainFlag((pos){ i, j }, T_PATHING_BLOCKER)
                && !(pmap[i][j].flags & (HAS_MONSTER | IS_GATE_SITE)) && rand_range(0, count++) == 0) where = (pos){ i, j };
        }
    }
    if (!isPosInMap(where)) return;
    HERE->liar = rand_percent(50);
    if (HERE->liar) {
        creature *leader = spawnHorde(0, where, (HORDE_IS_SUMMONED | HORDE_MACHINE_ONLY | HORDE_LEADER_CAPTIVE | HORDE_NO_PERIODIC_SPAWN), 0);
        if (leader) {
            for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
                creature *monst = nextCreature(&it);
                if (monst == leader || monst->leader == leader) monst->creatureState = MONSTER_WANDERING;
            }
            if (!leader->carriedItem) leader->carriedItem = generateItem(ALL_ITEMS & ~(FOOD | GOLD), -1);      // it had to eat somebody
            leader->carriedItem->originDepth = rogue.depthLevel;
        }
    } else {
        spawnHorde(0, where, 0, (HORDE_MACHINE_KENNEL | HORDE_LEADER_CAPTIVE));
    }
}

// A dead end can have another room hanging off the back of it, such as a vault with its own locked door.
// Hiding our door would hide that too, so then ours is an ordinary door instead.
static boolean somethingBeyond(void) {
    for (short i = 1; i < DCOLS - 1; i++) {
        for (short j = 1; j < DROWS - 1; j++) {
            if (pmap[i][j].machineNumber != rogue.machineNumber || cellHasTerrainFlag((pos){ i, j }, T_OBSTRUCTS_PASSABILITY)) continue;
            for (short dir = 0; dir < 4; dir++) {
                const pos n = posNeighborInDirection((pos){ i, j }, dir);
                if (pmapAt(n)->machineNumber != rogue.machineNumber
                    && (!cellHasTerrainFlag(n, T_OBSTRUCTS_PASSABILITY) || cellHasTMFlag(n, (TM_IS_SECRET | TM_IS_WIRED | TM_PROMOTES_WITH_KEY | TM_PROMOTES_ON_STEP | TM_CONNECTS_LEVEL)) || pmapAt(n)->layers[DUNGEON] == WOODEN_BARRICADE)) return true;
            }
        }
    }
    return false;
}

static void unhide(void) {
    for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) {
        if (pmap[i][j].machineNumber == rogue.machineNumber && (pmap[i][j].layers[DUNGEON] == SECRET_DOOR || pmap[i][j].layers[DUNGEON] == VOICE_DOOR)) pmap[i][j].layers[DUNGEON] = DOOR;
    }
}

void letheAddRooms(void) {
    letheLevel *here = HERE;
    here->room = LR_NONE;
    if (gameVariant != VARIANT_BROGUE || rogue.depthLevel >= gameConst->amuletLevel) return;

    // One of ours on a bit more than a third of the levels: a story twice as often as a treasure, and now and then a voice.
    boolean any = rand_percent(rogue.depthLevel == 1 ? 25 : 42);
#ifdef LETHE_TEST
    if (lethe_force && (lethe_force < 20 || lethe_force == 50 || lethe_force >= 100 || lethe_force > 70)) any = true;
#endif
    if (!any) return;
    const short first = gameConst->numberBlueprints - (LR_COUNT - 1);
    for (short tries = 0; tries < 12; tries++) {
        short room;
        const short roll = rand_range(1, 100);
        if (rogue.depthLevel >= 3 && roll <= 14) room = LR_VOICE;
        else if (rogue.depthLevel >= 2 && roll <= 42) room = rand_range(LR_VAULT, LR_CACHE);
        else room = rand_range(1, LR_STORIES);
#ifdef LETHE_TEST
        if (lethe_force && (lethe_force < 20 || lethe_force >= 100)) room = lethe_force % 100;
#endif
        if (!buildAMachine(first + room - 1, -1, -1, 0, NULL, NULL, NULL)) continue;
        if (somethingBeyond()) {
            unhide();
            if (room == LR_VOICE) return;       // nobody to bar in
        }
        here->room = room;
        if (room >= LR_VAULT && room <= LR_CACHE) rogue.rewardRoomsGenerated++;        // instead of one of the usual kind, not on top of it
        if (room == LR_VOICE) summonBehindDoor();
        if (room == LR_PRICE) {
            for (item *theItem = floorItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {
                if (cellHasTerrainType(theItem->loc, PRICE_ALTAR)) {
                    theItem->enchant1 += 2;
                    if (theItem->category & STAFF) { theItem->charges += 2; theItem->enchant2 = 500 / max(1, theItem->enchant1); }
                }
            }
        }
        return;
    }
}

/* ---------- Chests ---------- */

static boolean fitsInChest(const item *theItem) {
    return !(theItem->category & (FOOD | GOLD | KEY | AMULET | GEM))
        && !((theItem->category & POTION) && (theItem->kind == POTION_STRENGTH || theItem->kind == POTION_LIFE || theItem->kind == POTION_HEALING))
        && theItem->originDepth == rogue.depthLevel
        && !(pmapAt(theItem->loc)->flags & IS_IN_MACHINE);
}

// Some of what the level was going to give anyway, in a box.
static long worth(const item *theItem) {
    const itemTable *table = tableForItemCategory(theItem->category);
    return (table ? table[theItem->kind].marketValue : 0) + ((theItem->category & (WEAPON | ARMOR | RING | CHARM | STAFF)) ? theItem->enchant1 * 200 : 0) + ((theItem->flags & ITEM_RUNIC) ? 400 : 0) - (itemMagicPolarity(theItem) < 0 ? 2000 : 0);
}

void letheStashChest(void) {
    letheLevel *here = HERE;
    here->chest = (pos){ 0, 0 };
    memset(here->inside, 0, sizeof(here->inside));
    boolean any = rogue.depthLevel >= 2 && rand_percent(38);
#ifdef LETHE_TEST
    if (lethe_force >= 20) any = true;
#endif
    if (gameVariant != VARIANT_BROGUE || rogue.depthLevel >= gameConst->amuletLevel || !any) return;

    item *some[60];
    short count = 0;
    for (item *theItem = floorItems->nextItem; theItem != NULL && count < 60; theItem = theItem->nextItem) {
        if (fitsInChest(theItem)) some[count++] = theItem;
    }
    if (!count) return;
    const boolean mimic = rogue.depthLevel >= 4 && rand_percent(13);
    const short kind = rand_range(1, 100), make = kind <= 42 ? BOX_WOOD : kind <= 84 || rogue.depthLevel < 3 ? BOX_IRON : BOX_FINE;
    // It must not stand in anyone's way.
    pos where = INVALID_POS;
    for (short tries = 0; tries < 20 && !isPosInMap(where); tries++) {
        const pos at = some[rand_range(0, count - 1)]->loc;
        char blocking[DCOLS][DROWS] = {{0}};
        blocking[at.x][at.y] = true;
        if (!levelIsDisconnectedWithBlockingMap(blocking, false)) where = at;
    }
    if (!isPosInMap(where)) return;
    // Rolled first: min() works out what it is given twice, and a second roll could ask for more than there was, and put one thing in twice.
    const short wanted = mimic ? 1 : make == BOX_FINE ? 3 : 1 + (rand_percent(55) ? 1 : 0) + (rand_percent(25) ? 1 : 0);
    const short many = min(count, wanted);
    for (short i = 0; i < many; i++) {
        short n = rand_range(0, count - 1);
        if (i == 0) for (n = 0; !posEq(some[n]->loc, where); n++);          // the one that lay there goes in first
        else if (make == BOX_FINE) {                    // somebody kept the best things in here
            n = 0;
            for (short k = 1; k < count; k++) if (worth(some[k]) > worth(some[n])) n = k;
        }
        item *theItem = some[n];
        some[n] = some[--count];
        removeItemFromChain(theItem, floorItems);
        pmapAt(theItem->loc)->flags &= ~HAS_ITEM;
        here->inside[i] = theItem;
    }
    here->chest = where;
    here->make = make;
    here->tries = 0;
    here->jammed = false;
    here->secret = mimic ? CHEST_MIMIC : rand_percent(make == BOX_FINE ? 100 : make == BOX_IRON ? 40 : 12) ? rand_range(CHEST_NEEDLE, CHEST_BELL) : CHEST_PLAIN;
#ifdef LETHE_TEST
    if (lethe_force >= 20 && lethe_force < 30) here->secret = lethe_force - 20;
#endif
    here->secretKnown = false;
    here->picked = 0;
    pmapAt(where)->layers[DUNGEON] = make == BOX_WOOD ? WOODEN_BOX : make == BOX_IRON ? CHEST_CLOSED : FINE_CHEST;
    pmapAt(where)->layers[SURFACE] = NOTHING;
}

// Someone is gone for good. Forget them, or a stranger who happens to be put in the same place in memory would be taken for them.
void letheGone(const creature *monst) {
    beyondGone(monst);
    for (short i = 0; i < 50; i++) if (lethe.levels[i].owner == monst) lethe.levels[i].owner = NULL;
    if (lethe.grudge == monst) lethe.grudge = NULL;
}

/* ---------- The cells ---------- */

boolean letheCaged(const creature *monst) { return (monst->bookkeepingFlags & MB_CAPTIVE) && isPosInMap(monst->loc) && pmapAt(monst->loc)->layers[DUNGEON] == CELL_CLOSED; }

// A kind of monster that belongs on this level, can stand in a cell, and is worth being afraid of.
static short whoIsInThere(const short *already, short count) {
    long total = 0;
    for (short pass = 0; pass < 2; pass++) {
        long roll = pass ? rand_range(1, total) : 0;
        for (short i = 0; i < gameConst->numberHordes; i++) {
            const hordeType *h = &hordeCatalog[i];
            const creatureType *who = &monsterCatalog[h->leaderType];
            if (h->flags || h->spawnsIn || h->machine || h->frequency <= 0 || h->minLevel > rogue.depthLevel || h->maxLevel < rogue.depthLevel) continue;
            if ((who->flags & (MONST_RESTRICTED_TO_LIQUID | MONST_SUBMERGES | MONST_IMMOBILE | MONST_INANIMATE | MONST_INVISIBLE | MONST_INVULNERABLE | MONST_ATTACKABLE_THRU_WALLS)) || !who->damage.upperBound || (who->abilityFlags & MA_KAMIKAZE)) continue;
            short same = 0;
            for (short k = 0; k < count; k++) same += already[k] == h->leaderType;
            if (same > 1) continue;                 // never more than two of a kind
            if (!pass) total += h->frequency;
            else if ((roll -= h->frequency) <= 0) return h->leaderType;
        }
        if (!total) return MK_GOBLIN;
    }
    return MK_GOBLIN;
}

// Three times in four, whoever lived in a hidden room has left something small: what they had, or what they were waiting to give.
// Food left this way comes on top of what the dungeon owes you: you had to find the room first.
static item *leftBehind(short room) {
    item *gift = NULL;
    switch (room) {
        case LR_SCRIBE:                                         // enchanting is counted out elsewhere
            do { if (gift) deleteItem(gift); gift = generateItem(SCROLL, -1); } while (gift->kind == SCROLL_ENCHANTING);
            return gift;
        case LR_KEEPER:                                         // and so are life and strength
            do { if (gift) deleteItem(gift); gift = generateItem(POTION, -1); } while (gift->kind == POTION_LIFE || gift->kind == POTION_STRENGTH);
            return gift;
        case LR_SOLDIERS: {
            const boolean light = rand_percent(65);
            gift = generateItem(WEAPON, light ? DART : JAVELIN);
            gift->quantity = light ? rand_range(5, 9) : rand_range(2, 3);
            gift->enchant1 = 0;
            gift->flags &= ~(ITEM_CURSED | ITEM_RUNIC);
            return gift; }
        case LR_WORSHIPPER:
            gift = generateItem(GOLD, -1);
            gift->quantity = max(7, gift->quantity / 3);
            return gift;
        case LR_GARDENER: return generateItem(FOOD, FRUIT);
        case LR_PRISONER: gift = generateItem(FOOD, BREAD); gift->quantity = 1; return gift;
        case LR_COMPANION: gift = generateItem(FOOD, DRIED_MEAT); gift->quantity = 1; return gift;
        case LR_PAIR: { const boolean dried = rand_percent(50); gift = generateItem(FOOD, dried ? DRIED_MEAT : APPLE); gift->quantity = dried ? 1 : 2; return gift; }
    }
    return NULL;
}

static void leaveSomething(void) {
    if (HERE->room < 1 || HERE->room > LR_STORIES || !rand_percent(75)) return;
    pos mark = INVALID_POS, spots[DCOLS * DROWS], close[DCOLS * DROWS];
    short count = 0, by = 0;
    for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) if (pmap[i][j].layers[SURFACE] == THE_REMAINS) mark = (pos){ i, j };
    if (!isPosInMap(mark)) return;
    const boolean desk = HERE->room == LR_SCRIBE || HERE->room == LR_KEEPER;
    const short beside = HERE->room == LR_PRISONER ? MONSTER_CAGE_OPEN : HERE->room == LR_WORSHIPPER ? ALTAR_INERT : 0;       // the tray by the bars, the coins by the altar
    for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) {
        const pos p = { i, j };
        if (pmapAt(p)->machineNumber != pmapAt(mark)->machineNumber || (pmapAt(p)->flags & (HAS_ITEM | HAS_STAIRS)) || posEq(p, mark)) continue;
        if (!(desk ? pmapAt(p)->layers[DUNGEON] == SHOP_COUNTER
            : !cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY | T_OBSTRUCTS_ITEMS | T_PATHING_BLOCKER) && pmapAt(p)->layers[DUNGEON] != DOOR && passableArcCount(i, j) < 2)) continue;
        spots[count++] = p;
        for (short dir = 0; beside && dir < 4; dir++) { const pos q = posNeighborInDirection(p, dir); if (isPosInMap(q) && pmapAt(q)->layers[DUNGEON] == beside) { close[by++] = p; break; } }
    }
    if (!count) return;
    item *gift = leftBehind(HERE->room);
    if (!gift) return;
    gift->originDepth = rogue.depthLevel;
    placeItemAt(gift, by ? close[rand_range(0, by - 1)] : spots[rand_range(0, count - 1)]);
}

// The floor under the rope has to be able to carry the fire to it.
static void dryUnderRope(void) {
    for (short i = 1; i < DCOLS - 1; i++) for (short j = 1; j < DROWS - 1; j++) if (pmap[i][j].layers[DUNGEON] == HEMP_ROPE) for (short dir = 0; dir < 4; dir++) {
        const pos p = posNeighborInDirection((pos){ i, j }, dir);
        if (!cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY | T_OBSTRUCTS_SURFACE_EFFECTS | T_IS_FLAMMABLE)) pmapAt(p)->layers[SURFACE] = DEAD_GRASS;
    }
}

// The room was built with a lever, the key and some old bones. Now five cells are cut into its walls, and somebody is put in each.
static void fillCells(void) {
    pos lever = INVALID_POS;
    for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) if (pmap[i][j].layers[DUNGEON] == CELL_LEVER) lever = (pos){ i, j };
    if (!isPosInMap(lever)) return;
    const short room = pmapAt(lever)->machineNumber;
    short who[5], made = 0;
    pos cells[5];
    for (short dir = 0; dir < 4; dir++) {           // whoever pulled it last
        const pos p = posNeighborInDirection(lever, dir);
        if (isPosInMap(p) && pmapAt(p)->machineNumber == room && !cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY | T_OBSTRUCTS_SURFACE_EFFECTS)) pmapAt(p)->layers[SURFACE] = BONES;
    }
    // The small cage stands beside the lever.
    pos cage = INVALID_POS, beside = INVALID_POS;
    for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) if (pmap[i][j].machineNumber == room && pmap[i][j].layers[DUNGEON] == ALTAR_CAGE_RETRACTABLE) cage = (pos){ i, j };
    for (short far = 1; far <= 2 && !isPosInMap(beside); far++) for (short i = -far; i <= far; i++) for (short j = -far; j <= far; j++) {
        const pos p = { lever.x + i, lever.y + j };
        if (!isPosInMap(p) || pmapAt(p)->machineNumber != room || (abs(i) + abs(j)) < 2 || cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY | T_PATHING_BLOCKER) || (pmapAt(p)->flags & (HAS_ITEM | HAS_MONSTER | HAS_STAIRS))
            || passableArcCount(p.x, p.y) > 1 || pmapAt(p)->layers[DUNGEON] == DOOR || !openPathBetween(p, lever) || (HERE->chest.x && distanceBetween(p, HERE->chest) < 3)) continue;
        beside = p;
    }
    if (isPosInMap(cage) && isPosInMap(beside) && distanceBetween(cage, lever) > distanceBetween(beside, lever)) {
        item *key = itemAtLoc(cage);
        pmapAt(beside)->layers[DUNGEON] = ALTAR_CAGE_RETRACTABLE;
        pmapAt(beside)->layers[SURFACE] = NOTHING;
        pmapAt(beside)->flags |= IMPREGNABLE;
        pmapAt(cage)->layers[DUNGEON] = FLOOR;
        if (key) { pmapAt(cage)->flags &= ~HAS_ITEM; key->loc = beside; pmapAt(beside)->flags |= HAS_ITEM; }
    }
    for (short strict = 2; strict >= 0 && made < 5; strict--) {
        pos spots[DCOLS * 4];
        short count = 0;
        for (short i = 1; i < DCOLS - 1; i++) for (short j = 1; j < DROWS - 1; j++) {
            const pos p = { i, j };
            if (!cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY) || (pmapAt(p)->layers[DUNGEON] != WALL && pmapAt(p)->layers[DUNGEON] != GRANITE && pmapAt(p)->layers[DUNGEON] != TORCH_WALL)
                || (pmapAt(p)->machineNumber && pmapAt(p)->machineNumber != room) || distanceBetween(p, lever) < 1 + strict) continue;
            short inside = 0, outside = 0;
            for (short dir = 0; dir < 8; dir++) {
                const pos n = posNeighborInDirection(p, dir);
                const boolean solid = cellHasTerrainFlag(n, T_OBSTRUCTS_PASSABILITY) && !cellHasTMFlag(n, TM_IS_SECRET | TM_PROMOTES_WITH_KEY | TM_CONNECTS_LEVEL);
                const boolean ours = pmapAt(n)->machineNumber == room && (pmapAt(n)->flags & IS_IN_MACHINE);
                if (solid) continue;
                if (!ours || pmapAt(n)->layers[DUNGEON] == DOOR || pmapAt(n)->layers[DUNGEON] == LOCKED_DOOR) outside++;
                else if (dir < 4) inside++;
            }
            if (inside != 1 || outside) continue;
            boolean crowded = false;
            for (short k = 0; k < made; k++) crowded |= distanceBetween(p, cells[k]) <= strict;
            if (!crowded && count < DCOLS * 4) spots[count++] = p;
        }
        while (count && made < 5) {
            const short pick = rand_range(0, count - 1);
            const pos p = spots[pick];
            cells[made++] = p;
            short left = 0;
            for (short k = 0; k < count; k++) if (distanceBetween(spots[k], p) > strict) spots[left++] = spots[k];
            count = left;
        }
    }
    // A crooked room can run out of wall. The rest stand on the floor, against a wall, where they are in nobody's way.
    while (made < 5) {
        pos spots[DCOLS * DROWS];
        short count = 0;
        for (short i = 1; i < DCOLS - 1; i++) for (short j = 1; j < DROWS - 1; j++) {
            const pos p = { i, j };
            if (pmapAt(p)->machineNumber != room || cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY | T_PATHING_BLOCKER) || (pmapAt(p)->flags & (HAS_ITEM | HAS_MONSTER | HAS_PLAYER | HAS_STAIRS))
                || pmapAt(p)->layers[DUNGEON] == DOOR || distanceBetween(p, lever) < 3 || (HERE->chest.x && distanceBetween(p, HERE->chest) < 3) || passableArcCount(i, j) > 1) continue;
            boolean nearDoor = false;
            for (short dir = 0; dir < 8; dir++) { const pos n = posNeighborInDirection(p, dir); nearDoor |= pmapAt(n)->layers[DUNGEON] == DOOR || (pmapAt(n)->machineNumber != room && !cellHasTerrainFlag(n, T_OBSTRUCTS_PASSABILITY)); }
            if (!nearDoor) spots[count++] = p;
        }
        if (!count) break;
        cells[made] = spots[rand_range(0, count - 1)];
        pmapAt(cells[made++])->layers[DUNGEON] = CELL_CLOSED;
    }
    for (short k = 0; k < made; k++) {
        const pos p = cells[k];
        for (enum dungeonLayers layer = 0; layer < NUMBER_TERRAIN_LAYERS; layer++) pmapAt(p)->layers[layer] = layer == DUNGEON ? CELL_CLOSED : NOTHING;
        pmapAt(p)->machineNumber = room;
        pmapAt(p)->flags |= IS_IN_MACHINE | IMPREGNABLE | HAS_MONSTER;
        who[k] = whoIsInThere(who, k);
        creature *monst = generateMonster(who[k], false, false);
        monst->loc = p;
        monst->bookkeepingFlags |= MB_CAPTIVE;
        monst->creatureState = MONSTER_WANDERING;
        monst->machineHome = room;
        monst->spawnDepth = rogue.depthLevel;
    }
#ifdef LETHE_TEST
    if (lethe_trace) { printf("T cells depth %i made %i:", rogue.depthLevel, made); for (short k = 0; k < made; k++) printf(" %s", monsterCatalog[who[k]].monsterName); printf("\n"); }
#endif
}

void letheUncage(short machineNumber) {
    short count = 0;
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if (!(monst->bookkeepingFlags & MB_CAPTIVE) || monst->machineHome != machineNumber || monst->spawnDepth != rogue.depthLevel || pmapAt(monst->loc)->machineNumber != machineNumber
            || pmapAt(monst->loc)->layers[DUNGEON] != MONSTER_CAGE_OPEN) continue;
        monst->bookkeepingFlags &= ~MB_CAPTIVE;
        monst->creatureState = MONSTER_TRACKING_SCENT;
        monst->lastSeenPlayerAt = player.loc;
        monst->ticksUntilTurn = 100 + 20 * count++;
        refreshDungeonCell(monst->loc);
    }
    if (!count) return;
    remember(6, "pulled a lever on depth %i, and let everything out", rogue.depthLevel);
    rogue.disturbed = true;
}

void letheLevelReady(void) {
    letheLevel *here = HERE;
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if (monst->bookkeepingFlags & MB_CAPTIVE) letheChristen(monst);
    }
    leaveSomething();
    fillCells();
    dryUnderRope();
    letheArrived();
    legendsArrive();
#ifdef LETHE_TEST
    if (lethe_force == 60) {            // a level that is all known, with a prisoner by the stairs
        for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) if (!cellHasTerrainFlag((pos){ i, j }, T_OBSTRUCTS_PASSABILITY) || cellHasTMFlag((pos){ i, j }, TM_CONNECTS_LEVEL)) pmap[i][j].flags |= MAGIC_MAPPED;
        pmapAt(rogue.downLoc)->flags |= DISCOVERED;
        pos p;
        getQualifyingLocNear(&p, player.loc, true, 0, T_PATHING_BLOCKER, HAS_PLAYER | HAS_MONSTER | HAS_STAIRS | HAS_ITEM, false, false);
        creature *m = spawnHorde(0, p, 0, (HORDE_MACHINE_KENNEL | HORDE_LEADER_CAPTIVE));
        if (m) letheChristen(m);
    }
#endif
    here->owner = NULL;
    if (!here->chest.x || here->secret == CHEST_MIMIC || !rand_percent(30)) return;
    short count = 0;
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if (lethePerson(monst) && !(monst->bookkeepingFlags & (MB_CAPTIVE | MB_FOLLOWER | MB_IS_DORMANT))
            && !(monst->info.flags & (MONST_RESTRICTED_TO_LIQUID | MONST_IMMOBILE | MONST_INANIMATE))
            && !(pmapAt(monst->loc)->flags & IS_IN_MACHINE) && rand_range(0, count++) == 0) here->owner = monst;
    }
    if (here->owner) strcpy(here->ownerName, here->owner->info.monsterName);
}

// How quiet your own hands are: what you wear, not where you stand. The closest thing here to nimble fingers.
static short pickChance(void) {
    short quiet = rogue.stealthBonus - armorStealthAdjustment(rogue.armor);
    if (rogue.armor && (rogue.armor->flags & ITEM_RUNIC) && rogue.armor->enchant2 == A_SILENCE) quiet += netEnchant(rogue.armor) / FP_FACTOR;
    return clamp(25 + 10 * quiet + (HERE->make == BOX_WOOD ? 20 : HERE->make == BOX_FINE ? -10 : 0), 5, 90);
}

static void describeChest(char *buf) {
    static const char *const honest[] = { "Dust lies thick on the lid.", "One of its hinges has rusted almost through.", "The wood is split along one side, and mended with wire.", "A spider has lived in the keyhole for some time." };
    static const char *const armed[] = { "The keyhole is a good deal cleaner than the rest of it.", "The floor around it is marked, as if people had left in a hurry.", "One of the rivets on the lid is not quite the same color as the others.", "A hair has been laid across the lid, and it is still there." };
    static const char *const alive[] = { "There is no dust on it at all.", "The grain of the wood is very like the grain of skin.", "It stands a little closer to the way in than you would have put it.", "Its corners are not quite square, and they are not quite still." };
    const letheLevel *here = HERE;
    strcpy(buf, here->make == BOX_WOOD ? "A plain wooden box with a cheap lock. " : here->make == BOX_FINE ? "A fine chest, inlaid with silver. Its lock is a small masterpiece. " : "An iron-bound chest, locked. ");
    strcat(buf, here->secret == CHEST_MIMIC ? PICK(alive, 11) : here->secret != CHEST_PLAIN ? PICK(armed, 11) : PICK(honest, 11));
    if (here->secretKnown) strcat(buf, here->secret == CHEST_MIMIC ? "\n\nIt is breathing." : "\n\nThere was a trap in the lock. You have dealt with it.");
    if (here->owner) sprintf(buf + strlen(buf), "\n\nA mark is scratched on the lid. It belongs to %s %s, who would not like you to touch it.", isVowelish(here->ownerName) ? "an" : "a", here->ownerName);
    if (here->jammed) { strcat(buf, "\n\nThe lock is jammed for good. There is only one way left into it, and everything nearby will hear it."); return; }
    const short chance = pickChance();
    strcat(buf, "\n\n");
    strcat(buf, chance >= 70 ? "Your hands are quiet enough to talk this lock into anything." : chance >= 45 ? "You have a fair chance with this lock." : chance >= 20 ? "You might manage this lock, with some luck." : "Your hands are far too loud for this lock.");
    strcat(buf, " If you slip it may bite you, or jam. Smashing it is quick, wakes whatever is near, and can break something inside.");
}

static void scatter(item *theItem, pos from) {
    pos where;
    getQualifyingLocNear(&where, from, true, 0, (T_OBSTRUCTS_ITEMS | T_PATHING_BLOCKER), (HAS_ITEM | HAS_PLAYER | HAS_STAIRS), false, false);
    placeItemAt(theItem, where);
    uiEvent("throw", from, where, 1, theItem);
    refreshDungeonCell(where);
}

static void sendHunters(void) {     // something that was not here hears of you
    const short depth = rogue.depthLevel;
    rogue.depthLevel = min(gameConst->amuletLevel - 1, depth);
    pos where;
    short tries = 0;
    do randomMatchingLocation(&where, FLOOR, NOTHING, -1);
    while (++tries < 100 && (distanceBetween(where, player.loc) < 12 || (pmapAt(where)->flags & (HAS_MONSTER | IN_FIELD_OF_VIEW | IS_IN_MACHINE))));
    creature *leader = spawnHorde(0, where, (HORDE_IS_SUMMONED | HORDE_MACHINE_ONLY | HORDE_LEADER_CAPTIVE | HORDE_NO_PERIODIC_SPAWN), 0);
    rogue.depthLevel = depth;
    if (leader) {
        wakeUp(leader);
        leader->creatureState = MONSTER_TRACKING_SCENT;
    }
}

// What a lock does to a hand that slips.
static void springTrap(void) {
    letheLevel *here = HERE;
    const pos chest = here->chest;
    uiEvent("trap", player.loc, chest, 0, NULL);
    switch (here->secret) {
        case CHEST_GAS: {
            messageWithColor("a glass bulb breaks inside the lock, and your head begins to swim!", &badMessageColor, 0);
            dungeonFeature gas = dungeonFeatureCatalog[DF_CONFUSION_GAS_TRAP_CLOUD];
            gas.description[0] = '\0';          // we have said it already
            spawnDungeonFeature(chest.x, chest.y, &gas, true, false);
            here->secret = CHEST_PLAIN;         // spent
            break;
        }
        case CHEST_BELL:
            messageWithColor("a bell begins to ring inside the lid!", &badMessageColor, 0);
            aggravateMonsters(DCOLS, chest.x, chest.y, &gray);
            here->secret = CHEST_PLAIN;
            break;
        default:
            messageWithColor(here->secret == CHEST_NEEDLE ? "a needle in the lock pricks your hand. It is poisoned!" : "the lock snaps shut on your finger, and it is filthy.", &badMessageColor, 0);
            addPoison(&player, here->secret == CHEST_NEEDLE ? 5 + rogue.depthLevel : 3 + rogue.depthLevel / 2, 1);
            break;
    }
    rogue.disturbed = true;
}

enum { BY_LOCK = 0, BY_FORCE, BY_MAGIC };
static void openChest(short how) {
    const boolean smashed = how == BY_FORCE;
    letheLevel *here = HERE;
#ifdef LETHE_TEST
    extern boolean lethe_trace;
    if (lethe_trace) printf("T chest smashed%i secret%i known%i owner%i halluc%i\n", smashed, here->secret, here->secretKnown, here->owner != NULL, player.status[STATUS_HALLUCINATING]);
#endif
    const pos chest = here->chest;
    char buf[COLS * 3], name[COLS * 3];

    letheCount(T_CHESTS);
    if (here->secret == CHEST_MIMIC) {
        item *inside = here->inside[0];
        pmapAt(chest)->layers[DUNGEON] = FLOOR;
        here->chest = (pos){ 0, 0 };
        creature *mimic = generateMonster(MK_MIMIC, false, false);
        const short d = rogue.depthLevel;       // it grows with what it has been eating
        mimic->info.maxHP = mimic->currentHP = 18 + d * 5;
        mimic->info.defense = 10 + d * 3;
        mimic->info.accuracy = 90 + d * 5;
        mimic->info.damage = (randomRange){ 2 + d / 2, 5 + d * 5 / 4, 2 };
        mimic->loc = chest;
        mimic->carriedItem = inside;
        mimic->creatureState = MONSTER_TRACKING_SCENT;
        mimic->ticksUntilTurn = here->secretKnown ? 200 : 50;
        pmapAt(chest)->flags |= HAS_MONSTER;
        refreshDungeonCell(chest);
        uiEvent("trap", player.loc, chest, 0, NULL);
        remember(5, "opened a chest on depth %i that had teeth in it", rogue.depthLevel);
        messageWithColor("the lid opens by itself, and it has teeth!", &badMessageColor, 0);
        rogue.disturbed = true;
        return;
    }

    pmapAt(chest)->layers[DUNGEON] = CHEST_OPENED;
    refreshDungeonCell(chest);
    uiEvent(how != BY_LOCK ? "smash" : "unlock", player.loc, chest, 0, NULL);
    messageWithColor(smashed ? "the chest breaks open, loudly." : how == BY_MAGIC ? "the lock of the chest falls to dust, and the lid comes up." : "the lock gives, and the lid comes up.", &itemMessageColor, 0);
    for (short i = 0; i < CHEST_MAX_ITEMS; i++) {
        item *theItem = here->inside[i];
        if (!theItem) continue;
        here->inside[i] = NULL;
        if (smashed && rand_percent(theItem->category & POTION ? 35 : 15)) {
            itemName(theItem, name, false, true, NULL);
            sprintf(buf, "%s does not survive it.", name);
            upperCase(buf);
            messageWithColor(buf, &badMessageColor, 0);
            uiEvent(theItem->category & POTION ? "shatter" : "smash", chest, chest, 0, theItem);
            deleteItem(theItem);
        } else scatter(theItem, chest);
    }
    if (smashed) aggravateMonsters(DCOLS / 3, chest.x, chest.y, &gray);
    if (how != BY_LOCK && !here->secretKnown && (here->secret == CHEST_GAS || here->secret == CHEST_BELL)) springTrap();
    if (here->owner) {
        for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
            creature *monst = nextCreature(&it);
            if (monst != here->owner || monst->creatureState == MONSTER_ALLY || (monst->bookkeepingFlags & MB_CAPTIVE)) continue;
            wakeUp(monst);
            monst->creatureState = MONSTER_TRACKING_SCENT;
            sprintf(buf, "somewhere, %s %s knows that its chest is open.", isVowelish(here->ownerName) ? "an" : "a", here->ownerName);
            messageWithColor(buf, &badMessageColor, 0);
        }
        here->owner = NULL;
    }
    here->chest = (pos){ 0, 0 };
}

/* ---------- Walking into things ---------- */

// Up to two things to do about it, or neither. The answer goes into the recording, so that a replay gives the same one.
static const char *thirdChoice = "Leave it";
static short choose(char *prompt, const char *first, const char *second) {
    if (rogue.playbackMode) {
        rogueEvent theEvent;
        do nextBrogueEvent(&theEvent, false, false, false); while (theEvent.eventType != KEYSTROKE && !rogue.gameHasEnded && rogue.playbackMode);
        return theEvent.param1 == '2' ? 2 : 1;
    }
    if (rogue.autoPlayingLevel) return 0;
    const char *const labels[3] = { first, second, thirdChoice };
    brogueButton buttons[3] = {{{0}}};
    short count = 0;
    for (short i = 0; i < 3; i++) {
        uiChoices[i][0] = '\0';
        if (!labels[i]) continue;
        initializeButton(&buttons[count]);
        sprintf(buttons[count].text, "  %s  ", labels[i]);
        strcpy(uiChoices[i], labels[i]);
        buttons[count].hotkey[0] = i == 2 ? ESCAPE_KEY : '1' + i;
        if (i == 2) { buttons[count].hotkey[1] = 'n'; buttons[count].hotkey[2] = ACKNOWLEDGE_KEY; }
        buttons[count].flags |= (B_WIDE_CLICK_AREA | B_KEYPRESS_HIGHLIGHT);
        count++;
    }
    const SavedDisplayBuffer rbuf = saveDisplayBuffer();
    strncpy(uiAskText, prompt, sizeof(uiAskText) - 1);
    uiAskItems[0] = '\0';
    const short answer = printTextBox(prompt, COLS/3, ROWS/3, COLS/3, &white, &interfaceBoxColor, buttons, count);
    uiAskText[0] = '\0';
    for (short i = 0; i < 3; i++) uiChoices[i][0] = '\0';
    restoreDisplayBuffer(&rbuf);
    if (answer < 0 || answer == count - 1) return 0;
    recordKeystroke('1' + answer, false, false);
    return answer + 1;
}

short letheChoose(char *prompt, const char *first, const char *second, const char *third) {
    thirdChoice = third;
    const short answer = choose(prompt, first, second);
    thirdChoice = "Leave it";
    return answer;
}

static void bumpChest(boolean *acted) {
    letheLevel *here = HERE;
    char text[COLS * 10];
    describeChest(text);
    if (here->jammed) {
        if (!choose(text, "Smash it open", NULL)) return;
        *acted = true;
        openChest(BY_FORCE);
        playerTurnEnded();
        return;
    }
    const short answer = choose(text, here->picked ? "Go on picking the lock" : here->tries ? "Try the lock again" : "Pick the lock", "Smash it open");
    if (!answer) return;
    *acted = true;
    if (answer == 2) {
        openChest(BY_FORCE);
        playerTurnEnded();
        return;
    }
    if (!here->picked) message(here->tries ? "you try again." : "you kneel down and start on the lock.", 0);
    rogue.disturbed = false;
    while (here->picked < CHEST_PICK_TURNS) {
        here->picked++;
        rogue.justSearched = true;                  // kneeling and quiet: as hard to notice as searching
        uiEvent("pick", player.loc, here->chest, here->picked, NULL);
        playerTurnEnded();
        if (rogue.gameHasEnded || player.currentHP <= 0) return;
        // What makes you look up is not always the same in a replay, so a replay goes by what is written.
        extern boolean letheTurnFollows(void);
        if ((rogue.playbackMode ? !letheTurnFollows() : rogue.disturbed) && here->picked < CHEST_PICK_TURNS) {
            message("you look up from the lock.", 0);
            return;
        }
    }
    here->picked = 0;
    here->tries++;
    if (here->secret == CHEST_MIMIC || rand_percent(pickChance())) { openChest(BY_LOCK); return; }
    switch (rand_range(1, 3)) {
        case 1:
            message("the pick slips. Nothing is lost but time.", 0);
            break;
        case 2:
            if (here->secretKnown) message("the pick slips, past the trap that you have already dealt with.", 0);
            else springTrap();
            break;
        default:
            here->jammed = true;
            uiEvent("knock", player.loc, here->chest, 0, NULL);
            messageWithColor("something breaks off inside the lock. It is jammed for good.", &badMessageColor, 0);
            break;
    }
}

static void bumpVoice(pos door, boolean *acted) {
    static const char *const honest[] = {
        "Is someone there? I will not tell you that I am worth the trouble. I have been in here a long time, and I would like to not be.",
        "Please. I can hear you breathing. I am hurt, and chained, and I do not know who you are.",
        "If you mean to rob me, there is nothing. If you do not, there is a bar on your side of the door.",
        "They put me in here and forgot which door. You need not promise me anything. Only open it.",
    };
    static const char *const lying[] = {
        "There you are! We have been waiting for you. We know the way you came, and we know what you are looking for.",
        "Hello, friend. It is quite safe in here. Come in, and come in close. There is only me.",
        "Open the door and you shall have gold, as much as you can lift. You are tired. You have been hurt. We can tell.",
        "It is your mother, dear. It is so cold in here. Open the door.",
    };
    char text[COLS * 10];
    sprintf(text, "The door is barred from this side. As you reach it, a voice says through the wood:\n\n\"%s\"", HERE->liar ? PICK(lying, 21) : PICK(honest, 21));
    if (!choose(text, "Lift the bar", NULL)) return;
    *acted = true;
    pmapAt(door)->layers[DUNGEON] = OPEN_DOOR;
    refreshDungeonCell(door);
    updateVision(true);
    uiEvent("unlock", player.loc, door, 0, NULL);
    if (HERE->liar) {
        remember(5, "believed a voice behind a door on depth %i", rogue.depthLevel);
        messageWithColor("the voice laughs, and it is not one voice.", &badMessageColor, 0);
        for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
            creature *monst = nextCreature(&it);
            if (pmapAt(monst->loc)->machineNumber == pmapAt(door)->machineNumber) alertMonster(monst);
        }
    } else message("the bar comes up. The voice stops, as if it had not expected that.", 0);
    playerTurnEnded();
}

boolean letheCanBump(pos loc) { return IS_CHEST(pmapAt(loc)->layers[DUNGEON]) || cellHasTerrainType(loc, VOICE_DOOR) || beyondBumps(loc); }

boolean letheForceChest(pos loc) {
    if (!IS_CHEST(pmapAt(loc)->layers[DUNGEON]) || !posEq(HERE->chest, loc)) return false;
    openChest(BY_MAGIC);
    return true;
}

/* ---------- Sanctuary ---------- */

void letheSanctify(void) {
    letheDesecrate();                               // one at a time
    HERE->sanctuary = true;
    for (short i = -1; i <= 1; i++) for (short j = -1; j <= 1; j++) {
        const pos p = { player.loc.x + i, player.loc.y + j };
        if (!isPosInMap(p) || cellHasTerrainFlag(p, T_OBSTRUCTS_SURFACE_EFFECTS)) continue;
        pmapAt(p)->layers[SURFACE] = SACRED_GLYPH;
        refreshDungeonCell(p);
    }
    createFlare(player.loc.x, player.loc.y, EMPOWERMENT_LIGHT);
    // Whatever was already beside you is put outside.
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if (!cellHasTerrainFlag(monst->loc, T_SACRED) || distanceBetween(monst->loc, player.loc) > 1 || monst->creatureState == MONSTER_ALLY
            || (monst->bookkeepingFlags & MB_CAPTIVE) || (monst->info.flags & (MONST_IMMOBILE | MONST_INVULNERABLE | MONST_RESTRICTED_TO_LIQUID | MONST_ATTACKABLE_THRU_WALLS))) continue;
        const pos to = getQualifyingPathLocNear(monst->loc, true, T_DIVIDES_LEVEL, 0, avoidedFlagsForMonster(&(monst->info)) | T_SACRED, HAS_MONSTER | HAS_PLAYER | HAS_STAIRS, true);
        if (!isPosInMap(to)) continue;
        const pos from = monst->loc;
        pmapAt(from)->flags &= ~HAS_MONSTER;
        monst->loc = to;
        pmapAt(to)->flags |= HAS_MONSTER;
        monst->bookkeepingFlags &= ~MB_SEIZING;
        monst->ticksUntilTurn = max(monst->ticksUntilTurn, 100);
        refreshDungeonCell(from);
        refreshDungeonCell(to);
        applyInstantTileEffectsToCreature(monst);
    }
    player.bookkeepingFlags &= ~MB_SEIZED;
    updateVision(true);
}

void letheDesecrate(void) {
    if (!HERE->sanctuary) return;
    HERE->sanctuary = false;
    for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) if (pmap[i][j].layers[SURFACE] == SACRED_GLYPH) {
        pmap[i][j].layers[SURFACE] = NOTHING;
        refreshDungeonCell((pos){ i, j });
    }
    updateVision(true);
    message("the glyphs around you go out.", 0);
    uiEvent("snuff", player.loc, player.loc, 0, NULL);
}

/* ---------- Doors ---------- */

static const char *whichWay(pos from, pos to) {
    const short x = to.x - from.x, y = to.y - from.y;
    static const char *const names[3][3] = { { "northwest", "north", "northeast" }, { "west", "nearby", "east" }, { "southwest", "south", "southeast" } };
    return names[abs(y) * 2 < abs(x) ? 1 : y < 0 ? 0 : 2][abs(x) * 2 < abs(y) ? 1 : x < 0 ? 0 : 2];
}

// Every door has a voice of its own and keeps it: how many squares away it is heard, through walls and all.
#ifdef LETHE_TEST
short lethe_voice = -1;
#endif
short letheDoorVoice(pos door) {
#ifdef LETHE_TEST
    if (lethe_voice >= 0) return lethe_voice;
#endif
    const short roll = hash(rogue.depthLevel, 7000 + door.x + door.y * DCOLS) % 100;
    return roll < 25 ? 0 : roll < 85 ? 2 : 5;
}

// How far it carries when this one opens it. The mail of silence keeps any door quiet.
static short doorReach(pos door, const creature *opener) {
    if (opener == &player && rogue.armor && (rogue.armor->flags & ITEM_RUNIC) && rogue.armor->enchant2 == A_SILENCE && !player.status[STATUS_DONNING]) return 0;
    return letheDoorVoice(door);
}
short letheDoorHeard(pos door) { return doorReach(door, &player); }

// What is awake comes to look at the door; what sleeps wakes one time in three. Neither knows about you yet.
void letheDoor(pos door, const creature *opener) {
    const short reach = doorReach(door, opener);
    if (!reach) return;
    if (opener != &player && opener->creatureState != MONSTER_ALLY) {
        if (distanceBetween(door, player.loc) <= reach && !playerCanSee(door.x, door.y) && !canSeeMonster(opener) && !(opener->bookkeepingFlags & MB_CAPTIVE)) {
            char buf[COLS];
            sprintf(buf, "a door %s, somewhere %s.", reach > 2 ? "shrieks" : "creaks", whichWay(player.loc, door));
            message(buf, 0);
            uiEvent("creak", door, door, reach, NULL);
        }
        return;
    }
    const creature *asked[60];
    short count = 0;
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if (distanceBetween(monst->loc, door) > reach) continue;
        creature *head = (monst->bookkeepingFlags & MB_FOLLOWER) && monst->leader && monst->leader != &player ? monst->leader : monst;
        if (head->creatureMode != MODE_NORMAL || (head->creatureState != MONSTER_SLEEPING && head->creatureState != MONSTER_WANDERING)
            || (head->bookkeepingFlags & MB_CAPTIVE) || head->status[STATUS_PARALYZED] || head->status[STATUS_ENTRANCED]
            || (head->info.flags & (MONST_ALWAYS_HUNTING | MONST_IMMOBILE | MONST_INANIMATE | MONST_INVULNERABLE | MONST_GETS_TURN_ON_ACTIVATION | MONST_RESTRICTED_TO_LIQUID))) continue;
        boolean again = false;                      // a pack listens as one
        for (short i = 0; i < count; i++) again |= asked[i] == head;
        if (again || count >= 60) continue;
        asked[count++] = head;
        if (head->creatureState == MONSTER_SLEEPING) {
            if (!rand_percent(33)) continue;
            for (creatureIterator it2 = iterateCreatures(monsters); hasNextCreature(it2);) {
                creature *other = nextCreature(&it2);
                if ((other != head && !((other->bookkeepingFlags & MB_FOLLOWER) && other->leader == head)) || other->creatureState != MONSTER_SLEEPING) continue;
                other->creatureState = MONSTER_WANDERING;
                other->ticksUntilTurn = max(100, other->ticksUntilTurn);
            }
        }
        head->heardAt = door;
        head->curious = 20;
        if (canSeeMonster(head)) uiEvent("heard", head->loc, head->loc, 0, NULL);
#ifdef LETHE_TEST
        if (lethe_trace) printf("T door (%i,%i) reach %i heard by %s at (%i,%i)\n", door.x, door.y, reach, head->info.monsterName, head->loc.x, head->loc.y);
#endif
    }
}

boolean letheBump(pos loc, boolean *acted) {
    *acted = false;
    extern short letheHold;
    if (!letheCanBump(loc)) return false;
    letheHold++;                    // one answer, up to eight turns
    if (beyondBumps(loc)) beyondBump(loc, acted); else if (IS_CHEST(pmapAt(loc)->layers[DUNGEON])) bumpChest(acted); else bumpVoice(loc, acted);
    letheHold--;
    return true;
}

boolean letheMayTake(pos loc) {
    if (!cellHasTerrainType(loc, PRICE_ALTAR) || !itemAtLoc(loc) || numberOfItemsInPack() >= MAX_PACK_ITEMS) return true;
    if (player.info.maxHP <= 10) {
        message("you have too little left to pay with.", 0);
        return false;
    }
    return confirm("Take it, and give up 10 health for good?", false);
}

static void payToll(item *theItem) {
    remember(6, "gave up part of yourself to the boatman on depth %i", rogue.depthLevel);
    strcpy(theItem->past, "You paid for it with 10 health, for good.");
    player.info.maxHP -= 10;
    player.currentHP = max(1, min(player.currentHP, player.info.maxHP));
    messageWithColor("something is taken out of you, neatly, like a coin out of a purse. (-10 maximum health)", &badMessageColor, 0);
    uiEvent("toll", player.loc, player.loc, 10, NULL);
}

static void weigh(pos pan, const item *taken) {
    pos other = INVALID_POS;
    for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) if (cellHasTerrainType((pos){ i, j }, SCALE_EMPTY)) other = (pos){ i, j };
    if (!isPosInMap(other)) return;
    item *given = itemAtLoc(other);
    char buf[COLS * 3], name[COLS * 3];
    pmapAt(pan)->layers[DUNGEON] = SCALE_DONE;
    pmapAt(other)->layers[DUNGEON] = SCALE_DONE;
    if (given && given != taken && !given->quiverNumber && isEquipment(given) == isEquipment(taken) && (isEquipment(given) || (given->category & (STAFF | RING | CHARM | WAND)))) {
        itemName(given, name, false, false, NULL);
        sprintf(buf, "the scales settle, level. Your %s %s gone.", name, given->quantity > 1 ? "are" : "is");
        messageWithColor(buf, &itemMessageColor, 0);
        removeItemFromChain(given, floorItems);
        pmapAt(other)->flags &= ~HAS_ITEM;
        deleteItem(given);
        uiEvent("unlock", other, other, 0, NULL);
    } else {
        remember(5, "cheated the scales on depth %i", rogue.depthLevel);
        messageWithColor("the scales tip with a crash that goes all the way down. Something has been told about you.", &badMessageColor, 0);
        uiEvent("trap", pan, pan, 0, NULL);
        aggravateMonsters(DCOLS, pan.x, pan.y, &gray);
        sendHunters();
        sendHunters();
    }
    refreshDungeonCell(pan);
    refreshDungeonCell(other);
}

static void rob(pos altar) {
    const short taken = ++HERE->taken;
    pmapAt(altar)->layers[DUNGEON] = ALTAR_INERT;
    refreshDungeonCell(altar);
    if (taken == 1) message("nothing happens. You were told that much.", 0);
    else if (taken == 2) {
        remember(5, "read TAKE ONE, on depth %i, and took two", rogue.depthLevel);
        messageWithColor("the walls let out a long breath, and it stinks!", &badMessageColor, 0);
        uiEvent("trap", altar, altar, 0, NULL);
        spawnDungeonFeature(altar.x, altar.y, &dungeonFeatureCatalog[DF_POISON_GAS_CLOUD_POTION], true, false);
    } else {
        messageWithColor("a bell starts to toll, somewhere below, and does not stop.", &badMessageColor, 0);
        uiEvent("trap", altar, altar, 0, NULL);
        aggravateMonsters(DCOLS, altar.x, altar.y, &gray);
        sendHunters();
    }
}

void lethePickedUp(pos loc, item *theItem) {
    if (cellHasTerrainType(loc, GREEDY_ALTAR)) rob(loc);
    else if (cellHasTerrainType(loc, SCALE_LADEN)) weigh(loc, theItem);
    else if (cellHasTerrainType(loc, PRICE_ALTAR)) {
        pmapAt(loc)->layers[DUNGEON] = ALTAR_INERT;
        payToll(theItem);
    }
}

void letheSearched(short strength) {
    letheLevel *here = HERE;
    if (!here->chest.x || here->secret == CHEST_PLAIN || here->secretKnown || strength < 70 || distanceBetween(player.loc, here->chest) > 1) return;
    if (!rand_percent(strength / 2)) return;
    here->secretKnown = true;
    uiEvent("find", player.loc, here->chest, 0, NULL);
    messageWithColor(here->secret == CHEST_MIMIC ? "you look at the chest for long enough to see it breathe." : "you find a trap in the lock of the chest, and quietly bend it out of the way.", &itemMessageColor, 0);
}

boolean letheDescribe(char *buf, pos loc) {
    char title[COLS];
    if (IS_CHEST(pmapAt(loc)->layers[DUNGEON])) describeChest(buf);
    else if (cellHasTerrainType(loc, THE_REMAINS) && pmapAt(loc)->flags & IS_IN_MACHINE && HERE->room) tellRoom(title, buf, rogue.depthLevel);
    else if (cellHasTerrainType(loc, VOICE_DOOR)) strcpy(buf, "A heavy door with a bar across it, on this side. Whoever barred it wanted something to stay in.");
    else if (cellHasTerrainType(loc, HEMP_ROPE)) strcpy(buf, "An old hemp rope runs down out of a slot in the wall and is made fast to a ring, well above your reach. It is stretched as tight as a bowstring. With your hand on the stones beside it, you can feel something shift behind them.");
    else if (cellHasTerrainType(loc, ROPE_BURNT)) strcpy(buf, "What is left of a rope, and the great stone that used to hang from it.");
    else if (cellHasTerrainType(loc, CELL_LEVER)) strcpy(buf, "One lever. The chains that run from it go to every cage in the room, the small one and the big ones. The bones under it do not look as if they got very far.");
    else if (cellHasTerrainType(loc, GREEDY_ALTAR)) strcpy(buf, itemAtLoc(loc) ? "An altar, with nothing at all to stop you." : "An altar.");
    else if (cellHasTerrainType(loc, SCALE_EMPTY) || cellHasTerrainType(loc, SCALE_LADEN)) strcpy(buf, notices[LR_SCALES].text);
    else if (cellHasTerrainType(loc, PRICE_ALTAR)) strcpy(buf, notices[LR_PRICE].text);
    else return false;
    return buf[0] != '\0';
}

// The first time you set eyes on whoever is lying there, you learn what there is to learn.
void letheTurn(void) {
#ifdef LETHE_TEST
    { extern boolean lethe_trace; if (lethe_trace) { long sum = 0; for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) { creature *m = nextCreature(&it); sum = sum * 31 + m->loc.x * 100 + m->loc.y + m->currentHP * 7; } printf("T %lu d%i %i,%i hp%i gold%li mon%li picked%i\n", rogue.absoluteTurnNumber, rogue.depthLevel, player.loc.x, player.loc.y, player.currentHP, rogue.gold, sum, HERE->picked); } }
    if (lethe_force == 50 || lethe_force == 60 || (lethe_force > 70 && lethe_force < 91)) { player.info.maxHP = max(player.info.maxHP, 300); player.currentHP = player.info.maxHP; player.status[STATUS_NUTRITION] = STOMACH_SIZE; }      // a tester who does not die
#endif
    letheLevel *here = HERE;
    if (here->sanctuary && !cellHasTerrainFlag(player.loc, T_SACRED)) letheDesecrate();
    letheEndingTurn();
    letheRemembers();
    beyondTurn();
    if (!rogue.gameHasEnded) trickTurn();
    if (rogue.gameHasEnded || !here->room || here->met) return;
    for (short i = max(0, player.loc.x - 9); i <= min(DCOLS - 1, player.loc.x + 9); i++) {
        for (short j = max(0, player.loc.y - 9); j <= min(DROWS - 1, player.loc.y + 9); j++) {
            if (!cellHasTerrainType((pos){ i, j }, THE_REMAINS) || !playerCanDirectlySee(i, j) || !(pmap[i][j].flags & IS_IN_MACHINE)) continue;
            char title[COLS], text[COLS * 20], buf[COLS * 2];
            here->met = true;
            rogue.disturbed = true;
            tellRoom(title, text, rogue.depthLevel);
            if (!title[0]) return;
            sprintf(buf, "Someone was here. (%s)", title);
            messageWithColor(buf, &tellingColor, 0);
            uiStory(title, text, (pos){ i, j });
            if (here->room <= LR_STORIES) {
                static const char *const found[] = { "", "found the shop that %s kept, on depth %i", "found the last watch of %s, on depth %i", "found where %s had been waiting, on depth %i", "found what was left of %s, who prayed, on depth %i",
                    "found the cell of %s, on depth %i", "read what %s had written on the walls of depth %i", "found %s, and a good dog, on depth %i", "walked in the garden %s made, on depth %i" };
                remember(3, found[here->room], names[hash(rogue.depthLevel, 1) % (sizeof(names) / sizeof(*names))], rogue.depthLevel);
            }
            return;
        }
    }
}

#ifdef LETHE_TEST
/* ---------- Checking the rooms (test builds only) ---------- */

static short flood(boolean seen[DCOLS][DROWS], pos from, boolean ourDoorOpen, boolean chestGone) {
    static pos queue[DCOLS * DROWS];
    short head = 0, tail = 0;
    memset(seen, 0, sizeof(boolean) * DCOLS * DROWS);
    queue[tail++] = from;
    seen[from.x][from.y] = true;
    while (head < tail) {
        const pos p = queue[head++];
        for (short dir = 0; dir < 8; dir++) {
            const pos n = posNeighborInDirection(p, dir);
            if (!isPosInMap(n) || seen[n.x][n.y] || (dir > 3 && diagonalBlocked(p.x, p.y, n.x, n.y, false))) continue;
            const enum tileType t = pmapAt(n)->layers[DUNGEON];
            const boolean mine = (t == SECRET_DOOR || t == VOICE_DOOR) && pmapAt(n)->machineNumber && pmapAt(n)->machineNumber == lethe.levels[0].room;     // see below
            boolean pass = !cellHasTerrainFlag(n, T_OBSTRUCTS_PASSABILITY) || t == SECRET_DOOR || (tileCatalog[t].mechFlags & (TM_PROMOTES_WITH_KEY | TM_CONNECTS_LEVEL)) != 0
                || t == WOODEN_BARRICADE || t == STATUE_INERT_DOORWAY || t == STATUE_DORMANT_DOORWAY;
            if (mine) pass = ourDoorOpen;
            if (IS_CHEST(t)) pass = chestGone;
            if (!pass) continue;
            seen[n.x][n.y] = true;
            queue[tail++] = n;
        }
    }
    return tail;
}

static void auditKeyRooms(void) {
    pos mark = INVALID_POS;
    for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) if (pmap[i][j].layers[DUNGEON] == HEMP_ROPE || pmap[i][j].layers[DUNGEON] == CELL_LEVER) mark = (pos){ i, j };
    if (!isPosInMap(mark)) return;
    const boolean rope = pmapAt(mark)->layers[DUNGEON] == HEMP_ROPE;
    const short room = pmapAt(mark)->machineNumber;
    short cages = 0, cells = 0, keys = 0, people = 0, fuel = 0, floorN = 0;
    char problems[200] = "", names[300] = "";
    for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) if (pmap[i][j].machineNumber == room) {
        const pos p = { i, j };
        if (pmap[i][j].layers[DUNGEON] == ALTAR_CAGE_RETRACTABLE) { cages++; item *k = itemAtLoc(p); if (k) keys++; }
        if (!cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY)) floorN++;
        if (pmap[i][j].layers[DUNGEON] == CELL_CLOSED) { cells++; creature *m = monsterAtLoc(p); if (m) { people++; strcat(names, " "); strcat(names, m->info.monsterName); if (!letheCaged(m)) strcat(problems, " loose"); } }
    }
    for (short dir = 0; dir < 4; dir++) { const pos p = posNeighborInDirection(mark, dir); if (isPosInMap(p) && pmapAt(p)->machineNumber == room && cellHasTerrainFlag(p, T_IS_FLAMMABLE)) fuel++; }
    if (cages != 1 || keys != 1) sprintf(problems + strlen(problems), " no-key-in-cage(%i cages %i keys)", cages, keys);
    if (rope && !fuel) strcat(problems, " rope-out-of-reach-of-grass");
    if (!rope && (cells != 5 || people != 5)) strcat(problems, " not-five");
    printf("KEYROOM %s seed %llu depth %i floor %i cells %i%s%s%s\n", rope ? "rope" : "cells", (unsigned long long) rogue.seed, rogue.depthLevel, floorN, cells, names, problems[0] ? " PROBLEM" : "", problems);
    if (lethe_force == 99) for (short j = 0; j < DROWS; j++) {
        char row[DCOLS + 2]; short n = 0;
        for (short i = 0; i < DCOLS; i++) { const enum tileType t = pmap[i][j].layers[DUNGEON]; row[n++] = pmap[i][j].machineNumber != room && !cellHasTerrainFlag((pos){ i, j }, T_OBSTRUCTS_PASSABILITY) ? ',' : t == HEMP_ROPE ? 'R' : t == CELL_LEVER ? 'L' : t == CELL_CLOSED ? 'C' : t == ALTAR_CAGE_RETRACTABLE ? 'K' : t == DOOR || t == LOCKED_DOOR || t == SECRET_DOOR ? '+' : cellHasTerrainFlag((pos){ i, j }, T_OBSTRUCTS_PASSABILITY) ? ' ' : pmap[i][j].layers[SURFACE] == BONES ? '%' : '.'; }
        row[n] = 0; printf("KEYMAP %s\n", row);
    }
}

// Prints one line for the level just made, and one for everything that is wrong with it.
void letheAudit(void) {
    auditKeyRooms();
    for (item *f = floorItems->nextItem; f; f = f->nextItem) if (f->category & FOOD) printf("KEYFOOD %i x%i power %i\n", f->kind, f->quantity, foodTable[f->kind].power * f->quantity);
    static boolean shut[DCOLS][DROWS], open[DCOLS][DROWS], boxed[DCOLS][DROWS];
    const letheLevel *here = HERE;
    short machine = 0, inside = 0, doors = 0, count[NUMBER_TILETYPES] = {0}, items = 0, keys = 0, living = 0;
    pos door = INVALID_POS;
    #define BAD(...) do { printf("BAD seed %llu depth %i room %i: ", (unsigned long long) rogue.seed, rogue.depthLevel, here->room); printf(__VA_ARGS__); printf("\n"); } while (0)
    if (here->room) {
        // Ours is the machine that holds our furniture.
        for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) {
            if (here->room == LR_VOICE ? pmap[i][j].layers[DUNGEON] == VOICE_DOOR : (pmap[i][j].layers[SURFACE] == THE_REMAINS)) machine = pmap[i][j].machineNumber;
        }
        if (!machine) BAD("its centerpiece is missing");
    }
    lethe.levels[0].room = machine;         // the unused level 0 tells flood() which door is ours
    for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) {
        if (!machine || pmap[i][j].machineNumber != machine) continue;
        const pos p = { i, j };
        if (pmap[i][j].layers[DUNGEON] == SECRET_DOOR || pmap[i][j].layers[DUNGEON] == VOICE_DOOR) { doors++; door = p; }
        else if (!cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY)) inside++;
        for (short l = 0; l < NUMBER_TERRAIN_LAYERS; l++) count[pmap[i][j].layers[l]]++;
        if (posEq(p, rogue.upLoc) || posEq(p, rogue.downLoc) || posEq(p, player.loc)) BAD("stairs inside");
        if (cellHasTerrainFlag(p, T_PATHING_BLOCKER & ~T_OBSTRUCTS_PASSABILITY)) BAD("dangerous floor inside: %s", tileText(i, j));
        for (item *theItem = floorItems->nextItem; theItem != NULL; theItem = theItem->nextItem) if (posEq(theItem->loc, p)) { items++; if (theItem->category & KEY) keys++; }
        if (monsterAtLoc(p) && monsterAtLoc(p) != &player) living++;
    }
    const pos start = player.loc;
    const short a = flood(shut, start, false, true), b = flood(open, start, true, true), c = flood(boxed, start, true, false);
    if (machine) {
        static const char needRemains[LR_COUNT] = { 0, 1,1,1,1,1,1,1,1, 1,1,1,1, 0 };
        if (doors != 1 && !(doors == 0 && count[DOOR] + count[OPEN_DOOR] == 1)) BAD("%i doors", doors);
        if (needRemains[here->room] && count[THE_REMAINS] != 1) BAD("%i remains", count[THE_REMAINS]);
        if (here->room == LR_VAULT && (count[GREEDY_ALTAR] < 3 || items < 3)) BAD("%i altars, %i items", count[GREEDY_ALTAR], items);
        if (here->room == LR_SCALES && (count[SCALE_LADEN] != 1 || count[SCALE_EMPTY] != 1 || items != 1)) BAD("scales %i %i, %i items", count[SCALE_LADEN], count[SCALE_EMPTY], items);
        if (here->room == LR_PRICE && (count[PRICE_ALTAR] != 1 || items != 1)) BAD("price altars %i, %i items", count[PRICE_ALTAR], items);
        if (here->room == LR_CACHE && items < 3) BAD("%i items in the cache", items);
        if (here->room <= LR_STORIES && items > 1) BAD("%i items where there should be one at most", items);
        if (here->room <= LR_STORIES) for (item *g = floorItems->nextItem; g; g = g->nextItem) if (pmapAt(g->loc)->machineNumber == machine) { char nm[COLS * 3]; itemName(g, nm, true, true, NULL); printf("LEFT %i %s\n", here->room, nm); }
        if (here->room == LR_VOICE && !living) BAD("nobody behind the voice");
        if (here->room != LR_VOICE && living) BAD("%i creatures inside", living);
        if (keys) BAD("a key inside");
        short lost = 0, cut = 0, first = -1;
        for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) {
            const boolean ours = pmap[i][j].machineNumber == machine;
            if (open[i][j] && !shut[i][j] && !ours) { lost++; if (first < 0) first = i * 100 + j; }
            if (!open[i][j] && ours && !cellHasTerrainFlag((pos){ i, j }, T_OBSTRUCTS_PASSABILITY)) cut++;
            if (shut[i][j] && ours && doors) BAD("a way in that is not the door, at %i,%i", i, j);
        }
        if (lost) BAD("shuts off %i squares of the level, the first at %i", lost, first);
        if (cut) BAD("%i of its %i squares cannot be reached even with the door open", cut, inside);
    }
    if (here->chest.x) {
        boolean reach = false;
        short held = 0, lost = 0;
        for (short dir = 0; dir < 8; dir++) { const pos n = posNeighborInDirection(here->chest, dir); if (isPosInMap(n) && boxed[n.x][n.y] && !diagonalBlocked(n.x, n.y, here->chest.x, here->chest.y, false)) reach = true; }
        for (short i = 0; i < CHEST_MAX_ITEMS; i++) if (here->inside[i]) held++;
        for (short i = 0; i < DCOLS; i++) for (short j = 0; j < DROWS; j++) if (open[i][j] && !boxed[i][j] && !posEq((pos){ i, j }, here->chest)) lost++;
        if (!reach) BAD("the chest cannot be reached");
        if (!held) BAD("the chest is empty");
        if (lost) BAD("the chest blocks %i squares", lost);
        if (!IS_CHEST(pmapAt(here->chest)->layers[DUNGEON])) BAD("the chest is gone");
    }
    if (lethe_force >= 100) {        // draw it
        for (short j = 0; j < DROWS; j++) {
            char row[DCOLS + 8] = "MAP ";
            for (short i = 0; i < DCOLS; i++) {
                const enum tileType t = pmap[i][j].layers[DUNGEON];
                char ch = t == SECRET_DOOR || t == VOICE_DOOR ? 'S' : t == DOOR || t == OPEN_DOOR ? '+' : posEq((pos){ i, j }, player.loc) ? '@' : cellHasTerrainFlag((pos){ i, j }, T_OBSTRUCTS_PASSABILITY) ? (cellHasTMFlag((pos){ i, j }, TM_IS_SECRET | TM_IS_WIRED) ? '?' : '#') : '.';
                if (machine && pmap[i][j].machineNumber == machine) { if (ch == '.') ch = 'o'; if (ch == '#') ch = '%'; } else if (pmap[i][j].machineNumber && ch == '.') ch = ',';
                if (open[i][j] && !shut[i][j] && ch == '.') ch = '!'; 
                row[4 + i] = ch; row[5 + i] = 0;
            }
            printf("%s\n", row);
        }
    }
    printf("LEVEL depth %i room %i squares %i items %i chest %i owner %i level %i/%i/%i\n", rogue.depthLevel, here->room, inside, items, here->chest.x ? 1 + here->secret : 0, here->owner != NULL, a, b, c);
    lethe.levels[0].room = 0;
}
#endif
