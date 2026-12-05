/* The 'SRPT' module of the game database and the team-id helpers next to it: when the database
   modules start it reads every 'SRPT' row into a small table (four halfwords per row), drops the
   'SRPT' table from the database and keeps the game start and resume hooks it was given; it also
   deletes the cached rows of selected teams and finds unused team ids. */

#include "engine/dbutil.h"
#include "engine/llmemory.h"
#include "game/TDbCompilePerformOp.h"
#include "game/QueryStatus.h"

typedef struct DbSrptRow_t {
    unsigned short mEdrh;
    unsigned short mEdrl;
    unsigned short mCarh;
    unsigned short mCarl;
} DbSrptRow_t;

typedef struct DbSrptCallbacks_t {
    int (*mpBeginGameFunc)(int a, int b, int c, int d);
    int (*mpResumeGameFunc)(int a, int b, int c, int d);
} DbSrptCallbacks_t;

extern int TDbQryGetCount(int ref, unsigned short *pCount);
extern int TDbTblExists(int db, int tbl);
extern int DbCacheDeleteRows(int id, int a, int b);
int DbTatsCopyTblDestroy(int db, int tbl);

static const char _DbSrpt_szFetchTeamIdQuery[] = "fetch from \x8a 'DIGT' into \x82\n";
/* Used only by the removed functions that move a player to another team. */
static const char _DbSrpt_szSetPlayerTeamQuery[] = "update 'YALP' set 'DIGT' = \x82 where ('DIGP' = \x82)\n";
static const char _DbSrpt_szGetPlayerPositionQuery[] =
    "select 'SOPP' into \x82 from 'YALP' where ('DIGP' = \x82)\n";
static const char _DbSrpt_szDeclareSrptQuery[] = "declare \x8a cursor for select * from 'SRPT'\n";
static const char _DbSrpt_szFetchSrptQuery[] =
    "fetch from \x8a 'TRPT' into \x82 and 'EDRH' into \x81 and 'EDRL' into \x81 and 'CARH' into "
    "\x81 and 'CARL' into \x81\n";
/* Used only by the removed function that flags the teams of a type that hold a slot. */
static const char _DbSrpt_szDeclareTeamsByTypeQuery[] =
    "declare \x8a cursor for select * from 'MAET' where ('PYTT' = \x82) or ('TEFT' = \x83)\n";
static const char _DbSrpt_szCountTeamSlotsQuery[] =
    "select count(*) into \x81 from 'MTTS' where 'DIGT' = \x82\n";
static const char _DbSrpt_szSetTeamFlagQuery[] = "update 'MAET' set 'OLFT' = \x83 where ('DIGT' = \x82)\n";
static const char _DbSrpt_szDeclareTeamsByFlagQuery[] =
    "declare \x8a cursor for select * from 'MAET' where ('OLFT' = \x83)\n";
static const char _DbSrpt_szDeclareTeamsByFlagTypeQuery[] =
    "declare \x8a cursor for select * from 'MAET' where ('OLFT' = \x83) and (('PYTT' = \x82) or "
    "('TEFT' = \x83))\n";
static const char _DbSrpt_szDeclareTeamIdsQuery[] =
    "use \x8c declare \x8a cursor for select * from \x8c order by 'DIGT' asc\n";
/* Used only by the removed function that sets a team's 'SIVT' value. */
static const char _DbSrpt_szSetTeamSivtQuery[] = "update 'MAET' set 'SIVT' = \x82 where ('DIGT' = \x82)\n";
/* Used only by the removed functions that count a team's coaches and read a coach's user flag. */
static const char _DbSrpt_szCountTeamCoachesQuery[] =
    "select count(*) into \x81 from TBL_COACH where ('DIGT' = \x82)\n";
static const char _DbSrpt_szGetCoachUserFlagQuery[] =
    "select COL_COACH_FLAGUSER into \x83 from TBL_COACH where ('DIGT' = \x82)\n";
/* Used only by the removed functions that walk a team's players in 'pedd' order. */
static const char _DbSrpt_szDeclareTeamPlayersQuery[] =
    "declare \x8a cursor for select * from \x8c where ('DIGT' = \x82) order by 'pedd' asc\n";
static const char _DbSrpt_szFetchPlayerPositionQuery[] =
    "fetch from \x8a 'DIGP' into \x82 and 'SOPP' into \x82\n";
