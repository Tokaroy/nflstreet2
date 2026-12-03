/* Play editor storage: saves the play being edited (its formation, player set, play, per-player
   routes and step lists) into a user playbook database, renumbers the playbook's formations, sets
   and plays, loads a saved play back into the edit buffer and deletes one. The game never calls
   it, so the linker discards all of its code and keeps only its strings, constants and the edit
   buffer. */

#include <stdio.h>
#include <string.h>
#include "engine/Vec2.h"
#include "game/PlayBookDb.h"
#include "game/PlayArtPlayer.h"
#include "game/PlayBookTeam.h"
#include "game/TDbCompilePerformOp.h"

/* The play being edited (7160 bytes). */
struct PlayBuffer_t {
    int mUnknown0;
    PlayBookFormation_t mUnknown4;
    PlayBookPlay_t mUnknownCE8;
    Vec2_t mUnknownEF4[7];
    Vec2_t mUnknownF2C[7];
    PlayArtPlayer_t mUnknownF64[7];
};

/* A route as the route builder fills it: the point count, one word, the points and two
   trailing values the save clears. */
struct PlayRouteBuild_t {
    unsigned int mUnknown0;
    int mUnknown4;
    PlayArtStep_t mUnknown8[12];
    float mUnknown1B8;
    float mUnknown1BC;
};

extern "C" {
float Vec2Magnitude(void *pV);
void Vec2Normalize(void *pOut, void *p);
void Vec2Scale(void *pOut, void *p, float scale);
void Vec2Add(void *pOut, void *pA, void *pB);
void SortBubble(int a, void *pArray, int count, int size, int (*pCompare)(void *, void *),
                void (*pSwap)(void *, void *), int b, int c);
void PlayBookBuildRoute(unsigned char *pScript, PlayRouteBuild_t *pRoute, int toArt);
unsigned int PlayBookGetLoadFlags(void);
void PlayBookSetLoadFlags(unsigned int flags);
void PlayBookClearLoadFlags(unsigned int flags);
void PlayBookPointToArt(FieldPoint_t *pSrc, FieldPoint_t *pDst);
PlayBookPosition_t *PlayAlignGetPosition(void *pAlign, PlayBookFormation_t *pFormation, int index);
void *MemAllocTemp(int a, int size, int b, int c);
void MemFreeTemp(void *p);
int CountRows(int tag, unsigned int *pCount, int table);
int SelectColumnByKey(int tag, int column, int table, int keyColumn, int key);
int SelectLTESAndTSBPByOrder(int tag, int *pResult, int index, int key);
void SelectTSBPPoints(int tag, int key, FieldPoint_t *pPoints);
void LoadTSBPObject(int tag, int key, PlayBookTeam_t *pTeam, PlayBookSet_t *pObject);
void PlayArtLoadPlayRoutes(int db, int play, PlayArtPlayer_t *pPlayers);
}

/* The editor's field-size switch, kept outside this file. */
extern unsigned char gPlayEditSmallField;
extern unsigned char gPlayEditPositionCodes[];
extern void *gPlayEditAlign;

/* The formation spots being sorted by _PlayBufferCompareSpots. */
extern PlayBookPosition_t *gpPlayEditSortSpots;

/* The playbook database the editor writes. */
static int _PlayBuffer_iDb = 'DEAD';

/* The last id handed out by _PlayBufferNewId. */
static unsigned int _PlayBuffer_uLastId = 0;

/* The play being edited. */
static PlayBuffer_t _PlayBuffer_Buffer;

static int _PlayBufferSaveHole(PlayBookPlay_t *pPlay, int play);
static int _PlayBufferSaveReads(PlayBookPlay_t *pPlay, int play);
static int _PlayBufferSaveMotion(PlayBookPlay_t *pPlay, int play);
static int _PlayBufferSaveRoute(int player, PlayBuffer_t *pBuffer);
static int _PlayBufferSaveSteps(int player, PlayBuffer_t *pBuffer);
static unsigned int _PlayBufferNewId(int field, int table, unsigned int max);
static int _PlayBufferNextFormationOrder(int type);
static int _PlayBufferNextSetOrder(int formation);
static int _PlayBufferNextPlayOrder(int set);

/* Saves the play's extra records: the receiver reads for a pass (types 1-5), the hole for a run
   (types 11-17), and the motion record when the play has motion. */
static int _PlayBufferSaveExtras(PlayBookPlay_t *pPlay, int play)
{
    int err = 1;

    switch (pPlay->mUnknown14) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        err = _PlayBufferSaveReads(pPlay, play);
        break;
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
        err = _PlayBufferSaveHole(pPlay, play);
        break;
    }
    if (pPlay->mUnknownD && err == 0) {
        return _PlayBufferSaveMotion(pPlay, play);
    }
    return err;
}

/* Saves one slot row per player: the player's route and step list. */
static void _PlayBufferSaveSlots(int play, PlayBuffer_t *pBuffer)
{
    unsigned int i;

    for (i = 0; i < 7; i++) {
        int steps = _PlayBufferSaveSteps(i, pBuffer);
        int route = _PlayBufferSaveRoute(i, pBuffer);
        TDbCompilePerformOp(0, "use \x8c insert into 'SYLP' set 'LYLP' = \x82 and 'osop' = \x82 and 'LTRA' = \x85 and 'LASP' = \x85\n",
                            _PlayBuffer_iDb, play, i, route, steps);
    }
}

/* Writes each route point's columns into the route's row: its spot (ax, ay), its type (at) and
   its second spot (au, av). */
static void _PlayBufferUpdateRoutePoints(PlayRouteBuild_t *pRoute, int route)
{
    char xName[8];
    char yName[8];
    char tName[8];
    unsigned int i;
    PlayArtStep_t *pPoint;

    pPoint = pRoute->mUnknown8;
    for (i = 1; i - 1 < pRoute->mUnknown0; i++, pPoint++) {
        sprintf(xName, "ax%02d", i);
        sprintf(yName, "ay%02d", i);
        sprintf(tName, "at%02d", i);
        TDbCompilePerformOp(0, "use \x8c update 'LTRA' set \x8c = \x81 and \x8c = \x80 and \x8c = \x85 where 'LTRA' = \x85\n",
                            _PlayBuffer_iDb, xName, (short)(int)pPoint->mUnknown0, yName,
                            (signed char)(int)pPoint->mUnknown4, tName, (unsigned char)pPoint->mUnknown10,
                            route);
        sprintf(xName, "au%02d", i);
        sprintf(yName, "av%02d", i);
        TDbCompilePerformOp(0, "use \x8c update 'LTRA' set \x8c = \x81 and \x8c = \x80 where 'LTRA' = \x85\n",
                            _PlayBuffer_iDb, xName, (short)(int)pPoint->mUnknown8, yName,
                            (signed char)(int)pPoint->mUnknownC, route);
    }
}

/* Saves a player's route: the edited route when the editor keeps one, else the route the
   player's step list draws; straight runs of points are merged and at most five points kept. */
