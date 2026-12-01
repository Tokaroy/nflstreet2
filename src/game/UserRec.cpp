/* User profile records: reads the number of profiles and a profile's name,
   works out each end-of-game stat for a side, adds it to the profile's
   totals, keeps the win/loss streak and the list of the ten most recent
   saved records, all through database queries. */

#include "game/TDbCompilePerformOp.h"
#include "game/StyleTracker.h"
#include "game/DbUserSetCurrent.h"

extern "C" {
int ScrmGetWinner(void);
int MiniGameGetType(void);
int ScrmGetGoalTotal(int a);
int ScrmGetGoalCount(int a);
int GamebreakerGetLevelOneCount(unsigned char a);
int GamebreakerGetLevelTwoCount(unsigned char a);
int DbUserGetCount(void);
int DbUserGetId(int index);
int DbUserGetDb(int handle);
int DbUserGetCurrent(void);
int UserProfileGetFreeKey(int kind, int key, int first, int last);
}

extern "C" {

int UserRecIsResultTeam(unsigned char value)
{
    return value == ScrmGetWinner();
}

int UserRecGetGameStat(int kind, int a, int b, int c, int d)
{
    int result = 0;

    switch (MiniGameGetType()) {
    case 5:
        switch (kind) {
        case 6:
            result = UserRecIsResultTeam(c) ? 1 : 0;
            break;
        }
        break;
    case 2:
        switch (kind) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            break;
        case 8:
            result = UserRecIsResultTeam(c) ? 1 : 0;
            break;
        case 9:
            result = UserRecIsResultTeam(c) == 0;
            break;
        case 10:
            result = ScrmGetGoalTotal(c == 0) - ScrmGetGoalCount(c == 0);
            break;
        case 11:
            result = ScrmGetGoalTotal(c == 0);
            break;
        case 12:
            break;
        }
        break;
    default:
        switch (kind) {
        case 3:
            c = d;
        case 2:
            result = UserRecIsResultTeam(c) ? 1 : 0;
            break;
        case 4:
            result = StyleTrackerGetTotal(c);
            break;
        case 5:
            result = GamebreakerGetLevelOneCount(c);
            break;
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
            break;
        case 12:
            result = GamebreakerGetLevelTwoCount(c);
            break;
        case 0:
            if (TDbCompilePerformOp(0, "select \x8c into \x82 from \x8c where 'DIGT' = \x82\n", b, &result, a, c) != 0) {
                return result;
            }
            break;
        case 1:
            if (c == 1) {
                TDbCompilePerformOp(0, "select 'CSAG' into \x82 from 'FNIG'\n", &result);
            } else {
                TDbCompilePerformOp(0, "select 'CSHG' into \x82 from 'FNIG'\n", &result);
            }
            break;
        }
        break;
    }
    return result;
}

void UserRecUpdateStreak(int index, int a, int b)
{
    int value;

    DbUserSetCurrent(index);
    if (TDbCompilePerformOp(0, "use \x8c select 'swSU' into \x82 from 'TSPU'\n", DbUserGetDb(DbUserGetCurrent()), &value) == 0) {
        int up = UserRecGetGameStat(2, 0, 0, a, b);
        int down = UserRecGetGameStat(3, 0, 0, a, b);
        if (up) {
            if (value < 0) {
                value = 1;
            } else {
                value++;
            }
        } else if (down) {
            if (value > 0) {
                value = -1;
            } else {
                value--;
            }
        }
        TDbCompilePerformOp(0, "use \x8c update 'TSPU' set 'swSU' = \x82\n", DbUserGetDb(DbUserGetCurrent()), value);
    }
}

void UserRecAddStat(int index, int key, int delta)
{
    int value;

    DbUserSetCurrent(index);
    if (TDbCompilePerformOp(0, "use \x8c select \x8c into \x82 from 'TSPU'\n", DbUserGetDb(DbUserGetCurrent()), key, &value) == 0) {
        value += delta;
        TDbCompilePerformOp(0, "use \x8c update 'TSPU' set \x8c = \x82\n", DbUserGetDb(DbUserGetCurrent()), key, value);
    }
}

void UserRecAddRecent(int key)
{
    int value;
    int status;
    int code = 0;

    status = TDbCompilePerformOp(0, "use 'EVAS' select 'KPCH' into \x82 from 'HCSH' where 'KUCH' = \x82\n", &value, key);
    if (status != 0 && status != 23) {
        code = status;
    }
    if (status == 23) {
        value = UserProfileGetFreeKey(0x48435348, 0x4B504348, 0, 15);
        if (value != -1) {
            if (value > 10) {
                signed char i;

                TDbCompilePerformOp(0, "use 'EVAS' delete from 'HCSH' where 'KPCH' = \x82\n", 1);
                for (i = 2; i <= 10; i++) {
                    TDbCompilePerformOp(0, "use 'EVAS' update 'HCSH' set 'KPCH' = \x82 where 'KPCH' = \x82\n", i - 1, i);
                }
                value = 10;
            }
            TDbCompilePerformOp(0, "use 'EVAS' insert into 'HCSH' set 'KPCH' = \x82 and 'KUCH' = \x82\n", value, key);
        }
    }
}

extern const char _UserRec_szSelectIntQuery[] = "use \x8c select \x8c into \x82 from \x8c\n";

int UserRecGetString(int index, int table, int column, char *pText)
{
    return TDbCompilePerformOp(0, "use \x8c select \x8c into \x88 from \x8c\n", DbUserGetDb(DbUserGetId(index)), column, pText, table);
}

extern const char _UserRec_szSelect89Query[] = "use \x8c select \x8c into \x89 from \x8c\n";
extern const char _UserRec_szUpdateIntQuery[] = "use \x8c update \x8c set \x8c = \x82\n";
extern const char _UserRec_szUpdateStringQuery[] = "use \x8c update \x8c set \x8c = \x88\n";
extern const char _UserRec_szUpdate89Query[] = "use \x8c update \x8c set \x8c = \x89\n";

int UserRecGetCount(void)
{
    return DbUserGetCount();
}

int UserRecGetName(int index, char *pText)
{
    return UserRecGetString(index, 0x464E4955, 0x6E755350, pText);
}

}
