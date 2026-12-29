/*
 *  Legends.c
 *  The eighteen: one famous thing for each kind of weapon and armor, each with a power and a price.
 *
 *  Like Lethe.c, all of this is part of the rules and must play out the same way when a run is replayed.
 *  Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
 */
#include "Rogue.h"
#include "GlobalsBase.h"
#include "Globals.h"
#include "Lethe.h"

// How often they turn up. For testing: one for every so many levels, from the second on.
// 0 is the real thing: about 0.7 in a whole run, never more than two. (Empty the book when it goes back to 0.)
#define EVERY 0

legendState lg;
unsigned long legendsFound = 0;         // set by the page before a run begins: which ones the book already has

const legendEntry legends[L_COUNT] = {
    {0},
    { "Nobody's Coat", false, ARMOR, LEATHER_ARMOR, A_DAMPENING,
      "This can only be the coat of Nobody, which most scholars agree was never real. A king told a giant that Nobody was his name, and lived. They say that whoever wears it is forgotten the moment he is out of sight, by his enemies and by his friends alike. Only the king's dog is said to have known him.",
      "Enemies who cannot see you soon forget you: a chance of one in three each turn. No companion will follow you." },
    { "Drowned Man's Scales", true, ARMOR, SCALE_MAIL, A_RESPIRATION,
      "This appears to be the mail that sailors swear by and no one has ever seen. According to legend its owner went down with his ship and walked home along the bottom of the sea. The water never troubled him again. Fire did.",
      "Deep water is as good as floor and takes nothing from you. Fire hurts you twice as much." },
    { "Captive's Mail", true, ARMOR, CHAIN_MAIL, A_MUTUALITY,
      "If the stories are true, and few believe them, this was made from the chains of a hundred prisoners who escaped together. Whatever struck one of them hurt them all a little, so none of them fell. When at last one did, the rest were never quite whole again.",
      "Every wound is shared evenly with your companions, wherever they are on the level. Each one that dies takes 10 of your health for good." },
    { "Debtor's Harness", true, ARMOR, BANDED_MAIL, A_ABSORPTION,
      "You have heard of this in taverns, always from someone who owed money. It is said to forgive half of every wound until the fight is over. Then it collects. Many of its owners are said to have won their last battle.",
      "Half of each blow now, the other half over the next twenty turns, every debt at once. Taking it off settles nothing." },
    { "Briar", true, ARMOR, SPLINT_MAIL, A_REPRISAL,
      "This looks very much like the Briar, which was supposed to be a warning told to children. A knight prayed that nobody should ever strike him without regret. His prayer was granted. The songs do not agree on whether he was ever cut out of it.",
      "Half the time, whatever strikes you bleeds for as much. It never comes off, and you heal half as fast." },
    { "Tomb", true, ARMOR, PLATE_MAIL, A_REFLECTION,
      "It cannot be the Tomb, because the Tomb is a legend. The legend says a king who feared death had himself buried early, armor and all, and got up again. Nothing could kill him quickly. He was never seen to hurry.",
      "The first blow each turn takes no more than a tenth of your health. You walk at half speed." },

    { "Chiron's Wound", false, WEAPON, DAGGER, W_SLOWING,
      "Nobody has seen this blade and been well afterwards, so the descriptions vary. According to legend it was dipped once in the blood of the Hydra, and once was enough. It scratched the kindest healer who ever lived, who could not die, and could not mend either. It is still wet.",
      "Every stab adds poison, up to three times as strong, or five at once from hiding. It works on everything, even the dead. While anything it poisoned is alive, you do not heal by yourself." },
    { "Oathkeeper", false, WEAPON, SWORD, W_SPEED,
      "This appears to be the famous Oathkeeper, though there have been so many forgeries. The story goes that a knight swore over it to kill one man, and that it would cut nothing else until he had, not even bread. He was quite thin by the end. The other man was dead.",
      "Triple damage to the first enemy you strike, until it is dead. Until then it hurts nothing else. After that it is a plain sword for 50 turns, before it will swear again." },
    { "Grief", false, WEAPON, BROADSWORD, W_FORCE,
      "There is a rumor of a sword that broke with the heart of its owner and went on being used. This would be it. They say she was never so terrible as on the day she could hardly stand, and that no one ever saw her well again.",
      "Below half your health it hits harder the closer you are to death, up to three times. You cannot heal above half your health while you hold it." },
    { "Leash", true, WEAPON, WHIP, W_SLOWING,
      "The Leash is mentioned in only one book, and its author was later found to have been a goblin's footman. It is supposed to have belonged to a lady who never owned a servant she had not beaten first. They adored her. One morning she dropped it.",
      "What you strike and leave below a quarter of its health may serve you: one chance in four for each blow. Let go of the whip, for any reason, and they are all your enemies at once." },
    { "Duelist's Vow", true, WEAPON, RAPIER, W_PARALYSIS,
      "Every fencing school claims to have owned this once, and none can say where it went. Its master fought four hundred duels and needed one step for each. He is said to have been killed in an alley, by two boys with sticks.",
      "A lunge kills, once every 60 turns. The very greatest creatures lose half the health they have left instead. You take double damage with two or more enemies beside you." },
    { "Pendulum", true, WEAPON, FLAIL, W_MULTIPLICITY,
      "Clockmakers tell of a weight that was never meant to be a weapon. It was made to swing until the end of the world, and somebody took it down to see what would happen. According to legend he is walking still. He would very much like to sit.",
      "Every step in a row makes it hit harder, up to twice as hard. Stop, and it swings into you." },
    { "Bell", true, WEAPON, MACE, W_PARALYSIS,
      "This must be the bell from the drowned village, if there was a bell, or a village. They say it was rung against monsters, and that everything near it fell down at the sound. They do not like to say what came from farther away.",
      "Half of its blows make it toll. That stuns the enemies within two steps of you, wakes the whole level, and tells everything else where you are." },
    { "Gravemaker", false, WEAPON, HAMMER, W_FORCE,
      "Nobody knows if there ever was a Gravemaker. The oldest cemetery in the world is said to have been dug by one man in one night, through rock, with a headstone, and he is said to have eaten the wedding feast that was meant for the next day.",
      "Walk into a wall and it breaks, once every 150 turns. You grow hungry twice as fast." },
    { "Serpent of Cadmus", true, WEAPON, SPEAR, -1,
      "This appears to be a spear, which is how the legend begins as well. Cadmus killed the serpent of the war god with it, and in his old age he became one. The spear is supposed to have remembered both. It is warm, and it was not pointing that way before.",
      "Take it in hand and it uncoils and fights beside you, as strong as its enchantment, while your own hands are empty. It can only be put away when it is next to you, and is left behind if it is not near when you leave the level. If it is killed, it is a spear again where it fell, and sleeps for 500 turns." },
    { "Long Memory", true, WEAPON, PIKE, -1,
      "In the stories there is always an old soldier with a notched pike who has seen one of these before. This may be his. They say it learned the way each creature dies, once it had been shown, and never forgot. It was no use at all against a surprise.",
      "Each kill makes it stronger against that kind, for good, up to twice as strong. It does half damage to any kind it has never killed." },
    { "Harvest", true, WEAPON, AXE, W_MULTIPLICITY,
      "Farmers do not like to talk about the Harvest, and say it is only a name for a bad year. According to legend a reaper lost his fields, and went on reaping. He was never hungry, or tired, or hurt for long. Nothing else he ate did him any good.",
      "It heals you for every enemy it hits, three at most in one swing. Nothing else does." },
    { "Headsman", true, WEAPON, WAR_AXE, W_QUIETUS,
      "It is said that the Headsman is the name of the axe, and that the man who carried it was only called the Boy. It never needed a second stroke. It is also said that there was always someone to execute, and that when there was not, they took on a new boy.",
      "It finishes anything below a third of its health, and the very greatest creatures below a tenth. If it goes too long without a kill, it takes from you." },
};

