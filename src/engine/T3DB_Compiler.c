/* T3DB SQL compiler: parses the game's database statements (select, insert, update, delete, declare cursor,
   fetch) into query operations and runs them. */
#include <string.h>
#include <stdarg.h>
#include "engine/t3db.h"
#include "game/TDbCompilePerformOp.h"

typedef struct TDbSQLPool_t {
    unsigned int mItemSize;
    unsigned int mCount;
    unsigned int mUsed;
    void *mItems;
} TDbSQLPool_t;

typedef struct TDbSQLVar_t {
    unsigned int mValue;
    unsigned int mType;
    unsigned int mSize;
} TDbSQLVar_t;

typedef struct TDbParseInfo_t {
    va_list mArgs;
    unsigned int mUnknownC;
    unsigned int mState;
    int mUnknown14;
    int mUnknown18;
    unsigned int mUnknown1C;
    unsigned int mColRefCount;
    TDbLitRef_t *mColRefs;
    TDbSQLVar_t *mVars;
    unsigned int mTableRefCount;
    TDbSQLTableRef_801FDC18 *mTableRefs;
    TDbExpr_t *mWhere;
    unsigned int mExprCount;
    TDbExpr_t *mExprs;
    TDbLexer_t mLexer;
} TDbParseInfo_t;

static TDbSQLPool_t __T3DB_Compiler_SQLStack[5];

extern int TDbInsertRow(int db, unsigned int tableId, TDbLitRef_t *pColRefs, struct QueryResult *pResult,
                       int a);
extern int TDbTblRowCopyTrig(int db, unsigned int tableId, int srcDb, int srcTable, struct QueryResult *pResult,
                       int a);
extern int TDbQryRowCopyTrig(int db, TDbSQLTableRef_801FDC18 *pTableRefs, TDbExpr_t *pWhere,
                       TDbLitRef_t *pColRefs, int srcDb, int srcTable, struct QueryResult *pResult,
                       int a);
extern int TDbQryDeleteRow(int db, TDbSQLTableRef_801FDC18 *pTableRefs, TDbExpr_t *pWhere,
                       struct QueryResult *pResult, int a);
extern int TDbTblColEnum(int db, unsigned int tableId, TDbColumn_t *pColumns, unsigned int *pCount);
extern int TDbTblGetCount(int handle, int table, TDbExpr_t *pFilter, unsigned short *pCount);
extern int TDbIdxCreate(int db, unsigned int tableId, unsigned int index, TDbIdxColumnDef_t *pOrder,
                       TDbExpr_t *pWhere, unsigned char unique);
extern int _TDbQrySelect(int db, TDbSQLTableRef_801FDC18 *pTableRefs, TDbExpr_t *pWhere, void *pOrder,
                       int *pCursor, struct QueryResult *pResult);
extern int TDbQryDestroy(int cursor);
extern int TDbQryRetrieve(int handle, int a, int b, void *pRecord);
extern int TDbQryGetSingleRow(int db, TDbSQLTableRef_801FDC18 *pTableRefs, TDbExpr_t *pWhere,
                       TDbLitRef_t *pColRefs);
extern int TDbQrySetRow(int db, TDbSQLTableRef_801FDC18 *pTableRefs, TDbExpr_t *pWhere,
                       TDbLitRef_t *pColRefs, struct QueryResult *pResult, int a);
extern int TDbQryCreateTbl(int db, int b, int cursor, void *pRow, struct QueryResult *pResult);
extern int TDbQryColStats(int db, TDbSQLTableRef_801FDC18 *pTableRefs, TDbExpr_t *pWhere,
                       unsigned long long column, TDbColStats_t *pAgg, struct QueryResult *pResult);
extern void TDbUtilFillTableColRefsForTableColLits(TDbLitRef_t *pLits, unsigned long long *pOut);

void TDBInitParseInfo(TDbParseInfo_t *pInfo);
int _T3DBParse_Equivalent(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, TDbExpr_t **ppExpr);
void _T3DBFillPartialTableColRefs(TDbParseInfo_t *pInfo);
void _T3DBParse_Start(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, struct QueryResult *pResult);
int _T3DBParse_OrderBy(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, TDbIdxColumnDef_t *pOrder,
                int count);
void _T3DBExec_Aggregate(int db, TDbParseInfo_t *pInfo, struct QueryResult *pResult);

static inline int _T3DBPoolInit(TDbSQLPool_t *pPool, unsigned int itemSize, unsigned int count)
{
    int err;

    pPool->mItemSize = itemSize;
    pPool->mUsed = 0;
    pPool->mCount = count;
    if (count != 0) {
        _TDbMemNotify(0, -1, -1);
        err = TDbExtMemAlloc(_tDbGlobalMemoryHeapID, count * itemSize, &pPool->mItems);
        _TDbMemNotifyEnd();
        return err;
    }
    return 3;
}

static inline void _T3DBPoolFree(TDbSQLPool_t *pPool)
{
    if (pPool->mCount != 0 && pPool->mItemSize != 0) {
        TDbExtMemFree(_tDbGlobalMemoryHeapID, pPool->mItems, pPool->mItemSize * pPool->mCount);
    }
}

static inline void *_T3DBPoolPeek(TDbSQLPool_t *pPool)
{
    return (unsigned char *)pPool->mItems + pPool->mUsed * pPool->mItemSize;
}

static inline void *_T3DBPoolTake(TDbSQLPool_t *pPool)
{
    return (unsigned char *)pPool->mItems + pPool->mUsed++ * pPool->mItemSize;
}

static inline void _T3DBPoolReserve(TDbSQLPool_t *pPool, unsigned int count)
{
    pPool->mUsed += count;
}

static inline void _T3DBPoolRelease(TDbSQLPool_t *pPool, unsigned int count)
{
    pPool->mUsed -= count;
}

static inline void _T3DBReleaseParseInfo(TDbParseInfo_t *pInfo)
{
    pInfo->mState = 0;
    _T3DBPoolRelease(&__T3DB_Compiler_SQLStack[1], pInfo->mColRefCount);
    if (pInfo->mVars != 0) {
        _T3DBPoolRelease(&__T3DB_Compiler_SQLStack[2], pInfo->mColRefCount);
    }
    _T3DBPoolRelease(&__T3DB_Compiler_SQLStack[3], pInfo->mTableRefCount);
    _T3DBPoolRelease(&__T3DB_Compiler_SQLStack[4], pInfo->mExprCount);
    _T3DBPoolRelease(&__T3DB_Compiler_SQLStack[0], 1);
}

static inline void _T3DBLexAdvance(TDbLexer_t *pLexer)
{
    TDbToken_t *pNext = &pLexer->mTokens[1];

    pLexer->mTokens[0].mType = pNext->mType;
    pLexer->mTokens[0].mSrc = pNext->mSrc;
    pLexer->mTokens[0].mValue = pNext->mValue;
    T3DB_Lexer_GetTokens(pLexer, 1);
}

