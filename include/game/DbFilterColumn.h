#ifndef GAME_DBFILTERCOLUMN_H
#define GAME_DBFILTERCOLUMN_H

#include "game/DbCursor.h"

/* Sets a filter comparing a table/column operand (the table tag in the key's high word) with an integer. */
static inline void DbFilterSetColumn(DbFilter *pFilter, int kind, unsigned int table, unsigned int column,
                                     int valueKind, int value)
{
    pFilter->mUnknown32 = 0x10003;
    pFilter->mUnknown0.mKind = kind;
    pFilter->mUnknown0.mValue.mLong = ((long long)table << 32) | column;
    pFilter->mUnknown16.mKind = valueKind;
    pFilter->mUnknown16.mValue.mInt = value;
}

#endif
