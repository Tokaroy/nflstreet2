/* The team depth chart: which player fills each of the 14 roster slots of both teams, loaded from
   and saved to the roster tables, and the edits the depth-chart screen makes (cycling, swapping,
   committing and cancelling). */
#include "game/MiniGameC.h"
#include "game/FELoop.h"
#include "game/Object_8008044C.h"
#include "game/DepthChart.h"
#include "game/AutoDepth.h"
#include "game/DepthChartSide.h"
#include <string.h>

extern "C" {
int PlayerDbGetId(Object_8008044C *pObject);
int PlayerDbSeekOriginalId(Object_8008044C *pObject, int a, int *pResult);
int PlayerDbGetPortraitId(Object_8008044C *pObject);
int PlayerDbGetBoostedRating(Object_8008044C *pObject, int a);
int FormationGetByIndex(int a, int b);
int *FormationLineupFetchUser(int a, int b);
int FormationLineupSwapAllUser(int a, int b, int c, int d);
int FormationLineupCommitTeam(int a);
int FormationLineupRevertTeam(int a);
int FormationLineupFillTeam(int a, int *values);
int FormationLineupReset(void);
int PlyrGetAbilityName(int a, int b, int c);
int MiniGameIsEnabled(void);
int GameTextGetAwayTeam(void);
int GameTextGetHomeTeam(void);
int DbThcdSetSlotPlayer(int tag, int a, int b, int c);
}

static Object_8008044C _DepthChart_sPlayerCursor;
static int _DepthChart_aWorking[2][14];
static int _DepthChart_aCommitted[2][14];
static int _DepthChart_aSpotSlot[2][7];

static int _DepthChart_aSpotToSlot[2][7] = {
    {11, 8, 10, 7, 13, 9, 12},
    {2, 4, 5, 6, 3, 0, 1},
};
static int _DepthChart_aSlotRatings[14][3] = {
    {6, 2, 0}, {2, 4, 0}, {3, 4, 1}, {3, 4, 1}, {7, 0, 4}, {7, 0, 4}, {7, 0, 4},
    {9, 5, 4}, {9, 5, 4}, {5, 8, 4}, {5, 8, 4}, {8, 5, 4}, {8, 5, 4}, {8, 5, 4},
};

/* Pending slot for each row of _DepthChart_aWorking; 7 means none. */
static int _DepthChart_aPending[2] = {7, 7};
static unsigned char _DepthChart_bNeedsLoad = 1;
static unsigned char _DepthChart_bOpen = 0;