int TDbSQLInit(int parseCount, int colRefCount, int countC, int tableRefCount, int countE)
{
    int err;

    err = _T3DBPoolInit(&__T3DB_Compiler_SQLStack[2], 0xC, countC);
    if (err == 0) {
        err = _T3DBPoolInit(&__T3DB_Compiler_SQLStack[1], sizeof(TDbLitRef_t), colRefCount);
        if (err == 0) {
            err = _T3DBPoolInit(&__T3DB_Compiler_SQLStack[4], 0x28, countE);
            if (err == 0) {
                err = _T3DBPoolInit(&__T3DB_Compiler_SQLStack[3], 0xC, tableRefCount);
                if (err == 0) {
                    err = _T3DBPoolInit(&__T3DB_Compiler_SQLStack[0], sizeof(TDbParseInfo_t), parseCount);
                }
            }
        }
    }
    return err;
}

void TDbSQLShutdown(void)
{
    _T3DBPoolFree(&__T3DB_Compiler_SQLStack[2]);
    _T3DBPoolFree(&__T3DB_Compiler_SQLStack[1]);
    _T3DBPoolFree(&__T3DB_Compiler_SQLStack[4]);
    _T3DBPoolFree(&__T3DB_Compiler_SQLStack[3]);
    _T3DBPoolFree(&__T3DB_Compiler_SQLStack[0]);
}

int TDbCompilePerformOp(void *pResult, const char *pQuery, ...)
{
    struct QueryResult local;
    TDbParseInfo_t *pInfo;
    TDbLexer_t *pLexer;

    pInfo = _T3DBPoolTake(&__T3DB_Compiler_SQLStack[0]);
    pLexer = &pInfo->mLexer;
    TDBInitParseInfo(pInfo);
    if (pResult == 0) {
        pResult = &local;
    }
    ((struct QueryResult *)pResult)->mUnknown4 = 0;
    ((struct QueryResult *)pResult)->mUnknown8 = 0;
    ((struct QueryResult *)pResult)->mUnknown0 = 0;
    ((struct QueryResult *)pResult)->mUnknown2 = 0;
    pLexer->mSrc = (char *)pQuery;
    pLexer->mBufUsed = 0;
    T3DB_Lexer_GetTokens(pLexer, 0);
    va_start(pInfo->mArgs, pQuery);
    _T3DBParse_Start(pInfo, pLexer, -1, pResult);
    if (pInfo->mState != 2) {
        _T3DBReleaseParseInfo(pInfo);
    }
    return ((struct QueryResult *)pResult)->mUnknown4;
}

int TDbSQLDestroyCursor(struct QueryCursor *pCursor)
{
    TDbParseInfo_t *pInfo;
    unsigned int n;
    unsigned int i;

    if (pCursor->mUnknown12 != 0) {
        ((TDbParseInfo_t *)pCursor->mUnknown12)->mState = 10;
        n = __T3DB_Compiler_SQLStack[0].mUsed;
        pInfo = (TDbParseInfo_t *)((unsigned char *)__T3DB_Compiler_SQLStack[0].mItems + n * __T3DB_Compiler_SQLStack[0].mItemSize);
        i = n;
        if (i-- != 0) {
            do {
                pInfo--;
                if (pInfo->mState != 10) {
                    break;
                }
                _T3DBReleaseParseInfo(pInfo);
            } while (i-- != 0);
        }
    }
    pCursor->mUnknown12 = 0;
    return TDbQryDestroy(pCursor->mUnknown0);
}

void TDBInitParseInfo(TDbParseInfo_t *pInfo)
{
    pInfo->mColRefCount = 0;
    pInfo->mUnknown18 = -1;
    pInfo->mTableRefCount = 0;
    pInfo->mExprCount = 0;
    pInfo->mWhere = 0;
    pInfo->mState = 0;
    pInfo->mUnknown1C = 0;
    pInfo->mUnknown14 = 0;
    pInfo->mExprs = 0;
    pInfo->mColRefs = 0;
    pInfo->mTableRefs = 0;
    pInfo->mVars = 0;
}

void _T3DBEnumColumnLiterals(int db, TDbParseInfo_t *pInfo, unsigned char *pData, int size)
{
    TDbColumn_t columns[0xFE];
    unsigned int count;
    TDbColumn_t *pColumn;
    TDbLitRef_t *pRef;

    count = 0xFE;
    memset(pData, 0, size);
    if (pInfo->mTableRefCount == 2) {
        TDbTblColEnum(db, pInfo->mTableRefs->mId, columns, &count);
        columns[count].mUnknown8 = -1;
        pInfo->mColRefs = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[1]);
        pRef = pInfo->mColRefs;
        for (pColumn = columns; pColumn->mUnknown8 != -1; pColumn++, pRef++) {
            pRef->mId = pColumn->mUnknown8;
            pRef->mTableId = pInfo->mTableRefs->mId;
            if (pColumn->mType <= TDB_TYPE_BINARY) {
                unsigned int bytes = pColumn->mBitCount >> 3;
                pRef->mUnknown0 = (unsigned int)pData;
                pData += bytes;
            }
            pInfo->mColRefCount++;
            _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[1], 1);
        }
        pRef->mId = -1;
        pRef->mTableId = -1;
    }
}

void _T3DBCreateOutputTable(int db, TDbParseInfo_t *pInfo, void *pOrder, struct QueryResult *pResult)
{
    unsigned long long row[0xFE];
    unsigned char literals[0x800];
    int cursor;

    pResult->mUnknown4 = _TDbQrySelect(db, pInfo->mTableRefs, pInfo->mWhere, pOrder, &cursor, pResult);
    if (pResult->mUnknown4 == 0 || pResult->mUnknown4 == 0x17 || pResult->mUnknown4 == 0x15 || pResult->mUnknown4 == 0x14) {
        if (pInfo->mColRefCount == 0) {
            _T3DBEnumColumnLiterals(db, pInfo, literals, sizeof(literals));
            TDbUtilFillTableColRefsForTableColLits(pInfo->mColRefs, row);
        } else {
            TDbUtilFillTableColRefsForTableColLits(pInfo->mColRefs, row);
        }
        pResult->mUnknown4 = TDbQryCreateTbl(pInfo->mUnknown14, pInfo->mUnknown18, cursor, row, pResult);
    }
    if (pResult->mUnknown4 == 0) {
        pResult->mUnknown4 = TDbQryDestroy(cursor);
    } else {
        TDbQryDestroy(cursor);
    }
}

