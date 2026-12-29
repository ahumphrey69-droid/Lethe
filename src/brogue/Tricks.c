// The items of version 0.36: fireball, chain lightning, the Ring of Gyges, fingers, and the scroll of illusion.
#include "Rogue.h"
#include "GlobalsBase.h"
#include "Globals.h"
#include "Lethe.h"

extern const color lightningColor;
trickState tr;

void trickNewGame(void) { memset(&tr, 0, sizeof(tr)); }

static boolean gone(const creature *m) { return (m->bookkeepingFlags & (MB_IS_DYING | MB_IS_DORMANT)) != 0; }

// Bosses. The ring does nothing against them, and an illusion works on them once.
static boolean boss(const creature *m) {
    const enum monsterTypes k = m->info.monsterID;
    return IS_NAMED(k) || IS_OWN_MASTER(k) || k == MK_HAND;
}

/* ---------- what a creature knows of you ---------- */

// Whether this one has no idea where you are, however near.
boolean trickBlind(const creature *m) {
    if (!m || m == &player) return false;
    if (m->forgotUntil > rogue.absoluteTurnNumber) return true;
    if (m->creatureState == MONSTER_ALLY) return false;
    if (m->fooledBy) return true;
    if (!tr.unseen || m->seesYou || boss(m) || (m->info.flags & MONST_GETS_TURN_ON_ACTIVATION)) return false;
    return !beyondTruth(player.loc);
}

// Sees you although you are wearing the ring.
boolean trickSeesThrough(const creature *m) { return tr.unseen && m && m != &player && !trickBlind(m); }

static void letGo(void) {
    if (!(player.bookkeepingFlags & MB_SEIZED)) return;
    boolean held = false;
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *m = nextCreature(&it);
        if (!(m->bookkeepingFlags & MB_SEIZING) || distanceBetween(m->loc, player.loc) > 1) continue;
        if (trickBlind(m)) m->bookkeepingFlags &= ~MB_SEIZING; else held = true;
    }
    if (!held) player.bookkeepingFlags &= ~MB_SEIZED;
}

/* ---------- the Ring of Gyges ---------- */

#define GYGES_TURNS 50
#define SHOWN_TURNS 5

short gygesRecharge(short enchant) {
    long r = 1000;
    for (short i = 0; i < enchant && r > 50; i++) r = r * 85 / 100;
    for (short i = 0; i > enchant && r < 10000; i--) r = r * 14 / 10;
    return (short) max(50, min(r, 10000));
}

// Out of 100.
short gygesCharge(const item *r) {
    if (r->turnsLeft > 0 || !r->spentAt) return 100;
    const long since = (long) (rogue.absoluteTurnNumber - r->spentAt), all = r->category & NECK ? 1000 : gygesRecharge(r->enchant1);
    return since >= all ? 100 : (short) (since * 100 / all);
}

static item *working(void) {
    item *const *worn = rogue.rings;
    item *best = NULL;
    for (short i = 0; i < FINGERS; i++) {
        if (worn[i] && worn[i]->kind == RING_GYGES && worn[i]->turnsLeft > 0 && (!best || worn[i]->turnsLeft > best->turnsLeft)) best = worn[i];
    }
    return best;
}

// Sets everything that follows from the rings you wear and what you have done with your hands.
void gygesUpdate(void) {
    const item *r = working();
    tr.unseen = r && !tr.shown;
    if (tr.unseen) {
        if (player.status[STATUS_INVISIBLE] <= r->turnsLeft + 1) {
            player.status[STATUS_INVISIBLE] = r->turnsLeft + 1;     // one more, so that it is never the one to run out first
            player.maxStatus[STATUS_INVISIBLE] = GYGES_TURNS + 1;
            tr.mine = true;
        }
        letGo();
    } else if (tr.mine) {
        player.status[STATUS_INVISIBLE] = 0;
        tr.mine = false;
    }
    rogue.stealthRange = currentStealthRange();
    refreshDungeonCell(player.loc);
}

static void vanish(item *r, short turns) {
    r->turnsLeft = turns;
    tr.shown = 0;
    messageWithColor("you cannot see your own hands.", r->flags & ITEM_CURSED ? &badMessageColor : &itemMessageColor, 0);
    if (!ringTable[RING_GYGES].identified) identifyItemKind(r);
    uiEvent("hide", player.loc, player.loc, 0, NULL);
    rogue.disturbed = true;
}

