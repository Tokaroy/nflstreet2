/* T3DB database core: creating, loading, saving and destroying the game's databases, the default-database
   stack, table and index management, and the query entry points (select, retrieve, set, update, delete)
   that the game's database modules call. */
#include "engine/t3db_index.h"
#include "engine/TDbCreate.h"
#include "engine/TDbLoad.h"
#include "engine/t3db_mem.h"
typedef struct TDbDefault_803E944C {
    int mDb;
    int mTbl;
} TDbDefault_803E944C;

typedef struct TDbIdx_801F9E84 {
    int mUnk0;
    struct TDbIdx_801F9E84 *pNext;
    int mUnk8;
    int mId;
} TDbIdx_801F9E84;

typedef struct TDbIdxCol_801F9E84 {
    int mUnk0;
    int mCol;
    int mUnk8;
    unsigned char mIdx;
} TDbIdxCol_801F9E84;

typedef struct TDbColDef_801F9AB8 {
    int mType;
    int mUnk4;
    int mCol;
    int mSize;
} TDbColDef_801F9AB8;

typedef struct TDbTbl_801F88F0 {
    int mUnk0;
    struct TDbTbl_801F88F0 *pNext;
    struct TDbIdx_801F9E84 *pIdx;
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
    TDbColDef_801F9AB8 mCols[1];
} TDbTbl_801F88F0;

typedef struct TDbDb_801F88F0 {
    struct TDbDb_801F88F0 *pNext;
    TDbTbl_801F88F0 *pTables;
    int mId;
    void *mHeap;
    unsigned char mState;
} TDbDb_801F88F0;

typedef struct TDbQry_801F89B8 {
    TDbDb_801F88F0 *pDb;
    struct TDbQry_801F89B8 *pNext;
    int mUnk8;
    int mRef;
} TDbQry_801F89B8;

typedef struct TDbStrFuncs_801F8A54 {
    unsigned int (*pStrlen)(const char *s);
    int (*pStrncmp)(const char *a, const char *b, unsigned int n);
    char *(*pStrcpy)(char *dst, const char *src);
    char *(*pStrncpy)(char *dst, const char *src, unsigned int n);
} TDbStrFuncs_801F8A54;

typedef struct TDbInitParms_801F8A0C {
    int mHeapSize;
    int mPool0Max;
    int mPool0Grow;
    int mPool1Max;
    int mPool1Grow;
    int mPool2Max;
    int mPool2Grow;
    int mIdxMax;
    int mIdxGrow;
    TDbStrFuncs_801F8A54 *pStrFuncs;
} TDbInitParms_801F8A0C;

typedef struct TDbFile_801F9064 {
    int mFile;
    int mUnk4;
} TDbFile_801F9064;

typedef struct TDbAsync_801F9228 {
    int mDb;
    int mUnk4;
    int *pResult;
    int mUnkC;
    int mUnk10;
    void (*pDone)(void);
    int mIsLoad;
} TDbAsync_801F9228;

typedef struct TDbJob_801F9228 {
    int mUnk0;
    int mUnk4;
    TDbAsync_801F9228 *pReq;
    int mUnkC;
    void (*pRun)(TDbAsync_801F9228 *pReq);
    int mUnk14;
} TDbJob_801F9228;

typedef struct TDbResult_801F9718 {
    unsigned short mRows;
    int mErr;
    int mUnk8;
    int mUnkC;
} TDbResult_801F9718;

#include "engine/t3db_cols.h"

typedef struct TDbTerm_801FA4B0 {
    char mUnk0[0x28];
} TDbTerm_801FA4B0;

typedef struct TDbQrySel_801F9858 {
    TDbTbl_801F88F0 *pTbl;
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
} TDbQrySel_801F9858;

typedef struct TDbQryRow_801F9858 {
    unsigned short mUnk0;
    char mUnk2[0x12];
    int mUnk14;
    char mUnk18[0x28];
} TDbQryRow_801F9858;

typedef struct TDbQryBuf_801F9858 {
    int mUnk0;
    int mUnk4;
    TDbQrySel_801F9858 mSel;
    TDbQryRow_801F9858 mRow;
} TDbQryBuf_801F9858;