static int _PlayBufferSaveRoute(int player, PlayBuffer_t *pBuffer)
{
    PlayRouteBuild_t route;
    unsigned int i;
    unsigned int j;
    int id;

    route.mUnknown0 = 0;
    route.mUnknown4 = 0;
    route.mUnknown1B8 = 0.0f;
    route.mUnknown1BC = 0.0f;
    if (PlayBookGetLoadFlags() & 0x200) {
        PlayArtPlayer_t *pPlayer = &pBuffer->mUnknownF64[player];

        route.mUnknown0 = pPlayer->mUnknown4Word;
        for (i = 0; i < route.mUnknown0; i++) {
            route.mUnknown8[i] = pPlayer->mUnknown1C[i];
        }
    } else {
        PlayBookBuildRoute(pBuffer->mUnknownCE8.mUnknown38[player][0], &route, 1);
    }
    id = _PlayBufferNewId('LTRA', 'LTRA', 0xFFFF);
    if (route.mUnknown0 > 0) {
        for (i = 1; i - 1 < route.mUnknown0 - 1; i++) {
            PlayArtStep_t *pPoint = &route.mUnknown8[i];

            if (pPoint[-1].mUnknown10 == 0 && pPoint->mUnknown10 == 0) {
                pPoint[-1].mUnknown8 = pPoint->mUnknown0;
                pPoint[-1].mUnknownC = pPoint->mUnknown4;
                pPoint[-1].mUnknown10 = 2;
                route.mUnknown0--;
                for (j = i; j < route.mUnknown0; j++) {
                    route.mUnknown8[j] = route.mUnknown8[j + 1];
                }
            }
        }
    }
    if (route.mUnknown0 > 5) {
        route.mUnknown0 = 5;
    }
    TDbCompilePerformOp(0, "use \x8c insert into 'LTRA' set 'LTRA' = \x82 and 'tpac' = \x82 and 'tcna' = \x82\n",
                        _PlayBuffer_iDb, id, route.mUnknown4, route.mUnknown0);
    _PlayBufferUpdateRoutePoints(&route, id);
    return id;
}

/* Saves a player's step list, one row per step up to the step that ends it. */
static int _PlayBufferSaveSteps(int player, PlayBuffer_t *pBuffer)
{
    int id = _PlayBufferNewId('LASP', 'LASP', 0xFFFF);
    int step;

    for (step = 0; step < 9; step++) {
        unsigned char *pStep = pBuffer->mUnknownCE8.mUnknown38[player][step];
        unsigned char code = pStep[0];
        int err = TDbCompilePerformOp(0, "use \x8c insert into 'LASP' set 'LASP' = \x82 and 'pets' = \x83 and 'edoc' = \x83 and '1lav' = \x83 and '2lav' = \x83 and '3lav' = \x83\n",
                                      _PlayBuffer_iDb, id, step, code & 0x7F, pStep[1], pStep[2], pStep[3]);

        if ((code & 0x80) || err) {
            break;
        }
    }
    return id;
}

/* Adds a play to a set at the end of the set's play order. */
static int _PlayBufferAddPlayToSet(int play, int set)
{
    int id = _PlayBufferNewId('LPBP', 'LPBP', 0xFFFF);
    int order = _PlayBufferNextPlayOrder(set);

    TDbCompilePerformOp(0, "use \x8c insert into 'LPBP' set 'LPBP' = \x82 and 'LYLP' = \x82 and '_dro' = \x82 and 'TSBP' = \x85\n",
                        _PlayBuffer_iDb, id, play, order, set);
    return id;
}

/* Saves the play row. */
static int _PlayBufferSavePlay(PlayBookPlay_t *pPlay, int set)
{
    int id = _PlayBufferNewId('LYLP', 'LYLP', 0xFFFF);

    TDbCompilePerformOp(0, "use \x8c insert into 'LYLP' set 'eman' = \x88 and 'ntom' = \x80 and 'sopv' = \x80 and '_FLP' = \x82 and 'TYLP' = \x82 and 'LYLP' = \x85 and 'LTES' = \x82\n",
                        _PlayBuffer_iDb, pPlay->mUnknown1F0, pPlay->mUnknownD, pPlay->mUnknownC,
                        pPlay->mUnknown18, pPlay->mUnknown14, id, set);
    return id;
}

/* Saves a run play's hole. */
static int _PlayBufferSaveHole(PlayBookPlay_t *pPlay, int play)
{
    return TDbCompilePerformOp(0, "use \x8c insert into 'DRLP' set 'eloh' = \x80 and 'LYLP' = \x85\n",
                               _PlayBuffer_iDb, pPlay->mUnknown1C[0][0], play);
}

/* Saves a pass play's three receiver reads. */
static int _PlayBufferSaveReads(PlayBookPlay_t *pPlay, int play)
{
    return TDbCompilePerformOp(0, "use \x8c insert into 'DPLP' set '1vcr' = \x80 and '1rep' = \x80 and '2vcr' = \x80 and '2rep' = \x80 and '3vcr' = \x80 and '3rep' = \x80 and 'LYLP' = \x85\n",
                               _PlayBuffer_iDb, pPlay->mUnknown1C[0][0], pPlay->mUnknown1C[0][1],
                               pPlay->mUnknown1C[1][0], pPlay->mUnknown1C[1][1],
                               pPlay->mUnknown1C[2][0], pPlay->mUnknown1C[2][1], play);
}

/* Saves the play's motion: five players with their path and speed. */
static int _PlayBufferSaveMotion(PlayBookPlay_t *pPlay, int play)
{
    return TDbCompilePerformOp(0, "use \x8c insert into 'MCLP' set '1ylp' = \x80 and '2ylp' = \x80 and '3ylp' = \x80 and '4ylp' = \x80 and '5ylp' = \x80 and '1rep' = \x80 and '2rep' = \x80 and '3rep' = \x80 and '4rep' = \x80 and '5rep' = \x80 and '1rid' = \x80 and '2rid' = \x80 and '3rid' = \x80 and '4rid' = \x80 and '5rid' = \x80 and 'LYLP' = \x85\n",
                               _PlayBuffer_iDb,
                               pPlay->mUnknown28[0][0], pPlay->mUnknown28[1][0], pPlay->mUnknown28[2][0],
                               pPlay->mUnknown28[3][0], pPlay->mUnknown28[4][0],
                               pPlay->mUnknown28[0][1], pPlay->mUnknown28[1][1], pPlay->mUnknown28[2][1],
                               pPlay->mUnknown28[3][1], pPlay->mUnknown28[4][1],
                               pPlay->mUnknown28[0][2], pPlay->mUnknown28[1][2], pPlay->mUnknown28[2][2],
                               pPlay->mUnknown28[3][2], pPlay->mUnknown28[4][2], play);
}

/* Returns the next id after the last one handed out, from 1 to max - 1, that no row of the table
   uses yet. */
static unsigned int _PlayBufferNewId(int field, int table, unsigned int max)
{
    do {
        _PlayBuffer_uLastId = (_PlayBuffer_uLastId + 1) % max;
        if (_PlayBuffer_uLastId == 0) {
            _PlayBuffer_uLastId = 1;
        }
    } while (TDbCompilePerformOp(0, "use \x8c select \x8c from \x8c where \x8c = \x85\n",
                                 _PlayBuffer_iDb, field, table, field, _PlayBuffer_uLastId) == 0);
    return _PlayBuffer_uLastId;
}

