/*
 *  Recordings.c
 *  Brogue
 *
 *  Created by Brian Walker on 8/8/10.
 *  Copyright 2012. All rights reserved.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU Affero General Public License as
 *  published by the Free Software Foundation, either version 3 of the
 *  License, or (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU Affero General Public License for more details.
 *
 *  You should have received a copy of the GNU Affero General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include <time.h>
#include <math.h>
#include <limits.h>
#include "Rogue.h"
#include "Lethe.h"
#include "GlobalsBase.h"
#include "Globals.h"

#define RECORDING_HEADER_LENGTH     36  // bytes at the start of the recording file to store global data

static const long keystrokeTable[] = {UP_ARROW, LEFT_ARROW, DOWN_ARROW, RIGHT_ARROW,
    ESCAPE_KEY, RETURN_KEY, DELETE_KEY, TAB_KEY, NUMPAD_0, NUMPAD_1,
    NUMPAD_2, NUMPAD_3, NUMPAD_4, NUMPAD_5, NUMPAD_6, NUMPAD_7, NUMPAD_8, NUMPAD_9};

static const int keystrokeCount = sizeof(keystrokeTable) / sizeof(*keystrokeTable);

enum recordingSeekModes {
    RECORDING_SEEK_MODE_TURN,
    RECORDING_SEEK_MODE_DEPTH
};

// A run may be closed at any moment, but it is only ever saved up to the end of a whole command: never half a turn,
// and never the key that led to a question still waiting for its answer.
unsigned long letheSafeLocation = 0, letheSafeTurn = 0;
short letheHold = 0;                                // above 0 while one key plays out over several turns
static boolean loadingRun = false;
static struct { unsigned long number; short bytes; } unfinished[32];
static short unfinishedCount = 0;

void letheMarkSafe(void) {
    letheSafeLocation = recordingLocation;
    letheSafeTurn = rogue.playerTurnNumber;
}

static void recordChar(unsigned char c) {
    if (recordingBufferIdx < INPUT_RECORD_BUFFER_MAX_SIZE) {
        recordingBuffer[recordingBufferIdx++] = c;
        recordingLocation++;
    } else {
        printf("Recording buffer length exceeded at location %li! Turn number %li.\n", recordingLocation - 1, rogue.playerTurnNumber);
    }
}

void considerFlushingBufferToFile(void) {
    if (recordingBufferIdx >= INPUT_RECORD_BUFFER_THRESHOLD) {
        flushBufferToFile();
    }
}

// compresses a int into a char, discarding stuff we don't need
static unsigned char compressKeystroke(long c) {
    short i;

    for (i = 0; i < keystrokeCount; i++) {
        if (keystrokeTable[i] == c) {
            return (unsigned char) (128 + i);
        }
    }
    if (c < 256) {
        return (unsigned char) c;
    }
    return UNKNOWN_KEY;
}

static void numberToString(uint64_t number, short numberOfBytes, unsigned char *recordTo) {
    short i;
    uint64_t n;

    n = number;
    for (i=numberOfBytes - 1; i >= 0; i--) {
        recordTo[i] = n % 256;
        n /= 256;
    }
    brogueAssert(n == 0);
}

// numberOfBytes can't be greater than 10
static void recordNumber(unsigned long number, short numberOfBytes) {
    short i;
    unsigned char c[10];

    numberToString(number, numberOfBytes, c);
    for (i=0; i<numberOfBytes; i++) {
        recordChar(c[i]);
    }
}

// Events are recorded as follows:
// Keystrokes: Event type, keystroke value, modifier flags. (3 bytes.)
// All other events: Event type, x-coordinate of the event, y-coordinate of the event, modifier flags. (4 bytes.)
// Note: these must be sanitized, because user input may contain more than one byte per parameter.
void recordEvent(rogueEvent *event) {
    considerFlushingBufferToFile();

    unsigned char c;

    if (rogue.playbackMode) {
        return;
    }

    recordChar((unsigned char) event->eventType);

    if (event->eventType == KEYSTROKE) {
        // record which key
        c = compressKeystroke(event->param1);
        if (c == UNKNOWN_KEY) {
            return;
        }
        recordChar(c);
    } else {
        recordChar((unsigned char) event->param1);
        recordChar((unsigned char) event->param2);
    }

    // record the modifier keys
    c = 0;
    if (event->controlKey) {
        c += Fl(1);
    }
    if (event->shiftKey) {
        c += Fl(2);
    }
    recordChar(c);
}

// For convenience.
void recordKeystroke(int keystroke, boolean controlKey, boolean shiftKey) {
    rogueEvent theEvent;

    if (rogue.playbackMode) {
        return;
    }

    theEvent.eventType = KEYSTROKE;
    theEvent.param1 = keystroke;
    theEvent.controlKey = controlKey;
    theEvent.shiftKey = shiftKey;
    recordEvent(&theEvent);
}

void cancelKeystroke(void) {
    brogueAssert(recordingBufferIdx >= 3);
    recordingBufferIdx -= 3; // a keystroke is encoded into 3 bytes
    recordingLocation -= 3;
    if (letheSafeLocation > recordingLocation) letheSafeLocation = recordingLocation;
}

// record a series of keystrokes; string must end with a null terminator
void recordKeystrokeSequence(unsigned char *keystrokeSequence) {
    short i;
    for (i=0; keystrokeSequence[i] != '\0'; i++) {
        recordKeystroke(keystrokeSequence[i], false, false);
    }
}

// For convenience.
void recordMouseClick(short x, short y, boolean controlKey, boolean shiftKey) {
    rogueEvent theEvent;

    if (rogue.playbackMode) {
        return;
    }

    theEvent.eventType = MOUSE_UP;
    theEvent.param1 = x;
    theEvent.param2 = y;
    theEvent.controlKey = controlKey;
    theEvent.shiftKey = shiftKey;
    recordEvent(&theEvent);
}

static void writeHeaderInfo(char *path) {
    unsigned char c[RECORDING_HEADER_LENGTH];
    short i;
    FILE *recordFile;

    // Zero out the entire header to start.
    for (i=0; i<RECORDING_HEADER_LENGTH; i++) {
        c[i] = 0;
    }

    // Note the version string to gracefully deny compatibility when necessary.
    for (i = 0; rogue.versionString[i] != '\0'; i++) {
        c[i] = rogue.versionString[i];
    }
    for (i = 0; i < 3; i++) c[12 + i] = lg.found >> (8 * i) & 255;     // the version is never that long
    c[15] = rogue.mode;
    i = 16;
    numberToString(rogue.seed, 8, &c[i]);
    i += 8;
    numberToString(rogue.playerTurnNumber, 4, &c[i]);
    i += 4;
    numberToString(rogue.deepestLevel, 4, &c[i]);
    i += 4;
    numberToString(saveFileLength, 4, &c[i]);
    i += 4;

    if (!fileExists(path)) {
        recordFile = fopen(path, "wb");
        if (recordFile) {
            fclose(recordFile);
        }
    }

    recordFile = fopen(path, "r+b");
    rewind(recordFile);
    for (i=0; i<RECORDING_HEADER_LENGTH; i++) {
        putc(c[i], recordFile);
    }
    if (recordFile) {
        fclose(recordFile);
    }

    if (saveFileLength < RECORDING_HEADER_LENGTH) {
        saveFileLength = RECORDING_HEADER_LENGTH;
    }
}

void flushBufferToFile(void) {
    if (rogue.playbackMode) {
        return;
    }

    if (!currentFilePath[0] == '\0') {
        short i;
        FILE *recordFile;

        saveFileLength += recordingBufferIdx;
        writeHeaderInfo(currentFilePath);

        if (recordingBufferIdx != 0) {

            recordFile = fopen(currentFilePath, "ab");

            for (i=0; i<recordingBufferIdx; i++) {
                putc(recordingBuffer[i], recordFile);
            }

            if (recordFile) {
                fclose(recordFile);
            }
        }
    }
    recordingBufferIdx = 0;
}

void fillBufferFromFile(void) {
//  short i;
    FILE *recordFile = fopen(currentFilePath, "rb");
    if (recordFile == NULL) {
        recordingBufferLength = 0;
        recordingBufferIdx = 0;
        return;
    }
    fseek(recordFile, saveFileIdx, SEEK_SET);

    recordingBufferLength = fread((void *) recordingBuffer, 1, INPUT_RECORD_BUFFER_THRESHOLD, recordFile);

    saveFileIdx = ftell(recordFile);
    fclose(recordFile);

    recordingBufferIdx = 0;
}

static unsigned char recallChar(void) {
    unsigned char c;
    if (recordingLocation >= saveFileLength
        || recordingBufferIdx >= recordingBufferLength) {
        return END_OF_RECORDING;
    }
    c = recordingBuffer[recordingBufferIdx++];
    recordingLocation++;
    if (recordingBufferIdx >= INPUT_RECORD_BUFFER_THRESHOLD) {
        fillBufferFromFile();
    }
    return c;
}

static long uncompressKeystroke(unsigned char c) {
    if (c >= 128 && (c - 128) < keystrokeCount) {
        return keystrokeTable[c - 128];
    }
    return (long)c;
}

// In a replay: was there another turn after this one, without another key?
boolean letheTurnFollows(void) {
    return recordingLocation < saveFileLength && recordingBufferIdx < recordingBufferLength && recordingBuffer[recordingBufferIdx] == RNG_CHECK;
}

static uint64_t recallNumber(short numberOfBytes) {
    short i;
    uint64_t n;

    n = 0;

    for (i=0; i<numberOfBytes; i++) {
        n *= 256;
        n += (uint64_t) recallChar();
    }
    return n;
}

#define OOS_APOLOGY "Playback of the recording has diverged from the originally recorded game.\n\n\
This could be caused by recording or playing the file on a modified version of Brogue, or it could \
simply be the result of a bug.\n\n\
If this is a different computer from the one on which the recording was saved, the recording \
might succeed on the original computer."

static boolean regretWaits(void);
static void regretForget(void);
static void regretMark(void);
static void playbackPanic(void) {
    if (regretWaits()) { rogue.playbackOOS = rogue.gameHasEnded = true; return; }     // see regretRebuilt

    if (!rogue.playbackOOS) {
        rogue.playbackFastForward = false;
        rogue.playbackPaused = true;
        rogue.playbackOOS = true;
        rogue.creaturesWillFlashThisTurn = false;
        blackOutScreen();
        displayLevel();
        refreshSideBar(-1, -1, false);

        confirmMessages();
        message("Playback is out of sync.", 0);

        const SavedDisplayBuffer rbuf = saveDisplayBuffer();
        printTextBox(OOS_APOLOGY, 0, 0, 0, &white, &black, NULL, 0);

        rogue.playbackMode = false;
        displayMoreSign();
        rogue.playbackMode = true;

        restoreDisplayBuffer(&rbuf);

        if (nonInteractivePlayback) {
            rogue.gameHasEnded = true;
        }
        rogue.gameExitStatusCode = EXIT_STATUS_FAILURE_RECORDING_OOS;

        printf("Playback panic at location %li! Turn number %li.\n", recordingLocation - 1, rogue.playerTurnNumber);
        restoreDisplayBuffer(&rbuf);

        mainInputLoop();
    }
}

void recallEvent(rogueEvent *event) {
    unsigned char c;
    boolean tryAgain;

    do {
        tryAgain = false;
        c = recallChar();
        event->eventType = c;

        switch (c) {
            case KEYSTROKE:
                // record which key
                event->param1 = uncompressKeystroke(recallChar());
                event->param2 = 0;
                break;
            case MOUSE_UP:
            case MOUSE_DOWN:
            case MOUSE_ENTERED_CELL:
            case RIGHT_MOUSE_UP:
            case RIGHT_MOUSE_DOWN:
                event->param1 = recallChar();
                event->param2 = recallChar();
                break;
            case END_OF_RECORDING:
                message("Recording ended prematurely.", REQUIRE_ACKNOWLEDGMENT);
                printf("Recording ended prematurely at location %li! Turn number %li.\n", recordingLocation, rogue.playerTurnNumber);
                tryAgain = true;
                playbackPanic();
                break;
            case RNG_CHECK:
            case EVENT_ERROR:
            default:
                message("Unrecognized event type in playback.", REQUIRE_ACKNOWLEDGMENT);
                printf("Unrecognized event type in playback: event ID %i", c);
                tryAgain = true;
                playbackPanic();
                break;
        }
    } while (tryAgain && !rogue.gameHasEnded);

    // record the modifier keys
    c = recallChar();
    event->controlKey = (c & Fl(1)) ? true : false;
    event->shiftKey =   (c & Fl(2)) ? true : false;
}

static void loadNextAnnotation(void) {
    unsigned long currentReadTurn;
    short i;
    FILE *annotationFile;

    if (rogue.nextAnnotationTurn == -1) {
        return;
    }

    annotationFile =  fopen(annotationPathname, "r");
    fseek(annotationFile, rogue.locationInAnnotationFile, SEEK_SET);

    for (;;) {

        // load turn number
        if (fscanf(annotationFile, "%lu\t", &(currentReadTurn)) != 1) {
            if (feof(annotationFile)) {
                rogue.nextAnnotation[0] = '\0';
                rogue.nextAnnotationTurn = -1;
                break;
            } else {
                // advance to the end of the line
                fgets(rogue.nextAnnotation, 5000, annotationFile);
                continue;
            }
        }

        // load description
        fgets(rogue.nextAnnotation, 5000, annotationFile);

        if (currentReadTurn > rogue.playerTurnNumber ||
            (currentReadTurn <= 1 && rogue.playerTurnNumber <= 1 && currentReadTurn >= rogue.playerTurnNumber)) {
            rogue.nextAnnotationTurn = currentReadTurn;

            // strip the newline off the end
            rogue.nextAnnotation[strlen(rogue.nextAnnotation) - 1] = '\0';
            // strip out any gremlins in the annotation
            for (i=0; i<5000 && rogue.nextAnnotation[i]; i++) {
                if (rogue.nextAnnotation[i] < ' '
                    || rogue.nextAnnotation[i] > '~') {
                    rogue.nextAnnotation[i] = ' ';
                }
            }
            break;
        }
    }
    rogue.locationInAnnotationFile = ftell(annotationFile);
    fclose(annotationFile);
}

void displayAnnotation(void) {
    if (rogue.playbackMode
        && rogue.playerTurnNumber >= rogue.nextAnnotationTurn) {

        if (!rogue.playbackFastForward) {
            refreshSideBar(-1, -1, false);

            const SavedDisplayBuffer rbuf = saveDisplayBuffer();
            printTextBox(rogue.nextAnnotation, player.loc.x, 0, 0, &black, &white, NULL, 0);

            rogue.playbackMode = false;
            displayMoreSign();
            rogue.playbackMode = true;

            restoreDisplayBuffer(&rbuf);
        }

        loadNextAnnotation();
    }
}

// Attempts to extract the patch version of versionString into patchVersion,
// according to the global pattern. The Major and Minor versions must match ours.
// Returns true if successful.
static boolean getPatchVersion(char *versionString, unsigned short *patchVersion) {
    return sscanf(versionString, gameConst->patchVersionPattern, patchVersion) == 1;
}

// creates a game recording file, or if in playback mode,
// initializes based on and starts reading from the recording file
void initRecording(void) {
    if (currentFilePath[0] == '\0') {
        return;
    }

    short i;
    unsigned short recPatch;
    char buf[1000], *versionString = rogue.versionString;
    FILE *recordFile;

#ifdef AUDIT_RNG
    if (fileExists(RNG_LOG)) {
        remove(RNG_LOG);
    }
    RNGLogFile = fopen(RNG_LOG, "a");
#endif

    saveFileIdx                 = 0;
    recordingBufferIdx          = 0;
    recordingBufferLength       = 0;
    recordingLocation           = 0;
    maxLevelChanges             = 0;
    rogue.playbackOOS           = false;
    rogue.playbackOmniscience   = false;
    rogue.nextAnnotationTurn    = 0;
    rogue.nextAnnotation[0]     = '\0';
    rogue.locationInAnnotationFile  = 0;
    rogue.patchVersion          = 0;
    regretForget();

    if (!rogue.playbackMode) lg.found = legendsFound;
    if (rogue.playbackMode) {
        saveFileLength              = 100000; // so recall functions don't freak out
        rogue.playbackDelayThisTurn = rogue.playbackDelayPerTurn;
        rogue.playbackPaused        = false;

        fillBufferFromFile();

        for (i=0; i<15; i++) {
            versionString[i] = recallChar();
        }
        for (i=0, lg.found=0; i<3; i++) {
            lg.found |= (unsigned long) (unsigned char) versionString[12 + i] << (8 * i);
            versionString[12 + i] = '\0';
        }
        rogue.mode = recallChar();

        if (getPatchVersion(versionString, &recPatch) && recPatch <= gameConst->patchVersion) {
            // Major and Minor match ours, Patch is less than or equal to ours: we are compatible.
            rogue.patchVersion = recPatch;
        } else if (strcmp(versionString, gameConst->recordingVersionString) != 0) {
            // We have neither a compatible pattern match nor an exact match: we cannot load it.
            rogue.playbackMode = false;
            rogue.playbackFastForward = false;

            if (!nonInteractivePlayback) {
                snprintf(buf, 1000, "This file is from version %s and cannot be opened in version %s.", versionString, gameConst->versionString);
                dialogAlert(buf);
            } else {
                printf("This file is from version %s and cannot be opened in version %s.", versionString, gameConst->versionString);
            }

            rogue.playbackMode = true;
            rogue.playbackPaused = true;
            rogue.playbackFastForward = false;
            rogue.playbackOOS = false;
            rogue.gameHasEnded = true;
            rogue.gameExitStatusCode = EXIT_STATUS_FAILURE_RECORDING_WRONG_VERSION;
        }

        rogue.seed              = recallNumber(8);          // master random seed
        rogue.howManyTurns      = recallNumber(4);          // how many turns are in this recording
        maxLevelChanges         = recallNumber(4);          // how many times the player changes depths
        saveFileLength    = recallNumber(4);
        seedRandomGenerator(rogue.seed);
        previousGameSeed = rogue.seed;

        if (fileExists(annotationPathname)) {
            loadNextAnnotation();
        } else {
            rogue.nextAnnotationTurn = -1;
        }
    } else {
        // If present, set the patch version for playing the game.
        rogue.patchVersion = BROGUE_PATCH;
        strcpy(versionString, gameConst->recordingVersionString);

        saveFileLength = 1;
        remove(currentFilePath);
        recordFile = fopen(currentFilePath, "wb"); // create the file
        fclose(recordFile);

        flushBufferToFile(); // header info never makes it into recordingBuffer when recording
        rogue.recording = true;
    }
    rogue.currentTurnNumber = 0;
}

void OOSCheck(unsigned long x, short numberOfBytes) {
    unsigned char eventType;
    unsigned long recordedNumber;

    if (rogue.playbackMode && loadingRun && recordingLocation >= saveFileLength) {
        // The save stops in the middle of its last command. The command has been played out in full, so all that is
        // missing is this check: remember it, to be written down once the run goes on.
        if (unfinishedCount < 32) { unfinished[unfinishedCount].number = x; unfinished[unfinishedCount++].bytes = numberOfBytes; }
        return;
    }
    if (rogue.playbackMode) {
        eventType = recallChar();
        recordedNumber = recallNumber(numberOfBytes);
        if (eventType != RNG_CHECK || recordedNumber != x) {
            if (eventType != RNG_CHECK) {
                printf("Event type mismatch in RNG check.\n");
                playbackPanic();
            } else if (recordedNumber != x) {
                printf("Expected RNG output of %li; got %i.\n", recordedNumber, (int) x);
                playbackPanic();
            }
        }
    } else {
        recordChar(RNG_CHECK);
        recordNumber(x, numberOfBytes);
        considerFlushingBufferToFile();
    }
}

// compare a random number once per player turn so we instantly know if we are out of sync during playback
void RNGCheck(void) {
    short oldRNG;
    unsigned long randomNumber;

    oldRNG = rogue.RNG;
    rogue.RNG = RNG_SUBSTANTIVE;

//#ifdef AUDIT_RNG
//reportRNGState();
//#endif

    randomNumber = (unsigned long) rand_range(0, 255);
    OOSCheck(randomNumber, 1);
    if (!rogue.playbackMode && !letheHold) letheMarkSafe();
    if (!letheHold) regretMark();

    rogue.RNG = oldRNG;
}

static boolean unpause(void) {
    if (rogue.playbackOOS) {
        flashTemporaryAlert(" Out of sync ", 2000);
    } else if (rogue.playbackPaused) {
        rogue.playbackPaused = false;
        return true;
    }
    return false;
}

#define PLAYBACK_HELP_LINE_COUNT    21

static void printPlaybackHelpScreen(void) {
    short i, j;
    screenDisplayBuffer dbuf;
    char helpText[PLAYBACK_HELP_LINE_COUNT][80] = {
        "Commands:",
        "",
        "         <space>: ****pause or unpause playback",
        "   k or up arrow: ****play back faster",
        " j or down arrow: ****play back slower",
        "               <: ****go to previous level",
        "               >: ****go to next level",
        "             0-9: ****skip to specified turn number",
        "l or right arrow: ****advance one turn (shift for 5 turns; control for 20)",
        " h or left arrow: ****rewind one turn (shift for 5 turns; control for 20)",
        "",
        "           <tab>: ****enable or disable omniscience",
        "          return: ****examine surroundings",
        "               i: ****display inventory",
        "               D: ****display discovered items",
        "               V: ****view saved recording",
        "               O: ****open and resume saved game",
        "               N: ****begin a new game",
        "               Q: ****quit to title screen",
        "",
        "        -- press any key to continue --"
    };

    // Replace the "****"s with color escapes.
    for (i=0; i<PLAYBACK_HELP_LINE_COUNT; i++) {
        for (j=0; helpText[i][j]; j++) {
            if (helpText[i][j] == '*') {
                j = encodeMessageColor(helpText[i], j, &white);
            }
        }
    }

    clearDisplayBuffer(&dbuf);

    for (i=0; i<PLAYBACK_HELP_LINE_COUNT; i++) {
        printString(helpText[i], mapToWindowX(5), mapToWindowY(i), &itemMessageColor, &black, &dbuf);
    }

    for (i=0; i<COLS; i++) {
        for (j=0; j<ROWS; j++) {
            dbuf.cells[i][j].opacity = (i < STAT_BAR_WIDTH ? 0 : INTERFACE_OPACITY);
        }
    }

    const SavedDisplayBuffer rbuf = saveDisplayBuffer();
    overlayDisplayBuffer(&dbuf);

    rogue.playbackMode = false;
    waitForAcknowledgment();
    rogue.playbackMode = true;
    restoreDisplayBuffer(&rbuf);
}

static void resetPlayback(void) {
    boolean omniscient, stealth, trueColors;

    omniscient = rogue.playbackOmniscience;
    stealth = rogue.displayStealthRangeMode;
    trueColors = rogue.trueColorMode;

    freeEverything();
    randomNumbersGenerated = 0;
    rogue.playbackMode = true;
    initializeRogue(0); // Seed argument is ignored because we're in playback.

    rogue.playbackOmniscience = omniscient;
    rogue.displayStealthRangeMode = stealth;
    rogue.trueColorMode = trueColors;

    rogue.playbackFastForward = false;
    blackOutScreen();
    rogue.playbackFastForward = true;
    startLevel(rogue.depthLevel, 1);
}

static void seek(unsigned long seekTarget, enum recordingSeekModes seekMode) {
    unsigned long progressBarRefreshInterval = 1, startTurnNumber = 0, targetTurnNumber = 0, avgTurnsPerLevel = 1;
    rogueEvent theEvent;
    boolean pauseState, useProgressBar = false, arrivedAtDestination = false;
    screenDisplayBuffer dbuf;

    pauseState = rogue.playbackPaused;

    // configure progress bar
    switch (seekMode) {
        case RECORDING_SEEK_MODE_DEPTH :
            if (maxLevelChanges > 0) {
                avgTurnsPerLevel = rogue.howManyTurns / maxLevelChanges;
            }
            if (seekTarget <= rogue.depthLevel) {
                startTurnNumber = 0;
                targetTurnNumber = avgTurnsPerLevel * seekTarget;
            } else {
                startTurnNumber = rogue.playerTurnNumber;
                targetTurnNumber = rogue.playerTurnNumber + avgTurnsPerLevel;
            }
            break;
        case RECORDING_SEEK_MODE_TURN :
            if (seekTarget < rogue.playerTurnNumber) {
                startTurnNumber = 0;
                targetTurnNumber = seekTarget;
            } else {
                startTurnNumber = rogue.playerTurnNumber;
                targetTurnNumber = seekTarget;
            }
            break;
    }

    if (targetTurnNumber - startTurnNumber > 100) {
        useProgressBar = true;
        progressBarRefreshInterval = max(1, (targetTurnNumber) / 500);
    }

    // there is no rewind, so start over at depth 1
    if ((seekMode == RECORDING_SEEK_MODE_TURN && seekTarget < rogue.playerTurnNumber)
        || (seekMode == RECORDING_SEEK_MODE_DEPTH && seekTarget <= rogue.depthLevel)) {

        resetPlayback();
        if ((seekMode == RECORDING_SEEK_MODE_DEPTH && seekTarget == 1)
            || (seekMode == RECORDING_SEEK_MODE_TURN && seekTarget == 0)) {
            arrivedAtDestination = true;
        }
    }

    if (useProgressBar) {
        clearDisplayBuffer(&dbuf);
        rectangularShading((COLS - 20) / 2, ROWS / 2, 20, 1, &black, INTERFACE_OPACITY, &dbuf);
        overlayDisplayBuffer(&dbuf);
        commitDraws();
    }
    rogue.playbackFastForward = true;

    while (!arrivedAtDestination && !rogue.gameHasEnded && !rogue.playbackOOS) {
        if (useProgressBar && !(rogue.playerTurnNumber % progressBarRefreshInterval)) {
            rogue.playbackFastForward = false; // so that pauseBrogue looks for inputs
            printProgressBar((COLS - 20) / 2, ROWS / 2, "[     Loading...   ]",
                             rogue.playerTurnNumber - startTurnNumber,
                             targetTurnNumber - startTurnNumber, &darkPurple, false);
            while (pauseBrogue(0, PAUSE_BEHAVIOR_DEFAULT)) { // pauseBrogue(0) is necessary to flush the display to the window in SDL
                if (rogue.gameHasEnded) {
                    return;
                }
                rogue.creaturesWillFlashThisTurn = false; // prevent monster flashes from showing up on screen
                nextBrogueEvent(&theEvent, true, false, true); // eat the input if it isn't clicking x
            }
            rogue.playbackFastForward = true;
        }

        rogue.RNG = RNG_COSMETIC; // dancing terrain colors can't influence recordings
        rogue.playbackDelayThisTurn = 0;
        nextBrogueEvent(&theEvent, false, true, false);
        rogue.RNG = RNG_SUBSTANTIVE;
        executeEvent(&theEvent);

        if ((seekMode == RECORDING_SEEK_MODE_DEPTH && rogue.depthLevel == seekTarget)
            || (seekMode == RECORDING_SEEK_MODE_TURN && rogue.playerTurnNumber >= seekTarget)) {

            arrivedAtDestination = true;
        }
    }

    rogue.playbackPaused = pauseState;
    rogue.playbackFastForward = false;
    confirmMessages();
    updateMessageDisplay();
    refreshSideBar(-1, -1, false);
    displayLevel();
}

static void promptToAdvanceToLocation(short keystroke) {
    char entryText[30], buf[max(30, DCOLS)];
    unsigned long destinationFrame;
    boolean enteredText;

    if (rogue.playbackOOS || !rogue.playbackPaused || unpause()) {
        buf[0] = (keystroke == '0' ? '\0' : keystroke);
        buf[1] = '\0';

        rogue.playbackMode = false;
        enteredText = getInputTextString(entryText, "Go to turn number: ", 9, buf, "", TEXT_INPUT_NUMBERS, false);
        confirmMessages();
        rogue.playbackMode = true;

        if (enteredText && entryText[0] != '\0') {
            sscanf(entryText, "%lu", &destinationFrame);

            if (rogue.playbackOOS && destinationFrame > rogue.playerTurnNumber) {
                flashTemporaryAlert(" Out of sync ", 3000);
            } else if (destinationFrame == rogue.playerTurnNumber) {
                sprintf(buf, " Already at turn %li ", destinationFrame);
                flashTemporaryAlert(buf, 1000);
            } else {
                seek(min(destinationFrame, rogue.howManyTurns), RECORDING_SEEK_MODE_TURN);
            }
            rogue.playbackPaused = true;
        }
    }
}

void pausePlayback(void) {
    //short oldRNG;
    if (!rogue.playbackPaused) {
        rogue.playbackPaused = true;
        messageWithColor(KEYBOARD_LABELS ? "recording paused. Press space to play." : "recording paused.",
                         &teal, 0);
        refreshSideBar(-1, -1, false);
        //oldRNG = rogue.RNG;
        //rogue.RNG = RNG_SUBSTANTIVE;
        mainInputLoop();
        //rogue.RNG = oldRNG;
        messageWithColor("recording unpaused.", &teal, 0);
        rogue.playbackPaused = false;
        refreshSideBar(-1, -1, false);
        rogue.playbackDelayThisTurn = DEFAULT_PLAYBACK_DELAY;
    }
}

// Used to interact with playback -- e.g. changing speed, pausing.
boolean executePlaybackInput(rogueEvent *recordingInput) {
    signed long key;
    short newDelay, frameCount, x, y;
    unsigned long destinationFrame;
    boolean proceed;
    char path[BROGUE_FILENAME_MAX];

    if (!rogue.playbackMode) {
        return false;
    }

    if (nonInteractivePlayback) {
        return false;
    }

    if (recordingInput->eventType == KEYSTROKE) {
        key = recordingInput->param1;
        stripShiftFromMovementKeystroke(&key);

        switch (key) {
            case UP_ARROW:
            case UP_KEY:
                newDelay = max(MIN_PLAYBACK_DELAY, min(rogue.playbackDelayPerTurn * 2/3, rogue.playbackDelayPerTurn - 1));
                if (newDelay != rogue.playbackDelayPerTurn) {
                    flashTemporaryAlert(" Faster ", 300);
                }
                rogue.playbackDelayPerTurn = newDelay;
                rogue.playbackDelayThisTurn = rogue.playbackDelayPerTurn;
                return true;
            case DOWN_ARROW:
            case DOWN_KEY:
                newDelay = min(MAX_PLAYBACK_DELAY, max(rogue.playbackDelayPerTurn * 3/2, rogue.playbackDelayPerTurn + 1));
                if (newDelay != rogue.playbackDelayPerTurn) {
                    flashTemporaryAlert(" Slower ", 300);
                }
                rogue.playbackDelayPerTurn = newDelay;
                rogue.playbackDelayThisTurn = rogue.playbackDelayPerTurn;
                return true;
            case ACKNOWLEDGE_KEY:
                if (rogue.playbackOOS && rogue.playbackPaused) {
                    flashTemporaryAlert(" Out of sync ", 2000);
                } else {
                    rogue.playbackPaused = !rogue.playbackPaused;
                }
                return true;
            case TAB_KEY:
                rogue.playbackOmniscience = !rogue.playbackOmniscience;
                displayLevel();
                refreshSideBar(-1, -1, false);
                if (rogue.playbackOmniscience) {
                    messageWithColor("Omniscience enabled.", &teal, 0);
                } else {
                    messageWithColor("Omniscience disabled.", &teal, 0);
                }
                return true;
            case ASCEND_KEY:
                seek(max(rogue.depthLevel - 1, 1), RECORDING_SEEK_MODE_DEPTH);
                return true;
            case DESCEND_KEY:
                if (rogue.depthLevel == maxLevelChanges) {
                    flashTemporaryAlert(" Already reached deepest depth explored ", 2000);
                    return false;
                }
                seek(rogue.depthLevel + 1, RECORDING_SEEK_MODE_DEPTH);
                return true;
            case INVENTORY_KEY:
                rogue.playbackMode = false;
                displayInventory(ALL_ITEMS, 0, 0, true, false);
                rogue.playbackMode = true;
                return true;
            case RIGHT_KEY:
            case RIGHT_ARROW:
            case LEFT_KEY:
            case LEFT_ARROW:
                if (key == RIGHT_KEY || key == RIGHT_ARROW) {
                    frameCount = 1;
                } else {
                    frameCount = -1;
                }
                if (recordingInput->shiftKey) {
                    frameCount *= 5;
                }
                if (recordingInput->controlKey) {
                    frameCount *= 20;
                }

                if (frameCount < 0) {
                    if ((unsigned long) (frameCount * -1) > rogue.playerTurnNumber) {
                        destinationFrame = 0;
                    } else {
                        destinationFrame = rogue.playerTurnNumber + frameCount;
                    }
                } else {
                    destinationFrame = min(rogue.playerTurnNumber + frameCount, rogue.howManyTurns);
                }

                if (destinationFrame == rogue.playerTurnNumber) {
                    flashTemporaryAlert(" Already at end of recording ", 1000);
                } else if (frameCount < 0) {
                    rogue.playbackMode = false;
                    proceed = (rogue.playerTurnNumber < 100 || confirm("Rewind?", true));
                    rogue.playbackMode = true;
                    if (proceed) {
                        seek(destinationFrame, RECORDING_SEEK_MODE_TURN);
                    }
                } else {
                    // advance by the right number of turns
                    seek(destinationFrame, RECORDING_SEEK_MODE_TURN);
                }
                return true;
            case BROGUE_HELP_KEY:
                printPlaybackHelpScreen();
                return true;
            case FEATS_KEY:
                rogue.playbackMode = false;
                displayFeatsScreen();
                rogue.playbackMode = true;
                return true;
            case DISCOVERIES_KEY:
                rogue.playbackMode = false;
                printDiscoveriesScreen();
                rogue.playbackMode = true;
                return true;
            case MESSAGE_ARCHIVE_KEY:
                rogue.playbackMode = false;
                displayMessageArchive();
                rogue.playbackMode = true;
                return true;
            case VIEW_RECORDING_KEY:
                confirmMessages();
                rogue.playbackMode = false;
                if (dialogChooseFile(path, RECORDING_SUFFIX, "View recording: ")) {
                    if (fileExists(path)) {
                        strcpy(rogue.nextGamePath, path);
                        strcpy(rogue.currentGamePath, path);
                        rogue.nextGame = NG_VIEW_RECORDING;
                        rogue.gameHasEnded = true;
                        rogue.gameExitStatusCode = EXIT_STATUS_SUCCESS;
                    } else {
                        message("File not found.", 0);
                    }
                }
                rogue.playbackMode = true;
                return true;
            case LOAD_SAVED_GAME_KEY:
                confirmMessages();
                rogue.playbackMode = false;
                if (dialogChooseFile(path, GAME_SUFFIX, "Open saved game: ")) {
                    if (fileExists(path)) {
                        strcpy(rogue.nextGamePath, path);
                        strcpy(rogue.currentGamePath, path);
                        rogue.nextGame = NG_OPEN_GAME;
                        rogue.gameHasEnded = true;
                    } else {
                        message("File not found.", 0);
                    }
                }
                rogue.playbackMode = true;
                return true;
            case NEW_GAME_KEY:
                rogue.playbackMode = false;
                if (confirm("Close recording and begin a new game?", true)) {
                    rogue.nextGame = NG_NEW_GAME;
                    rogue.gameHasEnded = true;
                }
                rogue.playbackMode = true;
                return true;
            case QUIT_KEY:
                //freeEverything();
                rogue.gameHasEnded = true;
                rogue.gameExitStatusCode = EXIT_STATUS_SUCCESS;
                rogue.playbackOOS = false;
                rogue.creaturesWillFlashThisTurn = false;
                notifyEvent(GAMEOVER_RECORDING, 0, 0, "recording ended", "none");
                return true;
            case TRUE_COLORS_KEY:
                rogue.trueColorMode = !rogue.trueColorMode;
                displayLevel();
                refreshSideBar(-1, -1, false);
                if (rogue.trueColorMode) {
                    messageWithColor(KEYBOARD_LABELS ? "Color effects disabled. Press '\\' again to enable." : "Color effects disabled.",
                                     &teal, 0);
                } else {
                    messageWithColor(KEYBOARD_LABELS ? "Color effects enabled. Press '\\' again to disable." : "Color effects enabled.",
                                     &teal, 0);
                }
                return true;
            case STEALTH_RANGE_KEY:
                rogue.displayStealthRangeMode = !rogue.displayStealthRangeMode;
                displayLevel();
                refreshSideBar(-1, -1, false);
                if (rogue.displayStealthRangeMode) {
                    messageWithColor(KEYBOARD_LABELS ? "Visibility displayed. Press ']' again to hide." : "Visibility displayed.",
                                     &teal, 0);
                } else {
                    messageWithColor(KEYBOARD_LABELS ? "Visibility hidden. Press ']' again to display." : "Visibility hidden.",
                                     &teal, 0);
                }
                return true;
            case GRAPHICS_KEY:
                if (hasGraphics) {
                    graphicsMode = setGraphicsMode((graphicsMode + 1) % 3);
                    switch (graphicsMode) {
                        case TEXT_GRAPHICS:
                            messageWithColor(KEYBOARD_LABELS
                                ? "Switched to text mode. Press 'G' again to enable tiles."
                                : "Switched to text mode.", &teal, 0);
                            break;
                        case TILES_GRAPHICS:
                            messageWithColor(KEYBOARD_LABELS
                                ? "Switched to graphical tiles. Press 'G' again to enable hybrid mode."
                                : "Switched to graphical tiles.", &teal, 0);
                            break;
                        case HYBRID_GRAPHICS:
                            messageWithColor(KEYBOARD_LABELS
                                ? "Switched to hybrid mode. Press 'G' again to disable tiles."
                                : "Switched to hybrid mode.", &teal, 0);
                            break;
                    }
                }
                return true;
            case SEED_KEY:
                //rogue.playbackMode = false;
                //DEBUG {displayGrid(safetyMap); displayMoreSign(); displayLevel();}
                //rogue.playbackMode = true;
                printSeed();
                return true;
            case SWITCH_TO_PLAYING_KEY:
#ifdef ENABLE_PLAYBACK_SWITCH
                    if (!rogue.gameHasEnded && !rogue.playbackOOS) {
                        switchToPlaying();
                        saveFileLength = recordingLocation;
                    }
                    return true;
#endif
                return false;
            case ESCAPE_KEY:
                if (!rogue.playbackPaused) {
                    rogue.playbackPaused = true;
                    return true;
                }
                return false;
            default:
                if (key >= '0' && key <= '9'
                    || key >= NUMPAD_0 && key <= NUMPAD_9) {

                    promptToAdvanceToLocation(key);
                    return true;
                }
                return false;
        }
    } else if (recordingInput->eventType == MOUSE_UP) {
        x = recordingInput->param1;
        y = recordingInput->param2;
        if (windowToMapX(x) >= 0 && windowToMapX(x) < DCOLS && y >= 0 && y < MESSAGE_LINES) {
            // If the click location is in the message block, display the message archive.
            rogue.playbackMode = false;
            displayMessageArchive();
            rogue.playbackMode = true;
            return true;
        } else if (!rogue.playbackPaused) {
            // clicking anywhere else pauses the playback
            rogue.playbackPaused = true;
            return true;
        }
    } else if (recordingInput->eventType == RIGHT_MOUSE_UP) {
        rogue.playbackMode = false;
        displayInventory(ALL_ITEMS, 0, 0, true, false);
        rogue.playbackMode = true;
        return true;
    }
    return false;
}

// Pass in defaultPath (the file name WITHOUT suffix), and the suffix.
// Get back either defaultPath, or "defaultPath N",
// where N is the lowest counting number that doesn't collide with an existing file.
void getAvailableFilePath(char *returnPath, const char *defaultPath, const char *suffix) {
    char fullPath[BROGUE_FILENAME_MAX];
    short fileNameIterator = 2;

    strcpy(returnPath, defaultPath);
    sprintf(fullPath, "%s%s", returnPath, suffix);
    while (fileExists(fullPath)) {
        sprintf(returnPath, "%s (%i)", defaultPath, fileNameIterator);
        sprintf(fullPath, "%s%s", returnPath, suffix);
        fileNameIterator++;
    }
}

boolean characterForbiddenInFilename(const char theChar) {
    if (theChar == '/' || theChar == '\\' || theChar == ':') {
        return true;
    } else {
        return false;
    }
}

static void getDefaultFilePath(char *defaultPath, boolean gameOver) {
    char seed[21];

    // 32-bit numbers are printed in full
    // 64-bit numbers longer than 11 digits are shortened to e.g "184...51615"
    sprintf(seed, "%llu", (unsigned long long)rogue.seed);
    if (strlen(seed) > 11) sprintf(seed+3, "...%05lu", (unsigned long)(rogue.seed % 100000));

    if (serverMode) {
        // With WebBrogue, filenames must fit into 30 bytes, including extension and terminal \0.
        // It is enough for the seed and the optional file counter. The longest filename will be:
        // "#184...51615 (999).broguesave" (30 bytes)
        sprintf(defaultPath, "#%s", seed);
        return;
    }

    if (!gameOver) {
        sprintf(defaultPath, "Saved %s #%s at depth %d", gameConst->versionString, seed, rogue.depthLevel);
    } else if (rogue.quit) {
        sprintf(defaultPath, "%s #%s Quit at depth %d", gameConst->versionString, seed, rogue.depthLevel);
    } else if (player.bookkeepingFlags & MB_IS_DYING) {
        sprintf(defaultPath, "%s #%s Died at depth %d", gameConst->versionString, seed, rogue.depthLevel);
    } else if (rogue.depthLevel > 26) {
        sprintf(defaultPath, "%s #%s Mastered the dungeons", gameConst->versionString, seed);
    } else {
        sprintf(defaultPath, "%s #%s Escaped the dungeons", gameConst->versionString, seed);
    }
    if (rogue.mode == GAME_MODE_WIZARD) {
        strcat(defaultPath, " (wizard)");
    } else if (rogue.mode == GAME_MODE_EASY) {
        strcat(defaultPath, " (easy)");
    }
}

void saveGameNoPrompt(void) {
    char filePath[BROGUE_FILENAME_MAX], defaultPath[BROGUE_FILENAME_MAX];
    if (rogue.playbackMode) {
        return;
    }
    getDefaultFilePath(defaultPath, false);
    getAvailableFilePath(filePath, defaultPath, GAME_SUFFIX);
    flushBufferToFile();
    strcat(filePath, GAME_SUFFIX);
    rename(currentFilePath, filePath);
    strcpy(currentFilePath, filePath);
    rogue.gameHasEnded = true;
    rogue.gameExitStatusCode = EXIT_STATUS_SUCCESS;
    rogue.recording = false;
}
#define MAX_TEXT_INPUT_FILENAME_LENGTH (COLS - 12) // max length including the suffix

void saveGame(void) {
    char filePathWithoutSuffix[BROGUE_FILENAME_MAX - sizeof(GAME_SUFFIX)], filePath[BROGUE_FILENAME_MAX], defaultPath[BROGUE_FILENAME_MAX];
    boolean askAgain;

    if (rogue.playbackMode) {
        return; // Call me paranoid, but I'd rather it be impossible to embed malware in a recording.
    }

    getDefaultFilePath(defaultPath, false);
    getAvailableFilePath(filePathWithoutSuffix, defaultPath, GAME_SUFFIX);
    filePath[0] = '\0';

    do {
        askAgain = false;
        if (getInputTextString(filePathWithoutSuffix, "Save game as (<esc> to cancel): ",
                               MAX_TEXT_INPUT_FILENAME_LENGTH, filePathWithoutSuffix, GAME_SUFFIX, TEXT_INPUT_FILENAME, true)) {
            snprintf(filePath, BROGUE_FILENAME_MAX, "%s%s", filePathWithoutSuffix, GAME_SUFFIX);
            if (!fileExists(filePath) || confirm("File of that name already exists. Overwrite?", true)) {
                remove(filePath);
                flushBufferToFile();
                rename(currentFilePath, filePath);
                strcpy(currentFilePath, filePath);
                rogue.recording = false;
                message("Saved.", REQUIRE_ACKNOWLEDGMENT);
                rogue.gameHasEnded = true;
                rogue.gameExitStatusCode = EXIT_STATUS_SUCCESS;
            } else {
                askAgain = true;
            }
        }
    } while (askAgain);
}

void saveRecordingNoPrompt(char *filePath) {
    char defaultPath[BROGUE_FILENAME_MAX];
    if (rogue.playbackMode) {
        return;
    }
    getDefaultFilePath(defaultPath, true);
    getAvailableFilePath(filePath, defaultPath, RECORDING_SUFFIX);
    strcat(filePath, RECORDING_SUFFIX);
    remove(filePath);
    rename(currentFilePath, filePath);
    rogue.recording = false;
}

void saveRecording(char *filePathWithoutSuffix) {
    char filePath[BROGUE_FILENAME_MAX], defaultPath[BROGUE_FILENAME_MAX];
    boolean askAgain;

    if (rogue.playbackMode) {
        return;
    }
#ifdef BROGUE_WASM
    // No questions at a time like this: the last run is kept as it was played, and nothing asks for a file name.
    snprintf(filePath, BROGUE_FILENAME_MAX, "%s%s", LAST_RECORDING_NAME, RECORDING_SUFFIX);
    strcpy(filePathWithoutSuffix, LAST_RECORDING_NAME);
    remove(filePath);
    rename(currentFilePath, filePath);
    rogue.recording = false;
    return;
#endif
    getDefaultFilePath(defaultPath, true);
    getAvailableFilePath(filePathWithoutSuffix, defaultPath, RECORDING_SUFFIX);
    filePath[0] = '\0';

    do {
        askAgain = false;
        if (getInputTextString(filePathWithoutSuffix, "Save recording as (<esc> to cancel): ",
                               MAX_TEXT_INPUT_FILENAME_LENGTH, filePathWithoutSuffix, RECORDING_SUFFIX, TEXT_INPUT_FILENAME, true)) {

            snprintf(filePath, BROGUE_FILENAME_MAX, "%s%s", filePathWithoutSuffix, RECORDING_SUFFIX);
            if (!fileExists(filePath) || confirm("File of that name already exists. Overwrite?", true)) {
                remove(filePath);
                rename(currentFilePath, filePath);
                rogue.recording = false;
            } else {
                askAgain = true;
            }
        } else { // Declined to save recording; save it anyway as LastRecording, and delete LastRecording if it already exists.
            snprintf(filePath, BROGUE_FILENAME_MAX, "%s%s", LAST_RECORDING_NAME, RECORDING_SUFFIX);
            if (fileExists(filePath)) {
                remove(filePath);
            }
            rename(currentFilePath, filePath);
            rogue.recording = false;
        }
    } while (askAgain);
}

static void copyFile(char *fromFilePath, char *toFilePath, unsigned long fromFileLength) {
    unsigned long m, n;
    unsigned char fileBuffer[INPUT_RECORD_BUFFER_THRESHOLD];
    FILE *fromFile, *toFile;

    remove(toFilePath);

    fromFile    = fopen(fromFilePath, "rb");
    toFile      = fopen(toFilePath, "wb");

    for (n = 0; n < fromFileLength; n += m) {
        m = min(INPUT_RECORD_BUFFER_THRESHOLD, fromFileLength - n);
        fread((void *) fileBuffer, 1, m, fromFile);
        fwrite((void *) fileBuffer, 1, m, toFile);
    }

    fclose(fromFile);
    fclose(toFile);
}


/* ---------- The scroll of regret ----------
   The world goes back ten turns: the recording is cut off where it stood then, the run is rebuilt from what is left, exactly as
   when a save is opened, and one event is written after it that takes the scroll away and leaves you what you had learned. */

