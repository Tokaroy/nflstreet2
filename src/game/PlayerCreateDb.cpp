/* Player database support for creating and picking players: reads and writes
   the create-a-player columns of the PLAY table (gear colours, skin tone,
   names, face features, the per-side pick flags), counts the player pools and
   the unlockable players, and generates new players for PlayerRecordCreate by
   drawing random names, a face and attributes and inserting the record. */
#include "game/PlayerCreateRecord.h"
#include "game/FaceFeatures.h"
#include "game/DbTableCursor.h"
#include "game/FchrCursor.h"
#include "game/DbCursor.h"
#include "game/PlayerCursor.h"
#include "game/GearDb.h"
#include "game/TDbCompilePerformOp.h"
#include "game/SyncRandGetRange.h"


extern "C" {
int DbCursorGetRow(DbCursor *pObject);
void GearDbOpenType(DbCursor *pCursor, int value);
void GearDbClose(DbCursor *pCursor);
int GearDbSeekId(DbCursor *pCursor, int key, int *pResult);
int PlayerRecordCreate(int a, int b, int mode, int c);
void PlayerRecordCopyTeam(int a, int b, int mode);
int PlayerQueryOpen(int *pId, int *pPos, int *pValue, int a, int b, int c, int mode);
void PlayerQueryClose(int which);
int PlayerDbGetId(PlayerCursor *pObject);
void SndgMusicPumpFrame(int a);
int UserProfileGetSelected(unsigned char index);
int toupper(int c);
unsigned int DbYalpGetOverallRating(int category, int *pValues, int a);
int DbUtilRandomRange(unsigned int low, unsigned int high);
int DbFileTblLoad(int a, int tag);
int DbFileTblDestroy(int a, int tag);
int DbUserGetId(int index);
int DbUserGetDb(int handle);

int PlayerDbGetFaceId(PlayerCursor *pObject);
int PlayerGetUnlockedCount(int count, unsigned int *pOut);
int PlayerGetUnlockRosterCount(void);

extern int _PlayerCreateDb_aGearColorColumns[18];
extern int _PlayerCreateDb_aRecordGroups[];
extern int _PlayerCreateDb_aUnlockPlayerIds[];
extern const int gPlayerBodyTypePflt[];
static DbCursor _PlayerCreateDb_sGearColorCursor;
static QueryCursor _PlayerCreateDb_sFirstNameCursor;
static QueryCursor _PlayerCreateDb_sLastNameCursor;

static unsigned char _PlayerCreateDb_bNamesOpen = 0;
static int _PlayerCreateDb_iFirstNameCount = 0;
static int _PlayerCreateDb_iLastNameCount = 0;

void PlayerGearColorsOpen(void)
{
    DbCursorOpen(&_PlayerCreateDb_sGearColorCursor, 0x4C434750, 0x44494750, 0, 0, 0x54415453);
}

void PlayerGearColorsClose(void)
{
    DbCursorClose(&_PlayerCreateDb_sGearColorCursor);
}

int PlayerGearColorsRead(PlayerCursor *pObject, unsigned char *p)
{
    int found = 0;

    if (DbCursorFindInt(&_PlayerCreateDb_sGearColorCursor, 0x44494750, PlayerDbGetId(pObject), 0, 0)) {
        DbColumnValue columns[19];
        int i;

        found = 1;
        for (i = 0; i < 18; i++) {
            columns[i].Set(0x4C434750, _PlayerCreateDb_aGearColorColumns[i], 0);
        }
        columns[18].SetEnd();
        pObject->Read(columns);
        for (i = 0; i < 18; i++) {
            p[i] = columns[i].mValue;
        }
    }
    return found;
}

int PlayerDbGetSkinTone(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x494B5350);
}

void PlayerDbSetFirstName(PlayerCursor *pObject, char *pBuffer, int size)
{
    DbCursorSetString(pObject, 0x414E4650, pBuffer, size);
}

void PlayerDbSetLastName(PlayerCursor *pObject, char *pBuffer, int size)
{
    DbCursorSetString(pObject, 0x414E4C50, pBuffer, size);
}

