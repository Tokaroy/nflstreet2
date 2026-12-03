#ifndef ENGINE_T3DB_COLS_H
#define ENGINE_T3DB_COLS_H

/* Column literal: a value, its table and column reference, and the resolved column index.
   TDbInsertRow (src/engine/t3db.c) and the query code take lists of them; a list ends at mId == -1. */
typedef struct TDbColLiteral_t {
    int mUnknown0;
    unsigned int mTableId;
    int mId;
    unsigned int mColumn;
} TDbColLiteral_t;

/* Column description filled by TDbTblColEnum (src/engine/t3db.c). */
typedef struct TDbColInfo_801F9AB8 {
    int mType;
    int mUnk4;
    int mCol;
    int mSize;
} TDbColInfo_801F9AB8;

#endif