#define REGRET_TURNS    10
#define REGRET_MARKS    128
#define REGRET_BYTES    14
static struct { unsigned long turn, location; } marks[REGRET_MARKS];    // where each of the last turns ended in the recording
static unsigned long markCount = 0;
static struct { unsigned long location; short scrolls; } regrets[64];   // the ones already in this recording
static short regretCount = 0;
static struct {
    boolean pending, failed;
    short scrolls;
    unsigned char known[REGRET_BYTES];
    unsigned char *before;                          // the run as it was, in case the other one cannot be rebuilt
    unsigned long beforeLength;
} regret;
#ifdef LETHE_TEST
short lethe_breakRegret = 0;
#endif
#define REGRET_FILE "Regret" GAME_SUFFIX

static boolean regretWaits(void) { return regret.pending; }
static void regretForget(void) { markCount = 0; regretCount = 0; }

static void regretMark(void) {
    marks[markCount % REGRET_MARKS].turn = rogue.absoluteTurnNumber;
    marks[markCount % REGRET_MARKS].location = recordingLocation;
    markCount++;
}

static const unsigned short regretCategories[] = { POTION, SCROLL, WAND, STAFF, RING, NECK, CLOAK };

// Every kind that has a name you may know, in a fixed order: one bit each.
static void regretKinds(unsigned char *bits, boolean learn) {
    short n = 0;
    for (short c = 0; c < 7; c++) {
        itemTable *table = tableForItemCategory(regretCategories[c]);
        const short many = itemKindCount(regretCategories[c], 0);
        for (short k = 0; k < many && n < REGRET_BYTES * 8; k++, n++) {
            if (learn) { if (bits[n / 8] >> (n % 8) & 1) table[k].identified = true; }
            else if (table[k].identified) bits[n / 8] |= 1 << (n % 8);
        }
    }
}

