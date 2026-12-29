/*
 *  Beyond.c
 *  The river, the five levels past it, what lives there, what you came for, and the way home. See ENDGAME.md.
 *  Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
 */
#include "Rogue.h"
#include "GlobalsBase.h"
#include "Globals.h"
#include "Lethe.h"

beyondState by;

#define SHUNNED (T_PATHING_BLOCKER | T_CAUSES_DAMAGE)
#define FULL_MEMORY 3000
#define SPRING_GIVES 800
#define IN_THE_REALM (rogue.depthLevel > RIVER)
#define AT(p, layer) (pmapAt(p)->layers[layer])
#define ALL_CELLS for (short x = 1; x < DCOLS - 1; x++) for (short y = 1; y < DROWS - 1; y++)
#define EACH(m) for (creatureIterator it_ = iterateCreatures(monsters); hasNextCreature(it_);) for (creature *m = nextCreature(&it_), *once_ = m; once_; once_ = NULL)
#define HIS (by.who ? "wife" : "child")
#define SHE (by.who ? "she" : "the child")
#define HER (by.who ? "her" : "the child's")

boolean beyondHere(void) { return gameVariant == VARIANT_BROGUE && rogue.depthLevel >= RIVER; }

void beyondNewGame(void) {
    memset(&by, 0, sizeof(by));
    by.memory = FULL_MEMORY;
    by.who = (rogue.seed ^ rogue.seed >> 17) & 1;
}

static void tell(const char *text) { messageWithColor((char *) text, &tellingColor, 0); }

/* ---------- Digging ---------- */

static boolean open(short x, short y) { return coordinatesAreInMap(x, y) && !cellHasTerrainFlag((pos){ x, y }, T_OBSTRUCTS_PASSABILITY); }

static short openAround(short x, short y) {
    short n = 0;
    for (short d = 0; d < 8; d++) n += open(x + nbDirs[d][0], y + nbDirs[d][1]);
    return n;
}

static void cave(short wall, short ground) {
    static char g[DCOLS][DROWS], next[DCOLS][DROWS];
    static pos queue[DCOLS * DROWS];
    for (short tries = 0; tries < 200; tries++) {
        for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) g[x][y] = x > 1 && y > 1 && x < DCOLS - 2 && y < DROWS - 2 && rand_percent(56);
        for (short round = 0; round < 5; round++) {
            memset(next, 0, sizeof(next));
            for (short x = 2; x < DCOLS - 2; x++) for (short y = 2; y < DROWS - 2; y++) {
                short n = 0;
                for (short d = 0; d < 8; d++) n += g[x + nbDirs[d][0]][y + nbDirs[d][1]] != 0;
                next[x][y] = n >= 5 || (g[x][y] && n >= 4);
            }
            memcpy(g, next, sizeof(g));
        }
        short best = 0, bestMark = 0, mark = 1;
        for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) {
            if (g[x][y] != 1) continue;
            mark++;
            short head = 0, tail = 0;
            queue[tail++] = (pos){ x, y }; g[x][y] = mark;
            while (head < tail) {
                const pos p = queue[head++];
                for (short d = 0; d < 4; d++) {
                    const short a = p.x + nbDirs[d][0], b = p.y + nbDirs[d][1];
                    if (g[a][b] == 1) { g[a][b] = mark; queue[tail++] = (pos){ a, b }; }
                }
            }
            if (tail > best) { best = tail; bestMark = mark; }
            if (mark > 120) break;
        }
        if (best < 720 && tries < 190) continue;
        for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) {
            const boolean in = g[x][y] == bestMark;
            pmap[x][y].layers[DUNGEON] = in ? ground : wall;
            if (!in) pmap[x][y].flags |= IMPREGNABLE;
        }
        return;
    }
}

// A place in the wall with one way in, as stairs have it.
static boolean niche(short x, short y) {
    if (x < 2 || y < 2 || x > DCOLS - 3 || y > DROWS - 3 || open(x, y)) return false;
    short ways = 0, way = 0;
    for (short d = 0; d < 4; d++) if (open(x + nbDirs[d][0], y + nbDirs[d][1])) { ways++; way = d; }
    if (ways != 1) return false;
    const short dx = nbDirs[way][0], dy = nbDirs[way][1];
    if (open(x - dx + dy, y - dy + dx) || open(x - dx - dy, y - dy - dx)) return false;
    return openAround(x + dx, y + dy) >= 4;
}

static pos aNiche(const pos *from, short least) {       // at least so far from there, or as far as there is
    short **far = allocGrid();
    pos found = INVALID_POS;
    fillGrid(far, 0);
    if (from) calculateDistances(far, from->x, from->y, SHUNNED, NULL, true, false);
    for (; least >= 0 && !isPosInMap(found); least -= 8) {
        short count = 0;
        ALL_CELLS {
            if (!niche(x, y)) continue;
            short away = 30000;
            for (short d = 0; d < 4; d++) if (open(x + nbDirs[d][0], y + nbDirs[d][1])) away = far[x + nbDirs[d][0]][y + nbDirs[d][1]];
            if (from && (away >= 30000 || away < least)) continue;
            if (rand_range(0, count++) == 0) found = (pos){ x, y };
        }
    }
    freeGrid(far);
    return found;
}

static pos mouth(pos stairs) { for (short d = 0; d < 4; d++) { const pos p = posNeighborInDirection(stairs, d); if (isPosInMap(p) && open(p.x, p.y)) return p; } return stairs; }

static boolean clear(pos p) { return open(p.x, p.y) && !AT(p, LIQUID) && !AT(p, SURFACE) && !(pmapAt(p)->flags & (HAS_STAIRS | HAS_MONSTER | HAS_PLAYER | HAS_ITEM)); }

static pos somewhere(short fromUp, short around) {      // open ground, not too near the way in
    pos found = INVALID_POS;
    short count = 0;
    ALL_CELLS {
        const pos p = { x, y };
        if (clear(p) && openAround(x, y) >= around && distanceBetween(p, by.in) >= fromUp && !cellHasTerrainFlag(p, SHUNNED) && rand_range(0, count++) == 0) found = p;
    }
    return found;
}

static boolean stillWhole(void) {                       // the way down and every dry corner can be reached
    short **far = allocGrid();
    fillGrid(far, 0);
    calculateDistances(far, by.in.x, by.in.y, SHUNNED, NULL, true, false);
    const pos out = mouth(by.down);
    short lost = 0;
    ALL_CELLS if (open(x, y) && !cellHasTerrainFlag((pos){ x, y }, SHUNNED) && far[x][y] >= 30000) lost++;
    const boolean ok = far[out.x][out.y] < 30000 && lost == 0;
    freeGrid(far);
    return ok;
}

static void patch(short tile, short layer, short size, boolean whole) {
    static pos list[400];
    const pos start = somewhere(4, 5);
    if (!isPosInMap(start)) return;
    short n = 0, old[400];
    list[n++] = start; old[0] = AT(start, layer); pmapAt(start)->layers[layer] = tile;
    for (short tries = 0; n < min(size, 400) && tries < size * 12; tries++) {
        const pos from = list[rand_range(0, n - 1)], p = posNeighborInDirection(from, rand_range(0, 3));
        if (!isPosInMap(p) || !clear(p) || AT(p, layer) == tile || distanceBetween(p, by.in) < 3 || distanceBetween(p, by.down) < 3) continue;
        list[n] = p; old[n++] = AT(p, layer); pmapAt(p)->layers[layer] = tile;
    }
    if (whole && !stillWhole()) for (short i = 0; i < n; i++) pmapAt(list[i])->layers[layer] = old[i];
}

static void single(short tile, short layer, short many, short fromUp) {
    while (many-- > 0) { const pos p = somewhere(fromUp, 8); if (isPosInMap(p)) pmapAt(p)->layers[layer] = tile; }
}

static void digRiver(void) {
    for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) { pmap[x][y].layers[DUNGEON] = B_BANKWALL; pmap[x][y].flags |= IMPREGNABLE; }
    short top = 6, water = 15;
    for (short x = 2; x < DCOLS - 2; x++) {
        top = clamp(top + rand_range(-1, 1), 4, 9);
        water = clamp(water + rand_range(-1, 1), 13, 16);
        for (short y = top; y < DROWS - 1; y++) {
            pmap[x][y].layers[DUNGEON] = B_SHORE; pmap[x][y].flags &= ~IMPREGNABLE;
            if (y >= water) pmap[x][y].layers[LIQUID] = y >= water + 3 ? B_LETHE_DEEP : rand_percent(8) ? B_SLEEPER : B_LETHE;
        }
    }
    const short jx = rand_range(24, DCOLS - 25);
    for (short x = jx - 1; x <= jx + 1; x++) for (short y = 12; y <= 21; y++) { pmap[x][y].layers[DUNGEON] = B_JETTY; pmap[x][y].layers[LIQUID] = NOTHING; }
    by.down = (pos){ jx, 22 };
    pmapAt(by.down)->layers[DUNGEON] = B_BOAT_DOWN; pmapAt(by.down)->layers[LIQUID] = NOTHING;
    pos up = INVALID_POS;
    short count = 0;
    for (short x = 3; x < DCOLS - 3; x++) for (short y = 3; y < 11; y++) if (niche(x, y) && abs(x - jx) > 14 && rand_range(0, count++) == 0) up = (pos){ x, y };
    if (!isPosInMap(up)) up = aNiche(NULL, 0);
    by.up = up;
    pmapAt(up)->layers[DUNGEON] = UP_STAIRS;
    by.in = mouth(up);
    single(B_STONE, DUNGEON, 14, 4);
}

// The house, the garden and the field, and what is under them.
static const char *const home[15] = {
    "RRRRRRRRRRRRRRRRRRRRRRRRR", "RRRhhhhhhhhhhhhmmmmmgRRRR", "RRhhhhhhhhhhhhmMmmmmgggRR", "RRfffffffffffGffffffffgRR", "RggTgggggggggpggggdgggggR",
    "RgggggdgWWIWWWIWWgggaTggR", "RgTgggggWHkooooBWgggggggR", "RggggggdWoooooooWgsgggggR", "RgdgLgggIootooooIgggdgggR", "RgggLgggWoooooqcWggggggTR",
    "RggggggdWWWWDWWWWgdgggggR", "RgTggnggdnbgpggggggwggggR", "RRgggdgnggggppggggggggdRR", "RRRfffffffffffGffffffRRRR", "RRRRRRRRRRRRRREEERRRRRRRR" };