typedef struct TDbRowInfo_801FA290 {
    int mUnk0;
    int mUnk4;
    int mUnk8;
    int mUnkC;
} TDbRowInfo_801FA290;

typedef struct TDbSelCol_801FA4B0 {
    int mUnk0;
    int mCol;
} TDbSelCol_801FA4B0;


typedef struct TDbEvent_801F8A54 {
    int mType;
    int mUnk4;
    int mUnk8;
} TDbEvent_801F8A54;

TDbDefault_803E944C _tDbDefaultDbStack[50];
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
extern int _TDbIOSaveDatabase(TDbDb_801F88F0 *pDb, int a, int b);
extern TDbTbl_801F88F0 *_TDbTblFindTable(TDbDb_801F88F0 *pDb, int tbl);
void _TDbAsyncRun(TDbAsync_801F9228 *pReq);
extern int _TDbExprPrepare(TDbTerm_801FA4B0 *pTerm, int *pOut, TDbTbl_801F88F0 **ppTbl, int b, int c);
extern void _TDbExprTest(int a, TDbRowInfo_801FA290 *pInfo, TDbQrySel_801F9858 *pSel, TDbQryRow_801F9858 *pRow);
extern int _TDbQryPrepComplex(TDbQryBuf_801F9858 *pQry);
extern int _TDbQryPrepColLits(TDbQryBuf_801F9858 *pQry, int out);
extern void _TDbQryFillToColLits(TDbQryBuf_801F9858 *pQry, int out);
extern int _TDbQrySetRow(int a, TDbQryBuf_801F9858 *pQry, int d, int mode, TDbResult_801F9718 *pRes);
extern int _TDbQryUpdateExpr(int a, TDbQryBuf_801F9858 *pQry, TDbSelCol_801FA4B0 *pCols, int *pHandles, TDbResult_801F9718 *pRes);
extern void _TDbExprFree(int a);
extern int _TDbQrySyncStart(TDbQryBuf_801F9858 *pQry, int a);
extern int _TDbQrySyncSkip(TDbQryBuf_801F9858 *pQry, int a);
extern int _TDbQryPrepSimple(TDbQryBuf_801F9858 *pQry, int a, int b);
extern int _TDbIndexDestroy(TDbIdx_801F9E84 *pIdx);
extern int _TDbQryCreate(int a, int b, int c, int d, int ref, TDbResult_801F9718 *pRes);
extern int _TDbQryGetCount(TDbQry_801F89B8 *pQry);
extern int _TDbQryRetrieve(TDbQry_801F89B8 *pQry);
extern int _TDbQryCreateTbl(TDbDb_801F88F0 *pDb, int tbl, TDbQry_801F89B8 *pQry, int a, int b);
extern int _TDbQryUpdateWithHandler(int a, TDbQryBuf_801F9858 *pQry, int d, int e, int f, TDbResult_801F9718 *pRes);
extern int _TDbQryColStats(int a, int b, int c, int d, int e, int f, int g, TDbResult_801F9718 *pRes);
extern int _TDbTblResolveColRef(TDbTbl_801F88F0 *pTbl, int col);
extern int _TDbTblInsertRow(TDbTbl_801F88F0 *pTbl, TDbColLiteral_t *pCols, TDbResult_801F9718 *pRes);
extern int _TDbTblRowCopyTrig(TDbTbl_801F88F0 *pSrc, TDbTbl_801F88F0 *pDst, TDbResult_801F9718 *pRes);
extern int _TDbQryPrepSearch(int a, int b, int c, TDbQryBuf_801F9858 *pQry);
extern void _TDbQryPrepFree(TDbQryBuf_801F9858 *pQry);
extern int _TDbQryDeleteRow(int a, TDbQryBuf_801F9858 *pQry, TDbResult_801F9718 *pRes);
extern int _TDbQryRowCopyTrig(int a, TDbQryBuf_801F9858 *pQry, int d, TDbTbl_801F88F0 *pTbl, TDbResult_801F9718 *pRes);
extern int _TDbIOLoadDatabase(TDbDb_801F88F0 *pDb, void *pFile, int a, int b, int c);
extern int _TDbQryDestroy(TDbQry_801F89B8 *pQry);
extern int _TDbTblDestroy(TDbTbl_801F88F0 *pTbl);
extern void TDbExtMemFree(void *pHeap, void *p, int size);
unsigned int (*TDbStrlen)(const char *s) = 0;
int (*TDbStrncmp)(const char *a, const char *b, unsigned int n) = 0;
char *(*TDbStrcpy)(char *dst, const char *src) = 0;
char *(*TDbStrncpy)(char *dst, const char *src, unsigned int n) = 0;
void (*_tDbMemAllocInfoCallback)(TDbEvent_801F8A54 *pEvent) = 0;
int _tDbDefaultDbStackUsed = -1;
TDbDb_801F88F0 *_tDbDatabaseList = 0;
void *_tDbGlobalMemoryHeapID = 0;
TDbQry_801F89B8 *_tDbQueries = 0;
const char *_tDbstrEmptyString = "";