static boolean regretIn(item *it) { return it && it->category == SCROLL && it->kind == SCROLL_REGRET; }

// One out of a list of things lying about or carried. The first of the list may be the one, so its owner is told.
static boolean regretFrom(item **first, pcell (*map)[DROWS]) {
    item *last = NULL;
    for (item *it = *first; it; last = it, it = it->nextItem) {
        if (!regretIn(it)) continue;
        if (--it->quantity > 0) return true;
        if (last) last->nextItem = it->nextItem; else *first = it->nextItem;
        if (map && isPosInMap(it->loc)) { map[it->loc.x][it->loc.y].flags &= ~(HAS_ITEM | ITEM_DETECTED); if (map == pmap) refreshDungeonCell(it->loc); }
        deleteItem(it);
        return true;
    }
    return false;
}
static boolean regretOff(creatureList *list) {
    for (creatureIterator it = iterateCreatures(list); hasNextCreature(it);) {
        creature *m = nextCreature(&it);
        if (!regretIn(m->carriedItem)) continue;
        deleteItem(m->carriedItem);
        m->carriedItem = NULL;
        return true;
    }
    return false;
}

// The scroll is gone, wherever it was at the time.
static boolean regretTake(boolean pack) {
    if (pack && regretFrom(&packItems->nextItem, NULL)) return true;
    if (regretFrom(&floorItems->nextItem, pmap) || regretOff(monsters)) return true;
    for (short n = 0; n <= gameConst->deepestLevel; n++) {
        for (short i = 0; i < CHEST_MAX_ITEMS; i++) if (regretIn(lethe.levels[n].inside[i])) { deleteItem(lethe.levels[n].inside[i]); lethe.levels[n].inside[i] = NULL; return true; }
        if (n >= gameConst->deepestLevel || n == rogue.depthLevel - 1) continue;
        if (regretFrom(&levels[n].items, levels[n].visited ? levels[n].mapStorage : NULL) || regretOff(&levels[n].monsters)) return true;
    }
    return false;
}

