/* T3DB tables: creating and destroying a table of the in-game database, laying out its columns,
   inserting, deleting and copying rows, growing and truncating the row storage, and calling the
   table's insert and delete triggers. */
#include <string.h>
#include "engine/t3db.h"
#include "engine/t3db_table.h"

int _TDbTblRowTruncate(TDbTable_t *pTable);
int _TDbTblRowGrow(TDbTable_t *pTable, int count);
static void _TDbTblFillColHeader(TDbTable_t *pTable, TDbColumn_t *pFields);

/* Fills one column of the header: the key, type and width come from the field definition; the bit
   offset is read through pOffset. Part of _TDbTblFillColHeader's labeled form (FAKEMATCH there). */
static inline void _TDbTblColInit(TDbColumn_t *pDst, unsigned int key, TDbType_t type, unsigned int bits, const int *pOffset)
{
    pDst->mUnknown8 = key;
    pDst->mType = type;
    pDst->mBitCount = bits;
    pDst->mBitOffset = *pOffset;
}

static void _TDbTblFillColHeader(TDbTable_t *pTable, TDbColumn_t *pFields)
{
    unsigned int i;
    unsigned int numFields = pTable->mColumnCount;
    int bitOffset = 0;
    int byteOffset = 0;
    int halfOffset = 0;
    int wordOffset = 0;
    /* FAKEMATCH: two parts. (a) After the struct copy, the column's key, type and width are set again through the
       inline helper _TDbTblColInit, which takes them as scalars and the bit offset by address. (b) none (-1) is
       both the "no offset yet" value and j's addend (j = i + none for i - 1; the target keeps one hoisted -1
       register for both), and it reaches _TDbTblColInit by address. The address keeps none an ADDRESSOF through
       cse1; purge_addressof then reads it through a fresh copy set in the loop block, which gcse
       cprop turns into li -1 without folding the add, so loop.c hoists the -1 and the add keeps the register
       (add. r12,r11,r25) instead of subic. r12,r11,1. Measured: the same four stores written in place 91.13%
       (432 B); a helper taking the source column pointer 94.56-95.40%; this helper with a plain -1 and
       j = i - 1 99.16%; none passed by value 97.34%; &none kept but j = i - 1 99.16%; a separate address-taken -1 for the helper with j
       still adding none 99.16%; exact needs all three levers together: the helper, the address-taken -1, and that
       same local reused as j's addend. */
    int none = -1;

    for (i = 0; i < numFields; i++) {
        int j;

        j = i + none;
        if (j >= 0) {
            do {
                if (pFields[i].mUnknown8 >= pTable->mColumns[j].mUnknown8) {
                    break;
                }
                pTable->mColumns[j + 1] = pTable->mColumns[j];
            } while (--j >= 0);
        }
        pTable->mColumns[j + 1] = pFields[i];
        _TDbTblColInit(pTable->mColumns + j + 1, pFields[i].mUnknown8, pFields[i].mType, pFields[i].mBitCount, &none);
        if (pFields[i].mBitCount == 32) {
            halfOffset += 32;
            byteOffset += 32;
            bitOffset += 32;
        } else if (pFields[i].mBitCount == 16) {
            byteOffset += 16;
            bitOffset += 16;
        } else if ((pFields[i].mBitCount & 7) == 0) {
            bitOffset += pFields[i].mBitCount;
        }
    }
    for (i = 0; i < pTable->mColumnCount; i++) {
        if (pTable->mColumns[i].mBitCount == 32) {
            pTable->mColumns[i].mBitOffset = wordOffset;
            wordOffset += 32;
        } else if (pTable->mColumns[i].mBitCount == 16) {
            pTable->mColumns[i].mBitOffset = halfOffset;
            halfOffset += 16;
        } else if ((pTable->mColumns[i].mBitCount & 7) == 0) {
            pTable->mColumns[i].mBitOffset = byteOffset;
            byteOffset += pTable->mColumns[i].mBitCount;
        } else {
            pTable->mColumns[i].mBitOffset = bitOffset;
            bitOffset += pTable->mColumns[i].mBitCount;
        }
    }
}