unsigned int _T3DBParse_Ref32(TDbParseInfo_t *pInfo, TDbToken_t *pToken)
{
    unsigned int value;

    value = -1;
    switch (pToken->mType) {
    case 0xC:
        value = va_arg(pInfo->mArgs, unsigned int);
        break;
    case 0x33:
        value = (pToken->mSrc[0] << 24) | (pToken->mSrc[1] << 16) | (pToken->mSrc[2] << 8) | pToken->mSrc[3];
        break;
    case 0xD:
    case 0x2F:
        break;
    }
    return value;
}

int _T3DBParse_TableColumn(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, TDbToken_t *pToken,
                unsigned int *pTable, unsigned int *pColumn)
{
    TDbToken_t *pNext = &pLexer->mTokens[1];

    *pTable = _T3DBParse_Ref32(pInfo, pToken);
    if (pNext->mType == 0x3E) {
        _T3DBLexAdvance(pLexer);
        _T3DBLexAdvance(pLexer);
        *pColumn = _T3DBParse_Ref32(pInfo, &pLexer->mTokens[0]);
    } else {
        *pColumn = *pTable;
        *pTable = -1;
    }
    return result;
}

int _T3DBParse_Into(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, TDbSQLVar_t *pVar)
{
    _T3DBLexAdvance(pLexer);
    _T3DBLexAdvance(pLexer);
    switch (pLexer->mTokens[0].mType) {
    case 0:
        pVar->mValue = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = 2;
        pVar->mSize = 8;
        break;
    case 1:
        pVar->mValue = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = 2;
        pVar->mSize = 0x10;
        break;
    case 2:
        pVar->mValue = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = 2;
        pVar->mSize = 0x20;
        break;
    case 3:
        pVar->mValue = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = 3;
        pVar->mSize = 8;
        break;
    case 4:
        pVar->mValue = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = 3;
        pVar->mSize = 0x10;
        break;
    case 5:
        pVar->mValue = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = 3;
        pVar->mSize = 0x20;
        break;
    case 6:
        pVar->mValue = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = 4;
        pVar->mSize = 0x20;
        break;
    case 7:
        pVar->mValue = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = 4;
        pVar->mSize = 0x40;
        break;
    case 9:
        pVar->mValue = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = 1;
        break;
    case 8:
        pVar->mValue = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = 0;
        break;
    }
    return result;
}

int _T3DBParse_TableColumnName(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, TDbLitRef_t *pRef,
                TDbSQLVar_t *pVar, int mode)
{
    unsigned int table;
    unsigned int column;
    unsigned int zero = 0; // FAKEMATCH: the zero of the three clears held in one local, for the target callee-saved zero (li r27,0)

    _T3DBLexAdvance(pLexer);
    result = _T3DBParse_TableColumn(pInfo, pLexer, result, &pLexer->mTokens[0], &table, &column);
    pRef->mTableId = table;
    pRef->mId = column;
    pRef->mUnknown0 = zero;
    if (pLexer->mTokens[1].mType == 0x17 && (mode == 0 || mode == 2)) {
        result = _T3DBParse_Into(pInfo, pLexer, result, pVar);
        if (pVar->mType == 0) {
            pRef->mUnknown0 = pVar->mValue;
        } else if (pVar->mType == 1) {
            pRef->mUnknown0 = pVar->mValue;
        }
    } else {
        pVar->mValue = zero;
        pVar->mType = zero;
    }
    return result;
}

int _T3DBParse_TableColumnNames(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, int mode)
{
    unsigned int n;

    pInfo->mColRefs = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[1]);
    pInfo->mVars = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[2]);
    n = pInfo->mColRefCount++;
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[1], 1);
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[2], 1);
    result = _T3DBParse_TableColumnName(pInfo, pLexer, result, &pInfo->mColRefs[n], &pInfo->mVars[n], mode);
    while (pLexer->mTokens[1].mType == 0x38) {
        _T3DBLexAdvance(pLexer);
        n = pInfo->mColRefCount++;
        _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[1], 1);
        _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[2], 1);
        result = _T3DBParse_TableColumnName(pInfo, pLexer, result, &pInfo->mColRefs[n], &pInfo->mVars[n], mode);
    }
    n = pInfo->mColRefCount++;
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[1], 1);
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[2], 1);
    pInfo->mColRefs[n].mTableId = -1;
    pInfo->mColRefs[n].mId = -1;
    return result;
}

int _T3DBParse_Join(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result)
{
    TDbSQLTableRef_801FDC18 *pRef;
    TDbExpr_t *pExpr;
    unsigned int n;

    while (pLexer->mTokens[1].mType == 0x1A || pLexer->mTokens[1].mType == 0x18) {
        n = pInfo->mTableRefCount++;
        _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[3], 1);
        pRef = &pInfo->mTableRefs[n];
        _T3DBLexAdvance(pLexer);
        if (pLexer->mTokens[0].mType == 0x18) {
            pRef->mJoinType = 0;
        } else if (pLexer->mTokens[0].mType == 0x1A) {
            _T3DBLexAdvance(pLexer);
            pRef->mJoinType = 1;
        }
        _T3DBLexAdvance(pLexer);
        _T3DBLexAdvance(pLexer);
        pRef->mId = _T3DBParse_Ref32(pInfo, &pLexer->mTokens[0]);
        _T3DBLexAdvance(pLexer);
        pInfo->mExprs = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[4]);
        result = _T3DBParse_Equivalent(pInfo, pLexer, result, &pExpr);
        pRef->mExpr = pExpr;
    }
    return result;
}

int _T3DBParse_Comparsion(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, unsigned int *pOp)
{
    _T3DBLexAdvance(pLexer);
    switch (pLexer->mTokens[0].mType) {
    case 0x34:
        *pOp = 0x10002;
        break;
    case 0x35:
        *pOp = 0x10005;
        break;
    case 0x36:
        *pOp = 0x10003;
        break;
    case 0x3A:
        *pOp = 0x10001;
        break;
    case 0x3B:
        *pOp = 0x10004;
        break;
    case 0x37:
        *pOp = 0x10006;
        break;
    case 0x10:
        *pOp = va_arg(pInfo->mArgs, unsigned int);
        break;
    }
    return result;
}

