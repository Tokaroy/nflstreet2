/* T3DB database core: creating, loading, saving and destroying the game's databases, the default-database
   stack, table and index management, and the query entry points (select, retrieve, set, update, delete)
   that the game's database modules call. */
#include "engine/t3db_index.h"
#include "engine/TDbCreate.h"
#include "engine/TDbLoad.h"
#include "engine/t3db_mem.h"
typedef struct TDbDefaultDbEntry_t {
    int mDb;
    int mTbl;
} TDbDefaultDbEntry_t;

typedef struct TDbIndexView_t {
    int mUnk0;
    struct TDbIndexView_t *pNext;
    int mUnk8;
    int mId;
} TDbIndexView_t;

typedef struct TDbIdxColumnView_t {
    int mUnk0;
    int mCol;
    int mUnk8;
    unsigned char mIdx;
} TDbIdxColumnView_t;

typedef struct TDbColumnView_t {
    int mType;
    int mUnk4;
    int mCol;
    int mSize;
} TDbColumnView_t;

typedef struct TDbTableView_t {
    int mUnk0;
    struct TDbTableView_t *pNext;
    struct TDbIndexView_t *pIdx;
    char mUnkC[0x10];
    int mId;
    char mUnk20[8];
    unsigned int mFlags;
    char mUnk2C[0x14];
    unsigned short mUnk40;
    unsigned short mUnk42;
    unsigned short mUnk44;
    unsigned short mUnk46;
    unsigned char mUnk48[2];
    unsigned char mNumCols;
    TDbColumnView_t mCols[1];
} TDbTableView_t;

typedef struct TDbDatabaseView_t {
    struct TDbDatabaseView_t *pNext;
    TDbTableView_t *pTables;
    int mId;
    void *mHeap;
    unsigned char mState;
} TDbDatabaseView_t;

typedef struct TDbQueryView_t {
    TDbDatabaseView_t *pDb;
    struct TDbQueryView_t *pNext;
    int mUnk8;
    int mRef;
} TDbQueryView_t;

typedef struct TDbStrFuncs_t {
    unsigned int (*pStrlen)(const char *s);
    int (*pStrncmp)(const char *a, const char *b, unsigned int n);
    char *(*pStrcpy)(char *dst, const char *src);
    char *(*pStrncpy)(char *dst, const char *src, unsigned int n);
} TDbStrFuncs_t;

typedef struct TDbInitParms_t {
    int mHeapSize;
    int mPool0Max;
    int mPool0Grow;
    int mPool1Max;
    int mPool1Grow;
    int mPool2Max;
    int mPool2Grow;
    int mIdxMax;
    int mIdxGrow;
    TDbStrFuncs_t *pStrFuncs;
} TDbInitParms_t;

typedef struct TDbFileDesc_t {
    int mFile;
    int mUnk4;
} TDbFileDesc_t;

typedef struct TDbAsyncRequest_t {
    int mDb;
    int mUnk4;
    int *pResult;
    int mUnkC;
    int mUnk10;
    void (*pDone)(void);
    int mIsLoad;
} TDbAsyncRequest_t;

typedef struct TDbAsyncJob_t {
    int mUnk0;
    int mUnk4;
    TDbAsyncRequest_t *pReq;
    int mUnkC;
    void (*pRun)(TDbAsyncRequest_t *pReq);
    int mUnk14;
} TDbAsyncJob_t;

typedef struct TDbResultView_t {
    unsigned short mRows;
    int mErr;
    int mUnk8;
    int mUnkC;
} TDbResultView_t;

#include "engine/t3db_cols.h"

typedef struct TDbExprView_t {
    char mUnk0[0x28];
} TDbExprView_t;

typedef struct TDbQDataTables_t {
    TDbTableView_t *pTbl;
    char mUnk4[0x24];
    int mUnk28;
    char mUnk2C[0x24];
    int mUnk50;
    char mUnk54[0x24];
    int mUnk78;
    char mUnk7C[0x24];
    int mUnkA0;
    char mUnkA4[0x24];
    int mUnkC8;
    char mUnkCC[0x24];
} TDbQDataTables_t;

typedef struct TDbQDataRows_t {
    unsigned short mUnk0;
    char mUnk2[0x12];
    int mUnk14;
    char mUnk18[0x28];
} TDbQDataRows_t;

typedef struct TDbQDataView_t {
    int mUnk0;
    int mUnk4;
    TDbQDataTables_t mSel;
    TDbQDataRows_t mRow;
} TDbQDataView_t;

typedef struct TDbValueView_t {
    int mUnk0;
    int mUnk4;
    int mUnk8;
    int mUnkC;
} TDbValueView_t;

typedef struct TDbColKey_t {
    int mUnk0;
    int mCol;
} TDbColKey_t;


typedef struct TDbMemEventView_t {
    int mType;
    int mUnk4;
    int mUnk8;
} TDbMemEventView_t;

TDbDefaultDbEntry_t _tDbDefaultDbStack[50];
TDbQryCallbackName_t _tDbQryCallbackNames[15];
TDbMemPool_t _tDbGlobalExprPool;
TDbMemPool_t _tDbQryMem;
TDbMemPool_t _tDbQrySearchMem;
TDbMemPool_t _tDbIndexPool;