static inline void Notify_801F8A54(int type, int a, int b)
{
    TDbEvent_801F8A54 event;

    if (_tDbMemAllocInfoCallback != 0) {
        event.mType = type;
        event.mUnk4 = a;
        event.mUnk8 = b;
        _tDbMemAllocInfoCallback(&event);
    }
}

/* Closing memory event (type 4, both arguments -1). */
/* FAKEMATCH: parameterless end-event inline (same event as Notify_801F8A54(4, -1, -1)); it sets the two -1 arguments after the callback test as the target does, see include/engine/t3db.h _TDbMemNotifyEnd */
static inline void NotifyEnd_801F8A54(void)
{
    TDbEvent_801F8A54 event;

    if (_tDbMemAllocInfoCallback != 0) {
        event.mType = 4;
        event.mUnk4 = -1;
        event.mUnk8 = -1;
        _tDbMemAllocInfoCallback(&event);
    }
}

/* Finds the open database with this id, in any state. */
/* FAKEMATCH: inline helper chosen for codegen; with the search loop written in place TDbLoadAsync and TDbSaveAsync give 95.71% and 95.62% */
static inline TDbDb_801F88F0 *LookupDb_801F9228(int db)
{
    TDbDb_801F88F0 *pDb;

    for (pDb = _tDbDatabaseList; pDb != 0; pDb = pDb->pNext) {
        if (db == pDb->mId) {
            break;
        }
    }
    return pDb;
}