#define HX 27
#define HY 7
static pos homeAt(short x, short y) { return (pos){ HX + x, HY + y }; }
#define SWING_SPOT homeAt(19, 7)
#define TABLE_SPOT homeAt(12, 8)

static void digHome(void) {
    for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) { pmap[x][y].layers[DUNGEON] = B_RIBWALL; pmap[x][y].flags |= IMPREGNABLE; }
    for (short y = 0; y < 15; y++) for (short x = 0; x < 25; x++) {
        const char c = home[y][x];
        if (c == 'R' || c == 'E') continue;
        const pos p = homeAt(x, y);
        short d = B_GRASS, s = NOTHING;
        switch (c) {
            case 'd': d = B_DAISY; break;       case 'h': d = B_HAY; break;         case 'm': d = B_MOWN; break;        case 'M': d = B_MOWN; s = B_MOWER; break;
            case 'f': d = B_FENCE; break;       case 'G': d = B_GATE; break;        case 'p': d = B_PATH; break;        case 'W': d = B_HWALL; break;
            case 'I': d = B_WINDOW; break;      case 'D': d = B_HDOOR; break;       case 'o': d = B_PLANK; break;       case 'T': d = B_APPLE; break;
            case 'H': d = B_HEARTH; break;      case 'k': d = B_PLANK; s = B_CAT; break;    case 'B': d = B_BED; break; case 'c': d = B_COT; break;
            case 't': d = B_TABLE; break;       case 'q': d = B_HORSE; break;       case 'L': d = B_WASHING; break;     case 's': d = B_SWING; break;
            case 'w': d = B_WELLHOUSE; break;   case 'n': s = B_HEN; break;         case 'a': s = B_GOAT; break;        case 'b': s = B_DOG; break;
        }
        pmapAt(p)->layers[DUNGEON] = d; pmapAt(p)->layers[SURFACE] = s;
    }
    by.up = homeAt(14, 14);
    by.down = INVALID_POS;
    pmapAt(by.up)->layers[DUNGEON] = B_DOOR_HOME;
    by.in = homeAt(14, 13);
}

void beyondDig(void) {
    const short depth = rogue.depthLevel;
    if (depth == RIVER) digRiver();
    else if (depth >= HOME) digHome();
    else {
        static const short walls[] = { B_ROOTWALL, B_ICEWALL, B_BASALT, B_SKULLWALL }, grounds[] = { B_EARTH, B_FROST, B_ASH, B_MUDSHORE };
        const short k = depth - RIVER - 1;
        cave(walls[k], grounds[k]);
        by.up = aNiche(NULL, 0);
        pmapAt(by.up)->layers[DUNGEON] = depth == RIVER + 1 ? B_BOAT_UP : B_WELL_UP;
        by.in = mouth(by.up);
        if (depth == RIVER + 1) for (short d = 0; d < 8; d++) { const pos p = posNeighborInDirection(by.up, d); if (isPosInMap(p) && !open(p.x, p.y)) pmapAt(p)->layers[DUNGEON] = B_LETHE_DEEP; }
        by.down = aNiche(&by.in, 62);
        pmapAt(by.down)->layers[DUNGEON] = B_WELL_DOWN;
        switch (k) {
            case 0:
                for (short i = 0; i < 7; i++) patch(B_MIRE, LIQUID, rand_range(14, 34), false);
                for (short i = 0; i < 16; i++) patch(B_ASPHODEL, SURFACE, rand_range(6, 22), false);
                single(B_POPLAR, DUNGEON, 16, 3);
                break;
            case 1:
                for (short i = 0; i < 14; i++) patch(B_ICE, DUNGEON, rand_range(16, 46), false);
                { short n = 12; ALL_CELLS if (pmap[x][y].layers[DUNGEON] == B_ICE && n && rand_percent(5)) { pmap[x][y].layers[DUNGEON] = B_WAIL; n--; } }
                break;
            case 2:
                for (short i = 0; i < 16; i++) patch(B_COLDFIRE, SURFACE, rand_range(3, 8), true);
                break;
            default:
                for (short i = 0; i < 22; i++) patch(B_STYX, LIQUID, rand_range(20, 70), true);
                break;
        }
        single(B_SPRING, DUNGEON, 1, 20);
        single(by.who ? B_RIBBON : B_TOY, SURFACE, k % 2 ? 0 : 1, 15);
        if (!stillWhole()) ALL_CELLS if (pmap[x][y].layers[DUNGEON] == B_POPLAR) pmap[x][y].layers[DUNGEON] = B_EARTH;
    }
    for (short x = 0; x < DCOLS; x++) for (short y = 0; y < DROWS; y++) if (open(x, y)) pmap[x][y].flags &= ~IMPREGNABLE;
}

pos beyondStairsPlaced(void) {
    const short n = rogue.depthLevel - 1;
    levels[n].upStairsLoc = rogue.upLoc = by.up;
    pmapAt(by.up)->flags |= HAS_STAIRS;
    if (isPosInMap(by.down)) {
        levels[n].downStairsLoc = rogue.downLoc = by.down;
        pmapAt(by.down)->flags |= HAS_STAIRS;
        if (!levels[n + 1].visited) levels[n + 1].upStairsLoc = by.down;
    } else levels[n].downStairsLoc = rogue.downLoc = (pos){ 0, 0 };
    return by.up;
}

/* ---------- What is there ---------- */

static creature *put(short kind, pos where, short state) {
    creature *m = generateMonster(kind, false, false);
    m->loc = where;
    m->creatureState = state;
    m->depth = rogue.depthLevel;
    pmapAt(where)->flags |= HAS_MONSTER;
    chooseNewWanderDestination(m);
    if (canSeeMonster(m)) refreshDungeonCell(where);
    return m;
}

static short count(short kind) { short n = 0; EACH(m) if (m->info.monsterID == kind) n++; return n; }

static pos beside(pos where, short least) {
    pos p;
    if (!getQualifyingLocNear(&p, where, least == 0, 0, SHUNNED, HAS_PLAYER | HAS_MONSTER | HAS_STAIRS, true, false)) p = INVALID_POS;
    return p;
}

static void group(short kind, short many, pos where, short state) {
    creature *leader = NULL;
    while (many-- > 0) {
        const pos p = beside(where, 0);
        if (!isPosInMap(p)) return;
        creature *m = put(kind, p, state);
        if (!leader) leader = m; else { m->leader = leader; m->bookkeepingFlags |= MB_FOLLOWER; leader->bookkeepingFlags |= MB_LEADER; }
    }
}

static void disguise(creature *m) {
    m->bookkeepingFlags |= MB_CAPTIVE;
    m->creatureState = MONSTER_WANDERING;
    strcpy(m->info.monsterName, "woman in chains");
}

static void eidolon(pos where, short state) {
    creature *m = put(MK_EIDOLON, where, state);
    m->info.maxHP = m->currentHP = max(50, player.info.maxHP);
    m->info.defense = clamp(player.info.defense, 30, 120);
    if (rogue.weapon) {
        const short plus = 100 + 6 * clamp(rogue.weapon->enchant1, -3, 14);
        m->info.damage = (randomRange){ max(4, rogue.weapon->damage.lowerBound * plus / 100), clamp(rogue.weapon->damage.upperBound * plus / 100, 8, 34), 2 };
        if (rogue.weapon->flags & ITEM_ATTACKS_QUICKLY) m->attackSpeed = m->info.attackSpeed = 50;
        if (rogue.weapon->flags & ITEM_ATTACKS_STAGGER) m->attackSpeed = m->info.attackSpeed = 200;
    }
}

static void phobetor(pos where) {
    creature *m = put(MK_PHOBETOR, where, MONSTER_WANDERING);
    by.phobetor = true;
    if (!by.fear) return;
    const creatureType *was = &monsterCatalog[by.fear];
    m->info.displayChar = was->displayChar;
    snprintf(m->info.monsterName, sizeof(m->info.monsterName), "Phobetor, as %s%s", isVowelish((char *) was->monsterName) ? "an " : "a ", was->monsterName);
    m->info.damage = (randomRange){ clamp(was->damage.lowerBound * 2, 12, 20), clamp(was->damage.upperBound * 2, 20, 32), 3 };
    m->info.abilityFlags = was->abilityFlags & (MA_POISONS | MA_SEIZES | MA_CAUSES_WEAKNESS | MA_HIT_DEGRADE_ARMOR | MA_ATTACKS_ALL_ADJACENT | MA_HIT_BURN | MA_TRANSFERENCE);
    m->movementSpeed = m->info.movementSpeed = max(50, was->movementSpeed);
}

static void somebody(pos where, short state) {          // whoever this level would send
    const short depth = min(rogue.depthLevel, HOME - 1);
    if (rand_percent(38)) {                             // the original's own, and never more than that
        static const short who[4][4] = { { MK_PHANTOM, MK_GOLEM, MK_PHANTOM, MK_REVENANT }, { MK_REVENANT, MK_PHANTOM, MK_GOLEM, MK_GOLEM }, { MK_GOLEM, MK_PHANTOM, MK_TENTACLE_HORROR, MK_REVENANT }, { MK_TENTACLE_HORROR, MK_PHANTOM, MK_GOLEM, MK_DRAGON } };
        const short kind = who[clamp(depth - RIVER - 1, 0, 3)][rand_range(0, 3)];
        if ((kind == MK_DRAGON || kind == MK_REVENANT) && count(kind)) { put(MK_GOLEM, where, state); return; }
        put(kind, where, state);
        return;
    }
    switch (rand_range(0, 9)) {
        case 0: case 1: case 2: group(MK_SHADE, rand_range(3, 4 + (depth > RIVER + 2)), where, state); break;
        case 3: case 4: put(MK_LAMPAD, where, state); if (depth > RIVER + 1) group(MK_SHADE, 2, where, state); break;
        case 5: case 6: put(MK_EURYNOMOS, where, state); break;
        case 7: case 8: { creature *m = put(MK_EMPUSA, where, state); if (rand_percent(60) && rogue.depthLevel > RIVER) disguise(m); break; }
        default: if (depth > RIVER + 1 && !count(MK_EIDOLON)) eidolon(where, state); else group(MK_SHADE, 3, where, state); break;
    }
}

