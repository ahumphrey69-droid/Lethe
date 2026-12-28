/*
 *  Ending.c
 *  How it ended: the last turns of a run, told in a few sentences.
 *
 *  The game keeps what happened lately. When you die it asks what killed you, what brought that on, what you were
 *  in the middle of, and what you tried; and it sets those facts side by side, without saying what they meant.
 *  It only watches: nothing here changes a run or draws from its luck.
 */
#include <stdarg.h>
#include "Rogue.h"
#include "GlobalsBase.h"
#include "Globals.h"
#include "Lethe.h"

#define KEPT 300
#define LOOK_BACK 50                            // turns, always

typedef struct moment { unsigned long turn; short what, hp, n; boolean blind, wet; const creature *who; char name[48], with[32]; } moment;
static moment kept[KEPT];
static short total;                             // ever noted; the last KEPT of them are here
static short healthOn[64];                      // by turn
static unsigned long healthTurn[64];            // and which turn that was: some pass without a word
static short healthThen(unsigned long turn) {   // what he had on that turn, or the last known before it
    for (short k = 0; k < 60 && turn >= (unsigned long) k; k++) if (healthTurn[(turn - k) % 64] == turn - k && healthOn[(turn - k) % 64]) return healthOn[(turn - k) % 64];
    return 0;
}
static boolean was[NUMBER_OF_STATUS_EFFECTS];
static short lastDepth;

static short tally[T_COUNT];
void letheCount(short what) { if (!rogue.gameHasEnded && tally[what] < 30000) tally[what]++; }
void letheMost(short what, short n) { if (n > tally[what]) tally[what] = n; }
short letheTally(short what) { return tally[what]; }

void letheEndingBegins(void) { memset(tally, 0, sizeof(tally)); memset(kept, 0, sizeof(kept)); memset(healthOn, 0, sizeof(healthOn)); memset(healthTurn, 0, sizeof(healthTurn)); memset(was, 0, sizeof(was)); total = 0; lastDepth = 0; }

static char hand[32];                           // the staff or wand that is doing its work right now
void letheUsing(const char *what) { strncpy(hand, what ? what : "", sizeof(hand) - 1); }

void letheMoment(short what, const char *name, short n, const creature *who, boolean blind) {
    moment *m = &kept[total++ % KEPT];
    if (total >= 30000) total = KEPT + total % KEPT;
    m->turn = rogue.absoluteTurnNumber; m->what = what; m->hp = player.currentHP; m->n = n; m->who = who; m->blind = blind;
    m->wet = cellHasTerrainFlag(player.loc, T_IS_DEEP_WATER) ? 2 : pmapAt(player.loc)->layers[LIQUID] == SHALLOW_WATER || pmapAt(player.loc)->layers[SURFACE] == FLOOD_WATER_SHALLOW ? 1 : 0;
    strcpy(m->with, what == M_KILLED ? hand : "");
    if (what == M_KILLED) letheCount(T_KILLS);
    if (what == M_HIT) letheMost(T_WORST, n);
    if (what == M_DRANK || what == M_READ) {
        if (blind) letheCount(T_BLIND);
        if (tableForItemCategory(what == M_DRANK ? POTION : SCROLL)[n].magicPolarity < 0) letheCount(what == M_DRANK ? T_BADDRINK : T_BADREAD);
    }
    if (what == M_BEGAN && (n == STATUS_BURNING || n == STATUS_POISONED || n == STATUS_PARALYZED)) letheCount(n == STATUS_BURNING ? T_FIRE : n == STATUS_POISONED ? T_POISON : T_STILL);
    strncpy(m->name, name ? name : "", sizeof(m->name) - 1); m->name[sizeof(m->name) - 1] = '\0';
}

static const short watched[] = { STATUS_BURNING, STATUS_POISONED, STATUS_PARALYZED, STATUS_CONFUSED, STATUS_NAUSEOUS, STATUS_DARKNESS, STATUS_HALLUCINATING, STATUS_STUCK, STATUS_SLOWED, STATUS_STONE };

