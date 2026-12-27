/*
 *  Memory.c
 *  What the dungeon remembers: names, grudges, the past of things, companions, and the story of a run.
 *
 *  Like Lethe.c, all of this is part of the rules and must play out the same way when a run is replayed.
 *  Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
 */
#include <stdarg.h>
#include "Rogue.h"
#include "GlobalsBase.h"
#include "Globals.h"
#include "Lethe.h"

/* ---------- What happened ---------- */

void remember(short weight, const char *format, ...) {
    short n = lethe.logged;
    if (n == 60) {              // full: the least of them makes room
        short least = 0;
        for (short i = 1; i < 60; i++) if (lethe.log[i].weight < lethe.log[least].weight) least = i;
        if (lethe.log[least].weight > weight) return;
        memmove(&lethe.log[least], &lethe.log[least + 1], sizeof(memory) * (59 - least));
        n = 59;
    } else lethe.logged++;
    va_list args;
    va_start(args, format);
    vsnprintf(lethe.log[n].text, sizeof(lethe.log[n].text), format, args);
    va_end(args);
    lethe.log[n].depth = rogue.depthLevel;
    lethe.log[n].weight = weight;
}

static void plainName(char *buf, const item *theItem) { itemName(theItem, buf, false, false, NULL); }

// What a life is remembered for, in the order it happened. Where the ending is told by itself, only that; otherwise the first line says how it ended.
short letheChronicle(char lines[8][300], const char *how, boolean ended) {
    boolean used[60] = {false};
    short count = 0;
    char text[400];
    if (!ended) {
        strcpy(text, how);
        sprintf(lines[count++], "%s, on depth %i.", text, rogue.depthLevel);
    }
    for (short room = 5; room > 0; room--) {        // the five that matter most
        short top = -1;
        for (short i = 0; i < lethe.logged; i++) if (!used[i] && (top < 0 || lethe.log[i].weight > lethe.log[top].weight)) top = i;
        if (top >= 0) used[top] = true;
    }
    for (short i = 0; i < lethe.logged && count < 6; i++) {
        if (!used[i]) continue;
        strcpy(text, lethe.log[i].text);
        letheThird(text);
        text[0] = toupper(text[0]);
        snprintf(lines[count++], 300, "%s.", text);
    }
    if (rogue.weapon && rogue.weapon->deeds > 0) {
        plainName(text, rogue.weapon);
        sprintf(lines[count++], "Killed %i with the same %s.", rogue.weapon->deeds, text);
    }
    const item *most = NULL;
    short scrolls = 0;
    for (const item *theItem = packItems->nextItem; theItem; theItem = theItem->nextItem) {
        scrolls += theItem->timesEnchanted;
        if (!most || theItem->timesEnchanted > most->timesEnchanted) most = theItem;
    }
    if (most && most->timesEnchanted >= 3 && most->timesEnchanted * 2 > scrolls && count < 8) {
        plainName(text, most);
        sprintf(lines[count++], "%s %i scrolls of enchanting into one %s.", most->timesEnchanted == scrolls ? "Put all" : "Put", most->timesEnchanted, text);
    }
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it) && count < 8;) {
        creature *monst = nextCreature(&it);
        if (monst->creatureState == MONSTER_ALLY && monst->given[0]) {
            sprintf(lines[count++], "%s was there to the end.", monst->info.monsterName);
            break;
        }
    }
    return count;
}

/* ---------- Names ---------- */

// The ones with something to say, and a grudge to bear.
boolean lethePerson(const creature *monst) {
    switch (monst->info.monsterID) {
        case MK_KOBOLD: case MK_MONKEY: case MK_GOBLIN: case MK_GOBLIN_CONJURER: case MK_GOBLIN_MYSTIC:  case MK_GOBLIN_CHIEFTAN: case MK_NAGA: return true;
        default: return (monst->info.flags & (MONST_MALE | MONST_FEMALE)) != 0;
    }
}

// He, she or it, with a capital where a sentence begins.
static void proper(char *text, const creature *monst) {
    resolvePronounEscapes(text, monst);
    for (char *p = text; *p; p++) if ((p == text || (p > text + 1 && p[-1] == ' ' && p[-2] == '.') || p[-1] == '\n') && islower(*p)) *p = toupper(*p);
}