unsigned int PlayerRatingsScore(int category, int *pValues)
{
    int values[10];

    values[0] = pValues[0];
    values[1] = pValues[4];
    values[2] = pValues[1];
    values[3] = pValues[3];
    values[4] = pValues[2];
    values[5] = pValues[5];
    values[6] = pValues[6];
    values[7] = pValues[7];
    values[8] = pValues[8];
    values[9] = pValues[9];
    return DbYalpGetOverallRating(category, values, 0);
}

void PlayerDbSetPickedFlag(PlayerCursor *pObject, unsigned char side, int a)
{
    unsigned int flags = DbCursorGetInt(pObject, 0x47494C50);

    if (a) {
        if (side == 0) {
            flags |= 1;
        } else {
            flags |= 2;
        }
    } else {
        if (side == 0) {
            flags &= ~1;
        } else {
            flags &= ~2;
        }
    }
    DbCursorSetInt(pObject, 0x47494C50, flags);
}

int PlayerDbGetPickedFlag(PlayerCursor *pObject, int a)
{
    if (a != 0) {
        return (DbCursorGetInt(pObject, 0x47494C50) >> 1) & 1;
    }
    return DbCursorGetInt(pObject, 0x47494C50) & 1;
}

int PlayerDbFindNextPicked(PlayerCursor *pObject, int a, int b, int *pResult, int *pPosition)
{
    DbCursor *pCursor = (DbCursor *)pObject;
    int first;
    int second;
    int row = DbCursorGetRow(pCursor);
    int position = -1;
    int found1 = DbCursorFindInt(pCursor, 0x47494C50, 3, a, &first);
    int found2;
    int found;

    DbCursorSeek(pCursor, row);
    found2 = DbCursorFindInt(pCursor, 0x47494C50, b == 0 ? 1 : 2, a, &second);
    if (found1) {
        if (found2) {
            position = second;
            if (position > first) {
                position = first;
            }
        } else {
            position = first;
        }
    } else if (found2) {
        position = second;
    }
    found = 0;
    if (found1 || found2) {
        found = 1;
    }
    if (found) {
        DbCursorSeek(pCursor, position);
        if (pResult) {
            *pResult = PlayerDbGetId(pObject);
        }
        if (pPosition) {
            *pPosition = position;
        }
    }
    return found;
}

void PlayerDbGetFaceFeatures(PlayerCursor *pObject, FaceFeatures_t *pBlock)
{
    FchrCursor cursor;

    cursor.OpenFchrTable();
    cursor.FindFchrRow(PlayerDbGetFaceId(pObject), 0);
    pBlock->mUnknown0[0] = cursor.GetFchrFhstCode();
    pBlock->mUnknown0[1] = DbCursorGetInt(pObject, 0x57424650);
    pBlock->mUnknown0[2] = DbCursorGetInt(pObject, 0x41454650) + 8;
    pBlock->mUnknown0[3] = DbCursorGetInt(pObject, 0x54484C50);
    pBlock->mUnknown0[4] = DbCursorGetInt(pObject, 0x4F4D4650) + 0x15;
    pBlock->mUnknown0[5] = DbCursorGetInt(pObject, 0x504C4650) + 0x1E;
    pBlock->mUnknown0[6] = DbCursorGetInt(pObject, 0x434A4650) + 0x22;
    pBlock->mUnknown0[7] = DbCursorGetInt(pObject, 0x59454650) + 0x30;
    pBlock->mUnknown0[8] = DbCursorGetInt(pObject, 0x4F4E4650) + 0x48;
    pBlock->mUnknown0[9] = DbCursorGetInt(pObject, 0x54425950);
}

int PlayerDbGetFaceId(PlayerCursor *pObject)
{
    return DbCursorGetInt(pObject, 0x48464650);
}

void PlayerDbSetFaceId(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x48464650, value);
}

int PlayerDbGetEyebrows(PlayerCursor *pObject)
{
    int value = DbCursorGetInt(pObject, 0x42454650);

    if (value > 2) {
        value = 0;
    }
    return value;
}

void PlayerDbSetEyebrows(PlayerCursor *pObject, int value)
{
    DbCursorSetInt(pObject, 0x42454650, value);
}