/* ---------- Spent, and coming back ---------- */

short legendRecharge(short which) { return which == L_GRAVE ? 150 : which == L_VOW ? 60 : which == L_OATH ? 50 : which == L_SERPENT ? 500 : 0; }
boolean legendReady(short which) { return lg.ready[which] <= rogue.absoluteTurnNumber; }
void legendSpent(short which) { lg.ready[which] = rogue.absoluteTurnNumber + legendRecharge(which); }
static short left(short which) { return legendReady(which) ? 0 : lg.ready[which] - rogue.absoluteTurnNumber; }
short legendCharge(const item *theItem) {
    const short whole = legendRecharge(theItem->legend);
    return whole ? 100 - 100 * min(whole, left(theItem->legend)) / whole : 100;
}

/* ---------- Which ones, and where ---------- */

static uint64_t scatter(uint64_t h) {
    h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ULL;
    h = (h ^ (h >> 27)) * 0x94D049BB133111EBULL;
    return h ^ (h >> 31);
}
static uint64_t draw(short salt) { return scatter(rogue.seed + (uint64_t) (salt + 9001) * 0x9E3779B97F4A7C15ULL); }     // without touching the dice

// The ones nobody has found yet come first, in an order of their own; then the others.
static void makePlan(void) {
    short order[L_COUNT], n = 0;
    lg.planned = true;
    for (short known = 0; known < 2; known++) {
        const short from = n;
        for (short i = 1; i < L_COUNT; i++) if ((lg.found >> i & 1) == known) order[n++] = i;
        for (short i = n - 1; i > from; i--) { const short j = from + draw(i) % (i - from + 1), t = order[i]; order[i] = order[j]; order[j] = t; }
    }
    if (EVERY) {
        for (short depth = 2, next = 0; depth + EVERY - 1 <= gameConst->amuletLevel && next < n; depth += EVERY) lg.plan[depth + draw(100 + depth) % EVERY] = order[next++];
    } else {
        for (short i = 0; i < 2; i++) if (draw(200 + i) % 100 < 35) { const short depth = 4 + draw(210 + i) % (gameConst->amuletLevel - 4); if (!lg.plan[depth]) lg.plan[depth] = order[i]; }
    }
}