extern unsigned int strlen(const char *s);
extern int strncmp(const char *a, const char *b, unsigned int n);
extern char *strcpy(char *dst, const char *src);
extern char *strncpy(char *dst, const char *src, unsigned int n);
extern int TDbExtMemInit(int a, int size, void **ppHeap);
extern void TDbExtMemShutdown(void *pHeap);
extern int TDbExtMemAlloc(void *pHeap, int size, void *ppOut);
extern int TDbExists(int db);
extern int TDbTblDefaultDbGet(void);
extern int _TDbIOSaveDatabase(TDbDatabaseView_t *pDb, int a, int b);
extern TDbTableView_t *_TDbTblFindTable(TDbDatabaseView_t *pDb, int tbl);
void _TDbAsyncRun(TDbAsyncRequest_t *pReq);
extern int _TDbExprPrepare(TDbExprView_t *pTerm, int *pOut, TDbTableView_t **ppTbl, int b, int c);
extern void _TDbExprTest(int a, TDbValueView_t *pInfo, TDbQDataTables_t *pSel, TDbQDataRows_t *pRow);
extern int _TDbQryPrepComplex(TDbQDataView_t *pQry);
extern int _TDbQryPrepColLits(TDbQDataView_t *pQry, int out);
extern void _TDbQryFillToColLits(TDbQDataView_t *pQry, int out);
extern int _TDbQrySetRow(int a, TDbQDataView_t *pQry, int d, int mode, TDbResultView_t *pRes);
extern int _TDbQryUpdateExpr(int a, TDbQDataView_t *pQry, TDbColKey_t *pCols, int *pHandles, TDbResultView_t *pRes);
extern void _TDbExprFree(int a);
extern int _TDbQrySyncStart(TDbQDataView_t *pQry, int a);
extern int _TDbQrySyncSkip(TDbQDataView_t *pQry, int a);
extern int _TDbQryPrepSimple(TDbQDataView_t *pQry, int a, int b);
extern int _TDbIndexDestroy(TDbIndexView_t *pIdx);
extern int _TDbQryCreate(int a, int b, int c, int d, int ref, TDbResultView_t *pRes);
extern int _TDbQryGetCount(TDbQueryView_t *pQry);
extern int _TDbQryRetrieve(TDbQueryView_t *pQry);
extern int _TDbQryCreateTbl(TDbDatabaseView_t *pDb, int tbl, TDbQueryView_t *pQry, int a, int b);
extern int _TDbQryUpdateWithHandler(int a, TDbQDataView_t *pQry, int d, int e, int f, TDbResultView_t *pRes);
extern int _TDbQryColStats(int a, int b, int c, int d, int e, int f, int g, TDbResultView_t *pRes);
extern int _TDbTblResolveColRef(TDbTableView_t *pTbl, int col);
extern int _TDbTblInsertRow(TDbTableView_t *pTbl, TDbColLiteral_t *pCols, TDbResultView_t *pRes);
extern int _TDbTblRowCopyTrig(TDbTableView_t *pSrc, TDbTableView_t *pDst, TDbResultView_t *pRes);
extern int _TDbQryPrepSearch(int a, int b, int c, TDbQDataView_t *pQry);
extern void _TDbQryPrepFree(TDbQDataView_t *pQry);
extern int _TDbQryDeleteRow(int a, TDbQDataView_t *pQry, TDbResultView_t *pRes);
extern int _TDbQryRowCopyTrig(int a, TDbQDataView_t *pQry, int d, TDbTableView_t *pTbl, TDbResultView_t *pRes);
extern int _TDbIOLoadDatabase(TDbDatabaseView_t *pDb, void *pFile, int a, int b, int c);
extern int _TDbQryDestroy(TDbQueryView_t *pQry);
extern int _TDbTblDestroy(TDbTableView_t *pTbl);
extern void TDbExtMemFree(void *pHeap, void *p, int size);
unsigned int (*TDbStrlen)(const char *s) = 0;
int (*TDbStrncmp)(const char *a, const char *b, unsigned int n) = 0;
char *(*TDbStrcpy)(char *dst, const char *src) = 0;
char *(*TDbStrncpy)(char *dst, const char *src, unsigned int n) = 0;
void (*_tDbMemAllocInfoCallback)(TDbMemEventView_t *pEvent) = 0;
int _tDbDefaultDbStackUsed = -1;
TDbDatabaseView_t *_tDbDatabaseList = 0;
void *_tDbGlobalMemoryHeapID = 0;
TDbQueryView_t *_tDbQueries = 0;
const char *_tDbstrEmptyString = "";

static inline void _TDbMemNotifyEvent(int type, int a, int b)
{
    TDbMemEventView_t event;

    if (_tDbMemAllocInfoCallback != 0) {
        event.mType = type;
        event.mUnk4 = a;
        event.mUnk8 = b;
        _tDbMemAllocInfoCallback(&event);
    }
}

/* Closing memory event (type 4, both arguments -1). */
/* FAKEMATCH: parameterless end-event inline (same event as _TDbMemNotifyEvent(4, -1, -1)); it sets the two -1 arguments after the callback test as the target does, see include/engine/t3db.h _TDbMemNotifyEnd */
static inline void _TDbMemNotifyEventEnd(void)
{
    TDbMemEventView_t event;

    if (_tDbMemAllocInfoCallback != 0) {
        event.mType = 4;
        event.mUnk4 = -1;
        event.mUnk8 = -1;
        _tDbMemAllocInfoCallback(&event);
    }
}

/* Finds the open database with this id, in any state. */
/* FAKEMATCH: inline helper chosen for codegen; with the search loop written in place TDbLoadAsync and TDbSaveAsync give 95.71% and 95.62% */
static inline TDbDatabaseView_t *_TDbDbFindAnyState(int db)
{
    TDbDatabaseView_t *pDb;

    for (pDb = _tDbDatabaseList; pDb != 0; pDb = pDb->pNext) {
        if (db == pDb->mId) {
            break;
        }
    }
    return pDb;
}