void PlayerDbSetFaceFeatures(PlayerCursor *pObject, FaceFeatures_t *pBlock)
{
    DbCursorSetInt(pObject, 0x57424650, pBlock->mUnknown0[1]);
    DbCursorSetInt(pObject, 0x41454650, pBlock->mUnknown0[2] - 8);
    DbCursorSetInt(pObject, 0x54484C50, pBlock->mUnknown0[3]);
    DbCursorSetInt(pObject, 0x4F4D4650, pBlock->mUnknown0[4] - 0x15);
    DbCursorSetInt(pObject, 0x504C4650, pBlock->mUnknown0[5] - 0x1E);
    DbCursorSetInt(pObject, 0x434A4650, pBlock->mUnknown0[6] - 0x22);
    DbCursorSetInt(pObject, 0x59454650, pBlock->mUnknown0[7] - 0x30);
    DbCursorSetInt(pObject, 0x4F4E4650, pBlock->mUnknown0[8] - 0x48);
}

int PlayerPoolGetCount(int index)
{
    int result;

    switch (index) {
    case 0:
        result = PlayerQueryOpen(0, 0, 0, -1, -1, -1, 0);
        PlayerQueryClose(0);
        return result;
    case 1: {
        int count = PlayerGetUnlockRosterCount();
        unsigned int teams = 0;

        return PlayerGetUnlockedCount(count, &teams);
    }
    case 2:
        return 42;
    case 3: {
        PlayerCursor cursor;
        PlayerCursorQuery desc;

        desc.mUnknown4 = 3;
        desc.mUnknown8 = 1;
        desc.mUnknown0 = 0;
        PlayerCursorOpen(&cursor, &desc, 0x54415453);
        result = DbCursorGetRowCount((DbCursor *)&cursor);
        PlayerCursorClose(&cursor);
        return result;
    }
    }
    return -1;
}

void PlayerRecordSaveTeam(int a, int b)
{
    PlayerRecordCopyTeam(a, b, 0);
}

void PlayerRecordLoadTeam(int a, int b)
{
    PlayerRecordCopyTeam(a, b, 1);
}

}

#include "game/DbTableCursorInline.h"

