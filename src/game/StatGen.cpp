/* Stat generator module support: creates the clock-seeded random-number
   stream the StatGen module uses while it runs and deletes it when the
   module shuts down, and holds the record of the game the stat generator
   simulates. Of the simulation itself the game keeps no code: the team
   set-up and score-saving functions below are linked out, and only their
   database query strings remain after the code, with the simulation
   tables in the data. */
#include "game/StatGen.h"
#include "game/TDbCompilePerformOp.h"
#include "engine/rand.h"

/* One team of the simulated game: its id, the ten team ratings read from
   the team table, and the per-game counters the simulation clears. */
typedef struct StatGenTeam_t {
    int mId;
    int mRatings[10];
    int unk_0x2C;
    int unk_0x30;
    int unk_0x34;
    int unk_0x38;
    int unk_0x3C;
    int mScore;
    int unk_0x44;
    int unk_0x48;
    int unk_0x4C;
    int unk_0x50;
    int unk_0x54;
    int unk_0x58;
    unsigned char unk_0x5C[0x13B0 - 0x5C];
} StatGenTeam_t;

/* The simulated game: both teams, then the game state, among it the
   overtime flag the final score is saved with. */
typedef struct StatGenGame_t {
    StatGenTeam_t mTeams[2];
    unsigned char unk_0x2760[0x277C - 0x2760];
    unsigned char mOvertime;
    unsigned char unk_0x277D[0x27D4 - 0x277D];
} StatGenGame_t;

void StatGenTeamLoadRoster(StatGenTeam_t *pTeam, int id);
int StatGenGetWeek(void);
int StatGenGetFirstPlayoffWeek(void);

static void *_StatGen_pRandomStream = 0;

static StatGenGame_t _StatGen_sGame;

/* One player slot of a formation: position code and depth-chart rank. */
typedef struct StatGenSlot_t {
    unsigned char mPosition;
    unsigned char mDepth;
} StatGenSlot_t;

/* One player that shares in a simulated stat: depth-chart rank, position code, slot among the
   players of that position, and the share added to the rating-weighted part. */
typedef struct StatGenShare_t {
    unsigned char mDepth;
    unsigned char mPosition;
    unsigned char mSlot;
    unsigned char mShare;
} StatGenShare_t;

/* A rating that weights a stat share and the rating value that counts as no bonus. */
typedef struct StatGenRating_t {
    int mRating;
    int mBase;
} StatGenRating_t;

/* The tables of the simulation: formations, and for each simulated stat the players that share
   in it with the ratings that weight them. Only the linked-out simulation uses them. */
StatGenSlot_t _StatGen_aOffenseFormations[2][11] = {
    {{0, 0}, {1, 0}, {2, 0}, {3, 0}, {3, 1}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {8, 0}, {9, 0}},
    {{0, 0}, {3, 0}, {3, 1}, {3, 2}, {3, 3}, {3, 4}, {5, 0}, {6, 0}, {7, 0}, {8, 0}, {9, 0}}
};

StatGenSlot_t _StatGen_aPuntFormation[11] = {
    {20, 0}, {0, 1}, {1, 1}, {1, 2}, {3, 2}, {3, 3}, {5, 0}, {6, 0},
    {7, 0}, {8, 0}, {9, 0}
};

StatGenSlot_t _StatGen_aKickFormations[2][11] = {
    {{0, 1}, {19, 0}, {4, 1}, {3, 0}, {3, 1}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {8, 0}, {9, 0}},
    {{21, 0}, {21, 1}, {4, 1}, {3, 5}, {14, 1}, {13, 1}, {18, 1}, {16, 2}, {17, 1}, {11, 1}, {9, 1}}
};