int _T3DBParse_Value(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, TDbValue_t *pValue)
{
    unsigned int table;
    unsigned int column;
    int paren;

    _T3DBLexAdvance(pLexer);
    if (pLexer->mTokens[0].mType == 0x3C) {
        _T3DBLexAdvance(pLexer);
        paren = 1;
    } else {
        paren = 0;
    }
    switch (pLexer->mTokens[0].mType) {
    case 0x30:
        pValue->mType = TDB_TYPE_INT;
        pValue->mValue.i = pLexer->mTokens[0].mValue.i;
        break;
    case 0x31:
        pValue->mType = TDB_TYPE_FLOAT;
        pValue->mValue.f = pLexer->mTokens[0].mValue.f;
        break;
    case 0x32:
        pValue->mType = TDB_TYPE_STRING;
        pValue->mValue.s = pLexer->mTokens[0].mValue.s;
        break;
    case 0:
        pValue->mValue.i = va_arg(pInfo->mArgs, int);
        pValue->mType = TDB_TYPE_INT;
        break;
    case 1:
        pValue->mValue.i = va_arg(pInfo->mArgs, int);
        pValue->mType = TDB_TYPE_INT;
        break;
    case 2:
        pValue->mValue.i = va_arg(pInfo->mArgs, int);
        pValue->mType = TDB_TYPE_INT;
        break;
    case 3:
        pValue->mValue.u = va_arg(pInfo->mArgs, unsigned int);
        pValue->mType = TDB_TYPE_UINT;
        break;
    case 4:
        pValue->mValue.u = va_arg(pInfo->mArgs, unsigned int);
        pValue->mType = TDB_TYPE_UINT;
        break;
    case 5:
        pValue->mValue.u = va_arg(pInfo->mArgs, unsigned int);
        pValue->mType = TDB_TYPE_UINT;
        break;
    case 6:
    case 7:
        pValue->mValue.f = va_arg(pInfo->mArgs, double);
        pValue->mType = TDB_TYPE_FLOAT;
        break;
    case 9:
        pValue->mValue.p = va_arg(pInfo->mArgs, void *);
        pValue->mType = TDB_TYPE_BINARY;
        break;
    case 8:
        pValue->mValue.s = va_arg(pInfo->mArgs, char *);
        pValue->mType = TDB_TYPE_STRING;
        break;
    case 0x2F:
    case 0xC:
    case 0x33:
        result = _T3DBParse_TableColumn(pInfo, pLexer, result, &pLexer->mTokens[0], &table, &column);
        pValue->mType = TDB_TYPE_COLUMN;
        pValue->mValue.l = (unsigned long long)table << 32 | column;
        break;
    }
    if (paren == 1) {
        _T3DBLexAdvance(pLexer);
    }
    return result;
}

int _T3DBParse_Logical(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, int *pOp)
{
    TDbToken_t *pNext = &pLexer->mTokens[1];

    switch (pNext->mType) {
    case 0x38:
        _T3DBLexAdvance(pLexer);
        *pOp = 0x20009;
        break;
    case 0x39:
        _T3DBLexAdvance(pLexer);
        *pOp = 0x2000A;
        break;
    default:
        *pOp = -1;
        break;
    }
    return result;
}

int _T3DBParse_SubEquivalent(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, TDbExpr_t *pExpr)
{
    result = _T3DBParse_Value(pInfo, pLexer, result, &pExpr->mLeft);
    result = _T3DBParse_Comparsion(pInfo, pLexer, result, (unsigned int *)&pExpr->mOp);
    result = _T3DBParse_Value(pInfo, pLexer, result, &pExpr->mRight);
    if ((pExpr->mLeft.mType == TDB_TYPE_COLUMN && (int)pExpr->mLeft.mValue.l == -1) ||
        (pExpr->mRight.mType == TDB_TYPE_COLUMN && (int)pExpr->mRight.mValue.l == -1)) {
        /* FAKEMATCH: the constant 1 in a block local, for the target's register order of the three constants (1, 3, 0 in r11, r9, r0). */
        unsigned int one = 1;

        pExpr->mOp = 0;
        pExpr->mRight.mType = pExpr->mLeft.mType = TDB_TYPE_UINT;
        pExpr->mRight.mValue.u = pExpr->mLeft.mValue.u = one;
    }
    return result;
}

int _T3DBParse_Equivalent(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, TDbExpr_t **ppExpr)
{
    TDbToken_t *pNext = &pLexer->mTokens[1];
    TDbExpr_t *pExpr;
    TDbExpr_t *pRight;
    TDbExpr_t *pAnd;
    int op;
    unsigned int n;

    pExpr = 0;
    if (pNext->mType == 0x3C) {
        _T3DBLexAdvance(pLexer);
        result = _T3DBParse_Equivalent(pInfo, pLexer, result, &pExpr);
        _T3DBLexAdvance(pLexer);
    } else if (pNext->mType == 0xF) {
        _T3DBLexAdvance(pLexer);
        *ppExpr = pExpr = va_arg(pInfo->mArgs, TDbExpr_t *);
    } else {
        n = pInfo->mExprCount++;
        _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[4], 1);
        *ppExpr = pExpr = &pInfo->mExprs[n];
        result = _T3DBParse_SubEquivalent(pInfo, pLexer, result, pExpr);
    }
    *ppExpr = pExpr;
    result = _T3DBParse_Logical(pInfo, pLexer, result, &op);
    if (op != -1) {
        n = pInfo->mExprCount++;
        _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[4], 1);
        pAnd = &pInfo->mExprs[n];
        pAnd->mLeft.mType = TDB_TYPE_EXPR_UINT;
        pAnd->mLeft.mValue.p = pExpr;
        pAnd->mOp = op;
        result = _T3DBParse_Equivalent(pInfo, pLexer, result, &pRight);
        pAnd->mRight.mType = TDB_TYPE_EXPR_UINT;
        pAnd->mRight.mValue.p = pRight;
        *ppExpr = pAnd;
        if (op == 0x2000A) {
            if (pExpr->mOp == 0) {
                pExpr->mLeft.mValue.u = 0;
            }
            if (pRight->mOp == 0) {
                pRight->mLeft.mValue.u = 0;
            }
        }
    }
    return result;
}

int _T3DBParse_Where(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result)
{
    TDbToken_t *pNext = &pLexer->mTokens[1];

    if (pNext->mType == 0x14) {
        _T3DBLexAdvance(pLexer);
        pInfo->mExprs = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[4]);
        result = _T3DBParse_Equivalent(pInfo, pLexer, result, &pInfo->mWhere);
    }
    return result;
}

int _T3DBParse_From(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result)
{
    TDbSQLTableRef_801FDC18 *pRef;
    unsigned int joinType;
    unsigned int n;

    joinType = 2;
    _T3DBLexAdvance(pLexer);
    _T3DBLexAdvance(pLexer);
    pInfo->mTableRefs = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[3]);
    n = pInfo->mTableRefCount++;
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[3], 1);
    pRef = &pInfo->mTableRefs[n];
    pRef->mId = _T3DBParse_Ref32(pInfo, &pLexer->mTokens[0]);
    pRef->mJoinType = joinType;
    pRef->mExpr = 0;
    result = _T3DBParse_Join(pInfo, pLexer, result);
    n = pInfo->mTableRefCount++;
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[3], 1);
    pRef = &pInfo->mTableRefs[n];
    pRef->mId = -1;
    pRef->mJoinType = joinType;
    return result;
}