// What has begun and what is over since the last look.
static void changes(void) {
    for (unsigned short i = 0; i < sizeof(watched) / sizeof(*watched); i++) {
        const short s = watched[i];
        const boolean now = player.status[s] > 0 && !(s == STATUS_PARALYZED && IS_STONE);
        if (now != was[s]) letheMoment(now ? M_BEGAN : M_OVER, NULL, s, NULL, false);
        was[s] = now;
    }
    if (lastDepth != rogue.depthLevel) { if (lastDepth) letheMoment(M_ARRIVED, NULL, lastDepth, NULL, false); lastDepth = rogue.depthLevel; }
}

void letheEndingTurn(void) { changes(); healthOn[rogue.absoluteTurnNumber % 64] = player.currentHP; healthTurn[rogue.absoluteTurnNumber % 64] = rogue.absoluteTurnNumber; }

/* ---------- Telling it ---------- */

static char *out;
static short said;


static unsigned int turnOfPhrase(short salt, short ways) {
    unsigned int v = (unsigned int) rogue.absoluteTurnNumber * 374761393u + (unsigned int) rogue.seed * 668265263u + salt * 2246822519u;
    v = (v ^ (v >> 13)) * 1274126177u;
    return ((v ^ (v >> 16)) >> 4) % ways;
}
static const char *word(short n) {
    static const char *const ones[] = { "no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen" };
    static const char *const tens[] = { "", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety" };
    static char spelled[4][24]; static short k;
    if (n >= 0 && n < 20) return ones[n];
    k = (k + 1) % 4;
    if (n < 0 || n > 99) sprintf(spelled[k], "%i", n);
    else if (n % 10) sprintf(spelled[k], "%s-%s", tens[n / 10], ones[n % 10]);
    else strcpy(spelled[k], tens[n / 10]);
    return spelled[k];
}
static const char *s(short n) { return n == 1 ? "" : "s"; }
static void say(const char *format, ...) {
    char text[400];
    va_list args; va_start(args, format); vsnprintf(text, sizeof(text), format, args); va_end(args);
    text[0] = toupper(text[0]);
    for (char *p = text; *p; p++) if (p[0] == '.' && p[1] == ' ') p[2] = toupper(p[2]);
    if (strlen(out) + strlen(text) + 2 >= 700) return;
    if (said++) strcat(out, " ");
    strcat(out, text);
}
static void many(char *buf, const char *name) {
    const short l = strlen(name);
    strcpy(buf, name);
    if (l > 1 && name[l - 1] == 'y' && !strchr("aeiou", name[l - 2])) strcpy(buf + l - 1, "ies");
    else if (l > 2 && (name[l - 1] == 's' || name[l - 1] == 'x' || !strcmp(name + l - 2, "ch") || !strcmp(name + l - 2, "sh"))) strcat(buf, "es");
    else strcat(buf, "s");
}
static void one(char *buf, const char *name) { sprintf(buf, "%s%s", isupper(name[0]) ? "" : isVowelish((char *) name) ? "an " : "a ", name); }
static void the(char *buf, const char *name) { sprintf(buf, "%s%s", isupper(name[0]) || !strncmp(name, "the ", 4) ? "" : "the ", name); }

typedef struct crowd { char name[8][48]; short count[8]; short names, heads; const creature *seen[24]; } crowd;
static void joins(crowd *c, const moment *m) {
    for (short i = 0; i < c->heads; i++) if (c->seen[i] == m->who) return;
    if (c->heads == 24) return;
    c->seen[c->heads++] = m->who;
    for (short i = 0; i < c->names; i++) if (!strcmp(c->name[i], m->name)) { c->count[i]++; return; }
    if (c->names < 8) { strcpy(c->name[c->names], m->name); c->count[c->names++] = 1; }
}
// "a goblin conjurer and two jackals"
static void listed(char *buf, const crowd *c) {
    char part[80];
    buf[0] = '\0';
    const short most = min(3, c->names);
    for (short i = 0; i < most; i++) {
        if (c->count[i] == 1) one(part, c->name[i]);
        else { char p[60]; many(p, c->name[i]); sprintf(part, "%s %s", word(c->count[i]), p); }
        if (i) strcat(buf, i == most - 1 && c->names <= 3 ? " and " : ", ");
        strcat(buf, part);
    }
    if (c->names > 3) strcat(buf, " and more");
}

static short awake(short within) {
    short n = 0;
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        const creature *m = nextCreature(&it);
        if (m->creatureState == MONSTER_TRACKING_SCENT && !(m->bookkeepingFlags & (MB_CAPTIVE | MB_IS_DYING)) && m->currentHP > 0 && !(m->info.flags & MONST_INANIMATE)
            && distanceBetween(m->loc, player.loc) <= within && openPathBetween(m->loc, player.loc)) n++;
    }
    return n;
}

