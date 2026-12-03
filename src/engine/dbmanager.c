/* The game-database manager: creates the game database from template.dat at start-up, starts
   and stops every game-database module, loads and saves it, and runs the enter, leave, load,
   save, finish and abort steps of the three game modes over the database tables. */

#include "engine/TDbCreate.h"
#include "engine/tdbext.h"
#include "engine/dbutil.h"
#include "engine/TDbLoad.h"

#include <dolphin/os.h>
#include <string.h>
#include "engine/DbNiomModeFuncs.h"
#include "game/DbUserSetCurrent.h"
#include "game/TDbCompilePerformOp.h"
#include "game/QueryStatus.h"

#include "engine/DbUserEntry.h"

#include "engine/DbNiomHandlers.h"
#include "engine/dbmanager.h"

int DbManagerInitHook(void);

extern int TDbExists(int handle);
extern int TDbSave(int handle, int a, int b);
extern int TDbTblDefaultDbPush(int a, int *pTable4, int *pTable8);
extern int TDbTblDefaultDbPop(void);
extern int TDbTblExists(int handle, int table);
extern int TDbTblInfoSetPersistent(int handle, int table, int a);
extern int DbOcmtModuleInit(void);
extern void DbOcmtModuleShutdown(void);
extern int DbOptionsModuleInit(void);
extern void DbOptionsModuleShutdown(void);
extern int DbNiomEndMode(void);
extern int DbNiomReadOnce(int a, int b);
extern void DbNiomSetModeFuncs(DbNiomModeFuncs_t *pFuncs);
extern void DbNiomClearModeFuncs(void);
extern int DbNiomModeLoad(void **ppData, void *p);
extern int DbNiomModeReset(int a, int b);
extern int DbYalpModuleInit(void);
extern int DbYalpModuleShutdown(void);
extern int DbSplpModuleInit(void);
extern void DbSplpModuleShutdown(void);
extern int DbMttsModuleInit(int a);
extern void DbMttsModuleShutdown(void);
extern int DbSrptModuleInit(int a);
extern void DbSrptModuleShutdown(void);
extern int DbSrptDeleteUnflaggedTeams(int a);
extern int DbSrptDeleteUnflaggedTypedTeams(int a);
extern int DbUslpModuleInit(void);
extern int DbUslpModuleShutdown(void);
extern int DbThcdModuleInit(void);
extern void DbThcdModuleShutdown(void);
extern int DbFnigModuleInit(int *p);
extern void DbFnigModuleShutdown(void);
extern int DbResetGameInfo(void);
extern int DbFnigSetHomeTeam(int a);
extern int DbFnigSetAwayTeam(int a);
extern int DbRunUpdateChain(int a, int b, unsigned char *p, int *pA, int *pB);
extern int DbRunLoadChain(void);
extern int DbLeagueModuleInit(void);
extern void DbLeagueModuleShutdown(void);
extern int DbLeagueLoad(void);
extern int DbEvasModuleInit(void);
extern void DbEvasModuleShutdown(void);
extern int DbTatsCopyAllTables(int a, int b, int c);

int DbManagerEnterMode0(void);
int DbManagerEnterMode1(void);
int DbManagerMode1Leave(void);
int DbManagerMode2Leave(void);
void DbManagerGetModeFuncs(int mode, DbNiomModeFuncs_t *pFuncs);
int DbManagerLoadGameDb(void **ppData, void *p);
int DbManagerSaveGameDb(int a, int b);
int DbManagerDestroyGameDb(void);