/* The first formation order number of the given type that no formation uses. */
static int _PlayBufferNextFormationOrder(int type)
{
    int order = 0;

    do {
        order++;
    } while (TDbCompilePerformOp(0, "use \x8c select '_dro' from 'MFBP' where '_dro' = \x85 and 'PYTF' = \x85\n",
                                 _PlayBuffer_iDb, order, type) == 0);
    return order;
}

/* The first set order number in the formation that no set uses. */
static int _PlayBufferNextSetOrder(int formation)
{
    int order = 0;

    do {
        order++;
    } while (TDbCompilePerformOp(0, "use \x8c select '_dro' from 'TSBP' where '_dro' = \x82 and 'MFBP' = \x82\n",
                                 _PlayBuffer_iDb, order, formation) == 0);
    return order;
}

/* The first play order number in the set that no play uses. */
static int _PlayBufferNextPlayOrder(int set)
{
    int order = 0;

    do {
        order++;
    } while (TDbCompilePerformOp(0, "use \x8c select '_dro' from 'LPBP' where '_dro' = \x82 and 'TSBP' = \x82\n",
                                 _PlayBuffer_iDb, order, set) == 0);
    return order;
}

/* Sort order of two players by the distance of their formation spot from the ball. */
static int _PlayBufferCompareSpots(void *pA, void *pB)
{
    unsigned char b = *(unsigned char *)pB;
    float distA = Vec2Magnitude(&gpPlayEditSortSpots[*(unsigned char *)pA].mUnknown10);
    float distB = Vec2Magnitude(&gpPlayEditSortSpots[b].mUnknown10);

    if (distA == distB) {
        return 0;
    }
    if (distA < distB) {
        return 1;
    }
    return -1;
}

/* Swaps two player indices of the sort. */
static void _PlayBufferSwapSpots(void *pA, void *pB)
{
    unsigned char a = *(unsigned char *)pA;

    *(unsigned char *)pA = *(unsigned char *)pB;
    *(unsigned char *)pB = a;
}

/* Moves spots that lie closer together than the spot spacing apart, in sort order, and starts
   over after each move: of two close spots the one further out on its own side moves outward,
   and of two spots in the same column the lower one (the higher one on the full field). */
static void _PlayBufferSpreadSpots(Vec2_t *pSpots, unsigned char *pOrder)
{
    int i;
    int j;
    int move;

    for (i = 0; i < 7; i++) {
        Vec2_t *pSpot = &pSpots[pOrder[i]];

        for (j = 0; j < 7; j++) {
            Vec2_t *pOther;
            float dx;
            float dy;
            Vec2_t dir;

            if (j == i) {
                continue;
            }
            pOther = &pSpots[pOrder[j]];
            dx = pSpot->mX - pOther->mX;
            dx = dx < 0.0f ? -dx : dx;
            // FAKEMATCH: the spacing is written !small ? 28 : 32 (here and below) only because that orders the pool 28.0f, 32.0f and 7.0f, 8.0f as the target does.
            if (dx >= (!gPlayEditSmallField ? 28.0f : 32.0f)) {
                continue;
            }
            dy = pSpot->mY - pOther->mY;
            dy = dy < 0.0f ? -dy : dy;
            if (dy >= (!gPlayEditSmallField ? 28.0f : 32.0f)) {
                continue;
            }
            if (Vec2Magnitude(pSpot) == 0.0f) {
                continue;
            }
            if (pOther->mX == pSpot->mX) {
                move = gPlayEditSmallField ? pSpot->mY <= pOther->mY : pSpot->mY >= pOther->mY;
            } else {
                move = (pSpot->mX <= pOther->mX && pSpot->mX < 0.0f) ||
                       (pSpot->mX >= pOther->mX && pSpot->mX > 0.0f);
            }
            if (!move) {
                continue;
            }
            Vec2Normalize(&dir, pSpot);
            Vec2Scale(&dir, &dir, (!gPlayEditSmallField ? 28.0f : 32.0f) * 0.25f);
            Vec2Add(pSpot, &dir, pSpot);
            i = -1;
            break;
        }
    }
}

/* Converts the formation's spots to screen spots for the full-size field: scaled, spread and
   kept on the screen. */
static void _PlayBufferScaleSpots(Vec2_t *pSpots, unsigned char *pOrder)
{
    int i;

    for (i = 0; i < 7; i++) {
        unsigned char index = pOrder[i];

        pSpots[index].mX = gpPlayEditSortSpots[index].mUnknown10.mX * (2.0f / 3.0f);
        pSpots[index].mY = gpPlayEditSortSpots[pOrder[i]].mUnknown10.mY + 0.6f;
        if (pSpots[index].mY < 0.0f) {
            pSpots[index].mY = 0.0f;
        }
        pSpots[index].mX *= 15.0f;
        pSpots[index].mY *= -12.0f;
    }
    _PlayBufferSpreadSpots(pSpots, pOrder);
    for (i = 0; i < 7; i++) {
        float y;

        pSpots[i].mX += 180.0f;
        y = pSpots[i].mY += 12.0f;
        if (pSpots[i].mX < 8.0f) {
            pSpots[i].mX = 8.0f;
        } else if (pSpots[i].mX > 192.0f) {
            pSpots[i].mX = 192.0f;
        }
        if (y < 16.0f) {
            pSpots[i].mY = 16.0f;
        } else if (y > 284.0f) {
            pSpots[i].mY = 284.0f;
        } else {
            pSpots[i].mY = y;
        }
    }
}

/* The same for the small field. */
static void _PlayBufferScaleSpotsSmall(Vec2_t *pSpots, unsigned char *pOrder)
{
    int i;

    for (i = 0; i < 7; i++) {
        pSpots[i].mX = gpPlayEditSortSpots[i].mUnknown10.mX * (2.0f / 3.0f);
        pSpots[i].mY = gpPlayEditSortSpots[i].mUnknown10.mY - 1.625f;
        pSpots[i].mX *= 17.0f;
        pSpots[i].mY *= -9.0f;
    }
    _PlayBufferSpreadSpots(pSpots, pOrder);
    for (i = 0; i < 7; i++) {
        float y;

        pSpots[i].mX += 180.0f;
        y = pSpots[i].mY += 95.0f;
        if (pSpots[i].mX < 0.0f) {
            pSpots[i].mX = 0.0f;
        } else if (pSpots[i].mX > 200.0f) {
            pSpots[i].mX = 200.0f;
        }
        if (y < 16.0f) {
            pSpots[i].mY = 16.0f;
        } else if (y > 300.0f) {
            pSpots[i].mY = 300.0f;
        } else {
            pSpots[i].mY = y;
        }
    }
}

/* The screen spots of the formation's players: the edited spots when the editor keeps them,
   else the formation's spots scaled for the field. */