// It was on a level that has not been made yet. When it has, the scroll must not be there.
void regretArrive(void) {
    while (lethe.regretOwed > 0 && regretTake(false)) lethe.regretOwed--;
}

static void regretHappens(short scrolls, unsigned char *known) {
    if (regretCount < 64) { regrets[regretCount].location = recordingLocation; regrets[regretCount++].scrolls = scrolls; }
    for (short i = 0; i < scrolls; i++) if (!regretTake(true)) lethe.regretOwed++;
    regretKinds(known, true);
    remember(4, "took back ten turns on depth %i", rogue.depthLevel);
    rogue.disturbed = true;
    messageWithColor(rogue.absoluteTurnNumber < 2 ? "you regret all of it, and none of it has happened." : "you regret the last ten turns, and they have not happened.", &itemMessageColor, 0);
}

void regretReplay(void) {
    unsigned char known[REGRET_BYTES];
    const short scrolls = recallChar();
    for (short i = 0; i < REGRET_BYTES; i++) known[i] = recallChar();
    regretHappens(scrolls, known);
}

static void regretWrite(const unsigned char *data, unsigned long length) {
    FILE *f = fopen(REGRET_FILE, "wb");
    if (f) { fwrite(data, 1, length, f); fclose(f); }
    rogue.nextGame = NG_OPEN_GAME;
    strcpy(rogue.nextGamePath, REGRET_FILE);
}