int DbCacheCopy(int a, int b, int c, int key, int e, int f);
int DbManagerInitModules(void);
void DbManagerShutdownModules(void);
int DbManagerPushGameDb(void);
int DbManagerPopGameDb(void);
int DbManagerShutdown(void);
int DbManagerLoad(void **ppData, void *p);
int DbManagerSave(int a, int b);
int DbManagerEnterMode0(void);
int DbManagerMode0Leave(void);
int DbManagerMode0Load(void);
int DbManagerMode0Save(void);
int DbManagerMode0Finish(void);
int DbManagerMode0Abort(void);
int DbManagerEnterMode1(void);
int DbManagerMode1Leave(void);
int DbManagerMode1Load(void);
int DbManagerMode1Save(void);
int DbManagerMode1Finish(void);
int DbManagerMode1Abort(void);
int DbManagerEnterMode2(int *pRecord0, int *pRecord1);
int DbManagerMode2Leave(void);
int DbManagerMode2Load(void);
int DbManagerMode2Save(int a, int b);
int DbManagerMode2Finish(void);
int DbManagerMode2Abort(void);
void DbManagerGetModeFuncs(int mode, DbNiomModeFuncs_t *pFuncs);
int DbManagerResultAccept(int a, int b, unsigned char *pDone);
int DbManagerResultRecord(void);
int DbManagerResultFinish(void);
int DbManagerLoadGameDb(void **ppData, void *p);
int DbManagerSaveGameDb(int a, int b);
int DbManagerDestroyGameDb(void);
int DbManagerInitHook(void);

static DbNiomHandlers_t _DbManager_Handlers = { DbManagerShutdown, DbManagerLoad, DbManagerSave };
static int _DbManager_aResultFuncs[3] = { (int)DbManagerResultAccept, (int)DbManagerResultRecord, (int)DbManagerResultFinish };
static int _DbManager_aSaveTables[3] = { 0x45564153, 0x45564153, -1 };
static int _DbManager_aOptionTables[3] = { 0x54504F53, 0x54504F47, -1 };
static DbNiomModeFuncs_t _DbManager_Mode0Funcs = { DbManagerMode0Leave, DbManagerMode0Load, DbManagerMode0Save, DbManagerMode0Finish, DbManagerMode0Abort };
static DbNiomModeFuncs_t _DbManager_Mode1Funcs = { DbManagerMode1Leave, DbManagerMode1Load, DbManagerMode1Save, DbManagerMode1Finish, DbManagerMode1Abort };
static DbNiomModeFuncs_t _DbManager_Mode2Funcs = { DbManagerMode2Leave, DbManagerMode2Load, DbManagerMode2Save, DbManagerMode2Finish, DbManagerMode2Abort };

int DbManagerInitModules(void)
{
    int err;

    if ((err = DbEvasModuleInit()) != 0) {
        return err;
    }
    if ((err = DbOptionsModuleInit()) != 0) {
        return err;
    }
    if ((err = DbOcmtModuleInit()) != 0) {
        return err;
    }
    if ((err = DbLeagueModuleInit()) != 0) {
        return err;
    }
    if ((err = DbSplpModuleInit()) != 0) {
        return err;
    }
    if ((err = DbMttsModuleInit(0)) != 0) {
        return err;
    }
    if ((err = DbSrptModuleInit(0)) != 0) {
        return err;
    }
    if ((err = DbYalpModuleInit()) != 0) {
        return err;
    }
    if ((err = DbThcdModuleInit()) != 0) {
        return err;
    }
    if ((err = DbUslpModuleInit()) != 0) {
        return err;
    }
    return DbFnigModuleInit(_DbManager_aResultFuncs);
}

void DbManagerShutdownModules(void)
{
    DbFnigModuleShutdown();
    DbUslpModuleShutdown();
    DbThcdModuleShutdown();
    DbYalpModuleShutdown();
    DbSrptModuleShutdown();
    DbMttsModuleShutdown();
    DbSplpModuleShutdown();
    DbLeagueModuleShutdown();
    DbOcmtModuleShutdown();
    DbOptionsModuleShutdown();
    DbEvasModuleShutdown();
}

int DbManagerPushGameDb(void)
{
    return TDbTblDefaultDbPush(0x454D4147, _DbManager_aOptionTables, _DbManager_aSaveTables);
}

int DbManagerPopGameDb(void)
{
    return TDbTblDefaultDbPop();
}