item *legendItem(short which) {
    const legendEntry *it = &legends[which];
    item *theItem = generateItem(it->category, it->kind);
    theItem->flags &= ~(ITEM_CURSED | ITEM_RUNIC | ITEM_RUNIC_HINTED | ITEM_RUNIC_IDENTIFIED | ITEM_ATTACKS_PENETRATE * (which == L_SERPENT));
    theItem->legend = which;
    theItem->enchant1 = 3 + rogue.depthLevel / 8;
    theItem->enchant2 = 0;
    theItem->vorpalEnemy = 0;
    if (it->rune >= 0) { theItem->enchant2 = it->rune; theItem->flags |= ITEM_RUNIC | ITEM_RUNIC_HINTED | ITEM_RUNIC_IDENTIFIED; }
    theItem->flags |= ITEM_IDENTIFIED | ITEM_PROTECTED;
    theItem->flags &= ~ITEM_CAN_BE_IDENTIFIED;
    theItem->charges = 0;
    theItem->strengthRequired = min(theItem->strengthRequired, 15);     // it fits whoever finds it, more or less
    theItem->foreColor = &legendColor;
    return theItem;
}

// A new level: if one of them belongs here, the most dangerous thing on it has it.
void legendsArrive(void) {
    if (!lg.planned) makePlan();
    if (rogue.depthLevel < 1 || rogue.depthLevel >= 50 || !lg.plan[rogue.depthLevel]) return;
    item *theItem = legendItem(lg.plan[rogue.depthLevel]);
    creature *best = NULL;
    long most = 0;
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if (monst->carriedItem || monst->carriedMonster || monst->creatureState == MONSTER_ALLY || monst == lethe.grudge || monst->status[STATUS_LIFESPAN_REMAINING]
            || (monst->bookkeepingFlags & (MB_CAPTIVE | MB_IS_DORMANT | MB_BOUND_TO_LEADER)) || (pmapAt(monst->loc)->flags & IS_IN_MACHINE)
            || (monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE | MONST_IMMOBILE | MONST_RESTRICTED_TO_LIQUID | MONST_DIES_IF_NEGATED | MONST_ATTACKABLE_THRU_WALLS))
            || (monst->info.abilityFlags & (MA_HIT_STEAL_FLEE | MA_KAMIKAZE)) || !monst->info.damage.upperBound) continue;
        const long score = monst->info.maxHP * (10L + monst->info.damage.lowerBound + monst->info.damage.upperBound);
        if (score > most) { most = score; best = monst; }
    }
    if (best) { best->carriedItem = theItem; return; }
    pos where;
    short tries = 0;
    do randomMatchingLocation(&where, FLOOR, NOTHING, -1);
    while (++tries < 200 && (pmapAt(where)->flags & (HAS_MONSTER | HAS_ITEM | HAS_STAIRS | IS_IN_MACHINE)));
    if (tries < 200) placeItemAt(theItem, where); else deleteItem(theItem);
}