static void _PlayBufferGetSpots(Vec2_t *pSpots, PlayBuffer_t *pBuffer)
{
    unsigned char order[7];
    int i;

    if (PlayBookGetLoadFlags() & 0x100) {
        for (i = 0; i < 7; i++) {
            pSpots[i] = pBuffer->mUnknownEF4[i];
        }
        return;
    }
    gpPlayEditSortSpots = pBuffer->mUnknown4.mUnknown8.mUnknown84[0];
    for (i = 0; i < 7; i++) {
        order[i] = i;
    }
    SortBubble(0, order, 7, 1, _PlayBufferCompareSpots, _PlayBufferSwapSpots, 0, 1);
    if (!gPlayEditSmallField) {
        _PlayBufferScaleSpots(pSpots, order);
    } else {
        _PlayBufferScaleSpotsSmall(pSpots, order);
    }
    gpPlayEditSortSpots = 0;
}

/* Saves the formation row. */
static int _PlayBufferSaveFormation(int type, char *pName)
{
    int id = _PlayBufferNewId('MFBP', 'MFBP', 0xFFFF);
    int order = _PlayBufferNextFormationOrder(type);

    TDbCompilePerformOp(0, "use \x8c insert into 'MFBP' set 'MFBP' = \x82 and 'eman' = \x88 and 'PYTF' = \x82 and '_dro' = \x82\n",
                        _PlayBuffer_iDb, id, pName, type, order);
    return id;
}

/* Saves the player set row. */
static int _PlayBufferSaveSet(PlayBookSet_t *pSet)
{
    int id = _PlayBufferNewId('LTES', 'LTES', 0xFF);

    TDbCompilePerformOp(0, "use \x8c insert into 'LTES' set 'LTES' = \x82 and '_FLS' = \x82 and 'TTES' = \x82 and 'osop' = \x80 and 'eman' = \x88\n",
                        _PlayBuffer_iDb, id, pSet->mUnknown14, pSet->mUnknown10, pSet->mUnknownE,
                        pSet->mUnknownC8C);
    return id;
}

/* Writes the set entry's screen spot columns. */
static int _PlayBufferUpdateSetSpots(Vec2_t *pSpots, int entry)
{
    char xName[8];
    char yName[8];
    unsigned int i;
    int err = 0;

    for (i = 0; err == 0 && i < 7; i++) {
        sprintf(xName, "ax%d_", i);
        sprintf(yName, "ay%d_", i);
        err = TDbCompilePerformOp(0, "use \x8c update 'TSBP' set \x8c = \x81 and \x8c = \x80 where 'TSBP' = \x82\n",
                                  _PlayBuffer_iDb, xName, (short)(int)pSpots[i].mX, yName,
                                  (signed char)(int)pSpots[i].mY, entry);
    }
    return err;
}

/* Saves the formation's set entry with its screen spots. */
static int _PlayBufferSaveSetEntry(int entry, int formation, int set, PlayBuffer_t *pBuffer)
{
    Vec2_t spots[7];
    int order;

    _PlayBufferGetSpots(spots, pBuffer);
    if (entry == 0) {
        entry = _PlayBufferNewId('TSBP', 'TSBP', 0xFFFF);
    }
    order = _PlayBufferNextSetOrder(formation);
    if (TDbCompilePerformOp(0, "use \x8c insert into 'TSBP' set 'MFBP' = \x82 and 'LTES' = \x82 and 'eman' = \x88 and 'TSBP' = \x82 and '_dro' = \x82\n",
                            _PlayBuffer_iDb, formation, set, pBuffer->mUnknown4.mUnknown8.mUnknownC8C,
                            entry, order) == 0) {
        _PlayBufferUpdateSetSpots(spots, entry);
    }
    return entry;
}

/* Saves one player's position row of the set: alignment spot, depth and the player's slot. */
static int _PlayBufferSavePosition(int set, int player, int slot, PlayBuffer_t *pBuffer)
{
    PlayBookPosition_t *pPositions = pBuffer->mUnknown4.mUnknown8.mUnknown84[slot];
    int id = _PlayBufferNewId('PTES', 'PTES', 0xFFFF);
    FieldPoint_t spot;
    PlayBookPosition_t *pPosition;

    if (PlayBookGetLoadFlags() & 0x100) {
        spot = *(FieldPoint_t *)&pBuffer->mUnknownF2C[player];
    } else {
        pPosition = &pPositions[player];
        PlayBookPointToArt(&pPosition->mUnknown10, &spot);
        if (pPosition->mUnknown0 == 7 || pPosition->mUnknown0 == 24) {
            spot = pPosition->mUnknown10;
            if (spot.mY > -0.9f) {
                spot.mY = -0.9f;
                PlayBookPointToArt(&spot, &spot);
            }
        }
    }
    pPosition = &pPositions[player];
    TDbCompilePerformOp(0, "use \x8c insert into 'PTES' set 'PTES' = \x82 and 'LTES' = \x82 and 'soPD' = \x81 and 'soPE' = \x81 and 'osop' = \x82 and 'obat' = \x82 and 'xtra' = \x83 and 'ytra' = \x83 and 'salf' = \x83\n",
                        _PlayBuffer_iDb, id, set, pPosition->mUnknown2, pPosition->mUnknown0, player,
                        pPosition->mUnknown8, (unsigned char)(int)spot.mX, (unsigned char)(int)spot.mY,
                        pPosition->mUnknownB);
    return id;
}

/* Saves one slot group row of the set. */
static int _PlayBufferSaveGroup(int set, int index, PlayBookSet_t *pSet)
{
    int id = _PlayBufferNewId('SGF_', 'SGF', 0xFFFF);

    TDbCompilePerformOp(0, "use \x8c insert into \x8c set '_FGS' = \x82 and 'LTES' = \x82 and 'eman' = \x88 and 'tlfd' = \x80\n",
                        _PlayBuffer_iDb, 'SGF', id, set, pSet->mUnknown1C[index].mName,
                        pSet->mUnknown1C[index].mUnknown5);
    return id;
}