void gygesPutOn(item *r) {
    if (r->flags & ITEM_CURSED) return;             // that one starts when it likes
    if (r->turnsLeft > 0) vanish(r, r->turnsLeft);
    else if (gygesCharge(r) >= 100) vanish(r, GYGES_TURNS);
    else message("you can still see your hands. The ring is not ready.", 0);
    gygesUpdate();
}

// Someone from five floors further down.
static void visitor(void) {
    static const enum monsterTypes far[] = { MK_SHADE, MK_KER, MK_LAMPAD, MK_EMPUSA, MK_EURYNOMOS };
    if (rogue.depthLevel >= HOME) return;
    enum monsterTypes kind = 0;
    if (rogue.depthLevel + 5 >= RIVER) kind = far[rand_range(0, 4)];
    else {
        for (short tries = 0; tries < 60 && !kind; tries++) {
            const short h = pickHordeType(rogue.depthLevel + 5, 0, (HORDE_IS_SUMMONED | HORDE_LEADER_CAPTIVE | HORDE_NO_PERIODIC_SPAWN | HORDE_MACHINE_ONLY), 0);
            if (h >= 0 && hordeCatalog[h].minLevel > rogue.depthLevel && !hordeCatalog[h].spawnsIn && !(monsterCatalog[hordeCatalog[h].leaderType].flags & (MONST_IMMOBILE | MONST_RESTRICTED_TO_LIQUID))) kind = hordeCatalog[h].leaderType;
        }
        if (!kind) return;
    }
    short x, y;
    if (!getRandomMonsterSpawnLocation(&x, &y) || distanceBetween((pos){ x, y }, player.loc) < 5) return;
    creature *m = generateMonster(kind, true, true);
    m->loc = (pos){ x, y };
    m->seesYou = true;
    m->creatureState = MONSTER_WANDERING;
    m->curious = 300;                               // it goes and looks where you were
    m->heardAt = player.loc;
    pmapAt(m->loc)->flags |= HAS_MONSTER;
    refreshDungeonCell(m->loc);
    tr.visitors++;
}

/* ---------- each turn ---------- */

void trickTurn(void) {
    gearTurn();
    if (rogue.gameHasEnded) return;
    item *const *worn = rogue.rings;
    const boolean was = working() != NULL;
    if (tr.shown) tr.shown--;
    for (short i = 0; i < FINGERS; i++) {
        item *r = worn[i];
        if (!r || r->kind != RING_GYGES) continue;
        if (r->turnsLeft > 0) {
            if (rand_range(1, 1000) <= 14) visitor();
            if (--r->turnsLeft == 0) {
                if (!(r->flags & ITEM_CURSED)) r->spentAt = max(1, rogue.absoluteTurnNumber);
                if (!working()) message("your hands come back, and the rest of you.", 0);
            }
        } else if ((r->flags & ITEM_CURSED) && rand_range(1, r->enchant1 >= -1 ? 300 : r->enchant1 == -2 ? 200 : 100) == 1) {
            vanish(r, rand_range(5, 20));
        }
    }
    if (was || working() || tr.mine) gygesUpdate();

    if (player.status[STATUS_BLEEDING] > 0) {
        player.status[STATUS_BLEEDING]--;
        if (player.status[STATUS_BLEEDING] % 2 == 0) {
            if (rand_percent(50)) spawnDungeonFeature(player.loc.x, player.loc.y, &dungeonFeatureCatalog[DF_RED_BLOOD], true, false);
            if (inflictDamage(NULL, &player, max(1, player.info.maxHP / 80), &red, true)) { gameOver("Bled to death from a missing finger", true); return; }
        }
        if (!player.status[STATUS_BLEEDING]) message("the bleeding stops.", 0);
    }
}

// You hurt somebody, or tried to: that gives you away.
void trickStruck(creature *defender) {
    if (!defender || defender == &player || defender->decoy) return;
    defender->fooledBy = 0;
    if (!working()) return;
    if (!tr.shown) message("your hands come back for a moment.", 0);
    tr.shown = SHOWN_TURNS;
    gygesUpdate();
}