static inline TDbDatabaseView_t *_TDbDbFind(int db)
{
    TDbDatabaseView_t *pDb;

    for (pDb = _tDbDatabaseList; pDb != 0; pDb = pDb->pNext) {
        if (db == pDb->mId) {
            break;
        }
    }
    if (pDb != 0 && pDb->mState == 0x1F) {
        pDb = 0;
    }
    return pDb;
}

static int _TDbTblDefaultDbFind(int tbl)
{
    int i;
    int db;
    int fallback;

    i = _tDbDefaultDbStackUsed;
    db = 0;
    fallback = 0;
    while (i != 0) {
        i--;
        if (tbl == _tDbDefaultDbStack[i].mTbl) {
            db = _tDbDefaultDbStack[i].mDb;
            break;
        }
        if (fallback == 0 && _tDbDefaultDbStack[i].mTbl == 0) {
            fallback = _tDbDefaultDbStack[i].mDb;
        }
    }
    if (db == 0) {
        db = fallback;
    }
    return db;
}

int _TDbTblFindDbTable(int db, int tbl, TDbDatabaseView_t **ppDb, TDbTableView_t **ppTbl)
{
    TDbDatabaseView_t *pDb;
    int err;

    err = 0;
    if (db == 0) {
        db = _TDbTblDefaultDbFind(tbl);
    }
    for (pDb = _tDbDatabaseList; pDb != 0; pDb = pDb->pNext) {
        if (db == pDb->mId) {
            break;
        }
    }
    if (pDb != 0 && pDb->mState == 0x1F) {
        pDb = 0;
    }
    *ppDb = pDb;
    if (pDb != 0) {
        for (*ppTbl = pDb->pTables; *ppTbl != 0; *ppTbl = (*ppTbl)->pNext) {
            if (tbl == (*ppTbl)->mId) {
                break;
            }
        }
        if (*ppTbl == 0) {
            err = 7;
        }
    } else {
        err = 5;
    }
    return err;
}

static int _TDbQryRefGet(void)
{
    TDbQueryView_t *pHead;
    TDbQueryView_t *pQry;
    int ref;

    ref = 1;
    pHead = _tDbQueries;
    pQry = pHead;
    while (pQry != 0) {
        if (ref == pQry->mRef) {
            if (ref == 255) {
                ref = 0;
                break;
            }
            ref++;
            pQry = pHead;
        } else {
            pQry = pQry->pNext;
        }
    }
    return ref;
}

void TDbSetDefaultInitParms(TDbInitParms_t *pParms)
{
    if (pParms != 0) {
        pParms->mHeapSize = 0;
        pParms->mPool0Max = 100;
        pParms->mPool0Grow = 20;
        pParms->mPool1Max = 10;
        pParms->mPool1Grow = 10;
        pParms->mPool2Max = 5;
        pParms->mPool2Grow = 5;
        pParms->mIdxMax = 100;
        pParms->mIdxGrow = 20;
        pParms->pStrFuncs = 0;
    }
}

int TDbInit(TDbInitParms_t *pParms)
{
    TDbStrFuncs_t *pFuncs;
    int err;
    int i;

    for (i = 0; i < 15; i++) {
        _tDbQryCallbackNames[i].mpFn = 0;
        _tDbQryCallbackNames[i].mKey = 0;
    }
    _tDbDefaultDbStackUsed = 0;
    _tDbDatabaseList = 0;
    err = TDbExtMemInit(-1, pParms->mHeapSize, &_tDbGlobalMemoryHeapID);
    if (err == 0) {
        _TDbMemNotifyEvent(err, -1, -1);
        err = _TDbMemPoolInit(&_tDbGlobalExprPool, _tDbGlobalMemoryHeapID, 0x28, pParms->mPool0Max, pParms->mPool0Grow);
        if (err == 0) {
            if (_TDbMemPoolInit(&_tDbQryMem, _tDbGlobalMemoryHeapID, 0x1C, pParms->mPool1Max, pParms->mPool1Grow) == 0) {
                if (_TDbMemPoolInit(&_tDbQrySearchMem, _tDbGlobalMemoryHeapID, 0x134, pParms->mPool2Max, pParms->mPool2Grow) == 0) {
                    goto pools_done;
                }
                _TDbMemPoolDeinit(&_tDbQryMem);
            }
            _TDbMemPoolDeinit(&_tDbGlobalExprPool);
        pools_done:
            err = _TDbMemPoolInit(&_tDbIndexPool, _tDbGlobalMemoryHeapID, 0x54, pParms->mIdxMax, pParms->mIdxGrow);
        }
        if (err != 0) {
            TDbExtMemShutdown(_tDbGlobalMemoryHeapID);
        }
        _TDbMemNotifyEventEnd();
        pFuncs = pParms->pStrFuncs;
        if (pFuncs != 0) {
            TDbStrlen = (pFuncs->pStrlen != 0) ? pFuncs->pStrlen : strlen;
            TDbStrncmp = (pFuncs->pStrncmp != 0) ? pFuncs->pStrncmp : strncmp;
            TDbStrcpy = (pFuncs->pStrcpy != 0) ? pFuncs->pStrcpy : strcpy;
            TDbStrncpy = (pFuncs->pStrncpy != 0) ? pFuncs->pStrncpy : strncpy;
        } else {
            TDbStrlen = strlen;
            TDbStrncmp = strncmp;
            TDbStrcpy = strcpy;
            TDbStrncpy = strncpy;
        }
    }
    return err;
}