static void lay(unsigned short category, short kind, short plus) {      // plus: about how good
    item *it = generateItem(category, kind);
    while (plus && it->quiverNumber) { deleteItem(it); it = generateItem(category, kind); }
    if (plus && (it->category & (WEAPON | ARMOR | RING))) {
        const boolean bad = !(it->category & RING && it->kind == RING_KNOWLEDGE) && rand_percent(20);
        const short many = it->category & RING ? NUMBER_RING_KINDS : it->category & WEAPON ? NUMBER_GOOD_WEAPON_ENCHANT_KINDS : NUMBER_GOOD_ARMOR_ENCHANT_KINDS;
        if ((it->flags & ITEM_RUNIC) && (it->enchant2 >= many) != bad) { it->flags &= ~(ITEM_RUNIC | ITEM_RUNIC_HINTED); it->enchant2 = 0; }
        it->flags &= ~ITEM_CURSED;
        if (it->category & RING) it->enchant1 = bad ? -rand_range(1, 3) : it->kind == RING_KNOWLEDGE ? 1 : it->kind == RING_MIGHT ? rand_range(2, 3) : rand_range(4, 6);
        else it->enchant1 = bad ? -rand_range(3, 6) : plus + rand_range(0, 1);
        if (bad) { it->flags |= ITEM_CURSED; it->minor = 0; } else gearRune(it);
        gearLook(it);
    }
    const pos p = somewhere(10, 3);
    if (isPosInMap(p)) placeItemAt(it, p); else deleteItem(it);
}

// On the near bank: what three of those who came this far left on the shore. Take one.
static void heroes(void) {
    pos at[3];
    short room = 0, n = 0, which[3];
    ALL_CELLS room = max(room, pmap[x][y].machineNumber);
    const pos boat = mouth(rogue.downLoc);
    for (short i = 0; i < 3; i++) {
        long best = 0;
        at[i] = INVALID_POS;
        ALL_CELLS {
            const pos p = { x, y };
            if (!clear(p) || openAround(x, y) < 8 || pmap[x][y].machineNumber || cellHasTerrainFlag(p, SHUNNED) || distanceBetween(p, boat) < 3) continue;
            boolean apart = true;
            for (short k = 0; k < i; k++) if (distanceBetween(p, at[k]) < 2) apart = false;
            if (!apart) continue;
            long score = 100000L - 100L * distanceBetween(p, boat);
            for (short k = 0; k < i; k++) score -= 60L * distanceBetween(p, at[k]);
            if (score > best) { best = score; at[i] = p; }
        }
        if (!isPosInMap(at[i])) return;
    }
    for (short tries = 0; n < 3 && tries < 200; tries++) {
        const short w = rand_range(L_CHIRON, L_HEADSMAN);
        boolean had = false;
        for (short k = 0; k < n; k++) had |= which[k] == w;
        for (short d = 0; d < 50 && tries < 100; d++) had |= lg.plan[d] == w;
        if (!had) which[n++] = w;
    }
    for (short i = 0; i < n; i++) {
        item *it = legendItem(which[i]);
        it->originDepth = rogue.depthLevel;
        it->flags |= ITEM_IS_KEY | ITEM_PLAYER_AVOIDS;
        it->keyLoc[0].loc = at[i];
        it->keyLoc[0].disposableHere = false;
        pmapAt(at[i])->layers[DUNGEON] = ALTAR_CAGE_OPEN;
        pmapAt(at[i])->layers[SURFACE] = NOTHING;
        pmapAt(at[i])->machineNumber = room + 1;
        pmapAt(at[i])->flags |= IS_IN_MACHINE;
        placeItemAt(it, at[i]);
    }
}

void beyondPopulate(void) {
    const short depth = rogue.depthLevel;
    if (depth == RIVER) heroes();
    if (depth == RIVER || depth >= HOME) return;
    lay(SCROLL, SCROLL_ENCHANTING, 0);
    lay(SCROLL, SCROLL_ENCHANTING, 0);
    if (depth == RIVER + 2 || depth == HOME - 1) lay(POTION, POTION_LIFE, 0);
    lay(WEAPON, -1, 4 + depth - RIVER);
    lay(ARMOR, -1, 4 + depth - RIVER);
    lay(rand_percent(50) ? RING : STAFF, -1, 1);
    for (short i = 0; i < 4; i++) lay(rand_percent(50) ? POTION : rand_percent(75) ? SCROLL : WAND, -1, 0);
    if (depth == RIVER + 1) {
        const pos p = beside(posNeighborInDirection(by.in, 0), 0);
        pos q = INVALID_POS;
        short n = 0;
        ALL_CELLS { const pos c = { x, y }; const short d = distanceBetween(c, by.in); if (d >= 3 && d <= 5 && clear(c) && openAround(x, y) >= 6 && rand_range(0, n++) == 0) q = c; }
        by.cerberus = put(MK_CERBERUS, isPosInMap(q) ? q : p, MONSTER_SLEEPING);
        by.cerb = CERB_LETS_IN;
    }
    for (short i = 0; i < 6 + (depth - RIVER - 1); i++) { const pos p = somewhere(16, 3); if (isPosInMap(p)) somebody(p, rand_percent(55) ? MONSTER_SLEEPING : MONSTER_WANDERING); }
    if (depth == HOME - 1) {
        short n = 0; pos p = INVALID_POS;
        ALL_CELLS if (pmap[x][y].layers[LIQUID] == B_STYX && !(pmap[x][y].flags & HAS_MONSTER) && rand_range(0, n++) == 0) p = (pos){ x, y };
        if (n > 60) put(MK_KRAKEN, p, MONSTER_WANDERING);
    }
    if (!by.phobetor && depth >= HOME - 2 && rand_percent(depth == HOME - 1 ? 60 : 40)) { const pos p = somewhere(20, 3); if (isPosInMap(p)) phobetor(p); }
}

boolean beyondWander(void) {                            // true if it was up to us
    if (!beyondHere()) return false;
    if (rogue.depthLevel == RIVER || rogue.depthLevel >= HOME) return true;
    short n = 0, x, y;
    EACH(m) n++;
    if (n < 24 && getRandomMonsterSpawnLocation(&x, &y)) somebody((pos){ x, y }, MONSTER_WANDERING);
    return true;
}

/* ---------- Who is no enemy ---------- */

boolean beyondPeace(const creature *a, const creature *b) {
    if (!a || !b) return false;
    if (a == by.loved || b == by.loved || a == by.thanatos || b == by.thanatos) return true;
    return by.cerberus && by.cerb == CERB_LETS_IN && (a == by.cerberus || b == by.cerberus);
}

boolean beyondTruth(pos loc) {                          // still water shows what a thing really is
    if (rogue.depthLevel != HOME - 1) return false;
    for (short d = 0; d < 8; d++) { const pos p = posNeighborInDirection(loc, d); if (isPosInMap(p) && AT(p, LIQUID) == B_STYX) return true; }
    return AT(loc, LIQUID) == B_STYX;
}

void beyondGone(const creature *monst) {
    if (monst == by.loved) by.loved = NULL;
    if (monst == by.thanatos) by.thanatos = NULL;
    if (monst == by.cerberus) by.cerberus = NULL;
    if (monst == by.giant) by.giant = NULL;
}

boolean beyondFreed(creature *monst) {                  // that was no captive
    if (monst->info.monsterID != MK_EMPUSA) return false;
    monst->bookkeepingFlags &= ~MB_CAPTIVE;
    strcpy(monst->info.monsterName, monsterCatalog[MK_EMPUSA].monsterName);
    monst->creatureState = MONSTER_TRACKING_SCENT;
    monst->ticksUntilTurn = 50;
    messageWithColor("the chains were never locked. She laughs, and stands up, and one of her feet rings on the ground like a bell.", &badMessageColor, 0);
    remember(6, "helped a woman out of her chains on depth %i, and should have looked at her feet", rogue.depthLevel);
    return true;
}

boolean beyondStory(char *buf, const creature *monst) {
    if (monst == by.loved) {
        strcpy(buf, by.who ? "Your wife. She is looking at you as if she were trying to remember a word." : "Your child. There is a scratch on one knee, and you remember how it got there.");
        if (by.taken) strcat(buf, by.who ? " Her hand is cold, but it is holding on." : " The hand in yours is small, and very cold, and it is holding on.");
        return true;
    }
    if (monst->info.monsterID == MK_EMPUSA && (monst->bookkeepingFlags & MB_CAPTIVE)) {
        strcpy(buf, beyondTruth(monst->loc) ? "In the still water she has hair like a fire, and teeth." : "A woman in chains. She says that they left her here, and that you have a kind face. One of her feet is bronze.");
        return true;
    }
    if (monst == by.cerberus) {
        strcpy(buf, by.cerb == CERB_LETS_IN ? "Three heads, one body, and one job. He lets anybody in. He has not said anything about out." : by.cerb == CERB_EATS ? "He is eating everything you had, and all three of him are busy." : "Three heads, one body, and one job. There is nothing left between you and it.");
        return true;
    }
    return false;
}

/* ---------- Forgetting ---------- */

static const short stages[] = { 2100, 1500, 1000, 540, 210 };

static short stage(void) { short s = 0; while (s < 5 && by.memory <= stages[s]) s++; return s; }