/* ---------- What it says ---------- */

void legendName(char *root, const item *theItem, boolean details, boolean article) {
    const legendEntry *it = &legends[theItem->legend];
    sprintf(root, "%s%s", article && it->the ? "the " : "", it->name);
    if (!details) return;
    if (theItem->category & ARMOR) sprintf(root + strlen(root), " %s%i [%i]<%i>", theItem->enchant1 < 0 ? "" : "+", theItem->enchant1, theItem->armor / 10 + theItem->enchant1, theItem->strengthRequired);
    else sprintf(root + strlen(root), " %s%i <%i>", theItem->enchant1 < 0 ? "" : "+", theItem->enchant1, theItem->strengthRequired);
}

// The legend and what it comes to, for the item's own page.
void legendText(char *buf, const item *theItem) {
    const legendEntry *it = &legends[theItem->legend];
    sprintf(buf, "%s\n\n", it->told);
    encodeMessageColor(buf, strlen(buf), &orange);
    strcat(buf, it->plain);
    encodeMessageColor(buf, strlen(buf), &white);
    if (theItem->legend == L_HARNESS && lg.debt) sprintf(buf + strlen(buf), "\n\nYou owe it %i.", lg.debt);
    if (theItem->legend == L_OATH && lg.sworn) sprintf(buf + strlen(buf), "\n\nIt is sworn to %s%s.", isupper(lg.sworn->info.monsterName[0]) ? "" : "the ", lg.sworn->info.monsterName);
    if (theItem->legend == L_MEMORY) {
        short kinds = 0, best = 0;
        for (short i = 1; i < NUMBER_MONSTER_KINDS; i++) { if (lg.kills[i]) kinds++; if (lg.kills[i] > lg.kills[best]) best = i; }
        if (kinds) sprintf(buf + strlen(buf), "\n\nIt remembers %i kind%s of creature, and best of all the %s.", kinds, kinds == 1 ? "" : "s", monsterCatalog[best].monsterName);
    }
    if (left(theItem->legend)) sprintf(buf + strlen(buf), theItem->legend == L_SERPENT ? "\n\nIt is cold, and asleep, for %i more turns." : "\n\nIt is spent. It will be ready again in %i turns.", left(theItem->legend));
}

void legendGot(item *theItem) {
    const legendEntry *it = &legends[theItem->legend];
    char text[COLS * 14], title[COLS];
    legendName(title, theItem, false, true);
    title[0] = toupper(title[0]);
    sprintf(text, "%s\n%s", it->told, it->plain);
    rogue.disturbed = true;
    remember(8, "found %s%s on depth %i", it->the ? "the " : "", it->name, rogue.depthLevel);
    uiLegend(title, text, theItem);
}

/* ---------- Blows you strike ---------- */

static short besideYou(void) {
    short count = 0;
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if (distanceBetween(monst->loc, player.loc) == 1 && monstersAreEnemies(&player, monst) && !(monst->bookkeepingFlags & (MB_CAPTIVE | MB_IS_DYING | MB_SUBMERGED)) && !(monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) count++;
    }
    return count;
}

static const char *theName(const creature *monst) {
    static char name[COLS * 2];
    monsterName(name, (creature *) monst, true);
    return name;
}