static const char *const givenNames[] = {
    "Orsa", "Grask", "Vell", "Muddle", "Hob", "Sister Teeth", "Ankle", "Brine", "Tollo", "Wick", "Nessa", "Gorrik", "Pepper", "Old Murk", "Ishka", "Dreg",
    "Lamprey", "Mossy", "Ruk", "Thimble", "Yaga", "Candle", "Bruggo", "Ditch", "Fenn", "Skerry", "Umber", "Kettle", "Vorrin", "Little Ash", "Quarrel", "Tansy",
    "Harrow", "Zub", "Nettle", "Copper", "Moth", "Jarl", "Sallow", "Bishop", "Cinder", "Oxley", "Dimity", "Rattle", "Sorrow", "Plum", "Hollis", "Tarn" };
static const char *const pasts[] = {
    "guarded a door for nine years and was never told what was behind it",
    "was caught stealing a spoon", "lost a bet, and then everything else", "came down here to look for a brother",
    "used to sing, and was asked to stop", "was sold twice, the second time at a loss", "will not say what $HESHE did, only that $HESHE would do it again",
    "remembers the sun, and describes it wrongly", "dug the pit that $HESHE was later kept in", "cooked for forty, badly, for as long as there were forty",
    "walked out of a war, and was walked back into it", "was named after somebody better", "once met a king, who asked for directions",
    "carried the lamp for people who did not come back", "can count to twelve, and is proud of it", "has been to the river, and forgotten why" };
#define COUNT(list) ((short) (sizeof(list) / sizeof(*(list))))

void letheRename(creature *monst) {      // after a change of shape, say: the same person, whatever it looks like
    if (!monst->given[0]) return;
    strncpy(monst->kindName, monst->info.monsterName, sizeof(monst->kindName) - 1);
    snprintf(monst->info.monsterName, sizeof(monst->info.monsterName), "%s the %s", monst->given, monst->kindName);
}

static void giveName(creature *monst) {
    if (monst->given[0]) return;
    short n = rand_range(0, COUNT(givenNames) - 1);
    for (short tries = 0; tries < COUNT(givenNames) && (lethe.usedNames[n / 32] >> (n % 32) & 1); tries++) n = (n + 1) % COUNT(givenNames);
    lethe.usedNames[n / 32] |= 1L << (n % 32);
    strcpy(monst->given, givenNames[n]);
    letheRename(monst);
}

void letheChristen(creature *monst) {
    if (monst->trait) return;
    monst->trait = rand_range(1, TRAIT_COUNT - 1);
    short n = rand_range(0, COUNT(pasts) - 1);
    for (short tries = 0; tries < COUNT(pasts) && (lethe.usedPasts >> n & 1); tries++) n = (n + 1) % COUNT(pasts);
    if ((lethe.usedPasts | 1UL << n) == (1UL << COUNT(pasts)) - 1) lethe.usedPasts = 0;       // all told: begin again
    lethe.usedPasts |= 1UL << n;
    monst->pastLine = n;
}

void letheJoined(creature *monst) {
    if (monst->status[STATUS_LIFESPAN_REMAINING] || (monst->bookkeepingFlags & MB_BOUND_TO_LEADER) || (monst->info.flags & (MONST_DIES_IF_NEGATED)) || monst == &player) return;
    char old[COLS];
    strcpy(old, monst->info.monsterName);
    const boolean known = monst->given[0] != '\0';
    letheChristen(monst);
    giveName(monst);
    monst->joinedTurn = rogue.absoluteTurnNumber;
    if (lethe.grudge == monst) {
        lethe.grudge = NULL;
        remember(9, "made a friend of %s, who had wanted you dead", monst->info.monsterName);
    } else if (!known) remember(5, "took up with %s on depth %i", monst->info.monsterName, rogue.depthLevel);
}

/* ---------- Companions ---------- */

