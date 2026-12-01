// PlyrDbQuery.cpp: player database queries for a team's roster and depth chart.


// FAKEMATCH: release form of an assert macro (empty loop, condition discarded).
#define GAMESETUP_ASSERT(e) do { } while (0)

extern "C" unsigned short PlyrFindIdIndex(unsigned short *p, int value)
{
    unsigned short i = 0;

    if (*p != value) {
        do {
            i++;
            p++;
        } while (i <= 6 && *p != value);
    }
    return i;
}

extern "C" QueryCursor PlyrDbOpenTeamQuery(int index, unsigned short *pValues)
{
    int id = GameInfoGetTeamId(index);
    QueryCursor cursor;
    QueryResult result;

    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    TDbCompilePerformOp(&result,
                "declare \x8a cursor for select * from 'AGLP' where ('DIGT' = \x85) and "
                "(('DIGP' = \x84) or ('DIGP' = \x84) or ('DIGP' = \x84) or ('DIGP' = \x84) or "
                "('DIGP' = \x84) or ('DIGP' = \x84) or ('DIGP' = \x84))\n",
                &cursor, id, pValues[0], pValues[1], pValues[2], pValues[3],
                pValues[4], pValues[5], pValues[6]);
    return cursor;
}

extern "C" QueryCursor PlyrDbOpenDepthQuery(int index, unsigned short *pValues)
{
    int i;

    SubDepthSetTeam(index);
    for (i = 0; i <= 6; i++) {
        pValues[i] = SubDepthGetEntry(i);
    }
    SubDepthRelease();
    return PlyrDbOpenTeamQuery(index, pValues);
}

extern "C" void PlyrDbCloseQuery(QueryCursor cursor)
{
    if (cursor.mUnknown0 != 0) {
        TDbSQLDestroyCursor(&cursor);
    }
}

extern "C" void PlyrDbLoadTeamRecords(QueryCursor cursor, int team, unsigned short *pValues)
{
    unsigned short i = 0;
    unsigned short id;

    for (;;) {
        // FAKEMATCH: compiled-out assert on the row count; its empty loop keeps the fetch test at the loop top
        GAMESETUP_ASSERT(i <= 7);
        if (TDbCompilePerformOp(0, "fetch from \x8a 'DIGP' into \x81\n", &cursor, &id) != 0) {
            break;
        }
        if (i <= 6) {
            unsigned short index = PlyrFindIdIndex(pValues, id);
            Object_80039F5C *p = PlyrGet(team, index);

            PlyrLoadDbRecord(cursor, i, &p->mUnknown2900);
            p->mUnknown508 = p->mUnknown2904Float;
            PlyrFetchDbRatings(cursor, i, p->mRatings, p->mUnknown3020);
            PlyrAdjustRatings(p->mRatings, team, (unsigned char)index, &p->mUnknown2900);
            i++;
        }
    }
    GamebreakerBoostRatings(team);
}

// FAKEMATCH: reconstructed unused AGLP query helpers. The target keeps their three query strings
// (.rodata 0x802974D0-0x8029756C) with no code that loads them; inline helpers that nothing calls
// emit the strings and no code, which also gives the doubles of 0x800C0910 their 8-byte alignment.
static inline QueryCursor _GameSetupDeclareAglp(int id)
{
    QueryCursor cursor;
    QueryResult result;

    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    if (id >= 0) {
        TDbCompilePerformOp(&result, "declare \x8a cursor for select * from 'AGLP' where ('DIGP' = \x84)\n", &cursor, id);
    } else {
        TDbCompilePerformOp(&result, "declare \x8a cursor for select * from 'AGLP'\n", &cursor);
    }
    return cursor;
}

static inline int _GameSetupFetchAglp(QueryCursor *pCursor, int *pSkill, int *pForm)
{
    return TDbCompilePerformOp(0, "fetch from \x8a 'IKSP' into \x82 and 'CFRP' into \x82\n", pCursor, pSkill, pForm);
}