void _TDbTblCallInsertTriggers(TDbTable_t *pTable, int record)
{
    int bDecoded = 0;
    unsigned int k;

    for (k = 0; k <= 3; k++) {
        if (pTable->mCallbacks[k] != 0) {
            if (!bDecoded) {
                TDbColLiteral_t *pValue = pTable->mUnknown10;
                unsigned char i = 0;

                do {
                    _TDbTblReadColumn(pTable, &pTable->mColumns[i], pTable->mRows + pTable->mRowSize * record, pValue);
                    if (pTable->mColumns[i].mType == 0) {
                        ((unsigned char *)pValue->mUnknown0)[pTable->mColumns[i].mBitCount >> 3] = 0;
                    }
                    pValue->mId = pTable->mColumns[i].mUnknown8;
                    pValue++;
                    i++;
                } while (i < pTable->mColumnCount);
                pValue->mId = -1;
                bDecoded = 1;
            }
            pTable->mCallbacks[k]((int)pTable->mDb->mId, pTable->mId, 0, 0, pTable->mUnknown10);
        }
    }
}

void _TDbTblGetFullRow(TDbTable_t *pTable, int record, TDbColLiteral_t *pValue)
{
    unsigned char *pRecord = pTable->mRows + record * pTable->mRowSize;
    unsigned char i = 0;

    do {
        _TDbTblReadColumn(pTable, &pTable->mColumns[i], pRecord, pValue);
        if (pTable->mColumns[i].mType == 0) {
            ((unsigned char *)pValue->mUnknown0)[pTable->mColumns[i].mBitCount >> 3] = 0;
        }
        pValue->mId = pTable->mColumns[i].mUnknown8;
        pValue++;
        i++;
    } while (i < pTable->mColumnCount);
    pValue->mId = -1;
}

unsigned char _TDbTblResolveColRef(TDbTable_t *pTable, int id)
{
    unsigned char result;

    if ((unsigned int)id > 0xFE) {
        int hi = pTable->mColumnCount - 1;
        int lo = pTable->mColumns[0].mUnknown8 == 0xFFFF;

        result = 0xFF;
        while (lo <= hi) {
            int mid = ((hi - lo) >> 1) + lo;
            int diff = id - pTable->mColumns[mid].mUnknown8;

            if (diff == 0) {
                result = mid;
                break;
            }
            if (diff < 0) {
                if (mid == hi) {
                    if (id == pTable->mColumns[lo].mUnknown8) {
                        result = lo;
                    }
                    break;
                }
                hi = mid;
            } else {
                if (mid == lo) {
                    if (id == pTable->mColumns[hi].mUnknown8) {
                        result = hi;
                    }
                    break;
                }
                lo = mid;
            }
        }
    } else {
        result = (unsigned char)id < pTable->mColumnCount ? (unsigned char)id : 0xFF;
    }
    return result;
}

TDbTable_t *_TDbTblFindTable(TDbDatabase_t *pDb, int id)
{
    TDbTable_t *pTable;

    for (pTable = pDb->mTables; pTable != 0; pTable = pTable->mNext) {
        if (id == pTable->mId) {
            break;
        }
    }
    return pTable;
}