/* Saves the set's slot groups, every player's position and each slot's alignment rows. */
static void _PlayBufferSavePositions(int set, PlayBuffer_t *pBuffer)
{
    PlayBookSet_t *pSet = &pBuffer->mUnknown4.mUnknown8;
    int groups[13];
    int defaultGroup;
    unsigned int i;
    int player;

    defaultGroup = pSet->mUnknown18;
    for (i = 0; i < pSet->mUnknown18; i++) {
        int group = _PlayBufferNewId('SGF_', 'SGF', 0xFFFF);

        TDbCompilePerformOp(0, "use \x8c insert into \x8c set '_FGS' = \x82 and 'LTES' = \x82 and 'eman' = \x88 and 'tlfd' = \x80\n",
                            _PlayBuffer_iDb, 'SGF', group, set, pSet->mUnknown1C[i].mName,
                            pSet->mUnknown1C[i].mUnknown5);
        groups[i] = group;
        if (pSet->mUnknown1C[i].mUnknown5 == 1) {
            defaultGroup = i;
        }
    }
    for (player = 0; player < 7; player++) {
        PlayBookPosition_t *pPosition = &pSet->mUnknown84[0][player];
        int position = _PlayBufferSavePosition(set, player, defaultGroup, pBuffer);

        for (i = 0; i < pSet->mUnknown18; i++, pPosition += 7) {
            int group = groups[i];
            unsigned int k;
            unsigned char depth;
            unsigned char side;
            unsigned char angle;
            unsigned char turn;
            int alignment;

            if (i != 0 && pPosition->mUnknown6 == 0x7FFF) {
                break;
            }
            for (k = 0; k < pSet->mUnknown18; k++) {
                if (pPosition->mUnknown6 == 0x7FFF || pPosition->mUnknown6 == pSet->mUnknown1C[k].mUnknown6) {
                    group = groups[k];
                    break;
                }
            }
            for (depth = 1; gPlayEditPositionCodes[depth - 1] != 0xFF; depth++) {
                if (gPlayEditPositionCodes[depth - 1] == pPosition->mUnknown9) {
                    break;
                }
            }
            for (side = 1; gPlayEditPositionCodes[side - 1] != 0xFF; side++) {
                if (gPlayEditPositionCodes[side - 1] == pPosition->mUnknownA) {
                    break;
                }
            }
            angle = (unsigned char)(int)(pPosition->mUnknown20 * (1.0f / 65536.0f));
            turn = (unsigned char)(int)(pPosition->mUnknown24 * (1.0f / 65536.0f));
            alignment = _PlayBufferNewId('GTES', 'GTES', 0xFFFF);
            TDbCompilePerformOp(0, "use \x8c insert into 'GTES' set 'GTES' = \x82 and 'PTES' = \x82 and '_FGS' = \x82 and '___x' = \x86 and '___y' = \x86 and '__xf' = \x86 and '__yf' = \x86 and '_rid' = \x83 and 'ridf' = \x83 and '_mna' = \x83 and 'mnaf' = \x83 and '__FS' = \x81\n",
                                _PlayBuffer_iDb, alignment, position, group,
                                (double)pPosition->mUnknown10.mX, (double)pPosition->mUnknown10.mY,
                                (double)pPosition->mUnknown18.mX, (double)pPosition->mUnknown18.mY,
                                angle, turn, depth, side, pPosition->mUnknownE);
        }
    }
}

/* Renumbers the plays of every set 1, 2, 3, ... in their current order. */
static void _PlayBufferRenumberPlays(void)
{
    QueryCursor cursor;
    int set;
    int play;
    int last = 0;
    unsigned char order = 0;

    if (TDbCompilePerformOp(0, "use \x8c declare \x8a cursor for select * from 'LPBP' order by 'TSBP' asc and '_dro' asc\n",
                            _PlayBuffer_iDb, &cursor) == 0) {
        while (TDbCompilePerformOp(0, "fetch from \x8a 'LPBP' into \x85 and 'TSBP' into \x85\n",
                                   &cursor, &play, &set) == 0) {
            if (set != last) {
                last = set;
                order = 0;
            }
            order++;
            if (TDbCompilePerformOp(0, "use \x8c update 'LPBP' set '_dro' = \x83 where 'LPBP' = \x85\n",
                                    _PlayBuffer_iDb, order, play) != 0) {
                break;
            }
        }
    }
    if (cursor.mUnknown0) {
        TDbSQLDestroyCursor(&cursor);
    }
}

/* Renumbers the sets of every formation, then the plays. */
static void _PlayBufferRenumberSets(void)
{
    QueryCursor cursor;
    int formation;
    int set;
    int last = 0;
    unsigned char order = 0;

    if (TDbCompilePerformOp(0, "use \x8c declare \x8a cursor for select * from 'TSBP' order by 'MFBP' asc and 'TSBP' asc\n",
                            _PlayBuffer_iDb, &cursor) == 0) {
        while (TDbCompilePerformOp(0, "fetch from \x8a 'TSBP' into \x85 and 'MFBP' into \x85\n",
                                   &cursor, &set, &formation) == 0) {
            if (formation != last) {
                last = formation;
                order = 0;
            }
            order++;
            if (TDbCompilePerformOp(0, "use \x8c update 'TSBP' set '_dro' = \x83 where 'TSBP' = \x85\n",
                                    _PlayBuffer_iDb, order, set) != 0) {
                break;
            }
        }
    }
    if (cursor.mUnknown0) {
        TDbSQLDestroyCursor(&cursor);
    }
    _PlayBufferRenumberPlays();
}

/* Renumbers the offense (type 1) and defense (type 11) formations 1, 2, 3, ... with the
   "Special Teams" formation last, then the sets and plays. */
static void _PlayBufferRenumberFormations(void)
{
    char name[50] = "";
    QueryCursor cursor;
    int formation;
    int special = 0;
    unsigned char order = 0;
    int err;

    err = TDbCompilePerformOp(0, "use \x8c declare \x8a cursor for select * from 'MFBP' where 'PYTF' = (1) or 'PYTF' = (11) order by '_dro' asc\n",
                              _PlayBuffer_iDb, &cursor);
    if (err == 0) {
        for (;;) {
            // FAKEMATCH: clears the name with strcpy, which emits the "" literal the target keeps at 0x802A9244; the Xbox code stores a zero byte.
            strcpy(name, "");
            if (TDbCompilePerformOp(0, "fetch from \x8a 'MFBP' into \x85 and 'eman' into \x88\n",
                                    &cursor, &formation, name) != 0) {
                break;
            }
            if (strcmp(name, "Special Teams") == 0) {
                special = formation;
                continue;
            }
            order++;
            if (TDbCompilePerformOp(0, "use \x8c update 'MFBP' set '_dro' = \x83 where 'MFBP' = \x85\n",
                                    _PlayBuffer_iDb, order, formation) != 0) {
                break;
            }
        }
    }
    if (cursor.mUnknown0) {
        err = TDbSQLDestroyCursor(&cursor);
    } else {
        err = 0;
    }
    if (special && err == 0) {
        int count;

        if (TDbCompilePerformOp(0, "use \x8c select count(*) into \x85 from 'MFBP' where 'PYTF' = (1) or 'PYTF' = (11)\n",
                                _PlayBuffer_iDb, &count) == 0) {
            TDbCompilePerformOp(0, "use \x8c update 'MFBP' set '_dro' = \x83 where 'MFBP' = \x85\n",
                                _PlayBuffer_iDb, count, special);
        }
    }
    _PlayBufferRenumberSets();
}

/* Writes each player's position row of the set again from the edited spots. */
static int _PlayBufferUpdatePositions(PlayBookFormation_t *pFormation)
{
    int err = 0;
    unsigned int player;

    for (player = 0; err == 0 && player < 7; player++) {
        PlayBookPosition_t *pPosition = PlayAlignGetPosition(&gPlayEditAlign, pFormation, player);
        FieldPoint_t spot;

        PlayBookPointToArt(&pPosition->mUnknown10, &spot);
        if (pPosition->mUnknown0 == 7 || pPosition->mUnknown0 == 24) {
            spot = pPosition->mUnknown10;
            if (spot.mY > -0.9f) {
                spot.mY = -0.9f;
                PlayBookPointToArt(&spot, &spot);
            }
        }
        err = TDbCompilePerformOp(0, "use \x8c update 'PTES' set 'soPD' = \x81 and 'soPE' = \x81 and 'xtra' = \x83 and 'ytra' = \x83 where 'PTES' = \x85\n",
                                  _PlayBuffer_iDb, pPosition->mUnknown2, pPosition->mUnknown0,
                                  (unsigned char)(int)spot.mX, (unsigned char)(int)spot.mY,
                                  pPosition->mUnknownC);
    }
    return err;
}