// The one who died: named once, and "he" from then on.
static boolean named;
static const char *He(void) { if (named) return "He"; named = true; return "The wanderer"; }
static const char *him(void) { if (named) return "him"; named = true; return "the wanderer"; }

// What had already gone wrong in the last fifty turns, before (or beside) the fight that ended it. Returns whether there was an earlier fight.
static boolean whatCameBefore(unsigned long now, unsigned long since, const crowd *last, boolean only) {
    const unsigned long from = now > LOOK_BACK ? now - LOOK_BACK : 0;
    const short first = max(0, total - KEPT), full = max(1, player.info.maxHP);
    crowd met = {0};
    const moment *weapon = NULL, *armor = NULL, *washed = NULL, *stolen = NULL, *lost = NULL, *moved = NULL, *fell = NULL, *start = NULL;
    short ateWeapon = 0, ateArmor = 0, gone = 0, killed = 0, low = full, lines = 0;
    boolean followed = false;
    char a[240], b[160];
    for (short i = first; i < total; i++) {
        const moment *m = &kept[i % KEPT];
        if (m->turn < from) continue;
        switch (m->what) {
            case M_HIT: { boolean same = false; for (short k = 0; k < last->heads; k++) same |= last->seen[k] == m->who; if (m->turn < since && !same) { if (!start) start = m; joins(&met, m); } } if (moved) for (short k = first; k < i && !followed; k++) { const moment *o = &kept[k % KEPT]; followed = o->what == M_HIT && o->who == m->who && o->turn <= moved->turn && o->turn >= from; } break;
            case M_KILLED: for (short k = 0; k < met.heads; k++) if (met.seen[k] == m->who) { killed++; break; } break;
            case M_ATE_WEAPON: weapon = m; ateWeapon++; break;
            case M_ATE_ARMOR: armor = m; ateArmor++; break;
            case M_WASHED: gone++; if (!washed || m->n > washed->n) washed = m; break;
            case M_STOLEN: stolen = m; break;
            case M_LOST: lost = m; break;
            case M_FELL: fell = m; break;
            case M_ARRIVED: moved = m; followed = false; break;
        }
    }
    for (unsigned long t = from + 1; t < since; t++) { const short h = healthThen(t); if (h > 0) low = min(low, h); }

    if (met.heads && !start->wet && ateWeapon < 2 && ateArmor < 2 && low * 2 >= full && !killed && !followed) met.heads = 0;       // nothing came of it
    const boolean sooner = met.heads > 0 || (washed && washed->turn < since) || (fell && fell->turn < since) || (lost && lost->turn < since) || (ateWeapon >= 2 && weapon->turn < since) || (ateArmor >= 2 && armor->turn < since);
    if (only != sooner) return false;              // told before the last fight if there was another, and after it if not

    a[0] = '\0';
    if (ateWeapon >= 2) sprintf(a, "ate his %s down to %i", weapon->name, weapon->n);
    if (ateArmor >= 2) sprintf(a + strlen(a), "%s his %s%s to %i", ateWeapon >= 2 ? " and" : "ate", armor->name, ateWeapon >= 2 ? "" : " down", armor->n);
    if (met.heads) {
        char who[240]; listed(who, &met);
        const char *place = start->wet == 2 ? " in deep water" : start->wet ? " in the shallows" : "";
        if (a[0]) say("%s caught %s%s and %s.", who, him(), place, a);
        else if (low * 2 < full) say("%s caught %s%s and brought him down to %i health.", who, him(), place, low);
        else say("%s caught %s%s.", who, him(), place);
        lines++;
        if (killed == met.heads) say("He killed %s.", killed == 1 ? "it" : killed == 2 ? "both" : "them all"); else if (killed) say("He killed %s of them.", word(killed));
    } else if (a[0]) { say("Acid %s.", a); lines++; }
    if (lost) { the(b, lost->name); if (b[0] == 't') memmove(b, "his", 3); say("%s died at %s side.", b, "his"); lines++; }
    if (fell && lines < 3 && fell->turn < now) { say("%s fell to depth %i.", He(), rogue.depthLevel); lines++; }
    else if (moved && lines < 3 && moved->turn < now && (followed || met.heads)) { say("%s took the stairs %s%s.", He(), moved->n > rogue.depthLevel ? "up" : "down", followed ? met.heads + last->heads == 1 ? ", and it followed" : ", and they followed" : ""); lines++; }
    if (washed && lines < 3) {
        if (gone == 1) say("The water took his %s.", washed->name); else say("The water took his %s and %s other thing%s.", washed->name, word(gone - 1), s(gone - 1));
        lines++;
    }
    if (stolen && lines < 3) { say("His %s had been stolen.", stolen->name); lines++; }
    if (!lines && low * 5 <= full) { say("%s had already been down to %i health, and come back.", He(), low); lines++; }
    return sooner;
}

