/* The 'MTTS' table of the game database (one row per team slot: slot 'UNLS', team 'DIGT' and
   the slot's team details) and the module that keeps the per-player and per-team column sets:
   it fills and updates the 'MTTS' rows, walks them against the 'MAET' teams, reads and writes
   one column of a 'DIGP' or 'DIGT' row by its column code, and runs the game start and resume
   hooks of the module. */

#include "engine/ctype.h"
#include "engine/dbteams.h"
#include "engine/tdbext.h"
#include "engine/dbutil.h"
#include "engine/TDbLoad.h"
#include "engine/cu_80229270.h"

#include "engine/DbNiomModeFuncs.h"
#include "engine/llmemory.h"
#include "engine/rand.h"
#include "engine/MemAlloc.h"
#include "game/TDbCompilePerformOp.h"
#include "game/QueryStatus.h"
#include "engine/t3db.h"
#include "engine/t3db_cols.h"
#include "game/DbUserSetCurrent.h"

#include <string.h>

struct CardStreamTarget;
struct SaveStreamOps_t;
#include "engine/DbUserEntry.h"
extern char gDbYalpCropWeights[];
extern char *_DbEvas_pFileName;
extern int _DbEvas_iMode;
extern int _DbEvas_iSize;
extern int _DbUser_iSize;
extern char *_DbUser_pFileName;
extern int _DbUser_iMode;
extern int _DbUser_iCurrent;
extern unsigned char _DbUser_iCount;
extern DbUserEntry_t _DbUser_aEntries[];
extern int TDbSave(int handle, int a, int b);
extern int TDbInsertRow(int db, int tbl, TDbColLiteral_t *pCols, void *pRes, int a);
extern int TDbLoadFromFile(int db, int file, char *pName, int mode, TDbIODevice_t *pDevice);
extern TDbIODevice_t tdbiofioCallback;
extern int TDbTblDestroy(int db, int tbl);
signed char DbUserFindIndex(int key);

extern int DbYalpLoadWeightTable(void *p, int tag);
extern int DbThcdSetLineup(int a, int *p, int c);
int DbResetGameInfo(void);
extern int DbUserFindIdByDb(int key);
extern int DbUserGetCurrent(void);
extern void DbOccpModuleShutdown(void);
int DbUserGetDb(int key);
extern const int _DbUser_aDbIds[2];
int DbSrptDeleteCursorTeams(struct QueryCursor cursor, int a);
extern int TDbQryGetCount(int ref, unsigned short *pCount);
extern int DbCacheDeleteRows(int id, int a, int b);
extern int TDbExists(int db);
extern int TDbTblExists(int db, int tbl);
extern int TDbTblColEnum(int db, int tbl, TDbColInfo_801F9AB8 *pCols, unsigned int *pCount);
extern int TDbTblColExists(int db, int tbl, int col);
int DbTatsCopyTblDestroy(int db, int tbl);
int DbLoadConferenceIds(void);
int DbLoadDivisionIds(void);
int DbLoadTeamList(void);
int DbLeagueLoad(void);
void DbLeagueFree(void);

void DbBuildPendingNodeList(void *pPairs);
void DbAssignPendingNodeIds(void);
int DbLoadTeamDepthChart(int key, int mode);
int DbThcdSetEntry(int a, int b, int c, int row, int value);
unsigned short DbThcdGetMaxDepth(int index);

#include "engine/DbNiomHandlers.h"

typedef struct DbMttsCursor_t {
    unsigned short mUnknown0;
    int mUnknown4;
} DbMttsCursor_t;

int DbMttsApplySlotTeams(DbMttsCursor_t *p, struct QueryCursor cursor, unsigned int tables, int flags);
extern int DbCacheGetTableId(int index);
extern int DbCacheCopyRows(unsigned short id, int key, int value, int db, int mode,
                           unsigned int tableMask, int flags);
extern int DbCacheOpen(int key, unsigned short *pId);
extern int DbCacheClose(unsigned short id);
extern int DbLockAcquire(void);
extern int DbLockRelease(void);

/* Ends a column list for TDbInsertRow. */
static inline void _DbMttsEndColumnList(TDbColLiteral_t *pCol)
{
    pCol->mId = -1;
    pCol->mTableId = -1;
    pCol->mUnknown0 = 0;
}

typedef struct DbMttsCallbacks_t {
    int (*mpUnknown0)(int a, int b, int c, int d);
    int (*mpUnknown4)(int a, int b, int c, int d);
} DbMttsCallbacks_t;

typedef struct DbSrptCallbacks_t {
    int (*mpUnknown0)(int a, int b, int c, int d);
    int (*mpUnknown4)(int a, int b, int c, int d);
} DbSrptCallbacks_t;

extern int (*_DbNiom_pEndFunc)(void);
extern void *_DbNiom_pLoadFunc;
extern void *_DbNiom_pResetFunc;
extern void (*_DbNiom_pCallback)(int);
extern int _DbNiom_iCallbackArg;
extern unsigned char _DbNiom_bModeActive;
extern unsigned char _DbNiom_bEnding;
extern int (*_DbNiom_pModeEnd)(void);
extern int (*_DbNiom_pModeLoad)(void **ppData, void *p);
extern int (*_DbNiom_pModeReset)(int a, int b);
extern int (*_DbNiom_pModeResume)(void);
extern int (*_DbNiom_pModeFn16)(void);
extern int TDbQryGetSingleRow(int db, TDbSQLTableRef_t *pTableRefs, TDbExpr_t *pWhere,
                       TDbColLiteral_t *pCols);
extern int TDbQrySetFirstRow(int db, TDbSQLTableRef_t *pTableRefs, TDbExpr_t *pWhere,
                       TDbColLiteral_t *pCols, void *pResult, int callback);
extern int TDbQryUpdateExpr(int db, TDbSQLTableRef_t *pTables, TDbExpr_t *pWhere,
                            unsigned long long *pKeys, TDbExpr_t *pTerms, void *pRes, int cb);
extern int DbOccpModuleInit(int a);

static const char _DbMtts_szInsertSlotQuery[] =
    "insert into 'MTTS' set 'UNLS' = \x82 and 'DIGT' = \x82 and 'DIOT' = \x82 and 'PYTT' = \x82 "
    "and 'IRDT' = \x82 and 'DIGC' = \x82 and 'DIGD' = \x82 and 'NSID' = \x82 and 'DIGU' = \x82 "
    "and 'AMDT' = \x82\n";