int _TDbTblCreate(TDbDatabase_t *pOwner, int tableId, TDbColumn_t *pDefs, int capacity)
{
    TDbTable_t *pTable;
    int err = 0;
    int bHuffman = 0;
    unsigned int recBits = 0;
    unsigned char n;
    int bBlob = 0;
    unsigned int words;

    for (n = 0; pDefs[n].mUnknown8 != -1; n++) {
        recBits += pDefs[n].mBitCount;
        if (n > 0xFD) {
            err = 0x2F;
            break;
        }
        if (pDefs[n].mUnknown8 <= 0xFE) {
            err = 3;
            break;
        }
    }
    if (bBlob && bHuffman) {
        err = 3;
    }
    if (err == 0) {
        if (recBits < 16) {
            recBits = 16;
        }
        words = (recBits + 32) >> 5;
        recBits = words * 4;
        _TDbMemNotify(2, (int)pOwner->mId, tableId);
        err = TDbExtMemAlloc(pOwner->mHeap, n * sizeof(TDbColumn_t) + 0x4C, &pTable);
        if (err == 0) {
            pTable->mRowSize = recBits;
            pTable->mCapacity = capacity;
            pTable->mNominalCapacity = capacity;
            pTable->mRowCount = 0;
            pTable->mDeletedCount = 0;
            pTable->mFirstDeletedRow = 0xFFFF;
            pTable->mColumnCount = n;
            pTable->mDeletedBit = words * 32 - 1;
            pTable->mDb = pOwner;
            pTable->mId = tableId;
            pTable->mFlags = 2;
            pTable->mIndexes = 0;
            pTable->mExtraData = 0;
            pTable->mExtraSize = 0;
            pTable->mUnknownC = pTable->mUnknown10 = 0;
            if (bBlob) {
                pTable->mFlags |= 0x20;
            } else if (bHuffman) {
                pTable->mFlags |= 0x40;
            }
            if (capacity != 0) {
                err = TDbExtMemAlloc(pOwner->mHeap, pTable->mRowSize * capacity, &pTable->mRows);
                if (err != 0) {
                    TDbExtMemFree(pOwner->mHeap, pTable, n * sizeof(TDbColumn_t) + 0x4C);
                } else {
                    memset(pTable->mRows, 0, pTable->mRowSize * capacity);
                }
            }
        }
        if (_tDbMemAllocInfoCallback != 0) {
            TDbMemEvent_t event;

            event.mType = 4;
            event.mUnknown4 = -1;
            event.mUnknown8 = -1;
            _tDbMemAllocInfoCallback(&event);
        }
        if (err == 0) {
            _TDbTblFillColHeader(pTable, pDefs);
            if (pOwner->mTables == 0) {
                pOwner->mTables = pTable;
            } else {
                pTable->mNext = pOwner->mTables;
                while (pTable->mNext->mNext != 0) {
                    pTable->mNext = pTable->mNext->mNext;
                }
                pTable->mNext->mNext = pTable;
            }
            pTable->mNext = 0;
            for (n = 0; n <= 3; n++) {
                pTable->mCallbacks[n] = 0;
            }
        }
    }
    return err;
}

int _TDbTblDestroy(TDbTable_t *pTable)
{
    TDbQuery_t *pQuery;

    for (pQuery = _tDbQueries; pQuery != 0; pQuery = pQuery->mNext) {
        if (pQuery->mState == 3) {
            unsigned int j;

            for (j = 0; j < pQuery->mSource.mQIdx->mStmt->mTableCount; j++) {
                if (pQuery->mSource.mQIdx->mStmt->mTables[j] == pTable) {
                    break;
                }
            }
            if (j >= pQuery->mSource.mQIdx->mStmt->mTableCount) {
                continue;
            }
        } else {
            if (pQuery->mDb != pTable->mDb) {
                continue;
            }
            if ((pQuery->mState == 0 ? pQuery->mSource.mTable : pQuery->mSource.mIndex->mTable) != pTable) {
                continue;
            }
        }
        return 0x10;
    }
    while (pTable->mIndexes != 0) {
        _TDbIndexDestroy(pTable->mIndexes);
    }
    if (pTable->mUnknown10 != 0) {
        unsigned int size = (pTable->mColumnCount + 1) * sizeof(TDbColLiteral_t);
        unsigned char i = 0;

        do {
            if ((unsigned int)pTable->mColumns[i].mType <= 1) {
                size += 1 + (pTable->mColumns[i].mBitCount >> 3);
            }
            i++;
        } while (i < pTable->mColumnCount);
        TDbExtMemFree(pTable->mDb->mHeap, pTable->mUnknown10, ((size + 3) & ~3) * 2);
    }
    if (pTable == pTable->mDb->mTables) {
        pTable->mDb->mTables = pTable->mNext;
    } else {
        TDbTable_t *pPrev = pTable->mDb->mTables;

        while (pPrev->mNext != pTable) {
            pPrev = pPrev->mNext;
        }
        pPrev->mNext = pTable->mNext;
    }
    if (pTable->mCapacity != 0) {
        TDbExtMemFree(pTable->mDb->mHeap, pTable->mRows, pTable->mRowSize * pTable->mCapacity);
    }
    if ((pTable->mFlags & 0x60) && pTable->mExtraSize != 0 && pTable->mExtraData != 0) {
        TDbExtMemFree(pTable->mDb->mHeap, pTable->mExtraData, pTable->mExtraSize);
    }
    TDbExtMemFree(pTable->mDb->mHeap, pTable, pTable->mColumnCount * sizeof(TDbColumn_t) + 0x4C);
    return 0;
}