/* Used only by the removed function that empties a table. */
static const char _DbSrpt_szDeleteTableQuery[] = "delete from \x8c\n";
/* Used only by the removed function that writes a team's eleven ratings. */
static const char _DbSrpt_szSetTeamRatingsQuery[] =
    "update 'MAET' set 'BQRT' = \x82 and 'BRRT' = \x82 and 'RRWT' = \x82 and 'LORT' = \x82 and "
    "'LDRT' = \x82 and 'BLRT' = \x82 and 'BDRT' = \x82 and 'FORT' = \x82 and 'EDRT' = \x82 and "
    "'TSRT' = \x82 and 'VORT' = \x82 where ('DIGT' = \x82)\n";
/* Used only by the removed function that updates a team's season record. */
static const char _DbSrpt_szGetWeekTypeQuery[] = "select COL_SEAS_WEEKTYPE into \x82 from TBL_SEASON_INFO\n";
static const char _DbSrpt_szGetTeamSeasonQuery[] =
    "select COL_TEAM_SEASWINS into \x82 and COL_TEAM_SEASLOSSES into \x82 and COL_TEAM_SEASTIES "
    "into \x82 and COL_TEAM_SEASWINPCT into \x82 and COL_TEAM_SEASPOINTSFOR into \x82 and 'APST' "
    "into \x82 and COL_TEAM_SEASHOMEWINS into \x82 and COL_TEAM_SEASHOMELOSSES into \x82 and "
    "COL_TEAM_SEASHOMETIES into \x82 and COL_TEAM_SEASAWAYWINS into \x82 and "
    "COL_TEAM_SEASAWAYLOSSES into \x82 and COL_TEAM_SEASAWAYTIES into \x82 and "
    "COL_TEAM_SEASCONFWINS into \x82 and COL_TEAM_SEASCONFLOSSES into \x82 and "
    "COL_TEAM_SEASCONFTIES into \x82 and COL_TEAM_SEASCONFWINPCT into \x82 and "
    "COL_TEAM_SEASCONFPOINTSFOR into \x82 and 'APCT' into \x82 and COL_TEAM_SEASNONCONFWINS into "
    "\x82 and COL_TEAM_SEASNONCONFLOSSES into \x82 and COL_TEAM_SEASNONCONFTIES into \x82 and "
    "COL_TEAM_SEASDIVWINS into \x82 and COL_TEAM_SEASDIVLOSSES into \x82 and 'idst' into \x82 "
    "and COL_TEAM_SEASDIVWINPCT into \x82 and COL_TEAM_SEASDIVPOINTSFOR into \x82 and "
    "COL_TEAM_SEASDIVPOINTSAGAINST into \x82 and COL_TEAM_SEASCURRSTREAK into \x82 and "
    "COL_TEAM_SEASLONGWINSTREAK into \x82 and COL_TEAM_SEASBIGWINMARGIN into \x82 and "
    "COL_TEAM_SEASBIGLOSSMARGIN into \x82 from 'MAET' where ('DIGT' = \x82)\n";
static const char _DbSrpt_szSetTeamSeasonQuery[] =
    "update 'MAET' set COL_TEAM_SEASWINS = \x82 and COL_TEAM_SEASLOSSES = \x82 and "
    "COL_TEAM_SEASTIES = \x82 and COL_TEAM_SEASWINPCT = \x82 and COL_TEAM_SEASPOINTSFOR = \x82 "
    "and 'APST' = \x82 and COL_TEAM_SEASHOMEWINS = \x82 and COL_TEAM_SEASHOMELOSSES = \x82 and "
    "COL_TEAM_SEASHOMETIES = \x82 and COL_TEAM_SEASAWAYWINS = \x82 and COL_TEAM_SEASAWAYLOSSES = "
    "\x82 and COL_TEAM_SEASAWAYTIES = \x82 and COL_TEAM_SEASCONFWINS = \x82 and "
    "COL_TEAM_SEASCONFLOSSES = \x82 and COL_TEAM_SEASCONFTIES = \x82 and COL_TEAM_SEASCONFWINPCT "
    "= \x82 and COL_TEAM_SEASCONFPOINTSFOR = \x82 and 'APCT' = \x82 and COL_TEAM_SEASNONCONFWINS "
    "= \x82 and COL_TEAM_SEASNONCONFLOSSES = \x82 and COL_TEAM_SEASNONCONFTIES = \x82 and "
    "COL_TEAM_SEASDIVWINS = \x82 and COL_TEAM_SEASDIVLOSSES = \x82 and 'idst' = \x82 and "
    "COL_TEAM_SEASDIVWINPCT = \x82 and COL_TEAM_SEASDIVPOINTSFOR = \x82 and "
    "COL_TEAM_SEASDIVPOINTSAGAINST = \x82 and COL_TEAM_SEASCURRSTREAK = \x82 and "
    "COL_TEAM_SEASLONGWINSTREAK = \x82 and COL_TEAM_SEASBIGWINMARGIN = \x82 and "
    "COL_TEAM_SEASBIGLOSSMARGIN = \x82 where ('DIGT' = \x82)\n";