// How much it does after all.
short legendStrike(creature *defender, short damage, boolean lunge) {
    char buf[COLS * 3];
    if (!rogue.weapon || !rogue.weapon->legend) return damage;
    lg.struck = true;
    if (damage <= 0) return damage;
    switch (rogue.weapon->legend) {
        case L_OATH:
            if (!lg.sworn && legendReady(L_OATH) && !(defender->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) {
                lg.sworn = defender;
                sprintf(buf, "Oathkeeper is sworn to %s", theName(defender));
                combatMessage(buf, &itemMessageColor);
            }
            if (lg.sworn == defender || !lg.sworn) return lg.sworn ? damage * 3 : damage;
            combatMessage("Oathkeeper will not cut anything else yet", &itemMessageColor);
            return 0;
        case L_GRIEF: return damage * (300 - 400 * clamp(player.currentHP, 0, player.info.maxHP / 2) / max(1, player.info.maxHP)) / 100;
        case L_VOW:
            if (!lunge || !legendReady(L_VOW) || damage >= defender->currentHP || (defender->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) return damage;
            legendSpent(L_VOW);
            return max(damage, defender->info.maxHP >= 120 ? (defender->currentHP + 1) / 2 : defender->currentHP);
        case L_PENDULUM: return damage * (4 + min(4, lg.steps)) / 4;
        case L_MEMORY: {
            const short kills = lg.kills[defender->info.monsterID];
            return kills ? damage * min(200, 80 + 20 * kills) / 100 : max(1, damage / 2);
        }
        default: return damage;
    }
}

static void finish(creature *defender, const char *how) {
    char buf[COLS * 3];
    sprintf(buf, "%s%s", theName(defender), how);
    combatMessage(buf, messageColorFromVictim(defender));
    letheKilled(&player, defender);
    inflictLethalDamage(&player, defender);
    killCreature(defender, false);
}

static void toll(void) {
    creature *stunned[40];
    short count = 0;
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it) && count < 40;) {
        creature *monst = nextCreature(&it);
        if (distanceBetween(monst->loc, player.loc) <= 2 && openPathBetween(player.loc, monst->loc) && monstersAreEnemies(&player, monst) && !(monst->bookkeepingFlags & (MB_CAPTIVE | MB_IS_DYING))) stunned[count++] = monst;
    }
    uiEvent("bell", player.loc, player.loc, 1, NULL);
    combatMessage("the Bell tolls, and everything on this level has heard it", &itemMessageColor);
    aggravateMonsters(DCOLS + DROWS, player.loc.x, player.loc.y, &gray);
    for (short i = 0; i < count; i++) {
        stunned[i]->ticksUntilTurn = max(stunned[i]->ticksUntilTurn, player.attackSpeed) + 150;
        flashMonster(stunned[i], &yellow, 100);
    }
}

// The blow has landed; it may have killed.
void legendStruck(creature *defender, short damage, boolean unaware) {
    char buf[COLS * 3];
    if (!rogue.weapon || !rogue.weapon->legend) return;
    const boolean dead = (defender->bookkeepingFlags & MB_IS_DYING) != 0;
    switch (rogue.weapon->legend) {
        case L_CHIRON:
            if (dead || (defender->info.flags & MONST_INVULNERABLE)) break;
            addPoison(defender, 5, clamp((unaware ? 5 : 3) - (defender->status[STATUS_POISONED] ? defender->poisonAmount : 0), 0, unaware ? 5 : 1));
            defender->mark |= MARK_WOUND;
            break;
        case L_LEASH:
            if (dead || defender->creatureState == MONSTER_ALLY || damage <= 0 || defender->currentHP * 4 > defender->info.maxHP || (defender->bookkeepingFlags & MB_CAPTIVE)
                || (defender->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE | MONST_IMMOBILE | MONST_DIES_IF_NEGATED)) || !rand_percent(25)) break;
            sprintf(buf, "%s gives in, and is yours for as long as you hold the Leash", theName(defender));
            becomeAllyWith(defender);
            defender->mark |= MARK_SERVANT;
            defender->status[STATUS_DISCORDANT] = 0;
            lg.servants++;
            combatMessage(buf, &goodMessageColor);
            break;
        case L_BELL: if (rand_percent(50)) toll(); break;
        case L_HARVEST:
            if (damage > 0 && lg.reaped++ < 3 && !(defender->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE))) player.currentHP = min(player.info.maxHP, player.currentHP + max(2, player.info.maxHP / 15));
            break;
        case L_HEADSMAN:
            if (!dead && damage > 0 && defender->currentHP * (defender->info.maxHP >= 120 ? 10 : 3) < defender->info.maxHP && !(defender->info.flags & MONST_INVULNERABLE)) finish(defender, defender->info.flags & MONST_INANIMATE ? " is split in two" : " loses its head");
            break;
        default: break;
    }
}