/* ---------- a finger ---------- */

short trickRingSlots(void) { return FINGERS - tr.fingers; }

// Asked before anything happens. True if you mean it.
boolean trickCutAsks(void) {
    const short cost = max(1, player.info.maxHP / 4);
    if (player.currentHP <= cost) return confirm("It will not come off. You could cut off the finger, but you are too weak to live through it. Do it anyway?", false);
    return confirm("It will not come off. Cut off the finger? It bleeds, and you will have one finger less for rings from now on.", false);
}

void trickCut(item *r) {
    char name[COLS * 3], buf[COLS * 4];
    itemName(r, name, false, false, NULL);
    const short cost = max(1, player.info.maxHP / 4);
    unequipItem(r, true);
    tr.fingers++;
    if (rogue.swappedIn == r || rogue.swappedOut == r) rogue.swappedIn = rogue.swappedOut = NULL;
    removeItemFromChain(r, packItems);
    pos where;
    getQualifyingLocNear(&where, player.loc, true, 0, (T_OBSTRUCTS_ITEMS | T_OBSTRUCTS_PASSABILITY), (HAS_ITEM | HAS_PLAYER | HAS_STAIRS), false, false);
    r->flags |= ITEM_PLAYER_AVOIDS;                 // explore leaves it where it is
    placeItemAt(r, where);
    remember(9, tr.fingers > 1 ? "cut off another finger on depth %i" : "cut off a finger on depth %i, to be rid of a ring", rogue.depthLevel);
    sprintf(buf, "you cut off the finger. Your %s goes with it.", name);
    messageWithColor(buf, &badMessageColor, 0);
    spawnDungeonFeature(player.loc.x, player.loc.y, &dungeonFeatureCatalog[DF_RED_BLOOD], true, false);
    player.status[STATUS_BLEEDING] = player.maxStatus[STATUS_BLEEDING] = 20;
    rogue.disturbed = true;
    if (inflictDamage(NULL, &player, cost, &red, true)) gameOver("Bled to death from a missing finger", true);
}

/* ---------- illusions ---------- */

static creature *decoyNumber(short n) {
    if (n) for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *m = nextCreature(&it);
        if (m->decoy == n && !gone(m)) return m;
    }
    return NULL;
}

static creature *nearestDecoy(pos p) {
    creature *best = NULL;
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *m = nextCreature(&it);
        if (m->decoy && !gone(m) && (!best || distanceBetween(m->loc, p) < distanceBetween(best->loc, p))) best = m;
    }
    return best;
}

// The one it is after. When that one is gone it takes the next; with none left, it has to notice you again.
creature *trickTarget(creature *m) {
    if (!m->fooledBy) return NULL;
    creature *d = decoyNumber(m->fooledBy);
    if (!d && !boss(m)) d = nearestDecoy(m->loc);
    m->fooledBy = d ? d->decoy : 0;
    return d;
}

void trickBurst(creature *d) {
    if (gone(d)) return;
    if (canSeeMonster(d)) {
        combatMessage("one of you comes apart like smoke", 0);
        uiEvent("burst", d->loc, d->loc, 0, NULL);
    }
    killCreature(d, false);
}

