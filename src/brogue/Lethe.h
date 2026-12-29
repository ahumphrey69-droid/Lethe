/*
 *  Lethe.h
 *  What this dungeon has that Brogue's does not. Everything here is ours; see Lethe.c.
 *  Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
 */
#ifndef LETHE_H
#define LETHE_H

enum letheRooms {
    LR_NONE = 0,
    LR_KEEPER, LR_SOLDIERS, LR_PAIR, LR_WORSHIPPER, LR_PRISONER, LR_SCRIBE, LR_COMPANION, LR_GARDENER,      // someone was here
    LR_VAULT, LR_SCALES, LR_PRICE, LR_CACHE,                                                               // something is here
    LR_VOICE,                                                                                              // behind a sealed door
    LR_COUNT,
    LR_STORIES = LR_GARDENER,
};

enum chestSecrets { CHEST_PLAIN, CHEST_NEEDLE, CHEST_GAS, CHEST_BELL, CHEST_MIMIC };

#define CHEST_MAX_ITEMS 4
#define CHEST_PICK_TURNS 4          // for each try
enum chestKinds { BOX_WOOD, BOX_IRON, BOX_FINE };
#define IS_CHEST(tile) ((tile) == CHEST_CLOSED || (tile) == WOODEN_BOX || (tile) == FINE_CHEST)

typedef struct letheLevel {
    short room;                         // one of letheRooms
    boolean met;                        // the story has been told
    short taken;                        // how much has been carried out of a vault
    boolean liar;                       // what is behind the voice
    pos chest;                          // 0,0 for none
    enum chestSecrets secret;
    boolean secretKnown;                // found by searching, and made safe
    short picked;                       // turns spent on the lock, in this try
    short tries;
    boolean jammed;
    short make;                         // one of chestKinds
    struct item *inside[CHEST_MAX_ITEMS];
    boolean sanctuary;                  // the glyphs of the scroll are here, and you are on them
    struct creature *owner;             // only ever compared, never followed, unless found among the living
    char ownerName[40];
} letheLevel;

enum letheTraits { TRAIT_NONE, TRAIT_COWARD, TRAIT_VENGEFUL, TRAIT_LOYAL, TRAIT_GLORY, TRAIT_QUIET, TRAIT_CURIOUS, TRAIT_COUNT };

typedef struct memory { short depth, weight; char text[130]; } memory;

typedef struct letheState {
    letheLevel levels[50];
    memory log[60];                     // what has happened, as clauses that could follow "You"
    short logged;
    struct creature *grudge;            // someone who got away, wherever it is now
    boolean grudgeAway;                 // it is between levels, and in no list
    boolean grudgeTold;
    short grudgeDepth, grudgeDue, grudges;
    char grudgeWhy[200];
    short lowest;                       // the least health you have had since you were last well
    char lowestTo[40];
    unsigned long killedKinds[4];       // kinds of monster killed so far
    long usedNames[2];
    unsigned long usedPasts;
    short regretOwed;                   // scrolls of regret already used, on levels that are not made yet
} letheState;

void remember(short weight, const char *format, ...);
short letheChronicle(char lines[8][300], const char *how, boolean ended);  // the story of a run, told at its end
void letheChristen(struct creature *monst);                 // a name, a past and a trait
boolean lethePerson(const struct creature *monst);
void letheRename(struct creature *monst);
void letheJoined(struct creature *monst);
void letheCaptiveLine(char *buf, const struct creature *monst);
void letheCreatureStory(char *buf, const struct creature *monst);
void letheItemStory(char *buf, const struct item *theItem);
void letheHurt(struct creature *attacker, struct creature *defender, short damage);
void letheDied(struct creature *decedent);
void letheKilled(struct creature *killer, struct creature *decedent);
void letheTurnedAside(struct creature *attacker);
void letheGot(struct item *theItem);
void letheLeaving(void);                                    // the level, before anyone follows you
void letheArrived(void);                                    // the level is new and its own creatures are in it
void letheRemembers(void);                                  // each turn
void letheTraitShown(struct creature *monst);
struct creature *letheAllyTarget(struct creature *ally, struct creature *closest, short *distance);
short letheAllyLeash(struct creature *ally, struct creature *closest, short leash);
short letheAllyFlees(struct creature *ally, struct creature *closest);     // 1 yes, 0 no, -1 as usual
void letheAllyLooks(struct creature *ally);

