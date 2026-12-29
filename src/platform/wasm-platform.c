/*
 *  wasm-platform.c
 *  Runs Brogue CE in a web page, compiled with Emscripten.
 *
 *  The game's own rules are untouched. This file only does what sdl2-platform.c does on the
 *  desktop: hands the screen contents to the page, waits for input, and keeps files safe.
 *  The JavaScript half is web/game.js (the global object `Host`).
 *
 *  Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
 */
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <emscripten.h>
#include "platform.h"
#include "Lethe.h"
#include "GlobalsBase.h"
#include "Globals.h"

#define PAUSE_BETWEEN_EVENT_POLLING 36
#define HEADER_LENGTH 36 // RECORDING_HEADER_LENGTH in Recordings.c

// One screen cell, laid out as two RGBA texels for the page's renderer.
typedef struct { uint8_t fr, fg, fb, glyphLow, br, bg, bb, glyphHigh; } Cell;

static Cell cells[ROWS][COLS];
static uint8_t layers[ROWS][COLS];   // which layer drew each cell
static boolean screenChanged = true;

// Everything the page needs to know beyond the picture. The order is mirrored in web/game.js.
enum { S_CONTEXT, S_IN_GAME, S_PLAYER_X, S_PLAYER_Y, S_CURSOR_X, S_CURSOR_Y, S_HP, S_MAX_HP,
       S_HOSTILES, S_SEEN, S_DEPTH, S_NUTRITION, S_NUTRITION_MAX, S_TURN, S_BLOCKED, S_WATER, S_FIRE, S_LAVA, S_CHASM, S_ASKING, S_SONG, S_COUNT };
static int state[S_COUNT];
static enum graphicsModes showGraphics = TEXT_GRAPHICS;

EM_JS(void, hostPresent, (const void *cellData, const void *layerData, const int *stateData), {
    Host.present(cellData, layerData, stateData);
});
EM_JS(int, hostPoll, (int *out), { return Host.poll(out); });
EM_JS(void, hostReport, (const char *json), { Host.report(UTF8ToString(json)); });
EM_JS(void, hostEvent, (const char *what, int x0, int y0, int x1, int y1, int amount, int glyph, int rgb), {
    Host.event(UTF8ToString(what), x0, y0, x1, y1, amount, glyph, rgb);
});
EM_JS(void, hostRunEnded, (const char *json), { Host.runEnded(JSON.parse(UTF8ToString(json))); });
EM_JS(int, hostHasInput, (int motionCounts), { return Host.hasInput(motionCounts); });
EM_JS(int, hostModifier, (int which), { return Host.modifier(which); });
EM_JS(void, hostSyncFiles, (void), { Host.syncFiles(); });
EM_JS(void, hostSaveRun, (const char *name, const void *data, int length), {
    Host.saveRun(UTF8ToString(name), data, length);
});
EM_ASYNC_JS(void, hostWait, (int ms, int wakeOnMotion), { await Host.wait(ms, wakeOnMotion); });

/*
Returns the index of the sprite representing the given glyph. Sprites <256 are
from the text font sheet, 256+ are from the tiles sheet.
*/
static int floorPicture(enum displayGlyph glyph, short x, short y);

static int fontIndex(enum displayGlyph glyph) {
    // These are the only non-ASCII glyphs which always come from the font sheet
    if (glyph == G_UP_ARROW) return 0x90;
    if (glyph == G_DOWN_ARROW) return 0x91;
    if (glyph == G_LEFT_TRIANGLE) return 0x8e;
    if (glyph == G_CHEST) return 0x9c;             // drawn by wasm-tiles.c
    if (glyph == G_CHEST_OPEN) return 0x9d;
    if (glyph == G_ROPE) return 0x9e;
    if (glyph == G_COUNTERWEIGHT) return 0x9f;
    if (glyph == G_CLOAK) return 0x9b;
    if (glyph >= G_FUNGUS && glyph <= G_JUNK) return floorPicture(glyph, 0, 0);
    if (glyph >= G_F_SHINGLE) return 384 + glyph - G_F_SHINGLE;

    if (glyph < 128) {
        // ASCII characters map directly
        return glyph;
    } else if (showGraphics == TILES_GRAPHICS || (showGraphics == HYBRID_GRAPHICS && isEnvironmentGlyph(glyph))) {
        // Tile glyphs have sprite indices starting at 256
        // -2 to disregard the up and down arrow glyphs
        return glyph + 128 - 2;
    } else {
        unsigned int code = glyphToUnicode(glyph);
        switch (code) {
            case U_MIDDLE_DOT: return 0x80;
            case U_FOUR_DOTS: return 0x81;
            case U_DIAMOND: return 0x82;
            case U_FLIPPED_V: return 0x83;
            case U_ARIES: return 0x84;
            case U_ESZETT: return 0xdf;
            case U_ANKH: return 0x85;
            case U_MUSIC_NOTE: return 0x86;
            case U_CIRCLE: return 0x87;
            case U_LIGHTNING_BOLT: return 0x99;
            case U_FILLED_CIRCLE: return 0x89;
            case U_NEUTER: return 0x8a;
            case U_U_ACUTE: return 0xda;
            case U_CURRENCY: return 0xa4;
            case U_UP_ARROW: return 0x90;
            case U_DOWN_ARROW: return 0x91;
            case U_LEFT_ARROW: return 0x92;
            case U_RIGHT_ARROW: return 0x93;
            case U_OMEGA: return 0x96;
            case U_CIRCLE_BARS: return 0x8c;
            case U_FILLED_CIRCLE_BARS: return 0x8d;
            case U_LEFT_TRIANGLE: return 0x8e;

            default:
                brogueAssert(code < 256);
                return code;
        }
    }
}


// The things on the floor that have pictures of their own (art/floor), most of them more than one, so that a patch
// does not look stamped. Which one a square gets depends only on where it is. They look the same in every graphics mode.
static int floorPicture(enum displayGlyph glyph, short x, short y) {
    static const uint8_t first[] = { 1, 6, 8, 4, 9, 11, 13, 15, 17, 19, 20, 21 }, count[] = { 3, 2, 1, 2, 2, 2, 2, 2, 2, 1, 1, 2 };
    unsigned int v = x * 374761393u + y * 668265263u;
    v = (v ^ (v >> 13)) * 1274126177u; v = (v ^ (v >> 16)) >> 3;
    return first[glyph - G_FUNGUS] + v % count[glyph - G_FUNGUS];
}

static uint8_t channel(short percent) {
    double v = round(2.55 * percent);
    return v < 0 ? 0 : v > 255 ? 255 : (uint8_t) v;
}

static void _plotChar(
    enum displayGlyph inputChar,
    short x, short y,
    short foreRed, short foreGreen, short foreBlue,
    short backRed, short backGreen, short backBlue
) {
    int glyph = inputChar >= G_FUNGUS && inputChar <= G_JUNK ? floorPicture(inputChar, x, y) : fontIndex(inputChar);
    if (inputChar == G_F_SHINGLE || inputChar == G_F_ASH || inputChar == G_F_GRASSY || inputChar == G_F_BANKWALL) {     // these have more than one picture
        unsigned int v = x * 374761393u + y * 668265263u; v = (v ^ (v >> 13)) * 1274126177u; v = (v ^ (v >> 16)) >> 3;
        const enum displayGlyph more = inputChar == G_F_SHINGLE ? G_F_SHINGLE2 : inputChar == G_F_ASH ? G_F_ASH2 : inputChar == G_F_GRASSY ? G_F_GRASSY2 : G_F_BANKWALL2;
        v %= inputChar == G_F_BANKWALL ? 2 : 3;
        if (v) glyph = fontIndex(more) + v - 1;
    }
    if (inputChar == G_WALL && glyph == 258) {                                              // four pictures of the same wall: art/walls
        unsigned int v = x * 374761393u + y * 668265263u; v = (v ^ (v >> 13)) * 1274126177u; v = (v ^ (v >> 16)) >> 3;
        if (v % 4) glyph = 460 + v % 4;
    } else if (glyph >= 256 && (inputChar == G_TORCH || inputChar == G_TURRET || inputChar == G_LEVER || inputChar == G_LEVER_PULLED)) {
        backRed = backRed * 2 / 5; backGreen = backGreen * 2 / 5; backBlue = backBlue * 2 / 5;      // set in a wall, and as dark as the wall is
    }
    cells[y][x] = (Cell) {
        channel(foreRed), channel(foreGreen), channel(foreBlue), glyph & 255,
        channel(backRed), channel(backGreen), channel(backBlue), glyph >> 8
    };
    screenChanged = true;
}

extern screenDisplayBuffer displayBuffer;

static int hostilesInView(boolean sleepersToo) {
    int count = 0;
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
        creature *monst = nextCreature(&it);
        if (canSeeMonster(monst)
            && monstersAreEnemies(&player, monst)
            && !(monst->bookkeepingFlags & MB_CAPTIVE)
            && (sleepersToo || monst->creatureState != MONSTER_SLEEPING)) {
            count++;
        }
    }
    return count;
}

// Which of the eight directions lead into something solid, so that a held arrow stops short of the wall.
static int blockedWays(void) {
    int mask = 0;
    for (int dir = 0; dir < 8; dir++) {
        const pos p = posNeighborInDirection(player.loc, dir);
        if (isEther() && etherMay(p)) continue;
        if (!isPosInMap(p) || ((pmapAt(p)->flags & (DISCOVERED | MAGIC_MAPPED)) && cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY))
            || diagonalBlocked(player.loc.x, player.loc.y, p.x, p.y, false)) mask |= 1 << dir;
    }
    return mask;
}