int _T3DBParse_VariableName(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, TDbLitRef_t *pRef,
                TDbSQLVar_t *pVar)
{
    unsigned int table;
    unsigned int column;
    unsigned int value;

    _T3DBLexAdvance(pLexer);
    result = _T3DBParse_TableColumn(pInfo, pLexer, result, &pLexer->mTokens[0], &table, &column);
    _T3DBLexAdvance(pLexer);
    _T3DBLexAdvance(pLexer);
    switch (pLexer->mTokens[0].mType) {
    case 0:
        value = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = TDB_TYPE_INT;
        pVar->mSize = 1;
        break;
    case 1:
        value = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = TDB_TYPE_INT;
        pVar->mSize = 2;
        break;
    case 2:
        value = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = TDB_TYPE_INT;
        pVar->mSize = 4;
        break;
    case 3:
        value = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = TDB_TYPE_UINT;
        pVar->mSize = 1;
        break;
    case 4:
        value = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = TDB_TYPE_UINT;
        pVar->mSize = 2;
        break;
    case 5:
        value = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = TDB_TYPE_UINT;
        pVar->mSize = 4;
        break;
    case 6:
        // FAKEMATCH: float stored straight into the unsigned value word (no float local), for the target size-store schedule
        *(float *)&value = va_arg(pInfo->mArgs, double);
        pVar->mType = TDB_TYPE_FLOAT;
        pVar->mSize = 4;
        break;
    case 7:
        // FAKEMATCH: as case 6
        *(float *)&value = va_arg(pInfo->mArgs, double);
        pVar->mType = TDB_TYPE_FLOAT;
        pVar->mSize = 4;
        break;
    case 9:
        value = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = TDB_TYPE_BINARY;
        break;
    case 8:
        value = va_arg(pInfo->mArgs, unsigned int);
        pVar->mType = TDB_TYPE_STRING;
        break;
    case 0x30:
        value = pLexer->mTokens[0].mValue.u;
        pVar->mType = TDB_TYPE_INT;
        pVar->mSize = 4;
        break;
    case 0x31:
        value = pLexer->mTokens[0].mValue.u;
        pVar->mType = TDB_TYPE_FLOAT;
        pVar->mSize = 4;
        break;
    case 0x32:
        value = pLexer->mTokens[0].mValue.u;
        pVar->mType = TDB_TYPE_STRING;
        pVar->mSize = 4;
        break;
    }
    pRef->mUnknown0 = value;
    pRef->mTableId = table;
    pRef->mId = column;
    return result;
}

int _T3DBParse_VariableNames(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result)
{
    unsigned int n;

    pInfo->mColRefs = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[1]);
    pInfo->mVars = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[2]);
    n = pInfo->mColRefCount++;
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[1], 1);
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[2], 1);
    result = _T3DBParse_VariableName(pInfo, pLexer, result, &pInfo->mColRefs[n], &pInfo->mVars[n]);
    while (pLexer->mTokens[1].mType == 0x38) {
        _T3DBLexAdvance(pLexer);
        n = pInfo->mColRefCount++;
        _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[1], 1);
        _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[2], 1);
        result = _T3DBParse_VariableName(pInfo, pLexer, result, &pInfo->mColRefs[n], &pInfo->mVars[n]);
    }
    n = pInfo->mColRefCount++;
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[1], 1);
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[2], 1);
    pInfo->mColRefs[n].mTableId = -1;
    pInfo->mColRefs[n].mId = -1;
    return result;
}

int _T3DBParse_Set(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result)
{
    _T3DBLexAdvance(pLexer);
    return _T3DBParse_VariableNames(pInfo, pLexer, result);
}

int _T3DBParse_Aggregate(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result)
{
    TDbLitRef_t *pRef;
    unsigned int n;
    unsigned int op;

    _T3DBLexAdvance(pLexer);
    pInfo->mState = 8;
    pInfo->mColRefs = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[1]);
    pInfo->mVars = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[2]);
    while (1) {
        op = pLexer->mTokens[0].mType;
        n = pInfo->mColRefCount++;
        _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[1], 1);
        _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[2], 1);
        pRef = &pInfo->mColRefs[n];
        _T3DBLexAdvance(pLexer);
        _T3DBLexAdvance(pLexer);
        pRef->mUnknown0 = 0;
        if (pLexer->mTokens[0].mType == 0x41) {
            pRef->mTableId = 0;
            pRef->mId = 1;
            pRef->mUnknown0 = 0;
        } else {
            result = _T3DBParse_TableColumn(pInfo, pLexer, result, &pLexer->mTokens[0], &pRef->mTableId,
                                 (unsigned int *)&pRef->mId);
            pRef->mUnknown0 = 1;
        }
        pRef->mColumn = op;
        _T3DBLexAdvance(pLexer);
        result = _T3DBParse_Into(pInfo, pLexer, result, &pInfo->mVars[n]);
        if (pLexer->mTokens[1].mType != 0x38) {
            break;
        }
        _T3DBLexAdvance(pLexer);
        _T3DBLexAdvance(pLexer);
    }
    n = pInfo->mColRefCount++;
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[1], 1);
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[2], 1);
    pInfo->mColRefs[n].mId = -1;
    return result;
}

int _T3DBParse_Select(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result)
{
    unsigned int id;
    unsigned int type = pLexer->mTokens[1].mType;

    if (type - 0x2B <= 3) {
        result = _T3DBParse_Aggregate(pInfo, pLexer, result);
    } else if (type == 0x17) {
        if (pInfo->mState == 1) {
            pInfo->mState = 5;
        } else {
            pInfo->mState = 4;
        }
        _T3DBLexAdvance(pLexer);
        _T3DBLexAdvance(pLexer);
        id = _T3DBParse_Ref32(pInfo, &pLexer->mTokens[0]);
        if (pLexer->mTokens[1].mType == 0x3E) {
            _T3DBLexAdvance(pLexer);
            pInfo->mUnknown14 = id;
            _T3DBLexAdvance(pLexer);
            id = _T3DBParse_Ref32(pInfo, &pLexer->mTokens[0]);
        }
        pInfo->mUnknown18 = id;
        if (pLexer->mTokens[1].mType == 0x41) {
            _T3DBLexAdvance(pLexer);
            pInfo->mColRefCount = 0;
        } else {
            result = _T3DBParse_TableColumnNames(pInfo, pLexer, result, 1);
        }
    } else {
        result = _T3DBParse_TableColumnNames(pInfo, pLexer, result, 0);
    }
    result = _T3DBParse_From(pInfo, pLexer, result);
    return _T3DBParse_Where(pInfo, pLexer, result);
}