static const char *const hints[6][4] = {
    { "", "", "", "" },
    { "Wait. Why did we come down here?", "you had something in your hand a moment ago. No. You did not.", "what is that smell? It reminds you of a kitchen.", "you have been here before. You are nearly sure that you have not." },
    { "what is this place? You knew a moment ago.", "somebody told you not to come here. Who was it?", "there was a road, and a gate that stuck.", "you count your fingers, to have something to count." },
    { "there was somebody waiting for you. There was a house.", "you try to think of your mother's face, and it is just a face.", "the names of things are going. This is a, a. You hold it by the handle.", "somebody used to sing in the next room." },
    { "I can't remember my name.", "you try to say your name. Nothing comes.", "it would be so easy to sit down.", "the others by the water look peaceful." },
    { "whose hands are these?", "you need to cross the... You need to...", "somebody is walking. It may be you.", "it does not hurt. There is that." } };

static void forgetThing(void) {
    item *which = NULL;
    short n = 0;
    for (item *it = packItems->nextItem; it; it = it->nextItem) {
        if (!(it->category & (POTION | SCROLL | WAND)) || !tableForItemCategory(it->category)[it->kind].identified) continue;
        if (rand_range(0, n++) == 0) which = it;
    }
    if (!which) return;
    char name[COLS * 3], buf[COLS * 4];
    const short many = which->quantity;
    which->quantity = 1;
    itemName(which, name, false, false, NULL);
    which->quantity = many;
    tableForItemCategory(which->category)[which->kind].identified = false;
    for (item *it = packItems->nextItem; it; it = it->nextItem) if (it->category == which->category && it->kind == which->kind) it->flags &= ~ITEM_IDENTIFIED;
    sprintf(buf, "you had a name for this. You look at your %s, and it is only a %s.", name, which->category & POTION ? "bottle" : which->category & SCROLL ? "piece of paper" : "stick");
    messageWithColor(buf, &tellingColor, 0);
}

static void forgetPlace(void) {
    pos p = INVALID_POS;
    short n = 0;
    ALL_CELLS if ((pmap[x][y].flags & DISCOVERED) && !playerCanSee(x, y) && rand_range(0, n++) == 0) p = (pos){ x, y };
    if (!isPosInMap(p)) return;
    ALL_CELLS {
        const pos c = { x, y };
        if (distanceBetween(c, p) > 5 || playerCanSee(x, y)) continue;
        pmap[x][y].flags &= ~(DISCOVERED | MAGIC_MAPPED | ITEM_DETECTED);
        refreshDungeonCell(c);
    }
}

void beyondForget(short amount) {
    if (!by.crossed || rogue.gameHasEnded) return;
    by.memory -= amount;
}

static void forgetting(void) {
    if (!IN_THE_REALM || (rogue.depthLevel >= HOME && !by.snapped)) return;     // at home you do not forget
    if (!by.taken || rogue.absoluteTurnNumber % 2) by.memory--;
    if (by.memory <= 0) {
        messageWithColor("you sit down by the water. It is not unpleasant.", &tellingColor, 0);
        gameOver("Forgot who he was", true);
        return;
    }
    const short now = stage();
    if (now > by.stage || (now && rogue.absoluteTurnNumber >= by.nextHint)) {
        tell(hints[now][(now > by.stage ? 0 : rand_range(0, 3))]);
        if (now > by.stage) rogue.disturbed = true;
        by.nextHint = rogue.absoluteTurnNumber + rand_range(140, 220) - now * 18;
    }
    by.stage = now;
    if (now >= 3 && rand_range(0, 89) == 0) forgetThing();
    if (now >= 4 && rand_range(0, 34) == 0) forgetPlace();
}

static void remindedOf(short amount) {
    by.memory = min(FULL_MEMORY, by.memory + amount);
    by.stage = stage();
}

/* ---------- The house ---------- */

static const char *const seenAtHome[8] = {
    "the dog. He would hear you coming from the bottom of the lane.", "the washing. Two sizes of everything, and one very small.", "the well. You dug it the first summer, and hit water on the ninth day.",
    "three plates. Somebody has put out the good ones.", "the fire is lit, and the cat has the best place. Something is in the pot. You know that smell.", "the big bed. Your side, and the other side.",
    "the small bed is made. It was never made. There is a wooden horse beside it.", "he has been at it all day. There is not much left to cut. He does not look up." };

static boolean near(short tile, short within) {
    for (short x = max(0, player.loc.x - within); x <= min(DCOLS - 1, player.loc.x + within); x++) for (short y = max(0, player.loc.y - within); y <= min(DROWS - 1, player.loc.y + within); y++) {
        if ((pmap[x][y].layers[DUNGEON] == tile || pmap[x][y].layers[SURFACE] == tile) && openPathBetween(player.loc, (pos){ x, y })) return true;
    }
    return false;
}

static void waitThere(void) {                            // the one you came for
    const pos p = by.who ? TABLE_SPOT : SWING_SPOT;
    const pos q = pmapAt(p)->flags & (HAS_MONSTER | HAS_PLAYER) || cellHasTerrainFlag(p, SHUNNED) ? beside(p, 0) : p;
    creature *m = put(MK_LOVED, q, MONSTER_ALLY);
    strcpy(m->info.monsterName, HIS);
    if (by.who) m->info.displayChar = G_F_WIFE;
    m->info.flags = (m->info.flags & ~(MONST_MALE | MONST_FEMALE)) | (by.who ? MONST_FEMALE : MONST_MALE);
    m->ticksUntilTurn = 30000;
    by.loved = m;
    refreshDungeonCell(q);
}

static void atHome(void) {
    static const short what[8] = { B_DOG, B_WASHING, B_WELLHOUSE, B_TABLE, B_HEARTH, B_BED, B_COT, B_MOWER };
    if (++by.homeTurns == 1) return;
    // The hens go where they like.
    if (by.homeTurns % 3 == 0) {
        ALL_CELLS if (pmap[x][y].layers[SURFACE] == B_HEN && rand_percent(30)) {
            const pos to = posNeighborInDirection((pos){ x, y }, rand_range(0, 3));
            if (AT(to, SURFACE) || (AT(to, DUNGEON) != B_GRASS && AT(to, DUNGEON) != B_DAISY && AT(to, DUNGEON) != B_PATH) || (pmapAt(to)->flags & (HAS_PLAYER | HAS_MONSTER))) continue;
            pmap[x][y].layers[SURFACE] = NOTHING; pmapAt(to)->layers[SURFACE] = B_HEN;
            refreshDungeonCell((pos){ x, y }); refreshDungeonCell(to);
        }
    }
    if (by.homeTurns % 12 == 0) {                       // the hay
        for (short y = 1; y <= 2; y++) for (short x = 24; x > 0; x--) if (AT(homeAt(x, y), DUNGEON) == B_HAY && AT(homeAt(x + 1, y), DUNGEON) == B_MOWN && rand_percent(50)) { pmapAt(homeAt(x, y))->layers[DUNGEON] = B_MOWN; refreshDungeonCell(homeAt(x, y)); break; }
    }
    short n = 0;
    for (short i = 0; i < 8; i++) {
        if (!(by.noticed >> i & 1) && near(what[i], i == 7 ? 3 : 1)) {
            by.noticed |= 1 << i;
            tell(seenAtHome[i]);
            rogue.disturbed = true;
            break;
        }
    }
    for (short i = 0; i < 8; i++) n += by.noticed >> i & 1;
    if (by.loved) return;
    if (!((n >= 5 && by.noticed & 8) || by.homeTurns >= 150)) return;
    const pos p = by.who ? TABLE_SPOT : SWING_SPOT;
    if (playerCanSee(p.x, p.y) && by.homeTurns < 260) return;
    if (distanceBetween(p, player.loc) < 2 && by.homeTurns < 300) return;
    waitThere();
    tell(by.who ? "a chair scrapes in the kitchen." : "somewhere outside, the swing has begun to creak.");
    rogue.disturbed = true;
}

static void swap(short x, short y, short dungeon, short surface) { const pos p = homeAt(x, y); pmapAt(p)->layers[DUNGEON] = dungeon; pmapAt(p)->layers[SURFACE] = surface; }

static void theReaper(void) {
    const pos p = beside(homeAt(15, 2), 0);
    by.thanatos = put(MK_THANATOS, p, MONSTER_WANDERING);
    by.thanatos->ticksUntilTurn = 30000;
}

static void snap(void) {
    by.snapped = true;
    by.song = 0;
    uiEvent("snap", player.loc, player.loc, 0, NULL);
    for (short y = 0; y < 15; y++) for (short x = 0; x < 25; x++) {
        const char c = home[y][x];
        if (c == 'R' || c == 'E') continue;
        const pos p = homeAt(x, y);
        const short was = AT(p, SURFACE), rock = rand_percent(45) ? B_ROCK : B_ROCK2;
        const boolean stand = !(pmapAt(p)->flags & (HAS_PLAYER | HAS_MONSTER | HAS_ITEM)), some = rand_percent(62);
        switch (c) {
            case 'W': case 'I': swap(x, y, stand && some ? B_RUIN : rock, NOTHING); break;
            case 'f': swap(x, y, stand && some ? B_DEADFENCE : rock, NOTHING); break;
            case 'T': swap(x, y, stand ? B_DEADTREE : rock, NOTHING); break;
            case 't': swap(x, y, stand ? B_DEADTABLE : rock, NOTHING); break;
            case 'q': swap(x, y, B_DEADHORSE, NOTHING); break;
            case 'L': swap(x, y, rock, B_RAGS); break;
            case 'H': case 'B': case 'c': case 'w': swap(x, y, stand && some ? B_RUIN : rock, NOTHING); break;
            default: swap(x, y, rock, NOTHING); break;
        }
        if (was == B_HEN) pmapAt(p)->layers[SURFACE] = B_BHEN;
        if (was == B_GOAT) pmapAt(p)->layers[SURFACE] = B_BGOAT;
        if (was == B_CAT) pmapAt(p)->layers[SURFACE] = B_BCAT;
        if (was == B_DOG) pmapAt(p)->layers[SURFACE] = B_BDOG;
    }
    static const short spots[4][2] = { { 12, 7 }, { 6, 8 }, { 20, 9 }, { 12, 4 } };
    pos g = homeAt(12, 7);
    for (short i = 0; i < 4; i++) { g = homeAt(spots[i][0], spots[i][1]); if (distanceBetween(g, player.loc) >= 5) break; }
    by.giant = put(MK_HECATON, beside(g, 0), MONSTER_TRACKING_SCENT);
    by.giant->ticksUntilTurn = 200;
    theReaper();
    by.nextHand = rogue.absoluteTurnNumber + 15;
    by.nextHint = rogue.absoluteTurnNumber + 60;
    updateVision(true);
    displayLevel();
    remember(10, by.who ? "found your wife at the kitchen table, and took her hand" : "found your child on the swing, and took the small hand");
}