void letheEnding(char *buf, const char *how) {
    if (beyondEnding(buf, how)) return;
    char a[240], b[120];
    const unsigned long now = rogue.absoluteTurnNumber;
    const short full = max(1, player.info.maxHP), first = max(0, total - KEPT);
    out = buf; buf[0] = '\0'; said = 0; named = false;
    if (rogue.quit || (strncmp(how, "Killed", 6) && strncmp(how, "Burned", 6) && strncmp(how, "Died", 4) && strncmp(how, "Starved", 7) && strncmp(how, "Drained", 7))) return;
    changes();

    // the last turn on which all was well
    short calm, then = 0;
    for (calm = 1; calm < LOOK_BACK && (unsigned long) calm < now; calm++) { then = healthThen(now - calm); if (then * 10 >= full * 7) break; }
    for (short back = calm + 1, flat = 0; back < LOOK_BACK && (unsigned long) back < now; back++) {      // and what he had before the first blow, past a miss or two
        const short h = healthThen(now - back);
        if (h > then) { then = h; calm = back; flat = 0; } else if (h < then || ++flat > 5) break;
    }
    const boolean sudden = calm < LOOK_BACK && then * 10 >= full * 7;
    const unsigned long since = now > (unsigned long) calm ? now - calm : 0;

    crowd hitters = {0}, dead = {0};
    short killAt = -1, triedAt = -1, movedAt = -1, burnedAt = -1, confusedAt = -1;      // in the order in which they happened
    const moment *lastHit = NULL, *hole = NULL, *cloud = NULL, *flask = NULL, *lastKill = NULL, *tries[8];
    short hits = 0, potions = 0, scrolls = 0, tried = 0, blind = 0, began[NUMBER_OF_STATUS_EFFECTS], over[NUMBER_OF_STATUS_EFFECTS];
    for (short i = 0; i < NUMBER_OF_STATUS_EFFECTS; i++) began[i] = over[i] = -1;
    for (short i = first; i < total; i++) {
        const moment *m = &kept[i % KEPT];
        if (m->turn < since) continue;
        switch (m->what) {
            case M_HIT: joins(&hitters, m); lastHit = m; hits++; break;
            case M_KILLED: joins(&dead, m); lastKill = m; killAt = i; break;
            case M_DRANK: case M_READ:
                if (tried == 8) { memmove(tries, tries + 1, sizeof(*tries) * 7); tried--; }
                tries[tried++] = m; triedAt = i;
                if (m->blind) { blind++; if (m->what == M_DRANK) potions++; else scrolls++; }
                if (m->what == M_DRANK && m->n == POTION_DESCENT) hole = m;
                if (m->what == M_DRANK && m->n == POTION_POISON) cloud = m;
                if (m->what == M_DRANK && m->n == POTION_INCINERATION) flask = m;
                break;
            case M_BEGAN: began[m->n] = now - m->turn; over[m->n] = -1; if (m->n == STATUS_BURNING) burnedAt = i; if (m->n == STATUS_CONFUSED) confusedAt = i; break;
            case M_FELL: case M_ARRIVED: movedAt = i; break;
            case M_OVER: over[m->n] = now - m->turn; break;
        }
    }
    const boolean byFall = strstr(how, "by a fall") != NULL, byFire = !strncmp(how, "Burned", 6), byPoison = !strncmp(how, "Died", 4), starved = !strncmp(how, "Starved", 7);
    const boolean byBlow = !byFall && !byFire && !byPoison && !starved && lastHit && lastHit->turn + 1 >= now && lastHit->n >= lastHit->hp && strstr(how, lastHit->name);
    const boolean byThing = !byFall && !byFire && !byPoison && !starved && !byBlow && !strncmp(how, "Killed by ", 10);
    const short near = awake(9), before = byBlow ? lastHit->hp : healthThen(now - 1);
    short among = 0;                                                        // of those who hurt him, how many he killed
    for (short i = 0; i < dead.heads; i++) for (short k = 0; k < hitters.heads; k++) if (dead.seen[i] == hitters.seen[k]) { among++; break; }
    boolean struck = false;                                                 // the last blow has been told

    // 1. how it began; and if he won, how he stood when it was over
    const boolean won = dead.heads && !near && !byBlow, earlier = whatCameBefore(now, since, &hitters, true);
    const short left = won && among == hitters.heads ? lastKill->hp : before;
    if (won && among == hitters.heads) calm = max(1, calm - (short) (now - lastKill->turn));
    if (hitters.heads && !(byBlow && hits == 1 && (tried || dead.heads))) {
        listed(a, &hitters);
        if (byBlow && hits == 1) {
            if (then * 10 >= full * 9 && calm == 1) say("One blow from %s was enough.", a);
            else say("%s had %i health left when %s hit him for %i.", He(), lastHit->hp, a, lastHit->n);
            struck = true;
        } else if (!sudden || then <= left || left <= 0) {
            if (left > 0) say("%s had worn %s down to %i health.", a, him(), left); else say("%s had found %s.", a, him());
        } else if (earlier && calm > 4) say("Then %s found him with %i health. %s turns later he had %i.", a, then, word(calm), left);
        else if (calm <= 4) say("%s took %s from %i health to %i in %s turn%s.", a, him(), then, left, word(calm), s(calm));
        else switch (turnOfPhrase(1, 3)) {
            case 0: say("%s wore %s down from %i health to %i.", a, him(), then, left); break;
            case 1: say("%s had %i health when %s found him. %s turns later he had %i.", He(), then, a, word(calm), left); break;     // the number is made upper case below
            default: say("It took %s %s turns to bring %s from %i health to %i.", a, word(calm), him(), then, left); break;
        }
    }

    // 2. what he did about it, in the order in which he did it
    const boolean triedFirst = tried && dead.heads && triedAt < killAt, movedLast = dead.heads && movedAt > killAt;
    const boolean aflame = triedFirst && byFire && burnedAt >= 0 && burnedAt < killAt && over[STATUS_BURNING] < 0;
    const boolean astray = triedFirst && confusedAt >= 0 && confusedAt < killAt && player.status[STATUS_CONFUSED];
    const short toldSoFar = said;
    if (!earlier && !movedLast) whatCameBefore(now, since, &hitters, false);
    for (short part = 0; part < 2; part++) {
    if (part == (triedFirst ? 1 : 0) && dead.heads) {
        const boolean between = said > toldSoFar;                 // something else has been told since "it" was named
        char with[60] = "", state[120] = "";
        if (lastKill->with[0]) sprintf(with, " with %s", lastKill->with);
        if (aflame) sprintf(state, "burning%s, ", astray ? ", and no longer knowing which way was which" : "");
        else if (astray) strcpy(state, "no longer knowing which way was which, ");
        const char *who = He();
        if (state[0] && !strcmp(who, "He")) who = "he";
        if (among && among == hitters.heads) {
            if (among == 1 && between) the(a, lastKill->name);
            else { strcpy(a, among == 1 ? "it" : among == 2 ? "both" : "all "); if (among > 2) strcat(a, word(among)); }
            say("%s%s killed %s%s.", state, who, a, among == 1 ? with : "");
        } else if (among) say("%s%s killed %s of them.", state, who, word(among));
        else { listed(a, &dead); say("%s%s killed %s%s.", state, who, a, dead.heads == 1 ? with : ""); }
        if (!earlier && movedLast) whatCameBefore(now, since, &hitters, false);
    }
    if (part == (triedFirst ? 0 : 1)) {
    if (blind >= 2) {
        a[0] = b[0] = '\0';
        if (potions) sprintf(a, "%s unknown potion%s", potions == 1 ? "an" : word(potions), s(potions));
        if (scrolls) sprintf(b, "%s %sscroll%s", scrolls == 1 ? "a" : word(scrolls), potions ? "" : "unknown ", s(scrolls));
        const moment *last = tries[tried - 1];
        sprintf(a + strlen(a), "%s%s", potions && scrolls ? " and " : "", b);
        say("%s %s%s whatever was left: %s%s%s.", He(), won && !triedFirst ? "then " : "", potions && scrolls ? "drank and read" : potions ? "drank" : "read", a, last->blind ? ", the last of them " : "", last->blind ? last->name : "");
    } else if (tried) {
        const moment *m = tries[tried - 1];
        const char *did = m->what == M_DRANK ? "drank" : "read", *thing = m->what == M_DRANK ? "potion" : "scroll";
        if (m->blind) say("%s %s%s an unknown %s, and it was %s.", He(), won && !triedFirst ? "then " : "", did, thing, m->name);
        else say("%s %s%s a %s of %s.", He(), won && !triedFirst ? "then " : "", did, thing, m->name);
    }

    }
    }

    // 3. the state he was in
    const boolean outNow = over[STATUS_BURNING] >= 0 && over[STATUS_BURNING] <= 2;
    if (player.status[STATUS_BURNING] && !byFire && !byFall) say("%s was on fire.", He());
    if (began[STATUS_PARALYZED] >= 0 && (player.status[STATUS_PARALYZED] || (over[STATUS_PARALYZED] >= 0 && over[STATUS_PARALYZED] <= 3))) say("%s could not move.", He());
    else if (player.status[STATUS_STUCK] && !byPoison) say("%s was stuck fast.", He());
    else if (player.status[STATUS_CONFUSED] && !astray) say("%s no longer knew which way was which.", He());
    else if (player.status[STATUS_DARKNESS] && began[STATUS_DARKNESS] >= 0) say("It was too dark for %s to see what was coming.", him());

    if (over[STATUS_STONE] >= 0 && over[STATUS_STONE] <= 6 && (near || byBlow)) say("%s had turned to stone, and they had waited.", He());

    // 4. what killed him
    if (byFall) {
        if (!hole) say("%s went down into the dark with %i health.", He(), before);
        else say("The floor opened under %s.", him());
        say(outNow || player.status[STATUS_BURNING] ? "The fire went out. The fall killed him." : "The fall killed him.");
    } else if (byPoison) {
        if (hitters.heads || dead.heads) say(near ? "The poison got there first." : "The poison was still in him."); else say("Poison took %s from %i health to nothing.", him(), then);
    } else if (byFire) {
        if (aflame) say("The fire did not go out."); else if (flask) say("%s burned in it.", He()); else if (began[STATUS_BURNING] > 0) say("%s burned for %s turn%s.", He(), word(began[STATUS_BURNING]), s(began[STATUS_BURNING])); else say("The fire was quick.");
    } else if (starved) {
        if (rogue.gold > 0) say("%s starved with %li gold in his pocket.", He(), rogue.gold); else say("%s starved.", He());
    } else if (byBlow && !struck) {
        if (hits == 1) { one(a, lastHit->name); say("Then %s hit him for %i, and he had %i.", a, lastHit->n, lastHit->hp); }
        else if (hitters.names > 1) { short same = 1; for (short i = 0; i < hitters.names; i++) if (!strcmp(hitters.name[i], lastHit->name)) same = hitters.count[i];
            if (same > 1) { many(b, lastHit->name); sprintf(a, "one of the %s", b); } else the(a, lastHit->name);
            say("%s struck last.", a);
        } else if (lastHit->n >= lastHit->hp * 3) say("The last blow was for %i.", lastHit->n);
        else say(turnOfPhrase(3, 2) ? "One more blow did it." : "The next blow was the last.");
    } else if (byThing) {
        const char *w = how + 10;
        if (cloud) say("%s never got out of the cloud.", He());
        else if (!hitters.heads && sudden && calm > 1) say("%s took %s from %i health to nothing in %s turns.", w, him(), then, word(calm));
        else if (hitters.heads) say("%s did the rest.", w);
        else say("%s was enough.", w);
    }

    // 5. what might have been
    const short up = distanceBetween(player.loc, rogue.upLoc), down = distanceBetween(player.loc, rogue.downLoc);
    const boolean seesUp = rogue.depthLevel > 1 && up <= 6 && (pmapAt(rogue.upLoc)->flags & (DISCOVERED | MAGIC_MAPPED)), seesDown = down <= 6 && (pmapAt(rogue.downLoc)->flags & (DISCOVERED | MAGIC_MAPPED));
    short unknown = 0, life = 0, away = 0;
    for (const item *it = packItems->nextItem; it; it = it->nextItem) {
        if (!(it->category & (POTION | SCROLL))) continue;
        if (!tableForItemCategory(it->category)[it->kind].identified) unknown += it->quantity;
        else if (it->category == POTION && it->kind == POTION_LIFE) life++;
        else if (it->category == SCROLL && it->kind == SCROLL_TELEPORT) away++;
    }
    if (starved || byFall) return;
    boolean fire = false;
    for (const item *it = packItems->nextItem; it; it = it->nextItem) fire |= it->category == WEAPON && it->kind == INCENDIARY_DART;
    if (fire && byBlow && near && lastHit->wet) say("He had fire to throw, and stood in water.");
    else if (life) say("There was a potion of life in his pack.");
    else if (away && !byPoison) say("He still had a scroll of teleportation.");
    else if (near && (seesUp || seesDown)) { const short d = max(1, seesDown && (!seesUp || down < up) ? down : up); say("The stairs were %s step%s away.", word(d), s(d)); }
    else if (unknown >= 3 && !blind && calm > 3) say("There were %s potions and scrolls in his pack that he had never tried.", word(unknown));
    else if (byBlow && near >= 2 && among) say("%s were still standing.", word(near));
}

// What is kept as it was told to you, told of him instead.
void letheThird(char *text) {
    static const char *const swaps[][2] = { { "yourself", "himself" }, { "your ", "his " }, { "you were ", "he was " }, { "you had ", "he had " }, { "you.", "him." }, { "you ", "him " }, { "you,", "him," } };
    char done[400] = "";
    short n = 0;
    if (!strncmp(text, "were ", 5)) { strcpy(done, "was "); n = 4; text[0] = '\0'; memmove(text, text + 5, strlen(text + 5) + 1); }
    for (const char *p = text; *p && n < 380;) {
        boolean swapped = false;
        if (p == text || !isalpha(p[-1])) for (unsigned short i = 0; i < sizeof(swaps) / sizeof(*swaps) && !swapped; i++) {
            const short l = strlen(swaps[i][0]);
            if (strncmp(p, swaps[i][0], l)) continue;
            strcpy(done + n, swaps[i][1]); n += strlen(swaps[i][1]); p += l; swapped = true;
        }
        if (!swapped) { done[n++] = *p++; done[n] = '\0'; }
    }
    if (n > 3 && !strcmp(done + n - 4, " you")) strcpy(done + n - 3, "him");
    strcpy(text, done);
}