static const char _DbMtts_szDeleteSlotsQuery[] = "delete from 'MTTS'\n";
/* Used only by the removed function that appends a slot after the highest slot id. */
static const char _DbMtts_szGetMaxSlotQuery[] = "select max('UNLS') into \x82 from 'MTTS'\n";
/* Used only by the removed function that deletes one slot. */
static const char _DbMtts_szDeleteSlotQuery[] = "delete from 'MTTS' where ('UNLS' = \x82)\n";
/* Used only by the removed function that finds the slot of a team. */
static const char _DbMtts_szDeclareTeamSlotQuery[] =
    "declare \x8a cursor for select * from 'MTTS' where ('DIGT' = \x82)\n";
static const char _DbMtts_szFetchSlotIdQuery[] = "fetch from \x8a 'UNLS' into \x82\n";
static const char _DbMtts_szSetSlotTeamQuery[] =
    "update 'MTTS' set 'DIGT' = \x82 and 'DIOT' = \x82 and 'PYTT' = \x82 and 'IRDT' = \x82 where "
    "('UNLS' = \x82)\n";
/* Used only by the removed function that sets a slot's team, original team and type. */
static const char _DbMtts_szSetSlotTeamTypeQuery[] =
    "update 'MTTS' set 'DIGT' = \x82 and 'DIOT' = \x82 and 'PYTT' = \x82 where ('UNLS' = \x82)\n";
static const char _DbMtts_szSetSlotDetailsQuery[] =
    "update 'MTTS' set 'DIGC' = \x82 and 'DIGD' = \x82 and 'NSID' = \x82 where ('UNLS' = \x82)\n";
/* Used only by the removed functions that set and clear a slot's network user id. */
static const char _DbMtts_szSetSlotNetIdQuery[] =
    "update 'MTTS' set COL_USER_NETID = \x82 where ('UNLS' = \x82)\n";
/* Used only by the removed function that walks every slot and moves its team to a new id in a table. */
static const char _DbMtts_szDeclareAllSlotsQuery[] = "declare \x8a cursor for select * from 'MTTS'\n";
static const char _DbMtts_szFetchSlotTeamsQuery[] =
    "fetch from \x8a 'UNLS' into \x82 and 'DIGT' into \x82 and 'DIOT' into \x82\n";
static const char _DbMtts_szSetSlotTeamIdQuery[] = "update 'MTTS' set 'DIGT' = \x82 where ('UNLS' = \x82)\n";
static const char _DbMtts_szSetTableTeamIdQuery[] = "update \x8c set 'DIGT' = \x82 where ('DIGT' = \x82)\n";
static const char _DbMtts_szFetchSlotQuery[] =
    "fetch from \x8a 'UNLS' into \x82 and 'DIGT' into \x82 and 'DIOT' into \x82 and 'PYTT' into "
    "\x82 and 'IRDT' into \x82 and 'DIGC' into \x82 and 'DIGD' into \x82 and 'NSID' into \x82 "
    "and 'AMDT' into \x82\n";
static const char _DbMtts_szGetTeamTeftQuery[] = "select 'TEFT' into \x83 from 'MAET' where 'DIGT' = \x82\n";
static const char _DbMtts_szCountTatsTeamQuery[] =
    "use 'TATS' select count(*) into \x81 from 'MAET' where 'DIGT' = \x82\n";
static const char _DbMtts_szSetSlotTeamAppliedQuery[] =
    "update 'MTTS' set 'DIGT' = \x82 and 'AMDT' = \x82 where ('UNLS' = \x82)\n";
static const char _DbMtts_szGetTeamDetailsQuery[] =
    "select 'DIGC' into \x82 and 'DIGD' into \x82 and 'NSID' into \x82 from 'MAET' where ('DIGT' "
    "= \x82)\n";
static const char _DbMtts_szSetTeamDetailsQuery[] =
    "update 'MAET' set 'DIGC' = \x82 and 'DIGD' = \x82 and 'NSID' = \x82 where ('DIGT' = \x82)\n";
/* Used only by the removed functions that open a cursor on one slot. */
static const char _DbMtts_szDeclareSlotQuery[] =
    "declare \x8a cursor for select * from 'MTTS' where ('UNLS' = \x82)\n";
static const char _DbMtts_szDeclareSlotCursorQuery[] =
    "declare \x8a cursor for select * from 'MTTS' order by 'UNLS'\n";
/* Used only by the removed function that clears the slots' applied-table masks. */
static const char _DbMtts_szFetchSlotAppliedQuery[] =
    "fetch from \x8a 'UNLS' into \x82 and 'DIGT' into \x82 and 'AMDT' into \x82\n";
static const char _DbMtts_szSetSlotAppliedQuery[] = "update 'MTTS' set 'AMDT' = \x82 where ('UNLS' = \x82)\n";
static const char _DbMtts_szDeleteTableQuery[] = "delete from \x8c\n";
static const char _DbMtts_szDeleteRpstQuery[] = "delete from 'RPST'\n";
static const char _DbMtts_szDeleteDrstQuery[] = "delete from 'DRST'\n";