void trickIllusion(void) {
    const short many = rand_range(2, 4);
    short made = 0;
    for (short i = 0; i < many; i++) {
        creature *d = generateMonster(MK_DOUBLE, false, false);
        d->loc = getQualifyingPathLocNear(player.loc, true, T_DIVIDES_LEVEL & avoidedFlagsForMonster(&(d->info)), HAS_PLAYER,
                                          avoidedFlagsForMonster(&(d->info)), (HAS_PLAYER | HAS_MONSTER | HAS_STAIRS), false);
        if (posEq(d->loc, INVALID_POS)) { killCreature(d, true); break; }
        d->bookkeepingFlags |= (MB_FOLLOWER | MB_BOUND_TO_LEADER | MB_DOES_NOT_TRACK_LEADER);
        d->bookkeepingFlags &= ~MB_JUST_SUMMONED;
        d->leader = &player;
        d->creatureState = MONSTER_ALLY;
        d->info.displayChar = player.info.displayChar;
        d->info.foreColor = player.info.foreColor;
        d->status[STATUS_LIFESPAN_REMAINING] = d->maxStatus[STATUS_LIFESPAN_REMAINING] = 40;
        d->decoy = ++tr.decoys;
        d->ticksUntilTurn = 50;
        pmapAt(d->loc)->flags |= HAS_MONSTER;
        uiEvent("find", d->loc, d->loc, 0, NULL);
        refreshDungeonCell(d->loc);
        made++;
    }
    if (!made) { message("the air has no room for another one of you.", 0); return; }
    // Whoever is after you, or can see you, takes one of them for you.
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *m = nextCreature(&it);
        if (m->decoy || gone(m) || m->creatureState == MONSTER_ALLY || m->creatureState == MONSTER_FLEEING || (m->bookkeepingFlags & MB_CAPTIVE)
            || (m->info.flags & MONST_GETS_TURN_ON_ACTIVATION) || !monstersAreEnemies(m, &player)) continue;
        const boolean sees = (pmapAt(m->loc)->flags & IN_FIELD_OF_VIEW) && (m->creatureState != MONSTER_SLEEPING || (m->info.flags & MONST_IMMOBILE));
        if (m->creatureState != MONSTER_TRACKING_SCENT && !sees) continue;
        if (boss(m) && m->beenFooled) continue;
        m->beenFooled = true;
        // Not all the same one, if there are more.
        creature *d = decoyNumber(tr.decoys - rand_range(0, made - 1));
        if (!d) d = nearestDecoy(m->loc);
        m->fooledBy = d ? d->decoy : 0;
    }
    letGo();
    messageWithColor(made == 1 ? "and there are two of you." : made == 2 ? "and there are three of you." : made == 3 ? "and there are four of you." : "and there are five of you.", &itemMessageColor, 0);
}

// It keeps moving about, near you, and makes a show of fighting.
void trickDoubleTurn(creature *d) {
    d->ticksUntilTurn = 100;
    if (rand_percent(35)) {
        for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
            const creature *m = nextCreature(&it);
            if (m == d || gone(m) || !monstersAreEnemies(d, m) || distanceBetween(d->loc, m->loc) != 1) continue;
            if (canSeeMonster(d)) uiEvent("miss", d->loc, m->loc, 0, NULL);
            return;
        }
    }
    short best = -1, bestScore = -1;
    for (short dir = 0; dir < DIRECTION_COUNT; dir++) {
        const pos p = posNeighborInDirection(d->loc, dir);
        if (!isPosInMap(p) || (pmapAt(p)->flags & (HAS_PLAYER | HAS_MONSTER | HAS_STAIRS)) || cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY)
            || diagonalBlocked(d->loc.x, d->loc.y, p.x, p.y, false) || monsterAvoids(d, p)) continue;
        const short far = distanceBetween(p, player.loc);           // about you, and never more than five squares off
        const short score = 100 + (far > 5 ? (5 - far) * 12 : min(3, far) * 3) + rand_range(0, 9);
        if (score > bestScore) { bestScore = score; best = dir; }
    }
    if (best >= 0) setMonsterLocation(d, posNeighborInDirection(d->loc, best));
}

/* ---------- fireball ---------- */

// Thrown away from the middle, a step at a time. What stops it short hurts.
boolean trickHurl(creature *m, short dx, short dy, short squares, short *left) {
    *left = 0;
    if ((dx == 0 && dy == 0) || (m->info.flags & (MONST_INVULNERABLE | MONST_IMMOBILE)) || (m->bookkeepingFlags & (MB_CAPTIVE | MB_SUBMERGED))
        || cellHasTerrainFlag(m->loc, T_OBSTRUCTS_PASSABILITY)) return false;
    boolean moved = false;
    for (short i = 0; i < squares; i++) {
        const pos p = { m->loc.x + dx, m->loc.y + dy };
        if (!isPosInMap(p) || cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY) || (pmapAt(p)->flags & (HAS_MONSTER | HAS_PLAYER | HAS_STAIRS))
            || diagonalBlocked(m->loc.x, m->loc.y, p.x, p.y, false)) { *left = squares - i; break; }
        if (!moved) {
            m->status[STATUS_STUCK] = 0;
            m->bookkeepingFlags &= ~(MB_SEIZING | MB_SEIZED);
        }
        setMonsterLocation(m, p);
        moved = true;
        if (gone(m) || (m->bookkeepingFlags & MB_IS_FALLING) || rogue.gameHasEnded) break;
    }
    return moved;
}