void TDbShutdown(void)
{
    if (_tDbDefaultDbStackUsed != -1) {
        while (_tDbDatabaseList != 0) {
            TDbDestroy(_tDbDatabaseList->mId);
        }
        _TDbMemPoolDeinit(&_tDbQryMem);
        _TDbMemPoolDeinit(&_tDbGlobalExprPool);
        _TDbMemPoolDeinit(&_tDbIndexPool);
        _TDbMemPoolDeinit(&_tDbQrySearchMem);
        TDbExtMemShutdown(_tDbGlobalMemoryHeapID);
        _tDbDefaultDbStackUsed = -1;
    }
}

int TDbFindUnusedDbId(int *pDb)
{
    unsigned char i;

    if (pDb == 0) {
        return 3;
    }
    for (i = 0; i < 127; i++) {
        *pDb = i | 0xFFFFFF00;
        if (TDbExists(*pDb) == 5) {
            return 0;
        }
    }
    *pDb = -1;
    return 5;
}

int TDbCreate(int db, int size)
{
    TDbDatabaseView_t *pFind;
    TDbDatabaseView_t *pDb;
    void *heap;
    int err;

    for (pFind = _tDbDatabaseList; pFind != 0; pFind = pFind->pNext) {
        if (db == pFind->mId) {
            break;
        }
    }
    pDb = pFind;
    if (pDb == 0) {
        err = TDbExtMemInit(db, size, &heap);
        if (err == 0) {
            _TDbMemNotifyEvent(1, db, -1);
            err = TDbExtMemAlloc(heap, 0x14, &pDb);
            _TDbMemNotifyEventEnd();
            if (err != 0) {
                TDbExtMemShutdown(heap);
            }
        }
    } else {
        err = 4;
    }
    if (err == 0) {
        pDb->pTables = 0;
        pDb->mId = db;
        pDb->mHeap = heap;
        pDb->mState = 0;
        if (_tDbDatabaseList == 0) {
            _tDbDatabaseList = pDb;
        } else {
            pDb->pNext = _tDbDatabaseList;
            while (pDb->pNext->pNext != 0) {
                pDb->pNext = pDb->pNext->pNext;
            }
            pDb->pNext->pNext = pDb;
        }
        pDb->pNext = 0;
    }
    return err;
}

int TDbDestroy(int db)
{
    TDbDatabaseView_t *pDb;
    TDbDatabaseView_t *pPrev;
    TDbQueryView_t *pQry;
    TDbQueryView_t *pNextQry;
    TDbTableView_t *pTbl;
    TDbTableView_t *pNextTbl;
    void *heap;
    int err;

    err = 0;
    pDb = _TDbDbFind(db);
    if (pDb != 0) {
        for (pQry = _tDbQueries; pQry != 0; pQry = pNextQry) {
            pNextQry = pQry->pNext;
            if (pDb == pQry->pDb) {
                err = _TDbQryDestroy(pQry);
                if (err != 0) {
                    break;
                }
            }
        }
        while ((pTbl = pDb->pTables) != 0) {
            pNextTbl = pTbl->pNext;
            err = _TDbTblDestroy(pTbl);
            if (err != 0) {
                break;
            }
            pDb->pTables = pNextTbl;
        }
        if (err == 0) {
            if (pDb == _tDbDatabaseList) {
                _tDbDatabaseList = pDb->pNext;
            } else {
                for (pPrev = _tDbDatabaseList; pPrev->pNext != pDb; pPrev = pPrev->pNext) {
                }
                pPrev->pNext = pDb->pNext;
            }
            heap = pDb->mHeap;
            TDbExtMemFree(heap, pDb, 0x14);
            TDbExtMemShutdown(heap);
        }
    } else {
        err = 5;
    }
    return err;
}

int TDbExists(int db)
{
    int err;

    err = 0;
    if (_TDbDbFind(db) == 0) {
        err = 5;
    }
    return err;
}

int TDbLoadFromFile(int db, int file, int a, int b, int c)
{
    TDbDatabaseView_t *pDb;
    TDbFileDesc_t desc;
    int err;

    if (db == 0) {
        pDb = _TDbDbFind(TDbTblDefaultDbGet());
    } else {
        pDb = _TDbDbFind(db);
    }
    if (pDb == 0) {
        err = 5;
    } else {
        desc.mFile = file;
        desc.mUnk4 = -1;
        err = _TDbIOLoadDatabase(pDb, &desc, a, b, c);
    }
    return err;
}

int TDbLoad(int db, int a, int b, int c)
{
    TDbDatabaseView_t *pDb;
    int err;

    for (pDb = _tDbDatabaseList; pDb != 0; pDb = pDb->pNext) {
        if (db == pDb->mId) {
            break;
        }
    }
    if (pDb != 0) {
        err = _TDbIOLoadDatabase(pDb, 0, a, b, c);
        pDb->mState = 0;
    } else {
        err = 5;
    }
    return err;
}

int TDbSave(int db, int a, int b)
{
    TDbDatabaseView_t *pDb;
    int err;

    pDb = _TDbDbFind(db);
    if (pDb != 0) {
        err = _TDbIOSaveDatabase(pDb, a, b);
        pDb->mState = 0;
    } else {
        err = 5;
    }
    return err;
}