// How far off the nearest of each thing that makes a sound is, among what the player knows of. 99 if none is near.
static int nearest[4];
static void listenAround(void) {
    for (int i = 0; i < 4; i++) nearest[i] = 99;
    for (int x = max(0, player.loc.x - 16); x <= min(DCOLS - 1, player.loc.x + 16); x++) {
        for (int y = max(0, player.loc.y - 16); y <= min(DROWS - 1, player.loc.y + 16); y++) {
            if (!(pmap[x][y].flags & DISCOVERED)) continue;
            const int away = max(abs(x - player.loc.x), abs(y - player.loc.y));
            const pos p = { x, y };
            const enum tileType liquid = pmap[x][y].layers[LIQUID];
            if (liquid == DEEP_WATER || liquid == SHALLOW_WATER) nearest[0] = min(nearest[0], away);
            if (cellHasTerrainFlag(p, T_IS_FIRE)) nearest[1] = min(nearest[1], away);
            else if (pmap[x][y].layers[DUNGEON] == TORCH_WALL) nearest[1] = min(nearest[1], away + 5);
            if (cellHasTerrainFlag(p, T_LAVA_INSTA_DEATH)) nearest[2] = min(nearest[2], away);
            else if (cellHasTerrainFlag(p, T_AUTO_DESCENT)) nearest[3] = min(nearest[3], away);
        }
    }
}

static void updateState(enum uiContexts context) {
    const boolean inGame = rogue.gameInProgress && levels != NULL && !rogue.gameHasEnded;
    if (inGame && context == UI_PLAY) listenAround();
    const int now[S_COUNT] = {
        [S_CONTEXT] = context,
        [S_IN_GAME] = inGame,
        [S_PLAYER_X] = player.loc.x,
        [S_PLAYER_Y] = player.loc.y,
        [S_CURSOR_X] = isPosInMap(rogue.cursorLoc) ? rogue.cursorLoc.x : -1,
        [S_CURSOR_Y] = isPosInMap(rogue.cursorLoc) ? rogue.cursorLoc.y : -1,
        [S_HP] = player.currentHP,
        [S_MAX_HP] = player.info.maxHP,
        [S_HOSTILES] = (inGame && context == UI_PLAY) ? hostilesInView(false) : state[S_HOSTILES],
        [S_SEEN] = (inGame && context == UI_PLAY) ? hostilesInView(true) : state[S_SEEN],
        [S_DEPTH] = rogue.depthLevel,
        [S_NUTRITION] = player.status[STATUS_NUTRITION],
        [S_NUTRITION_MAX] = STOMACH_SIZE,
        [S_TURN] = rogue.playerTurnNumber,
        [S_BLOCKED] = (inGame && context == UI_PLAY) ? blockedWays() : state[S_BLOCKED],
        [S_WATER] = nearest[0], [S_FIRE] = nearest[1], [S_LAVA] = nearest[2], [S_CHASM] = nearest[3],
        [S_ASKING] = uiAskText[0] || uiAskItems[0],
        [S_SONG] = inGame ? beyondSong() : 0
    };
    if (memcmp(now, state, sizeof(now))) {
        memcpy(state, now, sizeof(now));
        screenChanged = true;
    }
}

void uiEvent(const char *what, pos from, pos to, int amount, const item *theItem) {
    if (rogue.playbackMode || rogue.playbackFastForward || rogue.gameHasEnded) return;
    const color *c = theItem && theItem->foreColor ? theItem->foreColor : &itemColor;
    hostEvent(what, from.x, from.y, to.x, to.y, amount, theItem ? fontIndex(theItem->displayChar) : 0,
              channel(c->red) << 16 | channel(c->green) << 8 | channel(c->blue));
}

// Whoever is on your side carries a small heart, for as long as that is true: 128 for a friend, 64 for something conjured.
static void markFriends(void) {
    static unsigned char marked[ROWS][COLS];
    unsigned char now[ROWS][COLS];
    memset(now, 0, sizeof(now));
    if (rogue.gameInProgress || rogue.playbackMode) {
        for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) {
            creature *monst = nextCreature(&it);
            const enum tileType floorHere = pmapAt(monst->loc)->layers[DUNGEON];       // somebody behind bars: 32
            if ((floorHere == CELL_CLOSED || floorHere == MONSTER_CAGE_CLOSED) && canSeeMonster(monst)) { now[mapToWindowY(monst->loc.y)][mapToWindowX(monst->loc.x)] = 32; continue; }
            if (monst->creatureState != MONSTER_ALLY || (monst->bookkeepingFlags & (MB_CAPTIVE | MB_IS_DYING | MB_SUBMERGED)) || monstersAreEnemies(&player, monst) || !canSeeMonster(monst)) continue;
            now[mapToWindowY(monst->loc.y)][mapToWindowX(monst->loc.x)] = (monst->info.flags & MONST_NOT_LISTED_IN_SIDEBAR) || monst->status[STATUS_LIFESPAN_REMAINING] ? 64 : 128;
        }
    }
    for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) {
        const unsigned char high = (cells[y][x].glyphHigh & 31) | now[y][x];
        if (cells[y][x].glyphHigh != high) { cells[y][x].glyphHigh = high; screenChanged = true; }
    }
}

static void updateScreen(enum uiContexts context) {
    markFriends();
    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLS; x++) {
            if (layers[y][x] != displayBuffer.cells[x][y].layer) {
                layers[y][x] = displayBuffer.cells[x][y].layer;
                screenChanged = true;
            }
        }
    }
    updateState(context);
    if (screenChanged) {
        hostPresent(cells, layers, state);
        screenChanged = false;
    }
}

/*
The report: what the sidebar shows, as JSON. Built whenever the game starts waiting for the player and sent only
if it has changed. It reads the game and changes nothing; whatever randomness it touches is the cosmetic kind.
*/
static char json[60000], lastJson[60000];
static size_t jsonLength;

static void put(const char *format, ...) {
    va_list args;
    va_start(args, format);
    jsonLength += vsnprintf(json + jsonLength, sizeof(json) - jsonLength, format, args);
    va_end(args);
    if (jsonLength >= sizeof(json)) jsonLength = sizeof(json) - 1;
}

// Text may hold Brogue's color codes, which are control characters; the page decodes them.
static void putText(const char *text) {
    put("\"");
    for (; *text; text++) {
        const unsigned char c = *text;
        if (c < 32 || c == '"' || c == '\\' || c > 126) put("\\u%04x", c); else put("%c", c);
    }
    put("\"");
}

static void putSprite(enum displayGlyph glyph, const color *c) {
    put("\"glyph\":%i,\"color\":[%i,%i,%i]", fontIndex(glyph), channel(c->red), channel(c->green), channel(c->blue));
}

static void putStatuses(const creature *monst) {
    char buf[COLS * 2];
    int count = 0;
    put("\"states\":[");
    if (monst == &player && rogue.hidden) put("%s", "{\"name\":\"Hidden\",\"kind\":\"good\",\"left\":1,\"of\":1}"), count++;
    for (int i = 0; i < NUMBER_OF_STATUS_EFFECTS; i++) {
        if (i == STATUS_PARALYZED && monst->status[STATUS_STONE] > 0) continue;
        if (monst->status[i] <= 0 || i == STATUS_NUTRITION || (!statusEffectCatalog[i].name[0] && i != STATUS_LEVITATING && i != STATUS_POISONED)) continue;
        const boolean good = (i == STATUS_TELEPATHIC || i == STATUS_LEVITATING || i == STATUS_HASTED || i == STATUS_IMMUNE_TO_FIRE
                              || i == STATUS_EXPLOSION_IMMUNITY || i == STATUS_SHIELDED || i == STATUS_INVISIBLE || i == STATUS_STONE);
        const boolean neutral = (i == STATUS_SEARCHING || i == STATUS_DONNING || i == STATUS_LIFESPAN_REMAINING);
        if (i == STATUS_WEAKENED) {
            sprintf(buf, "Weakened %i", monst->weaknessAmount);
        } else if (i == STATUS_LEVITATING) {
            strcpy(buf, monst == &player ? "Levitating" : "Flying");
        } else if (i == STATUS_POISONED) {
            sprintf(buf, "%s", monst->status[i] * monst->poisonAmount >= monst->currentHP ? "Fatal poison" : "Poisoned");
            if (monst->poisonAmount > 1) sprintf(buf + strlen(buf), " x%i", monst->poisonAmount);
        } else {
            strcpy(buf, statusEffectCatalog[i].name);
        }
        put("%s{\"name\":", count++ ? "," : "");
        putText(buf);
        put(",\"kind\":\"%s\",\"left\":%i,\"of\":%i}", neutral ? "plain" : good ? "good" : "bad", monst->status[i], monst->maxStatus[i]);
    }
    put("]");
}

static const char *mood(const creature *monst) {
    if (letheCaged(monst)) return "caged";
    if (monst->fooledBy) return "fooled";
    if (monst->bookkeepingFlags & MB_CAPTIVE) return "captive";
    if (monst->info.flags & MONST_INANIMATE) return "";
    if ((monst->info.flags & MONST_RESTRICTED_TO_LIQUID) && !cellHasTMFlag(monst->loc, TM_ALLOWS_SUBMERGING)) return "helpless";
    switch (monst->creatureState) {
        case MONSTER_SLEEPING: return "asleep";
        case MONSTER_ALLY: return "ally";
        case MONSTER_FLEEING: return "fleeing";
        case MONSTER_WANDERING:
            if ((monst->bookkeepingFlags & MB_FOLLOWER) && monst->leader) {
                if (monst->leader->info.flags & MONST_IMMOBILE) return "worshiping";
                if (monst->leader->bookkeepingFlags & MB_CAPTIVE) return "guarding";
            }
            return "wandering";
        default:
            return monst->ticksUntilTurn > max(0, player.ticksUntilTurn) + player.movementSpeed ? "off balance" : "hunting";
    }
}

