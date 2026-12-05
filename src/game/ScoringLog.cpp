/* Keeps the game's scoring summary: up to 40 scoring plays (type, yards, scorer ids, clock and both scores), each later completed with its conversion result, published under the tag 'MSSG';
   also writes a scoring play as a line of text. */
#include <stdio.h>
#include <string.h>
#include "game/GameClockGetTimerValue.h"
#include "game/TDbCompilePerformOp.h"
struct ScoringPlay_t {
    short mUnknown00;
    short mUnknown02;
    short mUnknown04;
    short mUnknown06;
    short mUnknown08;
    short mUnknown0A;
    short mUnknown0C;
    char mUnknown0E;
    char mUnknown0F;
    char mUnknown10;
    char mUnknown11;
    char mUnknown12;
};

struct ScoringLog_t {
    unsigned int mCount;
    ScoringPlay_t mRecords[40];
};

extern "C" {
int GameClockGetPeriod(void);
int DriveLogHasLongPlay(void);
void DriveLogSetHold(int value);
int DriveLogGetPlayerNum(int id);
int ScrmGetTeamScore(int a);
void ScrmStatAddLongScore(unsigned short team, int play);
int DbFnigWriteBlock(int tag, void *data);
}

ScoringLog_t gScoringLog;

/* Play-by-play line and scoring suffix (src/game/Possession.cpp). */
void FormatPlay(int type, short yards, unsigned short player, unsigned short other, char *pOut);
void FormatPlaySuffix(int type, short yards, unsigned short player, unsigned short other, char *pOut);

extern "C" void ScoringLogInit(void)
{
    int resume = 0;

    // FAKEMATCH: never-set flag; keeps the MSSG query string in .rodata (the device of PlayTrackInit,
    // owner-accepted 2026-11-14)
    if (resume) {
        TDbCompilePerformOp(0, "select 'MSSG' into \x89 from 'NIBG'\n", &gScoringLog);
    }
    gScoringLog.mCount = 0;
    DbFnigWriteBlock(0x4D535347, &gScoringLog);
}

extern "C" void ScoringLogReset(void)
{
    gScoringLog.mCount = 0;
    DbFnigWriteBlock(0x4D535347, &gScoringLog);
}

extern "C" void ScoringLogAddScore(int a, short b, int c, int d)
{
    if (a != 9) {
        DriveLogSetHold(1);
    }
    if (gScoringLog.mCount < 40) {
        int hi = (c >> 8) & 0xFF;
        gScoringLog.mRecords[gScoringLog.mCount].mUnknown10 = GameClockGetPeriod();
        gScoringLog.mRecords[gScoringLog.mCount].mUnknown00 = GameClockGetTimerValue(1);
        gScoringLog.mRecords[gScoringLog.mCount].mUnknown0E = a;
        gScoringLog.mRecords[gScoringLog.mCount].mUnknown02 = b;
        gScoringLog.mRecords[gScoringLog.mCount].mUnknown06 = DriveLogGetPlayerNum(c);
        gScoringLog.mRecords[gScoringLog.mCount].mUnknown0A = DriveLogGetPlayerNum(d);
        gScoringLog.mRecords[gScoringLog.mCount].mUnknown11 = ScrmGetTeamScore(1);
        gScoringLog.mRecords[gScoringLog.mCount].mUnknown12 = ScrmGetTeamScore(0);
        if ((a == 0 || a == 1 || a == 5) && DriveLogHasLongPlay()) {
            ScrmStatAddLongScore(hi, a);
        }
        gScoringLog.mRecords[gScoringLog.mCount].mUnknown0F = 13;
        gScoringLog.mCount++;
        DbFnigWriteBlock(0x4D535347, &gScoringLog);
    }
}

extern "C" void ScoringLogSetConversion(int a, int b, int c, int d)
{
    if (gScoringLog.mCount - 1 < 39) {
        gScoringLog.mRecords[gScoringLog.mCount - 1].mUnknown0F = a;
        gScoringLog.mRecords[gScoringLog.mCount - 1].mUnknown04 = b;
        gScoringLog.mRecords[gScoringLog.mCount - 1].mUnknown08 = DriveLogGetPlayerNum(c);
        gScoringLog.mRecords[gScoringLog.mCount - 1].mUnknown0C = DriveLogGetPlayerNum(d);
        gScoringLog.mRecords[gScoringLog.mCount - 1].mUnknown11 = ScrmGetTeamScore(1);
        gScoringLog.mRecords[gScoringLog.mCount - 1].mUnknown12 = ScrmGetTeamScore(0);
        DbFnigWriteBlock(0x4D535347, &gScoringLog);
    }
}

/* Writes scoring play index as "<team> <play>[ <conversion>] - m:ss". */
void ScoringLogGetText(int index, char *pOut, unsigned int size)
{
    ScoringPlay_t *pPlay = &gScoringLog.mRecords[index];
    int team;
    short yards;

    pOut[0] = 0;
    if ((unsigned short)pPlay->mUnknown06 != 0xFFFF
        && TDbCompilePerformOp(0, "select 'DIGT' into \x82 from 'AGLP' where 'DIGP' = \x82\n", &team,
                               (unsigned short)pPlay->mUnknown06) == 0
        && TDbCompilePerformOp(0, "select 'ANST' into \x88 from 'MAET' where 'DIGT' = \x82\n", pOut, team) == 0) {
        strcat(pOut, " ");
    }
    yards = pPlay->mUnknown02;
    if (yards == 0) {
        yards = 1;
    }
    FormatPlay((unsigned char)pPlay->mUnknown0E, yards, pPlay->mUnknown06, pPlay->mUnknown0A, pOut + strlen(pOut));
    if ((unsigned char)pPlay->mUnknown0F != 13) {
        FormatPlaySuffix((unsigned char)pPlay->mUnknown0F, pPlay->mUnknown04, pPlay->mUnknown08, pPlay->mUnknown0C,
                         pOut + strlen(pOut));
    }
    if (strlen(pOut) + 8 < size) {
        sprintf(pOut + strlen(pOut), " - %d:%02d", (unsigned short)pPlay->mUnknown00 / 60,
                (unsigned short)pPlay->mUnknown00 % 60);
    }
}