void TDbLoadAsync(TDbAsyncRequest_t *pReq, void (*pStart)(TDbAsyncJob_t *pJob), int a, int b)
{
    TDbAsyncJob_t job;
    TDbDatabaseView_t *pDb;

    /* FAKEMATCH: job stores in a search-found order, only for the target's store schedule */
    job.pReq = pReq;
    job.mUnkC = 0;
    job.mUnk0 = 0;
    job.mUnk14 = a;
    job.mUnk4 = b;
    job.pRun = _TDbAsyncRun;
    *pReq->pResult = 0x2E;
    pReq->mIsLoad = 1;
    pDb = _TDbDbFindAnyState(pReq->mDb);
    if (pDb == 0) {
        *pReq->pResult = 5;
    } else if (pDb->mState == 1) {
        *pReq->pResult = 0x19;
    } else {
        pDb->mState = 1;
        pStart(&job);
    }
}

void TDbSaveAsync(TDbAsyncRequest_t *pReq, void (*pStart)(TDbAsyncJob_t *pJob), int a, int b)
{
    TDbAsyncJob_t job;
    TDbDatabaseView_t *pDb;

    /* FAKEMATCH: job stores in a search-found order, only for the target's store schedule */
    job.pReq = pReq;
    job.mUnkC = 0;
    job.mUnk0 = 0;
    job.mUnk14 = a;
    job.mUnk4 = b;
    job.pRun = _TDbAsyncRun;
    *pReq->pResult = 0x2E;
    pReq->mIsLoad = 0;
    pDb = _TDbDbFindAnyState(pReq->mDb);
    if (pDb == 0) {
        *pReq->pResult = 5;
    } else if (pDb->mState == 1) {
        *pReq->pResult = 0x19;
    } else {
        pDb->mState = 1;
        pStart(&job);
    }
}

void _TDbAsyncRun(TDbAsyncRequest_t *pReq)
{
    int err;

    *pReq->pResult = 0x2D;
    if (pReq->mIsLoad != 0) {
        err = TDbLoad(pReq->mDb, pReq->mUnkC, pReq->mUnk4, pReq->mUnk10);
    } else {
        err = TDbSave(pReq->mDb, pReq->mUnkC, pReq->mUnk10);
    }
    *pReq->pResult = err;
    if (pReq->pDone != 0) {
        pReq->pDone();
    }
}

int TDbTblDefaultDbPush(int db, int *pTbls, int *pDbs)
{
    unsigned int i;
    int err;
    /* FAKEMATCH: the null test of the lookup goes through the flag notFound; this reproduces the target's branch threading of the inlined FindDb. The logic is unchanged. */
    int notFound;

    i = 0;
    err = 0;
    notFound = _TDbDbFind(db) == 0;
    if (notFound) {
        err = 5;
    } else {
        if ((unsigned int)_tDbDefaultDbStackUsed >= 50) {
            err = 2;
        } else {
            _tDbDefaultDbStack[_tDbDefaultDbStackUsed].mDb = db;
            _tDbDefaultDbStack[_tDbDefaultDbStackUsed].mTbl = 0;
            _tDbDefaultDbStackUsed++;
            if (pTbls != 0 && pDbs != 0) {
                for (; pDbs[i] != -1 && pTbls[i] != -1; i++) {
                    if ((unsigned int)(_tDbDefaultDbStackUsed + i + 1) >= 50) {
                        err = 2;
                        break;
                    }
                    _tDbDefaultDbStack[_tDbDefaultDbStackUsed + i].mDb = pDbs[i];
                    _tDbDefaultDbStack[_tDbDefaultDbStackUsed + i].mTbl = pTbls[i];
                }
            }
        }
        if (err == 0) {
            _tDbDefaultDbStackUsed += i;
        }
    }
    return err;
}

int TDbTblDefaultDbPop(void)
{
    unsigned int i;
    unsigned int n;
    int err;

    err = 5;
    i = _tDbDefaultDbStackUsed;
    if (i != 0) {
        n = i;
        do {
            i--;
            if (_tDbDefaultDbStack[i].mTbl == 0) {
                n = i;
                err = 0;
                break;
            }
        } while (i != 0);
        _tDbDefaultDbStackUsed = n;
    }
    return err;
}

int TDbTblDefaultDbGet(void)
{
    int i;
    int db;

    db = 0;
    i = _tDbDefaultDbStackUsed;
    while (i != 0) {
        i--;
        if (_tDbDefaultDbStack[i].mTbl == 0) {
            db = _tDbDefaultDbStack[i].mDb;
            break;
        }
    }
    return db;
}

int TDbTblInfoGetFixedRows(int db, int tbl, unsigned char *pFlag, unsigned short *pValue)
{
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    unsigned short value;
    int err;

    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (err == 0) {
        if (pTbl->mFlags & 8) {
            *pFlag = 1;
            value = pTbl->mUnk40;
        } else {
            *pFlag = 0;
            value = 0;
        }
        if (pValue != 0) {
            *pValue = value;
        }
    }
    return err;
}

int TDbTblDestroy(int db, int tbl)
{
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    int err;

    if (db == 0) {
        db = TDbTblDefaultDbGet();
    }
    pDb = _TDbDbFind(db);
    if (pDb != 0) {
        pTbl = _TDbTblFindTable(pDb, tbl);
        if (pTbl != 0) {
            err = _TDbTblDestroy(pTbl);
        } else {
            err = 7;
        }
    } else {
        err = 5;
    }
    return err;
}

