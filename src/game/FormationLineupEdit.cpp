/* Formation lineup editing: deletes, stores and swaps the user's per-formation lineups, copies a
   team's lineups between the user and base tables when the depth chart is committed or cancelled,
   refills them from one list, remaps player ids for two teams and clears both tables. */
#include "game/TDbCompilePerformOp.h"
#include "game/DepthChartSide.h"

extern "C" {
int PlayCallGetPlaybookId(int a);
void FormationLineupClearBase(void);
void FormationLineupClearUser(void);
int FormationLineupMapPlayerIds(int *pFirst, int *pSecond);
int FormationLineupRemapBase(int formation, int team, int *pKeys, int *pValues);
int FormationCountForPlaybook(int a);
int FormationGetByIndex(int index, int a);
int *FormationLineupFetchUser(int formation, int team);
int DbThcdSetLineup(int a, int *pValues, int tag);
int FormationLineupCommitTeam(int team);

int FormationLineupDeleteUser(int formation, int team)
{
    return TDbCompilePerformOp(0, "use 'EMAG' delete from 'ULMF' where ( 'NMRF' = \x85 and 'DIGT' = \x82 )\n", formation, team) == 0;
}

int FormationLineupStoreUser(int formation, int team, int *pValues)
{
    FormationLineupDeleteUser(formation, team);
    return TDbCompilePerformOp(0, "use 'EMAG' insert into 'ULMF' set 'NMRF' = \x85 and 'DIGT' = \x82 and 'ZBQF' = \x85 and 'ZBRF' = \x85 and 'FRWF' = \x85 and 'BRWF' = \x85 and 'LLOF' = \x85 and 'CLOF' = \x85 and 'RLOF' = \x85 and 'LLDF' = \x85 and 'RLDF' = \x85 and 'FBLF' = \x85 and 'BBLF' = \x85 and 'LBDF' = \x85 and 'CBDF' = \x85 and 'RBDF' = \x85\n", formation, team,
                      pValues[0], pValues[1], pValues[2], pValues[3],
                      pValues[4], pValues[5], pValues[6], pValues[7],
                      pValues[8], pValues[9], pValues[10], pValues[11],
                      pValues[12], pValues[13]) == 0;
}

int FormationLineupSwapUser(int formation, int team, int first, int second)
{
    int result = 0;
    int *pValues = FormationLineupFetchUser(formation, team);
    if (pValues) {
        int value = pValues[first];
        pValues[first] = pValues[second];
        pValues[second] = value;
        result = FormationLineupStoreUser(formation, team, pValues);
    }
    return result;
}

extern const char _FormationLineup_szSelectUserQuery[] = "use 'EMAG' select 'ZBQF' into \x85 and 'ZBRF' into \x85 and 'FRWF' into \x85 and 'BRWF' into \x85 and 'LLOF' into \x85 and 'CLOF' into \x85 and 'RLOF' into \x85 and 'LLDF' into \x85 and 'RLDF' into \x85 and 'FBLF' into \x85 and 'BBLF' into \x85 and 'LBDF' into \x85 and 'CBDF' into \x85 and 'RBDF' into \x85 from 'ULMF' where 'DIGT' = \x82 and 'NMRF' = \x85\n";

/* Continue fetching after a failed swap, without attempting further swaps. */
int FormationLineupSwapAllUser(int a, int team, int first, int second)
{
    QueryResult result;
    QueryCursor cursor;
    int formation;
    int mode = PlayCallGetPlaybookId(a);
    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    TDbCompilePerformOp(&result, "use 'TATS' declare \x8a fastcursor for select 'OFLP' into \x85 from 'ILMF' where 'FOSI' = \x83 and 'DIBP' = \x85 order by 'OFLP' asc\n", &cursor, &formation, a, mode);
    int success = 1;
    int status = 0;
    for (int index = 0; status == 0; index++) {
        int t;
        // FAKEMATCH: never-read clamp of the negated index: it changes the global-allocation order so team and
        // the fetch-string high take the target's r25/r24 (evidence.tsv source-form row).
        t = -(int)index; if (t > 0) t = 0;
        cursor.mUnknown4 = index;
        status = TDbCompilePerformOp(0, "fetch from \x8a\n", &cursor);
        if (status == 0) {
            success = success && FormationLineupSwapUser(formation, team, first, second);
        } else {
            // FAKEMATCH: compiled-out assert on the failed fetch (empty do-while, then a never-read status test
            // into the clamp variable): the fail path evaluates status == 0 in its own block, so gcse PRE moves
            // the loop-test compare to the end of the && join (evidence.tsv source-form row).
            do { } while (0);
            if (status > 0) t = 0;
        }
    }
    if (cursor.mUnknown0) TDbSQLDestroyCursor(&cursor);
    return success;
}

int FormationLineupApplyUser(int formation, int team)
{
    int *pValues = FormationLineupFetchUser(formation, team);
    if (pValues) DbThcdSetLineup(team, pValues, 0x41474344);
    return 1;
}

void FormationLineupClearAll(void)
{
    FormationLineupClearUser();
    FormationLineupClearBase();
}

void FormationLineupRemapTeams(int firstTeam, DepthChartSide_t *pFirst, int secondTeam,
                DepthChartSide_t *pSecond)
{
    DepthChartSide_t first;
    DepthChartSide_t second;
    for (int i = 0; i < 14; i++) {
        first.mUnknown[i] = pFirst->mUnknown[i];
        second.mUnknown[i] = pSecond->mUnknown[i];
    }
    if (FormationLineupMapPlayerIds(first.mUnknown, second.mUnknown)) {
        FormationLineupClearBase();
        FormationLineupCommitTeam(firstTeam);
        FormationLineupCommitTeam(secondTeam);
        FormationLineupClearUser();
        int count = FormationCountForPlaybook(1);
        for (int i = 0; i < count; i++) {
            int formation = FormationGetByIndex(i, 1);
            FormationLineupRemapBase(formation, firstTeam, pFirst->mUnknown, first.mUnknown);
            FormationLineupRemapBase(formation, secondTeam, pSecond->mUnknown, second.mUnknown);
        }
        count = FormationCountForPlaybook(0);
        for (int i = 0; i < count; i++) {
            int formation = FormationGetByIndex(i, 0);
            FormationLineupRemapBase(formation, firstTeam, pFirst->mUnknown, first.mUnknown);
            FormationLineupRemapBase(formation, secondTeam, pSecond->mUnknown, second.mUnknown);
        }
    }
    FormationLineupClearBase();
}

int FormationLineupCommitTeam(int team)
{
    TDbCompilePerformOp(0, "use 'EMAG' delete from 'BLMF' where ( 'DIGT' = \x85 )\n", team);
    return TDbCompilePerformOp(0, "use 'EMAG' insert into 'BLMF' * select * from 'ULMF' where ( 'DIGT' = \x85 )\n", team);
}

int FormationLineupRevertTeam(int team)
{
    TDbCompilePerformOp(0, "use 'EMAG' delete from 'ULMF' where ( 'DIGT' = \x85 )\n", team);
    return TDbCompilePerformOp(0, "use 'EMAG' insert into 'ULMF' * select * from 'BLMF' where ( 'DIGT' = \x85 )\n", team);
}

int FormationLineupFillTeam(int team, int *pValues)
{
    TDbCompilePerformOp(0, "use 'EMAG' delete from 'ULMF' where ( 'DIGT' = \x85 )\n", team);
    int count = FormationCountForPlaybook(0);
    for (int i = 0; i < count; i++) {
        FormationLineupStoreUser(FormationGetByIndex(i, 0), team, pValues);
    }
    count = FormationCountForPlaybook(1);
    for (int i = 0; i < count; i++) {
        FormationLineupStoreUser(FormationGetByIndex(i, 1), team, pValues);
    }
    return 1;
}

int FormationLineupReset(void)
{
    FormationLineupClearUser();
    FormationLineupClearBase();
    return 1;
}
}
