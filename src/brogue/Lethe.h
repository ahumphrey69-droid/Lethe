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
} letheState;

void remember(short weight, const char *format, ...);
short letheChronicle(char lines[8][300], const char *how);  // the story of a run, told at its end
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

extern letheState lethe;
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
boolean letheMayTake(pos loc);                              // stepping onto something with a price
void lethePickedUp(pos loc, struct item *theItem);
void letheSearched(short strength);
boolean letheDescribe(char *buf, pos loc);                  // the full description of a place, if it has one

extern char uiChoices[3][40];
#ifdef BROGUE_WASM
void uiStory(const char *title, const char *text, pos where);
void uiStoryOf(const char *title, const char *text, const struct creature *who);
#else
#define uiStory(title, text, where) ((void) 0)
#define uiStoryOf(title, text, who) ((void) 0)
#endif

#endif