/* Used only by the removed function that ranks the teams' offense and defense. */
static const char _DbSrpt_szDeclareTeamStatRangeQuery[] =
    "declare \x8a cursor for select * from TBL_TEAMSTAT_SEASON where ('DIGT' >= \x82) and "
    "('DIGT' <= \x82)\n";
static const char _DbSrpt_szFetchTeamYardsQuery[] =
    "fetch from \x8a 'DIGT' into \x82 and 'post' into \x82 and 'rost' into \x82 and "
    "COL_TEAMSTAT_DEFPASSYARDS into \x82 and COL_TEAMSTAT_DEFRUSHYARDS into \x82\n";
static const char _DbSrpt_szGetTeamRecordQuery[] =
    "select COL_TEAM_SEASWINS into \x82 and COL_TEAM_SEASLOSSES into \x82 and COL_TEAM_SEASTIES "
    "into \x82 from 'MAET' where ('DIGT' = \x82)\n";
static const char _DbSrpt_szSetTeamPrevRanksQuery[] =
    "update 'MAET' set COL_TEAM_PREVWEEKOFFRANK = \x81 and COL_TEAM_PREVWEEKDEFRANK = \x81 where "
    "('DIGT' = \x82)\n";
// FAKEMATCH: stand-in for the removed team-ranking function, whose body is not recovered; the
// target keeps only its constant pool (the signed and unsigned int-to-float biases and 0.0f)
static float _DbSrptGetWinRatio(int wins, unsigned int games)
{
    float ratio = (float)wins / (float)games;

    if (ratio < 0.0f) {
        ratio = 0.0f;
    }
    return ratio;
}
/* Used only by the removed function that moves a player to a team and sets his years with it. */
static const char _DbSrpt_szSetPlayerTeamYearsQuery[] =
    "update 'YALP' set 'DIGT' = \x82 and COL_PLYR_CONSECYEARSWITHTEAM = \x82 where ('DIGP' = "
    "\x82)\n";
/* Used only by the removed function that walks a player's depth-chart rows. */
static const char _DbSrpt_szDeclarePlayerDepthQuery[] =
    "declare \x8a cursor for select * from 'THCD' where ('DIGP' = \x82)\n";
static const char _DbSrpt_szFetchDepthPositionQuery[] = "fetch from \x8a 'SOPP' into \x82\n";
/* Used only by the removed function that renumbers the order of a table's team rows. */
static const char _DbSrpt_szFetchTableTeamQuery[] =
    "fetch from \x8a \x8c.'DIGT' into \x82 and \x8c.'ANDT' into \x88\n";
static const char _DbSrpt_szSetTableTeamOrderQuery[] =
    "update \x8c set \x8c.'DROT' = \x81 where (\x8c.'DIGT' = \x82)\n";

/* Used only by the removed function that recomputes a team's ratings: the weight of each of the
   29 positions in each of the 11 team ratings. */