int TDbInsertRow(int db, int tbl, TDbColLiteral_t *pCols, TDbResultView_t *pRes, int cb)
{
    TDbResultView_t res;
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    TDbColLiteral_t *pCol;
    int err;

    if (pRes == 0) {
        if (cb != 0) {
            return 3;
        }
        pRes = &res;
    }
    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (err == 0) {
        for (pCol = pCols; pCol->mId != -1; pCol++) {
            pCol->mColumn = _TDbTblResolveColRef(pTbl, pCol->mId);
            if (pCol->mColumn == 0xFF) {
                return 9;
            }
        }
        err = _TDbTblInsertRow(pTbl, pCols, pRes);
    } else {
        pRes->mErr = err;
        pRes->mRows = 0;
    }
    return err;
}

int TDbTblRowCopyTrig(int db, int tbl, int dstDb, int dstTbl, TDbResultView_t *pRes, int cb)
{
    TDbResultView_t res;
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    TDbDatabaseView_t *pDstDb;
    TDbTableView_t *pDstTbl;
    int err;

    if (pRes == 0 && cb == 0) {
        pRes = &res;
    }
    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    pRes->mErr = err;
    if (err == 0) {
        err = _TDbTblFindDbTable(dstDb, dstTbl, &pDstDb, &pDstTbl);
        pRes->mErr = err;
        if (err == 0) {
            err = _TDbTblRowCopyTrig(pTbl, pDstTbl, pRes);
        }
    }
    return err;
}

int TDbQryRowCopyTrig(int a, int b, int c, int d, int db, int tbl, TDbResultView_t *pRes, int cb)
{
    TDbResultView_t res;
    TDbQDataView_t qry;
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    int err;

    if (pRes == 0 && cb == 0) {
        pRes = &res;
    }
    pRes->mErr = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (pRes->mErr != 0) {
        return pRes->mErr;
    }
    err = _TDbQryPrepSearch(a, b, c, &qry);
    if (err == 0) {
        err = _TDbQryRowCopyTrig(a, &qry, d, pTbl, pRes);
        _TDbQryPrepFree(&qry);
    }
    return err;
}

int TDbQryDeleteRow(int a, int b, int c, TDbResultView_t *pRes)
{
    TDbResultView_t res;
    TDbQDataView_t qry;
    int err;

    if (pRes == 0) {
        pRes = &res;
    }
    err = _TDbQryPrepSearch(a, b, c, &qry);
    if (err == 0) {
        err = _TDbQryDeleteRow(a, &qry, pRes);
        if (err == 0x17) {
            err = 0;
        }
        _TDbQryPrepFree(&qry);
    }
    return err;
}

int TDbTblFindUnusedId(int db, unsigned int *pTbl)
{
    TDbDatabaseView_t *pDb;
    TDbTableView_t *p;

    if (pTbl == 0) {
        return 3;
    }
    if (db == 0) {
        pDb = _TDbDbFind(TDbTblDefaultDbGet());
    } else {
        pDb = _TDbDbFind(db);
    }
    if (pDb == 0) {
        return 5;
    }
    *pTbl = 0x100;
    p = pDb->pTables;
    while (p != 0) {
        if (p->mId == *pTbl) {
            if (*pTbl + 1 > 0xFFFFFFFE) {
                *pTbl = -1;
                return 7;
            }
            (*pTbl)++;
            p = pDb->pTables;
        } else {
            p = p->pNext;
        }
    }
    return 0;
}

int TDbTblExists(int db, int tbl)
{
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;

    return _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
}

int TDbTblColEnum(int db, int tbl, TDbColInfo_t *pCols, unsigned int *pCount)
{
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    TDbColumnView_t *pDefs;
    unsigned char i;
    unsigned char n;
    int err;

    i = 0;
    n = 0;
    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (err == 0) {
        if (pCount != 0) {
            if (pCols == 0) {
                *pCount = 0;
            }
            pDefs = pTbl->mCols;
            for (; i < pTbl->mNumCols; i++, n++) {
                if (*pCount != 0) {
                    pCols[n].mCol = pDefs[i].mCol;
                    pCols[n].mType = pDefs[i].mType;
                    if ((unsigned int)(pDefs[i].mType - 13) <= 2) {
                        pCols[n].mType = 0;
                    }
                    pCols[n].mSize = pDefs[i].mSize;
                    pCols[n].mUnk4 = -1;
                    (*pCount)--;
                }
            }
            *pCount = n;
        } else {
            err = 3;
        }
    }
    return err;
}

int TDbTblColGetInfo(int db, int tbl, int col, TDbColInfo_t *pInfo)
{
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    int idx;
    int type;
    int err;

    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (err == 0) {
        if (pInfo != 0) {
            idx = _TDbTblResolveColRef(pTbl, col);
            if (idx == 0xFF) {
                err = 9;
            } else {
                pInfo->mCol = pTbl->mCols[idx].mCol;
                pInfo->mUnk4 = -1;
                pInfo->mSize = pTbl->mCols[idx].mSize;
                type = pTbl->mCols[idx].mType;
                pInfo->mType = type;
                if ((unsigned int)(type - 13) <= 2) {
                    pInfo->mType = err;
                }
            }
        } else {
            err = 3;
        }
    }
    return err;
}

int TDbTblColExists(int db, int tbl, int col)
{
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    int err;

    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (err == 0) {
        if (_TDbTblResolveColRef(pTbl, col) == 0xFF) {
            err = 9;
        }
    }
    return err;
}

int TDbTblInfoGetMaxRows(int db, int tbl, unsigned short *pOut)
{
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    int err;

    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (err == 0) {
        *pOut = pTbl->mUnk42;
        return 0;
    }
    return err;
}

int TDbTblInfoSetPersistent(int db, int tbl, int on)
{
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    int err;

    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (err == 0) {
        if (on == 1) {
            pTbl->mFlags |= 2;
        } else {
            pTbl->mFlags &= ~2;
        }
    }
    return err;
}