static const struct { const char *name, *told, *shown, *lines[3]; } traits[TRAIT_COUNT] = {
    {0},
    { "Coward", "leaves a fight early, and so is there for the next one", "hangs back. So that is how it is",
      { "I should say now that I am not brave. But I am quick, and I will always come back.", "Is anything following you? Is anything following you now?", "I will carry things. I am good at carrying things, at the back." } },
    { "Vengeful", "goes after whoever has hurt you, near or far", "goes straight for the one that hurt you",
      { "I remember every one of them. Let me out and I will show you which.", "You would not be hurt twice by the same hand. Not with me there.", "I keep a list. You need not be on it." } },
    { "Loyal", "will not leave you when you are badly hurt", "will not leave your side while you are hurt",
      { "If you open this, then I am yours. It is not complicated.", "They told me to change sides and I would not, and here I am.", "I stay where I am put. I would rather be put with you." } },
    { "Hungry for glory", "goes in first, and comes out last", "goes in ahead of you, shouting",
      { "Do you know who I am? No? You will. Everyone will.", "Point me at something large.", "There ought to be a song about me. I have written most of it." } },
    { "Quiet", "lets sleeping things lie, until you do not", "waits, and leaves the first move to you",
      { "Not so loud.", "...", "I heard you coming three rooms ago. We can work on that." } },
    { "Curious", "looks behind things, and sometimes finds something", "has found something",
      { "That wall is newer than the others. Did you see? You did not see.", "What is that you are carrying? What does it do? What does it do if you lick it?", "I came down here to see what was down here. I have not finished." } },
};

void letheTraitShown(creature *monst) {
    char buf[COLS * 3];
    if (monst->traitSeen || !monst->given[0] || !canSeeMonster(monst)) return;
    monst->traitSeen = true;
    sprintf(buf, "%s %s.", monst->given, traits[monst->trait].shown);
    messageWithColor(buf, &tellingColor, 0);
}

void letheCaptiveLine(char *buf, const creature *monst) {
    char text[COLS * 4];
    sprintf(text, "\"%s\"\n\n$HESHE %s.", traits[monst->trait].lines[monst->pastLine % 3], pasts[monst->pastLine]);
    proper(text, monst);
    strcpy(buf, monst->trait ? text : "");
}

void letheCreatureStory(char *buf, const creature *monst) {
    char line[COLS * 5];
    buf[0] = '\0';
    if (monst == lethe.grudge && lethe.grudgeTold) {
        sprintf(buf, "%s", lethe.grudgeWhy);
        return;
    }
    if (!monst->trait || (monst->creatureState != MONSTER_ALLY && !(monst->bookkeepingFlags & MB_CAPTIVE))) return;
    if (monst->bookkeepingFlags & MB_CAPTIVE) { letheCaptiveLine(buf, monst); return; }
    sprintf(line, "%s %s.", monst->given, pasts[monst->pastLine]);
    strcat(buf, line);
    if (monst->traitSeen) { sprintf(line, " %s: %s.", traits[monst->trait].name, traits[monst->trait].told); strcat(buf, line); }
    if (monst->growth) {
        static const char *const how[] = { "", "$HESHE has begun to know what $HESHE is doing.", "$HESHE has seen a good deal, and it shows.", "There is little left down here that $HESHE has not fought." };
        strcat(buf, " ");
        strcat(buf, how[min(3, monst->growth)]);
    }
    proper(buf, monst);
}

// The nearest enemy is not everyone's idea of the most important one.
creature *letheAllyTarget(creature *ally, creature *closest, short *distance) {
    if (!closest || !ally->trait) return closest;
    if (ally->trait == TRAIT_VENGEFUL && !closest->wounds) {
        creature *best = NULL;
        for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
            creature *target = nextCreature(&it);
            if (target == ally || target->wounds <= 0 || (target->bookkeepingFlags & MB_SUBMERGED) || !monsterWillAttackTarget(ally, target)
                || !openPathBetween(ally->loc, target->loc) || distanceBetween(ally->loc, target->loc) > 12) continue;
            if (!best || distanceBetween(ally->loc, target->loc) < distanceBetween(ally->loc, best->loc)) best = target;
        }
        if (best) {
            *distance = distanceBetween(ally->loc, best->loc);
            letheTraitShown(ally);
            return best;
        }
    }
    if (ally->trait == TRAIT_QUIET && (closest->creatureState == MONSTER_SLEEPING || closest->creatureState == MONSTER_WANDERING)
        && closest->currentHP >= closest->info.maxHP && distanceBetween(player.loc, closest->loc) > 1) {
        if (canSeeMonster(closest)) letheTraitShown(ally);
        *distance = max(DROWS, DCOLS);
        return NULL;
    }
    return closest;
}