StatGenSlot_t _StatGen_aDefenseFormations[7][11] = {
    {{10, 0}, {12, 0}, {12, 1}, {11, 0}, {13, 0}, {14, 0}, {15, 0}, {16, 0}, {16, 1}, {18, 0}, {17, 0}},
    {{10, 0}, {12, 0}, {11, 0}, {13, 0}, {14, 0}, {14, 1}, {15, 0}, {16, 0}, {16, 1}, {18, 0}, {17, 0}},
    {{10, 0}, {12, 0}, {12, 1}, {11, 0}, {18, 1}, {14, 0}, {16, 2}, {16, 0}, {16, 1}, {18, 0}, {17, 0}},
    {{22, 0}, {12, 0}, {12, 1}, {11, 0}, {13, 0}, {14, 0}, {15, 0}, {16, 0}, {16, 1}, {18, 0}, {17, 0}},
    {{23, 0}, {3, 4}, {4, 1}, {3, 5}, {14, 1}, {15, 1}, {18, 1}, {16, 2}, {17, 1}, {11, 1}, {9, 1}},
    {{10, 1}, {12, 1}, {12, 2}, {11, 1}, {13, 1}, {14, 1}, {15, 1}, {16, 1}, {16, 2}, {18, 1}, {17, 1}},
    {{10, 1}, {12, 1}, {11, 1}, {13, 1}, {14, 2}, {14, 3}, {15, 1}, {16, 1}, {16, 2}, {18, 1}, {17, 1}}
};

StatGenRating_t _StatGen_aPassRatings[3] = {
    {3, 192}, {3, 226}, {4, 198}
};

StatGenShare_t _StatGen_aPassShares[8] = {
    {0, 3, 0, 29}, {0, 3, 1, 27}, {0, 4, 0, 14}, {0, 1, 0, 8}, {1, 3, 2, 8}, {0, 2, 0, 11},
    {1, 3, 3, 5}, {1, 3, 4, 3}
};

StatGenRating_t _StatGen_aRushRatings[3] = {
    {2, 217}, {4, 224}, {4, 240}
};

StatGenShare_t _StatGen_aRushShares[4] = {
    {0, 1, 0, 25}, {2, 1, 1, 10}, {0, 2, 0, 9}, {0, 0, 0, 9}
};

StatGenRating_t _StatGen_aRunTackleRatings[3] = {
    {2, 200}, {4, 218}, {4, 218}
};

StatGenShare_t _StatGen_aRunTackleSharesAlt[6] = {
    {0, 10, 0, 16}, {0, 11, 0, 16}, {0, 12, 0, 11}, {0, 12, 1, 10}, {0, 13, 0, 19}, {0, 15, 0, 20}
};

StatGenShare_t _StatGen_aRunTackleShares[7] = {
    {0, 10, 0, 15}, {0, 11, 0, 15}, {0, 12, 0, 11}, {0, 13, 0, 20}, {0, 15, 0, 21}, {1, 14, 0, 5},
    {1, 14, 1, 5}
};

StatGenRating_t _StatGen_aSackRatings[3] = {
    {2, 216}, {5, 200}, {4, 220}
};

StatGenShare_t _StatGen_aSackSharesAlt[4] = {
    {0, 10, 0, 16}, {0, 11, 0, 16}, {0, 12, 0, 11}, {0, 12, 1, 11}
};

StatGenShare_t _StatGen_aSackShares[3] = {
    {0, 10, 0, 16}, {0, 11, 0, 16}, {0, 12, 0, 11}
};

StatGenRating_t _StatGen_aPassTackleRatings[3] = {
    {2, 216}, {5, 200}, {4, 218}
};

StatGenShare_t _StatGen_aPassTackleSharesAlt[9] = {
    {0, 10, 0, 15}, {0, 11, 0, 15}, {0, 12, 0, 11}, {0, 12, 1, 10}, {0, 13, 0, 17}, {0, 14, 0, 19},
    {0, 15, 0, 17}, {0, 18, 0, 7}, {0, 17, 0, 3}
};

StatGenShare_t _StatGen_aPassTackleShares[9] = {
    {0, 10, 0, 15}, {0, 11, 0, 15}, {0, 12, 0, 11}, {0, 13, 0, 17}, {0, 14, 0, 19}, {1, 14, 1, 19},
    {0, 15, 0, 17}, {0, 18, 0, 7}, {0, 17, 0, 5}
};

StatGenRating_t _StatGen_aCoverageRatings[3] = {
    {5, 212}, {8, 176}, {4, 212}
};

StatGenShare_t _StatGen_aCoverageSharesAlt[9] = {
    {0, 13, 0, 17}, {0, 14, 0, 10}, {0, 15, 0, 17}, {0, 16, 0, 12}, {0, 16, 1, 12}, {2, 16, 2, 8},
    {0, 17, 0, 17}, {0, 18, 0, 15}, {2, 18, 1, 5}
};