int _T3DBParse_Declare(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, unsigned char *pFlag)
{
    TDbSQLTableRef_801FDC18 *pRef;
    struct QueryCursor *pCursor;
    unsigned int n;

    _T3DBLexAdvance(pLexer);
    switch (pLexer->mTokens[0].mType) {
    case 0xB:
        _T3DBLexAdvance(pLexer);
        if (pLexer->mTokens[0].mType == 0x2A) {
            *pFlag = 1;
            _T3DBLexAdvance(pLexer);
        } else {
            *pFlag = 0;
        }
        pInfo->mState = 3;
        pInfo->mUnknown1C = va_arg(pInfo->mArgs, unsigned int);
        _T3DBLexAdvance(pLexer);
        _T3DBLexAdvance(pLexer);
        pInfo->mTableRefs = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[3]);
        n = pInfo->mTableRefCount++;
        _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[3], 1);
        pRef = &pInfo->mTableRefs[n];
        pRef->mId = _T3DBParse_Ref32(pInfo, &pLexer->mTokens[0]);
        pRef->mJoinType = 2;
        pRef->mExpr = 0;
        result = _T3DBParse_Where(pInfo, pLexer, result);
        break;
    case 0xA:
        _T3DBLexAdvance(pLexer);
        pCursor = va_arg(pInfo->mArgs, struct QueryCursor *);
        pInfo->mUnknown1C = (unsigned int)pCursor;
        if (pLexer->mTokens[0].mType == 0x28) {
            pInfo->mState = 2;
            pCursor->mUnknown12 = pInfo;
        } else {
            pInfo->mState = 1;
            pCursor->mUnknown12 = 0;
        }
        *pFlag = 0;
        _T3DBLexAdvance(pLexer);
        _T3DBLexAdvance(pLexer);
        if (pLexer->mTokens[1].mType == 0x41) {
            _T3DBLexAdvance(pLexer);
            result = _T3DBParse_From(pInfo, pLexer, result);
            result = _T3DBParse_Where(pInfo, pLexer, result);
        } else {
            result = _T3DBParse_Select(pInfo, pLexer, result);
        }
        break;
    }
    return result;
}

int _T3DBParse_Delete(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result)
{
    result = _T3DBParse_From(pInfo, pLexer, result);
    return _T3DBParse_Where(pInfo, pLexer, result);
}

int _T3DBParse_Fetch(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result)
{
    struct QueryCursor *pCursor;
    TDbParseInfo_t *pOther;

    _T3DBLexAdvance(pLexer);
    _T3DBLexAdvance(pLexer);
    pInfo->mState = 9;
    pCursor = va_arg(pInfo->mArgs, struct QueryCursor *);
    pInfo->mUnknown1C = (unsigned int)pCursor;
    pOther = pCursor->mUnknown12;
    if (pOther != 0) {
        pInfo->mColRefs = pOther->mColRefs;
        pInfo->mVars = pOther->mVars;
    } else {
        result = _T3DBParse_TableColumnNames(pInfo, pLexer, result, 2);
        pInfo->mTableRefs = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[3]);
        pInfo->mTableRefCount++;
        _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[3], 1);
        pInfo->mTableRefs->mId = ((struct QueryCursor *)pInfo->mUnknown1C)->mUnknown8;
        _T3DBFillPartialTableColRefs(pInfo);
    }
    return result;
}

int _T3DBParse_Update(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result)
{
    TDbSQLTableRef_801FDC18 *pRef;

    _T3DBLexAdvance(pLexer);
    pInfo->mTableRefs = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[3]);
    pInfo->mTableRefCount++;
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[3], 1);
    pRef = pInfo->mTableRefs;
    pRef->mId = _T3DBParse_Ref32(pInfo, &pLexer->mTokens[0]);
    pRef->mJoinType = 2;
    pRef->mExpr = 0;
    pInfo->mTableRefCount++;
    _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[3], 1);
    pRef = &pInfo->mTableRefs[1];
    pRef->mJoinType = 2;
    pRef->mId = -1;
    result = _T3DBParse_Set(pInfo, pLexer, result);
    return _T3DBParse_Where(pInfo, pLexer, result);
}

int _T3DBParse_Insert(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result)
{
    TDbSQLTableRef_801FDC18 *pRef;
    unsigned int id;

    _T3DBLexAdvance(pLexer);
    _T3DBLexAdvance(pLexer);
    id = _T3DBParse_Ref32(pInfo, &pLexer->mTokens[0]);
    if (pLexer->mTokens[1].mType == 0x3E) {
        _T3DBLexAdvance(pLexer);
        pInfo->mUnknown14 = id;
        _T3DBLexAdvance(pLexer);
        id = _T3DBParse_Ref32(pInfo, &pLexer->mTokens[0]);
    }
    if (pLexer->mTokens[1].mType == 0x1E) {
        pInfo->mTableRefs = _T3DBPoolPeek(&__T3DB_Compiler_SQLStack[3]);
        pInfo->mTableRefCount++;
        _T3DBPoolReserve(&__T3DB_Compiler_SQLStack[3], 1);
        pRef = pInfo->mTableRefs;
        pRef->mId = id;
        pRef->mJoinType = 2;
        pRef->mExpr = 0;
        result = _T3DBParse_Set(pInfo, pLexer, result);
    } else {
        pInfo->mUnknown18 = id;
        if (pLexer->mTokens[1].mType == 0x41) {
            pInfo->mState = 6;
            _T3DBLexAdvance(pLexer);
            pInfo->mColRefCount = 0;
        } else {
            pInfo->mState = 7;
            result = _T3DBParse_TableColumnNames(pInfo, pLexer, result, 1);
        }
        _T3DBLexAdvance(pLexer);
        _T3DBLexAdvance(pLexer);
        result = _T3DBParse_From(pInfo, pLexer, result);
        result = _T3DBParse_Where(pInfo, pLexer, result);
    }
    return result;
}

void _T3DBFillFetchedValues(TDbParseInfo_t *pInfo)
{
    TDbLitRef_t *pRef = pInfo->mColRefs;
    TDbSQLVar_t *pVar = pInfo->mVars;
    void *pDst;

    while (pRef->mId != -1) {
        pDst = (void *)pVar->mValue;
        if (pDst != 0) {
            switch (pVar->mType) {
            case TDB_TYPE_STRING:
            case TDB_TYPE_BINARY:
                break;
            case TDB_TYPE_INT:
                if (pVar->mSize <= 8) {
                    *(unsigned char *)pDst = pRef->mUnknown0;
                } else if (pVar->mSize <= 16) {
                    *(unsigned short *)pDst = pRef->mUnknown0;
                } else if (pVar->mSize <= 32) {
                    *(unsigned int *)pDst = pRef->mUnknown0;
                }
                break;
            case TDB_TYPE_UINT:
                if (pVar->mSize <= 8) {
                    *(unsigned char *)pDst = pRef->mUnknown0;
                } else if (pVar->mSize <= 16) {
                    *(unsigned short *)pDst = pRef->mUnknown0;
                } else if (pVar->mSize <= 32) {
                    *(unsigned int *)pDst = pRef->mUnknown0;
                }
                break;
            case TDB_TYPE_FLOAT:
                if (pVar->mSize <= 32) {
                    *(float *)pDst = *(float *)&pRef->mUnknown0;
                } else if (pVar->mSize <= 64) {
                    *(double *)pDst = *(float *)&pRef->mUnknown0;
                }
                break;
            }
        }
        pRef++;
        pVar++;
    }
}