// Read just now. True if the game is about to be put back; the caller must do nothing more.
boolean regretRead(void) {
    if (rogue.playbackMode || !rogue.recording || !currentFilePath[0]) return false;
    const unsigned long now = rogue.absoluteTurnNumber, target = now > REGRET_TURNS ? now - REGRET_TURNS : 0, header = RECORDING_HEADER_LENGTH;
    if (!markCount) return false;
    unsigned long at = markCount > REGRET_MARKS ? markCount - REGRET_MARKS : 0;
    for (unsigned long i = at; i < markCount; i++) if (marks[i % REGRET_MARKS].turn <= target) at = i;
    const unsigned long cut = marks[at % REGRET_MARKS].location;

    FILE *f = fopen(currentFilePath, "rb");
    if (!f) return false;
    unsigned char *data = malloc(saveFileLength + recordingBufferIdx + header);
    unsigned long length = fread(data, 1, saveFileLength, f);
    fclose(f);
    if (length < header) { free(data); return false; }
    memcpy(data + length, recordingBuffer, recordingBufferIdx);
    length += recordingBufferIdx;
    const unsigned long loose = recordingLocation - cut, unread = recordingLocation - letheSafeLocation;
    if (loose > length - header || unread > length - header) { free(data); return false; }

    free(regret.before);
    regret.beforeLength = length - unread;
    regret.before = malloc(regret.beforeLength);
    memcpy(regret.before, data, regret.beforeLength);
    numberToString(regret.beforeLength, 4, regret.before + 32);
    regret.scrolls = 1;
    for (short i = 0; i < regretCount; i++) if (regrets[i].location > cut) regret.scrolls += regrets[i].scrolls;     // a regret that is itself undone still costs its scroll
    memset(regret.known, 0, REGRET_BYTES);
    regretKinds(regret.known, false);
    regret.pending = true;
    regret.failed = false;
#ifdef LETHE_TEST
    { extern boolean lethe_trace; if (lethe_trace) printf("T RESET %lu %lu\n", now, marks[at % REGRET_MARKS].turn); }
#endif

    remove(currentFilePath);
    currentFilePath[0] = '\0';                      // nothing more is written about what did not happen
    numberToString(length - loose, 4, data + 32);
    regretWrite(data, length - loose);
    free(data);
    rogue.gameHasEnded = true;
    return true;
}