int DbManagerInit(struct DbManagerInitRequest_t *p)
{
    int result;
    DbNiomSetHandlers(&_DbManager_Handlers);
    result = DbManagerCreateGameDb((DbManagerCreateArgs_t *)&p->mSize);
    if (result == 0) {
        result = DbManagerPushGameDb();
        if (result == 0) {
            result = DbManagerInitHook();
            if (result == 0) {
                result = DbCacheCopy(1023, 0x54415453, 1, 0x454D4147, 0x04000000, 0);
                if (result == 0) {
                    result = DbNiomBeginMode(&p->mMode);
                    if (result == 0) {
                        result = DbManagerInitModules();
                        if (result == 0) {
                            result = DbManagerEnterMode0();
                        }
                    }
                }
            }
        }
    }
    return result;
}

int DbManagerShutdown(void)
{
    int err;

    DbManagerShutdownModules();
    err = DbManagerPopGameDb();
    if (TDbExists(0x454D4147) == 0) {
        if (err == 0) {
            err = DbManagerDestroyGameDb();
        } else {
            DbManagerDestroyGameDb();
        }
    }
    return err;
}

int DbManagerLoad(void **ppData, void *p)
{
    DbNiomModeFuncs_t funcs;
    int mode;
    int err;

    DbManagerShutdownModules();
    if ((err = DbManagerLoadGameDb(ppData, p)) != 0) {
        return err;
    }
    if ((err = DbManagerInitModules()) != 0) {
        return err;
    }
    mode = 0;
    if ((err = TDbCompilePerformOp(0, "select 'ASCM' into \202 from 'NIOM'\n", &mode)) != 0) {
        return err;
    }
    DbManagerGetModeFuncs(mode, &funcs);
    DbNiomSetModeFuncs(&funcs);
    return DbNiomModeLoad(ppData, p);
}

