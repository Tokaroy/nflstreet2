/* Team and player table upkeep for the 'TATS' game database: copies a user
   profile's two tables into fresh 'TATS' tables and destroys them again, and
   deletes the created teams (team types 5 and 6) with their players and the
   players of the tournament's teams when that database is loaded (TDbExists
   returns 0). Its first function renumbers the portrait ids of a table's players. */
#include "game/TDbCompilePerformOp.h"
#include "game/QueryStatus.h"

extern "C" {
int DbUserGetDb(int handle);
int TDbTblFindUnusedId(int handle, int *pTable);
int TDbTblDestroy(int handle, int table);
int TDbExists(int handle);
void PortraitFreeAllSlots(void);
int TournamentGetTeamList(int *pList);

/* Gives each player of a table whose 'YTRP' is 1 the 'PXSP' id of the first free one of sixteen
   portrait slots (0x277 + slot) and, for the profile's own table, moves the 'PPRC' rows of the old
   id along. */
void TeamTablesAssignPortraits(int handle, int table, int ownTable, unsigned char *pSlots,
                               unsigned char owner)
{
    QueryResult result;
    QueryCursor cursor;
    unsigned short player;
    int kind;
    int oldId;
    int newId;
    int count;
    int i;

    if (TDbCompilePerformOp(&result, "use \x8c declare \x8a fastcursor for select 'DIGP' into \x82 from \x8c order by 'DIGP'\n",
                            handle, &cursor, &player, table) == 0x17) {
        return;
    }
    for (count = result.mUnknown0; count != 0; count--) {
        TDbCompilePerformOp(0, "fetch from \x8a\n", &cursor);
        TDbCompilePerformOp(0, "use \x8c select 'YTRP' into \x85 from \x8c where 'DIGP' = \x82\n", handle, &kind, table, player);
        if (kind != 1) {
            continue;
        }
        newId = 0xFFFF;
        for (i = 0; i < 16; i++) {
            if (pSlots[i * 2] == 0) {
                pSlots[i * 2] = 1;
                pSlots[i * 2 + 1] = owner;
                newId = i + 0x277;
                break;
            }
        }
        TDbCompilePerformOp(0, "use \x8c select 'PXSP' into \x85 from \x8c where 'DIGP' = \x82\n", handle, &oldId, table, player);
        TDbCompilePerformOp(0, "use \x8c update \x8c set 'PXSP' = \x85 where 'DIGP' = \x82\n", handle, table, newId, player);
        if (table == ownTable) {
            TDbCompilePerformOp(0, "use \x8c update 'PPRC' set 'PXSP' = \x85 where 'PXSP' = \x85\n", handle, newId, oldId);
        }
    }
}

void TeamTablesCopy(int database, int firstTable, int secondTable,
                int *pFirstCopy, int *pSecondCopy)
{
    int source = DbUserGetDb(database);
    TDbTblFindUnusedId(0x54415453, pFirstCopy);
    // FAKEMATCH: dead increment of the unused firstTable on a failed copy; its branch splits the two
    // copies into separate blocks until after register allocation (flow deletes the increment)
    if (TDbCompilePerformOp(0, "use \x8c select into \x8c.\x8c * from \x8c\n", source, 0x54415453, *pFirstCopy, firstTable) != 0) firstTable++;
    TDbTblFindUnusedId(0x54415453, pSecondCopy);
    TDbCompilePerformOp(0, "use \x8c select into \x8c.\x8c * from \x8c\n", source, 0x54415453, *pSecondCopy, secondTable);
}

void TeamTablesDestroy(int firstTable, int secondTable)
{
    TDbTblDestroy(0x54415453, firstTable);
    TDbTblDestroy(0x54415453, secondTable);
}

void TeamTablesDeleteTeamPlayers(int handle, int team)
{
    if (TDbExists(handle) == 0) {
        TDbCompilePerformOp(0, "use \x8c delete from 'YALP' where 'DIGT' = \x82\n", handle, team);
    }
}

void TeamTablesPurgeCreated(int handle)
{
    QueryCursor cursor;
    int teams[8];
    int team;
    int i;
    if (TDbExists(handle) == 0) {
        PortraitFreeAllSlots();
        int status = TDbCompilePerformOp(0, "use \x8c declare \x8a cursor for select 'DIGT' from 'MAET' where 'PYTT' = \x82 or 'PYTT' = \x82\n", handle, &cursor, 6, 5);
        // FAKEMATCH: dead store to the loop counter i (the final loop sets it before any read); its
        // block on the loop-bypass edge survives until flow and takes the gcse copy of &teams
        if (status != 0) i = 0;
        while (status == 0) {
            status = TDbCompilePerformOp(0, "fetch from \x8a 'DIGT' into \x85\n", &cursor, &team);
            if (status == 0) {
                status = TDbCompilePerformOp(0, "use \x8c delete from 'YALP' where 'DIGT' = \x82\n", handle, team);
            }
        }
        if (QUERY_STATUS_ACCEPTED(status) == true) {
            if (cursor.mUnknown0) {
                status = TDbSQLDestroyCursor(&cursor);
            } else {
                status = 0;
            }
        } else {
            if (cursor.mUnknown0) {
                TDbSQLDestroyCursor(&cursor);
            }
        }
        if (status == 0) {
            status = TDbCompilePerformOp(0, "use \x8c delete from 'MAET' where 'PYTT' = \x82 or 'PYTT' = \x82\n", handle, 6, 5);
            // FAKEMATCH: second dead store to i; its block boundary after the call orders the
            // status copy before the accepted flag's li r0,0
            if (status != 0) i = 0;
            if (QUERY_STATUS_ACCEPTED(status) == true) {
                status = 0;
            }
            if (status == 0) {
                status = TDbCompilePerformOp(0, "use \x8c delete from 'YALP' where 'YTRP' = \x82 or 'YTRP' = \x82\n", handle, 1, 2);
                if (QUERY_STATUS_ACCEPTED(status) == true) {
                    status = 0;
                }
            }
        }
        int count = TournamentGetTeamList(teams);
        for (i = 0; i < count; i++) {
            TeamTablesDeleteTeamPlayers(0x54415453, teams[i]);
        }
    }
}
}
