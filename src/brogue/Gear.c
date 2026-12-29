/*
 *  Gear.c
 *  How good things are at each depth, the small runes, what you wear round your neck and over your shoulders,
 *  and the bolts of petrification, fear and force.
 *
 *  Like Lethe.c, all of this is part of the rules and must play out the same way when a run is replayed.
 *  Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
 */
#include "Rogue.h"
#include "GlobalsBase.h"
#include "Globals.h"
#include "Lethe.h"

gearState gr;
const color runeColor = {42, 4, 100, 0, 0, 0, 0, false}, legendColor = {100, 24, 0, 0, 0, 0, 0, false};

void gearNewGame(void) { memset(&gr, 0, sizeof(gr)); }

/* ---------- how good ---------- */

static short band(void) { const short d = rogue.depthLevel; return d >= RIVER ? 4 : d >= 20 ? 3 : d >= 14 ? 2 : d >= 8 ? 1 : 0; }

short gearPlus(void) {
    static const short least[] = { 1, 1, 1, 2, 3 }, most[] = { 3, 4, 5, 6, 8 };
    const short b = band();
    return rand_range(least[b], most[b]);
}

short staffPlus(void) {
    static const short least[] = { 2, 2, 3, 3, 5 }, most[] = { 3, 4, 4, 5, 7 };
    const short b = band();
    short n = least[b];
    while (n < most[b] && rand_percent(50)) n++;
    return n;
}

short wandPlus(void) { const short b = band(); return b >= 4 ? 2 : b >= 2 ? 1 : 0; }

// Purple, if there is a rune in it, great or small, good or bad. The eighteen have a color of their own.
void gearLook(item *it) {
    if (!it || it->legend || !(it->category & (WEAPON | ARMOR))) return;
    const boolean rune = it->minor || (it->flags & ITEM_RUNIC);
    if (rune) it->flags |= (it->flags & ITEM_RUNIC) ? ITEM_RUNIC_HINTED : 0;
    it->foreColor = rune ? &runeColor : &itemColor;
}

// From the eighth level on, about four in ten.
void gearRune(item *it) {
    if (!(it->category & (WEAPON | ARMOR)) || it->minor || it->legend || it->quiverNumber || (it->flags & (ITEM_RUNIC | ITEM_CURSED)) || it->enchant1 < 0
        || rogue.depthLevel < 8 || !rand_percent(55)) return;
    if (it->category & ARMOR) it->minor = rand_range(MINOR_ESCAPE, MINOR_ANTIVENOM);
    else it->minor = rand_range(MINOR_BANE, it->kind == DAGGER ? MINOR_MENDING : MINOR_KEEN);       // a dagger is keen as it is
    if (it->minor == MINOR_BANE) it->vorpalEnemy = chooseVorpalEnemy();
}

// Made before anybody knew how deep it would turn up: what the monsters carry.
void gearDeepen(item *it) {
    if (!it || rogue.depthLevel < 8) return;
    if ((it->category & (WEAPON | ARMOR)) && !it->quiverNumber) {
        if (it->enchant1) it->enchant1 = (it->enchant1 < 0 ? -1 : 1) * gearPlus();
        gearRune(it);
        gearLook(it);
    } else if (it->category & STAFF) {
        it->enchant1 = it->charges = staffPlus();
    } else if (it->category & WAND) {
        it->charges += wandPlus();
    }
}

/* ---------- small runes ---------- */

static const char *const minorNames[] = { "", "bane", "mending", "keenness", "escape", "soft steps", "footing", "antivenom" };

void minorName(char *buf, const item *it) {
    if (it->minor == MINOR_BANE) sprintf(buf, "%s bane", monsterClassCatalog[it->vorpalEnemy].name);
    else strcpy(buf, minorNames[it->minor]);
}

