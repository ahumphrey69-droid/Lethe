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
#include <stdlib.h>
#include <string.h>
#include <emscripten.h>
#include "platform.h"
#include "GlobalsBase.h"

#define PAUSE_BETWEEN_EVENT_POLLING 36
#define HEADER_LENGTH 36 // RECORDING_HEADER_LENGTH in Recordings.c

// One screen cell, laid out as two RGBA texels for the page's renderer.
typedef struct { uint8_t fr, fg, fb, glyphLow, br, bg, bb, glyphHigh; } Cell;

static Cell cells[ROWS][COLS];
static uint8_t layers[ROWS][COLS];   // which layer drew each cell
static boolean screenChanged = true;

// Everything the page needs to know beyond the picture. The order is mirrored in web/game.js.
enum { S_CONTEXT, S_IN_GAME, S_PLAYER_X, S_PLAYER_Y, S_CURSOR_X, S_CURSOR_Y, S_HP, S_MAX_HP,
       S_HOSTILES, S_SEEN, S_DEPTH, S_NUTRITION, S_NUTRITION_MAX, S_COUNT };
static int state[S_COUNT];
static enum graphicsModes showGraphics = TEXT_GRAPHICS;

EM_JS(void, hostPresent, (const void *cellData, const void *layerData, const int *stateData), {
    Host.present(cellData, layerData, stateData);
});
EM_JS(int, hostPoll, (int *out), { return Host.poll(out); });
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
static int fontIndex(enum displayGlyph glyph) {
    // These are the only non-ASCII glyphs which always come from the font sheet
    if (glyph == G_UP_ARROW) return 0x90;
    if (glyph == G_DOWN_ARROW) return 0x91;
    if (glyph == G_LEFT_TRIANGLE) return 0x8e;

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
    int glyph = fontIndex(inputChar);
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

static void updateState(enum uiContexts context) {
    const boolean inGame = rogue.gameInProgress && levels != NULL && !rogue.gameHasEnded;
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
        [S_NUTRITION_MAX] = STOMACH_SIZE
    };
    if (memcmp(now, state, sizeof(now))) {
        memcpy(state, now, sizeof(now));
        screenChanged = true;
    }
}

static void updateScreen(enum uiContexts context) {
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
    static unsigned long savedTurn = ULONG_MAX;
    static char savedPath[BROGUE_FILENAME_MAX] = "";

    if (rogue.playbackMode || rogue.gameHasEnded || !rogue.recording || !currentFilePath[0]) {
        savedTurn = ULONG_MAX;
        return;
    }
    if (rogue.playerTurnNumber == savedTurn && !strcmp(savedPath, currentFilePath)) return;

    FILE *f = fopen(currentFilePath, "rb");
    if (!f) return;
    unsigned char *data = malloc(saveFileLength + recordingBufferIdx + HEADER_LENGTH);
    size_t length = fread(data, 1, saveFileLength, f);
    fclose(f);
    if (length >= HEADER_LENGTH) {
        memcpy(data + length, recordingBuffer, recordingBufferIdx);
        length += recordingBufferIdx;
        bigEndian(data + 24, rogue.playerTurnNumber);
        bigEndian(data + 28, rogue.deepestLevel);
        bigEndian(data + 32, length);
        hostSaveRun(currentFilePath, data, length);
        savedTurn = rogue.playerTurnNumber;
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
    if (!rogue.gameInProgress) hostSyncFiles(); // the title screen only ever pauses, so record a finished run here
    if (hostHasInput(behavior.interuptForMouseMove)) return true;
    delayUpTo(ms, behavior.interuptForMouseMove);
    return hostHasInput(behavior.interuptForMouseMove);
}

static void _nextKeyOrMouseEvent(rogueEvent *returnEvent, boolean textInput, boolean colorsDance) {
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
