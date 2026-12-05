/* Access to the 'VETS' event table: opens and releases it, counts its rows
   and reads one event row, filling a name from the 'LTSS' table into its
   "<T>" text placeholder. */
#include "game/TDbCompilePerformOp.h"
#include "game/QueryStatus.h"

#include "game/StevTable.h"

#include <string.h>

extern "C" {
void SndgMusicPumpFrame(int a);
int DbFileTblLoad(int a, int tag);
int DbFileTblDestroy(int a, int tag);
int DbUserGetDb(int a);
int DbUserGetCurrent(void);
}

static unsigned char _Stev_bOpen = 0;

extern "C" {
int StevQueryRowCount(void)
{
    int count;
    int total = 0;
    int result = TDbCompilePerformOp(0, "select count(*) into \x85 from 'VETS'\n", &count);

    if (QUERY_STATUS_ACCEPTED(result) && result != 0x17) {
        total = count;
    }
    return total;
}

int StevQueryDiveCount(int dive)
{
    int count;
    int total = 0;
    int result = TDbCompilePerformOp(0, "select count(*) into \x85 from 'VETS' where 'DIVE' = \x85\n", &count, dive);

    if (QUERY_STATUS_ACCEPTED(result) && result != 0x17) {
        total = count;
    }
    return total;
}

int SstlFetchEntry(unsigned int index, int *pLglt, char *pEtnr, int size)
{
    QueryCursor cursor;
    int count;
    int lglt;
    int found = 0;
    int handle = DbUserGetDb(DbUserGetCurrent());
    char etnr[33] = {0};

    TDbCompilePerformOp(0, "use \x8c select count(*) into \x82 from 'LTSS'\n", handle, &count);
    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    TDbCompilePerformOp(0, "use \x8c declare \x8a cursor for select * from 'LTSS'\n", handle, &cursor);
    // FAKEMATCH: never-read clamp of count after the declare call; flow and jump2 delete it, but it keeps count read once more
    // here, which reorders the declare call argument set-up (mr r5 before addi r6) as in the target. No code is left for it.
    {
        int t = count;
        if (t < 0)
            t = 0;
    }
    if (count > 0) {
        cursor.mUnknown4 = index % count;
    } else {
        cursor.mUnknown4 = index;
    }
    TDbCompilePerformOp(0, "use \x8c fetch from \x8a 'LGLT' into \x82 and 'ETNR' into \x88\n", handle, &cursor, &lglt, etnr);
    if (cursor.mUnknown0 != 0) {
        TDbSQLDestroyCursor(&cursor);
    }
    if (strlen(etnr)) {
        if (pLglt) {
            *pLglt = lglt;
        }
        if (pEtnr) {
            strncpy(pEtnr, etnr, size);
        }
        found = 1;
    }
    return found;
}

int StevReadRow(int nets, StevRow_t *pRow)
{
    unsigned char dive;
    unsigned char ites;
    char *pTag;
    int found = 0;
    int result = TDbCompilePerformOp(0,
                             "select 'DIVE' into \x83 and 'ITES' into \x83 and 'DROE' into \x83 and '0PES' into "
                             "\x82 and '1PES' into \x82 and '2PES' into \x82 and '3PES' into \x82 and 'CSIS' into "
                             "\x80 and 'CSOS' into \x80 and 'QRXE' into \x84 and 'PEWR' into \x84 and 'PDWR' into "
                             "\x84 and 'CSWR' into \x84 and 'IUVE' into \x88 from 'VETS' where 'NETS' = \x85\n",
                             &dive, &ites, &pRow->mDroe, &pRow->mPes[0], &pRow->mPes[1], &pRow->mPes[2],
                             &pRow->mPes[3], &pRow->mCsis, &pRow->mCsos, &pRow->mQrxe, &pRow->mPewr,
                             &pRow->mPdwr, &pRow->mCswr, pRow->mIuve, nets);

    if (QUERY_STATUS_ACCEPTED(result) && result != 0x17) {
        pTag = strstr(pRow->mIuve, "<T>");
        if (pTag) {
            SstlFetchEntry(nets, 0, pTag, sizeof(pRow->mIuve) - 1 - (pTag - pRow->mIuve));
        }
        pRow->mDive = dive;
        pRow->mItes = ites;
        pRow->mNets = nets;
        found = 1;
    }
    return found;
}

int SelectTopVetsNets(void)
{
    QueryCursor cursor;
    int value;
    int found = 0;
    int result;

    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    if (TDbCompilePerformOp(0, "declare \x8a fastcursor for select 'NETS' into \x85 from 'VETS' order by 'NETS' desc\n",
                    &cursor, &value) == 0) {
        result = TDbCompilePerformOp(0, "fetch from \x8a\n", &cursor);
        if (QUERY_STATUS_ACCEPTED(result) && result != 0x17) {
            found = value;
        }
    }
    if (cursor.mUnknown0 != 0) {
        TDbSQLDestroyCursor(&cursor);
    }
    return found;
}

int StevFindNets(int dive, int droe)
{
    unsigned char nets;
    int found = 0;
    int result = TDbCompilePerformOp(0, "select 'NETS' into \x83 from 'VETS' where 'DIVE' = \x83 and 'DROE' = \x85\n", &nets,
                             (unsigned char)dive, droe);

    if (QUERY_STATUS_ACCEPTED(result) && result != 0x17) {
        found = nets;
    }
    return found;
}

int StevGetRow(int dive, int droe, StevRow_t *pRow)
{
    int found = 0;
    int nets;

    if (_Stev_bOpen) {
        nets = StevFindNets(dive, droe);
        if (nets) {
            found = StevReadRow(nets, pRow);
        }
    }
    return found;
}

int StevCountDiveRows(int dive)
{
    int result;

    if (!_Stev_bOpen) {
        result = 0;
    } else {
        result = StevQueryDiveCount(dive);
    }
    return result;
}

int StevCountRows(void)
{
    int result;

    if (!_Stev_bOpen) {
        result = 0;
    } else {
        result = StevQueryRowCount();
    }
    return result;
}

int StevClose(void)
{
    if (_Stev_bOpen) {
        DbFileTblDestroy(0, 0x56455453);
        _Stev_bOpen = 0;
    }
    return 1;
}

int StevOpen(void)
{
    int ok = 1;
    int failed;

    SndgMusicPumpFrame(1);
    SndgMusicPumpFrame(0);
    failed = DbFileTblLoad(0, 0x56455453);
    SndgMusicPumpFrame(1);
    SndgMusicPumpFrame(0);
    if (failed == 0) {
        _Stev_bOpen = ok;
    } else {
        _Stev_bOpen = 0;
        ok = 0;
    }
    return ok;
}
}