int TDbTblGetCount(int db, int tbl, TDbExprView_t *pFilter, unsigned short *pCount)
{
    TDbQDataView_t qry;
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    unsigned short n;
    int err;

    n = 0;
    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (err == 0) {
        if (pFilter == 0) {
            n = pTbl->mUnk44 - pTbl->mUnk46;
        } else {
            /* FAKEMATCH: mUnk4 cleared last, only for the target's store schedule */
            qry.mSel.mUnkC8 = 0;
            qry.mSel.mUnkA0 = 0;
            qry.mSel.mUnk50 = 0;
            qry.mSel.mUnk78 = 0;
            qry.mRow.mUnk0 = 0;
            qry.mUnk4 = 0;
            qry.mSel.pTbl = pTbl;
            qry.mRow.mUnk14 = 2;
            qry.mUnk0 = 1;
            _TDbExprPrepare(pFilter, &qry.mSel.mUnk28, &pTbl, 1, 0);
            err = _TDbQryPrepSimple(&qry, 0, 0);
            if (err == 0) {
                for (err = _TDbQrySyncStart(&qry, 0); err == 0; err = _TDbQrySyncSkip(&qry, 0)) {
                    n++;
                }
                if (err == 0x17) {
                    err = 0;
                }
                _TDbExprFree(qry.mSel.mUnk28);
            }
        }
        *pCount = n;
    }
    return err;
}

static inline TDbIndexView_t *_TDbIdxFind(TDbIndexView_t *p, int idx)
{
    for (; p != 0; p = p->pNext) {
        if (idx == p->mId) {
            return p;
        }
    }
    return 0;
}

int TDbIdxCreate(int db, int tbl, int idx, TDbIdxColumnView_t *pCols, struct TDbExpr_t *a, int b)
{
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    unsigned char i;
    int err;

    pTbl = 0;
    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (idx == 0 || pCols == 0) {
        return 3;
    }
    if (err == 0) {
        /* FAKEMATCH: the volatile view of pTbl keeps gcse from reusing this load for the later
           reads, which reload the stack slot as the target does */
        if (_TDbIdxFind((*(TDbTableView_t *volatile *)&pTbl)->pIdx, idx) != 0) {
            err = 0xC;
        }
        if (err == 0) {
            for (i = 0; pCols[i].mCol != -1; i++) {
                pCols[i].mIdx = _TDbTblResolveColRef(pTbl, pCols[i].mCol);
                if (pCols[i].mIdx == 0xFF) {
                    return 9;
                }
            }
            err = _TDbIndexCreate((struct TDbTable_t *)pTbl, idx,
                                      (struct TDbIdxColumnDef_t *)pCols, a, b);
        }
    }
    return err;
}

int TDbIdxDestroy(int db, int tbl, int idx)
{
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    TDbIndexView_t *p;
    int err;

    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (err == 0) {
        if (idx == 0) {
            return 3;
        }
        p = _TDbIdxFind(pTbl->pIdx, idx);
        if (p == 0) {
            return 0xD;
        }
        err = _TDbIndexDestroy(p);
    }
    return err;
}

int TDbIdxExists(int db, int tbl, int idx)
{
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    int err;

    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (err != 0) {
        return err;
    }
    if (_TDbIdxFind(pTbl->pIdx, idx) == 0) {
        return 0xD;
    }
    return 0;
}

int _TDbQrySelect(int a, int b, int c, int d, int *pRef, TDbResultView_t *pRes)
{
    TDbResultView_t res;
    int err;

    if (pRes == 0) {
        pRes = &res;
    }
    *pRef = _TDbQryRefGet();
    if (*pRef == 0) {
        return 0x11;
    }
    err = _TDbQryCreate(a, b, c, d, *pRef, pRes);
    if (err != 0 && err != 0x17) {
        *pRef = 0;
    }
    return err;
}

static inline TDbQueryView_t *_TDbQryFind(int ref)
{
    TDbQueryView_t *pQry;

    for (pQry = _tDbQueries; pQry != 0; pQry = pQry->pNext) {
        if (ref == pQry->mRef) {
            break;
        }
    }
    return pQry;
}

int TDbQryDestroy(int ref)
{
    TDbQueryView_t *pQry;

    if (ref == 0) {
        return 0;
    }
    pQry = _TDbQryFind(ref);
    if (pQry == 0) {
        return 0x11;
    }
    if (pQry->pDb->mState == 1) {
        return 0x1F;
    }
    return _TDbQryDestroy(pQry);
}

int TDbQryGetCount(int ref)
{
    TDbQueryView_t *pQry;
    int err;

    pQry = _TDbQryFind(ref);
    if (pQry != 0) {
        err = 0x1F;
        if (pQry->pDb->mState != 1) {
            err = _TDbQryGetCount(pQry);
        }
    } else {
        err = 0x11;
    }
    return err;
}

int TDbQryRetrieve(int ref)
{
    TDbQueryView_t *pQry;
    int err;

    pQry = _TDbQryFind(ref);
    if (pQry != 0) {
        err = 0x1F;
        if (pQry->pDb->mState != 1) {
            err = _TDbQryRetrieve(pQry);
        }
    } else {
        err = 0x11;
    }
    return err;
}