// The rebuilding is over. True if the run can go on.
static boolean regretRebuilt(void) {
    if (regret.pending) {
        regret.pending = false;
#ifdef LETHE_TEST
        if (lethe_breakRegret) { lethe_breakRegret = 0; rogue.playbackOOS = true; }
#endif
        if (rogue.gameHasEnded || rogue.playbackOOS) {          // it should never come to this; but then the run is as it was before
            printf("Regret could not be rebuilt.\n");
            regret.failed = true;
            regretWrite(regret.before, regret.beforeLength);
            rogue.gameHasEnded = true;
            return false;
        }
        recordKeystroke(REGRET_KEY, false, false);
        recordChar((unsigned char) regret.scrolls);
        for (short i = 0; i < REGRET_BYTES; i++) recordChar(regret.known[i]);
        regretHappens(regret.scrolls, regret.known);
    } else if (regret.failed) {
        regret.failed = false;
        message("you regret it, but nothing changes. The page is still in your hand.", 0);
    }
    free(regret.before);
    regret.before = NULL;
    return true;
}

// at the end of loading a saved game, this function transitions into active play mode.
void switchToPlaying(void) {
    char lastGamePath[BROGUE_FILENAME_MAX];

    getAvailableFilePath(lastGamePath, LAST_GAME_NAME, GAME_SUFFIX);
    strcat(lastGamePath, GAME_SUFFIX);

    rogue.playbackMode          = false;
    rogue.playbackFastForward   = false;
    rogue.playbackOmniscience   = false;
    rogue.recording             = true;
    recordingBufferIdx          = 0;
    copyFile(currentFilePath, lastGamePath, recordingLocation);
#ifndef ENABLE_PLAYBACK_SWITCH
    if (DELETE_SAVE_FILE_AFTER_LOADING) {
        remove(currentFilePath);
    }
#endif

    strcpy(currentFilePath, lastGamePath);

    blackOutScreen();
    refreshSideBar(-1, -1, false);
    updateMessageDisplay();
    displayLevel();
}

