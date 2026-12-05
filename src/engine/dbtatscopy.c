/* Partial source: holds the 'TATS' template database and copies its tables into another database. */

#include "engine/dbteams.h"
#include "engine/tdbext.h"
#include "engine/dbutil.h"
#include "engine/TDbLoad.h"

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

static int _DbTatsCopy_iSize = 0;
static char *_DbTatsCopy_pFileName = 0;
static int _DbTatsCopy_iMode = -1;
extern int TDbTblDestroy(int db, int tbl);
extern int TDbExists(int db);
extern int TDbTblExists(int db, int tbl);

/* prototypes of the db functions in 0x80229270-0x8022F428 (dbocmt.c to dbuser.c) */
void *DbUtilAlloc(int size, int a);
void DbUtilFree(void *p);
int DbTatsCopyInit(int a, const char *pName, int b);
void DbTatsCopyShutdown(void);
int DbTatsCopyOpen(void);
int DbTatsCopyClose(void);
int DbTatsCopyTable(int a, int b);
int DbTatsCopyTblDestroy(int db, int tbl);
int DbTatsCopyAllTables(int db, int a, int b);

int DbTatsCopyInit(int a, const char *pName, int b)
{
    _DbTatsCopy_pFileName = DbUtilAlloc(strlen(pName) + 1, 1);
    strcpy(_DbTatsCopy_pFileName, pName);
    _DbTatsCopy_iMode = b;
    return 0;
}

void DbTatsCopyShutdown(void)
{
    DbUtilFree(_DbTatsCopy_pFileName);
    _DbTatsCopy_iSize = 0;
    _DbTatsCopy_pFileName = 0;
    _DbTatsCopy_iMode = -1;
}

int DbTatsCopyOpen(void)
{
    int result = TDbCreate(0x54415453, _DbTatsCopy_iSize);
    if (result == 0) {
        result = TDbExtLoadFromResource(0x54415453, _DbTatsCopy_pFileName, _DbTatsCopy_iMode, 0);
    }
    return result;
}

int DbTatsCopyClose(void)
{
    return TDbDestroy(0x54415453);
}

int DbTatsCopyTable(int a, int b)
{
    return TDbCompilePerformOp(0, "use 'TATS' select into \214.\214 * from \214\n", a, b, b);
}

int DbTatsCopyTblDestroy(int db, int tbl)
{
    return TDbTblDestroy(db, tbl);
}

int DbTatsCopyAllTables(int db, int a, int b)
{
    struct QueryCursor cursor;
    int tbl;
    int *pTbl;
    int status = 0;
    int opened = 0;

    if (TDbExists(0x54415453) != 0) {
        status = DbTatsCopyOpen();
        opened = status == 0;
    }
    if (status == 0) {
        cursor.mUnknown0 = 0;
        cursor.mUnknown4 = 0;
        cursor.mUnknown8 = -1;
        cursor.mUnknown12 = 0;
        status = TDbCompilePerformOp(0, "use \214 declare \212 cursor for select * from \214 where (\214 = \202)\n", db, &cursor, a, b, 1);
        if (status == 0) {
            pTbl = &tbl;
            do {
                status = TDbCompilePerformOp(0, "fetch from \212 'FERT' into \202\n", &cursor, pTbl);
                if (status == 0) {
                    if (TDbTblExists(db, tbl) != 0) {
                        status = DbTatsCopyTable(db, tbl);
                        if (QUERY_STATUS_ACCEPTED(status) == 1) {
                            status = 0;
                        }
                    }
                } else {
                    // FAKEMATCH: never-read test of the failed fetch status (a is dead here); it gives the fail edge its
                    // own compare block so gcse finds the post-loop status test redundant (evidence.tsv FAKEMATCH row)
                    if (status > 0) a = 0;
                    break;
                }
            } while (status == 0);
        } else {
            // FAKEMATCH: the same never-read test on the failed declare (see the fetch above)
            if (status > 0) a = 0;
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
    }
    if (opened == 1) {
        if (status == 0) {
            status = DbTatsCopyClose();
        } else {
            DbTatsCopyClose();
        }
    }
    return status;
}