static void putCreatures(void) {
    char buf[COLS * 2];
    int count = 0;
    const boolean fooled = player.status[STATUS_HALLUCINATING] && !player.status[STATUS_TELEPATHIC];
    put("\"creatures\":[");
    for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it) && count < 40;) {
        creature *monst = nextCreature(&it);
        if (!canSeeMonster(monst)) continue;
        const boolean minor = (monst->info.flags & MONST_NOT_LISTED_IN_SIDEBAR) != 0;   // conjured blades and the like: the page gives them one row together
        enum displayGlyph glyph;
        color fore, back;
        getCellAppearance(monst->loc, &glyph, &fore, &back);
        if (minor) strcpy(buf, monst->info.monsterName); else monsterName(buf, monst, false);
        upperCase(buf);
        put("%s{\"name\":", count++ ? "," : "");
        putText(buf);
        put(",\"x\":%i,\"y\":%i,", monst->loc.x, monst->loc.y);
        putSprite(glyph, &fore);
        if (!monstersAreEnemies(&player, monst) && beyondPeace(&player, monst) && monst != by.loved) put(",\"stranger\":true");
        put(",\"hp\":%i,\"maxHp\":%i,\"mood\":\"%s\",\"enemy\":%s,", monst->currentHP,
            (monst->info.flags & MONST_INVULNERABLE) ? 0 : monst->info.maxHP, fooled ? "dancing" : mood(monst),
            letheCaged(monst) || (monstersAreEnemies(&player, monst) && !(monst->bookkeepingFlags & MB_CAPTIVE)) ? "true" : "false");
        if (minor) put("\"minor\":true,");
        if (monst->mutationIndex >= 0 && !fooled) {
            put("\"mutation\":");
            putText(mutationCatalog[monst->mutationIndex].title);
            put(",");
        }
        if (monst->traitSeen && !fooled) {
            static const char *const traits[TRAIT_COUNT] = { "", "coward", "vengeful", "loyal", "hungry for glory", "quiet", "curious" };
            put("\"trait\":\"%s\",", traits[monst->trait]);
        }
        if (monst == lethe.grudge && !fooled) put("\"grudge\":true,");
        if (fooled) put("\"states\":[]"); else putStatuses(monst);
        put("}");
    }
    put("]");
}

static void putThing(int *count, const char *name, const char *kind, pos loc) {
    put("%s{\"name\":", (*count)++ ? "," : "");
    putText(name);
    put(",\"kind\":\"%s\",\"x\":%i,\"y\":%i}", kind, loc.x, loc.y);
}

static void putThings(void) {
    char buf[COLS * 3];
    int count = 0;
    put("\"things\":[");
    for (item *theItem = floorItems->nextItem; theItem != NULL && count < 30; theItem = theItem->nextItem) {
        if (playerCanSeeOrSense(theItem->loc.x, theItem->loc.y)) {
            describedItemName(theItem, buf, sizeof(buf));
            putThing(&count, buf, "item", theItem->loc);
        }
    }
    for (short x = 0; x < DCOLS; x++) {
        for (short y = 0; y < DROWS && count < 45; y++) {
            if (cellHasTMFlag((pos){ x, y }, TM_LIST_IN_SIDEBAR) && playerCanSeeOrSense(x, y)) {
                putThing(&count, tileCatalog[pmap[x][y].layers[layerWithTMFlag(x, y, TM_LIST_IN_SIDEBAR)]].description, "place", (pos){ x, y });
            }
        }
    }
    put("]");
}

static void putGear(void) {
    char buf[COLS * 3];
    item *const worn[] = { rogue.weapon, rogue.armor, rogue.cloak, rogue.neck, rogue.rings[0], rogue.rings[1], rogue.rings[2], rogue.rings[3] };
    const char *const slots[] = { "weapon", "armor", "cloak", "neck", "ring", "ring", "ring", "ring" };
    int count = 0;
    put("\"gear\":[");
    for (int i = 0; i < 4 + FINGERS; i++) {
        item *theItem = worn[i];
        if (!theItem) continue;
        itemName(theItem, buf, true, false, NULL);
        put("%s{\"slot\":\"%s\",\"name\":", count++ ? "," : "", slots[i]);
        putText(buf);
        const boolean known = (theItem->flags & ITEM_IDENTIFIED) != 0;
        put(",\"letter\":%i", theItem->inventoryLetter);
        put(",\"marks\":%i", theItem->timesEnchanted);
        put(",\"charge\":%i", legendCharge(theItem));
        put(",\"legend\":%i,\"kind\":%i,\"known\":%s,\"plus\":%i,\"runic\":%i,\"cursed\":%s}", theItem->legend, theItem->kind, known ? "true" : "false", known ? theItem->enchant1 : 0,
            (theItem->flags & ITEM_RUNIC) && (theItem->flags & ITEM_RUNIC_IDENTIFIED) ? theItem->enchant2 : -1,
            (known && theItem->enchant1 < 0) || ((theItem->flags & ITEM_MAGIC_DETECTED) && itemMagicPolarity(theItem) == -1) ? "true" : "false");
    }
    put("]");
}

static const char *kindName(const item *theItem) {
    static char name[COLS * 3];
    item one = *theItem;
    one.quantity = 1;
    itemName(&one, name, false, false, NULL);
    return name;
}