// Return whether the load was cancelled by an event
boolean loadSavedGame(void) {
    unsigned long progressBarInterval;
    unsigned long previousRecordingLocation;
    rogueEvent theEvent;

    screenDisplayBuffer dbuf;

    loadingRun = true;
    unfinishedCount = 0;
    randomNumbersGenerated = 0;
    rogue.playbackMode = true;
    rogue.playbackFastForward = true;
    initializeRogue(0); // Calls initRecording(). Seed argument is ignored because we're initially in playback mode.
    if (!rogue.gameHasEnded) {
        blackOutScreen();
        startLevel(rogue.depthLevel, 1);
    }

    if (recordingLocation < saveFileLength) {

        progressBarInterval = max(1, saveFileLength / 100);
        previousRecordingLocation = -1; // unsigned
        clearDisplayBuffer(&dbuf);
        rectangularShading((COLS - 20) / 2, ROWS / 2, 20, 1, &black, INTERFACE_OPACITY, &dbuf);
        rogue.playbackFastForward = false;
        overlayDisplayBuffer(&dbuf);
        rogue.playbackFastForward = true;

        while (recordingLocation < saveFileLength
               && !rogue.gameHasEnded
               && !rogue.playbackOOS) {

            rogue.RNG = RNG_COSMETIC;
            nextBrogueEvent(&theEvent, false, true, false);
            rogue.RNG = RNG_SUBSTANTIVE;

            executeEvent(&theEvent);

            if (recordingLocation / progressBarInterval != previousRecordingLocation / progressBarInterval && !rogue.playbackOOS) {
                rogue.playbackFastForward = false; // so that pauseBrogue looks for inputs
                printProgressBar((COLS - 20) / 2, ROWS / 2, "[     Loading...   ]", recordingLocation, saveFileLength, &darkPurple, false);
                for (short eaten = 0; (!regret.pending || eaten < 20) && pauseBrogue(0, PAUSE_BEHAVIOR_DEFAULT); eaten++) { // pauseBrogue(0) is necessary to flush the display to the window in SDL, as well as look for inputs
                    rogue.creaturesWillFlashThisTurn = false; // prevent monster flashes from showing up on screen
                    nextBrogueEvent(&theEvent, true, false, true);
                    if (!regret.pending && (rogue.gameHasEnded || theEvent.eventType == KEYSTROKE && theEvent.param1 == ESCAPE_KEY)) {
                        loadingRun = false;
                        return false;
                    }
                }
                rogue.playbackFastForward = true;
                previousRecordingLocation = recordingLocation;
            }
        }
    }

    loadingRun = false;
    const boolean whole = !rogue.gameHasEnded && !rogue.playbackOOS;
    if (whole) {
        switchToPlaying();
        for (short i = 0; i < unfinishedCount; i++) { recordChar(RNG_CHECK); recordNumber(unfinished[i].number, unfinished[i].bytes); }
    }
    if (!regretRebuilt()) return false;
    if (whole) letheMarkSafe();
    return true;
}