short letheAllyLeash(creature *ally, creature *closest, short leash) {
    if (!closest) return leash;
    if (ally == lg.serpent) return 25;
    if (ally->trait == TRAIT_VENGEFUL && closest->wounds > 0) return max(leash, 20);
    if (ally->trait == TRAIT_GLORY) {
        if (distanceBetween(ally->loc, player.loc) >= leash) letheTraitShown(ally);
        return max(leash, 11);
    }
    return leash;
}

short letheAllyFlees(creature *ally, creature *closest) {
    if (!closest || !ally->trait || ally->info.turnsBetweenRegen <= 0) return -1;
    const short health = 100 * ally->currentHP / max(1, ally->info.maxHP), away = distanceBetween(ally->loc, closest->loc);
    if (ally->trait == TRAIT_COWARD && health <= 60 && away < 10) { letheTraitShown(ally); return 1; }
    if (ally->trait == TRAIT_LOYAL && 2 * player.currentHP < player.info.maxHP && distanceBetween(ally->loc, player.loc) < 10
        && !(ally->info.flags & MONST_MAINTAINS_DISTANCE)) { if (health <= 50) letheTraitShown(ally); return 0; }
    if (ally->trait == TRAIT_GLORY && health > 12 && !(ally->info.flags & MONST_MAINTAINS_DISTANCE)) return 0;
    return -1;
}

void letheAllyLooks(creature *ally) {
    if (ally->trait != TRAIT_CURIOUS || !rand_percent(9)) return;
    char buf[COLS * 3];
    for (short i = max(1, ally->loc.x - 3); i <= min(DCOLS - 2, ally->loc.x + 3); i++) {
        for (short j = max(1, ally->loc.y - 3); j <= min(DROWS - 2, ally->loc.y + 3); j++) {
            if (!cellHasTMFlag((pos){ i, j }, TM_IS_SECRET) || !playerCanSeeOrSense(ally->loc.x, ally->loc.y) || !playerCanDirectlySee(i, j)) continue;
            discover(i, j);
            refreshDungeonCell((pos){ i, j });
            uiEvent("find", ally->loc, (pos){ i, j }, 0, NULL);
            if (ally->traitSeen) {
                sprintf(buf, "%s has found something else.", ally->given);
                messageWithColor(buf, &tellingColor, 0);
            } else letheTraitShown(ally);
            rogue.disturbed = true;
            return;
        }
    }
}

static void grow(creature *ally) {
    static const short needed[] = { 5, 14, 28 };
    char buf[COLS * 3];
    if (ally->growth >= 3 || ally->deeds < needed[ally->growth]) return;
    ally->growth++;
    const short more = max(3, ally->info.maxHP / 8);
    ally->info.maxHP += more;
    ally->currentHP += more;
    ally->info.accuracy += 6;
    ally->info.defense += 6;
    ally->info.damage.upperBound += max(1, ally->info.damage.upperBound / 10);
    if (canSeeMonster(ally)) {
        static const char *const how[] = { "stands a little straighter", "has stopped looking over $HISHER shoulder", "looks at the dark as if it were $HISHER" };
        sprintf(buf, "%s %s.", ally->given, how[ally->growth - 1]);
        resolvePronounEscapes(buf, ally);
        messageWithColor(buf, &advancementMessageColor, 0);
        uiEvent("grow", ally->loc, ally->loc, ally->growth, NULL);
    }
    if (ally->growth == 3) remember(6, "watched %s become something to be afraid of", ally->info.monsterName);
}

/* ---------- Harm, and who did it ---------- */

void letheHurt(creature *attacker, creature *defender, short damage) {
    if (damage <= 0 || !attacker || attacker == defender) return;
    beyondHurt(attacker, defender, damage);
    if (defender == &player) {
        attacker->wounds = min(10000, attacker->wounds + damage);
        letheMoment(M_HIT, attacker->info.monsterName, damage, attacker, false);
        const short left = player.currentHP - damage;
        if (left > 0 && left * 100 <= player.info.maxHP * 15 && (!lethe.lowest || left < lethe.lowest)) {
            lethe.lowest = left;
            strncpy(lethe.lowestTo, attacker->info.monsterName, sizeof(lethe.lowestTo) - 1);
        }
    } else if (attacker == &player) { defender->hurt = min(10000, defender->hurt + damage); letheMost(T_BIGGEST, damage); }
}

static const char *article(const char *name) { return isupper(name[0]) ? "" : isVowelish((char *) name) ? "an " : "a "; }