void minorText(char *buf, const item *it) {
    char who[COLS * 5];
    switch (it->minor) {
        case MINOR_BANE:
            describeMonsterClass(who, it->vorpalEnemy, false);
            sprintf(buf, "It does twice the damage to any %s.", who);
            break;
        case MINOR_MENDING: strcpy(buf, "Everything you kill with it gives you back 3 health."); break;
        case MINOR_KEEN: strcpy(buf, "An attack on something that has not noticed you does five times the damage instead of three."); break;
        case MINOR_ESCAPE: strcpy(buf, "When a blow takes you below a quarter of your health, you move twice as fast for 10 turns."); break;
        case MINOR_SOFT: strcpy(buf, "You can be noticed from 11 squares away instead of 14."); break;
        case MINOR_FOOTING: strcpy(buf, "Nothing can hold you: no grip, no web and no net."); break;
        case MINOR_ANTIVENOM: strcpy(buf, "Poison lasts half as long in you."); break;
        default: buf[0] = '\0'; break;
    }
}

boolean minorOn(short which) {
    return (rogue.weapon && rogue.weapon->minor == which) || (rogue.armor && rogue.armor->minor == which);
}

/* ---------- what is planned ---------- */

static uint64_t scatter(uint64_t h) {
    h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ULL;
    h = (h ^ (h >> 27)) * 0x94D049BB133111EBULL;
    return h ^ (h >> 31);
}
static short draw(short salt, short sides) { return scatter(rogue.seed + (uint64_t) (salt + 40009) * 0x9E3779B97F4A7C15ULL) % sides; }     // without touching the dice

static void shuffle(short *a, short n, short salt) { for (short i = n - 1; i > 0; i--) { const short j = draw(salt + i, i + 1), t = a[i]; a[i] = a[j]; a[j] = t; } }

// Spread over the way down, one to each stretch of it.
static void spread(short *levels, const short *kinds, short n, short from, short salt) {
    const short all = gameConst->amuletLevel - from - 1;         // from there to the last level but one
    for (short i = 0; i < n; i++) levels[from + all * i / n + draw(salt + i, max(1, all / n))] = kinds[i] + 1;
}

static void makePlan(void) {
    gr.planned = true;
    short magic[] = { CLOAK_ASHES, CLOAK_SILVER, CLOAK_FERRY, CLOAK_SHROUD, CLOAK_OILSKIN, CLOAK_LION }, cloaks[3], n = 2 + draw(1, 2);
    shuffle(magic, 6, 10);
    for (short i = 0; i < n; i++) cloaks[i] = magic[i];
    if (draw(2, 100) < 80) cloaks[0] = CLOAK_WOOL;
    shuffle(cloaks, n, 20);
    spread(gr.cloakAt, cloaks, n, 4, 30);
    short necks[] = { NECK_CHANCE, NECK_ETHER, NECK_LIFE, NECK_QUICK };
    shuffle(necks, 4, 40);
    spread(gr.neckAt, necks, 1 + draw(3, 2), 6, 50);
}

// What this level has on top of everything else. Fills the two lists and says how many.
short gearExtras(unsigned short *categories, short *kinds) {
    short n = 0;
    const short d = rogue.depthLevel;
    if (!gr.planned) makePlan();
    if (d >= gameConst->amuletLevel) return 0;
    if (d < 50 && gr.cloakAt[d]) { categories[n] = CLOAK; kinds[n++] = gr.cloakAt[d] - 1; }
    if (d < 50 && gr.neckAt[d]) { categories[n] = NECK; kinds[n++] = gr.neckAt[d] - 1; }
    if (d >= 3 && rand_percent(6)) { categories[n] = RING; kinds[n++] = -1; }
    return n;
}

// The cards. Every two levels have a weapon and a piece of armor lying about. What the dungeon laid down by itself
// counts, and only what is missing is dealt. As far down as the sixth level only things that can be used count.
#define CARDS_EASY 6

static boolean cardFits(unsigned long category, short kind) {
    if (rogue.depthLevel > CARDS_EASY) return true;
    if (category & WEAPON) return kind != DAGGER && weaponTable[kind].strengthRequired <= rogue.strength + 2;
    return kind != LEATHER_ARMOR && armorTable[kind].strengthRequired <= rogue.strength + 2;
}

static boolean cardThrown(short kind) { return kind == DART || kind == INCENDIARY_DART || kind == JAVELIN; }

