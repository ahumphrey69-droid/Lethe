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
#define CHEST_PICK_TURNS 8

typedef struct letheLevel {
    short room;                         // one of letheRooms
    boolean met;                        // the story has been told
    short taken;                        // how much has been carried out of a vault
    boolean liar;                       // what is behind the voice
    pos chest;                          // 0,0 for none
    enum chestSecrets secret;
    boolean secretKnown;                // found by searching, and made safe
    short picked;                       // turns spent on the lock
    struct item *inside[CHEST_MAX_ITEMS];
    struct creature *owner;             // only ever compared, never followed, unless found among the living
    char ownerName[40];
} letheLevel;

typedef struct letheState {
    letheLevel levels[50];
} letheState;

extern letheState lethe;

void letheNewGame(void);
void letheAddRooms(void);                                   // while a level is dug
void letheStashChest(void);                                 // after its items are placed
void letheLevelReady(void);                                 // after its monsters are placed
void letheGone(const struct creature *monst);
void letheTurn(void);                                       // at the end of each turn
boolean letheBump(pos loc, boolean *acted);                 // walking into one of our things; true if that was the whole move
boolean letheCanBump(pos loc);
boolean letheMayTake(pos loc);                              // stepping onto something with a price
void lethePickedUp(pos loc, struct item *theItem);
void letheSearched(short strength);
boolean letheDescribe(char *buf, pos loc);                  // the full description of a place, if it has one

extern char uiChoices[3][40];
#ifdef BROGUE_WASM
void uiStory(const char *title, const char *text, pos where);
#else
#define uiStory(title, text, where) ((void) 0)
#endif

#endif
