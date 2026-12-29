/*
 *  wasm-tiles.c
 *  Builds the glyph atlas for the WebAssembly platform.
 *
 *  The scaling code is taken unchanged in substance from tiles.c (Brogue CE), with the SDL
 *  surfaces replaced by plain 8-bit buffers, so glyphs come out identical to the desktop game.
 *  Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <emscripten.h>
#include "platform.h"

#define PI  3.14159265358979323846
#define PNG_WIDTH    2048
#define PNG_HEIGHT   6728
#define TILE_WIDTH    128
#define TILE_HEIGHT   232
#define TILE_ROWS      29
#define TILE_COLS      16
#define TEXT_X_HEIGHT 100
#define TEXT_BASELINE  46
#define MAX_TILE_SIZE  64

// How each tile should be processed:
//  -  's' = stretch: tile stretches to fill the space
//  -  'f' = fit: preserve aspect ratio (but tile can stretch up to 20%)
//  -  't' = text: characters must line up vertically (max. stretch 40%)
//  -  '#' = symbols: other Unicode characters (max. stretch 40%)
static const char TileProcessing[TILE_ROWS][TILE_COLS+1] = {
    "ffffffffffffffff", "ffffffffffffffff", "#t##########t#t#", "tttttttttttt###t",
    "#ttttttttttttttt", "ttttttttttt#####", "#ttttttttttttttt", "ttttttttttt#####",
    "################", "###########fffff", "################", "################",
    "tttttttttttttttt", "ttttttt#tttttttt", "tttttttttttttttt", "ttttttt#tttttttt",
    "ffsfsfsffsssssss", "ssfsfsffffffffff", "fffffffffffffsff", "ffffffffffffffff",
    "fsssfffffffffffs", "fsffffffffffffff", "ffffssssffssffff", "ffffsfffffssssff",
    "sssfsssssfssssss", "sssfffsfssssssss", "sssfffffffffffff", "ffffsfffffffffff", "ffffffssssssssss"
};

typedef struct Surface { int w; uint8_t *pixels; } Surface;

static uint8_t *SourcePixels;                     // the source PNG, one byte per pixel
static int8_t tilePadding[TILE_ROWS][TILE_COLS];
static boolean tileEmpty[TILE_ROWS][TILE_COLS];
static int baseTileWidth = -1;
static int baseTileHeight = -1;

// Sub-pixel alignments precomputed by the desktop game (bin/assets/tiles.bin).
static const int8_t tileShifts[TILE_ROWS][TILE_COLS][2][MAX_TILE_SIZE][3] = {
#include "tiles-bin.inc"
};

/// Returns the numbers of black lines at the top and bottom of a given glyph in the source PNG.
///
/// For example, if the glyph has 30 black lines at the top and 40 at the bottom, the function
/// returns 30 (the least of the two).
///
/// In case the glyph is very small, the function never returns more than TILE_HEIGHT / 4.
/// This is to avoid drawing the glyph more than twice its size relative to other glyphs
/// when the window's aspect ratio is very large (super wide).
///
static int getPadding(int row, int column) {
    int padding;
    const uint8_t *pixels = SourcePixels;
    for (padding = 0; padding < TILE_HEIGHT / 4; padding++) {
        for (int x = 0; x < TILE_WIDTH; x++) {
            int y1 = padding;
            int y2 = TILE_HEIGHT - padding - 1;
            if (pixels[(x + column * TILE_WIDTH) + (y1 + row * TILE_HEIGHT) * PNG_WIDTH] ||
                pixels[(x + column * TILE_WIDTH) + (y2 + row * TILE_HEIGHT) * PNG_WIDTH])
            {
                return padding;
            }
        }
    }
    return padding;
}


/// Tells if a tile is completely empty (black) in the source PNG.
static boolean isTileEmpty(int row, int column) {
    const uint8_t *pixels = SourcePixels;
    for (int y = 0; y < TILE_HEIGHT; y++) {
        for (int x = 0; x < TILE_WIDTH; x++) {
            if (pixels[(x + column * TILE_WIDTH) + (y + row * TILE_HEIGHT) * PNG_WIDTH]) {
                return false;
            }
        }
    }
    return true;
}


/// Downscales a tile to the specified size.
///
/// The downscaling is performed in linear color space, rather than in gamma-compressed space which would cause
/// dimming (average of a black pixel and a white pixel should be 50% grey = 0.5 luminance = 187 sRGB, not 128).
/// To simplify the computation, we assume a gamma of 2.0.
///
/// The tile is logically split into 16 parts (sliced by 3 vertical lines and 3 horizontal ones), so that:
///
///  -  the four corners can be positioned to preserve the tile's aspect ratio,
///     possibly filling the blank spaces at the top and bottom;
///  -  the top, bottom, left, right, and center areas can be independently aligned
///     with output pixels to improve sharpness. This is achieved by adding pre-computed
///     sub-pixel shifts to the target coordinates as we map source pixels to target pixels.
///
/// Some tiles, like walls and doors, always stretch to fill the space regardless of aspect ratio.
/// Other tiles must preserve aspect ratio, but we allow up to 20% stretch for graphic tiles and
/// 40% for text tiles.
///
/// For text tiles (letters, digits, punctuation signs), the characters' x-height and baseline
/// (corresponding to the top and bottom of "x") are pixel-aligned regardless of outlines.
/// This ensures that all letters neatly line up without jumping up and down.
/// We also reduce perceived boldness by applying a custom brightness curve;
/// it makes the text more legible at the smaller sizes.
///
/// \param surface the target surface
/// \param tileWidth width (px) of tiles in the target surface
/// \param tileHeight height (px) of tiles in the target surface
/// \param row row (zero-based) on which the tile is located in both the source PNG and the target surface
/// \param column column (zero-based) in which the tile is located in both the source PNG and the target surface
/// \param optimizing pass true when optimizing tiles, else false
/// \return estimated amount of blur in the resulting tile (when optimizing)
///
static double downscaleTile(Surface *surface, int tileWidth, int tileHeight, int row, int column, boolean optimizing) {
    int8_t noShifts[3] = {0, 0, 0};
    int padding = tilePadding[row][column];         // how much blank spaces there is at the top and bottom of the source tile
    char processing = TileProcessing[row][column];  // how should this tile be processed?

    // Size of the area the glyph must fit into
    int fitWidth = max(1, baseTileWidth);
    int fitHeight = max(1, baseTileHeight);

    // Size of the downscaled glyph
    int glyphWidth, glyphHeight;

    // accumulator for pixel values (linear color space), encoded as
    // 0xCCCCCCCCSSSSSSSS where C is a counter and S is a sum of squares
    uint64_t *values = malloc(tileWidth * tileHeight * sizeof(uint64_t));
    memset(values, 0, tileWidth * tileHeight * sizeof(uint64_t));
    double blur = 0;

    // if the tile is empty, we can skip the downscaling
    if (tileEmpty[row][column]) goto downscaled;

    // decide how large we can draw the glyph
    if (processing == 's' || optimizing) {
        // stretch
        glyphWidth = fitWidth = tileWidth;
        glyphHeight = fitHeight = tileHeight;
    } else if (processing == 'f') {
        // fit
        int hi = fitHeight * TILE_HEIGHT / (TILE_HEIGHT - 2 * padding);
        int lo = max(1, min(fitHeight, round(1.2 * fitWidth * TILE_HEIGHT / TILE_WIDTH)));
        glyphHeight = max(lo, min(hi, round((double)fitWidth * TILE_HEIGHT / TILE_WIDTH)));
        glyphWidth = max(1, min(fitWidth, round(1.2 * glyphHeight * TILE_WIDTH / TILE_HEIGHT)));
    } else {
        // text
        glyphWidth = max(1, min(fitWidth, round(1.4 * fitHeight * TILE_WIDTH / TILE_HEIGHT)));
        glyphHeight = max(1, min(fitHeight, round(1.4 * fitWidth * TILE_HEIGHT / TILE_WIDTH)));
    }

    // map source pixels to target pixels...
    int scaledX[TILE_WIDTH], scaledY[TILE_HEIGHT];
    int stop0, stop1, stop2, stop3, stop4;
    double map0, map1, map2, map3, map4;
    int8_t *shifts;

    // ... horizontally:

    // horizontal coordinates on the source tile for the left border (stop0), 3 taps (stop1, 2, 3), and right border (stop4)
    stop0 = 0;
    stop1 = TILE_WIDTH / 5;   // 20%
    stop2 = TILE_WIDTH / 2;   // 50%
    stop3 = TILE_WIDTH * 4/5; // 80%
    stop4 = TILE_WIDTH;

    // corresponding coordinates on the target tile, taking into account centering and sub-pixel positioning
    shifts = (glyphWidth > MAX_TILE_SIZE || (row == 16 && column == 2) ? noShifts : tileShifts[row][column][0][glyphWidth - 1]);
    map0 = (fitWidth - glyphWidth + (shifts[0] + shifts[1] < 0 ? 1 : 0)) / 2;
    map1 = map0 + glyphWidth * (double)(stop1 - stop0) / (stop4 - stop0) + shifts[0] * 0.1;
    map2 = map0 + glyphWidth * (double)(stop2 - stop0) / (stop4 - stop0) + shifts[2] * 0.1;
    map3 = map0 + glyphWidth * (double)(stop3 - stop0) / (stop4 - stop0) + shifts[1] * 0.1;
    map4 = map0 + glyphWidth;

    // now we can interpolate the horizontal coordinates for all pixels
    for (int x = stop0; x < stop1; x++) scaledX[x] = map0 + (map1 - map0) * (x - stop0) / (stop1 - stop0);
    for (int x = stop1; x < stop2; x++) scaledX[x] = map1 + (map2 - map1) * (x - stop1) / (stop2 - stop1);
    for (int x = stop2; x < stop3; x++) scaledX[x] = map2 + (map3 - map2) * (x - stop2) / (stop3 - stop2);
    for (int x = stop3; x < stop4; x++) scaledX[x] = map3 + (map4 - map3) * (x - stop3) / (stop4 - stop3);

    // ... vertically:

    if (processing == 't') {
        // vertical coordinates on the source tile for the top edge (stop0), stem (stop1), "x" (stop2, stop3), and bottom edge (stop4)
        stop4 = TILE_HEIGHT;
        stop3 = stop4 - TEXT_BASELINE;
        stop2 = stop3 - TEXT_X_HEIGHT;
        stop1 = stop2 / 3;
        stop0 = 0;
    } else {
        // vertical coordinates on the source tile for the top edge (stop0), 3 taps (stop1, 2, 3), and bottom edge (stop4)
        stop0 = 0;
        stop1 = TILE_HEIGHT / 5;   // 20%
        stop2 = TILE_HEIGHT / 2;   // 50%
        stop3 = TILE_HEIGHT * 4/5; // 80%
        stop4 = TILE_HEIGHT;
    }

    // corresponding coordinates on the target tile, taking into account centering
    map0 = (fitHeight - glyphHeight) / 2;
    map1 = map0 + glyphHeight * (double)(stop1 - stop0) / (stop4 - stop0);
    map2 = map0 + glyphHeight * (double)(stop2 - stop0) / (stop4 - stop0);
    map3 = map0 + glyphHeight * (double)(stop3 - stop0) / (stop4 - stop0);
    map4 = map0 + glyphHeight;

    // for text tiles, we must exactly align stops #2 and #3 with output pixels
    if (processing == 't') {
        map3 += round(map2) - map2;
        map2 = round(map2);
        map3 = max(map2 + 1, round(map3));
        map1 = map0 + (map2 - map0) / 3;
    }

    // now add sub-pixel positioning (for text tiles, we have shifts[1] == shifts[2] == 0)
    shifts = (glyphHeight > MAX_TILE_SIZE || (row == 16 && column == 2) ? noShifts : tileShifts[row][column][1][glyphHeight - 1]);
    map1 += shifts[0] * 0.1;
    map2 += shifts[2] * 0.1;
    map3 += shifts[1] * 0.1;

    // finally we can interpolate the vertical coordinates for all pixels
    for (int y = 0; y < stop0; y++) scaledY[y] = -1; // not mapped (can happen with fitted tiles)
    for (int y = stop0; y < stop1; y++) scaledY[y] = map0 + (map1 - map0) * (y - stop0) / (stop1 - stop0);
    for (int y = stop1; y < stop2; y++) scaledY[y] = map1 + (map2 - map1) * (y - stop1) / (stop2 - stop1);
    for (int y = stop2; y < stop3; y++) scaledY[y] = map2 + (map3 - map2) * (y - stop2) / (stop3 - stop2);
    for (int y = stop3; y < stop4; y++) scaledY[y] = map3 + (map4 - map3) * (y - stop3) / (stop4 - stop3);
    for (int y = stop4; y < TILE_HEIGHT; y++) scaledY[y] = -1; // not mapped (can happen with fitted tiles)

    // downscale source tile to accumulator
    for (int y0 = 0; y0 < TILE_HEIGHT; y0++) {
        int y1 = scaledY[y0];
        if (y1 < 0 || y1 >= tileHeight) continue;
        uint64_t *dst = &values[y1 * tileWidth];
        const uint8_t *src = SourcePixels;
        src += (column * TILE_WIDTH) + (row * TILE_HEIGHT + y0) * PNG_WIDTH;
        for (int x0 = 0; x0 < TILE_WIDTH; x0++) {
            uint64_t value = src[x0];
            dst[scaledX[x0]] += (value * value) | 0x100000000U; // (gamma = 2.0, count = 1)
        }
        // interpolate skipped lines, if any
        if (y1 >= 2 && y0 >= 1 && scaledY[y0 - 1] == y1 - 2) {
            for (int x1 = 0; x1 < tileWidth; x1++) {
                dst[x1 - tileWidth] = dst[x1 - 2*tileWidth] + dst[x1];
            }
        }
    }
    downscaled:

    // convert accumulator to image transparency
    for (int y = 0; y < tileHeight; y++) {
        uint8_t *pixel = surface->pixels;
        pixel += (column * tileWidth) + (row * tileHeight + y) * surface->w;
        for (int x = 0; x < tileWidth; x++) {
            uint64_t value = values[y * tileWidth + x];

            // average light intensity (linear scale, 0 .. 255*255)
            value = ((value >> 32) ? (value & 0xffffffffU) / (value >> 32) : 0);

            // metric for "blurriness": black (0) and white (255*255) pixels count for 0, gray pixels for 1
            if (optimizing) blur += sin(PI/(255*255) * value);

            // make text look less bold, at the cost of accuracy
            if (processing == 't' || processing == '#') {
                value = (value < 255*255/2 ? value / 2 : value * 3/2 - 255*255/2);
            }

            // opacity (gamma-compressed, 0 .. 255)
            uint32_t alpha = (value == 0 ? 0 : value > 64770 ? 255 : round(sqrt(value)));

            *pixel++ = (uint8_t) alpha;
        }
    }

    free(values);
    return blur; // (used by the optimizer)
}



/// Returns the buffer JavaScript fills with the decoded PNG (one byte per pixel).
EMSCRIPTEN_KEEPALIVE uint8_t *wasmTileSource(void) {
    if (!SourcePixels) SourcePixels = malloc(PNG_WIDTH * PNG_HEIGHT);
    return SourcePixels;
}

/// Measures the tiles once the PNG is in place.
static void fillBox(int column, int row, int x0, int y0, int x1, int y1, int value) {
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) SourcePixels[column * TILE_WIDTH + x + (row * TILE_HEIGHT + y) * PNG_WIDTH] = value;
}

// The two pictures that the desktop game does not have, in empty places on its sheet: a chest, shut and open.
static void drawChests(void) {
    for (int c = 12; c <= 13; c++) {
        const int open = c == 13, top = open ? 124 : 112, on = 235;
        fillBox(c, 9, 8, top, 120, 184, on);                             // the box
        fillBox(c, 9, 17, top + 8, 111, 176, open ? 70 : 105);
        fillBox(c, 9, 30, top, 39, 184, on);                             // its bands
        fillBox(c, 9, 89, top, 98, 184, on);
        if (open) {
            fillBox(c, 9, 12, 62, 116, 112, on);                         // the lid, thrown back
            fillBox(c, 9, 21, 70, 107, 104, 40);
        } else {
            for (int y = 0; y < 40; y++) {                               // the lid, rounded
                const int in = 8 + (int) (22 * (1 - sqrt(1 - pow(1 - y / 40., 2))));
                fillBox(c, 9, in, 66 + y, 128 - in, 67 + y, y < 9 ? on : 150);
                fillBox(c, 9, in, 66 + y, in + 9, 67 + y, on);
                fillBox(c, 9, 119 - in, 66 + y, 128 - in, 67 + y, on);
                fillBox(c, 9, 30, 66 + y, 39, 67 + y, on);
                fillBox(c, 9, 89, 66 + y, 98, 67 + y, on);
            }
            fillBox(c, 9, 50, 98, 78, 138, 255);                         // the lock
            fillBox(c, 9, 60, 110, 68, 128, 0);
        }
    }
}

// A rope over a pulley, holding; and after it has burned, the stone that it held.
static void drawRopes(void) {
    for (int c = 14; c <= 15; c++) {
        for (int y = -30; y <= 30; y++) for (int x = -30; x <= 30; x++) {               // the wheel
            const double r = sqrt(x * x + y * y);
            if (r <= 30 && r > 20 || r < 7 || (r <= 20 && (abs(x) < 3 || abs(y) < 3))) fillBox(c, 9, 64 + x, 42 + y, 65 + x, 43 + y, 200);
        }
        for (int side = 0; side < 2; side++) {
            const int x = side ? 88 : 30, end = c == 14 ? 208 : side ? 128 : 78;
            for (int y = 42; y < end; y++) {                                            // strands
                const int turn = (y + side * 5) % 14;
                fillBox(c, 9, x, y, x + 10, y + 1, 235);
                fillBox(c, 9, x + turn * 10 / 14, y, x + turn * 10 / 14 + 2, y + 1, 90);
            }
        }
        if (c == 14) { fillBox(c, 9, 22, 150, 48, 170, 255); fillBox(c, 9, 18, 170, 52, 178, 160); }     // the knot
        else { fillBox(c, 9, 68, 128, 118, 200, 235); fillBox(c, 9, 76, 136, 110, 192, 130); fillBox(c, 9, 26, 78, 32, 88, 150); fillBox(c, 9, 36, 78, 40, 84, 110); }
    }
}

// A cloak, hanging: hood, shoulders, and folds down to an uneven hem.
static void drawCloak(void) {
    for (int y = 44; y < 200; y++) for (int x = 6; x < 122; x++) {
        const double dx = x + .5 - 64, hood = pow(dx / 25, 2) + pow((y - 72) / 28., 2), face = pow(dx / 14, 2) + pow((y - 76) / 19., 2);
        const double half = y < 84 ? 0 : 24 + 30 * pow((y - 84) / 104., .62), hem = 186 + 5 * sin(dx * .23) + 3 * sin(dx * .61);
        int v = 0;
        if (y >= 84 && fabs(dx) < half && y < hem) {
            const double fold = dx / half * 5.2;                        // folds fan out from the clasp
            v = 150 + (int) (75 * sin(fold * PI));
            if (half - fabs(dx) < 7 || hem - y < 7) v = 240;
            if (fabs(dx) < 3 + (y - 100) * .06 && y > 100) v = 35;      // where it falls open
        }
        if (hood < 1) v = hood > .72 ? 240 : 170;
        if (face < 1 && y < 100) v = 25;
        if (pow(dx, 2) + pow(y - 100, 2) < 50) v = 255;                 // the clasp
        if (v) fillBox(11, 9, x, y, x + 1, y + 1, v);
    }
}

EMSCRIPTEN_KEEPALIVE void wasmTilesReady(void) {
    drawCloak();
    drawChests();
    drawRopes();
    for (int row = 0; row < TILE_ROWS; row++) {
        for (int column = 0; column < TILE_COLS; column++) {
            tileEmpty[row][column] = isTileEmpty(row, column);
            tilePadding[row][column] = (TileProcessing[row][column] == 'f' ? getPadding(row, column) : 0);
        }
    }
}

/// Renders every glyph at the given size into a 16 x 24 atlas of 8-bit coverage values.
EMSCRIPTEN_KEEPALIVE uint8_t *wasmBuildAtlas(int width, int height) {
    static uint8_t *atlas = NULL;
    baseTileWidth = width;
    baseTileHeight = height;
    free(atlas);
    atlas = calloc(width * TILE_COLS, height * TILE_ROWS);
    Surface surface = { width * TILE_COLS, atlas };
    for (int row = 0; row < TILE_ROWS; row++) {
        for (int column = 0; column < TILE_COLS; column++) {
            downscaleTile(&surface, width, height, row, column, false);
        }
    }
    return atlas;
}