extern "C" {
void DepthChartGetPlayerName(int a, int b, int c)
{
    PlayerDbGetLastName(&_DepthChart_sPlayerCursor, (char *)a, b);
}

void DepthChartSetSpotSlot(int kind, int index, int value)
{
    _DepthChart_aSpotSlot[kind][index] = value;
}

void DepthChartGetSpotStatNames(int a, int kind, int index, int d, DepthChartText_t *p0, DepthChartText_t *p1, DepthChartText_t *p2)
{
    PlyrGetAbilityName(_DepthChart_aSlotRatings[_DepthChart_aSpotSlot[kind][index]][0], p0->mUnknown8, p0->mUnknown4);
    PlyrGetAbilityName(_DepthChart_aSlotRatings[_DepthChart_aSpotSlot[kind][index]][1], p1->mUnknown8, p1->mUnknown4);
    PlyrGetAbilityName(_DepthChart_aSlotRatings[_DepthChart_aSpotSlot[kind][index]][2], p2->mUnknown8, p2->mUnknown4);
}

void DepthChartGetSpotPlayer(int a, int kind, int index, int key, int e, DepthChartText_t *pPair, int *pValues, int *pResult)
{
    int handle;
    int *list;
    unsigned char i;

    if (kind == 1) {
        handle = FormationGetByIndex(e, 1);
    } else {
        handle = FormationGetByIndex(e, 0);
    }
    list = FormationLineupFetchUser(handle, a);
    if (list != 0) {
        if (PlayerDbSeekId(&_DepthChart_sPlayerCursor, list[_DepthChart_aSpotSlot[kind][key]], 0) != 0) {
            DepthChartGetPlayerName(pPair->mUnknown8, pPair->mUnknown4, 1);
            for (i = 0; i <= 2; i++) {
                pValues[i] = PlayerDbGetBoostedRating(&_DepthChart_sPlayerCursor, _DepthChart_aSlotRatings[_DepthChart_aSpotSlot[kind][index]][i]);
            }
            *pResult = PlayerDbGetPortraitId(&_DepthChart_sPlayerCursor);
        }
    }
}

int DepthChartCanSwapSpots(int a, int kind, int index0, int index1, int unused)
{
    return FormationLineupSwapAllUser(kind == 1, a, _DepthChart_aSpotSlot[kind][index0], _DepthChart_aSpotSlot[kind][index1]);
}

void DepthChartCyclePending(int group, int kind, int slot, int code, int a, int b)
{
    int step;
    int row;

    step = code == 1 ? 1 : (code == 3 ? -1 : 0);
    slot--;
    row = kind == 1;
    if (_DepthChart_aPending[group] == 7) {
        _DepthChart_aPending[group] = slot;
    }
    _DepthChart_aPending[group] = (_DepthChart_aPending[group] + step + 7) % 7;
    PlayerDbSeekId(&_DepthChart_sPlayerCursor, _DepthChart_aWorking[group][_DepthChart_aSpotToSlot[row][_DepthChart_aPending[group]]], 0);
    DepthChartGetPlayerName(a, b, 1);
}

void DepthChartRevertSide(int group)
{
    int i;

    for (i = 0; i < 14; i++) {
        _DepthChart_aWorking[group][i] = _DepthChart_aCommitted[group][i];
    }
    _DepthChart_aPending[group] = 7;
}

void DepthChartGetSideNames(int group, int kind, DepthChartText_t **pPairs)
{
    int row = kind == 1;
    int i;

    for (i = 0; i < 7; i++) {
        PlayerDbSeekId(&_DepthChart_sPlayerCursor, _DepthChart_aWorking[group][_DepthChart_aSpotToSlot[row][i]], 0);
        DepthChartGetPlayerName(pPairs[i]->mUnknown8, pPairs[i]->mUnknown4, 1);
    }
}

void DepthChartSwapPending(int group, int kind, int slot)
{
    int current;
    int row;
    int from;
    int to;
    int temp;

    slot--;
    if (slot < 0 || slot > 6) {
        return;
    }
    current = _DepthChart_aPending[group];
    if (current == 7) {
        return;
    }
    row = kind == 1;
    if (slot != current) {
        from = _DepthChart_aSpotToSlot[row][slot];
        to = _DepthChart_aSpotToSlot[row][current];
        temp = _DepthChart_aWorking[group][from];
        _DepthChart_aWorking[group][from] = _DepthChart_aWorking[group][to];
        _DepthChart_aWorking[group][to] = temp;
    }
    _DepthChart_aPending[group] = 7;
}

int DepthChartCommit(int group)
{
    int i;

    for (i = 0; i < 14; i++) {
        _DepthChart_aCommitted[group][i] = _DepthChart_aWorking[group][i];
    }
    return FormationLineupCommitTeam(group);
}

int DepthChartCancel(int group)
{
    int i;

    for (i = 0; i < 14; i++) {
        _DepthChart_aWorking[group][i] = _DepthChart_aCommitted[group][i];
    }
    return FormationLineupRevertTeam(group);
}

void DepthChartAutoFill(int group, int *list, int value)
{
    if (MiniGameIsEnabled()) {
        MiniGameGetCurrent()->FillDepthChart(value, list, _DepthChart_aCommitted[group]);
    } else {
        AutoDepthFillChart(value, list, _DepthChart_aCommitted[group]);
    }
    FormationLineupFillTeam(group, _DepthChart_aCommitted[group]);
    FormationLineupCommitTeam(group);
}

void DepthChartAutoFillEx(int group, int *list, int value, int a, int b)
{
    if (MiniGameIsEnabled()) {
        MiniGameGetCurrent()->AutoFillDepthChart(value, list, _DepthChart_aCommitted[group], a, b);
    } else {
        AutoDepthFillChart(value, list, _DepthChart_aCommitted[group]);
    }
    FormationLineupFillTeam(group, _DepthChart_aCommitted[group]);
    FormationLineupCommitTeam(group);
}

unsigned char DepthChartGetEntry(int group, int index, int *pValue)
{
    unsigned char loaded = _DepthChart_bNeedsLoad;

    *pValue = _DepthChart_aCommitted[group][index];
    return loaded;
}

void DepthChartSetEntryPair(int group, int value, int index0, int index1)
{
    _DepthChart_aCommitted[group][index0] = value;
    _DepthChart_aCommitted[group][index1] = value;
}

int DepthChartFindPlayer(int group, int value, int *pFirst, int *pSecond)
{
    int found;
    unsigned char i;

    *pSecond = 0xFF;
    *pFirst = 0xFF;
    found = 0;
    for (i = 0; i < 7; i++) {
        if (_DepthChart_aCommitted[group][i] == value) {
            *pFirst = i;
            break;
        }
    }
    for (i = 7; i < 14; i++) {
        if (_DepthChart_aCommitted[group][i] == value) {
            *pSecond = i;
            break;
        }
    }
    if (*pFirst != 0xFF && *pSecond != 0xFF) {
        found = 1;
    }
    return found;
}

void DepthChartSetSide(int group, int *values)
{
    int i;

    for (i = 0; i < 14; i++) {
        _DepthChart_aCommitted[group][i] = values[i];
    }
}

void DepthChartGetSide(int group, DepthChartSide_t *pRecord)
{
    int i;

    for (i = 0; i < 14; i++) {
        pRecord->mUnknown[i] = _DepthChart_aCommitted[group][i];
    }
}

void DepthChartLoad(int reset)
{
    _DepthChart_bOpen = 1;
    if (FELoopIsMainFEActive()) {
        Desc_8008044C desc;
        int *p;

        desc.mUnknown0 = 1;
        PlayerCursorOpen(&_DepthChart_sPlayerCursor, &desc, 0x54415453);
        _DepthChart_bNeedsLoad = 1;
        if (reset) {
            FormationLineupReset();
            p = _DepthChart_aPending;
            do {
                *p = 7;
                p++;
            } while (p <= &_DepthChart_aPending[1]);
            memset(_DepthChart_aWorking, 0, sizeof(_DepthChart_aWorking));
            memset(_DepthChart_aCommitted, 0, sizeof(_DepthChart_aCommitted));
        }
    } else {
        PlayerCursorOpenDefault(&_DepthChart_sPlayerCursor, 0);
        if (_DepthChart_bNeedsLoad) {
            Object_8008044C cursor;
            Desc_8008044C desc;
            int ids[2];
            unsigned char group;
            int i;

            ids[0] = GameTextGetHomeTeam();
            ids[1] = GameTextGetAwayTeam();
            for (group = 0; group <= 1; group++) {
                desc.mUnknown0 = 1;
                desc.mUnknown4 = 1;
                desc.mUnknown8 = ids[group];
                PlayerCursorOpenDefault(&cursor, &desc);
                for (i = 0; i < 14; i++) {
                    PlayerDbSeekOriginalId(&cursor, _DepthChart_aCommitted[group][i], 0);
                    _DepthChart_aWorking[group][i] = _DepthChart_aCommitted[group][i] = PlayerDbGetId(&cursor);
                }
                PlayerCursorClose(&cursor);
            }
        }
        _DepthChart_bNeedsLoad = 0;
        FormationLineupCommitTeam(0);
        FormationLineupCommitTeam(1);
    }
}

void DepthChartSave(void)
{
    _DepthChart_bOpen = 0;
    PlayerCursorClose(&_DepthChart_sPlayerCursor);
    if (!FELoopIsMainFEActive()) {
        int ids[2];
        unsigned char group;
        int i;

        ids[0] = GameTextGetHomeTeam();
        ids[1] = GameTextGetAwayTeam();
        for (group = 0; group <= 1; group++) {
            for (i = 0; i <= 13; i++) {
                DbThcdSetSlotPlayer(0x54484344, ids[group], _DepthChart_aCommitted[group][i], i);
            }
        }
    }
}
}