int _TDbTblInsertRow(TDbTable_t *pTable, TDbColLiteral_t *pValues, TDbResult_t *pResult)
{
    int err = 0;
    unsigned int record = 0;
    int bReused = 0;
    unsigned char *pRecord;
    TDbColLiteral_t *pValue;
    TDbIndex_t *pIndex;

    if (pTable->mFlags & 0x60) {
        return 0x31;
    }
    pResult->mCount = err;
    _TDbQryClearModFlags();
    if (pTable->mFlags & 1) {
        pResult->mErr = 0x1E;
        return 0x1E;
    }
    pTable->mFlags |= 1;
    if ((pTable->mFlags & 8) && pTable->mCapacity == 0) {
        _TDbTblRowGrow(pTable, pTable->mNominalCapacity);
    }
    if (pTable->mDeletedCount != 0) {
        record = pTable->mFirstDeletedRow;
        bReused = 1;
        pTable->mDeletedCount--;
        pTable->mFirstDeletedRow = *(unsigned short *)(pTable->mRows + pTable->mRowSize * record);
    } else if (pTable->mRowCount < pTable->mCapacity) {
        record = pTable->mRowCount++;
    } else {
        err = 0x13;
    }
    if (err == 0) {
        pRecord = pTable->mRows + pTable->mRowSize * record;
        memset(pRecord, 0, pTable->mRowSize);
        for (pValue = pValues; pValue->mId != -1; pValue++) {
            _TDbTblWriteColumn(&pTable->mColumns[pValue->mColumn], pRecord, pValue);
        }
        for (pIndex = pTable->mIndexes; pIndex != 0; pIndex = pIndex->mNext) {
            err = _TDbIndexRowAdd(pIndex, record);
            if (err != 0) {
                for (pIndex = pTable->mIndexes; pIndex != 0; pIndex = pIndex->mNext) {
                    _TDbIndexRowDelete(pIndex, record);
                }
                break;
            }
        }
        if (err == 0) {
            TDbQuery_t *pQuery;

            for (pQuery = _tDbQueries; pQuery != 0; pQuery = pQuery->mNext) {
                if (pQuery->mState == 3 && _TDbQryCheckQIdxUsage(pTable, 0xFF, pQuery->mSource.mQIdx) != 0) {
                    _TDbQryRebuildQIdx(pQuery->mSource.mQIdx, &pQuery->mCur);
                }
            }
            pTable->mFlags |= 4;
        } else if (bReused) {
            unsigned char *pFlags;

            memset(pRecord, 0, pTable->mRowSize);
            pFlags = pTable->mRows + pTable->mRowSize * record;
            pFlags += pTable->mDeletedBit >> 3;
            *pFlags |= 1 << (7 - (pTable->mDeletedBit & 7));
            *(unsigned short *)(pTable->mRows + pTable->mRowSize * record) = pTable->mFirstDeletedRow;
            pTable->mFirstDeletedRow = record;
            pTable->mDeletedCount++;
        } else {
            pTable->mRowCount--;
        }
        if (err == 0) {
            int bDecoded = 0;
            int k;

            for (k = 0; k <= 3; k++) {
                if (pTable->mCallbacks[k] != 0) {
                    if (!bDecoded) {
                        unsigned char i = 0;

                        pValue = pTable->mUnknown10;
                        do {
                            _TDbTblReadColumn(pTable, &pTable->mColumns[i], pRecord, pValue);
                            pValue->mId = pTable->mColumns[i].mUnknown8;
                            pValue++;
                            i++;
                        } while (i < pTable->mColumnCount);
                        pValue->mId = -1;
                        bDecoded = 1;
                    }
                    pTable->mCallbacks[k]((int)pTable->mDb->mId, pTable->mId, 0, 0, pTable->mUnknown10);
                }
            }
        }
    }
    pTable->mFlags &= ~1;
    if (err == 0) {
        _TDbQryCallTriggers();
    }
    pResult->mCount = err == 0;
    pResult->mUnknown08 = 0;
    pResult->mErr = err;
    return err;
}