/* Deletes the rows of a table whose key column equals the value. */
static int _PlayBufferDeleteRows(int table, int column, int value)
{
    QueryResult result;

    return TDbCompilePerformOp(&result, "use \x8c delete from \x8c where \x8c = \x82\n",
                               _PlayBuffer_iDb, table, column, value);
}

static int _PlayBufferSaveFormationSet(int type, PlayBuffer_t *pBuffer);
static int _PlayBufferSaveToSet(int index, PlayBuffer_t *pBuffer, int formation);
static int _PlayBufferLoad(PlayBuffer_t *pBuffer, int db, int entry, int play);
static int _PlayBufferFindSet(char *pName, PlayBookSet_t *pSet);
static int _PlayBufferFindPlay(char *pName, PlayBookSet_t *pSet, PlayBookPlay_t *pPlay);
static int _PlayBufferGetSetFormation(int set);
static unsigned char _PlayBufferHasRoom(int db, unsigned int count);
static void _PlayBufferLoadPlay(PlayBuffer_t *pBuffer, int db, int entry, int play, PlayBookTeam_t *pTeam,
                                unsigned char positions);
static void _PlayBufferMakeName(char *pName, char *pFormation, char *pSet);
static void _PlayBufferSnapSpot(FieldPoint_t *pSpot);
int PlayBufferStore(PlayBuffer_t *pSource);

/* Selects the playbook database the editor writes and returns the previous one. */
int PlayBufferSetDb(int db)
{
    int old = _PlayBuffer_iDb;

    _PlayBuffer_iDb = db;
    return old;
}

/* The playbook database the editor writes. */
int PlayBufferGetDb(void)
{
    return _PlayBuffer_iDb;
}

/* Saves the play as the first play of a new formation and set. */
int PlayBufferSave(PlayBuffer_t *pBuffer)
{
    return _PlayBufferSaveToSet(0, pBuffer, _PlayBufferSaveFormationSet(pBuffer->mUnknown0, pBuffer));
}

/* Saves the buffer's formation, its player set, the set entry and every position, keeps the new
   ids in the buffer, renumbers the playbook and returns the formation id. */
static int _PlayBufferSaveFormationSet(int type, PlayBuffer_t *pBuffer)
{
    Vec2_t spots[7];
    int formation;
    int set;
    int entry;

    _PlayBufferGetSpots(spots, pBuffer);
    formation = _PlayBufferSaveFormation(type, pBuffer->mUnknown4.mUnknownCB0);
    set = _PlayBufferSaveSet(&pBuffer->mUnknown4.mUnknown8);
    entry = _PlayBufferSaveSetEntry(0, formation, set, pBuffer);
    _PlayBufferSavePositions(set, pBuffer);
    pBuffer->mUnknown4.mUnknown0 = formation;
    pBuffer->mUnknown4.mUnknown8.mUnknown4 = set;
    pBuffer->mUnknown4.mUnknown8.mUnknown0 = entry;
    _PlayBufferRenumberFormations();
    return formation;
}

/* Saves the play into the set at the given order of the formation: the play row, its place in the
   set, its slots and its extra records. */
static int _PlayBufferSaveToSet(int index, PlayBuffer_t *pBuffer, int formation)
{
    int ids[2];
    int play;

    SelectLTESAndTSBPByOrder(_PlayBuffer_iDb, ids, index, formation);
    play = _PlayBufferSavePlay(&pBuffer->mUnknownCE8, ids[1]);
    _PlayBufferAddPlayToSet(play, ids[0]);
    _PlayBufferSaveSlots(play, pBuffer);
    return _PlayBufferSaveExtras(&pBuffer->mUnknownCE8, play);
}

/* Copies a play of another playbook database into the edit buffer and stores it in the editor's
   database with its edited spots and routes. */
int PlayBufferCopyPlay(int entry, int play, int db)
{
    unsigned int flags;
    int err;

    _PlayBufferLoad(&_PlayBuffer_Buffer, db, entry, play);
    flags = PlayBookGetLoadFlags();
    PlayBookSetLoadFlags(0x300);
    err = PlayBufferStore(&_PlayBuffer_Buffer);
    PlayBookClearLoadFlags(0x300);
    PlayBookSetLoadFlags(flags);
    return err;
}

/* Stores a play: names the formation after the formation and set names, finds a set with the same
   spots and name or saves a new formation and set, then saves the play into it. Returns 0, or 1 when
   the play exists, 2 when the playbook has no room for a formation and 3 when it has no room for a
   play. */
int PlayBufferStore(PlayBuffer_t *pSource)
{
    char name[52];
    unsigned char newSet = 0;
    unsigned int count;
    int formation = 0;
    int set;

    _PlayBuffer_Buffer = *pSource;
    _PlayBufferMakeName(name, _PlayBuffer_Buffer.mUnknown4.mUnknownCB0, _PlayBuffer_Buffer.mUnknown4.mUnknown8.mUnknownC8C);
    strcpy(_PlayBuffer_Buffer.mUnknown4.mUnknownCB0, name);
    _PlayBuffer_Buffer.mUnknown4.mUnknown8.mUnknownC8C[0] = 0;
    set = _PlayBufferFindSet(name, &_PlayBuffer_Buffer.mUnknown4.mUnknown8);
    if (set == 0) {
        newSet = _PlayBufferHasRoom(_PlayBuffer_iDb, 1);
        if (!newSet) {
            return 2;
        }
    } else {
        formation = _PlayBufferGetSetFormation(set);
        if (_PlayBufferFindPlay(_PlayBuffer_Buffer.mUnknown4.mUnknownCB0, &_PlayBuffer_Buffer.mUnknown4.mUnknown8,
                                &_PlayBuffer_Buffer.mUnknownCE8)) {
            return 1;
        }
    }
    if (CountRows(_PlayBuffer_iDb, &count, 'LPBP') != 0 || count + 1 > 100) {
        return 3;
    }
    if (newSet) {
        formation = _PlayBufferSaveFormationSet(_PlayBuffer_Buffer.mUnknown0, &_PlayBuffer_Buffer);
    }
    _PlayBufferSaveToSet(0, &_PlayBuffer_Buffer, formation);
    return 0;
}

/* Loads a set entry and a play of a playbook database into the buffer and snaps the formation's
   spots to the editor grid; returns the set entry's order. */
static int _PlayBufferLoad(PlayBuffer_t *pBuffer, int db, int entry, int play)
{
    PlayBookTeam_t *pTeam = (PlayBookTeam_t *)MemAllocTemp(1, sizeof(PlayBookTeam_t), 0, 0);
    int order;
    unsigned int i;

    TDbCompilePerformOp(0, "use \x8c select 'MFBP' into \x85 and '_dro' into \x82 from 'TSBP' where 'TSBP' = \x85\n",
                        db, &pBuffer->mUnknown4.mUnknown0, &order, entry);
    TDbCompilePerformOp(0, "use \x8c select 'eman' into \x88 and 'PYTF' into \x85 from 'MFBP' where 'MFBP' = \x85\n",
                        db, pBuffer->mUnknown4.mUnknownCB0, &pBuffer->mUnknown0, pBuffer->mUnknown4.mUnknown0);
    _PlayBufferLoadPlay(pBuffer, db, entry, play, pTeam, 1);
    MemFreeTemp(pTeam);
    for (i = 0; i < 7; i++) {
        _PlayBufferSnapSpot(&PlayAlignGetPosition(&gPlayEditAlign, &_PlayBuffer_Buffer.mUnknown4, i)->mUnknown10);
    }
    return order;
}