StatGenShare_t _StatGen_aCoverageShares[10] = {
    {0, 13, 0, 17}, {0, 14, 0, 10}, {1, 14, 1, 9}, {0, 15, 0, 17}, {0, 16, 0, 12}, {0, 16, 1, 12},
    {2, 16, 2, 8}, {0, 17, 0, 17}, {0, 18, 0, 15}, {2, 18, 1, 5}
};

int _StatGen_aiPositionGroup[10] = {
    0, 1, 1, 2, 1, 1, 4, 3, 1, 4
};

int _StatGen_aiGainSteps[11] = {
    -16, -13, -12, -9, -5, -2, 1, 5, 8, 12, 255
};

void StatGenTeamInit(StatGenTeam_t *pTeam, int id, unsigned char flag)
{
    pTeam->mId = id;
    StatGenTeamLoadRoster(pTeam, id);
    TDbCompilePerformOp(0, "select 'FORT' into \x82 and 'EDRT' into \x82 and 'BDRT' into \x82 and 'LDRT' into \x82 and 'BLRT' into \x82 and 'BQRT' into \x82 and 'BRRT' into \x82 and 'RRWT' into \x82 and 'LORT' into \x82 and 'TSRT' into \x82 from 'MAET' where 'DIGT' = \x82\n",
                        &pTeam->mRatings[0], &pTeam->mRatings[1], &pTeam->mRatings[2], &pTeam->mRatings[3],
                        &pTeam->mRatings[4], &pTeam->mRatings[5], &pTeam->mRatings[6], &pTeam->mRatings[7],
                        &pTeam->mRatings[8], &pTeam->mRatings[9], id);
    pTeam->unk_0x2C = 0x100;
    pTeam->unk_0x30 = 0;
    pTeam->unk_0x34 = 0x100;
    pTeam->unk_0x38 = 0;
    if (StatGenGetWeek() < StatGenGetFirstPlayoffWeek() + 3 && flag == 1) {
        if (StatGenGetWeek() < StatGenGetFirstPlayoffWeek()) {
            pTeam->mRatings[0] /= 2;
            pTeam->mRatings[1] /= 2;
        } else {
            pTeam->mRatings[0] = 0;
            pTeam->mRatings[1] = 0;
        }
    }
    pTeam->unk_0x3C = 0;
    pTeam->mScore = 0;
    pTeam->unk_0x4C = 0;
    pTeam->unk_0x48 = 0;
    pTeam->unk_0x50 = 0;
    pTeam->unk_0x44 = 0;
    pTeam->unk_0x54 = 0;
    pTeam->unk_0x58 = 0;
}

void StatGenSaveQuarterScores(int quarter, unsigned char home, unsigned char away)
{
    int game = 0;

    TDbCompilePerformOp(0, "select 'MNGS' into \x82 from 'FNIG'\n", &game);
    TDbCompilePerformOp(0, "insert into TBL_WEEK_QTRSCORES set 'CSHG' = \x80 and 'CSAG' = \x80 and 'RTQG' = \x82 and 'MNGS' = \x82\n",
                        home, away, quarter, game);
}

void StatGenSaveFinalScore(StatGenGame_t *pGame)
{
    TDbCompilePerformOp(0, "update 'FNIG' set 'CSHG' = \x82 and 'CSAG' = \x82 and 'RTQG' = \x82 and 'TOFG' = \x83\n",
                        pGame->mTeams[0].mScore, pGame->mTeams[1].mScore, 6, pGame->mOvertime);
}

int StatGenGetWeek(void)
{
    int week;

    if (TDbCompilePerformOp(0, "select COL_SEAS_WEEKNUM into \x82 from TBL_SEASON_INFO\n", &week) != 0) {
        return 0;
    }
    return week;
}

int StatGenGetFirstPlayoffWeek(void)
{
    int week;

    if (TDbCompilePerformOp(0, "select COL_SEAS_FIRSTPLAYOFFWEEKNUM into \x82 from TBL_SEASON_INFO\n", &week) != 0) {
        return 0;
    }
    return week;
}

void StatGenCreateRandomStream(void)
{
    _StatGen_pRandomStream = MathNewRandomStream(0, MathGetRandomSeed());
}

int StatGenDestroyRandomStream(void)
{
    int result = MathDelRandomStream(_StatGen_pRandomStream);
    _StatGen_pRandomStream = 0;
    return result;
}