void letheKilled(creature *killer, creature *decedent) {        // by a blow
    if (decedent->info.flags & MONST_INANIMATE) return;
    if (killer == &player) legendKilled(decedent);
    if (killer == &player && rogue.weapon && !rogue.weapon->quiverNumber) {
        rogue.weapon->deeds++;
        snprintf(rogue.weapon->lastDeed, sizeof(rogue.weapon->lastDeed), "%s%s", article(decedent->info.monsterName), decedent->info.monsterName);
    } else if (killer != &player && killer->creatureState == MONSTER_ALLY && killer->given[0]) killer->deeds++;
}

void letheTurnedAside(creature *attacker) {
    if (rogue.armor && attacker != &player) rogue.armor->deeds++;
}

void letheDied(creature *decedent) {
    char buf[COLS * 3];
    if (decedent == &player) return;
    beyondDied(decedent);
    if (decedent->hurt > 0 && decedent->creatureState != MONSTER_ALLY && !(decedent->info.flags & MONST_INANIMATE)) letheMoment(M_KILLED, decedent->info.monsterName, 0, decedent, false);
    if (decedent->creatureState == MONSTER_ALLY && !(decedent->info.flags & MONST_INANIMATE) && !(decedent->bookkeepingFlags & MB_BOUND_TO_LEADER)) letheMoment(M_LOST, decedent->info.monsterName, 0, decedent, false);
    if (decedent == lethe.grudge) {
        remember(9, "settled things with %s on depth %i", decedent->info.monsterName, rogue.depthLevel);
        lethe.grudge = NULL;
        if (canSeeMonster(decedent)) {
            sprintf(buf, "%s will not be coming back.", decedent->given);
            messageWithColor(buf, &goodMessageColor, 0);
        }
        return;
    }
    if (decedent->creatureState == MONSTER_ALLY) {
        if (!decedent->given[0] || (decedent->bookkeepingFlags & MB_BOUND_TO_LEADER)) return;
        char who[COLS * 3];
        strcpy(who, pasts[decedent->pastLine]);
        resolvePronounEscapes(who, decedent);
        remember(8, "lost %s, who %s, on depth %i", decedent->info.monsterName, who, rogue.depthLevel);
        const long turns = rogue.absoluteTurnNumber - decedent->joinedTurn;
        if (turns > 100) sprintf(buf, "%s is dead. You had come a long way together.", decedent->given);
        else sprintf(buf, "%s is dead. You hardly knew $HIMHER.", decedent->given);
        resolvePronounEscapes(buf, decedent);
        messageWithColor(buf, &badMessageColor, 0);
        return;
    }
    if (decedent->bookkeepingFlags & (MB_CAPTIVE | MB_IS_DORMANT)) return;
    // Everyone who was there learns a little from it.
    if (!(decedent->info.flags & (MONST_INANIMATE | MONST_DIES_IF_NEGATED))) {
        for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
            creature *ally = nextCreature(&it);
            if (ally->creatureState == MONSTER_ALLY && ally->given[0] && distanceBetween(ally->loc, decedent->loc) <= 7) { ally->deeds++; grow(ally); }
        }
    }
    // The first of each great kind is worth a mention.
    const short kind = decedent->info.monsterID;
    if (decedent->info.maxHP >= 45 && decedent->hurt > 0 && !(lethe.killedKinds[kind / 32] >> (kind % 32) & 1)) {
        lethe.killedKinds[kind / 32] |= 1UL << (kind % 32);
        remember(min(8, 2 + decedent->info.maxHP / 25), "brought down %s%s on depth %i", article(decedent->info.monsterName), decedent->info.monsterName, rogue.depthLevel);
    }
}

/* ---------- The past of things ---------- */

#define HAS_A_PAST (WEAPON | ARMOR | RING | STAFF | CHARM | WAND)

void letheGot(item *theItem) {
    if (theItem->legend && !theItem->foundDepth) legendGot(theItem);
    if (!theItem->foundDepth) theItem->foundDepth = rogue.playerTurnNumber || rogue.absoluteTurnNumber ? rogue.depthLevel : -1;
    if (theItem->category & AMULET) remember(10, "took the Amulet of Yendor");
}