static short _DbSrpt_aasRatingWeights[29][11] = {
    {100, 0, 0, 0, 0, 0, 0, 24, 0, 0, 13},
    {0, 90, 0, 0, 0, 0, 0, 23, 0, 0, 11},
    {0, 10, 0, 0, 0, 0, 0, 1, 0, 0, 0},
    {0, 0, 41, 0, 0, 0, 0, 13, 0, 0, 6},
    {0, 0, 39, 0, 0, 0, 0, 11, 0, 0, 6},
    {0, 0, 10, 0, 0, 0, 0, 3, 0, 0, 0},
    {0, 0, 10, 0, 0, 0, 0, 3, 0, 0, 2},
    {0, 0, 0, 24, 0, 0, 0, 6, 0, 0, 3},
    {0, 0, 0, 19, 0, 0, 0, 4, 0, 0, 2},
    {0, 0, 0, 19, 0, 0, 0, 4, 0, 0, 2},
    {0, 0, 0, 19, 0, 0, 0, 4, 0, 0, 2},
    {0, 0, 0, 19, 0, 0, 0, 4, 0, 0, 2},
    {0, 0, 0, 0, 33, 0, 0, 0, 10, 0, 5},
    {0, 0, 0, 0, 33, 0, 0, 0, 10, 0, 5},
    {0, 0, 0, 0, 34, 0, 0, 0, 12, 0, 6},
    {0, 0, 0, 0, 0, 32, 0, 0, 9, 0, 5},
    {0, 0, 0, 0, 0, 36, 0, 0, 12, 0, 5},
    {0, 0, 0, 0, 0, 32, 0, 0, 9, 0, 5},
    {0, 0, 0, 0, 0, 0, 27, 0, 10, 0, 5},
    {0, 0, 0, 0, 0, 0, 27, 0, 10, 0, 5},
    {0, 0, 0, 0, 0, 0, 23, 0, 9, 0, 4},
    {0, 0, 0, 0, 0, 0, 23, 0, 9, 0, 4},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 37, 1},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 25, 1},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 19, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 19, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
};

static DbSrptRow_t _DbSrpt_aRows[11];
static unsigned char _DbSrpt_bHasTable = 0;
static int (*_DbSrpt_pBeginGameFunc)(int a, int b, int c, int d) = 0;
static int (*_DbSrpt_pResumeGameFunc)(int a, int b, int c, int d) = 0;

int DbSrptDeleteCursorTeams(struct QueryCursor cursor, int a)
{
    unsigned short total;
    int *pIds;
    int id;
    int status;
    unsigned short count;
    unsigned short i;

    pIds = 0;
    status = TDbQryGetCount(cursor.mUnknown0, &total);
    if (status == 0) {
        pIds = DbUtilAlloc(total * 4, 0);
    }
    count = 0;
    if (status == 0) {
        while (status == 0) {
            status = TDbCompilePerformOp(0, _DbSrpt_szFetchTeamIdQuery, &cursor, &id);
            if (status == 0) {
                pIds[count] = id;
                count++;
            }
        }
        if (QUERY_STATUS_ACCEPTED(status) == 1) {
            status = 0;
        }
        if (status == 0) {
            for (i = 0; i < count; i++) {
                status = DbCacheDeleteRows(pIds[i], 0, a);
                if (status != 0) {
                    break;
                }
            }
        }
    }
    if (pIds != 0) {
        DbUtilFree(pIds);
    }
    return status;
}

int DbSrptModuleInit(DbSrptCallbacks_t *pCallbacks)
{
    struct QueryCursor cursor;
    int status = 0;
    int index;
    unsigned short a;
    unsigned short b;
    unsigned short c;
    unsigned short d;

    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    status = TDbCompilePerformOp(0, _DbSrpt_szDeclareSrptQuery, &cursor);
    while (status == 0) {
        status = TDbCompilePerformOp(0, _DbSrpt_szFetchSrptQuery, &cursor, &index, &a, &b, &c, &d);
        if (status == 0) {
            _DbSrpt_aRows[index].mEdrh = a;
            _DbSrpt_aRows[index].mEdrl = b;
            _DbSrpt_aRows[index].mCarh = c;
            _DbSrpt_aRows[index].mCarl = d;
        }
    }
    if (QUERY_STATUS_ACCEPTED(status) == 1) {
        if (cursor.mUnknown0 != 0) {
            status = TDbSQLDestroyCursor(&cursor);
        } else {
            status = 0;
        }
    } else if (cursor.mUnknown0 != 0) {
        TDbSQLDestroyCursor(&cursor);
    }
    if (status == 0) {
        status = DbTatsCopyTblDestroy(0, 0x53525054);
    } else {
        DbTatsCopyTblDestroy(0, 0x53525054);
    }
    _DbSrpt_bHasTable = 0;
    if (status == 0) {
        _DbSrpt_bHasTable = TDbTblExists(0, 0x53525054) == 0;
        if (pCallbacks != 0) {
            _DbSrpt_pBeginGameFunc = pCallbacks->mpBeginGameFunc;
            _DbSrpt_pResumeGameFunc = pCallbacks->mpResumeGameFunc;
        }
    }
    return status;
}