/* Whether the player's saved spot in the set's default slot group lies within one grid step of the
   buffer's spot for the player. */
static unsigned char _PlayBufferSpotUnchanged(int set, PlayBookSet_t *pSet, int player, int position)
{
    FieldPoint_t spot;
    FieldPoint_t saved;
    int group;
    unsigned short id;
    unsigned int i;

    if (TDbCompilePerformOp(0, "use \x8c select '_FGS' into \x85 from \x8c where 'LTES' = \x85 and 'tlfd' = \x83\n",
                            _PlayBuffer_iDb, &group, 'SGF', set, 1) != 0) {
        return 0;
    }
    if (TDbCompilePerformOp(0, "use \x8c select '___x' into \x86 and '___y' into \x86 from 'GTES' where 'PTES' = \x85 and '_FGS' = \x85\n",
                            _PlayBuffer_iDb, &saved.mX, &saved.mY, position, group) != 0) {
        return 0;
    }
    id = 0;
    for (i = 0; i < 13; i++) {
        if (pSet->mUnknown1C[i].mUnknown5) {
            id = pSet->mUnknown1C[i].mUnknown6;
            break;
        }
    }
    for (i = 0; id != 0 && i < 13; i++) {
        if (pSet->mUnknown84[i][player].mUnknown6 == id) {
            break;
        }
    }
    if (i < 13) {
        spot = pSet->mUnknown84[i][player].mUnknown10;
    }
    _PlayBufferSnapSpot(&spot);
    _PlayBufferSnapSpot(&saved);
    saved.mX -= spot.mX;
    saved.mY -= spot.mY;
    if ((saved.mX < 0.0f ? -saved.mX : saved.mX) < 1.0f && (saved.mY < 0.0f ? -saved.mY : saved.mY) < 1.0f) {
        return 1;
    }
    return 0;
}

/* Finds the player set whose seven positions all keep the buffer's spots and whose formation has
   the given name (any formation when the name is 0); returns its id or 0. */
static int _PlayBufferFindSet(char *pName, PlayBookSet_t *pSet)
{
    char name[50] = "";
    QueryCursor cursor;
    int set = 0;
    int formation;
    int position;
    int row = 0;
    unsigned int player;
    int err;

    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    err = TDbCompilePerformOp(0, "use \x8c declare \x8a cursor for select * from 'PTES' order by 'LTES' asc and 'osop' asc\n",
                              _PlayBuffer_iDb, &cursor);
    if (pName != 0 && err == 0) {
        err = TDbCompilePerformOp(0, "use \x8c select 'MFBP' into \x85 from 'MFBP' where 'eman' = \x88\n",
                                  _PlayBuffer_iDb, &formation, pName);
    }
    while (err == 0) {
        for (player = 0; player < 7; player++) {
            err = TDbCompilePerformOp(0, "fetch from \x8a 'LTES' into \x85 and 'PTES' into \x85\n",
                                      &cursor, &set, &position);
            if (err != 0) {
                set = 0;
                break;
            }
            if (!_PlayBufferSpotUnchanged(set, pSet, player, position)) {
                break;
            }
        }
        if (err != 0) {
            break;
        }
        if (player == 7) {
            strcpy(name, "");
            err = TDbCompilePerformOp(0, "use \x8c select 'eman' into \x88 from 'MFBP' where 'MFBP' = \x85\n",
                                      _PlayBuffer_iDb, name, _PlayBufferGetSetFormation(set));
            if (pName == 0 || (strcmp(pName, name) == 0 && err == 0)) {
                break;
            }
        }
        row += 7;
        cursor.mUnknown4 = row;
    }
    if (cursor.mUnknown0) {
        TDbSQLDestroyCursor(&cursor);
    }
    return set;
}

/* The id of the play with the play's name in the matching set of the formation, or 0. */
static int _PlayBufferFindPlay(char *pName, PlayBookSet_t *pSet, PlayBookPlay_t *pPlay)
{
    int play = 0;
    int set = _PlayBufferFindSet(pName, pSet);

    if (set != 0) {
        TDbCompilePerformOp(0, "use \x8c select 'LYLP' into \x85 from 'LYLP' where 'eman' = \x88 and 'LTES' = \x85\n",
                            _PlayBuffer_iDb, &play, pPlay->mUnknown1F0, set);
    }
    return play;
}

/* Whether the playbook has room for one more formation, set and player set. */
unsigned char PlayBufferHasRoomForFormation(int db)
{
    return _PlayBufferHasRoom(db, 1);
}

/* Whether the playbook has room for one more play (100 at most). */
unsigned char PlayBufferHasRoomForPlay(int db)
{
    unsigned int count;

    if (CountRows(db, &count, 'LPBP') == 0 && count + 1 <= 100) {
        return 1;
    }
    return 0;
}

/* The formation of a player set. */
static int _PlayBufferGetSetFormation(int set)
{
    int formation = 0;

    TDbCompilePerformOp(0, "use \x8c select 'MFBP' into \x85 from 'TSBP' where 'LTES' = \x85\n",
                        _PlayBuffer_iDb, &formation, set);
    return formation;
}

/* Whether the playbook has room for count more formations, set entries and player sets (20 of each
   at most). */
static unsigned char _PlayBufferHasRoom(int db, unsigned int count)
{
    unsigned int rows;

    if (CountRows(db, &rows, 'MFBP') == 0 && rows + count <= 20 && CountRows(db, &rows, 'TSBP') == 0 &&
        rows + count <= 20 && CountRows(db, &rows, 'LTES') == 0 && rows + count <= 20) {
        return 1;
    }
    return 0;
}

/* Whether the playbook has room for count more plays (100 at most). */
unsigned char PlayBufferHasRoomForPlays(int db, unsigned int count)
{
    unsigned int rows;

    if (count != 0 && CountRows(db, &rows, 'LPBP') == 0 && rows + count <= 100) {
        return 1;
    }
    return 0;
}

/* Whether two four-byte route steps are equal. */
unsigned char PlayBufferStepsEqual(unsigned char *pA, unsigned char *pB)
{
    if (pA[0] == pB[0] && pA[1] == pB[1] && pA[2] == pB[2] && pA[3] == pB[3]) {
        return 1;
    }
    return 0;
}

/* Copies a built route's points into a player's route. */
void PlayBufferCopyRoute(PlayArtPlayer_t *pPlayer, PlayRouteBuild_t *pBuilt)
{
    unsigned int i;

    pPlayer->mUnknown4Word = pBuilt->mUnknown0;
    for (i = 0; i < pBuilt->mUnknown0; i++) {
        pPlayer->mUnknown1C[i] = pBuilt->mUnknown8[i];
    }
}