static void cardPair(void) {
    const short pair = (rogue.depthLevel - 1) / 2 + 1;
    if (gr.pair != pair) { gr.pair = pair; gr.cards = 0; }
}

void gearLies(const item *it) {     // everything that is laid out on a level passes here
    cardPair();
    if (!(it->category & (WEAPON | ARMOR)) || ((it->category & WEAPON) && cardThrown(it->kind))) return;
    if (!cardFits(it->category, it->kind) || (rogue.depthLevel <= CARDS_EASY && it->enchant1 < 0)) return;
    gr.cards |= it->category & (WEAPON | ARMOR);
}

// Asked when everything else is down: is there a card still to deal here?
boolean gearCard(unsigned short *category, short *kind) {
    if (rogue.depthLevel >= gameConst->amuletLevel) return false;
    cardPair();
    for (short a = 0; a < 2; a++) {
        const unsigned short what = a ? ARMOR : WEAPON;
        if ((gr.cards & what) || ((rogue.depthLevel & 1) && draw(300 + gr.pair * 2 + a, 2))) continue;   // the first of the two levels, or the second
        short fit[40], n = 0;
        const short kinds = a ? NUMBER_ARMOR_KINDS : NUMBER_WEAPON_KINDS;
        for (short pass = 0; pass < 2 && !n; pass++) {                  // not the same card twice, while there are others
            for (short k = 0; k < kinds; k++) if (cardFits(what, k) && !(!a && cardThrown(k)) && (pass || !(gr.dealt[a] & (1u << k)))) fit[n++] = k;
            if (!n) gr.dealt[a] = 0;
        }
        *category = what;
        *kind = fit[rand_range(0, n - 1)];
        gr.dealt[a] |= 1u << *kind;
        return true;
    }
    return false;
}

boolean cardBad(const item *it) { return rogue.depthLevel <= CARDS_EASY && (it->enchant1 < 0 || (it->flags & ITEM_CURSED)); }

// Now and then there is something wrong with it.
void gearMade(item *it) {
    it->enchant1 = 0;
    const boolean may = it->category & CLOAK ? it->kind != CLOAK_WOOL : it->kind == NECK_LIFE || it->kind == NECK_QUICK;
    if (!may || !rand_percent(20)) return;
    it->enchant1 = -rand_range(1, 3);
    it->flags |= ITEM_CURSED;
}

/* ---------- round your neck ---------- */

#define ETHER_TURNS 10

static boolean around(short kind) { return rogue.neck && rogue.neck->kind == kind; }

short neckSpeed(short speed) {      // walking only
    if (!around(NECK_QUICK)) return speed;
    return rogue.neck->enchant1 < 0 ? speed * (100 - 15 * rogue.neck->enchant1) / 100 : speed * 3 / 4;
}

static void setLife(short gift) {
    player.info.maxHP += gift - gr.life;
    gr.life = gift;
    player.currentHP = clamp(player.currentHP, 1, player.info.maxHP);
    updatePlayerRegenerationDelay();
}

void neckOn(item *it) {
    if (it->kind == NECK_LIFE) setLife(it->enchant1 < 0 ? max(5 * it->enchant1, 5 - player.info.maxHP) : 10);
    if (it->kind == NECK_ETHER) {
        if (it->turnsLeft > 0 || gygesCharge(it) >= 100) {
            if (it->turnsLeft <= 0) it->turnsLeft = ETHER_TURNS;
            messageWithColor("your hand goes through your sleeve, and through the wall.", &itemMessageColor, 0);
        } else message("nothing happens. It is still resting.", 0);
    }
}

void neckOff(item *it) {
    if (it->kind == NECK_LIFE) setLife(0);
    if (it->kind == NECK_ETHER && it->turnsLeft > 0) { it->turnsLeft = 0; it->spentAt = max(1, rogue.absoluteTurnNumber); }
    etherEnds();
}

boolean isEther(void) { return around(NECK_ETHER) && rogue.neck->turnsLeft > 0; }