void trickFireball(const bolt *theBolt, creature *caster, pos from, pos middle, boolean reflected) {
    char buf[COLS * 3], name[COLS];
    creature *caught[24];
    short n = 0;
    if (playerCanSee(middle.x, middle.y)) uiEvent("fireball", from, middle, 0, NULL);
    createFlare(middle.x, middle.y, EXPLOSION_FLARE_LIGHT);
    boolean handledPlayer = false;
    for (creatureIterator it = iterateCreatures(monsters); !handledPlayer || hasNextCreature(it);) {
        creature *m = handledPlayer ? nextCreature(&it) : &player;
        handledPlayer = true;
        const short dx = m->loc.x - middle.x, dy = m->loc.y - middle.y;
        if (n < 24 && dx * dx + dy * dy <= 5 && !gone(m) && !(m->bookkeepingFlags & MB_SUBMERGED) && !letheCaged(m)
            && (posEq(m->loc, middle) || trickClear(middle, m->loc))) caught[n++] = m;
    }
    const fixpt power = theBolt->magnitude * FP_FACTOR;
    for (short i = 0; i < n && !rogue.gameHasEnded; i++) {
        creature *m = caught[i];
        if (gone(m)) continue;
        if (m->decoy) { trickBurst(m); continue; }
        const boolean fireproof = (m->info.flags & (MONST_IMMUNE_TO_FIRE | MONST_INVULNERABLE)) || m->status[STATUS_IMMUNE_TO_FIRE];
        short dx = signum(m->loc.x - middle.x), dy = signum(m->loc.y - middle.y);
        if (posEq(m->loc, middle)) { dx = signum(middle.x - from.x); dy = signum(middle.y - from.y); }
        monsterName(name, m, true);
        const boolean seen = canSeeMonster(m);
        if (caster && caster != m) moralAttack(caster, m);
        // The blast goes through a creature that fire does nothing to, as half of it.
        short damage = staffDamage(power);
        if (fireproof) damage /= 2;
        short left;
        const boolean flung = trickHurl(m, dx, dy, posEq(m->loc, middle) ? 2 : rand_range(1, 2), &left);
        if (rogue.gameHasEnded) return;
        if (gone(m) || (m->bookkeepingFlags & MB_IS_FALLING)) continue;
        if (left && (dx || dy)) damage += damage * left / 2;     // into a wall, or into somebody
        if (m->info.flags & MONST_INVULNERABLE) continue;
        if (inflictDamage(caster, m, damage, &orange, false)) {
            if (m == &player) {
                killCreature(m, false);
                gameOver(caster == &player ? (reflected ? "Killed by a reflected fireball" : "Killed by your own fireball") : "Killed by a fireball", true);
                return;
            }
            sprintf(buf, "the blast %s %s", m->info.flags & MONST_INANIMATE ? "destroys" : "kills", name);
            if (seen) combatMessage(buf, messageColorFromVictim(m));
            killCreature(m, false);
            continue;
        }
        if (m != &player && m->creatureMode != MODE_PERM_FLEEING && m->creatureState != MONSTER_ALLY && m->creatureState != MONSTER_FLEEING) m->creatureState = MONSTER_TRACKING_SCENT;
        if (seen) {
            sprintf(buf, left ? "the blast slams %s against %s" : flung ? "the blast throws %s back" : "the blast burns %s", name, "something hard");
            combatMessage(buf, messageColorFromVictim(m));
        }
        if (m == &player) rogue.disturbed = true;
        if (!fireproof) exposeCreatureToFire(m);
        if (caster != &player || !reflected) splitMonster(m, caster);
    }
    for (short x = middle.x - 2; x <= middle.x + 2; x++) for (short y = middle.y - 2; y <= middle.y + 2; y++) {
        const pos p = { x, y };
        const short dx = x - middle.x, dy = y - middle.y;
        if (isPosInMap(p) && dx * dx + dy * dy <= 5 && (posEq(p, middle) || trickClear(middle, p))) exposeTileToFire(x, y, true);
    }
}