int TDbQryGetSingleRow(int a, int b, int c, int out)
{
    TDbValueView_t info;
    TDbQDataView_t qry;
    int err;

    err = _TDbQryPrepSearch(a, b, c, &qry);
    if (err == 0) {
        if (qry.mUnk0 == 1) {
            err = _TDbQryPrepSimple(&qry, 0, 0);
        } else {
            err = _TDbQryPrepComplex(&qry);
        }
        if (err == 0) {
            err = _TDbQrySyncStart(&qry, 0);
            if (err == 0) {
                for (_TDbExprTest(qry.mUnk4, &info, &qry.mSel, &qry.mRow); info.mUnk8 == 0;
                     _TDbExprTest(qry.mUnk4, &info, &qry.mSel, &qry.mRow)) {
                    err = _TDbQrySyncSkip(&qry, qry.mUnk0 - 1);
                    if (err != 0) {
                        break;
                    }
                }
                if (err == 0) {
                    err = _TDbQryPrepColLits(&qry, out);
                    if (err == 0) {
                        _TDbQryFillToColLits(&qry, out);
                    }
                }
            }
        }
        _TDbQryPrepFree(&qry);
    }
    return err;
}

int TDbQrySetRow(int a, int b, int c, int d, TDbResultView_t *pRes, int cb)
{
    TDbResultView_t res;
    TDbQDataView_t qry;
    int err;

    if (pRes == 0) {
        if (cb != 0) {
            return 3;
        }
        pRes = &res;
    }
    err = _TDbQryPrepSearch(a, b, c, &qry);
    if (err == 0) {
        err = _TDbQrySetRow(a, &qry, d, 0, pRes);
        _TDbQryPrepFree(&qry);
    }
    return err;
}

int TDbQrySetFirstRow(int a, int b, int c, int d, TDbResultView_t *pRes, int cb)
{
    TDbResultView_t res;
    TDbQDataView_t qry;
    int err;

    if (pRes == 0) {
        if (cb != 0) {
            return 3;
        }
        pRes = &res;
    }
    err = _TDbQryPrepSearch(a, b, c, &qry);
    if (err == 0) {
        err = _TDbQrySetRow(a, &qry, d, 1, pRes);
        _TDbQryPrepFree(&qry);
    }
    return err;
}

int TDbQryUpdateExpr(int a, int b, int c, TDbColKey_t *pCols, TDbExprView_t *pTerms, TDbResultView_t *pRes, int cb)
{
    TDbResultView_t res;
    TDbQDataView_t qry;
    int handles[32];
    int i;
    int err;

    if (pRes == 0) {
        if (cb != 0) {
            return 3;
        }
        pRes = &res;
    }
    err = _TDbQryPrepSearch(a, b, c, &qry);
    if (err == 0) {
        for (i = 0; pCols[i].mCol != -1; i++) {
            err = _TDbExprPrepare(&pTerms[i], &handles[i], &qry.mSel.pTbl, qry.mUnk0, 0);
            if (err != 0) {
                while (i != 0) {
                    i--;
                    _TDbExprFree(handles[i]);
                }
                break;
            }
        }
        if (err == 0) {
            err = _TDbQryUpdateExpr(a, &qry, pCols, handles, pRes);
        }
        for (i = 0; pCols[i].mCol != -1; i++) {
            _TDbExprFree(handles[i]);
        }
        _TDbQryPrepFree(&qry);
    }
    return err;
}

int TDbQryCreateTbl(int db, int tbl, int ref, int a, int b)
{
    TDbQueryView_t *pQry;
    TDbDatabaseView_t *pDb;
    TDbTableView_t *pTbl;
    int err;

    pQry = _TDbQryFind(ref);
    if (pQry == 0) {
        return 0x11;
    }
    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (err == 7) {
        return _TDbQryCreateTbl(pDb, tbl, pQry, a, b);
    }
    if (err == 0) {
        err = 6;
    }
    return err;
}

int TDbRegisterHandler(TDbQryCallbackFn_t pFn, int key)
{
    unsigned int i;
    int err;

    err = 0;
    for (i = 0; i < 15; i++) {
        if (key == _tDbQryCallbackNames[i].mKey) {
            err = 0xA;
            break;
        }
    }
    if (err != 0) {
        return err;
    }
    for (i = 0; i < 15; i++) {
        if (_tDbQryCallbackNames[i].mKey == 0) {
            _tDbQryCallbackNames[i].mpFn = pFn;
            _tDbQryCallbackNames[i].mKey = key;
            break;
        }
    }
    if (i > 14) {
        err = 2;
    }
    return err;
}

int TDbUnregisterHandler(int key)
{
    unsigned int i;

    for (i = 0; i < 15; i++) {
        if (key == _tDbQryCallbackNames[i].mKey) {
            _tDbQryCallbackNames[i].mpFn = 0;
            _tDbQryCallbackNames[i].mKey = 0;
            break;
        }
    }
    if (i > 14) {
        return 0xB;
    }
    return 0;
}

int TDbQryUpdateWithHandler(int a, int b, int c, int d, int e, int f, TDbResultView_t *pRes, int cb)
{
    TDbResultView_t res;
    TDbQDataView_t qry;
    int err;

    if (pRes == 0) {
        if (cb != 0) {
            return 3;
        }
        pRes = &res;
    }
    err = _TDbQryPrepSearch(a, b, c, &qry);
    if (err == 0) {
        err = _TDbQryUpdateWithHandler(a, &qry, d, e, f, pRes);
        _TDbQryPrepFree(&qry);
    }
    return err;
}

int TDbQryColStats(int a, int b, int c, int d, int e, int f, int g, TDbResultView_t *pRes)
{
    TDbResultView_t res;

    if (pRes == 0) {
        pRes = &res;
    }
    return _TDbQryColStats(a, b, c, d, e, f, g, pRes);
}