void legendKilled(const creature *decedent) {       // by your own hand, with what you hold
    if (HOLDS(L_MEMORY) && lg.kills[decedent->info.monsterID] < 100) lg.kills[decedent->info.monsterID]++;
    if (HOLDS(L_HEADSMAN)) lg.unfed = 0;
}

/* ---------- Blows you take ---------- */

short legendWound(creature *attacker, short damage, const color *flashColor, boolean unstoppable) {
    if (damage <= 0) return damage;
    if (attacker && HOLDS(L_VOW) && distanceBetween(attacker->loc, player.loc) <= 1 && besideYou() >= 2) damage *= 2;
    if (!rogue.armor) return damage;
    switch (rogue.armor->legend) {
        case L_SCALES:
            if (flashColor == &orange || (flashColor == &yellow && !attacker) || (flashColor && flashColor->red > 2 * flashColor->blue + 200 && flashColor->red > 2 * flashColor->green)) damage *= 2;
            break;
        case L_MAIL: {
            creature *friends[40];
            short count = 0;
            for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it) && count < 40;) {
                creature *monst = nextCreature(&it);
                if (monst->creatureState == MONSTER_ALLY && !(monst->bookkeepingFlags & (MB_BOUND_TO_LEADER | MB_IS_DYING | MB_CAPTIVE)) && !(monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE)) && monst != attacker) friends[count++] = monst;
            }
            if (!count) break;
            const short share = damage / (count + 1);
            damage -= share * count;
            for (short i = 0; i < count && share; i++) if (inflictDamage(NULL, friends[i], share, &red, true)) killCreature(friends[i], false);
            break;
        }
        case L_HARNESS:
            if (unstoppable || damage < 2) break;
            const short later = damage / 2;
            damage -= later;
            for (short i = 0; i < DEBT_TURNS; i++) lg.due[(lg.now + 1 + i) % DEBT_TURNS] += later * (i + 1) / DEBT_TURNS - later * i / DEBT_TURNS;
            lg.debt += later;
            break;
        case L_TOMB:
            if (lg.softened == rogue.absoluteTurnNumber + 1) break;             // it has had its blow this turn
            lg.softened = rogue.absoluteTurnNumber + 1;
            damage = min(damage, max(1, player.info.maxHP / 10));
            break;
        default: break;
    }
    return damage;
}

/* ---------- Getting better ---------- */

// Out of 1000: how fast you heal by yourself.
short legendRest(void) {
    if (HOLDS(L_HARVEST) || (HOLDS(L_GRIEF) && player.currentHP * 2 >= player.info.maxHP)) return 0;
    if (lg.wounded) return 0;
    return WEARS(L_BRIAR) ? 500 : 1000;
}

// What some magic would give you, and what you get.
short legendHealed(short amount) {
    if (amount <= 0) return amount;
    if (HOLDS(L_HARVEST)) return 0;
    if (HOLDS(L_GRIEF)) return clamp(player.info.maxHP / 2 - player.currentHP, 0, amount);
    return amount;
}

/* ---------- Letting go ---------- */

boolean legendMayLetGo(const item *theItem) {
    const char *why = theItem->legend == L_BRIAR ? "it has taken root. The Briar does not come off." :
        theItem->legend == L_SERPENT && lg.serpent && distanceBetween(lg.serpent->loc, player.loc) > 1 ? "the serpent is not beside you." : NULL;
    if (!why) return true;
    confirmMessages();
    messageWithColor(why, &itemMessageColor, 0);
    return false;
}

boolean legendMayTakeUp(const item *theItem) {
    if (theItem->legend != L_SERPENT || legendReady(L_SERPENT)) return true;
    confirmMessages();
    messageWithColor("it is cold bronze, and does not stir. Let it sleep a while longer.", &itemMessageColor, 0);
    return false;
}

/* ---------- The serpent ---------- */

static void growSerpent(void) {
    creature *it = lg.serpent;
    const short plus = max(0, rogue.weapon->enchant1), more = 23 + 5 * plus - it->info.maxHP;
    if (!more) return;
    it->info.maxHP += more;
    it->currentHP = max(1, it->currentHP + max(0, more));
    it->info.accuracy = 110 + 6 * plus;
    it->info.defense = 20 + 6 * plus;
    it->info.damage = (randomRange) { 1 + plus, 4 + 2 * plus, 2 };
}