/* ---------- chain lightning ---------- */

// No wall between the two. Creatures do not count.
boolean trickClear(pos a, pos b) {
    pos line[MAX_BOLT_LENGTH];
    const short n = getLineCoordinates(line, a, b, NULL);
    for (short i = 0; i < n; i++) {
        if (posEq(line[i], b)) return true;
        if (cellHasTerrainFlag(line[i], (T_OBSTRUCTS_PASSABILITY | T_OBSTRUCTS_VISION))) return false;
    }
    return false;
}

static boolean wet(pos p) { return cellHasTerrainFlag(p, T_IS_DEEP_WATER) || pmapAt(p)->layers[LIQUID] == SHALLOW_WATER || pmapAt(p)->layers[LIQUID] == MUD; }

#define CHAIN_MOST 60

void trickChain(const bolt *theBolt, creature *caster, creature *first, boolean reflected) {
    char buf[COLS * 3], name[COLS];
    creature *hit[CHAIN_MOST];
    pos at[CHAIN_MOST], came[CHAIN_MOST];
    boolean kin[CHAIN_MOST];
    short n = 1, others = 0;
    const short most = rand_range(3, 6) - 1;            // of other kinds, besides the first
    const short all = 2 * staffDamage(theBolt->magnitude * FP_FACTOR);
    const enum monsterTypes kind = first->info.monsterID;
    hit[0] = first; at[0] = came[0] = first->loc; kin[0] = true;
    while (n < CHAIN_MOST) {
        // From the latest it reached, and failing that from any before. Its own kind always comes first.
        creature *next = NULL;
        short from = -1, best = 1000;
        for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
            creature *m = nextCreature(&it);
            boolean had = m == caster || m->decoy || gone(m) || (m->bookkeepingFlags & MB_SUBMERGED) || (m->info.flags & MONST_INVULNERABLE) || letheCaged(m);
            for (short i = 0; i < n && !had; i++) had = hit[i] == m;
            const boolean same = m->info.monsterID == kind;
            if (had || (!same && others >= most)) continue;
            for (short i = n - 1; i >= 0; i--) {
                const short d = distanceBetween(at[i], m->loc), score = (same ? 0 : 500) + d * 10 + (n - 1 - i);
                if (d > (wet(at[i]) && wet(m->loc) ? 6 : 3) || score >= best || !trickClear(at[i], m->loc)) continue;
                best = score; next = m; from = i;
            }
        }
        if (!next) break;
        hit[n] = next; at[n] = next->loc; came[n] = at[from];
        kin[n] = next->info.monsterID == kind;
        if (!kin[n]) others++;
        n++;
    }
    short killed = 0;
    for (short i = 0; i < n && !rogue.gameHasEnded; i++) {
        creature *m = hit[i];
        if (i && (playerCanSee(at[i].x, at[i].y) || playerCanSee(came[i].x, came[i].y))) uiEvent("arc", came[i], at[i], i, NULL);
        exposeTileToElectricity(at[i].x, at[i].y);
        if (gone(m)) continue;
        monsterName(name, m, true);
        const boolean seen = canSeeMonster(m);
        if (caster && caster != m && !reflected) moralAttack(caster, m);
        if (m->info.flags & MONST_INVULNERABLE) continue;
        if (inflictDamage(caster, m, kin[i] ? all : max(1, all / others), &lightningColor, false)) {
            if (m == &player) {
                killCreature(m, false);
                gameOver(caster == &player ? "Killed by your own chain lightning" : "Killed by chain lightning", true);
                return;
            }
            if (seen) { sprintf(buf, "the lightning %s %s", m->info.flags & MONST_INANIMATE ? "destroys" : "kills", name); combatMessage(buf, messageColorFromVictim(m)); }
            killCreature(m, false);
            killed++;
        } else {
            if (m != &player && m->creatureMode != MODE_PERM_FLEEING && m->creatureState != MONSTER_ALLY && m->creatureState != MONSTER_FLEEING) m->creatureState = MONSTER_TRACKING_SCENT;
            if (seen) { sprintf(buf, "the lightning %s %s", i ? "jumps to" : "hits", name); combatMessage(buf, messageColorFromVictim(m)); }
        }
    }
}

/* ---------- stone ---------- */