static inline TDbDb_801F88F0 *FindDb_801F88F0(int db)
{
    TDbDb_801F88F0 *pDb;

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

int _TDbTblFindDbTable(int db, int tbl, TDbDb_801F88F0 **ppDb, TDbTbl_801F88F0 **ppTbl)
{
    TDbDb_801F88F0 *pDb;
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
    TDbQry_801F89B8 *pHead;
    TDbQry_801F89B8 *pQry;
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

void TDbSetDefaultInitParms(TDbInitParms_801F8A0C *pParms)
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

int TDbInit(TDbInitParms_801F8A0C *pParms)
{
    TDbStrFuncs_801F8A54 *pFuncs;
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
        Notify_801F8A54(err, -1, -1);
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
        NotifyEnd_801F8A54();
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
    TDbDb_801F88F0 *pFind;
    TDbDb_801F88F0 *pDb;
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
            Notify_801F8A54(1, db, -1);
            err = TDbExtMemAlloc(heap, 0x14, &pDb);
            NotifyEnd_801F8A54();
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
    TDbDb_801F88F0 *pDb;
    TDbDb_801F88F0 *pPrev;
    TDbQry_801F89B8 *pQry;
    TDbQry_801F89B8 *pNextQry;
    TDbTbl_801F88F0 *pTbl;
    TDbTbl_801F88F0 *pNextTbl;
    void *heap;
    int err;

    err = 0;
    pDb = FindDb_801F88F0(db);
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
    if (FindDb_801F88F0(db) == 0) {
        err = 5;
    }
    return err;
}

int TDbLoadFromFile(int db, int file, int a, int b, int c)
{
    TDbDb_801F88F0 *pDb;
    TDbFile_801F9064 desc;
    int err;

    if (db == 0) {
        pDb = FindDb_801F88F0(TDbTblDefaultDbGet());
    } else {
        pDb = FindDb_801F88F0(db);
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
    TDbDb_801F88F0 *pDb;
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
    TDbDb_801F88F0 *pDb;
    int err;

    pDb = FindDb_801F88F0(db);
    if (pDb != 0) {
        err = _TDbIOSaveDatabase(pDb, a, b);
        pDb->mState = 0;
    } else {
        err = 5;
    }
    return err;
}

void TDbLoadAsync(TDbAsync_801F9228 *pReq, void (*pStart)(TDbJob_801F9228 *pJob), int a, int b)
{
    TDbJob_801F9228 job;
    TDbDb_801F88F0 *pDb;

    /* FAKEMATCH: job stores in a search-found order, only for the target's store schedule */
    job.pReq = pReq;
    job.mUnkC = 0;
    job.mUnk0 = 0;
    job.mUnk14 = a;
    job.mUnk4 = b;
    job.pRun = _TDbAsyncRun;
    *pReq->pResult = 0x2E;
    pReq->mIsLoad = 1;
    pDb = LookupDb_801F9228(pReq->mDb);
    if (pDb == 0) {
        *pReq->pResult = 5;
    } else if (pDb->mState == 1) {
        *pReq->pResult = 0x19;
    } else {
        pDb->mState = 1;
        pStart(&job);
    }
}

void TDbSaveAsync(TDbAsync_801F9228 *pReq, void (*pStart)(TDbJob_801F9228 *pJob), int a, int b)
{
    TDbJob_801F9228 job;
    TDbDb_801F88F0 *pDb;

    /* FAKEMATCH: job stores in a search-found order, only for the target's store schedule */
    job.pReq = pReq;
    job.mUnkC = 0;
    job.mUnk0 = 0;
    job.mUnk14 = a;
    job.mUnk4 = b;
    job.pRun = _TDbAsyncRun;
    *pReq->pResult = 0x2E;
    pReq->mIsLoad = 0;
    pDb = LookupDb_801F9228(pReq->mDb);
    if (pDb == 0) {
        *pReq->pResult = 5;
    } else if (pDb->mState == 1) {
        *pReq->pResult = 0x19;
    } else {
        pDb->mState = 1;
        pStart(&job);
    }
}

void _TDbAsyncRun(TDbAsync_801F9228 *pReq)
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
    notFound = FindDb_801F88F0(db) == 0;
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
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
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
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
    int err;

    if (db == 0) {
        db = TDbTblDefaultDbGet();
    }
    pDb = FindDb_801F88F0(db);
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

int TDbInsertRow(int db, int tbl, TDbColLiteral_t *pCols, TDbResult_801F9718 *pRes, int cb)
{
    TDbResult_801F9718 res;
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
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

int TDbTblRowCopyTrig(int db, int tbl, int dstDb, int dstTbl, TDbResult_801F9718 *pRes, int cb)
{
    TDbResult_801F9718 res;
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
    TDbDb_801F88F0 *pDstDb;
    TDbTbl_801F88F0 *pDstTbl;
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

int TDbQryRowCopyTrig(int a, int b, int c, int d, int db, int tbl, TDbResult_801F9718 *pRes, int cb)
{
    TDbResult_801F9718 res;
    TDbQryBuf_801F9858 qry;
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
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

int TDbQryDeleteRow(int a, int b, int c, TDbResult_801F9718 *pRes)
{
    TDbResult_801F9718 res;
    TDbQryBuf_801F9858 qry;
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
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *p;

    if (pTbl == 0) {
        return 3;
    }
    if (db == 0) {
        pDb = FindDb_801F88F0(TDbTblDefaultDbGet());
    } else {
        pDb = FindDb_801F88F0(db);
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
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;

    return _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
}

int TDbTblColEnum(int db, int tbl, TDbColInfo_801F9AB8 *pCols, unsigned int *pCount)
{
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
    TDbColDef_801F9AB8 *pDefs;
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

int TDbTblColGetInfo(int db, int tbl, int col, TDbColInfo_801F9AB8 *pInfo)
{
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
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
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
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
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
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
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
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

int TDbTblGetCount(int db, int tbl, TDbTerm_801FA4B0 *pFilter, unsigned short *pCount)
{
    TDbQryBuf_801F9858 qry;
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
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

static inline TDbIdx_801F9E84 *FindIdx_801F9E84(TDbIdx_801F9E84 *p, int idx)
{
    for (; p != 0; p = p->pNext) {
        if (idx == p->mId) {
            return p;
        }
    }
    return 0;
}

int TDbIdxCreate(int db, int tbl, int idx, TDbIdxCol_801F9E84 *pCols, struct TDbExpr_t *a, int b)
{
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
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
        if (FindIdx_801F9E84((*(TDbTbl_801F88F0 *volatile *)&pTbl)->pIdx, idx) != 0) {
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
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
    TDbIdx_801F9E84 *p;
    int err;

    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (err == 0) {
        if (idx == 0) {
            return 3;
        }
        p = FindIdx_801F9E84(pTbl->pIdx, idx);
        if (p == 0) {
            return 0xD;
        }
        err = _TDbIndexDestroy(p);
    }
    return err;
}

int TDbIdxExists(int db, int tbl, int idx)
{
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
    int err;

    err = _TDbTblFindDbTable(db, tbl, &pDb, &pTbl);
    if (err != 0) {
        return err;
    }
    if (FindIdx_801F9E84(pTbl->pIdx, idx) == 0) {
        return 0xD;
    }
    return 0;
}

int _TDbQrySelect(int a, int b, int c, int d, int *pRef, TDbResult_801F9718 *pRes)
{
    TDbResult_801F9718 res;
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

static inline TDbQry_801F89B8 *FindQry_801FA148(int ref)
{
    TDbQry_801F89B8 *pQry;

    for (pQry = _tDbQueries; pQry != 0; pQry = pQry->pNext) {
        if (ref == pQry->mRef) {
            break;
        }
    }
    return pQry;
}

int TDbQryDestroy(int ref)
{
    TDbQry_801F89B8 *pQry;

    if (ref == 0) {
        return 0;
    }
    pQry = FindQry_801FA148(ref);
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
    TDbQry_801F89B8 *pQry;
    int err;

    pQry = FindQry_801FA148(ref);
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
    TDbQry_801F89B8 *pQry;
    int err;

    pQry = FindQry_801FA148(ref);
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
    TDbRowInfo_801FA290 info;
    TDbQryBuf_801F9858 qry;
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

int TDbQrySetRow(int a, int b, int c, int d, TDbResult_801F9718 *pRes, int cb)
{
    TDbResult_801F9718 res;
    TDbQryBuf_801F9858 qry;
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

int TDbQrySetFirstRow(int a, int b, int c, int d, TDbResult_801F9718 *pRes, int cb)
{
    TDbResult_801F9718 res;
    TDbQryBuf_801F9858 qry;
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

int TDbQryUpdateExpr(int a, int b, int c, TDbSelCol_801FA4B0 *pCols, TDbTerm_801FA4B0 *pTerms, TDbResult_801F9718 *pRes, int cb)
{
    TDbResult_801F9718 res;
    TDbQryBuf_801F9858 qry;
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
    TDbQry_801F89B8 *pQry;
    TDbDb_801F88F0 *pDb;
    TDbTbl_801F88F0 *pTbl;
    int err;

    pQry = FindQry_801FA148(ref);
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

int TDbQryUpdateWithHandler(int a, int b, int c, int d, int e, int f, TDbResult_801F9718 *pRes, int cb)
{
    TDbResult_801F9718 res;
    TDbQryBuf_801F9858 qry;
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

int TDbQryColStats(int a, int b, int c, int d, int e, int f, int g, TDbResult_801F9718 *pRes)
{
    TDbResult_801F9718 res;

    if (pRes == 0) {
        pRes = &res;
    }
    return _TDbQryColStats(a, b, c, d, e, f, g, pRes);
}