static const char *ordinal(short n) {
    static const char *const words[] = { "", "first", "second", "third", "fourth", "fifth", "sixth", "seventh", "eighth", "ninth", "tenth", "eleventh", "twelfth", "thirteenth", "fourteenth", "fifteenth",
        "sixteenth", "seventeenth", "eighteenth", "nineteenth", "twentieth", "twenty-first", "twenty-second", "twenty-third", "twenty-fourth", "twenty-fifth", "twenty-sixth" };
    return n > 0 && n < 27 ? words[n] : "deepest";
}

// "You enchanted it on the third level, and twice on the fourth." The numbers on it may still be a secret; the deed is not.
static void letheEnchantments(char *buf, const item *theItem) {
    short depth[16], times[16], groups = 0;
    buf[0] = '\0';
    for (short i = 0; i < 16 && theItem->enchantedOn[i]; i++) {
        if (groups && depth[groups - 1] == theItem->enchantedOn[i]) times[groups - 1]++;
        else { depth[groups] = theItem->enchantedOn[i]; times[groups++] = 1; }
    }
    if (!groups) return;
    if (groups > 4) { sprintf(buf, " You have enchanted it %i times, first on the %s level and last on the %s.", theItem->timesEnchanted, ordinal(depth[0]), ordinal(depth[groups - 1])); return; }
    strcpy(buf, " You enchanted it");
    static const char *const often[] = { "", "", "twice ", "three times ", "four times " };
    for (short g = 0; g < groups; g++) {
        sprintf(buf + strlen(buf), "%s %son the %s%s", g ? (groups == 2 ? ", and" : g == groups - 1 ? " and" : ",") : "", times[g] < 5 ? often[times[g]] : "many times ", ordinal(depth[g]), g ? "" : " level");
    }
    strcat(buf, ".");
}

void letheItemStory(char *buf, const item *theItem) {
    char line[COLS * 3];
    buf[0] = '\0';
    if (!(theItem->category & HAS_A_PAST) || theItem->quiverNumber || !theItem->foundDepth) return;
    if (theItem->foundDepth < 0) strcat(buf, "You brought it with you.");
    else { sprintf(line, "You found it on depth %i.", theItem->foundDepth); strcat(buf, line); }
    if ((theItem->category & WEAPON) && theItem->deeds) {
        if (theItem->deeds == 1) sprintf(line, " It has killed once: %s.", theItem->lastDeed);
        else sprintf(line, " It has killed %i, most lately %s.", theItem->deeds, theItem->lastDeed);
        strcat(buf, line);
    }
    if ((theItem->category & ARMOR) && theItem->deeds) { sprintf(line, " It has turned aside %i blow%s.", theItem->deeds, theItem->deeds == 1 ? "" : "s"); strcat(buf, line); }
    letheEnchantments(line, theItem);
    strcat(buf, line);
    if (theItem->past[0]) { strcat(buf, " "); strcat(buf, theItem->past); }
}

/* ---------- Grudges ---------- */

static boolean couldHoldOne(const creature *monst) {
    return monst->creatureState != MONSTER_ALLY && !(monst->bookkeepingFlags & (MB_CAPTIVE | MB_IS_DORMANT | MB_BOUND_TO_LEADER | MB_IS_DYING | MB_HAS_DIED))
        && (lethePerson(monst) || (monst->carriedItem && monst->carriedItem->foundDepth)) && !(monst->info.flags & (MONST_INANIMATE | MONST_IMMOBILE | MONST_RESTRICTED_TO_LIQUID | MONST_DIES_IF_NEGATED | MONST_CARRY_ITEM_100))
        && !monst->carriedMonster && !monst->status[STATUS_ENTERS_LEVEL_IN] && !monst->status[STATUS_LIFESPAN_REMAINING] && !monst->status[STATUS_DISCORDANT] && monst->currentHP > 0;
}