// What could be thrown or zapped at an enemy from here, best first left to the page.
static void putShots(void) {
    int count = 0;
    put("\"shots\":[");
    for (item *theItem = packItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {
        const itemTable *table = tableForItemCategory(theItem->category);
        const boolean known = table && table[theItem->kind].identified;
        const char *way = NULL;
        if (theItem->category & WEAPON) {
            if (theItem->kind == DART || theItem->kind == JAVELIN || theItem->kind == INCENDIARY_DART) way = "throw";
        } else if (theItem->category & STAFF) {
            if (!known || !(boltCatalog[table[theItem->kind].power].flags & BF_TARGET_ALLIES)) way = "zap";
        } else if (theItem->category & WAND) {
            if (!known || !(boltCatalog[table[theItem->kind].power].flags & BF_TARGET_ALLIES)) way = "zap";
        } else if ((theItem->category & POTION) && known
                   && (theItem->kind == POTION_POISON || theItem->kind == POTION_CONFUSION || theItem->kind == POTION_PARALYSIS
                       || theItem->kind == POTION_INCINERATION || theItem->kind == POTION_DARKNESS || theItem->kind == POTION_LICHEN
                       || theItem->kind == POTION_DESCENT)) {
            way = "throw";
        }
        if (!way) continue;
        put("%s{\"letter\":%i,\"way\":\"%s\",\"weapon\":%s,\"count\":%i,\"charges\":%i,", count++ ? "," : "", theItem->inventoryLetter, way,
            theItem->category & WEAPON ? "true" : "false", theItem->quantity,
            (theItem->category & (STAFF | WAND)) && (theItem->flags & (ITEM_IDENTIFIED | ITEM_MAX_CHARGES_KNOWN)) && (theItem->flags & ITEM_IDENTIFIED) ? theItem->charges : -1);
        putSprite(theItem->displayChar, theItem->foreColor ? theItem->foreColor : &itemColor);
        put(",\"name\":");
        putText(kindName(theItem));
        put("}");
    }
    put("]");
}

// Whether something thrown from here would reach that square.
static const char *shotAt(pos target) {
    pos path[DCOLS * 2];
    const int reach = 12 + 2 * max(YOUR_STRENGTH - 12, 2);
    const int length = getLineCoordinates(path, player.loc, target, &boltCatalog[BOLT_NONE]);
    for (int i = 0; i < length; i++) {
        if (i >= reach) return "far";
        if (posEq(path[i], target)) return "clear";
        if (cellHasTerrainFlag(path[i], T_OBSTRUCTS_PASSABILITY | T_OBSTRUCTS_VISION)) return "blocked";
        const creature *inWay = monsterAtLoc(path[i]);
        if (inWay && inWay != &player && canSeeMonster(inWay)) return "blocked";
    }
    return "blocked";
}

static void putPack(void) {
    char buf[COLS * 3];
    int count = 0;
    put("\"pack\":[");
    for (item *theItem = packItems->nextItem; theItem != NULL; theItem = theItem->nextItem) {
        const itemTable *table = tableForItemCategory(theItem->category);
        const boolean kindKnown = !table || table[theItem->kind].identified;
        const char *group = theItem->category & WEAPON ? "Weapons" : theItem->category & ARMOR ? "Armor" : theItem->category & FOOD ? "Food"
            : theItem->category & POTION ? "Potions" : theItem->category & SCROLL ? "Scrolls" : theItem->category & (STAFF | WAND) ? "Staffs and wands"
            : theItem->category & RING ? "Rings" : theItem->category & NECK ? "Amulets" : theItem->category & CLOAK ? "Cloaks" : theItem->category & CHARM ? "Charms" : "Treasures";
        itemName(theItem, buf, true, true, NULL);
        put("%s{\"letter\":%i,\"group\":\"%s\",\"worn\":%s,\"use\":\"%s\",\"call\":%s,\"magic\":%i,", count++ ? "," : "", theItem->inventoryLetter, group,
            theItem->flags & ITEM_EQUIPPED ? "true" : "false",
            theItem->category & (WEAPON | ARMOR | RING | NECK | CLOAK) ? "equip" : theItem->category & FOOD ? "eat" : theItem->category & POTION ? "drink" : theItem->category & SCROLL ? "read"
                : theItem->category & (STAFF | WAND) ? "zap" : theItem->category & CHARM ? "use" : "",
            !kindKnown && !(theItem->category & (WEAPON | ARMOR | NECK | CLOAK)) ? "true" : "false",
            theItem->flags & (ITEM_MAGIC_DETECTED | ITEM_IDENTIFIED) || (table && table[theItem->kind].identified && !(theItem->category & (WEAPON | ARMOR | RING | NECK | CLOAK))) ? itemMagicPolarity(theItem) : 0);
        putSprite(theItem->displayChar, theItem->foreColor ? theItem->foreColor : &itemColor);
        put(",\"slot\":\"%s\",\"kind\":%i,\"plus\":%i,\"runic\":%i,\"cursed\":%s", theItem->category & WEAPON ? "weapon" : theItem->category & ARMOR ? "armor" : theItem->category & NECK ? "neck" : theItem->category & CLOAK ? "cloak" : "", (theItem->category & CLOAK) && !(theItem->flags & ITEM_IDENTIFIED) ? -1 : theItem->kind,
            theItem->flags & ITEM_IDENTIFIED ? theItem->enchant1 : 0, (theItem->flags & ITEM_RUNIC) && (theItem->flags & ITEM_RUNIC_IDENTIFIED) ? theItem->enchant2 : -1,
            ((theItem->flags & ITEM_IDENTIFIED) && theItem->enchant1 < 0) || ((theItem->flags & ITEM_MAGIC_DETECTED) && itemMagicPolarity(theItem) == -1) ? "true" : "false");
        put(",\"legend\":%i,\"marks\":%i,\"name\":", theItem->legend, theItem->timesEnchanted);
        putText(buf);
        put("}");
    }
    put("],\"room\":%i", MAX_PACK_ITEMS - numberOfItemsInPack());
}

// The full description of something in the pack, asked for by the page when the player taps it.
EMSCRIPTEN_KEEPALIVE const char *wasmItemDetails(int letter) {
    static char text[COLS * 100];
    item *theItem = rogue.gameInProgress ? itemOfPackLetter(letter) : NULL;
    text[0] = '\0';
    if (theItem) {
        const short oldRNG = rogue.RNG;
        rogue.RNG = RNG_COSMETIC;
        itemDetails(text, theItem);
        rogue.RNG = oldRNG;
    }
    return text;
}

static const color *placeColor(pos loc) {
    const color *c = tileCatalog[pmapAt(loc)->layers[highestPriorityLayer(loc.x, loc.y, true)]].foreColor;
    return c && c->red + c->green + c->blue > 60 ? c : &itemColor;
}

EM_JS(void, hostStory, (const char *json), { Host.story(JSON.parse(UTF8ToString(json))); });

// Something worth reading, shown at once. It is only shown: the game does not wait for it.
void uiStory(const char *title, const char *text, pos where) {
    if (rogue.playbackMode || rogue.playbackFastForward || rogue.gameHasEnded) return;
    jsonLength = 0;
    lastJson[0] = '\0';
    put("{\"name\":");
    putText(title);
    put(",");
    putSprite(tileCatalog[pmapAt(where)->layers[highestPriorityLayer(where.x, where.y, true)]].displayChar, placeColor(where));
    put(",\"text\":");
    putText(text);
    put("}");
    hostStory(json);
}

void uiStoryOf(const char *title, const char *text, const creature *who) {
    if (rogue.playbackMode || rogue.playbackFastForward || rogue.gameHasEnded) return;
    jsonLength = 0;
    lastJson[0] = '\0';
    put("{\"name\":");
    putText(title);
    put(",");
    putSprite(who->info.displayChar, who->info.foreColor ? who->info.foreColor : &white);
    put(",\"text\":");
    putText(text);
    put("}");
    hostStory(json);
}

// One of the eighteen has been found. The page knows who had it last.
void uiLegend(const char *title, const char *text, const item *theItem) {
    if (rogue.playbackMode || rogue.playbackFastForward || rogue.gameHasEnded) return;
    jsonLength = 0;
    lastJson[0] = '\0';
    put("{\"name\":");
    putText(title);
    put(",");
    putSprite(theItem->displayChar, &orange);
    put(",\"legend\":%i,\"slot\":\"%s\",\"kind\":%i,\"plus\":%i,\"runic\":%i,\"text\":", theItem->legend, theItem->category & WEAPON ? "weapon" : "armor", theItem->kind, theItem->enchant1, theItem->flags & ITEM_RUNIC ? theItem->enchant2 : -1);
    putText(text);
    put("}");
    hostStory(json);
}

// For the book: what there is to know about each, whether or not a run is going on.
EMSCRIPTEN_KEEPALIVE const char *wasmLegend(int which) {
    static char out[COLS * 20];
    if (which < 1 || which >= L_COUNT) return "";
    const legendEntry *it = &legends[which];
    snprintf(out, sizeof(out), "%s%s\n%s\n%i\n%i\n%s\n%s\n%s", it->the ? "The " : "", it->name, it->category & WEAPON ? "weapon" : "armor", it->kind, it->rune,
        it->category & WEAPON ? weaponTable[it->kind].name : armorTable[it->kind].name, it->told, it->plain);
    return out;
}
EMSCRIPTEN_KEEPALIVE void wasmLegendsFound(int found) { legendsFound = found; }

static void report(void) {
    if (!rogue.gameInProgress || levels == NULL || rogue.gameHasEnded || uiContext == UI_ACKNOWLEDGE || uiContext == UI_TEXT) return;

    const short oldRNG = rogue.RNG;
    rogue.RNG = RNG_COSMETIC;

    jsonLength = 0;
    enum displayGlyph glyph;
    color fore, back;
    getCellAppearance(player.loc, &glyph, &fore, &back);
    put("{\"you\":{");
    putSprite(G_PLAYER, &fore);
    const boolean armorKnown = !rogue.armor || (rogue.armor->flags & ITEM_IDENTIFIED);
    put(",\"arms\":%i,\"hide\":%s", fontIndex(G_WEAPON), !rogue.hidden && !reasonNotToHide() ? "true" : "false");
    put(",\"debt\":%i", lg.debt);
    put(",\"strength\":%i,\"weak\":%s,\"armor\":%i,\"armorKnown\":%s,\"stealth\":%i,\"gold\":%li,\"hunger\":\"%s\",",
        YOUR_STRENGTH, player.weaknessAmount ? "true" : "false",
        armorKnown ? (int) displayedArmorValue() : (int) estimatedArmorValue(), armorKnown ? "true" : "false",
        rogue.stealthRange, rogue.gold,
        player.status[STATUS_NUTRITION] > HUNGER_THRESHOLD ? "" : player.status[STATUS_NUTRITION] > WEAK_THRESHOLD ? "Hungry"
            : player.status[STATUS_NUTRITION] > FAINT_THRESHOLD ? "Weak with hunger" : player.status[STATUS_NUTRITION] > 0 ? "Fainting" : "Starving");
    putStatuses(&player);
    put("},");
    putGear();
    put(",");
    putCreatures();
    put(",");
    putThings();
    put(",");
    putShots();
    put(",");
    putPack();
    if (uiContext == UI_DIALOG && (uiAskItems[0] || uiAskText[0])) {
        put(",\"ask\":{\"items\":\"%s\",\"text\":", uiAskItems);
        putText(uiAskText);
        if (uiChoices[2][0]) {
            put(",\"choices\":[");
            for (int i = 0, n = 0; i < 3; i++) {
                if (!uiChoices[i][0]) continue;
                if (n++) put(",");
                putText(uiChoices[i]);
            }
            put("]");
        }
        put("}");
    }
    if (uiLookText[0] && uiContext == UI_PLAY) {
        char name[COLS * 3];
        creature *monst = monsterAtLoc(uiLookLoc);
        item *theItem = itemAtLoc(uiLookLoc);
        put(",\"look\":{\"x\":%i,\"y\":%i,", uiLookLoc.x, uiLookLoc.y);
        getCellAppearance(uiLookLoc, &glyph, &fore, &back);
        // The square is lit up as the cursor, so take the thing's own color where it has one.
        if (monst && canSeeMonster(monst)) {
            monsterName(name, monst, false);
            put("\"kind\":\"creature\",\"shot\":\"%s\",", shotAt(uiLookLoc));
            if (monstersAreEnemies(&player, monst) && !(monst->info.flags & (MONST_INANIMATE | MONST_INVULNERABLE | MONST_IMMUNE_TO_WEAPONS))
                && !(monst->bookkeepingFlags & MB_CAPTIVE) && !player.status[STATUS_HALLUCINATING]
                && (monst->creatureState == MONSTER_SLEEPING || monst->creatureState == MONSTER_WANDERING || monst->status[STATUS_PARALYZED])) {
                const int times = rogue.weapon && (rogue.weapon->flags & ITEM_SNEAK_ATTACK_BONUS) ? 5 : 3;
                put("\"sneak\":%i,\"fatal\":%s,", times, player.info.damage.upperBound * times >= monst->currentHP ? "true" : "false");
            }
            putSprite(glyph, monst->info.foreColor ? monst->info.foreColor : &white);
        } else {
            if (theItem) describedItemName(theItem, name, sizeof(name)); else strcpy(name, tileText(uiLookLoc.x, uiLookLoc.y));
            put("\"kind\":\"%s\",", theItem ? "item" : "place");
            putSprite(theItem ? theItem->displayChar : glyph, theItem && theItem->foreColor ? theItem->foreColor : theItem ? &itemColor : placeColor(uiLookLoc));
        }
        upperCase(name);
        put(",\"name\":");
        putText(name);
        put(",\"text\":");
        putText(uiLookText);
        put("}");
    }
    put("}");

    rogue.RNG = oldRNG;
    if (strcmp(json, lastJson)) {
        strcpy(lastJson, json);
        hostReport(json);
    }
}

void uiRunEnded(const char *how, int won) {
    char buf[COLS * 3];
    jsonLength = 0;
    lastJson[0] = '\0';
    put("{\"how\":");
    putText(how);
    put(",\"won\":%i,\"quit\":%s,\"depth\":%i,\"deepest\":%i,\"turns\":%lu,\"gold\":%li,\"seed\":\"%llu\",\"gear\":[", won, rogue.quit ? "true" : "false",
        won ? rogue.deepestLevel : rogue.depthLevel, rogue.deepestLevel, rogue.absoluteTurnNumber, rogue.gold, (unsigned long long) rogue.seed);
    item *const worn[] = { rogue.weapon, rogue.armor, rogue.cloak, rogue.neck, rogue.rings[0], rogue.rings[1], rogue.rings[2], rogue.rings[3] };
    int count = 0;
    for (int i = 0; i < 4 + FINGERS; i++) {
        if (!worn[i]) continue;
        itemName(worn[i], buf, true, true, NULL);
        if (count++) put(",");
        putText(buf);
    }
    put("],\"legends\":[");
    count = 0;
    for (const item *theItem = packItems->nextItem; theItem; theItem = theItem->nextItem) if (theItem->legend) put("%s%i", count++ ? "," : "", theItem->legend);
    put("],\"story\":[");
    char lines[8][300], end[700];
    letheEnding(end, how);
    count = letheChronicle(lines, how, end[0] != '\0');
    for (int i = 0; i < count; i++) {
        if (i) put(",");
        putText(lines[i]);
    }
    put("],\"end\":");
    putText(end);
    put(",\"tally\":[");
    for (int i = 0; i < T_COUNT; i++) put("%s%i", i ? "," : "", letheTally(i));
    put("]");
    put("}");
    hostRunEnded(json);
}

static void bigEndian(unsigned char *to, unsigned long n) {
    for (int i = 3; i >= 0; i--, n >>= 8) to[i] = n & 255;
}

/*
Keeps the run in progress safe against a closed tab. Brogue saves a game as the list of the
player's inputs, part of it in a file and the newest part in memory. Once per turn this hands
the page a complete copy (file + memory, with an up-to-date header), without disturbing the
game's own buffer. The result is an ordinary save file.
*/
static void autosave(void) {
    extern unsigned long letheSafeLocation, letheSafeTurn;      // where the last whole command ends; see Recordings.c
    static unsigned long savedAt = ULONG_MAX;
    static char savedPath[BROGUE_FILENAME_MAX] = "";

    if (rogue.playbackMode || rogue.gameHasEnded || !rogue.recording || !currentFilePath[0]) {
        savedAt = ULONG_MAX;
        return;
    }
    if (letheSafeLocation == savedAt && !strcmp(savedPath, currentFilePath)) return;

    FILE *f = fopen(currentFilePath, "rb");
    if (!f) return;
    unsigned char *data = malloc(saveFileLength + recordingBufferIdx + HEADER_LENGTH);
    size_t length = fread(data, 1, saveFileLength, f);
    fclose(f);
    if (length >= HEADER_LENGTH) {
        memcpy(data + length, recordingBuffer, recordingBufferIdx);
        length += recordingBufferIdx;
        const unsigned long loose = recordingLocation - letheSafeLocation;
        if (loose <= length - HEADER_LENGTH) length -= loose;
        bigEndian(data + 24, letheSafeTurn);
        bigEndian(data + 28, rogue.deepestLevel);
        bigEndian(data + 32, length);
        hostSaveRun(currentFilePath, data, length);
        savedAt = letheSafeLocation;
        strcpy(savedPath, currentFilePath);
    }
    free(data);
}

static boolean pollBrogueEvent(rogueEvent *returnEvent) {
    int e[5];
    returnEvent->eventType = EVENT_ERROR;
    if (!hostPoll(e)) return false;
    returnEvent->eventType = e[0];
    returnEvent->param1 = e[1];
    returnEvent->param2 = e[2];
    returnEvent->controlKey = e[3];
    returnEvent->shiftKey = e[4];
    return true;
}

static double lastDelayTime = 0, lastYieldTime = 0;

// Like the desktop version: waits less if time has already passed since the last wait.
// It must give the browser a turn now and then even when there is no time left to wait.
static void delayUpTo(int ms, boolean wakeOnMotion) {
    double now = emscripten_get_now();
    int remaining = (int) (ms - (now - lastDelayTime));
    if (remaining > 0 || now - lastYieldTime > 12) {
        hostWait(remaining > 0 ? remaining : 0, wakeOnMotion);
        lastYieldTime = emscripten_get_now();
    }
    lastDelayTime = emscripten_get_now();
}

static boolean _pauseForMilliseconds(short ms, PauseBehavior behavior) {
    updateScreen(UI_BUSY);
    if (rogue.gameInProgress) autosave();         // also while walking: closing the game mid-stride loses nothing
    if (!rogue.gameInProgress) hostSyncFiles(); // the title screen only ever pauses, so record a finished run here
    if (hostHasInput(behavior.interuptForMouseMove)) return true;
    delayUpTo(ms, behavior.interuptForMouseMove);
    return hostHasInput(behavior.interuptForMouseMove);
}

static void _nextKeyOrMouseEvent(rogueEvent *returnEvent, boolean textInput, boolean colorsDance) {
    extern void letheMarkSafe(void);
    if (uiContext == UI_PLAY && rogue.recording && !rogue.playbackMode) letheMarkSafe();   // nothing is half done here
    report();
    updateScreen(uiContext);
    autosave();
    hostSyncFiles();

    while (true) {
        if (pollBrogueEvent(returnEvent)) break;
        delayUpTo(PAUSE_BETWEEN_EVENT_POLLING, true);
        if (colorsDance) {
            shuffleTerrainColors(3, true);
            commitDraws();
        }
        updateScreen(uiContext);
    }
}

static boolean _modifierHeld(int modifier) {
    return hostModifier(modifier);
}

static enum graphicsModes _setGraphicsMode(enum graphicsModes mode) {
    showGraphics = mode;
    graphicsMode = mode;
    writeSettingsToConfig(); // the desktop game does this on exit, which a web page never reaches
    refreshScreen();
    updateScreen(uiContext);
    return mode;
}

// "Quit" on the title screen has nowhere to go in a web page, so it returns to the title.
static void _gameLoop(void) {
    while (true) {
        rogueMain();
        rogue.nextGame = NG_NOTHING;
    }
}

struct brogueConsole wasmConsole = {
    _gameLoop,
    _pauseForMilliseconds,
    _nextKeyOrMouseEvent,
    _plotChar,
    NULL,
    _modifierHeld,
    NULL,
    NULL,
    _setGraphicsMode
};

// Ubuntu's clang renames main(argc, argv) in a way its Emscripten does not recognise, so the
// build compiles main.c as brogueMain and this exports it under the expected name.
int brogueMain(int argc, char *argv[]);
int wasmMain(int argc, char *argv[]) __asm__("main");
int wasmMain(int argc, char *argv[]) {
    return brogueMain(argc, argv);
}

#ifdef LETHE_TEST
// Only in the test build: sets up situations that would take hours of play to meet.
int letheTune[4];
EMSCRIPTEN_KEEPALIVE int wasmTest(int what, int a, int b) {
    const pos east = { player.loc.x + a, player.loc.y + b };
    switch (what) {
        case 30: { item *it = legendItem(a); if (b == 7) { pos p; getQualifyingLocNear(&p, player.loc, true, 0, T_PATHING_BLOCKER, HAS_ITEM | HAS_PLAYER | HAS_STAIRS, false, false); placeItemAt(it, p); return p.x * 100 + p.y; } if (b) it->enchant1 = b; it = addItemToPack(it); return it->inventoryLetter; }
        case 31: return a == 0 ? lg.debt : a == 1 ? lg.steps : a == 2 ? lg.servants : a == 3 ? (lg.serpent ? lg.serpent->loc.x * 100 + lg.serpent->loc.y : -1) : a == 4 ? lg.unfed : a == 5 ? lg.wounded : a == 6 ? lg.sworn != NULL : a == 7 ? lg.plan[b] : a == 8 ? (int) lg.found : 0;
        case 32: { creature *m = monsterAtLoc(east); return m ? m->currentHP * 100 + m->creatureState * 10 + (m->status[STATUS_POISONED] > 0) : -1; }
        case 35: { const pos p = { player.loc.x + b, player.loc.y }; creature *old = monsterAtLoc(p); if (old && old != &player) killCreature(old, true); creature *m = generateMonster(a / 100, false, false); if (m->carriedItem) { deleteItem(m->carriedItem); m->carriedItem = NULL; } m->loc = p; pmapAt(p)->flags |= HAS_MONSTER; m->creatureState = a % 100; m->info.defense = 0; m->info.accuracy = 0; return m->currentHP; }
        case 36: { const pos p = { player.loc.x + a, player.loc.y }; pmapAt(p)->layers[b] = b == LIQUID ? DEEP_WATER : NOTHING; return 1; }
        case 37: { creature *m = monsterAtLoc((pos){ player.loc.x + b, player.loc.y }); const short was = player.currentHP; inflictDamage(m == &player ? NULL : m, &player, a, &red, false); return was - player.currentHP; }
        case 38: { int n = 0; for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) { creature *m = nextCreature(&it); if (m->creatureState == a) n++; } return n; }
        case 39: rogue.absoluteTurnNumber += a; return 1;
        case 40: if (lg.serpent) { inflictLethalDamage(NULL, lg.serpent); killCreature(lg.serpent, false); } return 1;
        case 41: { int n[3] = {0}; for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) if (pmap[x][y].layers[DUNGEON] == DOOR) { const short v = letheDoorVoice((pos){ x, y }); n[v == 0 ? 0 : v == 2 ? 1 : 2]++; } return n[0] * 10000 + n[1] * 100 + n[2]; }
        case 42: return letheDoorVoice((pos){ player.loc.x + a, player.loc.y });
        case 43: { extern short lethe_voice; lethe_voice = a % 10; int woke = 0, came = 0; for (int i = 0; i < 300; i++) { const pos p = { player.loc.x + b, player.loc.y }; creature *m = generateMonster(23, false, false); m->loc = p; pmapAt(p)->flags |= HAS_MONSTER; m->creatureState = a >= 10 ? MONSTER_WANDERING : MONSTER_SLEEPING; m->curious = 0; letheDoor(player.loc, &player); woke += m->creatureState != MONSTER_SLEEPING; came += m->curious > 0; killCreature(m, true); removeDeadMonsters(); } lethe_voice = -1; return woke * 1000 + came; }
        case 44: { extern short lethe_voice; lethe_voice = a; return 1; }
        case 45: { const pos p = { player.loc.x + a, player.loc.y }; pmapAt(p)->layers[LIQUID] = b == 50 ? NOTHING : b; pmapAt(p)->layers[SURFACE] = NOTHING; return 1; }
        case 46: { creature *m = monsterAtLoc((pos){ player.loc.x + a, player.loc.y }); int n = 0; if (!m) return -1; m->info.accuracy = monsterCatalog[m->info.monsterID].accuracy; m->info.defense = monsterCatalog[m->info.monsterID].defense; m->creatureState = MONSTER_TRACKING_SCENT; for (int i = 0; i < 4000; i++) n += b ? attackHit(&player, m) : attackHit(m, &player); return (b ? hitProbability(&player, m) : hitProbability(m, &player)) * 10000 + n; }
        case 49: {
            static const char *map[9] = { "fff....gg....ll.", "ff.t..ggg...lll.", "..tt.......l....", "................", "bB...hhh..j...GG", "bbB...hh.j...G..", "bB...........w..", "b...dd...,,....e", "...ddd..,,,..uee" };
            const int x0 = 30, y0 = 10;
            for (int y = -1; y <= 9; y++) for (int x = -1; x <= 16; x++) {
                const pos p = { x0 + x, y0 + y }; const boolean wall = y < 0 || y > 8 || x < 0 || x > 15; const char c = wall ? 0 : map[y][x];
                for (int l = 0; l < NUMBER_TERRAIN_LAYERS; l++) pmapAt(p)->layers[l] = NOTHING; pmapAt(p)->layers[DUNGEON] = wall ? WALL : FLOOR;
                static const char *key = "l,ftgdbBeEhjGwuF"; static const int what[] = { LUMINESCENT_FUNGUS, GRASS, FUNGUS_FOREST, TRAMPLED_FUNGUS_FOREST, GRAY_FUNGUS, DEAD_GRASS, FOLIAGE, TRAMPLED_FOLIAGE, DEAD_FOLIAGE, DEAD_GRASS, HAY, JUNK, BROKEN_GLASS, WORM_BLOOD, UNICORN_POOP, FUNGUS_FOREST }; pmapAt(p)->layers[SURFACE] = c && strchr(key, c) ? what[strchr(key, c) - key] : NOTHING;
                pmapAt(p)->flags = DISCOVERED | IN_FIELD_OF_VIEW | VISIBLE;
            }
            pmapAt(player.loc)->flags &= ~HAS_PLAYER; player.loc = (pos){ x0 + 7, y0 + 3 }; pmapAt(player.loc)->flags |= HAS_PLAYER; updateVision(true); displayLevel(); return 1; }
        case 51: player.status[STATUS_PARALYZED] = player.maxStatus[STATUS_PARALYZED] = b; player.info.maxHP = max(a, player.info.maxHP); player.currentHP = a; return 1;
        case 52: { for (short x = -2; x < 3; x++) for (short y = -2; y < 3; y++) { const pos p = { player.loc.x + x, player.loc.y + y }; if (isPosInMap(p) && !cellHasTerrainFlag(p, T_OBSTRUCTS_GAS)) { pmapAt(p)->layers[GAS] = PARALYSIS_GAS; pmapAt(p)->volume = 1000; } } for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) nextCreature(&it)->info.flags |= MONST_INANIMATE; return 1; }
        case 48: { printf("up %i,%i down %i,%i me %i,%i\n", rogue.upLoc.x, rogue.upLoc.y, rogue.downLoc.x, rogue.downLoc.y, player.loc.x, player.loc.y); return 1; }
        case 50: { static char t[COLS * 100]; const pos p = lethe.levels[rogue.depthLevel].chest; if (!p.x) return 0; memset(t, 0x7e, 900); letheDescribe(t, p); return (int) t; }
        case 47: { creature *m = monsterAtLoc((pos){ player.loc.x + a, player.loc.y }); if (!m) return -1; m->info.defense = monsterCatalog[m->info.monsterID].defense; m->creatureState = MONSTER_TRACKING_SCENT; letheThrown = b; const int r = hitProbability(&player, m); letheThrown = false; return r; }
        case 33: { rogue.strength = a; return 0; }
        case 34: { int n = 0; for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) { creature *m = nextCreature(&it); if (m->carriedItem && m->carriedItem->legend) n = m->carriedItem->legend * 1000 + m->info.monsterID; } for (item *i = floorItems->nextItem; i; i = i->nextItem) if (i->legend) n = -i->legend; return n; }
        case 16: { extern boolean lethe_trace; lethe_trace = a; return a; }
        case 10: { extern short lethe_force; lethe_force = a; return a; }
        case 11: { for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) if (pmap[x][y].layers[DUNGEON] == a || pmap[x][y].layers[SURFACE] == a) return x * 100 + y; return -1; }
        case 12: return lethe.levels[rogue.depthLevel].room * 100 + (lethe.levels[rogue.depthLevel].chest.x ? 10 + lethe.levels[rogue.depthLevel].secret : 0);
        case 13: { pmapAt(player.loc)->flags &= ~HAS_PLAYER; player.loc = (pos){ a, b }; pmapAt(player.loc)->flags |= HAS_PLAYER; updateVision(true); return 1; }
        case 14: return player.loc.x * 100 + player.loc.y;
        case 15: lethe.levels[rogue.depthLevel].secret = a; return a;
        case 60: { extern short lethe_begin; lethe_begin = a; return a; }
        case 61: return a == 0 ? by.memory : a == 1 ? by.homeTurns : a == 2 ? by.taken * 100 + by.snapped * 10 + by.giantDead : a == 3 ? (by.loved ? by.loved->loc.x * 100 + by.loved->loc.y : -1) : a == 4 ? (by.thanatos ? by.thanatos->loc.x * 100 + by.thanatos->loc.y : -1) : a == 5 ? by.cerb : a == 6 ? (by.giant ? by.giant->currentHP : -1) : a == 7 ? (by.cerberus ? by.cerberus->loc.x * 100 + by.cerberus->loc.y : -1) : a == 8 ? by.noticed : a == 9 ? by.who : a == 10 ? by.eatLeft : a == 11 ? by.song : a == 12 ? (by.back * 10 + by.crossed) : by.stage;
        case 66: { char b[COLS * 3] = "nothing"; item *it = itemAtLoc(player.loc); if (it) itemName(it, b, true, true, NULL); { short **g = allocGrid(); getExploreMap(g, false); for (short y = 0; y < DROWS; y++) { for (short x = 0; x < DCOLS; x++) { const pos p = { x, y }; const boolean d = pmapAt(p)->flags & DISCOVERED; printf("%c", posEq(p, player.loc) ? '@' : !d ? '?' : cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY) ? '#' : pmapAt(p)->layers[SURFACE] == B_COLDFIRE ? 'f' : (pmapAt(p)->flags & HAS_MONSTER) ? 'M' : monsterAvoids(&player, p) ? 'a' : g[x][y] >= 30000 ? '.' : 'o'); } printf("\n"); } freeGrid(g); }
 printf("under you: %s flags %lx, pack %i\n", b, it ? it->flags : 0, numberOfItemsInPack()); return 1; }
        case 67: { short **c = allocGrid(), **g = allocGrid(); populateCreatureCostMap(c, &player); fillGrid(g, 30000); g[player.loc.x][player.loc.y] = 0; dijkstraScan(g, c, true);
            for (short y = 0; y < DROWS; y++) { for (short x = 0; x < DCOLS; x++) { const pos p = { x, y }; const boolean d = (pmapAt(p)->flags & (DISCOVERED | MAGIC_MAPPED)) != 0; printf("%c", posEq(p, player.loc) ? '@' : !d ? ' ' : g[x][y] < 30000 && c[x][y] > 0 ? 'o' : c[x][y] < 0 ? (cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY) ? '#' : monsterAvoids(&player, p) ? 'a' : 'x') : '.'); } printf("\n"); } freeGrid(c); freeGrid(g); return 1; }
        case 68: { for (short x = a; x < a + 9; x++) { const pos p = { x, b }; printf("%i:%i/%i/%i/%i v%i %s%s ", x, pmapAt(p)->layers[0], pmapAt(p)->layers[1], pmapAt(p)->layers[2], pmapAt(p)->layers[3], pmapAt(p)->volume, monsterAvoids(&player, p) ? "avoid " : "", tileCatalog[pmapAt(p)->layers[highestPriorityLayer(x, b, false)]].description); } printf("\n"); return 1; }
        case 69: { item *it = generateItem(RING, RING_LIGHT); it->enchant1 = -3; it->flags |= ITEM_CURSED | ITEM_IDENTIFIED; addItemToPack(it); equipItem(it, true, NULL); return 1; }
        case 70: for (item *it = packItems->nextItem; it; it = it->nextItem) if (it->category == RING && it->kind == RING_LIGHT) return it->enchant1 * 10 + ((it->flags & ITEM_CURSED) ? -1 : 0); return 99;
        case 71: { int d = 0, f = 0; for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) { creature *m = nextCreature(&it); if (m->decoy) d++; if (m->fooledBy) f++; }
            const item *r = NULL; int rings = 0; for (int k = 0; k < FINGERS; k++) if (rogue.rings[k]) { rings++; if (!r) r = rogue.rings[k]; }
            return a == 0 ? tr.unseen : a == 1 ? tr.visitors : a == 2 ? tr.fingers : a == 3 ? player.status[STATUS_BLEEDING] : a == 4 ? d : a == 5 ? f : a == 6 ? (r ? r->turnsLeft : -1) : a == 7 ? (r ? gygesCharge(r) : -1) : a == 8 ? player.currentHP : a == 9 ? rings : tr.shown; }
        case 72: { item *it = generateItem(RING, a); it->enchant1 = b; it->flags &= ~ITEM_CURSED; if (b < 0) it->flags |= ITEM_CURSED; it->flags |= ITEM_IDENTIFIED; addItemToPack(it); return it->inventoryLetter; }
        case 73: { creature *m = generateMonster(a, false, false); m->loc = (pos){ player.loc.x + b % 100 - 50, player.loc.y + b / 100 - 50 }; if (pmapAt(m->loc)->flags & (HAS_MONSTER | HAS_PLAYER)) return 0; m->creatureState = MONSTER_TRACKING_SCENT; m->ticksUntilTurn = 100; pmapAt(m->loc)->flags |= HAS_MONSTER; return 1; }
        case 74: for (item *it = packItems->nextItem; it; it = it->nextItem) if (it->inventoryLetter == a) { it->enchant1 = b; it->charges = b; it->flags |= ITEM_IDENTIFIED; tableForItemCategory(it->category)[it->kind].identified = true; } return 1;
        case 76: { int n = 0; for (item *it = floorItems->nextItem; it; it = it->nextItem) if (it->category == POTION && it->kind == POTION_HEALING) n += it->quantity; return n; }
        case 81: { int n = 0; for (item *it = floorItems->nextItem; it; it = it->nextItem) if (it->category == a && it->kind == b) n += it->quantity; return n; }
        case 82: { item *it = generateItem(Fl(a / 100), a % 100); it->flags &= ~(ITEM_CURSED | ITEM_RUNIC | ITEM_RUNIC_HINTED); it->minor = 0; it->enchant2 = 0; it->enchant1 = b; if (b < 0) it->flags |= ITEM_CURSED; if (it->category & (STAFF | WAND)) it->charges = b; if (it->category & STAFF) it->enchant2 = 500 / max(1, b); gearLook(it); it = addItemToPack(it); return it->inventoryLetter; }
        case 83: for (item *it = packItems->nextItem; it; it = it->nextItem) if (it->inventoryLetter == a) { it->minor = b % 100; it->vorpalEnemy = b / 100; gearLook(it); } return 1;
        case 84: return a == 0 ? player.info.defense : a == 1 ? YOUR_STRENGTH : a == 2 ? player.movementSpeed : a == 3 ? player.info.maxHP : a == 4 ? currentStealthRange() : a == 5 ? isEther() : a == 6 ? player.attackSpeed : a == 7 ? thriftRate(rogue.thrift) : a == 8 ? player.status[STATUS_HASTED] : a == 9 ? (int) rogue.absoluteTurnNumber : a == 10 ? (rogue.neck ? rogue.neck->kind : -1) : a == 11 ? (rogue.cloak ? rogue.cloak->kind : -1) : a == 12 ? player.currentHP : a == 13 ? player.status[STATUS_BURNING] : a == 14 ? player.status[STATUS_POISONED] : a == 15 ? (player.bookkeepingFlags & MB_SEIZED) != 0 : a == 16 ? player.status[STATUS_STUCK] : a == 17 ? numberOfItemsInPack() : 0;
        case 85: { creature *m = monsterAtLoc((pos){ player.loc.x + a % 100 - 50, player.loc.y + a / 100 - 50 }); if (!m || m == &player) return -1; return b == 0 ? m->currentHP : b == 1 ? m->status[STATUS_STONE] : b == 2 ? m->scared : b == 3 ? m->creatureState : b == 4 ? (m->info.flags & MONST_INVULNERABLE) != 0 : m->status[STATUS_STUCK]; }
        case 91: {   // what a player can see of the ground, for a test player
            static unsigned char g[DCOLS * DROWS];
            for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) {
                const pos p = { x, y }; unsigned char v = 0;
                if (pmap[x][y].flags & (DISCOVERED | MAGIC_MAPPED)) {
                    v = 1;
                    const boolean secret = cellHasTMFlag(p, TM_IS_SECRET);
                    if (!secret && cellHasTerrainFlag(p, T_AUTO_DESCENT)) v |= 64;
                    if (!cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY)) v |= 2;
                    if (!secret && cellHasTerrainFlag(p, (T_PATHING_BLOCKER & ~(T_OBSTRUCTS_PASSABILITY | T_IS_DEEP_WATER)))) v |= 4;
                    if (cellHasTerrainFlag(p, T_IS_DEEP_WATER)) v |= 8;
                    if (!secret && (cellHasTerrainFlag(p, T_IS_FIRE | T_CAUSES_DAMAGE | T_CAUSES_PARALYSIS | T_CAUSES_CONFUSION | T_CAUSES_NAUSEA | T_CAUSES_EXPLOSIVE_DAMAGE))) v |= 16;
                    if (cellHasTerrainFlag(p, T_OBSTRUCTS_DIAGONAL_MOVEMENT)) v |= 32;
                    if (cellHasTMFlag(p, TM_ALLOWS_SUBMERGING)) v |= 128;
                }
                g[y * DCOLS + x] = v;
            }
            return (int) g; }
        case 92: {   // and of the creatures: only those in sight, and only what the description tells
            static int r[1 + 60 * 16]; int n = 0;
            for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it) && n < 60;) { creature *m = nextCreature(&it);
                if (!canSeeMonster(m) || (m->bookkeepingFlags & MB_IS_DYING)) continue;
                int *q = r + 1 + 16 * n++; const long mine = player.info.damage.lowerBound + player.info.damage.upperBound;
                int f = 0; for (int i = 0; m->info.bolts[i]; i++) if (boltCatalog[m->info.bolts[i]].flags & BF_TARGET_ENEMIES) f |= 4;
                if (m->bookkeepingFlags & MB_CAPTIVE) f |= 1; if (m->creatureState == MONSTER_ALLY) f |= 2; if (m->info.flags & MONST_IMMOBILE) f |= 8; if (m->info.flags & MONST_RESTRICTED_TO_LIQUID) f |= 16;
                if (m->info.flags & MONST_INANIMATE) f |= 64; if (m->info.flags & MONST_INVULNERABLE) f |= 128; if (letheCaged(m)) f |= 256; if (m->info.flags & MONST_MAINTAINS_DISTANCE) f |= 512; if (m->info.abilityFlags & MA_CAST_SUMMON) f |= 1024; if (m->bookkeepingFlags & MB_SUBMERGED) f |= 2048;
                q[0] = m->loc.x; q[1] = m->loc.y; q[2] = m->info.monsterID; q[3] = m->currentHP; q[4] = m->info.maxHP; q[5] = hitProbability(m, &player); q[6] = 5 * (m->info.damage.lowerBound + m->info.damage.upperBound); q[7] = m->info.damage.upperBound; q[8] = hitProbability(&player, m); q[9] = 5 * mine; q[10] = m->movementSpeed; q[11] = m->attackSpeed; q[12] = m->creatureState; q[13] = f; q[14] = m->status[STATUS_PARALYZED] || m->status[STATUS_STUCK] || m->status[STATUS_ENTRANCED] || m->status[STATUS_CONFUSED]; q[15] = monstersAreEnemies(m, &player); }
            r[0] = n; return (int) r; }
        case 95: {   // the things on the floor a player knows about, and where the keys in the pack belong
            static char o[9000]; int n = sprintf(o, "{\"f\":["), c = 0; char nm[COLS * 3];
            for (item *it = floorItems->nextItem; it && n < 8000; it = it->nextItem) {
                if (!(pmapAt(it->loc)->flags & (DISCOVERED | ITEM_DETECTED))) continue;
                itemName(it, nm, true, true, NULL); char *w = nm; for (char *r = nm; *r; r++) if (*r == COLOR_ESCAPE) r += 3; else if (*r != '"' && *r != '\\') *w++ = *r; *w = 0;
                n += sprintf(o + n, "%s{\"x\":%i,\"y\":%i,\"n\":\"%s\",\"key\":%i,\"vault\":%i,\"m\":%i}", c++ ? "," : "", it->loc.x, it->loc.y, nm, !!(it->category & KEY), cellHasTMFlag(it->loc, TM_PROMOTES_ON_ITEM_PICKUP | TM_PROMOTES_WITHOUT_KEY) && !(it->category & KEY), pmapAt(it->loc)->machineNumber);
            }
            n += sprintf(o + n, "],\"k\":["); c = 0;
            for (item *it = packItems->nextItem; it; it = it->nextItem) if (it->category & KEY && it->originDepth == rogue.depthLevel) {
                pos to = it->keyLoc[0].loc;
                if (!to.x) for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) if (pmap[x][y].machineNumber == it->keyLoc[0].machine && cellHasTMFlag((pos){ x, y }, TM_PROMOTES_WITH_KEY)) to = (pos){ x, y };
                n += sprintf(o + n, "%s{\"x\":%i,\"y\":%i,\"kind\":%i}", c++ ? "," : "", to.x, to.y, it->kind);
            }
            sprintf(o + n, "]}"); return (int) o; }
        case 96: {   // a lake to the east of you, you in the shallows a squares from the deep, an eel in it
            const pos me = player.loc; creature *m = NULL;
            for (short x = me.x - 3; x <= me.x + 9; x++) for (short y = me.y - 2; y <= me.y + 2; y++) if (isPosInMap((pos){ x, y })) { for (short l = 0; l < NUMBER_TERRAIN_LAYERS; l++) pmap[x][y].layers[l] = l == DUNGEON ? FLOOR : NOTHING; pmap[x][y].flags &= ~(IS_IN_MACHINE); pmap[x][y].layers[LIQUID] = x >= me.x + a ? DEEP_WATER : SHALLOW_WATER; }
            m = generateMonster(MK_EEL, false, false); m->loc = (pos){ me.x + a + 2, me.y }; pmapAt(m->loc)->flags |= HAS_MONSTER; m->creatureState = MONSTER_TRACKING_SCENT; updateVision(true); return 1; }
        case 97: { for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) { creature *m = nextCreature(&it); if (m->info.monsterID == MK_EEL) return (m->loc.x - player.loc.x) * 1000 + (cellHasTerrainFlag(m->loc, T_IS_DEEP_WATER) ? 1 : 0) * 100 + m->currentHP; } return -1; }
        case 94: letheTune[a & 3] = b; return 0;
        case 93: { const pos p = a ? rogue.downLoc : rogue.upLoc; return isPosInMap(p) && (pmapAt(p)->flags & (DISCOVERED | MAGIC_MAPPED)) ? p.x * 100 + p.y : -1; }
        case 90: { item *it = b == 3 ? legendItem(a) : generateItem(Fl(a / 100), a % 100); if (b != 3) { it->flags &= ~(ITEM_CURSED | ITEM_RUNIC); it->minor = b == 2 ? MINOR_FOOTING : 0; gearLook(it); } pos p; getQualifyingLocNear(&p, player.loc, true, 0, T_PATHING_BLOCKER, HAS_PLAYER | HAS_MONSTER | HAS_ITEM | HAS_STAIRS, false, false); placeItemAt(it, p); return 1; }
        case 88: pmap[a][b].layers[DUNGEON] = WALL; pmap[a][b].flags = (pmap[a][b].flags | DISCOVERED) & ~IMPREGNABLE; updateVision(true); return 1;
        case 89: pmap[a / 100][a % 100].layers[LIQUID] = b < 1000 ? b : NOTHING; if (b >= 1000) pmap[a / 100][a % 100].layers[SURFACE] = b - 1000; return 1;
        case 87: { for (int d = 0; d < 26; d++) printf("%i/%i ", gr.cloakAt[d], gr.neckAt[d]); printf("P\n"); return gr.planned; }
        case 86: { int n = 0; for (item *it = floorItems->nextItem; it; it = it->nextItem) { if (it->flags & ITEM_KIND_AUTO_ID) continue; char s[COLS * 3]; short k = it->flags; it->flags |= ITEM_IDENTIFIED; itemName(it, s, true, true, NULL); it->flags = k; printf("I %i %i %i %i %i %i %s\n", rogue.depthLevel, it->category, it->kind, it->enchant1, it->minor, (it->flags & ITEM_RUNIC) ? it->enchant2 : -1, s); n++; }
            for (creatureIterator ci = iterateCreatures(monsters); hasNextCreature(ci);) { creature *m = nextCreature(&ci); item *it = m->carriedItem; if (!it) continue; char s[COLS * 3]; itemName(it, s, true, true, NULL); printf("C %i %i %i %i %i %i %s\n", rogue.depthLevel, it->category, it->kind, it->enchant1, it->minor, (it->flags & ITEM_RUNIC) ? it->enchant2 : -1, s); } return n; }
        case 80: { extern short lethe_breakRegret; lethe_breakRegret = a; return a; }
        case 77: if (b >= 0) { player.status[a] = player.maxStatus[a] = b; if (a == STATUS_POISONED) player.poisonAmount = 1; } return player.status[a];
        case 78: { creature *m = NULL; short n = 0; for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) { creature *c = nextCreature(&it); if (n++ == a) m = c; } return !m ? -1 : b == 0 ? m->creatureState : b == 1 ? m->currentHP : b == 2 ? m->status[STATUS_CONFUSED] : b == 3 ? distanceBetween(m->loc, player.loc) : b == 4 ? (m->carriedItem != NULL) : b == 5 ? m->info.monsterID : (int) (m->status[STATUS_POISONED]); }
        case 79: { int n = 0; if (a == 0) for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) n += (pmap[x][y].flags & (DISCOVERED | MAGIC_MAPPED)) != 0; if (a == 1) n = rogue.armor ? rogue.armor->enchant1 : -99; if (a == 2) n = player.info.flags & MONST_INVULNERABLE ? 1 : 0; if (a == 3) n = numberOfItemsInPack(); if (a == 4) n = rogue.absoluteTurnNumber; if (a == 5) for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) pmap[x][y].flags |= DISCOVERED; if (a == 6) n = (int) player.status[STATUS_NUTRITION]; return n; }
        case 75: { for (short x = a - 7; x <= a + 7; x++) for (short y = b - 5; y <= b + 5; y++) { for (short l = 0; l < NUMBER_TERRAIN_LAYERS; l++) pmap[x][y].layers[l] = l == DUNGEON ? FLOOR : NOTHING; pmap[x][y].flags &= ~(IS_IN_MACHINE | HAS_STAIRS); } updateVision(true); return 1; }
        case 62: by.memory = a; return a;
        case 64: { static char row[DCOLS + 1]; for (short y = 0; y < DROWS; y++) { for (short x = 0; x < DCOLS; x++) { const pos p = { x, y }; const creature *m = monsterAtLoc(p); row[x] = posEq(p, player.loc) ? '@' : m ? 'A' + (m->info.monsterID % 26) : (pmap[x][y].flags & HAS_STAIRS) ? '>' : itemAtLoc(p) ? '!' : cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY) ? '#' : cellHasTerrainFlag(p, T_PATHING_BLOCKER) ? '~' : pmap[x][y].layers[SURFACE] ? '"' : pmap[x][y].layers[LIQUID] ? '-' : '.'; } printf("%s\n", row); } return 1; }
        case 65: { static char row[DCOLS + 1]; for (short y = 0; y < DROWS; y++) { for (short x = 0; x < DCOLS; x++) { const pos p = { x, y }; const creature *m = monsterAtLoc(p); row[x] = posEq(p, player.loc) ? '@' : !(pmap[x][y].flags & (DISCOVERED | MAGIC_MAPPED)) ? '?' : m ? 'A' + (m->info.monsterID % 26) : (pmap[x][y].flags & HAS_STAIRS) ? '>' : itemAtLoc(p) ? '!' : cellHasTerrainFlag(p, T_OBSTRUCTS_PASSABILITY) ? '#' : cellHasTerrainFlag(p, T_PATHING_BLOCKER) ? '~' : pmap[x][y].layers[SURFACE] ? '"' : pmap[x][y].layers[LIQUID] ? '-' : '.'; } printf("%s\n", row); } return 1; }
        case 63: { int n = 0; for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) { creature *m = nextCreature(&it); if (a < 0) { printf("  %s hp %i at %i,%i state %i\n", m->info.monsterName, m->currentHP, m->loc.x, m->loc.y, m->creatureState); n++; } else if (m->info.monsterID == a) n++; } return n; }
        case 1: pmapAt(east)->layers[DUNGEON] = SECRET_DOOR; pmapAt(east)->flags |= DISCOVERED; return 1;
        case 2: { creature *m = generateMonster(a, false, false); pos p; getQualifyingLocNear(&p, player.loc, true, 0, T_PATHING_BLOCKER, HAS_PLAYER | HAS_MONSTER, false, false); m->loc = p; pmapAt(p)->flags |= HAS_MONSTER; m->creatureState = b == 9 ? MONSTER_WANDERING : b; if (b == 9) { m->bookkeepingFlags |= MB_CAPTIVE; letheChristen(m); } return p.x * 100 + p.y; }
        case 3: return pmapAt(east)->layers[DUNGEON];
        case 4: { int n = 0; for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) { creature *m = nextCreature(&it); if (m->creatureState == MONSTER_TRACKING_SCENT) n++; } return n; }
        case 5: rogue.depthLevel = a; return a;
        case 6: { item *it = generateItem(a, b); if (a != POTION && a != SCROLL) identify(it); addItemToPack(it); return it->inventoryLetter; }
        case 7: player.currentHP = a; return a;
        case 17: { pos p = { player.loc.x + a, player.loc.y }; pmapAt(p)->layers[DUNGEON] = b; pmapAt(p)->flags |= DISCOVERED; if (b == CHEST_CLOSED) { lethe.levels[rogue.depthLevel].chest = p; for (int i = 0; i < 2; i++) if (!lethe.levels[rogue.depthLevel].inside[i]) lethe.levels[rogue.depthLevel].inside[i] = generateItem(POTION, i); } return 1; }
        case 24: { lethe.levels[rogue.depthLevel].make = a; lethe.levels[rogue.depthLevel].jammed = false; lethe.levels[rogue.depthLevel].picked = lethe.levels[rogue.depthLevel].tries = 0; pmapAt(lethe.levels[rogue.depthLevel].chest)->layers[DUNGEON] = a == BOX_WOOD ? WOODEN_BOX : a == BOX_FINE ? FINE_CHEST : CHEST_CLOSED; return 1; }
        case 25: return lethe.levels[rogue.depthLevel].jammed * 100 + lethe.levels[rogue.depthLevel].tries;
        case 23: { for (creatureIterator it = iterateCreatures(monsters); hasNextCreature(it);) { creature *m = nextCreature(&it); if (!(m->bookkeepingFlags & MB_CAPTIVE)) killCreature(m, true); } pos p; getQualifyingLocNear(&p, rogue.downLoc, true, 0, T_PATHING_BLOCKER, HAS_PLAYER | HAS_MONSTER | HAS_STAIRS, false, true); pmapAt(player.loc)->flags &= ~HAS_PLAYER; player.loc = p; pmapAt(p)->flags |= HAS_PLAYER; updateVision(true); return 1; }
        case 21: { const short level = rogue.depthLevel; rogue.depthLevel = a; startLevel(level, 1); return rogue.depthLevel; }
        case 22: { for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) if (pmap[x][y].layers[DUNGEON] == a) { pos p; getQualifyingLocNear(&p, (pos){ x, y }, true, 0, T_PATHING_BLOCKER, HAS_PLAYER | HAS_MONSTER | HAS_ITEM, false, true); pmapAt(player.loc)->flags &= ~HAS_PLAYER; player.loc = p; pmapAt(p)->flags |= HAS_PLAYER; updateVision(true); return x * 100 + y; } return -1; }
        case 20: { creature *m = generateMonster(a, false, false); pos p; getQualifyingLocNear(&p, player.loc, true, 0, T_PATHING_BLOCKER, HAS_PLAYER | HAS_MONSTER, false, false); m->loc = p; pmapAt(p)->flags |= HAS_MONSTER; becomeAllyWith(m); if (b) m->status[STATUS_DISCORDANT] = m->maxStatus[STATUS_DISCORDANT] = b; return p.x * 100 + p.y; }
        case 18: { item *it = generateItem(ARMOR, LEATHER_ARMOR); it->enchant1 = b; it->flags = ITEM_RUNIC; it->enchant2 = a; addItemToPack(it); return it->inventoryLetter; }
        case 19: { const int dx[] = { 1, -1 }; for (int k = 0; k < 2; k++) for (int n = 1; n < 12; n++) { pos p = { player.loc.x + dx[k] * n, player.loc.y }; if (!isPosInMap(p) || cellHasTerrainFlag(p, T_PATHING_BLOCKER)) { if (n > a) return dx[k] * (n - 1); break; } } return 0; }
        case 8: return rogue.stealthRange * 100 + rogue.hidden * 10;
    }
    return 0;
}
#endif