static void takeHand(void) {
    creature *m = by.loved;
    by.taken = true;
    if (!by.snapped) player.currentHP = player.info.maxHP;             // that hand, and nothing hurts
    m->leader = &player;
    m->bookkeepingFlags |= MB_FOLLOWER;
    player.bookkeepingFlags |= MB_LEADER;
    m->creatureState = MONSTER_ALLY;
    m->ticksUntilTurn = 100;
    if (!by.snapped) snap();
    else {
        tell(by.who ? "she takes your hand again. She does not ask where you have been." : "the small hand finds yours again.");
        if (!by.thanatos && rogue.depthLevel == HOME) theReaper();
        else by.thanatosIn = 30;
    }
}

extern short letheChoose(char *prompt, const char *first, const char *second, const char *third);
extern short letheHold;

boolean beyondMeets(creature *monst, boolean *acted) {  // walking into somebody who is not there to be fought
    *acted = false;
    if (monst == by.loved && !by.taken) {
        char ask[COLS * 6];
        const boolean steps = rogue.depthLevel < HOME;
        strcpy(ask, steps ? (by.who ? "She is sitting on the steps. She does not ask where you have been." : "The child is sitting on the steps, and does not ask where you have been.") : by.snapped ? (by.who ? "She is sitting where the table was." : "The child is standing where the swing was.")
            : by.who ? "Your wife looks up. \"You are late,\" she says. \"Sit down. It is getting cold.\"\n\nThere is a chair pulled out for you. It is a very good afternoon."
            : "Your child is on the swing, going a little higher each time. \"Watch,\" says the child. \"Are you watching?\"\n\nIt is a very good afternoon.");
        letheHold++;
        const short answer = letheChoose(ask, by.who ? "Take her hand" : "Take the child's hand", NULL, "Not yet");
        letheHold--;
        if (!answer) return true;
        *acted = true;
        takeHand();
        playerTurnEnded();
        return true;
    }
    if (monst == by.thanatos) { message("your hand goes up, and will not come down. Not on him.", 0); return true; }
    if (monst == by.cerberus && by.cerb == CERB_LETS_IN) {         // He gets out of the way.
        const pos his = monst->loc, mine = player.loc;
        monst->loc = mine; player.loc = his;
        pmapAt(mine)->flags = (pmapAt(mine)->flags & ~HAS_PLAYER) | HAS_MONSTER;
        pmapAt(his)->flags = (pmapAt(his)->flags & ~HAS_MONSTER) | HAS_PLAYER;
        refreshDungeonCell(mine); refreshDungeonCell(his);
        if (!by.passed) message("one of the heads smells your pack, for a long time, and yawns. He gets out of the way. He has nothing against people coming in.", 0);
        by.passed = true;
        *acted = true;
        playerTurnEnded();
        return true;
    }
    return false;
}

/* ---------- Those who follow ---------- */

static void lost(void) {                                 // he has caught up
    char buf[COLS * 3];
    sprintf(buf, rogue.depthLevel < HOME ? "Thanatos puts out a hand, and %s goes with him without a word, back to the stairs. Then he is gone." : "Thanatos puts out a hand, and %s goes with him without a word.", by.who ? "she" : "the child");
    messageWithColor(buf, &badMessageColor, REQUIRE_ACKNOWLEDGMENT);
    remember(9, by.who ? "lost her again, on depth %i" : "lost the child again, on depth %i", rogue.depthLevel);
    creature *m = by.loved, *t = by.thanatos;
    by.taken = false;
    by.thanatosIn = 0;
    if (m && rogue.depthLevel < HOME) {
        const pos p = beside(by.cameFrom, 0);
        if (isPosInMap(p)) {
            pmapAt(m->loc)->flags &= ~HAS_MONSTER; refreshDungeonCell(m->loc);
            m->loc = p;
            pmapAt(p)->flags |= HAS_MONSTER; refreshDungeonCell(p);
        }
        m->leader = NULL;
        m->bookkeepingFlags &= ~MB_FOLLOWER;
        m->ticksUntilTurn = 30000;
    } else if (m) { pmapAt(m->loc)->flags &= ~HAS_MONSTER; refreshDungeonCell(m->loc); removeCreature(monsters, m); freeCreature(m); }
    if (t) { pmapAt(t->loc)->flags &= ~HAS_MONSTER; refreshDungeonCell(t->loc); removeCreature(monsters, t); freeCreature(t); }
    if (rogue.depthLevel == HOME) waitThere();
}

static void thanatosWalks(void) {
    creature *t = by.thanatos;
    if (!t) {
        if (by.thanatosIn > 0 && by.taken && IN_THE_REALM && --by.thanatosIn == 0) {
            const pos p = beside(by.cameFrom, 0);
            if (isPosInMap(p)) {
                by.thanatos = put(MK_THANATOS, p, MONSTER_WANDERING);
                by.thanatos->ticksUntilTurn = 30000;
                messageWithColor("somewhere behind you, somebody is walking. He is not in a hurry.", &badMessageColor, 0);
                rogue.disturbed = true;
            }
        }
        return;
    }
    t->ticksUntilTurn = 30000;
    if (!by.taken || !by.loved) return;
    if (distanceBetween(t->loc, by.loved->loc) <= 1 && !diagonalBlocked(t->loc.x, t->loc.y, by.loved->loc.x, by.loved->loc.y, false)) { lost(); return; }
    if (rogue.absoluteTurnNumber % (by.giant ? 8 : 4)) return;
    short **far = allocGrid();
    fillGrid(far, 0);
    calculateDistances(far, by.loved->loc.x, by.loved->loc.y, T_OBSTRUCTS_PASSABILITY, NULL, true, true);
    pos best = t->loc;
    short least = far[t->loc.x][t->loc.y];
    for (short d = 0; d < 8; d++) {
        const pos p = posNeighborInDirection(t->loc, d);
        if (!isPosInMap(p) || far[p.x][p.y] >= least || far[p.x][p.y] < 0 || (pmapAt(p)->flags & (HAS_MONSTER | HAS_PLAYER | HAS_STAIRS)) || diagonalBlocked(t->loc.x, t->loc.y, p.x, p.y, false)) continue;
        least = far[p.x][p.y]; best = p;
    }
    freeGrid(far);
    if (!posEq(best, t->loc)) {
        const pos old = t->loc;
        pmapAt(old)->flags &= ~HAS_MONSTER; t->loc = best; pmapAt(best)->flags |= HAS_MONSTER;
        refreshDungeonCell(old); refreshDungeonCell(best);
    }
}

// She, or he, is no soldier: stays within two steps of you, looks at things, and is never in the way.
static void strolls(void) {
    creature *m = by.loved;
    if (!m) return;
    m->ticksUntilTurn = 30000;
    if (!by.taken) return;
    const short away = distanceBetween(m->loc, player.loc);
    pos to = INVALID_POS;
    short n = 0;
    if (away > 2 || !openPathBetween(m->loc, player.loc)) {
        short **far = allocGrid();
        fillGrid(far, 0);
        calculateDistances(far, player.loc.x, player.loc.y, SHUNNED, NULL, true, true);
        pos p = m->loc;
        for (short steps = 0; steps < 2 && distanceBetween(p, player.loc) > 1; steps++) {
            pos next = p;
            for (short d = 0; d < 8; d++) {
                const pos q = posNeighborInDirection(p, d);
                if (isPosInMap(q) && far[q.x][q.y] >= 0 && far[q.x][q.y] < far[next.x][next.y] && !(pmapAt(q)->flags & (HAS_MONSTER | HAS_PLAYER | HAS_STAIRS)) && !diagonalBlocked(p.x, p.y, q.x, q.y, false)) next = q;
            }
            if (posEq(next, p)) break;
            p = next;
        }
        freeGrid(far);
        to = distanceBetween(p, player.loc) <= 2 && openPathBetween(p, player.loc) ? p : beside(player.loc, 1);     // left behind: not for long
    } else if (rand_percent(35)) {
        for (short d = 0; d < 8; d++) {
            const pos q = posNeighborInDirection(m->loc, d);
            if (isPosInMap(q) && distanceBetween(q, player.loc) <= 2 && !(pmapAt(q)->flags & (HAS_MONSTER | HAS_PLAYER | HAS_STAIRS)) && !cellHasTerrainFlag(q, SHUNNED)
                && !diagonalBlocked(m->loc.x, m->loc.y, q.x, q.y, false) && openPathBetween(q, player.loc) && rand_range(0, n++) == 0) to = q;
        }
    }
    if (!isPosInMap(to) || posEq(to, m->loc)) return;
    const pos old = m->loc;
    pmapAt(old)->flags &= ~HAS_MONSTER; m->loc = to; pmapAt(to)->flags |= HAS_MONSTER;
    refreshDungeonCell(old); refreshDungeonCell(to);
}

// Once, when you can hardly stand.
static void apple(void) {
    if (!by.taken || by.apple || rogue.depthLevel > RIVER || player.status[STATUS_NUTRITION] > WEAK_THRESHOLD) return;
    by.apple = true;
    player.status[STATUS_NUTRITION] = min(STOMACH_SIZE, player.status[STATUS_NUTRITION] + 900);
    messageWithColor(by.who ? "she takes a piece of bread out of her apron. It is from the table at home, and it is still warm. You eat all of it."
        : "the child holds out an apple, from the table at home. \"I kept it,\" says the child. You eat all of it, and the core.", &goodMessageColor, 0);
    remember(6, by.who ? "ate her bread, on the way up" : "ate an apple somebody had kept for you, on the way up");
    rogue.disturbed = true;
}