// Someone you hurt, or who hurt you, or who has something of yours, is still standing as you go. It will not leave it at that.
void letheLeaving(void) {
    char name[COLS * 3], what[COLS * 3];
    if (rogue.depthLevel >= gameConst->amuletLevel - 1 && !lethe.grudge) return;
    if (WEARS(L_COAT) && !lethe.grudge) return;                  // Nobody is remembered
    creature *who = NULL;
    short most = 0;
    const boolean pending = lethe.grudge && !lethe.grudgeAway;
    boolean here = false;
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if (monst == lethe.grudge) here = true;
        if (!couldHoldOne(monst)) continue;
        const boolean thief = monst->carriedItem && monst->carriedItem->foundDepth;
        short score = monst == lethe.grudge ? 30000 : (thief ? 1000 : 0) + (monst->wounds * 100 / max(1, player.info.maxHP) >= 20 ? monst->wounds : 0) + (monst->hurt * 3 >= monst->info.maxHP ? monst->hurt : 0);
#ifdef LETHE_TEST
        extern short lethe_force;
        if (lethe_force == 60 && score < 1000) score += 1000;
#endif
        if (score > most) { most = score; who = monst; }
    }
    if (pending && !here) { lethe.grudge = NULL; return; }       // lost touch, levels ago
    if (!who || (lethe.grudge && !pending) || (pending && who != lethe.grudge)) return;
    if (!pending && (lethe.grudges >= 5 || !(most >= 1000 || rand_percent(65)))) return;

    const boolean again = who == lethe.grudge, thief = who->carriedItem && who->carriedItem->foundDepth;
    demoteMonsterFromLeadership(who);
    who->leader = NULL;
    who->bookkeepingFlags &= ~(MB_FOLLOWER | MB_LEADER | MB_SEIZED | MB_SEIZING | MB_SUBMERGED | MB_ABSORBING | MB_ALREADY_SEEN);
    giveName(who);
    lethe.grudgeDepth = rogue.depthLevel;
    lethe.grudgeDue = rogue.depthLevel + rand_range(1, 3);
    sprintf(lethe.grudgeWhy, again ? "%s has met you before, more than once, and has not had enough." : thief ? "%s took something of yours on depth %i, and got away with it." : who->wounds * 2 > player.info.maxHP
            ? "%s nearly had you on depth %i, and has thought of little else." : who->hurt > who->wounds ? "You hurt %s on depth %i, and left. %s remembers." : "%s fought you on depth %i. You left before it was finished.",
            who->info.monsterName, lethe.grudgeDepth, who->given);
    if (!again) {
        lethe.grudges++;
        remember(thief ? 6 : 4, thief ? "were robbed by %s on depth %i" : "left %s alive on depth %i", who->info.monsterName, rogue.depthLevel);
    }

    // It helps itself to whatever you left lying about.
    if (!who->carriedItem && (who->info.damage.upperBound > 0)) {
        item *best = NULL;
        for (item *theItem = floorItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {
            if (!(theItem->category & (WEAPON | ARMOR)) || theItem->quiverNumber || (theItem->flags & ITEM_CURSED) || (pmapAt(theItem->loc)->flags & IS_IN_MACHINE)) continue;
            if (!best || (theItem->foundDepth && !best->foundDepth)) best = theItem;
        }
        if (best) {
            removeItemFromChain(best, floorItems);
            pmapAt(best->loc)->flags &= ~HAS_ITEM;
            who->carriedItem = best;
        }
    }
    if (who->carriedItem) {
        item *theItem = who->carriedItem;
        const boolean yours = theItem->foundDepth != 0;
        plainName(name, theItem);
        sprintf(what, theItem->category & ARMOR ? " $HESHE is wearing %s %s." : theItem->category & WEAPON ? " $HESHE is holding %s %s." : " $HESHE still has %s %s.", yours ? "your" : theItem->category & ARMOR ? "somebody's" : isVowelish(name) ? "an" : "a", name);
        if (strlen(lethe.grudgeWhy) + strlen(what) < sizeof(lethe.grudgeWhy)) strcat(lethe.grudgeWhy, what);
        proper(lethe.grudgeWhy, who);
        snprintf(theItem->past, sizeof(theItem->past), thief ? "%s stole it from you on depth %i, and you took it back." : yours ? "%s took it from where you left it on depth %i, and you took it back." : "%s had it from depth %i, until it met you again.", who->info.monsterName, rogue.depthLevel);
        if (!again) {
            if (theItem->category & ARMOR) who->info.defense += 15;
            if (theItem->category & WEAPON) { who->info.damage.upperBound += 1 + who->info.damage.upperBound / 4; who->info.accuracy += 10; }
        }
    }

    // It goes with you, in its own time.
    player.bookkeepingFlags &= ~MB_SEIZED;
    pmapAt(who->loc)->flags &= ~HAS_MONSTER;
    removeCreature(monsters, who);
    lethe.grudge = who;
    lethe.grudgeAway = true;
    lethe.grudgeTold = false;
}

