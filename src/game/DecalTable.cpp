/* Decals in the player's profile: counts the unlocked and the new decals, gives
   their names and list order, and clears the new flag once the gear menu has shown
   one. */

#include "game/TDbCompilePerformOp.h"
#include "game/DbCursor.h"
#include "game/QueryStatus.h"

extern "C" {
int DbUserGetId(int index);
int DbUserGetDb(int a);
int DbUserGetCurrent(void);
}

/* The eight 'ULDV' columns of the profile's cinematic flags. Used only by the four removed functions
   at the end of the file. */
static int _Decal_aiCinematicColumns[8] = {
    0x4E414943, 0x53414943, 0x45414943, 0x57414943, 0x4E4E4943, 0x534E4943, 0x454E4943, 0x574E4943
};

static int _Decal_aFindSort[8] = { 0x4C43444C, 0x494C4344, 0, 0, -1, -1, 3, 0 };
static int _Decal_aIndexSort[8] = { 0x4C43444C, 0x494C4344, 0, 0, -1, -1, 3, 0 };

extern "C" {
int DecalCountUnlocked(int index)
{
    int count;
    int result = TDbCompilePerformOp(0, "use \x8c select count(*) into \x85 from 'LCDL' where 'LLCD' = 0\n",
                             DbUserGetDb(DbUserGetId(index)), &count);

    if (QUERY_STATUS_ACCEPTED(result) && result != 0x17) {
        return count;
    }
    return 0;
}

int DecalCountNew(int index)
{
    int count;
    int result = TDbCompilePerformOp(0, "use \x8c select count(*) into \x85 from 'LCDL' where 'WNRG' != 0\n",
                             DbUserGetDb(DbUserGetId(index)), &count);

    if (QUERY_STATUS_ACCEPTED(result) && result != 0x17) {
        return count;
    }
    return 0;
}

void DecalGetName(int a, char *pBuffer, int size)
{
    DbCursor cursor;

    DbCursorOpen(&cursor, 0x4C414344, 0x494C4344, 0, 0, 0x54415453);
    DbCursorFindValue(&cursor, 0x494C4344, a, 0, 0);
    DbCursorGetString(&cursor, 0x4E4C4344, (int)pBuffer, size);
    DbCursorClose(&cursor);
}

unsigned char DecalIsNew(int index, int a)
{
    DbCursor cursor;
    unsigned char result = 0;

    DbCursorOpen(&cursor, 0x4C43444C, 0x494C4344, 0, 0, DbUserGetDb(DbUserGetId(index)));
    if (DbCursorFindValue(&cursor, 0x494C4344, a, 0, 0)) {
        result = DbCursorGetInt(&cursor, 0x574E5247) != 0;
    }
    DbCursorClose(&cursor);
    return result;
}

void DecalClearNew(int index, int a)
{
    DbCursor cursor;

    DbCursorOpen(&cursor, 0x4C43444C, 0x494C4344, 0, 0, DbUserGetDb(DbUserGetId(index)));
    if (DbCursorFindValue(&cursor, 0x494C4344, a, 0, 0)) {
        DbCursorSetInt(&cursor, 0x574E5247, 0);
    }
    DbCursorClose(&cursor);
}

int DecalFindIndex(int index, int a)
{
    DbCursor cursor;
    int value;
    int found;
    int handle = DbUserGetDb(DbUserGetId(index));
    DbFilter arg;

    arg.Set(6, 0x4C43444C4C4C4344LL, 3);
    arg.mUnknown16.mValue.mInt = 0;
    DbCursorOpen(&cursor, 0x4C43444C, 0x494C4344, _Decal_aFindSort, &arg, handle);
    found = DbCursorFindInt(&cursor, 0x494C4344, a, 0, &value);
    DbCursorClose(&cursor);
    if (found) {
        return value;
    }
    return -1;
}

int DecalGetIdAt(int index, int a)
{
    int result = 0x1F;
    DbCursor cursor;
    int handle = DbUserGetDb(DbUserGetId(index));
    DbFilter arg;

    arg.Set(6, 0x4C43444C4C4C4344LL, 3);
    arg.mUnknown16.mValue.mInt = 0;
    DbCursorOpen(&cursor, 0x4C43444C, 0x494C4344, _Decal_aIndexSort, &arg, handle);
    if (DbCursorSeek(&cursor, a)) {
        result = DbCursorGetInt(&cursor, 0x494C4344);
    }
    DbCursorClose(&cursor);
    return result;
}

/* The cinematic flags of the user profiles ('ULDV'). None of these four is called in this build, and the
   linker discards them. */
unsigned char DecalIsCinematicLocked(int cinematic)
{
    DbCursor cursor;
    int value;
    int handle = DbUserGetDb(DbUserGetCurrent());

    if (handle == -1) {
        return 1;
    }
    DbCursorOpen(&cursor, 0x56444C55, -1, 0, 0, handle);
    value = DbCursorGetInt(&cursor, _Decal_aiCinematicColumns[cinematic]);
    DbCursorClose(&cursor);
    return value == 0;
}

void DecalUnlockCinematic(int cinematic)
{
    DbCursor cursor;
    int handle = DbUserGetDb(DbUserGetCurrent());

    if (handle != -1) {
        DbCursorOpen(&cursor, 0x56444C55, 0x454E4943, 0, 0, handle);
        DbCursorSetInt(&cursor, _Decal_aiCinematicColumns[cinematic], 1);
        DbCursorClose(&cursor);
    }
}

void DecalUnlockAllCinematics(int index)
{
    DbCursor cursor;
    int i;
    int handle = DbUserGetDb(DbUserGetId(index));

    if (handle != -1) {
        DbCursorOpen(&cursor, 0x56444C55, 0x454E4943, 0, 0, handle);
        for (i = 0; i < 8; i++) {
            DbCursorSetInt(&cursor, _Decal_aiCinematicColumns[i], 1);
        }
        DbCursorClose(&cursor);
    }
}

void DecalLockAllCinematics(int index)
{
    DbCursor cursor;
    int i;
    int handle = DbUserGetDb(DbUserGetId(index));

    if (handle != -1) {
        DbCursorOpen(&cursor, 0x56444C55, 0x454E4943, 0, 0, handle);
        for (i = 0; i < 8; i++) {
            DbCursorSetInt(&cursor, _Decal_aiCinematicColumns[i], 0);
        }
        DbCursorClose(&cursor);
    }
}
}