void DbSrptModuleShutdown(void)
{
    MemFill((char *)_DbSrpt_aRows, 88, 0, 4);
    _DbSrpt_bHasTable = 0;
    _DbSrpt_pBeginGameFunc = 0;
    _DbSrpt_pResumeGameFunc = 0;
}

int DbSrptDeleteUnflaggedTeams(int a)
{
    struct QueryCursor cursor;
    int status = 0;

    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    status = TDbCompilePerformOp(0, _DbSrpt_szDeclareTeamsByFlagQuery, &cursor, 0);
    if (status == 0) {
        status = DbSrptDeleteCursorTeams(cursor, a);
    }
    if (QUERY_STATUS_ACCEPTED(status) == 1) {
        if (cursor.mUnknown0 != 0) {
            status = TDbSQLDestroyCursor(&cursor);
        } else {
            status = 0;
        }
    } else if (cursor.mUnknown0 != 0) {
        TDbSQLDestroyCursor(&cursor);
    }
    return status;
}

int DbSrptDeleteUnflaggedTypedTeams(int a)
{
    struct QueryCursor cursor;
    int status = 0;

    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    status = TDbCompilePerformOp(0, _DbSrpt_szDeclareTeamsByFlagTypeQuery, &cursor, 0, 5, 1);
    if (status == 0) {
        status = DbSrptDeleteCursorTeams(cursor, a);
    }
    if (QUERY_STATUS_ACCEPTED(status) == 1) {
        if (cursor.mUnknown0 != 0) {
            status = TDbSQLDestroyCursor(&cursor);
        } else {
            status = 0;
        }
    } else if (cursor.mUnknown0 != 0) {
        TDbSQLDestroyCursor(&cursor);
    }
    return status;
}

int DbFindUnusedTeamIds(int db, int tbl, int *pIds, unsigned short *pCount)
{
    struct QueryCursor cursor;
    int status = 0;
    int id;
    int prev;
    int next;
    int last;
    unsigned short count;

    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    status = TDbCompilePerformOp(0, _DbSrpt_szDeclareTeamIdsQuery, db, &cursor, tbl);
    prev = -1;
    next = -1;
    last = 1023;
    count = 0;
    while (status == 0 && count < *pCount) {
        status = TDbCompilePerformOp(0, _DbSrpt_szFetchTeamIdQuery, &cursor, &id);
        if (status == 0) {
            if (id > prev + 1) {
                next = prev + 1;
                while (status == 0 && next < id) {
                    if (count < *pCount && next <= 1008) {
                        pIds[count] = next;
                        count++;
                        next++;
                    } else {
                        break;
                    }
                }
            }
            if (next > id) {
                last = next;
            } else {
                last = id;
            }
            prev = id;
        }
    }
    if (QUERY_STATUS_ACCEPTED(status) == 1) {
        if (cursor.mUnknown0 != 0) {
            status = TDbSQLDestroyCursor(&cursor);
        } else {
            status = 0;
        }
    } else if (cursor.mUnknown0 != 0) {
        TDbSQLDestroyCursor(&cursor);
    }
    if (status == 0 && count < *pCount) {
        if (last == 1023) {
            next = 0;
        } else {
            next = last + 1;
        }
        while (count < *pCount) {
            if (next <= 1008) {
                pIds[count] = next;
                count++;
                next++;
            } else {
                break;
            }
        }
    }
    *pCount = count;
    return status;
}

int DbSrptBeginGame(int a, int b, int c, int d)
{
    int err = 0;

    if (_DbSrpt_pBeginGameFunc != 0) {
        err = _DbSrpt_pBeginGameFunc(a, b, c, d);
    }
    return err;
}

int DbSrptResumeGame(int a, int b, int c, int d)
{
    int err = 0;

    if (_DbSrpt_pResumeGameFunc != 0) {
        err = _DbSrpt_pResumeGameFunc(a, b, c, d);
    }
    return err;
}