static void uncoil(void) {
    creature *it = generateMonster(MK_SERPENT, false, false);
    if (it->carriedItem) { deleteItem(it->carriedItem); it->carriedItem = NULL; }
    lg.serpent = it;
    it->info.maxHP = 0;
    growSerpent();
    it->currentHP = lg.serpentHP ? min(it->info.maxHP, lg.serpentHP + (rogue.absoluteTurnNumber - lg.serpentSince) / 5) : it->info.maxHP;
    it->loc = getQualifyingPathLocNear(player.loc, true, T_DIVIDES_LEVEL & avoidedFlagsForMonster(&it->info), HAS_PLAYER, avoidedFlagsForMonster(&it->info), HAS_PLAYER | HAS_MONSTER | HAS_STAIRS, false);
    it->bookkeepingFlags |= MB_FOLLOWER;
    it->bookkeepingFlags &= ~MB_JUST_SUMMONED;
    it->leader = &player;
    it->creatureState = MONSTER_ALLY;
    it->ticksUntilTurn = 100;
    pmapAt(it->loc)->flags |= HAS_MONSTER;
    fadeInMonster(it);
    messageWithColor("the spear is warm, and then it is not a spear.", &itemMessageColor, 0);
}

static void coil(void) {
    creature *it = lg.serpent;
    lg.serpent = NULL;
    lg.serpentHP = max(1, it->currentHP);
    lg.serpentSince = rogue.absoluteTurnNumber;
    const pos where = it->loc;
    killCreature(it, true);
    refreshDungeonCell(where);
}

// The spear lies where the serpent was.
static void fallAt(pos loc) {
    item *theItem = packItems->nextItem;
    while (theItem && theItem->legend != L_SERPENT) theItem = theItem->nextItem;
    if (!theItem) return;
    if (rogue.weapon == theItem) unequipItem(theItem, true);
    if (rogue.swappedIn == theItem || rogue.swappedOut == theItem) rogue.swappedIn = rogue.swappedOut = NULL;
    removeItemFromChain(theItem, packItems);
    pos where;
    getQualifyingLocNear(&where, loc, true, 0, T_OBSTRUCTS_ITEMS | T_OBSTRUCTS_PASSABILITY, HAS_ITEM | HAS_STAIRS, false, false);
    placeItemAt(theItem, where);
}

void legendDied(creature *decedent, boolean administrative) {
    if (decedent == lg.sworn) {
        lg.sworn = NULL;
        if (!administrative) legendSpent(L_OATH);
        if (!administrative && HOLDS(L_OATH)) combatMessage("the oath is kept", &goodMessageColor);
    }
    if (administrative) { if (decedent == lg.serpent) lg.serpent = NULL; return; }
    if (decedent == lg.serpent) {
        lg.serpent = NULL;
        lg.serpentHP = 0;
        legendSpent(L_SERPENT);
        fallAt(decedent->loc);
        messageWithColor("the serpent is dead, or it is a spear again. It lies where it fell.", &badMessageColor, 0);
        return;
    }
    if (decedent != &player && decedent->creatureState == MONSTER_ALLY && WEARS(L_MAIL) && !(decedent->bookkeepingFlags & MB_BOUND_TO_LEADER) && !decedent->status[STATUS_LIFESPAN_REMAINING]) {
        player.info.maxHP = max(10, player.info.maxHP - 10);
        player.currentHP = min(player.currentHP, player.info.maxHP);
        messageWithColor("a link of the Captive's Mail goes cold. You will never be quite whole again.", &badMessageColor, 0);
    }
}

// You are leaving the level. Called while it is still the one you are on.
void legendsLeave(void) {
    if (lg.serpent) {
        const boolean near = distanceBetween(lg.serpent->loc, player.loc) <= 2;
        const pos where = lg.serpent->loc;
        coil();
        if (!near) {
            fallAt(where);
            messageWithColor("you have left the serpent behind.", &badMessageColor, 0);
        }
    }
}

/* ---------- Every turn ---------- */

static void freeServants(creatureList *list) {
    for (creatureIterator it = iterateCreatures(list); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if (!(monst->mark & MARK_SERVANT)) continue;
        monst->mark &= ~MARK_SERVANT;
        if (monst->creatureState != MONSTER_ALLY) continue;
        unAlly(monst);
        monst->joinedTurn = 0;
        if (list == monsters) refreshDungeonCell(monst->loc);
    }
}