boolean etherMay(pos to) {
    return isEther() && to.x > 0 && to.y > 0 && to.x < DCOLS - 1 && to.y < DROWS - 1 && !(pmapAt(to)->flags & (IMPREGNABLE | HAS_MONSTER | HAS_STAIRS))
        && !(pmapAt(player.loc)->flags & HAS_STAIRS) && !(player.bookkeepingFlags & MB_SEIZED);
}

// Flesh again: not in the middle of a wall.
void etherEnds(void) {
    if (isEther() || !cellHasTerrainFlag(player.loc, T_OBSTRUCTS_PASSABILITY) || rogue.gameHasEnded) return;
    const pos was = player.loc, to = getQualifyingPathLocNear(player.loc, true, 0, 0, T_PATHING_BLOCKER, (HAS_MONSTER | HAS_STAIRS | HAS_ITEM), false);
    pos where = to;
    if (posEq(to, INVALID_POS)) getQualifyingLocNear(&where, player.loc, true, 0, T_PATHING_BLOCKER, (HAS_MONSTER | HAS_STAIRS | HAS_ITEM), false, false);
    pmapAt(was)->flags &= ~HAS_PLAYER;
    player.loc = where;
    pmapAt(where)->flags |= HAS_PLAYER;
    refreshDungeonCell(was);
    refreshDungeonCell(where);
    updateVision(true);
    message("the wall spits you out.", 0);
}

// The blow that would have killed you. How much of it is left.
short secondChance(short damage) {
    if (gr.savedOn && gr.savedOn == rogue.playerTurnNumber + 1) return 0;           // nothing else, before you have moved
    if (damage < player.currentHP || !around(NECK_CHANCE)) return damage;
    item *it = rogue.neck;
    unequipItem(it, true);
    if (rogue.swappedIn == it || rogue.swappedOut == it) rogue.swappedIn = rogue.swappedOut = NULL;
    removeItemFromChain(it, packItems);
    deleteItem(it);
    gr.savedOn = rogue.playerTurnNumber + 1;
    if (player.status[STATUS_BURNING]) extinguishFireOnCreature(&player);
    player.status[STATUS_POISONED] = player.poisonAmount = 0;
    player.status[STATUS_BLEEDING] = 0;
    rogue.disturbed = true;
    messageWithColor("that should have killed you. The amulet breaks instead, and you are alive.", &goodMessageColor, REQUIRE_ACKNOWLEDGMENT);
    remember(9, "was killed on depth %i, and got up again", rogue.depthLevel);
    return max(0, player.currentHP - 1);
}

/* ---------- over your shoulders ---------- */

boolean cloaked(short kind) { return rogue.cloak && rogue.cloak->kind == kind && rogue.cloak->enchant1 >= 0; }
short cloakBad(short kind) { return rogue.cloak && rogue.cloak->kind == kind && rogue.cloak->enchant1 < 0 ? -rogue.cloak->enchant1 : 0; }

short cloakArmor(void) {
    if (!rogue.cloak) return 0;
    return cloaked(CLOAK_WOOL) ? 1 : cloaked(CLOAK_LION) ? 3 : -2 * cloakBad(CLOAK_LION);
}

#define SILVER_TURNS 50

short cloakCharge(const item *it) {         // of the mantle; out of 100
    if (it->kind != CLOAK_SILVER || !it->spentAt) return 100;
    const long since = (long) (rogue.absoluteTurnNumber - it->spentAt);
    return since >= SILVER_TURNS ? 100 : since * 100 / SILVER_TURNS;
}

// A spell somebody cast has reached you. True if there is nothing left of it.
boolean mantleTakes(bolt *theBolt, const creature *caster) {
    char buf[COLS * 2];
    if (!caster || caster == &player || (theBolt->flags & BF_NEVER_REFLECTS) || theBolt->boltEffect == BE_ATTACK || theBolt->boltEffect == BE_NONE) return false;
    if (cloakBad(CLOAK_SILVER)) { theBolt->magnitude += 2 * cloakBad(CLOAK_SILVER); return false; }
    if (!cloaked(CLOAK_SILVER) || cloakCharge(rogue.cloak) < 100) return false;
    rogue.cloak->spentAt = max(1, rogue.absoluteTurnNumber);
    sprintf(buf, "the silver mantle swallows the %s.", theBolt->name);
    messageWithColor(buf, &goodMessageColor, 0);
    uiEvent("block", player.loc, player.loc, 0, NULL);
    return true;
}