void _T3DBParse_PatchTableRef(TDbParseInfo_t *pInfo)
{
    unsigned int id = pInfo->mTableRefs->mId;
    unsigned int i = pInfo->mColRefCount;
    TDbLitRef_t *pRef;

    if (i != 0) {
        i--;
        while (i-- > 0) {
            pRef = &pInfo->mColRefs[i];
            if (pRef->mTableId == -1) {
                pRef->mTableId = id;
            }
        }
    }
}

static inline unsigned long long _T3DBMakeColumnKey(unsigned int table, unsigned int column)
{
    unsigned long long tab;
    // FAKEMATCH: the do-while(0) only raises the zero-extended id's local-alloc priority (r9:r10 like the target); logic unchanged.
    do {
        tab = table;
    } while (0);
    return (tab << 32) | column;
}

void _T3DBFillPartialTableColRefs(TDbParseInfo_t *pInfo)
{
    unsigned int id = pInfo->mTableRefs->mId;
    TDbExpr_t *pExpr = pInfo->mExprs;
    unsigned int i;

    for (i = 0; i < pInfo->mExprCount; i++, pExpr++) {
        if (pExpr->mLeft.mType == TDB_TYPE_COLUMN && (unsigned int)(pExpr->mLeft.mValue.l >> 32) == -1) {
            pExpr->mLeft.mValue.l = _T3DBMakeColumnKey(id, (unsigned int)pExpr->mLeft.mValue.l);
        }
        if (pExpr->mRight.mType == TDB_TYPE_COLUMN && (unsigned int)(pExpr->mRight.mValue.l >> 32) == -1) {
            pExpr->mRight.mValue.l = _T3DBMakeColumnKey(id, (unsigned int)pExpr->mRight.mValue.l);
        }
    }
    _T3DBParse_PatchTableRef(pInfo);
}

void _T3DBParse_Start(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, struct QueryResult *pResult)
{
    TDbIdxColumnDef_t order[8];
    unsigned char unique;
    struct QueryCursor *pCursor;
    int db = 0;

    if (pLexer->mTokens[0].mType == 0x1F) {
        _T3DBLexAdvance(pLexer);
        db = _T3DBParse_Ref32(pInfo, &pLexer->mTokens[0]);
        pInfo->mUnknown14 = db;
        _T3DBLexAdvance(pLexer);
    }
    switch (pLexer->mTokens[0].mType) {
    case 0x24:
    case 0x25:
        result = _T3DBParse_Declare(pInfo, pLexer, result, &unique);
        _T3DBParse_OrderBy(pInfo, pLexer, result, order, 8);
        _T3DBFillPartialTableColRefs(pInfo);
        switch (pInfo->mState) {
        case 3:
            pResult->mUnknown4 = TDbIdxCreate(db, pInfo->mTableRefs->mId, pInfo->mUnknown1C, order, pInfo->mWhere, unique);
            break;
        case 5:
            ((struct QueryCursor *)pInfo->mUnknown1C)->mUnknown4 = 0;
            _T3DBCreateOutputTable(db, pInfo, order, pResult);
            if (pResult->mUnknown4 == 0 || pResult->mUnknown4 == 0x17 || pResult->mUnknown4 == 0x15 || pResult->mUnknown4 == 0x14) {
                pInfo->mTableRefs[0].mId = pInfo->mUnknown18;
                pInfo->mTableRefs[0].mJoinType = 2;
                pInfo->mTableRefs[0].mExpr = 0;
                pInfo->mTableRefs[1].mId = -1;
                pInfo->mTableRefs[1].mJoinType = 2;
                pInfo->mTableRefs[1].mExpr = 0;
                ((struct QueryCursor *)pInfo->mUnknown1C)->mUnknown8 = pInfo->mUnknown18;
                pResult->mUnknown4 = _TDbQrySelect(pInfo->mUnknown14, pInfo->mTableRefs, 0, order,
                                            (int *)pInfo->mUnknown1C, pResult);
            }
            break;
        case 1:
        case 2:
            ((struct QueryCursor *)pInfo->mUnknown1C)->mUnknown4 = 0;
            ((struct QueryCursor *)pInfo->mUnknown1C)->mUnknown8 = pInfo->mTableRefs->mId;
            pResult->mUnknown4 = _TDbQrySelect(db, pInfo->mTableRefs, pInfo->mWhere, order, (int *)pInfo->mUnknown1C,
                                        pResult);
            if (pResult->mUnknown4 != 0 && pResult->mUnknown4 != 0x17 && pResult->mUnknown4 != 0x15 && pResult->mUnknown4 != 0x14 &&
                pInfo->mState == 2) {
                ((struct QueryCursor *)pInfo->mUnknown1C)->mUnknown12 = 0;
                pInfo->mState = 1;
            }
            break;
        }
        break;
    case 0x11:
        result = _T3DBParse_Select(pInfo, pLexer, result);
        _T3DBFillPartialTableColRefs(pInfo);
        if (pInfo->mState == 8) {
            _T3DBExec_Aggregate(db, pInfo, pResult);
        } else if (pInfo->mUnknown18 != -1) {
            _T3DBParse_OrderBy(pInfo, pLexer, result, order, 8);
            _T3DBCreateOutputTable(db, pInfo, order, pResult);
        } else {
            pResult->mUnknown4 = TDbQryGetSingleRow(db, pInfo->mTableRefs, pInfo->mWhere, pInfo->mColRefs);
            if (pResult->mUnknown4 == 0) {
                _T3DBFillFetchedValues(pInfo);
                pResult->mUnknown0 = 1;
            } else {
                pResult->mUnknown0 = 0;
            }
        }
        break;
    case 0x1C:
        _T3DBParse_Update(pInfo, pLexer, result);
        _T3DBFillPartialTableColRefs(pInfo);
        pResult->mUnknown4 = TDbQrySetRow(db, pInfo->mTableRefs, pInfo->mWhere, pInfo->mColRefs, pResult, 0);
        break;
    case 0x12:
        _T3DBParse_Insert(pInfo, pLexer, result);
        _T3DBFillPartialTableColRefs(pInfo);
        if (pInfo->mState == 7) {
            pResult->mUnknown4 = TDbQryRowCopyTrig(db, pInfo->mTableRefs, pInfo->mWhere, pInfo->mColRefs, pInfo->mUnknown14,
                                        pInfo->mUnknown18, pResult, 0);
        } else if (pInfo->mState == 6) {
            if (pInfo->mWhere != 0 || pInfo->mTableRefCount > 2) {
                unsigned char data[0x800];

                _T3DBEnumColumnLiterals(db, pInfo, data, sizeof(data));
                pResult->mUnknown4 = TDbQryRowCopyTrig(db, pInfo->mTableRefs, pInfo->mWhere, pInfo->mColRefs,
                                            pInfo->mUnknown14, pInfo->mUnknown18, pResult, 0);
            } else {
                pResult->mUnknown4 = TDbTblRowCopyTrig(db, pInfo->mTableRefs->mId, pInfo->mUnknown14, pInfo->mUnknown18,
                                            pResult, 0);
            }
        } else {
            pResult->mUnknown4 = TDbInsertRow(db, pInfo->mTableRefs->mId, pInfo->mColRefs, pResult, 0);
        }
        break;
    case 0x15:
        _T3DBParse_Delete(pInfo, pLexer, result);
        _T3DBFillPartialTableColRefs(pInfo);
        pResult->mUnknown4 = TDbQryDeleteRow(db, pInfo->mTableRefs, pInfo->mWhere, pResult, 0);
        break;
    case 0x13:
        _T3DBParse_Fetch(pInfo, pLexer, result);
        pCursor = (struct QueryCursor *)pInfo->mUnknown1C;
        pResult->mUnknown4 = TDbQryRetrieve(pCursor->mUnknown0, 1, pCursor->mUnknown4++, pInfo->mColRefs);
        if (pResult->mUnknown4 == 0) {
            _T3DBFillFetchedValues(pInfo);
            pResult->mUnknown0 = 1;
        } else {
            pResult->mUnknown0 = 0;
        }
        break;
    default:
        pResult->mUnknown4 = 3;
        break;
    }
}