void _TDbTblDeleteSingleRow(TDbTable_t *pTable, int record)
{
    int k;
    unsigned char *pRecord;
    unsigned char i;

    for (k = 0; k <= 3; k++) {
        if (pTable->mCallbacks[k] != 0) {
            break;
        }
    }
    pRecord = pTable->mRows + pTable->mRowSize * record;
    i = 0;
    if (k <= 3) {
        TDbColLiteral_t *pValue = pTable->mUnknownC;

        do {
            _TDbTblReadColumn(pTable, &pTable->mColumns[i], pRecord, pValue);
            pValue->mId = pTable->mColumns[i].mUnknown8;
            pValue++;
            i++;
        } while (i < pTable->mColumnCount);
        pValue->mId = -1;
    }
    {
        unsigned char *pFlags = pTable->mRows + pTable->mRowSize * record;

        pFlags += pTable->mDeletedBit >> 3;
        *pFlags |= 1 << (7 - (pTable->mDeletedBit & 7));
    }
    *(unsigned short *)(pTable->mRows + pTable->mRowSize * record) = pTable->mFirstDeletedRow;
    pTable->mFirstDeletedRow = record;
    pTable->mFlags |= 4;
    pTable->mDeletedCount++;
    for (k = 0; k <= 3; k++) {
        if (pTable->mCallbacks[k] != 0) {
            pTable->mCallbacks[k]((int)pTable->mDb->mId, pTable->mId, 1, pTable->mUnknownC, 0);
        }
    }
    if ((pTable->mFlags & 8) && pTable->mRowCount == pTable->mDeletedCount) {
        _TDbTblRowTruncate(pTable);
    }
}

int _TDbTblRowGrow(TDbTable_t *pTable, int count)
{
    int err;

    if (pTable->mFlags & 0x60) {
        return 0x31;
    }
    _TDbMemNotify(2, (int)pTable->mDb->mId, pTable->mId);
    if (pTable->mCapacity == 0) {
        err = TDbExtMemAlloc(pTable->mDb->mHeap, pTable->mRowSize * count, &pTable->mRows);
    } else {
        err = TDbExtMemRealloc(pTable->mDb->mHeap, pTable->mRows, pTable->mRowSize * pTable->mCapacity,
                          pTable->mRowSize * count, &pTable->mRows);
    }
    if (err == 0) {
        pTable->mCapacity = count;
        pTable->mNominalCapacity = count;
    }
    if (_tDbMemAllocInfoCallback != 0) {
        TDbMemEvent_t event;

        event.mType = 4;
        event.mUnknown4 = -1;
        event.mUnknown8 = -1;
        _tDbMemAllocInfoCallback(&event);
    }
    return err;
}

int _TDbTblRowTruncate(TDbTable_t *pTable)
{
    TDbIndex_t *pIndex;

    if (pTable->mFlags & 0x60) {
        return 0x31;
    }
    for (pIndex = pTable->mIndexes; pIndex != 0; pIndex = pIndex->mNext) {
        _TDbIndexZap(pIndex);
    }
    if (pTable->mCapacity != 0) {
        TDbExtMemFree(pTable->mDb->mHeap, pTable->mRows, pTable->mRowSize * pTable->mCapacity);
    }
    pTable->mCapacity = 0;
    pTable->mDeletedCount = 0;
    pTable->mRowCount = 0;
    pTable->mFirstDeletedRow = 0xFFFF;
    return 0;
}