// True if it killed you.
static boolean takes(short amount, const char *how) {
    if (amount <= 0) return false;
    player.currentHP -= amount;
    rogue.disturbed = true;
    if (player.currentHP > 0) return false;
    player.currentHP = 0;
    gameOver(how, true);
    return true;
}

boolean legendsTurn(void) {
    const short holding = rogue.weapon ? rogue.weapon->legend : 0;
    if (IS_STONE) return false;

    if (lg.debt) {                                  // whatever you are wearing by now
        lg.now = (lg.now + 1) % DEBT_TURNS;
        const short due = lg.due[lg.now];
        lg.due[lg.now] = 0;
        lg.debt = max(0, lg.debt - due);
        if (due) {
            const boolean wasDisturbed = rogue.disturbed;
            if (takes(due, "Killed by what you owed the Debtor's Harness")) return true;
            rogue.disturbed = wasDisturbed;
        }
    }

    if (holding == L_PENDULUM) {
        if (!posEq(player.loc, lg.last)) lg.steps = min(99, lg.steps + 1);
        else if (lg.struck) lg.steps = 0;           // it has done its work
        else if (lg.steps) {
            const short hurt = max(1, player.info.maxHP * 2 * min(4, lg.steps) / 100);
            lg.steps = 0;
            messageWithColor("you stop, and the Pendulum does not.", &badMessageColor, 0);
            uiEvent("hurt", player.loc, player.loc, hurt, NULL);
            if (takes(hurt, "Killed by the Pendulum")) return true;
        }
    } else lg.steps = 0;
    lg.last = player.loc;
    lg.struck = false;

    if (holding == L_HEADSMAN) {
        lg.unfed++;
        if (lg.unfed == 250) { messageWithColor("the Headsman is getting hungry.", &badMessageColor, 0); rogue.disturbed = true; }
        if (lg.unfed == 350) { messageWithColor("the Headsman begins to eat.", &badMessageColor, 0); rogue.disturbed = true; }
        if (lg.unfed >= 350 && lg.unfed % 5 == 0) {
            const boolean wasDisturbed = rogue.disturbed;
            if (takes(1, "Killed by the hungry Headsman")) return true;
            rogue.disturbed = wasDisturbed || player.currentHP * 4 < player.info.maxHP;
        }
    }

    if (lg.servants && holding != L_LEASH) {
        lg.servants = 0;
        freeServants(monsters);
        for (short n = 0; n < gameConst->deepestLevel; n++) if (levels[n].visited && n != rogue.depthLevel - 1) freeServants(&levels[n].monsters);
        messageWithColor("the Leash is slack, and everyone it held has noticed.", &badMessageColor, 0);
        rogue.disturbed = true;
    }

    if (holding == L_SERPENT) { if (lg.serpent) growSerpent(); else uncoil(); }
    else if (lg.serpent) coil();

    lg.reaped = 0;
    if (holding && lg.ready[holding] && legendReady(holding)) {
        lg.ready[holding] = 0;
        char buf[COLS];
        sprintf(buf, "%s%s is ready again.", legends[holding].the ? "the " : "", legends[holding].name);
        messageWithColor(buf, &itemMessageColor, 0);
    }

    lg.wounded = false;
    const boolean forgotten = WEARS(L_COAT) && !player.status[STATUS_DONNING];
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if (monst->mark & MARK_WOUND) {
            if (!monst->status[STATUS_POISONED]) monst->mark &= ~MARK_WOUND;
            else if (monst->creatureState != MONSTER_ALLY && !(monst->bookkeepingFlags & MB_IS_DYING)) lg.wounded = true;
        }
        if (forgotten && monst->creatureState == MONSTER_TRACKING_SCENT && !(monst->info.flags & MONST_ALWAYS_HUNTING) && !(pmapAt(monst->loc)->flags & IN_FIELD_OF_VIEW) && rand_percent(33)) {
            monst->creatureState = MONSTER_WANDERING;
            monst->lastSeenPlayerAt = monst->loc;
            chooseNewWanderDestination(monst);
        }
    }
    return false;
}