/* ---------- Ending.c ---------- */
enum moments { M_HIT, M_KILLED, M_LOST, M_DRANK, M_READ, M_BEGAN, M_OVER, M_ARRIVED, M_FELL, M_ATE_WEAPON, M_ATE_ARMOR, M_WASHED, M_STOLEN };
// What a run is counted by. The page knows them by these places in the list: see TALLY in web/sheet.js.
enum tallies { T_NEAR, T_FIRE, T_POISON, T_STILL, T_FELL, T_ROBBED, T_WASHED, T_CURSED, T_BADDRINK, T_BADREAD, T_KILLS, T_SNEAK, T_THROWN, T_DOORS, T_CHESTS, T_BLIND, T_SECRETS, T_BIGGEST, T_WORST, T_COUNT };
void letheCount(short what);
void letheMost(short what, short n);
short letheTally(short what);
void letheEndingBegins(void);
void letheUsing(const char *what);
void letheMoment(short what, const char *name, short n, const struct creature *who, boolean blind);
void letheEndingTurn(void);
boolean letheDeep(const creature *monst);
void letheEnding(char *buf, const char *how);               // buf holds 700
void letheThird(char *text);                                // "were robbed" -> "was robbed", "your" -> "his"; text has room for 400

/* ---------- Legends.c ---------- */
enum legendKinds {
    L_NONE = 0,
    L_COAT, L_SCALES, L_MAIL, L_HARNESS, L_BRIAR, L_TOMB,
    L_CHIRON, L_OATH, L_GRIEF, L_LEASH, L_VOW, L_PENDULUM, L_BELL, L_GRAVE, L_SERPENT, L_MEMORY, L_HARVEST, L_HEADSMAN,
    L_COUNT
};
typedef struct legendEntry { const char *name; boolean the; unsigned short category; short kind, rune; const char *told, *plain; } legendEntry;
extern const legendEntry legends[L_COUNT];

#define WEARS(which) (rogue.armor && rogue.armor->legend == (which))
#define HOLDS(which) (rogue.weapon && rogue.weapon->legend == (which))
#define MARK_WOUND 1                // poisoned by Chiron's Wound
#define MARK_SERVANT 2              // held by the Leash
#define DEBT_TURNS 20

typedef struct legendState {
    unsigned long found;            // in earlier runs, as the book had it when this one began
    boolean planned;
    short plan[50];                 // which one is on each level
    short due[DEBT_TURNS], now, debt;
    unsigned long ready[L_COUNT];   // the turn from which each can do its one great thing again
    unsigned long softened;         // the turn the Tomb last took a blow for you
    short reaped;                   // enemies the Harvest has fed on this turn
    struct creature *sworn;
    short steps;                    // of the Pendulum
    pos last;
    boolean struck;                 // you hit something this turn
    short unfed;                    // turns since the Headsman last killed
    short servants;
    boolean wounded;                // something Chiron's Wound has poisoned is still alive
    struct creature *serpent;       // out of its spear
    short serpentHP;
    unsigned long serpentSince;
    short kills[NUMBER_MONSTER_KINDS];
} legendState;
extern legendState lg;
extern unsigned long legendsFound;

struct item *legendItem(short which);
short legendRecharge(short which);                          // turns between two uses, or 0 if it is always there
short legendCharge(const struct item *theItem);             // out of 100
boolean legendReady(short which);
void legendSpent(short which);
void legendsArrive(void);
void legendsLeave(void);
boolean legendsTurn(void);                                  // true if it killed you
void legendName(char *root, const struct item *theItem, boolean details, boolean article);
void legendText(char *buf, const struct item *theItem);
void legendGot(struct item *theItem);
short legendStrike(struct creature *defender, short damage, boolean lunge);
void legendStruck(struct creature *defender, short damage, boolean unaware);
void legendKilled(const struct creature *decedent);
void legendDied(struct creature *decedent, boolean administrative);
short legendWound(struct creature *attacker, short damage, const color *flashColor, boolean unstoppable);
short legendRest(void);
short legendHealed(short amount);
boolean legendMayLetGo(const struct item *theItem);
boolean legendMayTakeUp(const struct item *theItem);