/* The player game-stat tables, the one player table set. */
static int _DbMtts_aPlayerTables[5] = { 0x464F4750, 0x4C4F4750, 0x45444750, 0x494B4750, 0x504B4750 };
/* Player table index of a column by the third letter of its name (a-z), 0xFF for none. */
static unsigned char _DbMtts_aLetterTableIndex[26] = {
    0x00, 0xFF, 0x00, 0x02, 0xFF, 0xFF, 0x05, 0xFF, 0xFF, 0xFF, 0x03, 0x02, 0xFF,
    0xFF, 0x01, 0x03, 0xFF, 0x04, 0x02, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

static TDbColLiteral_t *_DbMtts_apPlayerColumnList[5];
static unsigned char _DbMtts_aPlayerColumnCounts[5];

static int *_DbMtts_apPlayerTableSets[1] = { _DbMtts_aPlayerTables };
static unsigned char _DbMtts_aPlayerTableCounts[1] = { 5 };
static TDbColLiteral_t **_DbMtts_appPlayerColumnLists[1] = { _DbMtts_apPlayerColumnList };
static unsigned char *_DbMtts_apPlayerColumnCounts[1] = { _DbMtts_aPlayerColumnCounts };
static int _DbMtts_aTeamTables[1] = { 0x41475354 };
static TDbColLiteral_t *_DbMtts_apTeamColumnList[1] = { 0 };
static int (*_DbMtts_pBeginGameFunc)(int a, int b, int c, int d) = 0;
static int (*_DbMtts_pResumeGameFunc)(int a, int b, int c, int d) = 0;
static unsigned char _DbMtts_aTeamColumnCounts[1];

int DbNiomCloseCursor(void);
int DbMttsOpenCursor(int a, DbMttsCursor_t **ppOut);
int DbMttsReadSlots(DbMttsCursor_t *p, int a, int b);
int DbMttsCloseCursor(DbMttsCursor_t *p);
int DbMttsResumeGameTables(void);
int DbMttsClearGameTables(void);
void DbUtilRandomInit(void);
void DbUtilRandomShutdown(void);
int DbUtilRandomRange(unsigned int low, unsigned int high);
void *DbUslpAllocNodes(void);
void DbUslpFreeNodes(void *p);
void DbUslpClearLists(void);
void *DbUslpAllocEntries(void);
void DbUslpFreeEntries(void *p);
void DbUslpCloseSlotCursor(void);
int DbUslpFilterNone(int a);
int DbUslpSetFilter1(int (*pCallback)(int a));
int DbUslpSetFilter2(int (*pCallback)(int a));































































































































































/* prototypes of the db functions in 0x80229270-0x8022F428 (dbocmt.c to dbuser.c) */
int DbOcmtRenumber(void);
int DbOcmtModuleInit(void);
void DbOcmtModuleShutdown(void);
int DbOcmtInsert(int a, int b);
int DbOcmtClear(void);
int DbOptionsModuleInit(void);
void DbOptionsModuleShutdown(void);
int DbOptionsSetTpom(int column, int value);
int DbNiomInit(void);
void DbNiomShutdown(void);
void DbNiomSetHandlers(DbNiomHandlers_t *p);
int DbNiomIsModeActive(void);
int DbNiomBeginMode(int *p);
int DbNiomEndMode(void);
int DbNiomRunCallback(void);
int DbNiomOpenCursor(int a);
int DbNiomReadCursor(int a, int b);
int DbNiomCloseCursor(void);
int DbNiomReadOnce(int a, int b);
void DbNiomSetModeFuncs(DbNiomModeFuncs_t *pFuncs);
void DbNiomClearModeFuncs(void);
int DbNiomModeLoad(void **ppData, void *p);
int DbNiomModeReset(int a, int b);
int DbNiomModeResume(void);
int DbYalpModuleInit(void);
int DbYalpModuleShutdown(void);
float DbYalpGetLowRating(int index);
float DbYalpGetHighRating(int index);
float DbYalpGetRatingWeight(int index, int item);
float DbYalpGetWeightSum(int index);
int DbYalpBeginGame(void);
int DbYalpResumeGame(void);
void DbSplpModuleShutdown(void);
int DbMttsInsertSlot(int a);
int DbMttsResetSlots(unsigned int count);
int DbMttsSetSlotTeam(int a, int b, int c, int d, int e);
int DbMttsSetSlotDetails(int a, int b, int c, int d);
int DbMttsInsertTeamRow(int key, int unused, int col, int value, int index);
int DbMttsBuildColumnList(int db, TDbColLiteral_t **ppCols, unsigned char *pCount);
int DbMttsGetColumnUpdateKind(unsigned int value);
int DbMttsHandleTableFull(int a, int b);
int DbMttsInsertPlayerRow(int key, int unused, int col, int value, int set, int index);
int DbMttsModuleInit(DbMttsCallbacks_t *pCallbacks);
void DbMttsModuleShutdown(void);
int DbMttsResumeGameTables(void);
int DbMttsClearGameTables(void);
int DbMttsBeginGame(int a, int b, int c, int d);
int DbMttsResumeGame(int a, int b, int c, int d);
int DbSrptDeleteCursorTeams(struct QueryCursor cursor, int a);
int DbSrptModuleInit(DbSrptCallbacks_t *pCallbacks);
void DbSrptModuleShutdown(void);
int DbSrptDeleteUnflaggedTeams(int a);
int DbSrptDeleteUnflaggedTypedTeams(int a);
int DbFindUnusedTeamIds(int db, int tbl, int *pIds, unsigned short *pCount);
int DbSrptBeginGame(int a, int b, int c, int d);
int DbSrptResumeGame(int a, int b, int c, int d);
void DbUtilRandomInit(void);
void DbUtilRandomShutdown(void);
int DbUtilRandomRange(unsigned int low, unsigned int high);
void DbUtilSetHeap(int a);
void *DbUtilAlloc(int size, int a);
void DbUtilFree(void *p);
void *DbUslpAllocNodes(void);
void DbUslpFreeNodes(void *p);
void DbBuildPendingNodeList(void *pPairs);
void DbUslpClearLists(void);
void *DbUslpAllocEntries(void);
void DbUslpFreeEntries(void *p);
int DbUslpOpenSlotCursor(int a, int b, int c);
void DbUslpCloseSlotCursor(void);
void DbUslpApplyStoredSlots(void);
int DbUslpFilterNone(int a);
int DbUslpModuleInit(void);
int DbUslpModuleShutdown(void);
int DbUslpResetFilter1(void);
int DbUslpSetFilter1(int (*pCallback)(int a));
int DbUslpSetFilter2(int (*pCallback)(int a));
int DbUslpRunStep(int a, int b, int c, void *pPairs, int action, int mode);
int DbUslpFillSlots(int a, int b, int c, void *pPairs, int mode);
int DbUslpFinish(void);
unsigned short DbUslpGetSlotPlayer(unsigned char key);
int DbOpenDepthChartCursor(int a, int b, int mode);
int DbCloseDepthChartCursor(void);
int DbLoadTeamDepthChart(int key, int mode);
int DbThcdModuleInit(void);
void DbThcdModuleShutdown(void);
unsigned short DbThcdGetMaxDepth(int index);
int DbThcdSetEntry(int a, int b, int c, int row, int value);
int DbThcdGetFallbackPosition(int row, int column);
int DbThcdBeginGame(int home, int away, int mode, int arg);
int DbThcdResumeGame(int home, int away, int homeCshg, int awayCsag);
int DbThcdSetSlotPlayer(int a, int b, int c, int key);
int DbThcdSetLineup(int a, int *p, int tag);
int DbThcdSetLineups(int a, int *b, int c, int *d, int e);
int DbFnigModuleInit(int *p);
void DbFnigModuleShutdown(void);
int DbResetGameInfo(void);
int DbFnigSetHomeTeam(int value);
int DbFnigSetAwayTeam(int value);
int DbFnigSetHomeOffPlaybook(int value);
int DbFnigSetHomeDefPlaybook(int value);
int DbFnigSetAwayOffPlaybook(int value);
int DbFnigSetAwayDefPlaybook(int value);
int DbFnigSetCshg(int value);
int DbFnigSetCsag(int value);
int DbFnigWriteBlock(int a, void *p);
int DbFnigCopyGamePlayers(int a, int b);
int DbFnigGetHomeTeam(void);
int DbFnigGetAwayTeam(void);
int DbLoadConferenceIds(void);
void DbLeagueFreeConferences(void);
int DbLoadDivisionIds(void);
void DbLeagueFreeDivisions(void);
int DbLoadTeamList(void);
void DbLeagueFreeTeams(void);
int DbLeagueModuleInit(void);
void DbLeagueModuleShutdown(void);
int DbLeagueLoad(void);
void DbLeagueFree(void);
int DbEvasModuleInit(void);
void DbEvasModuleShutdown(void);
int DbEvasInit(int a, const char *pName, int b);
void DbEvasShutdown(void);
int DbEvasLoad(void);
int DbEvasLoadStream(struct CardStreamTarget *pTarget, struct SaveStreamOps_t *pOps);
int DbEvasSaveStream(void *pTarget, struct SaveStreamOps_t *pOps);
int DbEvasUnload(void);
int DbTatsCopyInit(int a, const char *pName, int b);
void DbTatsCopyShutdown(void);
int DbTatsCopyOpen(void);
int DbTatsCopyClose(void);
int DbTatsCopyTable(int a, int b);
int DbTatsCopyTblDestroy(int db, int tbl);
int DbTatsCopyAllTables(int db, int a, int b);
int DbFileInit(const char *pName);
void DbFileShutdown(void);
int DbFileTblLoad(int db, int file);
int DbFileTblDestroy(int db, int tbl);
int DbUserNewId(void);
int DbUserInit(int a, const char *pName, int b);
void DbUserShutdown(void);
int DbUserCreate(void);
void DbUserDelete(int key);
void DbUserReset(int key);
int DbUserGetCount(void);
int DbUserGetId(int index);
signed char DbUserFindIndex(int key);
int DbUserGetDb(int key);

int DbMttsInsertSlot(int a)
{
    // FAKEMATCH: the last variadic 0 comes from a local so its constant is loaded first.
    int zero = 0;

    return TDbCompilePerformOp(0, _DbMtts_szInsertSlotQuery, a, 1023, 1023, 31, -1, 3, 15, 7, -1, zero);
}

int DbMttsResetSlots(unsigned int count)
{
    int err = TDbCompilePerformOp(0, _DbMtts_szDeleteSlotsQuery);

    if (err == 0) {
        int id = 0;
        unsigned short i;

        for (i = 0; i < count; i++) {
            if ((err = DbMttsInsertSlot(id)) == 0) {
                id++;
            } else {
                break;
            }
        }
    }
    return err;
}

int DbMttsSetSlotTeam(int a, int b, int c, int d, int e)
{
    return TDbCompilePerformOp(0, _DbMtts_szSetSlotTeamQuery, b, c, d, e, a);
}

int DbMttsSetSlotDetails(int a, int b, int c, int d)
{
    return TDbCompilePerformOp(0, _DbMtts_szSetSlotDetailsQuery, b, c, d, a);
}

int DbMttsOpenCursor(int a, DbMttsCursor_t **ppOut)
{
    int err = DbLockAcquire();
    DbMttsCursor_t *p = DbUtilAlloc(8, 0);

    p->mUnknown4 = a;
    p->mUnknown0 = -1;
    if (err == 0) {
        err = DbCacheOpen(0, &p->mUnknown0);
    }
    if (err == 0) {
        *ppOut = p;
    } else {
        DbMttsCloseCursor(p);
        *ppOut = 0;
    }
    return err;
}

typedef void (*DbMttsSlotFunc)(int team, int type, unsigned int *pMask, int *pFlags);

#define DBMTTS_BIT(set, i) (((unsigned char *)&(set))[(i) >> 3] & (1 << ((i) & 7)))

/* Walks the 'MTTS' rows of the open cursor: for each slot whose team is not a
   placeholder, copies the slot team's rows into the cache, writes the team and its
   applied table bits back to the slot, and fills the team's 'DIGC', 'DIGD' and 'NSID'
   defaults from 'MAET'. */
int DbMttsApplySlotTeams(DbMttsCursor_t *p, struct QueryCursor cursor, unsigned int tables, int flags)
{
    unsigned short n;
    unsigned short count;
    unsigned char teft;
    unsigned short rows;
    unsigned int inTats;
    unsigned int inTeams;
    int slot;
    int team;
    int oldTeam;
    int type;
    int res;
    int digc;
    int digd;
    int nsid;
    unsigned int applied;
    unsigned int mask;
    int db;
    int newDigc;
    int newDigd;
    int newNsid;
    int err;
    int *pIds;
    int opened;

    count = 0;
    err = 0;
    pIds = 0;
    if (flags & 0x01000000) {
        err = TDbQryGetCount(cursor.mUnknown0, &n);
        if (err == 0) {
            count = n;
            pIds = DbUtilAlloc(n * 4, 0);
            err = DbFindUnusedTeamIds(0, 0x4D414554, pIds, &count);
        }
    }
    inTats = 0;
    inTeams = 0;
    if (err == 0) {
        unsigned short i;

        for (i = 0; i < 3; i++) {
            unsigned int bit = DBMTTS_BIT(tables, i);

            if (bit == (1 << (i & 7))) {
                if (TDbTblExists(0x54415453, DbCacheGetTableId(i)) == 0) {
                    ((unsigned char *)&inTats)[i >> 3] |= bit;
                } else {
                    ((unsigned char *)&inTeams)[i >> 3] |= bit;
                }
            }
        }
    }
    opened = 0;
    if (DbTeamsIsOpen() == 0) {
        err = DbTeamsOpen();
        opened = err == 0;
    }
    if (err == 0) {
        // FAKEMATCH: the first fetch output's address in a pointer local set before the row loop, so loop.c keeps the target's hoisted addresses; the same output is passed.
        int *pSlot = &slot;

        do {
            err = TDbCompilePerformOp(0, _DbMtts_szFetchSlotQuery, &cursor, pSlot, &team, &oldTeam, &type, &res,
                                      &digc, &digd, &nsid, &applied);
            if (err != 0) {
                break;
            }
            err = TDbCompilePerformOp(0, _DbMtts_szGetTeamTeftQuery, &teft, team);
            if (QUERY_STATUS_ACCEPTED(err) == 1) {
                if (err != 0) {
                    teft = 0;
                    err = 0;
                }
            }
            if (err != 0) {
                break;
            }
            if (type != 5 && teft == 0) {
                mask = tables & ~applied;
                if ((DbMttsSlotFunc)p->mUnknown4 != 0) {
                    ((DbMttsSlotFunc)p->mUnknown4)(team, type, &mask, &flags);
                }
                if (mask != 0) {
                    if ((((unsigned char *)&flags)[0] & 1) && team == oldTeam) {
                        unsigned short j;

                        for (j = 0; j < count; j++) {
                            if (pIds[j] != 1023) {
                                team = pIds[j];
                                pIds[j] = 1023;
                                break;
                            }
                        }
                    }
                    err = TDbCompilePerformOp(0, _DbMtts_szCountTatsTeamQuery, &rows, oldTeam);
                    if (err != 0) {
                        break;
                    }
                    if (rows != 0) {
                        if (inTats & mask) {
                            err = DbCacheCopyRows(p->mUnknown0, oldTeam, team, 0x54415453, 1,
                                                  inTats & mask, flags);
                        }
                        if (err != 0) {
                            break;
                        }
                        if (inTeams & mask) {
                            err = DbTeamsLoad(res, &db);
                            if (err != 0) {
                                break;
                            }
                            err = DbCacheCopyRows(p->mUnknown0, 1023, team, db, 0, inTeams & mask,
                                                  flags);
                        }
                    } else {
                        err = DbTeamsLoad(res, &db);
                        if (err != 0) {
                            break;
                        }
                        err = DbCacheCopyRows(p->mUnknown0, 1023, team, db, 0, mask, flags);
                    }
                    if (err != 0) {
                        break;
                    }
                    err = TDbCompilePerformOp(0, _DbMtts_szSetSlotTeamAppliedQuery, team, applied | mask, slot);
                }
            }
            if (err != 0) {
                break;
            }
            err = TDbCompilePerformOp(0, _DbMtts_szGetTeamDetailsQuery, &newDigc, &newDigd, &newNsid, team);
            if (digc == 3) {
                digc = newDigc;
            }
            if (digd == 15) {
                digd = newDigd;
            }
            if (nsid == 7) {
                nsid = newNsid;
            }
            if (err != 0) {
                break;
            }
            err = DbMttsSetSlotDetails(slot, digc, digd, nsid);
            if (err != 0) {
                break;
            }
            err = TDbCompilePerformOp(0, _DbMtts_szSetTeamDetailsQuery, digc, digd, nsid, team);
            if (err != 0) {
                break;
            }
            err = DbNiomRunCallback();
        } while (err == 0);
        if (QUERY_STATUS_ACCEPTED(err) == 1) {
            err = 0;
        }
    }
    if (opened == 1) {
        if (err == 0) {
            err = DbTeamsClose();
        } else {
            DbTeamsClose();
        }
    }
    if (pIds != 0) {
        DbUtilFree(pIds);
    }
    return err;
}

/* Opens a cursor over the 'MTTS' team-slot rows in slot order and reads them through p. */
int DbMttsReadSlots(DbMttsCursor_t *p, int a, int b)
{
    struct QueryCursor cursor;
    int err = 0;

    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    err = TDbCompilePerformOp(0, _DbMtts_szDeclareSlotCursorQuery, &cursor);
    if (err == 0) {
        err = DbMttsApplySlotTeams(p, cursor, a, b);
    }
    if (QUERY_STATUS_ACCEPTED(err) == 1) {
        if (cursor.mUnknown0 != 0) {
            err = TDbSQLDestroyCursor(&cursor);
        } else {
            err = 0;
        }
    } else if (cursor.mUnknown0 != 0) {
        TDbSQLDestroyCursor(&cursor);
    }
    return err;
}

int DbMttsCloseCursor(DbMttsCursor_t *p)
{
    int err = 0;

    if (p->mUnknown0 != 0xFFFF) {
        err = DbCacheClose(p->mUnknown0);
    }
    if (err == 0) {
        err = DbLockRelease();
    } else {
        DbLockRelease();
    }
    DbUtilFree(p);
    return err;
}

/* Adds a team row: 'DIGT' set to key and column col set to value. */
int DbMttsInsertTeamRow(int key, int unused, int col, int value, int index)
{
    TDbColLiteral_t aCols[4];
    int table;

    table = _DbMtts_aTeamTables[index];
    aCols[0].mUnknown0 = key;
    aCols[0].mTableId = table;
    aCols[0].mId = 0x44494754;
    aCols[1].mId = col;
    aCols[1].mTableId = table;
    aCols[1].mUnknown0 = value;
    _DbMttsEndColumnList(&aCols[2]);
    return TDbInsertRow(0, table, aCols, 0, 0);
}

int DbMttsBuildColumnList(int db, TDbColLiteral_t **ppCols, unsigned char *pCount)
{
    TDbColInfo_801F9AB8 aInfo[254];
    unsigned int count;
    int status;
    int hasP;
    int hasT;
    unsigned char n;
    unsigned char i;

    n = 1;
    hasP = TDbTblColExists(0, db, 0x44494750) == 0;
    hasT = TDbTblColExists(0, db, 0x44494754) == 0;
    count = 254;
    status = TDbTblColEnum(0, db, aInfo, &count);
    if (!hasP && !hasT) {
        n = 0;
    }
    if (status == 0) {
        *ppCols = DbUtilAlloc((count + 1) * 16, 1);
        (*ppCols)[0].mId = -1;
        for (i = 0; i < count; i++) {
            if (aInfo[i].mCol == 0x44494750 || aInfo[i].mCol == 0x44494754) {
                (*ppCols)[0].mTableId = db;
                (*ppCols)[0].mId = aInfo[i].mCol;
            } else {
                (*ppCols)[n].mTableId = db;
                (*ppCols)[n].mId = aInfo[i].mCol;
                n++;
            }
        }
        _DbMttsEndColumnList(&(*ppCols)[n]);
    }
    if (status == 0) {
        *pCount = n;
    } else {
        *pCount = 0;
    }
    return status;
}

int DbMttsGetColumnUpdateKind(unsigned int value)
{
    int c = value >> 24;
    int result = 255;
    if ((gCtypeCharacterClasses + 1)[c] & 2) {
        result = 0;
    } else if ((gCtypeCharacterClasses + 1)[c] & 1) {
        result = 3;
    } else if (c == '0') {
        result = 2;
    } else if (c == '1') {
        result = 1;
    }
    return result;
}

int DbMttsHandleTableFull(int a, int b)
{
    return 0;
}

/* Adds a player row: 'DIGP' set to key and column col set to value; retries once on status 19. */
int DbMttsInsertPlayerRow(int key, int unused, int col, int value, int set, int index)
{
    TDbColLiteral_t aCols[4];
    int table;
    int err = 0;

    table = _DbMtts_apPlayerTableSets[set][index];
    aCols[0].mUnknown0 = key;
    aCols[0].mTableId = table;
    aCols[0].mId = 0x44494750;
    aCols[1].mId = col;
    aCols[1].mTableId = table;
    aCols[1].mUnknown0 = value;
    _DbMttsEndColumnList(&aCols[2]);
    err = TDbInsertRow(0, table, aCols, 0, 0);
    if (err == 19) {
        err = DbMttsHandleTableFull(set, index);
        if (err == 0) {
            err = TDbInsertRow(0, table, aCols, 0, 0);
        }
    }
    return err;
}

int DbMttsModuleInit(DbMttsCallbacks_t *pCallbacks)
{
    int status = 0;
    int table;
    unsigned char i;
    unsigned char j;
    unsigned char count;
    TDbColLiteral_t **ppCols;
    unsigned char *pCount;

    for (i = 0; i < 1; i++) {
        count = _DbMtts_aPlayerTableCounts[i];
        for (j = 0; j < count; j++) {
            _DbMtts_appPlayerColumnLists[i][j] = 0;
        }
    }
    for (i = 0; i < 1; i++) {
        _DbMtts_apTeamColumnList[i] = 0;
    }
    for (i = 0; i < 1; i++) {
        count = _DbMtts_aPlayerTableCounts[i];
        for (j = 0; j < count; j++) {
            table = _DbMtts_apPlayerTableSets[i][j];
            ppCols = &_DbMtts_appPlayerColumnLists[i][j];
            pCount = &_DbMtts_apPlayerColumnCounts[i][j];
            if (TDbTblExists(0, table) == 0) {
                status = DbMttsBuildColumnList(table, ppCols, pCount);
            } else {
                *ppCols = 0;
                *pCount = 0;
            }
            if (status != 0) {
                break;
            }
        }
        if (status != 0) {
            break;
        }
    }
    if (status == 0) {
        for (i = 0; i < 1; i++) {
            pCount = &_DbMtts_aTeamColumnCounts[i];
            table = _DbMtts_aTeamTables[i];
            if (TDbTblExists(0, table) == 0) {
                status = DbMttsBuildColumnList(table, &_DbMtts_apTeamColumnList[i], pCount);
            } else {
                *pCount = 0;
            }
            if (status != 0) {
                break;
            }
        }
    }
    if (status == 0) {
        if (pCallbacks != 0) {
            _DbMtts_pBeginGameFunc = pCallbacks->mpUnknown0;
            _DbMtts_pResumeGameFunc = pCallbacks->mpUnknown4;
        }
        status = DbOccpModuleInit(0);
    }
    return status;
}

void DbMttsModuleShutdown(void)
{
    unsigned char i;
    unsigned char j;
    unsigned char count;

    DbOccpModuleShutdown();
    for (i = 0; i < 1; i++) {
        count = _DbMtts_aPlayerTableCounts[i];
        for (j = 0; j < count; j++) {
            if (_DbMtts_appPlayerColumnLists[i][j] != 0) {
                DbUtilFree(_DbMtts_appPlayerColumnLists[i][j]);
                _DbMtts_appPlayerColumnLists[i][j] = 0;
            }
        }
    }
    for (i = 0; i < 1; i++) {
        if (_DbMtts_apTeamColumnList[i] != 0) {
            DbUtilFree(_DbMtts_apTeamColumnList[i]);
            _DbMtts_apTeamColumnList[i] = 0;
        }
    }
    _DbMtts_pBeginGameFunc = 0;
    _DbMtts_pResumeGameFunc = 0;
}

/* The 64-bit column key of col in table (table word high, column id low). */
static inline unsigned long long _DbColKey(unsigned int table, unsigned int col)
{
    return ((unsigned long long)table << 32) | col;
}

/* One table reference of a query's table list (as dboccp.c's _DbOccpSetTable). */
static inline void _DbMttsSetTable(TDbSQLTableRef_t *pRef, unsigned int id, unsigned int join,
                                   TDbExpr_t *pExpr)
{
    pRef->mExpr = pExpr;
    pRef->mId = id;
    pRef->mJoinType = join;
}

/* One column of a column list: its value, table and column code. */
static inline void _DbMttsSetCol(TDbColLiteral_t *pCol, int value, int table, int col)
{
    pCol->mTableId = table;
    pCol->mId = col;
    pCol->mUnknown0 = value;
}

/* column op unsigned value */
static inline void _DbMttsSetColUInt(TDbExpr_t *pExpr, int op, unsigned int table, unsigned int col, int value)
{
    pExpr->mOp = op;
    pExpr->mLeft.mType = TDB_TYPE_COLUMN;
    pExpr->mLeft.mValue.l = _DbColKey(table, col);
    pExpr->mRight.mType = TDB_TYPE_UINT;
    pExpr->mRight.mValue.i = value;
}

/* column op integer */
static inline void _DbMttsSetColInt(TDbExpr_t *pExpr, int op, unsigned long long col, int value)
{
    pExpr->mOp = op;
    pExpr->mLeft.mType = TDB_TYPE_COLUMN;
    pExpr->mLeft.mValue.l = col;
    pExpr->mRight.mType = TDB_TYPE_INT;
    /* FAKEMATCH: the integer stored through a pointer to the value field, for the target's frame-based store address in DbMttsAddTeamRushStat; the same field is set. */
    {
        int *pValue = &pExpr->mRight.mValue.i;
        *pValue = value;
    }
}

/* sub-expression op sub-expression */
static inline void _DbMttsSetSubSub(TDbExpr_t *pExpr, int op, TDbExpr_t *pLeft, TDbExpr_t *pRight)
{
    pExpr->mOp = op;
    pExpr->mLeft.mType = TDB_TYPE_EXPR_UINT;
    pExpr->mLeft.mValue.p = pLeft;
    pExpr->mRight.mType = TDB_TYPE_EXPR_UINT;
    pExpr->mRight.mValue.p = pRight;
}

/* Writes value into column col of the 'DIGP' row key of the set selected by the column's
   third letter; when no row matched (23) the row is added through DbMttsInsertPlayerRow. Returns 131
   for a column letter without a set. */
int DbMttsSetPlayerColumn(int key, unsigned int col, int value)
{
    TDbSQLTableRef_t aTables[2];
    TDbColLiteral_t aCols[2];
    TDbExpr_t expr;
    unsigned int c;
    int index;
    int table;
    int err;

    c = (col >> 8) & 0xFF;
    if (c > 96) {
        index = _DbMtts_aLetterTableIndex[c - 97];
    } else {
        index = _DbMtts_aLetterTableIndex[c - 65];
    }
    if (index >= 0) {
        table = _DbMtts_apPlayerTableSets[0][index];
        _DbMttsSetCol(&aCols[0], value, table, col);
        _DbMttsEndColumnList(&aCols[1]);
        _DbMttsSetColUInt(&expr, 0x10003, table, 0x44494750, key);
        _DbMttsSetTable(&aTables[0], table, 2, &expr);
        _DbMttsSetTable(&aTables[1], -1, 2, 0);
        err = TDbQrySetFirstRow(0, aTables, 0, aCols, 0, 0);
        if (err == 23) {
            err = DbMttsInsertPlayerRow(key, -1, col, value, 0, index);
        }
    } else {
        err = 131;
    }
    return err;
}

/* Reads column col of the 'DIGP' row key of the set selected by the column's third letter
   into *pOut; returns 131 for a letter without a set, 132 when no row matched. */
int DbMttsGetPlayerColumn(int key, unsigned int col, int *pOut)
{
    TDbSQLTableRef_t aTables[2];
    TDbColLiteral_t aCols[2];
    TDbExpr_t expr;
    unsigned int c;
    int index;
    int table;
    int err;
    int ok;

    err = 0;
    *pOut = err;
    c = (col >> 8) & 0xFF;
    if (c > 96) {
        index = _DbMtts_aLetterTableIndex[c - 97];
    } else {
        index = _DbMtts_aLetterTableIndex[c - 65];
    }
    if (index >= 0) {
        table = _DbMtts_apPlayerTableSets[0][index];
        aCols[0].mUnknown0 = 0;
        aCols[0].mTableId = table;
        aCols[0].mId = col;
        _DbMttsEndColumnList(&aCols[1]);
        _DbMttsSetColUInt(&expr, 0x10003, table, 0x44494750, key);
        _DbMttsSetTable(&aTables[0], table, 2, &expr);
        _DbMttsSetTable(&aTables[1], -1, 2, 0);
        err = TDbQryGetSingleRow(0, aTables, 0, aCols);
        ok = 0;
        if (err == 0 || err == 23 || err == 21 || err == 20) {
            ok = 1;
        }
        if (ok == 1) {
            if (err == 0) {
                *pOut = aCols[0].mUnknown0;
            } else {
                err = 132;
            }
        }
    } else {
        err = 131;
    }
    return err;
}

/* Sets column col of the 'DIGP' row key of the set selected by the column's third letter, by
   the column's kind (0x8022AEFC): kind 2 stores value, kinds 0 and 3 update the column with the
   expression ops 0x4000D and 0x40013 of value; when no row matched (23) the row is added through
   DbMttsInsertPlayerRow. Returns 130 for another kind, 131 for a letter without a set. */
int DbMttsUpdatePlayerColumn(int key, unsigned int col, int value)
{
    TDbSQLTableRef_t aTables[2];
    unsigned long long aKeys[2];
    TDbColLiteral_t aCols[2];
    TDbExpr_t expr;
    TDbExpr_t term;
    unsigned int c;
    signed char index;
    int table;
    int err;

    c = (col >> 8) & 0xFF;
    if (c > 96) {
        index = _DbMtts_aLetterTableIndex[c - 97];
    } else {
        index = _DbMtts_aLetterTableIndex[c - 65];
    }
    if (index >= 0) {
        table = _DbMtts_apPlayerTableSets[0][index];
        _DbMttsSetColUInt(&expr, 0x10003, table, 0x44494750, key);
        _DbMttsSetTable(&aTables[0], table, 2, &expr);
        _DbMttsSetTable(&aTables[1], -1, 2, 0);
        switch (DbMttsGetColumnUpdateKind(col)) {
        case 0:
            aKeys[0] = _DbColKey(table, col);
            aKeys[1] = -1;
            _DbMttsSetColInt(&term, 0x4000D, _DbColKey(table, col), value);
            err = TDbQryUpdateExpr(0, aTables, 0, aKeys, &term, 0, 0);
            break;
        case 2:
            _DbMttsSetCol(&aCols[0], value, table, col);
            _DbMttsEndColumnList(&aCols[1]);
            err = TDbQrySetFirstRow(0, aTables, 0, aCols, 0, 0);
            break;
        case 3:
            aKeys[0] = _DbColKey(table, col);
            aKeys[1] = -1;
            _DbMttsSetColInt(&term, 0x40013, _DbColKey(table, col), value);
            err = TDbQryUpdateExpr(0, aTables, 0, aKeys, &term, 0, 0);
            break;
        default:
            err = 130;
            break;
        }
        if (err == 23) {
            err = DbMttsInsertPlayerRow(key, -1, col, value, 0, (unsigned char)index);
        }
    } else {
        err = 131;
    }
    return err;
}

/* Reads column col of the row of the first table whose 'DIGT' column equals value; returns
   0 with the value in *pOut, 132 when the query ended without a row, or the query error. */
int DbMttsGetTeamColumn(int value, int col, int *pOut)
{
    TDbSQLTableRef_t aTables[2];
    TDbColLiteral_t aCols[2];
    TDbExpr_t expr;
    int table;
    int err;
    int ok;

    err = 0;
    *pOut = err;
    table = _DbMtts_aTeamTables[0];
    aCols[0].mUnknown0 = err;
    aCols[0].mTableId = table;
    aCols[0].mId = col;
    _DbMttsEndColumnList(&aCols[1]);
    _DbMttsSetColUInt(&expr, 0x10003, table, 0x44494754, value);
    _DbMttsSetTable(&aTables[0], table, 2, &expr);
    _DbMttsSetTable(&aTables[1], -1, 2, 0);
    err = TDbQryGetSingleRow(0, aTables, 0, aCols);
    ok = 0;
    if (err == 0 || err == 23 || err == 21 || err == 20) {
        ok = 1;
    }
    if (ok == 1) {
        if (err == 0) {
            *pOut = aCols[0].mUnknown0;
        } else {
            err = 132;
        }
    }
    return err;
}

/* Sets column col of the row of the first team table whose 'DIGT' column equals key, by the
   column's kind as DbMttsUpdatePlayerColumn does; when no row matched (23) the row is added through
   DbMttsInsertTeamRow. Returns 130 for a kind without an update. */
int DbMttsUpdateTeamColumn(int key, unsigned int col, int value)
{
    TDbSQLTableRef_t aTables[2];
    unsigned long long aKeys[2];
    TDbColLiteral_t aCols[2];
    TDbExpr_t expr;
    TDbExpr_t term;
    int table;
    int err = 0;

    table = _DbMtts_aTeamTables[0];
    _DbMttsSetColUInt(&expr, 0x10003, table, 0x44494754, key);
    _DbMttsSetTable(&aTables[0], table, 2, &expr);
    _DbMttsSetTable(&aTables[1], -1, 2, 0);
    switch (DbMttsGetColumnUpdateKind(col)) {
    case 0:
        aKeys[0] = _DbColKey(table, col);
        aKeys[1] = -1;
        _DbMttsSetColInt(&term, 0x4000D, _DbColKey(table, col), value);
        err = TDbQryUpdateExpr(0, aTables, 0, aKeys, &term, 0, 0);
        break;
    case 2:
        _DbMttsSetCol(&aCols[0], value, table, col);
        _DbMttsEndColumnList(&aCols[1]);
        err = TDbQrySetFirstRow(0, aTables, 0, aCols, 0, 0);
        break;
    case 3:
        aKeys[0] = _DbColKey(table, col);
        aKeys[1] = -1;
        _DbMttsSetColInt(&term, 0x40013, _DbColKey(table, col), value);
        err = TDbQryUpdateExpr(0, aTables, 0, aKeys, &term, 0, 0);
        break;
    default:
        err = 130;
        break;
    }
    if (err == 23) {
        err = DbMttsInsertTeamRow(key, -1, col, value, 0);
    }
    return err;
}

/* The score-margin class of a game result: 0 below -9, 1 from -9 to 8, 2 above 8. */
static inline int _DbMarginClass(int margin)
{
    return margin < -9 ? 0 : (margin <= 8 ? 1 : 2);
}

/* Adds one pass play to the 'RPST' row of team key and the class of margin: 'apst' counts
   the plays, 'cpst' and 'post' add a and b; when no row matched (23) the row is inserted with
   these values. */
int DbMttsAddTeamPassStat(int key, int a, int margin, int b)
{
    TDbSQLTableRef_t aTables[2];
    TDbExpr_t expr;
    TDbExpr_t keyExpr;
    TDbExpr_t classExpr;
    TDbExpr_t aTerms[3];
    unsigned long long aKeys[4];
    TDbColLiteral_t aCols[6];
    int cls;
    int err;

    cls = _DbMarginClass(margin);
    _DbMttsSetSubSub(&expr, 0x20009, &keyExpr, &classExpr);
    _DbMttsSetColUInt(&keyExpr, 0x10003, 0x52505354, 0x44494754, key);
    _DbMttsSetColUInt(&classExpr, 0x10003, 0x52505354, 0x63647374, cls);
    _DbMttsSetTable(&aTables[0], 0x52505354, 2, &expr);
    _DbMttsSetTable(&aTables[1], -1, 2, 0);
    aKeys[0] = _DbColKey(0x52505354, 0x61707374);
    aKeys[1] = _DbColKey(0x52505354, 0x63707374);
    aKeys[2] = _DbColKey(0x52505354, 0x706F7374);
    aKeys[3] = -1;
    _DbMttsSetColInt(&aTerms[0], 0x4000D, _DbColKey(0x52505354, 0x61707374), 1);
    _DbMttsSetColInt(&aTerms[1], 0x4000D, _DbColKey(0x52505354, 0x63707374), a);
    _DbMttsSetColInt(&aTerms[2], 0x4000D, _DbColKey(0x52505354, 0x706F7374), b);
    err = TDbQryUpdateExpr(0, aTables, 0, aKeys, aTerms, 0, 0);
    if (err == 23) {
        aCols[0].mId = 0x44494754;
        aCols[0].mUnknown0 = key;
        aCols[0].mTableId = 0x52505354;
        aCols[1].mId = 0x63647374;
        aCols[1].mUnknown0 = cls;
        aCols[1].mTableId = 0x52505354;
        aCols[2].mId = 0x61707374;
        aCols[2].mUnknown0 = 1;
        aCols[2].mTableId = 0x52505354;
        aCols[3].mId = 0x63707374;
        aCols[3].mUnknown0 = a;
        aCols[3].mTableId = 0x52505354;
        aCols[4].mTableId = 0x52505354;
        aCols[4].mId = 0x706F7374;
        aCols[4].mUnknown0 = b;
        _DbMttsEndColumnList(&aCols[5]);
        err = TDbInsertRow(0, 0x52505354, aCols, 0, 0);
    }
    return err;
}

/* Adds one rushing play to the 'DRST' row of team key and the class of margin: 'arst' counts
   the plays and 'rost' adds a; when no row matched (23) the row is inserted with these values. */
int DbMttsAddTeamRushStat(int key, int margin, int a)
{
    TDbSQLTableRef_t aTables[2];
    TDbExpr_t aTerms[2];
    TDbExpr_t expr;
    TDbExpr_t keyExpr;
    TDbExpr_t classExpr;
    unsigned long long aKeys[3];
    TDbColLiteral_t aCols[5];
    int cls;
    int err;

    cls = _DbMarginClass(margin);
    _DbMttsSetSubSub(&expr, 0x20009, &keyExpr, &classExpr);
    _DbMttsSetColUInt(&keyExpr, 0x10003, 0x44525354, 0x44494754, key);
    _DbMttsSetColUInt(&classExpr, 0x10003, 0x44525354, 0x63647374, cls);
    _DbMttsSetTable(&aTables[0], 0x44525354, 2, &expr);
    _DbMttsSetTable(&aTables[1], -1, 2, 0);
    aKeys[2] = -1;
    aKeys[0] = _DbColKey(0x44525354, 0x61727374);
    aKeys[1] = _DbColKey(0x44525354, 0x726F7374);
    _DbMttsSetColInt(&aTerms[0], 0x4000D, _DbColKey(0x44525354, 0x61727374), 1);
    _DbMttsSetColInt(&aTerms[1], 0x4000D, _DbColKey(0x44525354, 0x726F7374), a);
    err = TDbQryUpdateExpr(0, aTables, 0, aKeys, aTerms, 0, 0);
    if (err == 23) {
        aCols[0].mId = 0x44494754;
        aCols[0].mUnknown0 = key;
        aCols[0].mTableId = 0x44525354;
        aCols[1].mId = 0x63647374;
        aCols[1].mUnknown0 = cls;
        aCols[1].mTableId = 0x44525354;
        aCols[2].mId = 0x61727374;
        aCols[2].mUnknown0 = 1;
        aCols[2].mTableId = 0x44525354;
        aCols[3].mTableId = 0x44525354;
        aCols[3].mId = 0x726F7374;
        aCols[3].mUnknown0 = a;
        _DbMttsEndColumnList(&aCols[4]);
        err = TDbInsertRow(0, 0x44525354, aCols, 0, 0);
    }
    return err;
}

int DbMttsResumeGameTables(void)
{
    return 0;
}

int DbMttsClearGameTables(void)
{
    int err = 0;
    unsigned char i;

    for (i = 0; i <= 4; i++) {
        err = TDbCompilePerformOp(0, _DbMtts_szDeleteTableQuery, _DbMtts_aPlayerTables[i]);
        if (err != 0) {
            break;
        }
    }
    if (err == 0) {
        err = TDbCompilePerformOp(0, _DbMtts_szDeleteTableQuery, _DbMtts_aTeamTables[0]);
    }
    if (err == 0) {
        err = TDbCompilePerformOp(0, _DbMtts_szDeleteRpstQuery);
    }
    if (err == 0) {
        err = TDbCompilePerformOp(0, _DbMtts_szDeleteDrstQuery);
    }
    return err;
}

int DbMttsBeginGame(int a, int b, int c, int d)
{
    int err = 0;

    if (c == 0) {
        err = DbMttsClearGameTables();
    }
    if (err == 0 && _DbMtts_pBeginGameFunc != 0) {
        err = _DbMtts_pBeginGameFunc(a, b, c, d);
    }
    return err;
}

int DbMttsResumeGame(int a, int b, int c, int d)
{
    int err = 0;

    if (_DbMtts_pResumeGameFunc != 0) {
        err = _DbMtts_pResumeGameFunc(a, b, c, d);
    }
    if (err == 0) {
        err = DbMttsResumeGameTables();
    }
    return err;
}