extern "C" {

int PlayerGetUnlockedCount(int count, unsigned int *pOut)
{
    int result;
    unsigned int pad;
    int i;

    *pOut = 0;
    result = count - 10;
    for (pad = 0; pad <= 1; pad++) {
        int db = UserProfileGetSelected(pad);

        if (db != -1) {
            int handle = DbUserGetDb(DbUserGetId((signed char)db));
            DbTableCursor cursor;

            cursor.OpenTable(0x464E4955, 0x44494755, 0, 0, handle);
            *pOut |= cursor.GetColumnInt(0x504C5555);
        }
    }
    for (i = 0; i < 10; i++) {
        if (*pOut & (1 << i)) {
            result++;
        }
    }
    return result;
}

void PlayerUnlockAll(int db)
{
    int mask = 0;
    int i = 0;

    for (i = 0; i < 10; i++) {
        mask |= 1 << i;
    }
    {
        int handle = DbUserGetDb(DbUserGetId(db));
        DbTableCursor cursor;

        cursor.OpenTable(0x464E4955, 0x44494755, 0, 0, handle);
        cursor.SetColumnInt(0x504C5555, mask);
    }
}

void PlayerUnlockClear(int db)
{
    int mask = 0;
    int handle = DbUserGetDb(DbUserGetId(db));
    DbTableCursor cursor;

    cursor.OpenTable(0x464E4955, 0x44494755, 0, 0, handle);
    cursor.SetColumnInt(0x504C5555, mask);
}

int PlayerIsLocked(int id, unsigned int value)
{
    int i;
    int result = 1;

    for (i = 0; _PlayerCreateDb_aUnlockPlayerIds[i] != id && _PlayerCreateDb_aUnlockPlayerIds[i] != 0x7FFF; i++) {
    }
    if (_PlayerCreateDb_aUnlockPlayerIds[i] != 0x7FFF) {
        if (i > 9 || (value & (1 << i))) {
            result = 0;
        }
    }
    return result;
}

int PlayerGetUnlockRosterCount(void)
{
    PlayerCursor cursor;
    PlayerCursorQuery desc;
    int count;

    desc.mUnknown4 = 1;
    desc.mUnknown8 = 0x22;
    desc.mUnknown0 = 0;
    PlayerCursorOpen(&cursor, &desc, 0x54415453);
    count = DbCursorGetRowCount((DbCursor *)&cursor);
    PlayerCursorClose(&cursor);
    return count;
}

void PlayerNamesOpen(void)
{
    QueryResult result;

    SndgMusicPumpFrame(0);
    DbFileTblLoad(0, 0x4D4E4653);
    SndgMusicPumpFrame(0);
    DbFileTblLoad(0, 0x4D4E4C53);
    SndgMusicPumpFrame(0);
    _PlayerCreateDb_sFirstNameCursor.mUnknown0 = 0;
    _PlayerCreateDb_sFirstNameCursor.mUnknown4 = 0;
    _PlayerCreateDb_sFirstNameCursor.mUnknown8 = -1;
    _PlayerCreateDb_sFirstNameCursor.mUnknown12 = 0;
    TDbCompilePerformOp(&result, "declare \x8a cursor for select 'ANFP' from 'MNFS'\n", &_PlayerCreateDb_sFirstNameCursor);
    _PlayerCreateDb_iFirstNameCount = result.mUnknown0;
    _PlayerCreateDb_sLastNameCursor.mUnknown0 = 0;
    _PlayerCreateDb_sLastNameCursor.mUnknown4 = 0;
    _PlayerCreateDb_sLastNameCursor.mUnknown8 = -1;
    _PlayerCreateDb_sLastNameCursor.mUnknown12 = 0;
    TDbCompilePerformOp(&result, "declare \x8a cursor for select 'ANLP' from 'MNLS'\n", &_PlayerCreateDb_sLastNameCursor);
    _PlayerCreateDb_iLastNameCount = result.mUnknown0;
    _PlayerCreateDb_bNamesOpen = 1;
}

void PlayerNamesClose(void)
{
    if (_PlayerCreateDb_sLastNameCursor.mUnknown0) {
        TDbSQLDestroyCursor(&_PlayerCreateDb_sLastNameCursor);
    }
    if (_PlayerCreateDb_sFirstNameCursor.mUnknown0) {
        TDbSQLDestroyCursor(&_PlayerCreateDb_sFirstNameCursor);
    }
    SndgMusicPumpFrame(0);
    DbFileTblDestroy(0, 0x4D4E4653);
    SndgMusicPumpFrame(0);
    DbFileTblDestroy(0, 0x4D4E4C53);
    SndgMusicPumpFrame(0);
    _PlayerCreateDb_bNamesOpen = 0;
}

int PlayerCreateRandom(int a, int b)
{
    return PlayerRecordCreate(a, DbUtilRandomRange(0, 14), 0, b);
}

int PlayerCreateAtPosition(int a, int b, int c)
{
    return PlayerRecordCreate(b, a, 0, c);
}

int PlayerCreateStory(int a, int b)
{
    return PlayerRecordCreate(b, a, 1, -1);
}

void PlayerRecordSetDefaults(PlayerCreateRecord_t *pRecord)
{
    pRecord->mUnknown00 = 0x7FFF;
    pRecord->mUnknown04 = 0;
    pRecord->mUnknown08 = 0;
    pRecord->mUnknown0C = 0;
    pRecord->mUnknown10 = 0x1F;
    pRecord->mUnknown14 = 0x1F;
    pRecord->mUnknown18 = 0x7F;
    pRecord->mUnknown1C = 0x7F;
    pRecord->mUnknown20 = 0x3F;
    pRecord->mUnknown24 = 0;
    pRecord->mUnknown2C = 0;
    pRecord->mUnknown68 = 0;
    pRecord->mUnknown30 = 0;
    pRecord->mUnknown34 = 0;
    pRecord->mUnknown38 = 0xF;
    pRecord->mUnknown3C = 0;
    pRecord->mUnknown40 = 0;
    pRecord->mUnknown44 = 0;
    pRecord->mUnknown48 = 0;
    pRecord->mUnknown4C = 0;
    pRecord->mUnknown50 = 0;
    pRecord->mUnknown54 = 0;
    pRecord->mUnknown58 = 0;
    pRecord->mUnknown5C = 7;
    pRecord->mUnknown60 = 0;
    pRecord->mUnknown64 = 0;
    pRecord->mUnknownC4 = 0x7F;
    pRecord->mUnknownC8 = 0x7F;
    pRecord->mUnknownCC = 0x7F;
    pRecord->mUnknownD0 = 0x7F;
    pRecord->mUnknownD4 = 0x7F;
    pRecord->mUnknownD8 = 0x7F;
    pRecord->mUnknownDC = 0x7F;
    pRecord->mUnknownE0 = 0x7F;
    pRecord->mUnknown10C = 0x55;
    pRecord->mUnknown110 = 0x1A0;
    pRecord->mUnknown114 = 3;
    pRecord->mUnknownE4 = 0x7F;
    pRecord->mUnknownE8 = 0x7F;
    pRecord->mUnknownEC = 0x7F;
    pRecord->mUnknownF0 = 0x7F;
    pRecord->mUnknownF4 = 0x7F;
    pRecord->mUnknownF8 = 0x7F;
    pRecord->mUnknownFC = 0x7F;
    pRecord->mUnknown100 = 0x7F;
    pRecord->mUnknown104 = 0x7F;
    pRecord->mUnknown108 = 0x7F;
    pRecord->mUnknown118 = 0;
    pRecord->mUnknown11C = 0;
    pRecord->mUnknown6C = 0x7F;
    pRecord->mUnknown70 = 0x7F;
    pRecord->mUnknown74 = 0x7F;
    pRecord->mUnknown78 = 0x7F;
    pRecord->mUnknown7C = 0x7F;
    pRecord->mUnknown80 = 0x7F;
    pRecord->mUnknown84 = 0x7F;
    pRecord->mUnknown88 = 0x7F;
    pRecord->mUnknown8C = 0x7F;
    pRecord->mUnknown90 = 0x7F;
    pRecord->mUnknown94 = 0x7F;
    pRecord->mUnknown98 = 0x7F;
    pRecord->mUnknown9C = 0x7F;
    pRecord->mUnknownA0 = 0;
    pRecord->mUnknownA4 = 7;
    pRecord->mUnknownA8 = 0;
    pRecord->mUnknownAC = 0;
    pRecord->mUnknownB0 = 0;
    pRecord->mUnknownB4 = 0;
    pRecord->mUnknownB8 = 0;
    pRecord->mUnknownBC = 0;
    pRecord->mUnknownC0 = 0;
    pRecord->mUnknown28 = 0xF;
}

/* Fetches a randomly chosen first and last name through the two name cursors
   opened by PlayerNamesOpen, and stores the upper-case form of the last name. */
void PlayerRecordRandomName(PlayerCreateRecord_t *pRecord)
{
    char *pLast = pRecord->mUnknown08;
    char *pFirst = pRecord->mUnknown04;
    char *pUpper = pRecord->mUnknown0C;
    unsigned int i;

    _PlayerCreateDb_sFirstNameCursor.mUnknown4 = SyncRandGetRange(0, _PlayerCreateDb_iFirstNameCount);
    TDbCompilePerformOp(0, "fetch from \x8a 'ANFP' into \x88\n", &_PlayerCreateDb_sFirstNameCursor, pFirst);
    _PlayerCreateDb_sLastNameCursor.mUnknown4 = SyncRandGetRange(0, _PlayerCreateDb_iLastNameCount);
    TDbCompilePerformOp(0, "fetch from \x8a 'ANLP' into \x88\n", &_PlayerCreateDb_sLastNameCursor, pLast);
    for (i = 0; i < 15; i++) {
        if (pLast) {
            pUpper[i] = toupper(pLast[i]);
        }
    }
}

void PlayerRecordRandomFace(PlayerCreateRecord_t *pRecord)
{
    QueryCursor cursor;
    QueryResult result;
    unsigned int skin = SyncRandGetRange(0, 12);

    pRecord->mUnknown28 = skin;
    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    TDbCompilePerformOp(&result, "use 'TATS' declare \x8a cursor for select * from 'ECAF' where 'IKSP' = \x85\n", &cursor, skin);
    cursor.mUnknown4 = SyncRandGetRange(0, result.mUnknown0);
    TDbCompilePerformOp(0,
                "fetch from \x8a 'CFRP' into \x82 and 'THLP' into \x82 and 'PTEP' into \x82 and 'XELP' into \x82 "
                "and 'HFFP' into \x82 and 'BEFP' into \x82 and 'AEFP' into \x82 and 'OMFP' into \x82 and 'PLFP' "
                "into \x82 and 'CJFP' into \x82 and 'YEFP' into \x82 and 'ONFP' into \x82 and 'RAHP' into \x82 "
                "and '1AHP' into \x82 and 'CHFP' into \x82 and 'PXSP' into \x82\n",
                &cursor, &pRecord->mUnknown2C, &pRecord->mUnknown38, &pRecord->mUnknown34, &pRecord->mUnknown30,
                &pRecord->mUnknown3C, &pRecord->mUnknown40, &pRecord->mUnknown44, &pRecord->mUnknown48,
                &pRecord->mUnknown4C, &pRecord->mUnknown50, &pRecord->mUnknown54, &pRecord->mUnknown58,
                &pRecord->mUnknown5C, &pRecord->mUnknown60, &pRecord->mUnknown64, &pRecord->mUnknown68);
    if (cursor.mUnknown0) {
        TDbSQLDestroyCursor(&cursor);
    }
}

void PlayerRecordRandomAttributes(PlayerCreateRecord_t *pRecord)
{
    QueryCursor cursor;
    QueryResult result;
    unsigned short count;

    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    TDbCompilePerformOp(&result,
                "use 'TATS' declare \x8a cursor for select * from 'YALP' inner join 'MAET' on 'YALP'.'DIGT' = "
                "'MAET'.'DIGT' where 'YALP'.'OPBP' = \x85 and 'MAET'.'PYTT' = \x82\n",
                &cursor, pRecord->mUnknown14, 0);
    count = result.mUnknown0;
    cursor.mUnknown4 = SyncRandGetRange(0, count);
    TDbCompilePerformOp(0,
                "fetch from \x8a 'TAHP' into \x82 and 'ROHP' into \x82 and 'RWEP' into \x82 and 'APSP' into \x82 "
                "and 'TRSP' into \x82 and 'TNPP' into \x82 and 'RAUP' into \x82 and 'LULP' into \x82 and 'WBEP' "
                "into \x82 and 'DNHP' into \x82 and 'DHRP' into \x82 and 'TRWP' into \x82 and 'LWLP' into \x82 "
                "and 'COSP' into \x82 and 'OHSP' into \x82 and 'TARP' into \x82 and 'OTAP' into \x82 and 'TLRP' "
                "into \x82 and 'OTLP' into \x82 and 'DBTP' into \x82 and 'DFTP' into \x82 and 'CDHP' into \x82 "
                "and 'RVOP' into \x82 and 'EGAP' into \x82\n",
                &cursor, &pRecord->mUnknown6C, &pRecord->mUnknown70, &pRecord->mUnknown74, &pRecord->mUnknown78,
                &pRecord->mUnknown7C, &pRecord->mUnknown80, &pRecord->mUnknown84, &pRecord->mUnknown88,
                &pRecord->mUnknown8C, &pRecord->mUnknown90, &pRecord->mUnknown94, &pRecord->mUnknown98,
                &pRecord->mUnknown9C, &pRecord->mUnknownA0, &pRecord->mUnknownA4, &pRecord->mUnknownA8,
                &pRecord->mUnknownAC, &pRecord->mUnknownB0, &pRecord->mUnknownB4, &pRecord->mUnknownB8,
                &pRecord->mUnknownBC, &pRecord->mUnknownC0, &pRecord->mUnknown1C, &pRecord->mUnknown20);
    cursor.mUnknown4 = SyncRandGetRange(0, count);
    TDbCompilePerformOp(0,
                "fetch from \x8a 'DPSP' into \x82 and 'IGAP' into \x82 and 'MUJP' into \x82 and 'HTCP' into \x82 "
                "and 'KTBP' into \x82 and 'KATP' into \x82 and 'SSPP' into \x82 and 'KLBP' into \x82 and 'VOCP' "
                "into \x82 and 'TFDP' into \x82 and 'PMIP' into \x82 and 'NSPP' into \x82 and 'LECP' into \x82 "
                "and 'LCUP' into \x82 and '1TGS' into \x82 and '2TGS' into \x82 and '3TGS' into \x82 and '4TGS' "
                "into \x82 and 'TGHP' into \x82 and 'TGWP' into \x82 and 'NAHP' into \x82 and 'TBYP' into \x82 "
                "and 'TLFP' into \x82\n",
                &cursor, &pRecord->mUnknownC4, &pRecord->mUnknownC8, &pRecord->mUnknownCC, &pRecord->mUnknownD0,
                &pRecord->mUnknownD4, &pRecord->mUnknownD8, &pRecord->mUnknownDC, &pRecord->mUnknownE0,
                &pRecord->mUnknownE4, &pRecord->mUnknownE8, &pRecord->mUnknownEC, &pRecord->mUnknownF0,
                &pRecord->mUnknownF4, &pRecord->mUnknownF8, &pRecord->mUnknownFC, &pRecord->mUnknown100,
                &pRecord->mUnknown104, &pRecord->mUnknown108, &pRecord->mUnknown10C, &pRecord->mUnknown110,
                &pRecord->mUnknown114, &pRecord->mUnknown118, &pRecord->mUnknown11C);
    pRecord->mUnknown18 = SyncRandGetRange(0, 100);
    if (cursor.mUnknown0) {
        TDbSQLDestroyCursor(&cursor);
    }
}

void PlayerRecordFixup(PlayerCreateRecord_t *pRecord)
{
    int dftp;
    int dbtp;
    int cdhp;

    pRecord->mUnknown10 = _PlayerCreateDb_aRecordGroups[pRecord->mUnknown14];
    pRecord->mUnknownA8 = 0;
    pRecord->mUnknownAC = 0;
    pRecord->mUnknownB0 = 0;
    pRecord->mUnknownB4 = 0;
    DbCursor rows;
    GearDbOpenType(&rows, 9);
    GearDbSeekId(&rows, pRecord->mUnknown7C, 0);
    if (GearDbGetGrsi(&rows) == 5) {
        pRecord->mUnknown7C = 0x53;
        pRecord->mUnknown78 = 1;
        pRecord->mUnknownB8 = 0;
        pRecord->mUnknownBC = 0;
    }
    GearDbClose(&rows);
    dftp = pRecord->mUnknownBC;
    dbtp = pRecord->mUnknownB8;
    cdhp = pRecord->mUnknownC0;
    if (dftp >= 2 && dftp <= 4) {
        pRecord->mUnknownBC = 5;
    }
    if (dbtp >= 2 && dbtp <= 4) {
        pRecord->mUnknownB8 = 5;
    }
    if (cdhp >= 2 && cdhp <= 4) {
        pRecord->mUnknownC0 = 5;
    }
    pRecord->mUnknown11C = gPlayerBodyTypePflt[pRecord->mUnknown118];
}

void PlayerRecordInsert(int handle, PlayerCreateRecord_t *pRecord, int team, int offset)
{
    TDbCompilePerformOp(0,
                "use 'TATS' insert into \x8c set 'DIGP' = \x82 and 'DIOP' = \x82 and 'ANFP' = \x88 and 'ANLP' = "
                "\x88 and 'DIGT' = \x82 and 'ITGT' = \x82 and 'YTRP' = \x82 and 'SOPP' = \x82 and 'OPBP' = \x82 "
                "and 'NEJP' = \x82 and 'RVOP' = \x82 and 'EGAP' = \x82 and 'CFRP' = \x82 and 'XELP' = \x82 and "
                "'PXSP' = \x82 and 'PTEP' = \x82 and 'LILP' = \x82 and 'DPSP' = \x82 and 'IGAP' = \x82 and 'MUJP' "
                "= \x82 and 'HTCP' = \x82 and 'KTBP' = \x82 and 'KATP' = \x82 and 'SSPP' = \x82 and 'KLBP' = \x82 "
                "and 'VOCP' = \x82 and 'TFDP' = \x82 and 'PMIP' = \x82 and 'NSPP' = \x82 and 'LECP' = \x82 and "
                "'LCUP' = \x82 and '1TGS' = \x82 and '2TGS' = \x82 and '3TGS' = \x82 and '4TGS' = \x82 and 'TGHP' "
                "= \x82 and 'TGWP' = \x82 and 'NAHP' = \x82 and 'TBYP' = \x82 and 'TLFP' = \x82 and 'THLP' = \x82 "
                "and 'RAHP' = \x82 and '1AHP' = \x82 and 'TAHP' = \x82 and 'ROHP' = \x82 and 'RWEP' = \x82 and "
                "'APSP' = \x82 and 'TRSP' = \x82 and 'TNPP' = \x82 and 'RAUP' = \x82 and 'LULP' = \x82 and 'WBEP' "
                "= \x82 and 'DNHP' = \x82 and 'DHRP' = \x82 and 'TRWP' = \x82 and 'LWLP' = \x82 and 'COSP' = \x82 "
                "and 'OHSP' = \x82 and 'TARP' = \x82 and 'OTAP' = \x82 and 'TLRP' = \x82 and 'OTLP' = \x82 and "
                "'DBTP' = \x82 and 'DFTP' = \x82 and 'CDHP' = \x82 and 'IKSP' = \x82 and 'HFFP' = \x82 and 'BEFP' "
                "= \x82 and 'AEFP' = \x82 and 'OMFP' = \x82 and 'PLFP' = \x82 and 'CJFP' = \x82 and 'YEFP' = \x82 "
                "and 'ONFP' = \x82 and 'CHFP' = \x82\n",
                handle, pRecord->mUnknown00, pRecord->mUnknown00, pRecord->mUnknown04, pRecord->mUnknown08, team,
                team, 2, pRecord->mUnknown10, pRecord->mUnknown14, pRecord->mUnknown18, pRecord->mUnknown1C,
                pRecord->mUnknown20, pRecord->mUnknown2C, pRecord->mUnknown30, pRecord->mUnknown68 + offset,
                pRecord->mUnknown34, pRecord->mUnknown24, pRecord->mUnknownC4, pRecord->mUnknownC8,
                pRecord->mUnknownCC, pRecord->mUnknownD0, pRecord->mUnknownD4, pRecord->mUnknownD8,
                pRecord->mUnknownDC, pRecord->mUnknownE0, pRecord->mUnknownE4, pRecord->mUnknownE8,
                pRecord->mUnknownEC, pRecord->mUnknownF0, pRecord->mUnknownF4, pRecord->mUnknownF8,
                pRecord->mUnknownFC, pRecord->mUnknown100, pRecord->mUnknown104, pRecord->mUnknown108,
                pRecord->mUnknown10C, pRecord->mUnknown110, pRecord->mUnknown114, pRecord->mUnknown118,
                pRecord->mUnknown11C, pRecord->mUnknown38, pRecord->mUnknown5C, pRecord->mUnknown60,
                pRecord->mUnknown6C, pRecord->mUnknown70, pRecord->mUnknown74, pRecord->mUnknown78,
                pRecord->mUnknown7C, pRecord->mUnknown80, pRecord->mUnknown84, pRecord->mUnknown88,
                pRecord->mUnknown8C, pRecord->mUnknown90, pRecord->mUnknown94, pRecord->mUnknown98,
                pRecord->mUnknown9C, pRecord->mUnknownA0, pRecord->mUnknownA4, pRecord->mUnknownA8,
                pRecord->mUnknownAC, pRecord->mUnknownB0, pRecord->mUnknownB4, pRecord->mUnknownB8,
                pRecord->mUnknownBC, pRecord->mUnknownC0, pRecord->mUnknown28, pRecord->mUnknown3C,
                pRecord->mUnknown40, pRecord->mUnknown44, pRecord->mUnknown48, pRecord->mUnknown4C,
                pRecord->mUnknown50, pRecord->mUnknown54, pRecord->mUnknown58, pRecord->mUnknown64);
}

}