int _T3DBParse_OrderBy(TDbParseInfo_t *pInfo, TDbLexer_t *pLexer, int result, TDbIdxColumnDef_t *pOrder,
                int count)
{
    TDbToken_t *pNext = &pLexer->mTokens[1];
    int more;

    if (pNext->mType == 0x20) {
        _T3DBLexAdvance(pLexer);
        _T3DBLexAdvance(pLexer);
        do {
            more = 0;
            _T3DBLexAdvance(pLexer);
            result = _T3DBParse_TableColumn(pInfo, pLexer, result, &pLexer->mTokens[0], &pOrder->mTableId,
                                 (unsigned int *)&pOrder->mId);
            if (pOrder->mTableId == -1) {
                pOrder->mTableId = pInfo->mTableRefs->mId;
            }
            switch (pLexer->mTokens[1].mType) {
            case 0x22:
                pOrder->mDescending = 0;
                _T3DBLexAdvance(pLexer);
                break;
            case 0x23:
                pOrder->mDescending = 1;
                _T3DBLexAdvance(pLexer);
                break;
            case 0xE:
                pOrder->mDescending = va_arg(pInfo->mArgs, int);
                _T3DBLexAdvance(pLexer);
                break;
            default:
                pOrder->mDescending = 0;
                break;
            }
            // FAKEMATCH: re-takes the lookahead token address pNext already holds; gives the target's r26/r27 split of the inlined TDbLexNext copies
            pNext = &pLexer->mTokens[1];
            if (pNext->mType == 0x38) {
                _T3DBLexAdvance(pLexer);
                more = 1;
            }
            if (pOrder->mId != -1) {
                pOrder++;
            }
        } while (more);
    }
    pOrder->mTableId = -1;
    pOrder->mId = -1;
    return result;
}


void _T3DBExec_Aggregate(int db, TDbParseInfo_t *pInfo, struct QueryResult *pResult)
{
    TDbColStats_t agg;
    int map[4];
    TDbLitRef_t *pRef = pInfo->mColRefs;
    TDbLitRef_t *pNextRef;
    TDbLitRef_t *pCur;
    unsigned char i = 0;
    unsigned char j;
    int done = 1;
    int count;
    unsigned int op;

    while (pRef->mId != -1) {
        op = pRef->mColumn;
        pNextRef = pRef + 1;
        if (op != -1) {
            memset(map, -1, sizeof(map));
            op -= 0x2B;
            map[op] = i;
            pCur = pNextRef;
            j = i + 1;
            count = 1;
            for (; pCur->mId != -1; pCur++, j++) {
                if (pCur->mColumn != -1 && ((pCur->mTableId == pRef->mTableId && pCur->mId == pRef->mId) ||
                                              (pCur->mColumn == 0x2B && map[0] == -1))) {
                    op = pCur->mColumn - 0x2B;
                    map[op] = j;
                    count++;
                    done++;
                    pCur->mColumn = -1;
                }
            }
            if (count == 1 && map[0] != -1 && pInfo->mTableRefCount <= 2) {
                pResult->mUnknown4 = TDbTblGetCount(db, pInfo->mTableRefs->mId, pInfo->mWhere, &pResult->mUnknown0);
                pInfo->mColRefs->mUnknown0 = pResult->mUnknown0;
            } else {
                pResult->mUnknown4 = TDbQryColStats(db, pInfo->mTableRefs, pInfo->mWhere,
                                            (unsigned long long)pRef->mTableId << 32 | (unsigned int)pRef->mId,
                                            &agg, pResult);
                pResult->mUnknown0 = agg.mCount;
                if (map[0] != -1) {
                    pInfo->mColRefs[map[0]].mUnknown0 = agg.mCount;
                }
                if (map[1] != -1) {
                    pInfo->mColRefs[map[1]].mUnknown0 = agg.mMin.u;
                }
                if (map[2] != -1) {
                    pInfo->mColRefs[map[2]].mUnknown0 = agg.mMax.u;
                }
                if (map[3] != -1) {
                    pInfo->mColRefs[map[3]].mUnknown0 = agg.mSum.u;
                }
            }
            if (pResult->mUnknown4 != 0 && pResult->mUnknown4 != 0x17 && pResult->mUnknown4 != 0x15 && pResult->mUnknown4 != 0x14) {
                pResult->mUnknown0 = 0;
                break;
            }
            pRef->mColumn = -1;
            done++;
            if (done == pInfo->mColRefCount) {
                break;
            }
        }
        pRef = pNextRef;
        i++;
    }
    if (pResult->mUnknown4 == 0 || pResult->mUnknown4 == 0x17 || pResult->mUnknown4 == 0x15 || pResult->mUnknown4 == 0x14) {
        _T3DBFillFetchedValues(pInfo);
    }
}