void letheArrived(void) {
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) nextCreature(&it)->curious = 0;      // whatever they heard, it was elsewhere
    creature *who = lethe.grudge;
    if (!who || !lethe.grudgeAway || rogue.depthLevel < lethe.grudgeDue) return;
    pos where;
    short tries = 0;
    do randomMatchingLocation(&where, FLOOR, NOTHING, -1);
    while (++tries < 200 && ((pmapAt(where)->flags & (HAS_MONSTER | HAS_ITEM | HAS_STAIRS | IN_FIELD_OF_VIEW | IS_IN_MACHINE)) || distanceBetween(where, rogue.upLoc) < 15));
    if (tries >= 200) return;                        // the next level, then
    // It has kept up with you: better by a tenth for each level it has followed you down.
    for (short deeper = rogue.depthLevel - lethe.grudgeDepth; deeper > 0; deeper--) {
        who->info.maxHP += max(2, who->info.maxHP / 7);
        who->info.accuracy += 4;
        who->info.defense += 3;
        who->info.damage.upperBound += max(1, who->info.damage.upperBound / 10);
        who->info.damage.lowerBound += who->info.damage.lowerBound / 10;
    }
    who->currentHP = who->info.maxHP;
    who->info.abilityFlags &= ~MA_HIT_STEAL_FLEE;
    who->info.flags &= ~MONST_FLEES_NEAR_DEATH;
    who->loc = where;
    who->depth = rogue.depthLevel;
    who->spawnDepth = rogue.depthLevel;
    who->machineHome = 0;
    who->creatureMode = MODE_NORMAL;
    who->creatureState = MONSTER_WANDERING;
    who->targetCorpseLoc = INVALID_POS;
    who->lastSeenPlayerAt = INVALID_POS;
    who->targetWaypointIndex = -1;
    who->ticksUntilTurn = 100;
    for (short s = 0; s < NUMBER_OF_STATUS_EFFECTS; s++) if (s != STATUS_LEVITATING && s != STATUS_IMMUNE_TO_FIRE && s != STATUS_INVISIBLE) who->status[s] = 0;
    who->poisonAmount = who->weaknessAmount = 0;
    prependCreature(monsters, who);
    pmapAt(where)->flags |= HAS_MONSTER;
    lethe.grudgeAway = false;
    lethe.grudgeDepth = rogue.depthLevel;
}

/* ---------- Every turn ---------- */

void letheRemembers(void) {
    char buf[COLS * 3];
    if (rogue.gameHasEnded || player.currentHP <= 0) return;
    if (player.currentHP * 100 <= player.info.maxHP * 15 && (!lethe.lowest || player.currentHP < lethe.lowest)) {       // and it was no blow
        lethe.lowest = player.currentHP;
        strcpy(lethe.lowestTo, player.status[STATUS_BURNING] ? "+in a fire" : player.status[STATUS_POISONED] ? "+of poison" : "+");
    }
    if (lethe.lowest && player.currentHP * 2 >= player.info.maxHP) {            // you lived
        letheCount(T_NEAR);
        if (lethe.lowestTo[0] == '+') remember(lethe.lowest <= 2 ? 6 : 4, "came within %i health of dying%s%s", lethe.lowest, lethe.lowestTo[1] ? " " : "", lethe.lowestTo + 1);
        else remember(lethe.lowest <= 2 ? 6 : 4, "came within %i health of dying to %s%s", lethe.lowest, article(lethe.lowestTo), lethe.lowestTo);
        lethe.lowest = 0;
    }
    if (lethe.grudge && !lethe.grudgeAway && !lethe.grudgeTold && canSeeMonster(lethe.grudge) && !player.status[STATUS_HALLUCINATING]) {
        creature *who = lethe.grudge;
        lethe.grudgeTold = true;
        rogue.disturbed = true;
        sprintf(buf, "%s has found you.", who->info.monsterName);
        messageWithColor(buf, &badMessageColor, 0);
        uiEvent("grudge", who->loc, who->loc, 0, NULL);
        uiStoryOf(who->info.monsterName, lethe.grudgeWhy, who);
        remember(5, "met %s again on depth %i", who->info.monsterName, rogue.depthLevel);
        wakeUp(who);
        who->creatureState = MONSTER_TRACKING_SCENT;
    }
}
