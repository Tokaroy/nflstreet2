#ifndef ENGINE_T3DB_TABLE_H
#define ENGINE_T3DB_TABLE_H

#include <string.h>
#include "engine/t3db.h"

typedef struct TDbHuffNode_t {
    unsigned char mChild[2][2];
} TDbHuffNode_t;

/* Defined in the T3DB query and index sources. */
void _TDbDataSetBitData(unsigned int *pData, unsigned int bitOffset, unsigned int bitCount, unsigned int *pValue);
int _TDbIndexZap(TDbIndex_t *pIndex);
int _TDbQryUpdateQIdxsFromLits(TDbQData_t *pStmt, TDbColLiteral_t *pLits, unsigned int *pMask);
int _TDbQryCheckQIdxUsage(TDbTable_t *pTable, unsigned char column, TDbQIdx_t *pQIdx);
int _TDbQryRebuildQIdx(TDbQIdx_t *pQIdx, TDbIdxNode_t **ppCur);
int _TDbQrySetInUse(TDbQData_t *pStmt);
void _TDbQryClearInUse(TDbQData_t *pStmt);
int _TDbQryPrepSimple(TDbQData_t *pStmt, TDbIdxColumnDef_t *pCols, int create);

int _TDbQryFillFromColLits(TDbQData_t *pStmt, TDbColLiteral_t *pLits, unsigned int *pMask);
void _TDbQryClearModFlags(void);
void _TDbQryCallTriggers(void);
void _TDbTblCallInsertTriggers(TDbTable_t *pTable, int row);
void _TDbTblGetFullRow(TDbTable_t *pTable, int row, TDbColLiteral_t *pValues);
void _TDbBlobGetData(TDbTable_t *pTable, TDbColumn_t *pColumn, void *pRow, unsigned char *pOut);
void _TDbDataSetPtrData(unsigned char *pRow, unsigned int bitOffset, unsigned int bitCount, void *pSrc, unsigned int len);
void _TDbDataGetPtrData(unsigned char *pRow, unsigned int bitOffset, unsigned int bitCount, unsigned char *pDst,
                 unsigned int len);
int TDbExtMemAllocTemp(void *pHeap, int size, void *ppMem);
int TDbExtMemRealloc(void *pHeap, void *pOld, int oldSize, int newSize, void *ppMem);

static inline void _TDbTblReadColumn(TDbTable_t *pTable, TDbColumn_t *pColumn, unsigned char *pRow,
                                          TDbColLiteral_t *pValue)
{
    int type = pColumn->mType;

    if ((unsigned int)(type - 13) <= 2) {
        _TDbBlobGetData(pTable, pColumn, pRow, (unsigned char *)pValue->mUnknown0);
    } else if ((unsigned int)type <= 1) {
        _TDbDataGetPtrData(pRow, pColumn->mBitOffset, pColumn->mBitCount, (unsigned char *)pValue->mUnknown0,
                    pColumn->mBitCount >> 3);
    } else {
        _TDbDataGetBitData((unsigned int *)pRow, pColumn->mBitOffset, pColumn->mBitCount, &pValue->mUnknown0, type == 2);
    }
}

static inline void _TDbTblWriteColumn(TDbColumn_t *pColumn, unsigned char *pRow, TDbColLiteral_t *pValue)
{
    int type = pColumn->mType;

    if ((unsigned int)(type - 13) <= 2) {
        return;
    }
    if (type == 0) {
        _TDbDataSetPtrData(pRow, pColumn->mBitOffset, pColumn->mBitCount, (unsigned char *)pValue->mUnknown0,
                    strlen((char *)pValue->mUnknown0));
    } else if (type == 1) {
        _TDbDataSetPtrData(pRow, pColumn->mBitOffset, pColumn->mBitCount, (unsigned char *)pValue->mUnknown0,
                    pColumn->mBitCount >> 3);
    } else {
        _TDbDataSetBitData((unsigned int *)pRow, pColumn->mBitOffset, pColumn->mBitCount, &pValue->mUnknown0);
    }
}

#endif