boolean shrouded(void) { return cloaked(CLOAK_SHROUD) && gr.still >= 2; }

void cloakText(char *buf, const item *it) {
    static const char *const worse[] = { "", "This one is cursed: fire hurts you by %i more, every turn.", "This one is cursed: spells hit you harder, and last longer, by %i steps.",
        "This one is cursed: deep water takes something from you %i times out of a hundred.", "This one is cursed: you are noticed from %i squares further.",
        "This one is cursed: acid eats %i more than it would have.", "This one is cursed: it is %i points of armor less." };
    buf[0] = '\0';
    if (it->enchant1 >= 0) {
        if (it->kind == CLOAK_SILVER && cloakCharge(it) < 100) sprintf(buf, "It is full. It will be hungry again in %i turns.", (int) (SILVER_TURNS - (rogue.absoluteTurnNumber - it->spentAt)));
        return;
    }
    const short n = -it->enchant1;
    sprintf(buf, worse[it->kind], it->kind == CLOAK_SILVER ? 2 * n : it->kind == CLOAK_SHROUD ? 3 * n : it->kind == CLOAK_LION ? 2 * n : it->kind == CLOAK_FERRY ? 50 + 17 * n : n);
}

/* ---------- each turn ---------- */

// Before anybody looks at you.
void gearStill(void) { gr.still = rogue.justRested || rogue.justSearched ? min(gr.still + 1, 100) : 0; }

void gearTurn(void) {
    if (rogue.neck && rogue.neck->kind == NECK_ETHER && rogue.neck->turnsLeft > 0 && --rogue.neck->turnsLeft == 0) {
        rogue.neck->spentAt = max(1, rogue.absoluteTurnNumber);
        message("your hands are solid again.", 0);
        etherEnds();
    }
}

// Something about your fingers has changed, and one of them knows everything.
void gearKnows(void) {
    boolean wise = false;
    for (short i = 0; i < FINGERS; i++) if (rogue.rings[i] && rogue.rings[i]->kind == RING_KNOWLEDGE) wise = true;
    if (!wise) return;
    for (item *it = packItems->nextItem; it; it = it->nextItem) if (!(it->flags & ITEM_IDENTIFIED) || (it->category & (POTION | SCROLL | WAND | STAFF | RING))) identify(it);
    updateIdentifiableItems();
}

// How much of a turn's hunger there is this turn: one, as a rule.
short thriftRate(short plus) {              // out of 100
    long rate = 100;
    for (short i = 0; i < plus && rate > 10; i++) rate = rate * 80 / 100;
    for (short i = 0; i > plus && rate < 300; i--) rate = rate * 125 / 100;
    return rate;
}
short thriftBites(void) {
    gr.hunger += thriftRate(rogue.thrift);
    const short bites = gr.hunger / 100;
    gr.hunger %= 100;
    return bites;
}

/* ---------- three bolts ---------- */

static boolean great(const creature *m) { return IS_NAMED(m->info.monsterID) || IS_OWN_MASTER(m->info.monsterID) || m->info.monsterID == MK_HAND; }

static boolean unmoved(const creature *m) {
    char name[COLS], buf[COLS * 2];
    if (!great(m) && !(m->info.flags & (MONST_INVULNERABLE | MONST_INANIMATE))) return false;
    if (canSeeMonster(m)) {
        monsterName(name, (creature *) m, true);
        sprintf(buf, "%s does not even notice", name);
        combatMessage(buf, 0);
    }
    return true;
}

#define STONE_TURNS 25
#define FEAR_TURNS 25