/* Loads a set entry's screen spots, player set and alignment spots into the buffer and, for a play
   index of 0 or more, the play and its routes; the play book's load flags ask for the set's
   positions (and the play's step lists) while it loads. */
static void _PlayBufferLoadPlay(PlayBuffer_t *pBuffer, int db, int entry, int play, PlayBookTeam_t *pTeam,
                                unsigned char positions)
{
    unsigned int flags = PlayBookGetLoadFlags();
    unsigned int load;
    int i;

    SelectTSBPPoints(db, entry, (FieldPoint_t *)pBuffer->mUnknownEF4);
    load = 1;
    if (positions) {
        load = 3;
    }
    PlayBookSetLoadFlags(load);
    LoadTSBPObject(db, entry, pTeam, &pBuffer->mUnknown4.mUnknown8);
    for (i = 0; i < 7; i++) {
        pBuffer->mUnknownF2C[i] = pTeam->mUnknown693C[i];
    }
    if (play >= 0) {
        PlayBookDbLoadPlay(db, entry, play, &pBuffer->mUnknownCE8);
        PlayArtLoadPlayRoutes(db, pBuffer->mUnknownCE8.mUnknown0, pBuffer->mUnknownF64);
        PlayBookClearLoadFlags(load);
        PlayBookSetLoadFlags(flags);
    }
}

/* Whether the play editor is available; always. */
unsigned char PlayBufferIsEnabled(void)
{
    return 1;
}

/* Copies the message for a store result (0 to 4) into the text. */
void PlayBufferGetErrorText(int err, char *pText)
{
    const char *apText[5] = {
        "no error found.",
        "this information already exists.",
        "there are too many formations in this playbook.",
        "there are too many plays in this playbook.",
        "unexpected error has occured.",
    };

    strcpy(pText, apText[err]);
}

/* Deletes a set entry's player set with its positions, alignment rows and slot groups, and its
   formation with the formation's set entries, then renumbers the playbook. */
void PlayBufferDeleteSet(int entry)
{
    int set = SelectColumnByKey(_PlayBuffer_iDb, 'LTES', 'TSBP', 'TSBP', entry);
    int formation;
    unsigned int player;

    for (player = 0; player < 7; player++) {
        int position;

        TDbCompilePerformOp(0, "use \x8c select 'PTES' into \x85 from 'PTES' where 'LTES' = \x85 and 'osop' = \x85\n",
                            _PlayBuffer_iDb, &position, set, player);
        _PlayBufferDeleteRows('GTES', 'PTES', position);
    }
    _PlayBufferDeleteRows('PTES', 'LTES', set);
    _PlayBufferDeleteRows('SGF', 'LTES', set);
    formation = _PlayBufferGetSetFormation(set);
    _PlayBufferDeleteRows('MFBP', 'MFBP', formation);
    _PlayBufferDeleteRows('TSBP', 'MFBP', formation);
    _PlayBufferDeleteRows('LTES', 'LTES', set);
    _PlayBufferRenumberFormations();
}

/* Writes the edited formation back: the set entry's screen spots, the formation name, each
   position's row and each position's alignment rows. */
void PlayBufferUpdate(PlayBuffer_t *pBuffer)
{
    Vec2_t spots[7];
    int entry = pBuffer->mUnknown4.mUnknown8.mUnknown0;
    unsigned int i;
    int err;

    _PlayBufferGetSpots(spots, pBuffer);
    if (_PlayBufferUpdateSetSpots(spots, entry) != 0) {
        return;
    }
    if (TDbCompilePerformOp(0, "use \x8c update 'MFBP' set 'eman' = \x88 where 'MFBP' = \x85\n",
                            _PlayBuffer_iDb, pBuffer->mUnknown4.mUnknownCB0, pBuffer->mUnknown4.mUnknown0) != 0) {
        return;
    }
    err = _PlayBufferUpdatePositions(&pBuffer->mUnknown4);
    for (i = 0; err == 0 && i < 7; i++) {
        PlayBookPosition_t *pPosition = PlayAlignGetPosition(&gPlayEditAlign, &pBuffer->mUnknown4, i);
        unsigned char angle;
        unsigned char turn;

        for (angle = 1; gPlayEditPositionCodes[angle - 1] != 0xFF; angle++) {
            if (gPlayEditPositionCodes[angle - 1] == pPosition->mUnknown9) {
                break;
            }
        }
        for (turn = 1; gPlayEditPositionCodes[turn - 1] != 0xFF; turn++) {
            if (gPlayEditPositionCodes[turn - 1] == pPosition->mUnknownA) {
                break;
            }
        }
        err = TDbCompilePerformOp(0, "use \x8c update 'GTES' set '___x' = \x86 and '___y' = \x86 and '__xf' = \x86 and '__yf' = \x86 and '_mna' = \x83 and 'mnaf' = \x83 where '_FGS' = \x85 and 'PTES' = \x85\n",
                                  _PlayBuffer_iDb, (double)pPosition->mUnknown10.mX, (double)pPosition->mUnknown10.mY,
                                  (double)pPosition->mUnknown18.mX, (double)pPosition->mUnknown18.mY, angle, turn,
                                  pPosition->mUnknown6, pPosition->mUnknownC);
    }
}

/* Whether a formation with the name exists. */
unsigned char PlayBufferFormationExists(char *pName)
{
    int count = 0;

    TDbCompilePerformOp(0, "use \x8c select count(*) into \x85 from 'MFBP' where 'eman' = \x88\n",
                        _PlayBuffer_iDb, &count, pName);
    return count != 0;
}

/* Cuts the trailing characters c off the string. */
static void _PlayBufferTrimRight(char *pString, char c)
{
    unsigned int length = strlen(pString);

    while (length != 0 && pString[length - 1] == c) {
        pString[--length] = 0;
    }
}

/* The stored formation name: the formation and set names joined by a dash, or the formation name
   alone when the set has no name or the formation is the special-teams formation. */
static void _PlayBufferMakeName(char *pName, char *pFormation, char *pSet)
{
    _PlayBufferTrimRight(pFormation, ' ');
    _PlayBufferTrimRight(pSet, ' ');
    if (strlen(pSet) != 0 && strcmp(pSet, "no_name") != 0 && strcmp(pFormation, "Special Teams") != 0) {
        sprintf(pName, "%s-%s", pFormation, pSet);
        return;
    }
    sprintf(pName, "%s", pFormation);
}

/* Snaps a formation spot to the editor's grid of 1.5 yards across; on the small field the spot is
   rounded across and lowered to the field's grid downfield. */
static void _PlayBufferSnapSpot(FieldPoint_t *pSpot)
{
    if (!gPlayEditSmallField) {
        pSpot->mX = (int)(pSpot->mX * (2.0f / 3.0f)) * 1.5f;
        return;
    }
    pSpot->mX = (int)((pSpot->mX + (pSpot->mX >= 0.0f ? 0.75f : -0.75f)) * (2.0f / 3.0f)) * 1.5f;
    if (pSpot->mX != 0.0f) {
        pSpot->mX -= pSpot->mX > 0.0f ? 0.75f : -0.75f;
    }
    pSpot->mY = (int)((pSpot->mY - 0.75f) * (2.0f / 3.0f)) * 1.5f + 1.625f;
}