extern letheState lethe;

/* ---------- Recordings.c: the scroll of regret ---------- */
boolean regretRead(void);
void regretReplay(void);
void regretArrive(void);

/* ---------- Gear.c ---------- */
typedef struct gearState {
    boolean planned;
    short cloakAt[50], neckAt[50];              // what is on each level: the kind, and one more
    short life;                                 // health that an amulet is lending you, or keeping from you
    unsigned long savedOn;                      // the turn on which one of them broke for you
    short hunger;                               // hundredths of a turn
    short still;                                // turns you have not moved
    short pair;                                 // which two levels the cards below are for
    unsigned long cards;                        // what these two have had
    unsigned long dealt[2];                     // the kinds of weapon and armor dealt already
} gearState;
extern gearState gr;
extern const color runeColor, legendColor;
void gearNewGame(void);
short gearPlus(void);
short staffPlus(void);
short wandPlus(void);
void gearLook(struct item *it);
void gearRune(struct item *it);
void gearDeepen(struct item *it);
void minorName(char *buf, const struct item *it);
void minorText(char *buf, const struct item *it);
boolean minorOn(short which);
short gearExtras(unsigned short *categories, short *kinds);
void gearLies(const struct item *it);
boolean gearCard(unsigned short *category, short *kind);
boolean cardBad(const struct item *it);
void gearMade(struct item *it);
short neckSpeed(short speed);
void neckOn(struct item *it);
void neckOff(struct item *it);
boolean isEther(void);
boolean etherMay(pos to);
void etherEnds(void);
short secondChance(short damage);
boolean cloaked(short kind);
short cloakBad(short kind);
short cloakArmor(void);
short cloakCharge(const struct item *it);
boolean mantleTakes(struct bolt *theBolt, const struct creature *caster);
boolean shrouded(void);
void cloakText(char *buf, const struct item *it);
void gearTurn(void);
void gearStill(void);
void gearKnows(void);
short thriftRate(short plus);
short thriftBites(void);
boolean boltPetrify(struct creature *m);
void stoneWears(struct creature *m);
boolean boltFear(struct creature *m);
boolean fearHolds(struct creature *m);
boolean boltForce(struct creature *caster, struct creature *m, short magnitude, pos from);

/* ---------- Tricks.c ---------- */
boolean trickHurl(struct creature *m, short dx, short dy, short squares, short *left);
typedef struct trickState {
    boolean unseen;                     // the ring hides you this very turn
    boolean mine;                       // and the word "Invisible" comes from it
    short shown;                        // turns that a blow you struck still shows you
    short fingers;                      // cut off
    short decoys;                       // made so far
    short visitors;
    boolean thaw;                       // the stone is over when this turn is
    boolean rang;                       // somebody has struck the stone, and it has been told
} trickState;
extern trickState tr;
void trickNewGame(void);
void trickTurn(void);
#define IS_STONE (player.status[STATUS_STONE] > 0)
void trickStone(short turns);
void trickStoneTurn(void);
void trickFlesh(void);
void trickThaw(void);
void trickStoneStruck(struct creature *attacker);
void trickLethe(boolean drunk);
boolean trickBlind(const struct creature *m);
boolean trickSeesThrough(const struct creature *m);
void trickStruck(struct creature *defender);
short gygesRecharge(short enchant);
short gygesCharge(const struct item *r);
void gygesUpdate(void);
void gygesPutOn(struct item *r);
short trickRingSlots(void);
boolean trickCutAsks(void);
void trickCut(struct item *r);
struct creature *trickTarget(struct creature *m);
void trickBurst(struct creature *d);
void trickIllusion(void);
void trickDoubleTurn(struct creature *d);
boolean trickClear(pos a, pos b);
void trickFireball(const struct bolt *theBolt, struct creature *caster, pos from, pos middle, boolean reflected);
void trickChain(const struct bolt *theBolt, struct creature *caster, struct creature *first, boolean reflected);