int _TDbTblRowCopyTrig(TDbTable_t *pSrc, TDbTable_t *pDst, TDbResult_t *pResult)
{
    int err = 0;
    unsigned int record = 0;
    unsigned int maxBits = 0;
    unsigned char map[256];
    unsigned char *pBuf;
    TDbMemEvent_t event;
    TDbMemEvent_t *pEvent;
    void *pData;
    unsigned char i;
    unsigned short rec;

    pResult->mCount = err;
    pBuf = 0;
    if (pDst->mFlags & 1) {
        pResult->mErr = 0x1E;
        return 0x1E;
    }
    if (pDst->mFlags & 0x60) {
        pResult->mErr = 0x31;
        return 0x31;
    }
    pDst->mFlags |= 1;
    for (i = 0; i < pDst->mColumnCount; i++) {
        map[i] = _TDbTblResolveColRef(pSrc, pDst->mColumns[i].mUnknown8);
        if (map[i] != 0xFF) {
            unsigned int type = pSrc->mColumns[map[i]].mType;

            if (type - 13 <= 2 || type <= 1) {
                if (pSrc->mColumns[map[i]].mBitCount > maxBits) {
                    maxBits = pSrc->mColumns[map[i]].mBitCount;
                }
            }
        }
    }
    if (maxBits != 0) {
        int type = 2;
        int dbId = (int)pSrc->mDb->mId;
        int tableId = pSrc->mId;

        pEvent = &event;
        if (_tDbMemAllocInfoCallback != 0) {
            event.mType = type;
            event.mUnknown4 = dbId;
            event.mUnknown8 = tableId;
            _tDbMemAllocInfoCallback(pEvent);
        }
        pResult->mErr = TDbExtMemAlloc(pSrc->mDb->mHeap, maxBits + 1, &pBuf);
        if (pResult->mErr != 0) {
            return pResult->mErr;
        }
        if (_tDbMemAllocInfoCallback != 0) {
            pEvent->mType = 4;
            pEvent->mUnknown4 = -1;
            pEvent->mUnknown8 = -1;
            _tDbMemAllocInfoCallback(pEvent);
        }
    }
    _TDbQryClearModFlags();
    for (rec = 0; rec < pSrc->mRowCount; rec++) {
        int bReused;

        if (_TDbRowIsDeleted(pSrc, rec)) {
            continue;
        }
        if (pDst->mCapacity == 0 && (pDst->mFlags & 8)) {
            _TDbTblRowGrow(pDst, pDst->mNominalCapacity);
        }
        bReused = 0;
        if (pDst->mDeletedCount != 0) {
            record = pDst->mFirstDeletedRow;
            bReused = 1;
            pDst->mDeletedCount--;
            pDst->mFirstDeletedRow = *(unsigned short *)(pDst->mRows + pDst->mRowSize * record);
        } else if (pDst->mRowCount < pDst->mCapacity) {
            record = pDst->mRowCount++;
        } else {
            err = 0x13;
        }
        if (err != 0) {
            continue;
        }
        memset(pDst->mRows + pDst->mRowSize * record, 0, pDst->mRowSize);
        for (i = 0; i < pDst->mColumnCount; i++) {
            if (map[i] == 0xFF) {
                continue;
            }
            pData = pBuf;
            _TDbTblReadColumn(pSrc, &pSrc->mColumns[map[i]], pSrc->mRows + pSrc->mRowSize * rec, (TDbColLiteral_t *)&pData);
            _TDbTblWriteColumn(&pDst->mColumns[i], pDst->mRows + pDst->mRowSize * record, (TDbColLiteral_t *)&pData);
        }
        {
            TDbIndex_t *pIndex;

            for (pIndex = pDst->mIndexes; pIndex != 0; pIndex = pIndex->mNext) {
                err = _TDbIndexRowAdd(pIndex, record);
                if (err != 0) {
                    for (pIndex = pDst->mIndexes; pIndex != 0; pIndex = pIndex->mNext) {
                        _TDbIndexRowDelete(pIndex, record);
                    }
                    break;
                }
            }
        }
        if (err == 0) {
            unsigned char *pFlags = pDst->mRows + pDst->mRowSize * record;

            pFlags += pDst->mDeletedBit >> 3;
            *pFlags &= ~(1 << (7 - (pDst->mDeletedBit & 7)));
            pDst->mFlags |= 4;
            pResult->mCount++;
            _TDbTblCallInsertTriggers(pDst, record);
        } else if (bReused) {
            unsigned char *pFlags = pDst->mRows + pDst->mRowSize * record;

            pFlags += pDst->mDeletedBit >> 3;
            *pFlags |= 1 << (7 - (pDst->mDeletedBit & 7));
            *(unsigned short *)(pDst->mRows + pDst->mRowSize * record) = pDst->mFirstDeletedRow;
            pDst->mFirstDeletedRow = record;
            pDst->mDeletedCount++;
        } else {
            pDst->mRowCount--;
        }
    }
    if (maxBits != 0) {
        TDbExtMemFree(pSrc->mDb->mHeap, pBuf, maxBits + 1);
    }
    pDst->mFlags &= ~1;
    if (pResult->mCount != 0) {
        _TDbQryCallTriggers();
    }
    pResult->mErr = err;
    return err;
}