int DbManagerSave(int a, int b)
{
    struct QueryCursor cursor;
    int mode;
    int id;
    int err = TDbCompilePerformOp(0, "select 'ASCM' into \202 from 'NIOM'\n", &mode);

    if (err == 0) {
        if (mode != 2) {
            cursor.mUnknown0 = 0;
            cursor.mUnknown4 = 0;
            cursor.mUnknown8 = -1;
            cursor.mUnknown12 = 0;
            err = TDbCompilePerformOp(0, "declare \212 cursor for select * from 'LBAT' where ('OIFT' = \202)\n", &cursor, 1);
            if (err == 0) {
                do {
                    err = TDbCompilePerformOp(0, "fetch from \212 'FERT' into \202\n", &cursor, &id);
                    if (err != 0) {
                        break;
                    }
                    err = TDbCompilePerformOp(0, "delete from \214\n", id);
                } while (err == 0);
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
        }
        if (err == 0) {
            cursor.mUnknown0 = 0;
            cursor.mUnknown4 = 0;
            cursor.mUnknown8 = -1;
            cursor.mUnknown12 = 0;
            err = TDbCompilePerformOp(0, "declare \212 cursor for select * from 'LBAT' where ('EPFT' = \202)\n", &cursor, 0);
            if (err == 0) {
                do {
                    err = TDbCompilePerformOp(0, "fetch from \212 'FERT' into \202\n", &cursor, &id);
                    if (err != 0) {
                        break;
                    }
                    if (TDbTblExists(0, id) == 0) {
                        err = TDbTblInfoSetPersistent(0, id, 0);
                    }
                } while (err == 0);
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
            if (err == 0) {
                err = DbNiomModeReset(a, b);
            }
        }
    }
    return err;
}

int DbManagerEnterMode0(void)
{
    DbNiomSetModeFuncs(&_DbManager_Mode0Funcs);
    return TDbCompilePerformOp(0, "update 'NIOM' set 'ASCM' = \202\n", 0);
}

int DbManagerMode0Leave(void)
{
    int err = TDbCompilePerformOp(0, "update 'NIOM' set 'ASPM' = \202 and 'ASCM' = \202\n", 0, 4);

    if (err == 0) {
        DbNiomClearModeFuncs();
    }
    return err;
}

int DbManagerMode0Load(void)
{
    return 0;
}

int DbManagerMode0Save(void)
{
    return 0;
}

int DbManagerMode0Finish(void)
{
    int err = DbManagerMode0Leave();

    if (err == 0) {
        err = DbManagerEnterMode1();
    }
    return err;
}

int DbManagerMode0Abort(void)
{
    return 0;
}

int DbManagerEnterMode1(void)
{
    DbNiomSetModeFuncs(&_DbManager_Mode1Funcs);
    return TDbCompilePerformOp(0, "update 'NIOM' set 'ASCM' = \202\n", 1);
}

int DbManagerMode1Leave(void)
{
    int err = TDbCompilePerformOp(0, "update 'NIOM' set 'ASPM' = \202 and 'ASCM' = \202\n", 1, 4);

    if (err == 0) {
        DbNiomClearModeFuncs();
    }
    return err;
}

int DbManagerMode1Load(void)
{
    return 0;
}

int DbManagerMode1Save(void)
{
    return 0;
}

int DbManagerMode1Finish(void)
{
    return DbManagerMode1Leave();
}

int DbManagerMode1Abort(void)
{
    int mode;
    int err = TDbCompilePerformOp(0, "select 'ASPM' into \202 from 'NIOM'\n", &mode);

    if (err == 0) {
        if (mode == 4) {
            err = DbNiomEndMode();
        } else {
            err = DbManagerMode1Leave();
            if (err == 0) {
                err = DbManagerEnterMode0();
            }
        }
    }
    return err;
}

int DbManagerEnterMode2(int *pRecord0, int *pRecord1)
{
    unsigned char flag;
    unsigned char result;
    int id0;
    int id1;
    unsigned int i;
    int err;

    DbNiomSetModeFuncs(&_DbManager_Mode2Funcs);
    err = TDbCompilePerformOp(0, "select 'PNIG' into \203 from 'FNIG'\n", &flag);
    if (err == 0) {
        if (flag == 0) {
            err = DbSrptDeleteUnflaggedTypedTeams(0x07000000);
            if (err == 0) {
                err = DbSrptDeleteUnflaggedTeams(0x04000000);
                if (err == 0) {
                    err = DbNiomReadOnce(0x07000000, 0x03000000);
                    if (err == 0) {
                        err = DbLeagueLoad();
                    }
                }
            }
            id0 = 0;
            id1 = 0;
            if (err == 0 && (err = TDbCompilePerformOp(0, "select 'DIGT' into \202 from 'MTTS' where ('UNLS' = \202)\n", &id0, 0)) == 0
                && (err = TDbCompilePerformOp(0, "select 'DIGT' into \202 from 'MTTS' where ('UNLS' = \202)\n", &id1, 1)) == 0
                && (err = DbFnigSetHomeTeam(id0)) == 0 && (err = DbFnigSetAwayTeam(id1)) == 0) {
                for (i = 0; i <= 13; i++) {
                    TDbCompilePerformOp(0, "select 'DIGP' into \205 from 'YALP' where 'DIOP' = \205 and 'DIGT' = \205\n", &pRecord0[i], pRecord0[i], id0);
                }
                for (i = 0; i <= 13; i++) {
                    TDbCompilePerformOp(0, "select 'DIGP' into \205 from 'YALP' where 'DIOP' = \205 and 'DIGT' = \205\n", &pRecord1[i], pRecord1[i], id1);
                }
                if (err == 0) {
                    err = DbRunUpdateChain(flag, 0, &result, pRecord0, pRecord1);
                }
            }
        }
        if (err == 0) {
            err = TDbCompilePerformOp(0, "update 'NIOM' set 'ASCM' = \202\n", 2);
        }
    }
    return err;
}

int DbManagerMode2Leave(void)
{
    struct QueryCursor cursor;
    int id;
    int dead = 0;
    int err = TDbCompilePerformOp(0, "use 'TATS' declare \212 cursor for select 'DIGT' from 'MAET' where 'PYTT' = \202 or 'PYTT' = \202\n", &cursor, 6, 5);

    if (err == 0) {
        int *pId = &id;
        for (;;) {
            err = TDbCompilePerformOp(0, "fetch from \212 'DIGT' into \205\n", &cursor, pId);
            if (err != 0) {
                break;
            }
            err = TDbCompilePerformOp(0, "use 'TATS' delete from 'YALP' where 'DIGT' = \202\n", id);
            if (err != 0) {
                break;
            }
        }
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
    if (err == 0) {
        err = TDbCompilePerformOp(0, "use 'TATS' delete from 'MAET' where 'PYTT' = \202 or 'PYTT' = \202\n", 6, 5);
        /* FAKEMATCH: dead increment of an unused counter; its compare gives the target's status-copy-first schedule, nothing reads dead. */
        if (err != 0) dead++;
        if (QUERY_STATUS_ACCEPTED(err) == 1) {
            err = 0;
        }
        if (err == 0) {
            err = TDbCompilePerformOp(0, "update 'NIOM' set 'ASPM' = \202 and 'ASCM' = \202\n", 2, 4);
            if (err == 0) {
                DbNiomClearModeFuncs();
            }
        }
    }
    return err;
}

int DbManagerMode2Load(void)
{
    return 0;
}

int DbManagerMode2Save(int a, int b)
{
    int err = TDbCompilePerformOp(0, "update 'NIOM' set 'ASPM' = \202 and 'ASCM' = \202\n", 4, 1);

    if (err == 0) {
        err = TDbCompilePerformOp(0, "update 'FNIG' set 'PNIG' = \203\n", 1);
    }
    if (err == 0) {
        err = DbManagerSaveGameDb(a, b);
    }
    if (err == 0) {
        err = TDbCompilePerformOp(0, "update 'NIOM' set 'ASPM' = \202 and 'ASCM' = \202\n", 1, 2);
    } else {
        TDbCompilePerformOp(0, "update 'NIOM' set 'ASPM' = \202 and 'ASCM' = \202\n", 1, 2);
    }
    if (err == 0) {
        err = TDbCompilePerformOp(0, "update 'FNIG' set 'PNIG' = \203\n", 0);
    } else {
        TDbCompilePerformOp(0, "update 'FNIG' set 'PNIG' = \203\n", 0);
    }
    return err;
}

int DbManagerMode2Finish(void)
{
    int mode;
    int err = TDbCompilePerformOp(0, "select 'RTQG' into \202 from 'FNIG'\n", &mode);

    if (err == 0) {
        if (mode == 6) {
            err = DbRunLoadChain();
        }
        if (err == 0) {
            err = DbResetGameInfo();
            if (err == 0) {
                err = DbManagerMode2Leave();
                if (err == 0) {
                    err = DbManagerEnterMode0();
                }
            }
        }
    }
    return err;
}

int DbManagerMode2Abort(void)
{
    int err = DbManagerMode2Leave();

    if (err == 0) {
        err = DbManagerEnterMode0();
    }
    return err;
}

void DbManagerGetModeFuncs(int mode, DbNiomModeFuncs_t *pFuncs)
{
    switch (mode) {
    case 0:
        *pFuncs = _DbManager_Mode0Funcs;
        break;
    case 1:
        *pFuncs = _DbManager_Mode1Funcs;
        break;
    case 2:
        *pFuncs = _DbManager_Mode2Funcs;
        break;
    }
}

int DbManagerResultAccept(int a, int b, unsigned char *pDone)
{
    *pDone = 1;
    return 0;
}

int DbManagerResultRecord(void)
{
    return 0;
}

int DbManagerResultFinish(void)
{
    return 0;
}

int DbManagerCreateGameDb(DbManagerCreateArgs_t *p)
{
    int err = TDbCreate(0x454D4147, p->mUnknown0);

    if (err != 0) {
        return err;
    }
    err = TDbExtLoadFromResource(0x454D4147, p->mpUnknown4, p->mUnknown8, 3);
    if (err != 0) {
        return err;
    }
    return DbTatsCopyAllTables(0x454D4147, 0x4C424154, 0x534C4654);
}

int DbManagerLoadGameDb(void **ppData, void *p)
{
    int err = TDbLoad(0x454D4147, (int)ppData, 3, (int)p);

    if (err != 0) {
        return err;
    }
    return DbTatsCopyAllTables(0x454D4147, 0x4C424154, 0x534C4654);
}

int DbManagerSaveGameDb(int a, int b)
{
    return TDbSave(0x454D4147, a, b);
}

int DbManagerDestroyGameDb(void)
{
    return TDbDestroy(0x454D4147);
}

int DbManagerInitHook(void)
{
    return 0;
}