/* ---------- Beyond.c ---------- */
#define RIVER 25
#define HOME 30
enum cerberusMoods { CERB_LETS_IN, CERB_EATS, CERB_FIGHTS };
typedef struct beyondState {
    pos up, down, in;                   // while a level is dug
    pos last, cameFrom, burst;
    short lastDepth, deepest;
    boolean paid, crossed, back, snapped, taken, giantDead, phobetor, erinyes, slid, horse, begun, passed, woke, sprang, apple, stepsSeen;
    short who;                          // 0 a child, 1 a wife
    short memory, stage, finds, noticed, homeTurns, song, home;
    unsigned long nextHint, nextHand, nextKeres, nextMadness, nextTouch;
    short thanatosIn, burstIn, fear, fearLeft;
    short cerb, stolen[8], eatAll, eatLeft;
    struct creature *loved, *thanatos, *cerberus, *giant;
    boolean saidDepth[50], climbed[50];
} beyondState;
extern beyondState by;
boolean beyondHere(void);
void beyondNewGame(void);
void beyondDig(void);
pos beyondStairsPlaced(void);
void beyondPopulate(void);
boolean beyondWander(void);
boolean beyondPeace(const struct creature *a, const struct creature *b);
boolean beyondTruth(pos loc);
void beyondGone(const struct creature *monst);
boolean beyondFreed(struct creature *monst);
boolean beyondStory(char *buf, const struct creature *monst);
void beyondForget(short amount);
boolean beyondMeets(struct creature *monst, boolean *acted);
void beyondHurt(struct creature *attacker, struct creature *defender, short damage);
void beyondDied(struct creature *monst);
boolean beyondMayGo(short direction);
boolean beyondOut(void);
void beyondLeaving(void);
boolean beyondFollows(const struct creature *monst, short from, short to);
void beyondArrived(short direction);
void beyondTurn(void);
boolean beyondBumps(pos loc);
void beyondBump(pos loc, boolean *acted);
boolean beyondSolid(void);
short beyondSong(void);
boolean beyondStroll(void);
boolean beyondNoHunger(void);
boolean beyondHungerWaits(void);
const short *beyondLight(void);
boolean beyondEnding(char *buf, const char *how);
extern boolean letheThrown;
extern const color tellingColor;

void letheNewGame(void);
void letheAddRooms(void);                                   // while a level is dug
void letheStashChest(void);                                 // after its items are placed
void letheLevelReady(void);                                 // after its monsters are placed
void letheGone(const struct creature *monst);
boolean letheCaged(const struct creature *monst);           // behind the bars of a cell
void letheUncage(short machineNumber);                      // the lever has been pulled
void letheSanctify(void);                                   // the scroll of sanctuary
void letheDesecrate(void);                                  // you struck from inside, or left
void letheTurn(void);                                       // at the end of each turn
boolean letheBump(pos loc, boolean *acted);                 // walking into one of our things; true if that was the whole move
boolean letheCanBump(pos loc);
boolean letheForceChest(pos loc);                           // magic takes the lock apart; true if there was a chest
void letheDoor(pos door, const struct creature *opener);    // it opens, and is heard
short letheDoorVoice(pos door);
short letheDoorHeard(pos door);                             // when you open it
boolean letheMayTake(pos loc);                              // stepping onto something with a price
void lethePickedUp(pos loc, struct item *theItem);
void letheSearched(short strength);
boolean letheDescribe(char *buf, pos loc);                  // the full description of a place, if it has one

extern char uiChoices[3][40];
#ifdef BROGUE_WASM
void uiStory(const char *title, const char *text, pos where);
void uiStoryOf(const char *title, const char *text, const struct creature *who);
void uiLegend(const char *title, const char *text, const struct item *theItem);
#else
#define uiStory(title, text, where) ((void) 0)
#define uiStoryOf(title, text, who) ((void) 0)
#define uiLegend(title, text, theItem) ((void) 0)
#endif

#endif