static void wakes(void) {                                // the first thing anybody says, once you have moved
    if (!by.snapped || by.woke || rogue.depthLevel != HOME) return;
    if (!by.sprang) { by.sprang = true; return; }
    by.woke = true;
    tell("the dog did not wake.");
}

static void hands(void) {
    if (!by.giant || rogue.depthLevel != HOME || rogue.absoluteTurnNumber < by.nextHand) return;
    by.nextHand = rogue.absoluteTurnNumber + rand_range(9, 13);
    if (count(MK_HAND) >= 2) return;
    pos p = INVALID_POS;
    short n = 0;
    ALL_CELLS { const pos c = { x, y }; const short d = distanceBetween(c, player.loc); if (d >= 1 && d <= 2 && open(x, y) && !(pmap[x][y].flags & (HAS_MONSTER | HAS_PLAYER | HAS_STAIRS)) && rand_range(0, n++) == 0) p = c; }
    if (!isPosInMap(p)) return;
    put(MK_HAND, p, MONSTER_TRACKING_SCENT);
    uiEvent("smash", p, p, 0, NULL);
    messageWithColor("a hand comes up out of the ground!", &badMessageColor, 0);
}

static void cerberusWakes(void) {
    if (!by.cerberus) return;
    by.cerb = CERB_FIGHTS;
    by.cerberus->creatureState = MONSTER_TRACKING_SCENT;
    by.cerberus->ticksUntilTurn = 100;
}

static void cerberusWatches(void) {
    creature *c = by.cerberus;
    if (!c || rogue.depthLevel != RIVER + 1) return;
    if (by.cerb == CERB_FIGHTS) return;
    c->ticksUntilTurn = 30000;
    if (by.cerb == CERB_LETS_IN) {
        c->creatureState = MONSTER_SLEEPING;
        if (by.deepest < RIVER + 2 || distanceBetween(c->loc, player.loc) > 5 || !playerCanSee(c->loc.x, c->loc.y)) return;
        short all = 0;
        memset(by.stolen, 0, sizeof(by.stolen));
        for (item *it = packItems->nextItem, *next; it; it = next) {
            next = it->nextItem;
            if (!(it->category & FOOD)) continue;
            by.stolen[min(it->kind, 7)] += it->quantity; all += it->quantity;
            removeItemFromChain(it, packItems); deleteItem(it);
        }
        rogue.disturbed = true;
        by.cerb = CERB_EATS;
        by.eatAll = by.eatLeft = all * 25;
        if (all) {
            messageWithColor("Cerberus smells your pack. All three heads go in at once, and tear out everything there was to eat!", &badMessageColor, REQUIRE_ACKNOWLEDGMENT);
            message("he stands there eating it. He is not looking at you.", 0);
            remember(8, "lost every crumb you had to Cerberus");
        } else {
            messageWithColor("Cerberus smells your pack, and there is nothing in it. All three heads come up.", &badMessageColor, REQUIRE_ACKNOWLEDGMENT);
            cerberusWakes();
        }
        return;
    }
    c->creatureState = MONSTER_SLEEPING;                // busy
    if (--by.eatLeft <= 0) {
        messageWithColor("Cerberus has finished. He looks up.", &badMessageColor, 0);
        rogue.disturbed = true;
        cerberusWakes();
    }
}

/* ---------- Blows and deaths ---------- */

void beyondHurt(creature *attacker, creature *defender, short damage) {
    if (defender == by.cerberus && attacker == &player && by.cerb == CERB_EATS) cerberusWakes();
    if (defender != &player || !attacker || attacker == &player) return;
    const short left = player.currentHP - damage;
    if (rogue.depthLevel < RIVER && (!by.fearLeft || left < by.fearLeft) && attacker->info.monsterID && !(attacker->info.flags & (MONST_INANIMATE | MONST_RESTRICTED_TO_LIQUID | MONST_IMMOBILE))) { by.fearLeft = max(1, left); by.fear = attacker->info.monsterID; }
    if (attacker->info.monsterID == MK_SHADE && by.crossed) {
        beyondForget(by.taken ? 5 : 9);
        if (rogue.absoluteTurnNumber >= by.nextTouch) { by.nextTouch = rogue.absoluteTurnNumber + 12; message("something goes out of you at the touch, and you cannot say what it was.", 0); }
    }
}

void beyondDied(creature *monst) {
    if (monst == by.cerberus) {
        by.cerberus = NULL;
        short dropped = 0;
        for (short k = 0; k < 8; k++) for (short n = 0; n < by.stolen[k]; n++) {
            if (by.eatAll > 0 && rand_range(0, by.eatAll - 1) >= by.eatLeft) continue;
            placeItemAt(generateItem(FOOD, k), beside(monst->loc, 1)); dropped++;
        }
        messageWithColor(dropped ? "Cerberus is down. What he had not eaten yet is lying there." : "Cerberus is down. There is nothing left of your food.", &goodMessageColor, 0);
        return;
    }
    if (monst == by.giant) {
        by.giant = NULL;
        by.giantDead = true;
        by.song = 2;
        EACH(m) if (m->info.monsterID == MK_HAND) killCreature(m, false);
        messageWithColor("the hundred hands let go, all of them, and the ground sinks. Behind you, a door comes open.", &goodMessageColor, 0);
        remember(10, "brought down the Hecatoncheir");
        return;
    }
    if (rogue.depthLevel > RIVER && rogue.depthLevel < HOME && !by.burstIn && !(monst->info.flags & MONST_INANIMATE) && monst->info.monsterID != MK_EURYNOMOS && monst->info.monsterID != MK_SHADE && monst->info.monsterID != MK_LOVED && monst->info.monsterID != MK_THANATOS && count(MK_EURYNOMOS) < 2 && rand_percent(22)) {
        by.burstIn = 5; by.burst = monst->loc;
    }
}

/* ---------- The ground under you ---------- */

static void underfoot(void) {
    const pos p = player.loc;
    const boolean moved = !posEq(p, by.last) && by.lastDepth == rogue.depthLevel, up = player.status[STATUS_LEVITATING];
    const short dx = p.x - by.last.x, dy = p.y - by.last.y;
    by.last = p; by.lastDepth = rogue.depthLevel;
    EACH(m) if (AT(m->loc, DUNGEON) == B_ASH && !m->status[STATUS_LEVITATING] && !(m->info.flags & MONST_FLIES)) pmapAt(m->loc)->layers[DUNGEON] = B_ASHPRINT;
    if (up) return;
    if (AT(p, SURFACE) == B_ASPHODEL) {
        pmapAt(p)->layers[SURFACE] = B_ASPHODEL_LOW;
        if (rand_percent(18)) {
            boolean anyone = false;
            EACH(m) if (distanceBetween(m->loc, p) <= 7 && m->creatureState == MONSTER_WANDERING && monstersAreEnemies(m, &player) && !(m->bookkeepingFlags & MB_CAPTIVE)) { m->heardAt = p; m->curious = 20; anyone = true; if (canSeeMonster(m)) uiEvent("heard", m->loc, m->loc, 0, NULL); }
            message(anyone ? "the asphodel whispers, and something stops to listen." : "the asphodel whispers.", 0);
        }
        updateVision(true);
    }
    if (AT(p, SURFACE) == B_TOY || AT(p, SURFACE) == B_RIBBON) {
        static const char *const toy[2] = { "a small wooden horse. You know every scratch on it. You made it out of a fence post, one winter.", "a very small shoe. You carried somebody home once, because of this shoe." };
        static const char *const ribbon[2] = { "a red ribbon. She always lost them, and you always found them.", "a hairpin. Somebody used to sing in the next room, with these in her mouth." };
        pmapAt(p)->layers[SURFACE] = NOTHING;
        uiEvent("find", p, p, 0, NULL);
        tell((by.who ? ribbon : toy)[min(by.finds, 1)]);
        by.finds++;
        remindedOf(250);
        rogue.disturbed = true;
    }
    if (AT(p, SURFACE) == B_DEADHORSE) pmapAt(p)->layers[SURFACE] = NOTHING;
    if (AT(p, DUNGEON) == B_DEADHORSE) {
        pmapAt(p)->layers[DUNGEON] = B_ROCK;
        by.horse = true;
        message("you pick up the wooden horse, and put it inside your shirt.", 0);
        remember(7, "carried a small wooden horse up out of the dark");
    }
    if (AT(p, DUNGEON) == B_ASH) pmapAt(p)->layers[DUNGEON] = B_ASHPRINT;
    if (AT(p, SURFACE) == B_COLDFIRE) beyondForget(12);
    if (AT(p, DUNGEON) == B_WAIL) {
        pmapAt(p)->layers[DUNGEON] = B_ICE;
        messageWithColor("the face in the ice opens its mouth and screams!", &badMessageColor, 0);
        uiEvent("trap", p, p, 0, NULL);
        aggravateMonsters(16, p.x, p.y, &lightBlue);
        rogue.disturbed = true;
    } else if (moved && AT(p, DUNGEON) == B_ICE && abs(dx) <= 1 && abs(dy) <= 1 && !itemAtLoc(p) && rand_percent(40)) {
        const pos q = { p.x + dx, p.y + dy };
        if (isPosInMap(q) && AT(q, DUNGEON) == B_ICE && !(pmapAt(q)->flags & (HAS_MONSTER | HAS_STAIRS | HAS_ITEM)) && !diagonalBlocked(p.x, p.y, q.x, q.y, false)) {
            pmapAt(p)->flags &= ~HAS_PLAYER; player.loc = q; pmapAt(q)->flags |= HAS_PLAYER;
            by.last = q;
            refreshDungeonCell(p); updateVision(true); refreshDungeonCell(q);
            if (!by.slid) { by.slid = true; message("your feet go out from under you, and you slide.", 0); }
        }
    }
    if (AT(p, LIQUID) == B_LETHE || AT(p, LIQUID) == B_SLEEPER) {        // the same as a scroll of remove curse
        boolean any = false;
        for (item *it = packItems->nextItem; it; it = it->nextItem) if (it->flags & ITEM_CURSED) { it->flags &= ~ITEM_CURSED; any = true; }
        if (any) { message("your pack glows with a cleansing light, and a malevolent energy disperses.", 0); rogue.disturbed = true; }
    }
}