boolean boltPetrify(creature *m) {
    char name[COLS], buf[COLS * 2];
    if (m == &player) { trickStone(20); return true; }
    if (unmoved(m)) return true;
    if (m->status[STATUS_BURNING]) extinguishFireOnCreature(m);
    m->status[STATUS_POISONED] = m->poisonAmount = 0;
    m->bookkeepingFlags &= ~(MB_SEIZING | MB_SUBMERGED | MB_ABSORBING);
    m->status[STATUS_STONE] = m->maxStatus[STATUS_STONE] = m->status[STATUS_PARALYZED] = m->maxStatus[STATUS_PARALYZED] = STONE_TURNS;
    m->info.flags |= MONST_INVULNERABLE;
    m->stoned = true;
    refreshDungeonCell(m->loc);
    if (canSeeMonster(m)) {
        monsterName(name, m, true);
        sprintf(buf, "%s turns to stone", name);
        combatMessage(buf, 0);
    }
    return true;
}

// Whether it is flesh again.
void stoneWears(creature *m) {
    char name[COLS], buf[COLS * 2];
    if (!m->stoned || m->status[STATUS_STONE] > 0) return;
    m->stoned = false;
    m->info.flags &= ~MONST_INVULNERABLE;
    m->status[STATUS_PARALYZED] = 0;
    refreshDungeonCell(m->loc);
    if (canSeeMonster(m)) {
        monsterName(name, m, true);
        sprintf(buf, "%s is flesh again", name);
        combatMessage(buf, 0);
    }
}

boolean boltFear(creature *m) {
    char name[COLS], buf[COLS * 2];
    if (m == &player) { message("for a moment you are afraid of yourself.", 0); return true; }
    if (m->bookkeepingFlags & MB_CAPTIVE) return false;
    if (unmoved(m)) return true;
    m->scared = FEAR_TURNS;
    m->fooledBy = 0;
    m->bookkeepingFlags &= ~MB_SEIZING;
    if (m->creatureState == MONSTER_SLEEPING) wakeUp(m);
    m->creatureState = MONSTER_FLEEING;
    if (canSeeMonster(m)) {
        monsterName(name, m, true);
        sprintf(buf, "%s remembers something about you, and runs", name);
        combatMessage(buf, 0);
    }
    return true;
}

// Each turn. True while it lasts.
boolean fearHolds(creature *m) {
    if (m->scared <= 0) return false;
    if (--m->scared > 0) { m->creatureState = MONSTER_FLEEING; return true; }
    if (m->creatureMode != MODE_PERM_FLEEING) m->creatureState = (m->bookkeepingFlags & MB_FOLLOWER) && m->leader == &player ? MONSTER_ALLY : MONSTER_TRACKING_SCENT;
    return false;
}

boolean boltForce(creature *caster, creature *m, short magnitude, pos from) {
    char name[COLS], buf[COLS * 3];
    short dx = m->loc.x - from.x, dy = m->loc.y - from.y, left = 0;
    if (abs(dx) > 2 * abs(dy)) dy = 0; else if (abs(dy) > 2 * abs(dx)) dx = 0;
    dx = signum(dx); dy = signum(dy);
    monsterName(name, m, true);
    const boolean seen = canSeeMonster(m);
    if (caster && caster != m) moralAttack(caster, m);
    const boolean flung = trickHurl(m, dx, dy, 2 * magnitude + 2, &left);
    if (rogue.gameHasEnded) return true;
    if (m->bookkeepingFlags & (MB_IS_DYING | MB_IS_FALLING)) return true;
    if (m != &player && m->creatureState == MONSTER_SLEEPING) wakeUp(m);
    if (seen || canSeeMonster(m)) {
        sprintf(buf, left ? "%s %s thrown against something hard" : flung ? "%s %s thrown back" : "%s %s not moved", name, m == &player ? "are" : "is");
        combatMessage(buf, 0);
    }
    if (!left || (m->info.flags & MONST_INVULNERABLE)) return true;
    if (inflictDamage(caster, m, left, &white, false)) {
        killCreature(m, false);
        if (m == &player) gameOver("Thrown against a wall", true);
        else if (seen) { sprintf(buf, "%s does not get up", name); combatMessage(buf, messageColorFromVictim(m)); }
    } else splitMonster(m, caster);
    return true;
}