// the following functions are used to create human-readable descriptions of playback files for debugging purposes

static void describeKeystroke(unsigned char key, char *description) {
    short i;
    long c;
    const long keyList[51] = {UP_KEY, DOWN_KEY, LEFT_KEY, RIGHT_KEY, UP_ARROW, LEFT_ARROW,
        DOWN_ARROW, RIGHT_ARROW, UPLEFT_KEY, UPRIGHT_KEY, DOWNLEFT_KEY, DOWNRIGHT_KEY,
        DESCEND_KEY, ASCEND_KEY, REST_KEY, AUTO_REST_KEY, SEARCH_KEY, INVENTORY_KEY,
        ACKNOWLEDGE_KEY, EQUIP_KEY, UNEQUIP_KEY, APPLY_KEY, THROW_KEY, RELABEL_KEY, DROP_KEY, CALL_KEY,
        //FIGHT_KEY, FIGHT_TO_DEATH_KEY,
        BROGUE_HELP_KEY, FEATS_KEY, DISCOVERIES_KEY, RETURN_KEY,
        EXPLORE_KEY, AUTOPLAY_KEY, SEED_KEY, EASY_MODE_KEY, ESCAPE_KEY,
        RETURN_KEY, DELETE_KEY, TAB_KEY, PERIOD_KEY, VIEW_RECORDING_KEY, NUMPAD_0,
        NUMPAD_1, NUMPAD_2, NUMPAD_3, NUMPAD_4, NUMPAD_5, NUMPAD_6, NUMPAD_7, NUMPAD_8,
        NUMPAD_9, UNKNOWN_KEY};
    const char descList[51][30] = {"up", "down", "left", "right", "up arrow", "left arrow",
        "down arrow", "right arrow", "upleft", "upright", "downleft", "downright",
        "descend", "ascend", "rest", "auto rest", "search", "inventory", "acknowledge",
        "equip", "unequip", "apply", "throw", "relabel", "drop", "call",
        //"fight", "fight to death",
        "help", "discoveries", "repeat travel", "explore", "autoplay", "seed",
        "easy mode", "escape", "return", "delete", "tab", "period", "open file",
        "numpad 0", "numpad 1", "numpad 2", "numpad 3", "numpad 4", "numpad 5", "numpad 6",
        "numpad 7", "numpad 8", "numpad 9", "unknown", "ERROR"};

    c = uncompressKeystroke(key);
    for (i=0; i < 50 && keyList[i] != c; i++);
    if (key >= 32 && key <= 126) {
        sprintf(description, "Key: %c\t(%s)", key, descList[i]);
    } else {
        sprintf(description, "Key: %i\t(%s)", key, descList[i]);
    }
}

static void appendModifierKeyDescription(char *description) {
    unsigned char c = recallChar();

    if (c & Fl(1)) {
        strcat(description, " + CRTL");
    }
    if (c & Fl(2)) {
        strcat(description, " + SHIFT");
    }
}

// Deprecated! Only used to parse recordings, a debugging feature.
static boolean selectFile(char *prompt, char *defaultName, char *suffix) {
    boolean retval;
    char newFilePath[BROGUE_FILENAME_MAX];

    retval = false;

    if (chooseFile(newFilePath, prompt, defaultName, suffix)) {
        if (openFile(newFilePath)) {
            retval = true;
        } else {
            confirmMessages();
            message("File not found.", 0);
            retval = false;
        }
    }
    return retval;
}

void parseFile(void) {
    FILE *descriptionFile;
    unsigned long oldFileLoc, oldRecLoc, oldLength, oldBufLoc, i, numTurns, numDepths, fileLength, startLoc;
    uint64_t seed;
    unsigned char c;
    char description[1000], versionString[500];
    short x, y;

    if (selectFile("Parse recording: ", "Recording.broguerec", "")) {

        oldFileLoc = saveFileIdx;
        oldRecLoc  = recordingLocation;
        oldBufLoc  = recordingBufferIdx;
        oldLength  = saveFileLength;

        saveFileIdx        = 0;
        recordingBufferIdx = 0;
        recordingLocation  = 0;
        saveFileLength     = 10000000; // hack so that the recalls don't freak out
        fillBufferFromFile();

        descriptionFile = fopen("Recording Description.txt", "w");

        for (i=0; i<16; i++) {
            versionString[i] = recallChar();
        }

        seed        = recallNumber(8);
        numTurns    = recallNumber(4);
        numDepths   = recallNumber(4);
        fileLength  = recallNumber(4);

        fprintf(descriptionFile, "Parsed file \"%s\":\n\tVersion: %s\n\tSeed: %lld\n\tNumber of turns: %lu\n\tNumber of depth changes: %lu\n\tFile length: %lu\n",
                currentFilePath,
                versionString,
                (unsigned long long)seed,
                numTurns,
                numDepths,
                fileLength);
        for (i=0; recordingLocation < fileLength; i++) {
            startLoc = recordingLocation;
            c = recallChar();
            if (c == END_OF_RECORDING) {
                fprintf(descriptionFile, "\nRecording ended prematurely at location %li.", recordingLocation);
                break;
            }
            switch (c) {
                case KEYSTROKE:
                    describeKeystroke(recallChar(), description);
                    appendModifierKeyDescription(description);
                    break;
                case MOUSE_UP:
                case MOUSE_DOWN:
                case MOUSE_ENTERED_CELL:
                    x = (short) recallChar();
                    y = (short) recallChar();
                    sprintf(description, "Mouse click: (%i, %i)", x, y);
                    appendModifierKeyDescription(description);
                    break;
                case RNG_CHECK:
                    sprintf(description, "\tRNG check: %i", (short) recallChar());
                    break;
                default:
                    sprintf(description, "UNKNOWN EVENT TYPE: %i", (short) c);
                    break;
            }
            fprintf(descriptionFile, "\nEvent %li, loc %li, length %li:%s\t%s", i, startLoc, recordingLocation - startLoc, (i < 10 ? " " : ""), description);
        }

        fclose(descriptionFile);

        saveFileIdx        = oldFileLoc;
        recordingLocation  = oldRecLoc;
        saveFileLength     = oldLength;
        recordingBufferIdx = oldBufLoc;
        message("File parsed.", 0);
    } else {
        confirmMessages();
    }
}

void RNGLog(char *message) {
#ifdef AUDIT_RNG
    fputs(message, RNGLogFile);
#endif
}