/* ---------- Coming and going ---------- */

static boolean betrayed(void) {
    for (short i = 0; i < lethe.logged; i++) if (strstr(lethe.log[i].text, "cheated the scales") || strstr(lethe.log[i].text, "and took two") || strstr(lethe.log[i].text, "turned on")) return true;
    return false;
}

boolean beyondMayGo(short direction) {                   // false if you stay where you are
    char buf[COLS * 8];
    const short depth = rogue.depthLevel;
    if (depth == RIVER && direction == 1 && !by.paid) {
        const long fare = max(1, (long) rogue.goldGenerated * 60 / 100);
        if (rogue.gold < fare) {
            sprintf(buf, "The ferryman looks at your purse, not at you.\n\n\"%li,\" he says.\n\nYou have %li. He shakes his head and looks out over the water. There is more of it up there, where you did not look.", fare, rogue.gold);
            uiStory("Charon", buf, rogue.downLoc);
            sprintf(buf, "\"%li,\" says the ferryman. You have %li.", fare, rogue.gold);
            tell(buf);
            return false;
        }
        sprintf(buf, "The ferryman holds out his hand.\n\n\"%li,\" he says. \"I take you over. I do not say anything about back.\"\n\nThe far side is dark. Nobody eats there, and nobody remembers for long.", fare);
        letheHold++;
        const short answer = letheChoose(buf, "Pay him", NULL, "Not yet");
        letheHold--;
        if (!answer) return false;
        by.paid = true;
        rogue.gold -= fare;
        uiEvent("paid", player.loc, player.loc, (int) fare, NULL);
        message("he bites one of the coins, and nods, and pushes off.", 0);
        if (!by.crossed) remember(10, "crossed the Lethe, and paid for it");
    }
    if (depth == HOME - 1 && direction == 1) {
        short friends = 0;
        EACH(m) if (m->creatureState == MONSTER_ALLY && m != by.loved && (m->bookkeepingFlags & MB_FOLLOWER) && !(m->info.flags & MONST_INANIMATE)) friends++;
        if (friends) tell(friends > 1 ? "those who came with you will not go down there. They will wait." : "the one who came with you will not go down there, and will wait.");
    }
    if (depth == HOME && direction == -1 && by.snapped && !by.giantDead) { message("the door does not move. It is only painted on the ribs.", 0); return false; }
    if (depth == RIVER + 1 && direction == -1) {
        if (by.taken) tell(by.who ? "\"This one I have carried before,\" says the ferryman. He does not ask for anything." : "\"This one I have carried before,\" says the ferryman. He moves his feet, to make room.");
        else tell("the ferryman does not ask for anything. \"They all say that they will be back,\" he says.");
        if (by.deepest > RIVER + 1) by.back = true;
    }
    return true;
}

boolean beyondOut(void) {                                // out of the dungeon altogether; true if that is what happens
    if (by.taken || (by.back && by.crossed)) {
        if (!by.taken && !confirm("There is daylight up there. Go out alone?", false)) return false;
        by.home = by.taken ? 2 : 1;
        return true;
    }
    messageWithColor("The way out is shut. You came down here for something, and you do not have it.", &tellingColor, 0);
    return false;
}

boolean beyondFollows(const creature *monst, short from, short to) {     // over the river, or into that house
    if (gameVariant != VARIANT_BROGUE || max(from, to) <= RIVER) return true;
    if (monst == by.loved || monst == by.thanatos || monst == by.cerberus || monst == by.giant) return false;
    if (max(from, to) == HOME) return false;
    return min(from, to) > RIVER || monst->creatureState == MONSTER_ALLY;
}

void beyondLeaving(void) {                               // before the level is put away
    if (by.taken && by.loved) {
        pmapAt(by.loved->loc)->flags &= ~HAS_MONSTER;
        removeCreature(monsters, by.loved);
    }
    if (by.thanatos) {
        creature *t = by.thanatos;
        by.thanatosIn = clamp(2 * distanceBetween(t->loc, player.loc) + 12, 14, 70);
        pmapAt(t->loc)->flags &= ~HAS_MONSTER;
        removeCreature(monsters, t);
        freeCreature(t);
        by.thanatos = NULL;
    }
    EACH(m) if (rogue.depthLevel >= HOME && m->creatureState == MONSTER_ALLY) m->bookkeepingFlags &= ~(MB_APPROACHING_DOWNSTAIRS | MB_APPROACHING_PIT);
}

static const char *remark(short depth) {                 // on places you know
    static const char *const by_child[4] = { "\"Is it much further?\" says the child.", "\"What is that smell?\" says the child. \"Is it grass?\"", "\"Did you come all this way by yourself?\"", "the child has begun to hum something." };
    static const char *const by_wife[4] = { "\"You have grown thin,\" she says.", "she says your name, to see whether you still turn around.", "\"I dreamed about the gate,\" she says. \"Did you ever mend it?\"", "she is humming. You know the next note before it comes." };
    static char buf[COLS * 4];
    for (short i = 0; i < lethe.logged; i++) {
        if (lethe.log[i].depth != depth) continue;
        if (strstr(lethe.log[i].text, "lost ")) { sprintf(buf, "%s stops for a moment, where somebody died for you, and then goes on.", by.who ? "she" : "the child"); return buf; }
        if (strstr(lethe.log[i].text, "cell")) return by.who ? "she looks at the bars, and holds your hand harder." : "\"Who lived there?\" says the child. You say that they moved.";
        if (strstr(lethe.log[i].text, "garden")) return by.who ? "\"Somebody loved this,\" she says." : "\"There are flowers,\" says the child, and picks one.";
        if (strstr(lethe.log[i].text, "dog")) return by.who ? "\"Good dog,\" she says, to nobody." : "\"Is that dog asleep?\" says the child. You say yes.";
        if (strstr(lethe.log[i].text, "within")) return by.who ? "\"It was here, wasn't it,\" she says. \"That you nearly didn't come.\"" : "\"You are holding too tight,\" says the child.";
    }
    return (by.who ? by_wife : by_child)[(depth * 7 + by.who) % 4];
}

void beyondArrived(short direction) {                    // you are standing on the new level
    const short depth = rogue.depthLevel;
    by.cameFrom = direction == -1 ? (isPosInMap(rogue.downLoc) && rogue.downLoc.x ? rogue.downLoc : player.loc) : rogue.upLoc;
    by.last = player.loc; by.lastDepth = depth;
    if (depth > by.deepest) by.deepest = depth;
    if (by.taken && by.loved) {
        const pos p = beside(player.loc, 1);
        by.loved->loc = isPosInMap(p) ? p : player.loc;
        by.loved->depth = depth;
        by.loved->status[STATUS_ENTERS_LEVEL_IN] = 0;
        by.loved->bookkeepingFlags &= ~(MB_PREPLACED | MB_APPROACHING_DOWNSTAIRS | MB_APPROACHING_UPSTAIRS | MB_APPROACHING_PIT);
        by.loved->targetCorpseLoc = INVALID_POS; by.loved->lastSeenPlayerAt = player.loc; by.loved->ticksUntilTurn = 100;
        prependCreature(monsters, by.loved);
        pmapAt(by.loved->loc)->flags |= HAS_MONSTER;
    }
    if (depth <= RIVER) by.thanatosIn = 0;
    if (depth == RIVER && direction == -1 && by.back && !by.climbed[RIVER]) {
        by.climbed[RIVER] = true;
        tell(by.taken ? "you are hungry again. With a hand in yours, it matters less." : "you are hungry again.");
    }
    if (depth == RIVER + 1 && !by.crossed) {
        by.crossed = true;
        by.stage = stage();
        by.nextHint = rogue.absoluteTurnNumber + 150;
        tell("Acheron. You are not hungry any more. You try to think when you were last hungry.");
    }
    if (direction != -1 && !by.saidDepth[depth % 50]) {
        by.saidDepth[depth % 50] = true;
        if (depth == RIVER) tell("a river, with no other side. An old man is sitting in a boat.");
        if (depth == RIVER + 2) tell("Cocytus. The ice is full of people.");
        if (depth == RIVER + 3) tell("Phlegethon. It is burning, and it is cold.");
        if (depth == HOME - 1) tell("the Styx. Nothing moves, and the water shows you as you are.");
        if (depth == HOME) tell("it is a summer afternoon, and the gate still sticks. This is your house.");
    }
    if (depth == HOME) { by.song = by.snapped ? (by.giantDead ? 2 : 0) : 1; if (by.snapped && !by.taken && !by.loved) waitThere(); }
    else by.song = 0;
    if (depth == HOME && !by.snapped && !by.homeTurns) updateVision(false);
    if (depth == HOME && !by.snapped && !by.homeTurns) for (short x = HX - 1; x < HX + 26; x++) for (short y = HY - 1; y < HY + 16; y++) {
        const pos p = { x, y };                         // you know this place
        if (!isPosInMap(p)) continue;
        pmapAt(p)->flags |= DISCOVERED | VISIBLE;
        refreshDungeonCell(p);
        storeMemories(x, y);
        pmapAt(p)->flags &= ~VISIBLE;
    }
    if (direction == -1 && by.back && depth < RIVER && !by.climbed[depth]) {
        by.climbed[depth] = true;
        // You know the way up from here.
        short **far = allocGrid();
        fillGrid(far, 0);
        calculateDistances(far, rogue.upLoc.x, rogue.upLoc.y, T_PATHING_BLOCKER, NULL, true, true);
        pos p = player.loc, half = INVALID_POS;
        const short whole = far[p.x][p.y];
        for (short steps = 0; steps < 400 && whole < 30000; steps++) {
            if (!(pmapAt(p)->flags & DISCOVERED)) magicMapCell(p.x, p.y);
            for (short d = 0; d < 8; d++) { const pos q = posNeighborInDirection(p, d); if (isPosInMap(q) && !(pmapAt(q)->flags & DISCOVERED)) magicMapCell(q.x, q.y); }
            pos next = p;
            for (short d = 0; d < 8; d++) {
                const pos q = posNeighborInDirection(p, d);
                if (isPosInMap(q) && far[q.x][q.y] < far[next.x][next.y] && far[q.x][q.y] >= 0 && !(d > 3 && (cellHasTerrainFlag((pos){ p.x, q.y }, T_OBSTRUCTS_DIAGONAL_MOVEMENT) || cellHasTerrainFlag((pos){ q.x, p.y }, T_OBSTRUCTS_DIAGONAL_MOVEMENT)))) next = q;
            }
            if (posEq(next, p)) break;
            p = next;
            if (cellHasTMFlag(p, TM_IS_SECRET)) discover(p.x, p.y);
            if (far[p.x][p.y] <= whole * 45 / 100 && !isPosInMap(half)) half = p;
        }
        freeGrid(far);
        magicMapCell(rogue.upLoc.x, rogue.upLoc.y);
        // One thing waits on the way.
        const pos q = isPosInMap(half) ? beside(half, 0) : INVALID_POS;
        if (depth > 1 && isPosInMap(q) && distanceBetween(q, player.loc) > 7) switch (rand_range(0, 5)) {
            case 0: group(MK_SHADE, 3, q, MONSTER_WANDERING); break;
            case 1: group(MK_KER, 2, q, MONSTER_WANDERING); break;
            case 2: put(MK_EURYNOMOS, q, MONSTER_WANDERING); break;
            case 3: put(MK_EMPUSA, q, MONSTER_WANDERING); break;
            case 4: put(MK_REVENANT, q, MONSTER_WANDERING); break;
            default: put(MK_LAMPAD, q, MONSTER_WANDERING); break;
        }
        if (by.taken) tell(remark(depth));
    }
}