// The body stops: nothing hurts it, nothing heals it, and nothing in it goes on. What you carry is not part of it.
void trickStone(short turns) {
    if (player.status[STATUS_BURNING]) extinguishFireOnCreature(&player);
    player.status[STATUS_POISONED] = player.poisonAmount = 0;
    player.status[STATUS_BLEEDING] = 0;
    player.status[STATUS_STONE] = player.maxStatus[STATUS_STONE] = turns;
    player.status[STATUS_PARALYZED] = player.maxStatus[STATUS_PARALYZED] = turns;
    player.info.flags |= MONST_INVULNERABLE;
    player.info.foreColor = &gray;
    tr.rang = tr.thaw = false;
    rogue.disturbed = true;
    refreshDungeonCell(player.loc);
    refreshSideBar(-1, -1, false);
}

void trickFlesh(void) {
    if (!(player.info.flags & MONST_INVULNERABLE)) return;
    player.status[STATUS_STONE] = player.status[STATUS_PARALYZED] = 0;
    player.info.flags &= ~MONST_INVULNERABLE;
    player.info.foreColor = &white;
    refreshDungeonCell(player.loc);
}

void trickStoneTurn(void) {
    if (player.status[STATUS_STONE] == 1) tr.thaw = true;       // to the very end of the turn: the first move after it is yours
    else player.status[STATUS_PARALYZED] = --player.status[STATUS_STONE];
}

void trickThaw(void) {
    if (!tr.thaw) return;
    tr.thaw = false;
    if (!IS_STONE) return;
    trickFlesh();
    message("the stone lets go of you. You can move again.", 0);
}

void trickStoneStruck(creature *attacker) {
    char name[COLS], buf[COLS * 2];
    if (attacker->creatureState == MONSTER_WANDERING) attacker->creatureState = MONSTER_TRACKING_SCENT;
    if (!canSeeMonster(attacker)) return;
    uiEvent("block", attacker->loc, player.loc, 0, NULL);
    if (tr.rang) return;
    tr.rang = true;
    monsterName(name, attacker, true);
    sprintf(buf, "%s strikes stone", name);
    combatMessage(buf, 0);
}

/* ---------- the water of Lethe ---------- */

#define FORGOTTEN_TURNS 10

// Thrown, everyone here forgets you, and you forget the way. Drunk, only you do.
void trickLethe(boolean drunk) {
    boolean friend = false;
    if (!drunk) {
        for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
            creature *m = nextCreature(&it);
            if (m->decoy || gone(m) || boss(m) || (m->bookkeepingFlags & MB_CAPTIVE) || (m->info.flags & MONST_GETS_TURN_ON_ACTIVATION)) continue;
            m->forgotUntil = rogue.absoluteTurnNumber + FORGOTTEN_TURNS + 1;
            m->fooledBy = m->curious = m->wounds = 0;
            m->lastSeenPlayerAt = INVALID_POS;
            if (m == lethe.grudge) lethe.grudge = NULL;
            if (m->creatureState == MONSTER_TRACKING_SCENT) {
                m->creatureState = MONSTER_WANDERING;
                chooseNewWanderDestination(m);
            }
            if (m->creatureState != MONSTER_SLEEPING && !(m->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) {
                m->status[STATUS_CONFUSED] = max(m->status[STATUS_CONFUSED], FORGOTTEN_TURNS);
                m->maxStatus[STATUS_CONFUSED] = max(m->maxStatus[STATUS_CONFUSED], m->status[STATUS_CONFUSED]);
                if (m->creatureState == MONSTER_ALLY && canSeeMonster(m)) friend = true;
            }
        }
        letGo();
    }
    for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) {
        if (playerCanSee(x, y)) continue;
        pmap[x][y].flags &= ~(DISCOVERED | MAGIC_MAPPED | ITEM_DETECTED);
        refreshDungeonCell((pos){ x, y });
    }
    rogue.disturbed = true;
    if (drunk) message("It tastes of nothing. You look around... have you been here before?", 0);
    else {
        message("the flask shatters, and the smell of a river goes through every room. Nobody here remembers you.", 0);
        message(friend ? "Not even your own. And you no longer remember the way you came." : "And you no longer remember the way you came.", 0);
    }
}