/* ---------- Each turn ---------- */

#ifdef LETHE_TEST
short lethe_begin = 0;                                   // depth * 10 + how strong; the same in the game and in its replay
static void beginAt(void) {
    const short to = lethe_begin / 10, kit = lethe_begin % 10;
    static const short gear[][3] = { { WEAPON, SWORD, 9 }, { ARMOR, BANDED_MAIL, 9 }, { RING, RING_REGENERATION, 4 }, { STAFF, STAFF_LIGHTNING, 6 }, { STAFF, STAFF_BLINKING, 4 }, { FOOD, RATION, 0 }, { FOOD, FRUIT, 0 }, { POTION, POTION_LIFE, 0 }, { SCROLL, SCROLL_TELEPORT, 0 } };
    if (rogue.depthLevel != 1 || by.begun) return;
    by.begun = true;
    if (kit) {
        for (short i = 0; i < 9; i++) {
            item *it = generateItem(gear[i][0], gear[i][1]);
            it->flags &= ~(ITEM_CURSED | ITEM_RUNIC);
            if (gear[i][2]) it->enchant1 = gear[i][2] + kit - 1;
            if (it->category & STAFF) it->charges = it->enchant1;
            identify(it);
            it = addItemToPack(it);
            if (i < 3) equipItem(it, true, NULL);
        }
        rogue.strength = 24;
        player.info.maxHP = player.currentHP = 130 + 40 * kit;
        if (kit == 9) {                                  // somebody who really came all this way
            rogue.strength = 20;
            player.info.maxHP = player.currentHP = 90;
            rogue.weapon->enchant1 = 8; rogue.armor->enchant1 = 8;
            for (short k = 0; k < FINGERS; k++) if (rogue.rings[k]) rogue.rings[k]->enchant1 = 3;
            for (item *it = packItems->nextItem; it; it = it->nextItem) if (it->category & STAFF) it->enchant1 = it->charges = it->kind == STAFF_LIGHTNING ? 5 : 3;
            updateRingBonuses(); updateEncumbrance();
        }
        rogue.gold = 20000;
    }
    while (rogue.depthLevel < to && !rogue.gameHasEnded) { rogue.depthLevel++; startLevel(rogue.depthLevel - 1, 1); rogue.deepestLevel = max(rogue.deepestLevel, rogue.depthLevel); }
    updateIdentifiableItems();
}
#endif

void beyondTurn(void) {
    if (rogue.gameHasEnded || gameVariant != VARIANT_BROGUE) return;
#ifdef LETHE_TEST
    if (lethe_begin) beginAt();
#endif
    const short depth = rogue.depthLevel;
    if (depth <= RIVER) apple();
    if (depth < RIVER) { strolls(); return; }
    underfoot();
    strolls();
    thanatosWalks();
    if (depth == RIVER) return;
    cerberusWatches();
    if (depth == HOME && !by.snapped) atHome();
    wakes();
    hands();
    if (depth < HOME) {
        if (by.burstIn && --by.burstIn == 0) {
            const pos p = beside(by.burst, 0);
            if (isPosInMap(p)) {
                put(MK_EURYNOMOS, p, MONSTER_TRACKING_SCENT);
                uiEvent("smash", p, p, 0, NULL);
                if (playerCanSee(p.x, p.y)) { messageWithColor("the ground bursts open, and Eurynomos comes up to eat!", &badMessageColor, 0); rogue.disturbed = true; }
            }
        }
        if (player.currentHP * 2 < player.info.maxHP && rogue.absoluteTurnNumber >= by.nextKeres && !count(MK_KER)) {
            by.nextKeres = rogue.absoluteTurnNumber + 320;
            short x, y;
            if (getRandomMonsterSpawnLocation(&x, &y)) {
                group(MK_KER, rand_range(2, 3), (pos){ x, y }, MONSTER_TRACKING_SCENT);
                messageWithColor("something high up has smelled that you are bleeding.", &badMessageColor, 0);
                rogue.disturbed = true;
            }
        }
        if (!by.erinyes && depth >= RIVER + 2 && rogue.absoluteTurnNumber % 40 == 0 && rand_percent(25) && betrayed()) {
            short x, y;
            if (getRandomMonsterSpawnLocation(&x, &y)) {
                by.erinyes = true;
                put(MK_ERINYES, (pos){ x, y }, MONSTER_TRACKING_SCENT);
                messageWithColor("three women are saying what you did, all together, and they are coming nearer.", &badMessageColor, 0);
                rogue.disturbed = true;
            }
        }
    }
    if (rogue.absoluteTurnNumber >= by.nextMadness) EACH(m) {
        if (rogue.absoluteTurnNumber < by.nextMadness || m->info.monsterID != MK_LAMPAD || (m->bookkeepingFlags & MB_CAPTIVE) || m->creatureState != MONSTER_TRACKING_SCENT || distanceBetween(m->loc, player.loc) > 5 || !openPathBetween(m->loc, player.loc) || !rand_percent(20)) continue;
        by.nextMadness = rogue.absoluteTurnNumber + 45;
        player.status[STATUS_HALLUCINATING] = player.maxStatus[STATUS_HALLUCINATING] = max(player.status[STATUS_HALLUCINATING], 40);
        player.status[STATUS_CONFUSED] = player.maxStatus[STATUS_CONFUSED] = max(player.status[STATUS_CONFUSED], 4);
        messageWithColor("her torchlight gets in behind your eyes, and the ground tips over!", &badMessageColor, 0);
        rogue.disturbed = true;
        break;
    }
    forgetting();
}

boolean beyondBumps(pos loc) { return AT(loc, DUNGEON) == B_SPRING; }

void beyondBump(pos loc, boolean *acted) {
    pmapAt(loc)->layers[DUNGEON] = B_SPRING_DRY;
    remindedOf(SPRING_GIVES);
    uiEvent("find", loc, loc, 0, NULL);
    messageWithColor(by.who ? "you drink. It is so cold that it hurts, and for a moment you hear her laugh." : "you drink. It is so cold that it hurts, and for a moment there is a small weight on your shoulders.", &goodMessageColor, 0);
    refreshDungeonCell(loc);
    *acted = true;
    playerTurnEnded();
}

boolean beyondSolid(void) {                              // no falling through these
    const short depth = rogue.depthLevel;
    return gameVariant == VARIANT_BROGUE && (depth == RIVER || depth >= HOME - 1);
}

// The tune in the house: 0 for none, 10 to 100 by how near the fire you are, 200 when it comes back.
short beyondSong(void) {
    if (!by.song || rogue.depthLevel != HOME) return 0;
    if (by.song == 2) return 200;
    const pos fire = homeAt(8, 6);
    const long dx = player.loc.x - fire.x, dy = player.loc.y - fire.y;
    long far = 0;
    while (far * far < dx * dx + dy * dy) far++;
    return clamp(100 - 7 * (short) far, 10, 100);
}
boolean beyondStroll(void) { return gameVariant == VARIANT_BROGUE && rogue.depthLevel == HOME && !by.snapped; }

// With a hand in yours, half as fast.
boolean beyondHungerWaits(void) { return beyondNoHunger() || (gameVariant == VARIANT_BROGUE && by.taken && rogue.absoluteTurnNumber % 2); }

boolean beyondNoHunger(void) { return beyondHere() && IN_THE_REALM; }

const short *beyondLight(void) {
    static const short light[6][3] = { { 42, 48, 60 }, { 46, 48, 33 }, { 32, 46, 58 }, { 12, 11, 17 }, { 44, 42, 39 }, { 86, 82, 70 } }, after[3] = { 32, 22, 22 };
    if (!beyondHere()) return NULL;
    return rogue.depthLevel >= HOME && by.snapped ? after : light[min(rogue.depthLevel - RIVER, 5)];
}

boolean beyondEnding(char *buf, const char *how) {
    if (by.home == 2) sprintf(buf, "They came up into the daylight together, the wanderer and %s. %sWhat was forgotten is found.", by.who ? "his wife" : "his child", by.horse ? "There was a small wooden horse inside his shirt. " : "");
    else if (by.home == 1) strcpy(buf, "The wanderer came up into the daylight alone. The gate still sticks. He remembers what he left there.");
    else if (!strncmp(how, "Forgot", 6)) sprintf(buf, "He sat down among the others, by the water. It was not unpleasant. Somebody asked him his name, and he smiled, because it was a good question. %sThere was something he had to recover.", by.snapped ? "Not far away, somebody almost recognized him. " : "");
    else return false;
    return true;
}
