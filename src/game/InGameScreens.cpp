/* The in-game screens: message handlers and the text they fill for the game
   stats screen (both sides' stat lines, the game clock text and the records
   broken this game, checked against the saved records), the play call screen
   (street balls and normal balls, audibles, flips, Max Protect and
   Prediction), the pause screen, the game clock, the end-of-game choices
   (Continue, Rematch, Exit), team stat leaders, the scoring summary of each
   possession, challenge rewards and the NFL Legends unlock message. */
#include "game/GameModeType.h"
#include "game/DbUserSetCurrent.h"
#include "game/Cheat.h"
#include "game/GameOptions.h"
#include "game/GameClockGetTimerValue.h"
#include "game/MiniGameC.h"
#include "game/StyleTracker.h"
#include "game/Object_8008044C.h"
#include "game/DbCursor.h"
#include "game/Object_80039F5C.h"
#include "game/EditMenu.h"
#include "game/HudEvents.h"
#include "game/Challenge.h"
#include "game/TDbCompilePerformOp.h"
#include "game/fn_801D2B7C.h"

#include "game/UISLoadScreen.h"
#include <string.h>
#include <string.h>

/* Filled by MiniGameJumpBallGetEntryInfo for one index; mpObject points to an object whose
   halfword at 0xB5C is passed to MsgGameGetPlayerPortrait. */
struct Object_80056584 {
    char mUnknown0[0xB5C];
    unsigned short mUnknownB5C;
};

struct MiniGameSlotInfo_t {
    MiniGameSlotInfo_t() : mpObject(0), mUnknown4(0), mUnknown12(0), mUnknown16(0), mUnknown20(0xFF) {}

    Object_80056584 *mpObject;
    int mUnknown4;
    int mUnknown8;
    int mUnknown12;
    int mUnknown16;
    unsigned char mUnknown20;
    unsigned char mUnknown21;
};

struct Pair_803EA58C {
    int mUnknown0;
    int mUnknown4;
};

/* Object returned by PlayBookGetFormation; its first word is a handle. */
struct Handle_80168708 {
    int mUnknown0;
};

/* Block filled by PlayBookDbLoadSetByOrder (0xCA8 bytes). */
struct Info_8006719C {
    int mUnknown0;
    char mUnknown4[0xCA4];
};

/* Block filled by PlayBookDbLoadPlay (0x20C bytes); a name string starts at 0x1F3. */
struct PlayBookPlay_t {
    int mUnknown0;
    int mUnknown4;
    char mUnknown8[0x1E8];
    char mUnknown1F0[3];
    char mUnknown1F3[0x19];
};

/* Block filled by PlayBookDbLoadFormation (0xCE4 bytes). */
struct PlayBookFormation_t {
    int mUnknown0;
    char mUnknown4[0xCE0];
};

/* One 0xEC0-byte slot of the arrays at State_803EA590 +0x14. */
struct Slot_803EA590 {
    Handle_80168708 *mpHandle;
    int mUnknown4;
    Info_8006719C mUnknown8;
    PlayBookPlay_t mUnknownCB0;
    signed char mUnknownEBC;
};

/* Object returned by PlayBookGetTeam; only the byte at 0x30 and the word at
   0x40 are read here. */
struct PlaybookTeamView {
    char mUnknown0[0x30];
    unsigned char mUnknown30;
    char mUnknown31[0xF];
    int mUnknown40;
};

/* State reached through the .sdata pointer 0x803EA590. */
struct State_803EA590 {
    unsigned char mUnknown0[2];
    unsigned char mUnknown2[2];
    int mUnknown4[2];
    PlaybookTeamView *mpTeam[2];
    Slot_803EA590 *mpSlots[2];
    unsigned char mUnknown1C[2];
    unsigned char mUnknown1E;
};

/* One 12-byte entry of the arrays at State_803EA58C +0x30. */
struct Entry_803EA58C {
    int mUnknown0;
    int mUnknown4;
    char *mpText;
};

/* Message arguments sent by InGamePlayCallShowSlot (0x80000011). */
struct Args_80056ED8 {
    int mSide;
    int mRow;
    int mColumn;
    Entry_803EA58C *mpEntry;
    int mLocked;
};

/* State reached through the .sdata pointer 0x803EA58C. */
struct State_803EA58C {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8[2];
    int mUnknown10[2];
    Pair_803EA58C mUnknown18[2];
    int mUnknown28;
    int mUnknown2C;
    Entry_803EA58C *mpEntries[2];
    char **mpTexts[2];
    unsigned char mUnknown40[2];
    unsigned char mUnknown42[2];
    unsigned char mUnknown44[2];
    unsigned char mUnknown46[2];
    unsigned char mUnknown48[2];
    unsigned char mUnknown4A[2];
    unsigned char mUnknown4C[2];
    unsigned char mUnknown4E;
    unsigned char mUnknown4F;
    unsigned char mUnknown50;
};

/* Table reached through the .sdata pointer 0x803EA594. */
struct Table_803EA594 {
    signed char *mpUnknown0[2][4];
    signed char *mpUnknown20[2][4];
    unsigned char mUnknown40[2][4];
    unsigned char mUnknown48[2][4];
    unsigned char mUnknown50[2][4];
    unsigned char mUnknown58[2][4];
};

extern "C" unsigned char _InGameScreens_bRecordsChanged;

struct GameStatsRecord {
    int type;
    int column;
    int value[2];
    unsigned char exceeded;
    unsigned char unknown11[3];
    int side;
};

/* Stores one side's value of record index and moves the record's leader to that side
   when no side leads yet or the value beats the leader's. */
#define GAME_STATS_SET_VALUE(index, player, incoming) \
    { \
        GameStatsRecord *records = _InGameScreens_aRecords; \
        int value_ = (incoming); \
        _InGameScreens_bRecordsChanged = 1; \
        records[index].value[player] = value_; \
        if (records[index].side == 2 || value_ > records[index].value[records[index].side]) \
            records[index].side = player; \
    }

/* Text buffer argument of message 0x80000001. */
struct GameStatsText_t {
    int mUnknown0;
    int mSize;
    char *mpBuffer;
};

/* Arguments of GameStatsMsg. The handlers receive each array from the
   element after the one its first word indexes. */
struct GameStatsArgs_t {
    int *mpArray0;
    int *mpArray1;
    int *mpArray2;
    int *mpMode;
    GameStatsText_t *mpText;
};

extern "C" {
int DbUserGetDb(int handle);
int CheatIsNoneEnabled(void);
void UserProfileAddGameStats(void);
void UserProfileSaveAllRecords(unsigned char *flags);
int UserRecGetName(int index, char *text);
void RecordsBegin(void);
void RecordsEnd(void);
void RecordsSeekRow(int type, int row);
int RecordsGetValue(int column);
int RecordsGetText(int type, int row, int column, char *text, int size);
int DbMttsGetTeamColumn(int handle, int tag, void *pValue);
int ScrmGetScoreGoal(int *pValue);
int GamebreakerGetLevelOneCount(unsigned char side);
int GamebreakerGetLevelTwoCount(unsigned char side);
int FeatAwardGameCredits(int side);
int DbUserFindIndex(int a);
void GauntletStatsOpen(DbCursor *pObject, int a);
void GauntletStatsClose(DbCursor *pObject);
void GauntletStatsAdd(DbCursor *pObject, int index, int delta);
int StadiumGetVenue(void);
int GameTextGetAwayTeam(void);
int GameTextGetHomeTeam(void);
int ScrmGetTeamScore(int team);
int ScrmGetGoalCount(int team);
int ScrmGetWinner(void);
void *DbUserGetCurrent(void);
extern char gMiniGameJumpBall[];
extern void *gUISMainInfo;

void MiniGameJumpBallGetEntryInfo(char *pObject, int index, MiniGameSlotInfo_t *pInfo);
int snprintf(char *pBuffer, int size, const char *pFormat, ...);
void GameTextFormatInitialAndName(Object_80056584 *pObject, char *pOut, int b);
int MsgGameGetPlayerPortrait(int id);
int HudLookupColor(int key, unsigned char *pRed, unsigned char *pGreen, unsigned char *pBlue);
void GameTextQueuePlayerPortraits(void);
void GameRestart(void);
void PauseRequestClose(void);
int MiniGameGetType(void);
int ScrmGetOffenseTeam(void);
int ScrmGetConversionKind(void);
int PlayBookGetDatabase(int team);
PlaybookTeamView *PlayBookGetTeam(int team);
void PlayBookSetIndices(int team, unsigned int a, unsigned int b, unsigned char c);
void PlayBookLoadCurrentPlay(int team);
Handle_80168708 *PlayBookGetFormation(int team);
void PlayBookSetLoadFlags(unsigned int flags);
void PlayBookClearLoadFlags(unsigned int flags);
void PlayBookDbLoadSetByOrder(int tag, int handle, int index, PlaybookTeamView *pOwner, Info_8006719C *pInfo);
int PlayBookDbLoadPlay(int tag, int handle, int index, PlayBookPlay_t *pRecord);
int sprintf(char *pBuffer, const char *pFormat, ...);
void PlayArtReadPositions(int tag, Info_8006719C *pInfo, PlayBookPlay_t *pRecord, int a, int b, signed char c, int team, int index);
void PlayArtReadRoutes(int tag, PlayBookPlay_t *pRecord, int a, int b, int team, int index);
void PlayArtBuild(int tag, PlayBookPlay_t *pRecord, int a, int b, int c, int team, int index, int first,
                 unsigned char count, Info_8006719C *pInfo);
void PlayArtSetFlip(signed char team, int value, int index);
void UISProcessHint(void *p, int id, int count, void *pArgs);
int ScrmGetDefenseTeam(void);
int ScrmGetPlayDown(void);
int ScrmGetDown(void);
unsigned char PlyrCtrlGetTeamPad(int side);
void ScrmRestoreFieldFlip(void);
void GameClockSetTimer(int index, int value);
int GameInfoGet(int index);
void PlayCallClearTeamPicked(void);
void PlayCallRequestClockStart(void);
int GameTextGetPadPlayer(int value);
void PlayBookToggleFlip(unsigned char team);
int ChallengeIsActive(void);
int MiniGameIsEnabled(void);
int InGameIsStopped(void);
int PauseIsOpen(void);
unsigned char ReplayIsShowing(void *p);
void ScrmSetConversionKind(int a);
void ScrmPlaceConversionBall(void);
unsigned int SyncRandGetRange(int stream, int count);
void PlayCallSetTeamPicked(int a, int b, int c);
int FormationLineupApplyUser(int formation, int team);
void PlayCallRequestClose(int a);
unsigned char PlyrCtrlFindOtherTeamPad(int team);
unsigned char RumbleIsEnabled(void);
void RumbleEnable(unsigned char enabled);
void RumbleStart(int a, int b, int c);
void PlayArtResetTeam(int group);
int PlayBookDbLoadFormation(int tag, int a, int b, PlayBookFormation_t *pObject);
unsigned short PlayBookDbCountPlays(int tag, int handle);
void *fn_801D2BB0(int a, int size, int c, int d);
int UserProfileGetSelected(int index);
int DbUserGetId(int index);
int DbUserSelect(int a);
int PracticeIsActive(void);
void InGamePlayCallSetMode(int a, int b);
int PauseGetValue(void);
int ConGetChannelInfo(int a, int b);
int PlyrCtrlGetPadTeam(int index);
unsigned int GameModeTypeGet(void);
void ChallengeRecordResult(int a, int b);
void PlyrNameTagEnable(unsigned char enable);
void FieldLinesEnable(unsigned char enabled);
void InGameStop(void);
unsigned char PauseGetQuitFlag(void);
void AudmonEventPostArgs(int type, void *pPos, int a, int b, int c);
int PauseGetSavedMode(void);
int GamePlayGetMode(void);
void ChallengeSendGoalList(int flag);
void PassIconsHide(void);
void PassIconsClearReplayFlag(void);
void AudmonEventPost(int type, void *pPos);
void SndgMusicFadeOut(unsigned int delay, int wait);
void GameClockStopTimer(int index);
void GameTipClose(void);
void PauseSetSavedRumble(unsigned char value);
void PauseBlock(void);
int ChallengeGetGoalTexts(int *pResults, char (*pText)[64]);
void ScrmAwardWin(int a);
void PauseNullHook(int value);
void DepthChartSave(void);
void DepthChartGetSideNames(int group, int kind, int *pList);
void DepthChartCyclePending(int group, int kind, int slot, int code, char *pText, int length);
void DepthChartLoad(int reset);
void DepthChartRevertSide(int group);
void PauseSetAltAction(unsigned char value);
void PauseSetQuitFlag(unsigned char value);
int ReplayHandleCommand(void *p, int msg, int value);
int ReplayIsHalted(void *p);
int TutorialIsActive(void);
int DepthChartScreenIsSideShown(unsigned char a);
void DepthChartScreenGetSideName(unsigned char a, int b, char *pText, int length);
int ScrmGetActivePlayerCount(int team);
void DepthChartScreenGetSpot(unsigned char a, int b, int c, int *pList0, int *pList1, char *pText, int length);
int OptAudioHandleMessage(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int OptionsScreenMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameHudMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameClockMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameScoreMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameEndGameMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameRewardMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameVenueMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameResetMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGamePlayerStatsMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameTimedStatsMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameOffenseTotalsMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameDefenseTotalsMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameScoringSummaryMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameLegendUnlockMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameOverlayMsg(int group, unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int GameInfoGetTeamId(int team);
void GameTextGetTeamDisplayName(int id, char *pText, int size);
int GameOptionsGet(int a);
int ScrmGetRuleScore(int team);
int GameTextFindPlayerPad(unsigned int index);
int GameModeTypeIsSpecial(void);
extern void *gpReplay;

GameStatsRecord _InGameScreens_aRecords[21] = {
    {1, 2}, {2, 3}, {3, 4}, {4, 5}, {6, 5}, {5, 6}, {7, 9}, {8, 7}, {9, 8}, {10, 10}, {11, 11},
    {12, 12}, {13, 13}, {14, 14}, {15, 15}, {16, 17},
};
unsigned char _InGameScreens_aRecordsBroken[2];

unsigned char _InGameScreens_bRecordsChanged = 0;
State_803EA58C *_InGameScreens_pPlayCall = 0;
State_803EA590 *_InGameScreens_pPlayArt = 0;
Table_803EA594 *_InGameScreens_pPlayLists = 0;
static unsigned char _InGameScreens_bPlayClockStarted = 0;
static unsigned char _InGameScreens_uPickRumbleStrength = 100;
static unsigned short _InGameScreens_uPickRumbleTime = 15;
static unsigned char _InGameScreens_bQuitChosen = 0;
static unsigned char _InGameScreens_bRestartChosen = 0;
static unsigned char _InGameScreens_bForfeitChosen = 0;
static unsigned char _InGameScreens_bEndGameOpen = 0;
static int _InGameScreens_aEndChoices[2] = {0,0};
static unsigned char _InGameScreens_bAltRewards = 0;
static int _InGameScreens_iOverlayState = 4;
static int _InGameScreens_iOverlayScreen = 3;
static unsigned char _InGameScreens_bResetPending = 0;
static unsigned char _InGameScreens_bLegendsUnlocked = 0;

void GameStatsGather(void)
{
    for (int i = 0; i <= 20; ++i) {
        memset(_InGameScreens_aRecords[i].value, 0, 8);
        _InGameScreens_aRecords[i].side = 2;
        _InGameScreens_aRecords[i].exceeded = 0;
    }
    for (int side = 0; side <= 1; ++side) {
        if (UserProfileGetSelected((unsigned char)side) != -1) {
            int handle = DbUserGetId(UserProfileGetSelected((unsigned char)side));
            DbUserSetCurrent(handle);
            int values[18];
            int result = TDbCompilePerformOp(0,
                "use \x8c select 'wnSU' into \x82 and 'swSU' into \x82 and 'FPRP' into \x82 and 'tpSU' into \x82 and 'trSU' into \x82 and 'TDTU' into \x82 and 'FSSU' into \x82 and 'idSU' into \x82 and 'rfSU' into \x82 and 'BGSU' into \x82 and 'TBGU' into \x82 and 'TPTU' into \x82 and 'sdSU' into \x82 and 'WSQU' into \x82 and 'WOSU' into \x82 and 'LOSU' into \x82 and 'SOSU' into \x82 and 'AOSU' into \x82 from 'TSPU'\n",
                DbUserGetDb(handle),
                &values[0], &values[1], &values[2], &values[3], &values[4], &values[5],
                &values[6], &values[7], &values[8], &values[9], &values[10], &values[11],
                &values[12], &values[13], &values[14], &values[15], &values[16], &values[17]);
            int score = StyleTrackerGetTotal(side);
            if (result == 0) {
                GAME_STATS_SET_VALUE(0, side, values[0]);
                GAME_STATS_SET_VALUE(1, side, values[1]);
                GAME_STATS_SET_VALUE(2, side, values[2]);
                GAME_STATS_SET_VALUE(3, side, score);
                GAME_STATS_SET_VALUE(4, side, score);
                GAME_STATS_SET_VALUE(5, side, values[11]);
                GAME_STATS_SET_VALUE(6, side, values[3] + values[4]);
                GAME_STATS_SET_VALUE(7, side, values[3]);
                GAME_STATS_SET_VALUE(8, side, values[4]);
                GAME_STATS_SET_VALUE(9, side, values[5]);
                GAME_STATS_SET_VALUE(10, side, values[6]);
                GAME_STATS_SET_VALUE(11, side, values[7]);
                GAME_STATS_SET_VALUE(12, side, values[8]);
                GAME_STATS_SET_VALUE(13, side, values[9]);
                GAME_STATS_SET_VALUE(14, side, values[10]);
                GAME_STATS_SET_VALUE(15, side, values[12]);
                GAME_STATS_SET_VALUE(16, side, values[13]);
                GAME_STATS_SET_VALUE(17, side, values[14]);
                GAME_STATS_SET_VALUE(18, side, values[15]);
                GAME_STATS_SET_VALUE(19, side, values[16]);
                GAME_STATS_SET_VALUE(20, side, values[17]);
            }
        }
    }
}

void GameStatsCheckRecords(unsigned char *anyExceeded)
{
    char holder[32];
    char names[2][32];
    int update = 0;
    unsigned char unavailable;
    int side;
    int i;
    int row;
    int current;
    int other;

    if (!GameModeTypeIsSpecial() && GameModeTypeGet() != 11)
        update = 1;
    *anyExceeded = 0;
    unavailable = 0;
    if (!GameModeTypeGet()) {
        if (UserProfileGetSelected(0) != -1) {
            CheatSelectSlot(UserProfileGetSelected(0));
            unavailable |= CheatIsNoneEnabled() == 0;
            CheatClearSlot();
        }
        if (UserProfileGetSelected(1) != -1) {
            CheatSelectSlot(UserProfileGetSelected(1));
            unavailable |= CheatIsNoneEnabled() == 0;
            CheatClearSlot();
        }
    }
    if (!unavailable) {
        if (update)
            UserProfileAddGameStats();
        memset(_InGameScreens_aRecordsBroken, 0, 2);
        if (update && (UserProfileGetSelected(0) != -1 || UserProfileGetSelected(1) != -1)) {
            for (side = 0; side <= 1; ++side) {
                if (UserProfileGetSelected((unsigned char)side) != -1)
                    UserRecGetName(UserProfileGetSelected((unsigned char)side), names[side]);
                else
                    names[side][0] = 0;
            }
            GameStatsGather();
            RecordsBegin();
            for (i = 0; i <= 20; ++i) {
                row = 0;
                if (_InGameScreens_aRecords[i].type == 6)
                    row = StadiumGetVenue();
                RecordsSeekRow(_InGameScreens_aRecords[i].type, row);
                current = RecordsGetValue(_InGameScreens_aRecords[i].column);
                RecordsGetText(_InGameScreens_aRecords[i].type, row, 1, holder, 32);
                if (_InGameScreens_aRecords[i].type == 6) {
                    _InGameScreens_aRecords[i].exceeded = _InGameScreens_aRecords[i].value[_InGameScreens_aRecords[i].side] > current;
                    _InGameScreens_aRecordsBroken[_InGameScreens_aRecords[i].side] |= _InGameScreens_aRecords[i].exceeded;
                } else {
                    RecordsSeekRow(_InGameScreens_aRecords[i].type, row + 1);
                    other = RecordsGetValue(_InGameScreens_aRecords[i].column);
                    if (_InGameScreens_aRecords[i].type == 4) {
                        _InGameScreens_aRecords[i].exceeded = _InGameScreens_aRecords[i].value[_InGameScreens_aRecords[i].side] > current;
                    } else {
                        _InGameScreens_aRecords[i].exceeded = _InGameScreens_aRecords[i].value[_InGameScreens_aRecords[i].side] > current &&
                                                   (stricmp(holder, names[_InGameScreens_aRecords[i].side]) || current == other);
                    }
                }
                if (_InGameScreens_aRecords[i].exceeded && i <= 15 && !MiniGameIsEnabled())
                    *anyExceeded = 1;
                if (_InGameScreens_aRecords[i].type != 6) {
                    RecordsSeekRow(_InGameScreens_aRecords[i].type, 9);
                    current = RecordsGetValue(_InGameScreens_aRecords[i].column);
                    for (side = 0; side <= 1; ++side) {
                        if (_InGameScreens_aRecords[i].value[side] > current)
                            _InGameScreens_aRecordsBroken[side] = 1;
                    }
                }
            }
            RecordsEnd();
        }
        if (update)
            UserProfileSaveAllRecords(_InGameScreens_aRecordsBroken);
    }
}

void GameStatsGetRecords(int *values, int *exceeded)
{
    RecordsBegin();
    for (int i = 0; i < 16; i++) {
        int row;
        if (_InGameScreens_aRecords[i].type == 6)
            row = StadiumGetVenue();
        else
            row = 0;
        RecordsSeekRow(_InGameScreens_aRecords[i].type, row);
        values[i] = RecordsGetValue(_InGameScreens_aRecords[i].column);
        exceeded[i] = _InGameScreens_aRecords[i].exceeded;
    }
    RecordsEnd();
}

/* Whole minutes and remaining seconds of a time in seconds. */
#define MINUTES_OF(seconds) ((seconds) / 3600 * 60 + ((seconds) / 60 - (seconds) / 3600 * 60))
#define SECONDS_OF(seconds) ((seconds) - MINUTES_OF(seconds) * 60)

static inline int *ArgData(int *pArray)
{
    int index = pArray[0] + 1;

    return &pArray[index];
}

int GameStatsReadTag(int handle, int tag)
{
    int value;

    DbMttsGetTeamColumn(handle, tag, &value);
    return value;
}

void GameStatsFill(int *pHandles, int *pStats1, int *pStats0, int *pMode, char *pBuffer, int size)
{
    int *pStats[2];
    int value;

    pHandles[1] = GameTextGetAwayTeam();
    pHandles[0] = GameTextGetHomeTeam();
    for (unsigned char i = 1; i <= 14; i++) {
        pStats0[i] = 9999;
        pStats1[i] = 9999;
    }
    pStats[0] = pStats0;
    pStats[1] = pStats1;
    for (unsigned int side = 0; side <= 1; side++) {
        int index;

        if (side != 0) {
            index = side == 1 ? 1 : -1;
        } else {
            index = 0;
        }
        switch (ScrmGetScoreGoal(&value)) {
        case 2:
            pStats[side][0] = ScrmGetGoalCount((unsigned char)side);
            break;
        case 1:
            pStats[side][0] = -1;
            break;
        case 0:
        default:
            pStats[side][0] = ScrmGetTeamScore((unsigned char)side);
            break;
        }
        int a = GameStatsReadTag(pHandles[index], 0x74727374);
        int b = GameStatsReadTag(pHandles[index], 0x74507374);
        int c = GameStatsReadTag(pHandles[index], 0x64647374);
        pStats[side][2] = a + b + c;
        pStats[side][3] = a;
        pStats[side][4] = b;
        pStats[side][5] = c;
        pStats[side][7] = GameStatsReadTag(pHandles[index], 0x74737374);
        pStats[side][10] = GameStatsReadTag(pHandles[index], 0x64317374);
        pStats[side][9] = GameStatsReadTag(pHandles[index], 0x66667374);
        pStats[side][8] = GameStatsReadTag(pHandles[index], 0x69447374);
        pStats[side][1] = StyleTrackerGetTotal(side);
        pStats[side][11] = GamebreakerGetLevelOneCount(side);
        pStats[side][12] = GamebreakerGetLevelTwoCount(side);
        pStats[side][6] = GameStatsReadTag(pHandles[index], 0x6B737374);
        pStats[side][13] = GameStatsReadTag(pHandles[index], 0x73687374);
        if (GameModeTypeIsSpecial()) {
            pStats[side][14] = 0;
        } else {
            pStats[side][14] = FeatAwardGameCredits(side);
        }
    }
    if (GameModeTypeGet() == 8) {
        DbCursor cursor;
        unsigned int score1;
        unsigned int score0;

        GauntletStatsOpen(&cursor, (signed char)DbUserFindIndex((int)DbUserGetCurrent()));
        if (GameOptionsGet(14) == 1) {
            score1 = StyleTrackerGetTotal(1);
            score0 = StyleTrackerGetTotal(0);
        } else {
            score1 = ScrmGetTeamScore(1);
            score0 = ScrmGetTeamScore(0);
        }
        if (score1 > score0) {
            GauntletStatsAdd(&cursor, 0, 1);
        } else {
            GauntletStatsAdd(&cursor, 0, 0);
        }
        GauntletStatsAdd(&cursor, 2, pStats[1][1]);
        GauntletStatsAdd(&cursor, 3, pStats[1][3]);
        GauntletStatsAdd(&cursor, 4, pStats[1][4]);
        GauntletStatsAdd(&cursor, 5, pStats[1][5]);
        GauntletStatsAdd(&cursor, 6, pStats[1][6]);
        GauntletStatsAdd(&cursor, 7, pStats[1][7]);
        GauntletStatsAdd(&cursor, 8, pStats[1][8]);
        GauntletStatsAdd(&cursor, 9, pStats[1][9]);
        GauntletStatsAdd(&cursor, 10, pStats[1][10]);
        GauntletStatsAdd(&cursor, 11, pStats[1][11]);
        GauntletStatsAdd(&cursor, 12, pStats[1][12]);
        GauntletStatsAdd(&cursor, 13, score1);
        GauntletStatsClose(&cursor);
    }
    *pMode = ScrmGetWinner();
    if (*pMode == 2) {
        *pMode = 0;
    }
    snprintf(pBuffer, size, "%d:%02d", MINUTES_OF(GameClockGetTimerValue(2)), SECONDS_OF(GameClockGetTimerValue(2)));
}

/* Message handler of the game stats screen; pArgs is the screen's argument
   block and the last two arguments are not used. */
int GameStatsMsg(unsigned int id, GameStatsArgs_t *pArgs, int unused, int *pResult)
{
    switch (id) {
    case 0x80000002:
        GameStatsCheckRecords((unsigned char *)pArgs->mpArray0);
        break;
    case 0x80000003:
        PauseRequestClose();
        break;
    case 0x80000004:
        GameStatsGetRecords(ArgData(pArgs->mpArray0), ArgData(pArgs->mpArray1));
        break;
    case 0x80000001:
        GameStatsFill(ArgData(pArgs->mpArray0), ArgData(pArgs->mpArray1),
                    ArgData(pArgs->mpArray2), pArgs->mpMode, pArgs->mpText->mpBuffer,
                    pArgs->mpText->mSize);
        break;
    default:
        return 0;
    }
    return 1;
}

void GameStatsUpdateRecords(void)
{
    unsigned char anyExceeded;

    GameStatsCheckRecords(&anyExceeded);
}

void InGameJumpBallGetSlot(int index, char *pOut, int b, char *pText0, int size0, char *pText1, int size1,
                 char *pText2, int size2, int *pColor, int unused, char *pText, int length, int *pId)
{
    MiniGameSlotInfo_t info;

    MiniGameJumpBallGetEntryInfo(gMiniGameJumpBall, index, &info);
    snprintf(pText0, size0, "%d", info.mUnknown4);
    snprintf(pText1, size1, "%d", info.mUnknown12);
    snprintf(pText2, size2, "%d", info.mUnknown16);
    Object_80056584 *pObject = info.mpObject;
    if (pObject) {
        GameTextFormatInitialAndName(pObject, pOut, b);
        MiniGameGetCurrent()->GetPlayerAwardsText(1, index, pText, length);
        *pId = MsgGameGetPlayerPortrait(pObject->mUnknownB5C);
    } else {
        *pOut = 0;
        *pId = 0;
    }
    unsigned char red = 0, green = 0, blue = 0;
    HudLookupColor(info.mUnknown20, &red, &green, &blue);
    pColor[0] = red;
    pColor[1] = green;
    pColor[2] = blue;
}

int InGameJumpBallMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult)
{
    switch (id) {
    case 0x80000004:
        break;
    case 0x80000001:
        InGameJumpBallGetSlot(pArgs[0].i, pArgs[2].pParams->mpText, pArgs[2].pParams->mLength, pArgs[3].pParams->mpText,
                    pArgs[3].pParams->mLength, pArgs[5].pParams->mpText, pArgs[5].pParams->mLength,
                    pArgs[7].pParams->mpText, pArgs[7].pParams->mLength,
                    (int *)(pArgs[1].i + (*pArgs[1].pi + 1) * 4), pArgs[1].pi[1], pArgs[8].pParams->mpText,
                    pArgs[8].pParams->mLength, pResult);
        strncpy(pArgs[4].pParams->mpText, "Street Balls", pArgs[4].pParams->mLength);
        strncpy(pArgs[6].pParams->mpText, "Normal Balls", pArgs[6].pParams->mLength);
        break;
    case 0x80000002:
        *pResult = 4;
        break;
    case 0x80000003:
        GameTextQueuePlayerPortraits();
        if (pArgs[0].i == 1) {
            GameRestart();
        }
        PauseRequestClose();
        break;
    default:
        return 0;
    }
    return 1;
}

int InGamePlayCallUsesProfileOrder(void)
{
    switch (MiniGameGetType()) {
    case 3:
    case 4:
        return 0;
    }
    return 1;
}

int InGamePlayCallGetMenuKind(int team)
{
    int value;
    int count = ScrmGetConversionKind();

    switch (_InGameScreens_pPlayCall->mUnknown46[team]) {
    case 0:
        value = 0;
        break;
    case 1:
        if (ScrmGetOffenseTeam() == (unsigned char)team) {
            value = 1;
        } else {
            value = 4;
        }
        break;
    case 2:
        if (ScrmGetOffenseTeam() == (unsigned char)team) {
            value = 2;
        } else {
            value = 6;
        }
        break;
    case 3:
        if (ScrmGetOffenseTeam() == (unsigned char)team) {
            value = 3;
        } else {
            value = 5;
        }
        break;
    default:
        if (ScrmGetOffenseTeam() == (unsigned char)team && (count == 1 || count == 2)) {
            if (count == 1) {
                value = 7;
            } else {
                value = 8;
            }
        } else {
            value = -1;
        }
        break;
    }
    return value;
}

void InGamePlayCallGetSideInfo(int team, int *pA, int *pB, int *pC, int *pD, int *pE)
{
    *pA = _InGameScreens_pPlayCall->mUnknown8[team];
    *pB = _InGameScreens_pPlayCall->mUnknown44[team];
    *pC = InGamePlayCallGetMenuKind(team);
    *pD = _InGameScreens_pPlayCall->mUnknown10[team];
    pE[0] = _InGameScreens_pPlayCall->mUnknown18[team].mUnknown0;
    pE[1] = _InGameScreens_pPlayCall->mUnknown18[team].mUnknown4;
}

int InGamePlayCallSelect(int side, int a, int b, int c)
{
    int result = 0;
    int team = 1;
    unsigned char limit;

    if (side == 0) {
        team = 0;
    }
    if (_InGameScreens_pPlayCall->mUnknown46[team] <= 3) {
        if (ScrmGetOffenseTeam() == team) {
            limit = _InGameScreens_pPlayLists->mUnknown40[team][_InGameScreens_pPlayCall->mUnknown46[team]];
        } else {
            limit = _InGameScreens_pPlayLists->mUnknown48[team][_InGameScreens_pPlayCall->mUnknown46[team]];
        }
        int per = _InGameScreens_pPlayCall->mUnknown4E;
        c %= per;
        int value = (a * 2 + b) * per + c;
        if (value < limit) {
            result = 1;
            switch (side) {
            case 1:
                _InGameScreens_pPlayCall->mUnknown40[1] = value;
                _InGameScreens_pPlayCall->mUnknown48[1] = _InGameScreens_pPlayCall->mUnknown46[1];
                _InGameScreens_pPlayCall->mUnknown4C[1] = _InGameScreens_pPlayCall->mUnknown4A[1];
                break;
            case 0:
                _InGameScreens_pPlayCall->mUnknown40[0] = value;
                _InGameScreens_pPlayCall->mUnknown48[0] = _InGameScreens_pPlayCall->mUnknown46[0];
                _InGameScreens_pPlayCall->mUnknown4C[0] = _InGameScreens_pPlayCall->mUnknown4A[0];
                break;
            }
        }
    }
    return result;
}


void InGamePlayCallLoadSlot(int team, unsigned int a, int b)
{
    unsigned char limit;

    if (ScrmGetOffenseTeam() == team) {
        limit = _InGameScreens_pPlayLists->mUnknown40[team][_InGameScreens_pPlayCall->mUnknown46[team]];
    } else {
        limit = _InGameScreens_pPlayLists->mUnknown48[team][_InGameScreens_pPlayCall->mUnknown46[team]];
    }
    unsigned int index = a + b;
    if (index < limit) {
        _InGameScreens_pPlayArt->mUnknown4[team] = PlayBookGetDatabase(team);
        _InGameScreens_pPlayArt->mpTeam[team] = PlayBookGetTeam(team);
        if (ScrmGetOffenseTeam() == team) {
            _InGameScreens_pPlayArt->mpSlots[team][b].mUnknownEBC =
                _InGameScreens_pPlayLists->mpUnknown0[team][_InGameScreens_pPlayCall->mUnknown46[team]][index];
        } else {
            _InGameScreens_pPlayArt->mpSlots[team][b].mUnknownEBC =
                _InGameScreens_pPlayLists->mpUnknown20[team][_InGameScreens_pPlayCall->mUnknown46[team]][index];
        }
        PlayBookSetIndices(team, 0, _InGameScreens_pPlayCall->mUnknown46[team], _InGameScreens_pPlayArt->mpSlots[team][b].mUnknownEBC);
        PlayBookLoadCurrentPlay(team);
        _InGameScreens_pPlayArt->mpSlots[team][b].mpHandle = PlayBookGetFormation(team);
        PlayBookSetLoadFlags(5);
        PlayBookDbLoadSetByOrder(_InGameScreens_pPlayArt->mUnknown4[team], _InGameScreens_pPlayArt->mpSlots[team][b].mpHandle->mUnknown0,
                    _InGameScreens_pPlayCall->mUnknown46[team], _InGameScreens_pPlayArt->mpTeam[team],
                    &_InGameScreens_pPlayArt->mpSlots[team][b].mUnknown8);
        PlayBookClearLoadFlags(5);
        PlayBookSetLoadFlags(2);
        _InGameScreens_pPlayArt->mpSlots[team][b].mUnknown4 =
            PlayBookDbLoadPlay(_InGameScreens_pPlayArt->mUnknown4[team], _InGameScreens_pPlayArt->mpSlots[team][b].mUnknown8.mUnknown0,
                        _InGameScreens_pPlayArt->mpSlots[team][b].mUnknownEBC, &_InGameScreens_pPlayArt->mpSlots[team][b].mUnknownCB0);
        PlayBookClearLoadFlags(2);
        sprintf(_InGameScreens_pPlayCall->mpTexts[team][b], "%s",
                    _InGameScreens_pPlayArt->mpSlots[team][b].mUnknownCB0.mUnknown1F3);
    } else {
        _InGameScreens_pPlayArt->mpSlots[team][b].mUnknownEBC = -1;
        sprintf(_InGameScreens_pPlayCall->mpTexts[team][b], "%s", "Locked");
    }
}

void InGamePlayCallBuildArt(int team, int index)
{
    if (_InGameScreens_pPlayArt->mpSlots[team][index].mUnknownEBC != -1) {
        PlayArtReadPositions(_InGameScreens_pPlayArt->mUnknown4[team], &_InGameScreens_pPlayArt->mpSlots[team][index].mUnknown8,
                    &_InGameScreens_pPlayArt->mpSlots[team][index].mUnknownCB0,
                    _InGameScreens_pPlayArt->mpSlots[team][index].mUnknownCB0.mUnknown4,
                    _InGameScreens_pPlayArt->mpSlots[team][index].mUnknown4,
                    _InGameScreens_pPlayArt->mpSlots[team][index].mUnknownEBC, team, index);
        PlayArtReadRoutes(_InGameScreens_pPlayArt->mUnknown4[team], &_InGameScreens_pPlayArt->mpSlots[team][index].mUnknownCB0,
                    _InGameScreens_pPlayArt->mpSlots[team][index].mUnknownCB0.mUnknown4,
                    _InGameScreens_pPlayArt->mpSlots[team][index].mUnknownCB0.mUnknown0, team, index);
        PlayArtBuild(_InGameScreens_pPlayArt->mUnknown4[team], &_InGameScreens_pPlayArt->mpSlots[team][index].mUnknownCB0,
                    _InGameScreens_pPlayArt->mpSlots[team][index].mUnknownCB0.mUnknown4,
                    _InGameScreens_pPlayArt->mpSlots[team][index].mUnknown4,
                    _InGameScreens_pPlayArt->mpSlots[team][index].mUnknownCB0.mUnknown0, team, index, 0, 11,
                    &_InGameScreens_pPlayArt->mpSlots[team][index].mUnknown8);
    }
}

void InGamePlayCallShowSlot(int team, int a, int b)
{
    Args_80056ED8 args;

    PlayArtSetFlip(team, _InGameScreens_pPlayCall->mUnknown4A[team], b);
    InGamePlayCallLoadSlot(team, a, b);
    InGamePlayCallBuildArt(team, b);
    args.mSide = team != 0;
    args.mRow = b % (_InGameScreens_pPlayCall->mUnknown4E * 2) / _InGameScreens_pPlayCall->mUnknown4E;
    args.mColumn = b % (_InGameScreens_pPlayCall->mUnknown4E * 2) % _InGameScreens_pPlayCall->mUnknown4E;
    args.mpEntry = &_InGameScreens_pPlayCall->mpEntries[team][b];
    args.mpEntry->mpText = _InGameScreens_pPlayCall->mpTexts[team][b];
    args.mpEntry->mUnknown4 = strlen(_InGameScreens_pPlayCall->mpTexts[team][b]);
    if (ScrmGetOffenseTeam() == team) {
        args.mLocked = a + b >= _InGameScreens_pPlayLists->mUnknown40[team][_InGameScreens_pPlayCall->mUnknown46[team]];
    } else {
        args.mLocked = a + b >= _InGameScreens_pPlayLists->mUnknown48[team][_InGameScreens_pPlayCall->mUnknown46[team]];
    }
    UISProcessHint(gUISMainInfo, 0x80000011, 5, &args);
}

int InGamePlayCallGetUserTeam(void)
{
    int value = -1;

    if (MiniGameGetType() == 3) {
        value = ScrmGetDefenseTeam();
        _InGameScreens_pPlayCall->mUnknown4F = value;
    } else if (_InGameScreens_pPlayCall->mUnknown4F != 2) {
        value = _InGameScreens_pPlayCall->mUnknown4F;
    }
    return value;
}


void InGamePlayCallOpen(int *pSide, int *pTable, int *pMode, int *pFlag, int *pType, int *pState, int *pIsMode6)
{
    if (ScrmGetPlayDown() == 6 && (PlyrCtrlGetTeamPad(0) != 0xFF || PlyrCtrlGetTeamPad(1) != 0xFF)) {
        ScrmRestoreFieldFlip();
    }
    if (!_InGameScreens_bPlayClockStarted) {
        GameClockSetTimer(2, 0);
        _InGameScreens_bPlayClockStarted = 1;
    }
    if (_InGameScreens_pPlayCall->mUnknown50 == 0) {
        *pFlag = 0;
        _InGameScreens_pPlayCall->mUnknown2C = GameInfoGet(1);
        _InGameScreens_pPlayCall->mUnknown28 = GameInfoGet(0);
        _InGameScreens_pPlayCall->mUnknown40[1] = 0;
        _InGameScreens_pPlayCall->mUnknown40[0] = 0;
        _InGameScreens_pPlayCall->mUnknown42[1] = 0;
        _InGameScreens_pPlayCall->mUnknown42[0] = 0;
        PlayCallClearTeamPicked();
        int id = PlyrCtrlGetTeamPad(1);
        if (id == 0xFF) {
            _InGameScreens_pPlayCall->mUnknown4 = -1;
        } else {
            _InGameScreens_pPlayCall->mUnknown4 = GameTextGetPadPlayer(id);
        }
        id = PlyrCtrlGetTeamPad(0);
        if (id == 0xFF) {
            _InGameScreens_pPlayCall->mUnknown0 = -1;
        } else {
            _InGameScreens_pPlayCall->mUnknown0 = GameTextGetPadPlayer(id);
        }
        _InGameScreens_pPlayArt->mUnknown0[0] = 0;
        _InGameScreens_pPlayArt->mUnknown0[1] = 0;
        _InGameScreens_pPlayArt->mUnknown2[0] = 0;
        _InGameScreens_pPlayArt->mUnknown2[1] = 0;
        _InGameScreens_pPlayArt->mUnknown1C[0] = 0;
        _InGameScreens_pPlayArt->mUnknown1C[1] = 0;
        _InGameScreens_pPlayCall->mUnknown46[0] = 5;
        _InGameScreens_pPlayCall->mUnknown46[1] = 5;
        _InGameScreens_pPlayCall->mUnknown48[0] = 5;
        _InGameScreens_pPlayCall->mUnknown48[1] = 5;
        _InGameScreens_pPlayCall->mUnknown4A[0] = 0;
        _InGameScreens_pPlayCall->mUnknown4A[1] = 0;
        _InGameScreens_pPlayCall->mUnknown4C[0] = 0;
        _InGameScreens_pPlayCall->mUnknown4C[1] = 0;
        if (PlayBookGetTeam(0)->mUnknown30) {
            PlayBookToggleFlip(0);
        }
        if (PlayBookGetTeam(1)->mUnknown30) {
            PlayBookToggleFlip(1);
        }
    } else {
        *pFlag = 1;
        _InGameScreens_pPlayCall->mUnknown50 = 0;
    }
    *pSide = ScrmGetOffenseTeam() != 0;
    for (unsigned char i = 0; i <= 7; i++) {
        pTable[i] = -1;
    }
    if (_InGameScreens_pPlayCall->mUnknown0 != -1) {
        pTable[_InGameScreens_pPlayCall->mUnknown0] = 0;
    }
    if (_InGameScreens_pPlayCall->mUnknown4 != -1) {
        pTable[_InGameScreens_pPlayCall->mUnknown4] = 1;
    }
    PlayCallRequestClockStart();
    *pMode = GameClockGetTimerValue(3);
    *pType = -1;
    if (ChallengeIsActive() && PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) != 0xFF) {
        if (ChalGetCurrent()->mUnknown1B0 != 0) {
            switch (ChalGetCurrent()->mUnknown1B0) {
            case 1:
                *pType = 2;
                break;
            case 2:
                *pType = 1;
                break;
            case 3:
                *pType = 3;
                break;
            }
        }
    } else if (MiniGameIsEnabled() && PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) != 0xFF) {
        switch (MiniGameGetCurrent()->GetPlayType(0)) {
        case 0:
            break;
        case 1:
            *pType = 1;
            break;
        case 2:
            *pType = 2;
            break;
        }
    }
    *pState = InGamePlayCallGetUserTeam();
    *pIsMode6 = ScrmGetDown() == 6;
}


void InGamePlayCallClose(int value1, int *pPair1, int word1, int test1, int value0, int *pPair0, int word0, int test0)
{
    int count = ScrmGetConversionKind();

    if (InGameIsStopped() == 0) {
        if (PauseIsOpen() == 0 && ReplayIsShowing(gpReplay) == 0) {
            if (count == 0 && ScrmGetDown() == 6) {
                ScrmSetConversionKind(1);
                count = 1;
            }
            _InGameScreens_pPlayCall->mUnknown50 = 0;
            if (count == 1 || count == 2) {
                ScrmPlaceConversionBall();
            }
            if (_InGameScreens_pPlayCall->mUnknown4A[0] != _InGameScreens_pPlayCall->mUnknown4C[0]) {
                PlayBookToggleFlip(0);
            }
            if (_InGameScreens_pPlayCall->mUnknown4A[1] != _InGameScreens_pPlayCall->mUnknown4C[1]) {
                PlayBookToggleFlip(1);
            }
            if (_InGameScreens_pPlayCall->mUnknown42[0]) {
                if (ScrmGetOffenseTeam() == 0) {
                    PlayBookSetIndices(0, 0, _InGameScreens_pPlayCall->mUnknown48[0],
                                _InGameScreens_pPlayLists->mpUnknown0[0][_InGameScreens_pPlayCall->mUnknown48[0]][_InGameScreens_pPlayCall->mUnknown40[0]]);
                } else {
                    PlayBookSetIndices(0, 0, _InGameScreens_pPlayCall->mUnknown48[0],
                                _InGameScreens_pPlayLists->mpUnknown20[0][_InGameScreens_pPlayCall->mUnknown48[0]][_InGameScreens_pPlayCall->mUnknown40[0]]);
                }
                PlayBookLoadCurrentPlay(0);
                PlayCallSetTeamPicked(0, 0, 0);
            } else {
                if (ScrmGetOffenseTeam() == 0) {
                    PlayBookSetIndices(0, 0, 0,
                                _InGameScreens_pPlayLists->mpUnknown0[0][0][(unsigned char)SyncRandGetRange(0, _InGameScreens_pPlayLists->mUnknown40[0][0])]);
                } else {
                    PlayBookSetIndices(0, 0, 0,
                                _InGameScreens_pPlayLists->mpUnknown20[0][0][(unsigned char)SyncRandGetRange(0, _InGameScreens_pPlayLists->mUnknown48[0][0])]);
                }
                PlayBookLoadCurrentPlay(0);
                PlayCallSetTeamPicked(0, 0, 0);
            }
            FormationLineupApplyUser(PlayBookGetTeam(0)->mUnknown40, 0);
            if (_InGameScreens_pPlayCall->mUnknown42[1]) {
                if (ScrmGetOffenseTeam() == 1) {
                    PlayBookSetIndices(1, 0, _InGameScreens_pPlayCall->mUnknown48[1],
                                _InGameScreens_pPlayLists->mpUnknown0[1][_InGameScreens_pPlayCall->mUnknown48[1]][_InGameScreens_pPlayCall->mUnknown40[1]]);
                } else {
                    PlayBookSetIndices(1, 0, _InGameScreens_pPlayCall->mUnknown48[1],
                                _InGameScreens_pPlayLists->mpUnknown20[1][_InGameScreens_pPlayCall->mUnknown48[1]][_InGameScreens_pPlayCall->mUnknown40[1]]);
                }
                PlayBookLoadCurrentPlay(1);
                PlayCallSetTeamPicked(1, 0, 0);
            } else {
                if (ScrmGetOffenseTeam() == 1) {
                    PlayBookSetIndices(1, 0, 0,
                                _InGameScreens_pPlayLists->mpUnknown0[1][0][(unsigned char)SyncRandGetRange(0, _InGameScreens_pPlayLists->mUnknown40[1][0])]);
                } else {
                    PlayBookSetIndices(1, 0, 0,
                                _InGameScreens_pPlayLists->mpUnknown20[1][0][(unsigned char)SyncRandGetRange(0, _InGameScreens_pPlayLists->mUnknown48[1][0])]);
                }
                PlayBookLoadCurrentPlay(1);
                PlayCallSetTeamPicked(1, 0, 0);
            }
            FormationLineupApplyUser(PlayBookGetTeam(1)->mUnknown40, 1);
        } else {
            _InGameScreens_pPlayCall->mUnknown50 = 1;
            _InGameScreens_pPlayCall->mUnknown8[0] = word0;
            _InGameScreens_pPlayCall->mUnknown8[1] = word1;
            _InGameScreens_pPlayCall->mUnknown44[0] = test0 == 1;
            _InGameScreens_pPlayCall->mUnknown44[1] = test1 == 1;
            _InGameScreens_pPlayCall->mUnknown10[0] = value0;
            _InGameScreens_pPlayCall->mUnknown10[1] = value1;
            _InGameScreens_pPlayCall->mUnknown18[0].mUnknown0 = pPair0[0];
            _InGameScreens_pPlayCall->mUnknown18[0].mUnknown4 = pPair0[1];
            _InGameScreens_pPlayCall->mUnknown18[1].mUnknown0 = pPair1[0];
            _InGameScreens_pPlayCall->mUnknown18[1].mUnknown4 = pPair1[1];
        }
        _InGameScreens_pPlayArt->mUnknown1C[0] = 0;
        _InGameScreens_pPlayArt->mUnknown1C[1] = 0;
        PlayCallRequestClose(0);
    }
}


int InGamePlayCallChoose(int side, int a, int *pPos)
{
    int ok = InGamePlayCallSelect(side, a, pPos[0], pPos[1]);

    if (ok) {
        int pad;
        if (side == 0) {
            _InGameScreens_pPlayCall->mUnknown42[0] = 1;
            pad = PlyrCtrlFindOtherTeamPad(0);
        } else {
            _InGameScreens_pPlayCall->mUnknown42[1] = 1;
            pad = PlyrCtrlFindOtherTeamPad(1);
        }
        if (pad != 0xFF) {
            unsigned char enabled = RumbleIsEnabled();
            RumbleEnable(1);
            RumbleStart(pad, _InGameScreens_uPickRumbleStrength, _InGameScreens_uPickRumbleTime);
            RumbleEnable(enabled);
        }
    }
    return ok;
}

void InGamePlayCallToggleFlip(int team)
{
    _InGameScreens_pPlayCall->mUnknown4A[team] = !_InGameScreens_pPlayCall->mUnknown4A[team];
    PlayBookToggleFlip(team);
}

void InGamePlayCallSetPage(int side, int a)
{
    int team = 1;

    if (side == 0) {
        team = 0;
    }
    if (_InGameScreens_pPlayArt->mUnknown1C[team]) {
        _InGameScreens_pPlayArt->mUnknown0[team] = (a + a) * _InGameScreens_pPlayCall->mUnknown4E;
        _InGameScreens_pPlayArt->mUnknown2[team] = 0;
        if (ScrmGetOffenseTeam() == team) {
            if (_InGameScreens_pPlayArt->mUnknown0[team] + _InGameScreens_pPlayCall->mUnknown4E * 2 >
                _InGameScreens_pPlayLists->mUnknown40[team][_InGameScreens_pPlayCall->mUnknown46[team]]) {
                PlayArtResetTeam(team);
            }
        } else {
            if (_InGameScreens_pPlayArt->mUnknown0[team] + _InGameScreens_pPlayCall->mUnknown4E * 2 >
                _InGameScreens_pPlayLists->mUnknown48[team][_InGameScreens_pPlayCall->mUnknown46[team]]) {
                PlayArtResetTeam(team);
            }
        }
    }
}


void InGamePlayCallSetMenu(int side, int mode, int *pPages)
{
    int team = 1;

    if (side == 0) {
        team = 0;
    }
    if (team != _InGameScreens_pPlayCall->mUnknown4F) {
        _InGameScreens_pPlayArt->mUnknown1C[team] = 1;
    }
    if (side == ScrmGetOffenseTeam()) {
        switch (mode) {
        case 0:
            _InGameScreens_pPlayCall->mUnknown46[team] = mode;
            if (team == ScrmGetOffenseTeam()) {
                *pPages = (_InGameScreens_pPlayLists->mUnknown40[team][0] + _InGameScreens_pPlayCall->mUnknown4E * 2 - 1) / (_InGameScreens_pPlayCall->mUnknown4E * 2);
            } else {
                *pPages = (_InGameScreens_pPlayLists->mUnknown48[team][0] + _InGameScreens_pPlayCall->mUnknown4E * 2 - 1) / (_InGameScreens_pPlayCall->mUnknown4E * 2);
            }
            break;
        case 1:
            _InGameScreens_pPlayCall->mUnknown46[team] = mode;
            *pPages = (_InGameScreens_pPlayLists->mUnknown40[team][1] + _InGameScreens_pPlayCall->mUnknown4E * 2 - 1) / (_InGameScreens_pPlayCall->mUnknown4E * 2);
            break;
        case 2:
            _InGameScreens_pPlayCall->mUnknown46[team] = mode;
            *pPages = (_InGameScreens_pPlayLists->mUnknown40[team][2] + _InGameScreens_pPlayCall->mUnknown4E * 2 - 1) / (_InGameScreens_pPlayCall->mUnknown4E * 2);
            break;
        case 3:
            _InGameScreens_pPlayCall->mUnknown46[team] = mode;
            *pPages = (_InGameScreens_pPlayLists->mUnknown40[team][3] + _InGameScreens_pPlayCall->mUnknown4E * 2 - 1) / (_InGameScreens_pPlayCall->mUnknown4E * 2);
            break;
        case -1:
        default:
            _InGameScreens_pPlayArt->mUnknown1C[team] = 0;
            _InGameScreens_pPlayCall->mUnknown46[team] = 5;
            *pPages = 1;
            break;
        }
    } else {
        switch (mode) {
        case 0:
            _InGameScreens_pPlayCall->mUnknown46[team] = mode;
            if (team == ScrmGetOffenseTeam()) {
                *pPages = (_InGameScreens_pPlayLists->mUnknown40[team][0] + _InGameScreens_pPlayCall->mUnknown4E * 2 - 1) / (_InGameScreens_pPlayCall->mUnknown4E * 2);
            } else {
                *pPages = (_InGameScreens_pPlayLists->mUnknown48[team][0] + _InGameScreens_pPlayCall->mUnknown4E * 2 - 1) / (_InGameScreens_pPlayCall->mUnknown4E * 2);
            }
            break;
        case 4:
            _InGameScreens_pPlayCall->mUnknown46[team] = 1;
            *pPages = (_InGameScreens_pPlayLists->mUnknown48[team][1] + _InGameScreens_pPlayCall->mUnknown4E * 2 - 1) / (_InGameScreens_pPlayCall->mUnknown4E * 2);
            break;
        case 5:
            _InGameScreens_pPlayCall->mUnknown46[team] = 3;
            *pPages = (_InGameScreens_pPlayLists->mUnknown48[team][3] + _InGameScreens_pPlayCall->mUnknown4E * 2 - 1) / (_InGameScreens_pPlayCall->mUnknown4E * 2);
            break;
        case 6:
            _InGameScreens_pPlayCall->mUnknown46[team] = 2;
            *pPages = (_InGameScreens_pPlayLists->mUnknown48[team][2] + _InGameScreens_pPlayCall->mUnknown4E * 2 - 1) / (_InGameScreens_pPlayCall->mUnknown4E * 2);
            break;
        case -1:
        default:
            _InGameScreens_pPlayArt->mUnknown1C[team] = 0;
            _InGameScreens_pPlayCall->mUnknown46[team] = 5;
            *pPages = 1;
            break;
        }
    }
    if (_InGameScreens_pPlayArt->mUnknown1C[team]) {
        PlayArtResetTeam(team);
        _InGameScreens_pPlayArt->mUnknown0[team] = 0;
        _InGameScreens_pPlayArt->mUnknown2[team] = 0;
    }
}


void InGamePlayCallLoadList(unsigned char team, int index, int flag)
{
    PlayBookFormation_t object;
    QueryCursor cursor;
    char text[3];
    PlayBookPlay_t record;
    signed char number;
    int handle;
    unsigned char i;
    signed char *pList;
    unsigned char *pFirst;
    unsigned char *pCount;
    int table;
    int kind = flag ? 1 : 11;
    int tag = flag ? 0x31544250 : 0x31444250;

    PlayBookDbLoadFormation(tag, kind, 0, &object);
    TDbCompilePerformOp(0, "use \x8c select 'TSBP' into \x85 from 'TSBP' where '_dro' = \x85 and 'MFBP' = \x85\n", tag,
                &handle, index + 1, object.mUnknown0);
    unsigned short count = PlayBookDbCountPlays(tag, handle);
    if (flag) {
        _InGameScreens_pPlayLists->mpUnknown0[team][index] = (signed char *)fn_801D2BB0(0x40, count, 0, 0);
        pList = _InGameScreens_pPlayLists->mpUnknown0[team][index];
        table = 0x504F5355;
        pFirst = &_InGameScreens_pPlayLists->mUnknown40[team][index];
        pCount = &_InGameScreens_pPlayLists->mUnknown50[team][index];
    } else {
        _InGameScreens_pPlayLists->mpUnknown20[team][index] = (signed char *)fn_801D2BB0(0x40, count, 0, 0);
        pList = _InGameScreens_pPlayLists->mpUnknown20[team][index];
        table = 0x50445355;
        pFirst = &_InGameScreens_pPlayLists->mUnknown48[team][index];
        pCount = &_InGameScreens_pPlayLists->mUnknown58[team][index];
    }
    if (PlyrCtrlGetTeamPad(team) != 0xFF && InGamePlayCallUsesProfileOrder()) {
        int database;
        int id = UserProfileGetSelected(team);
        if (id != -1) {
            database = DbUserSelect(DbUserGetId(id));
        } else {
            database = 0x454D4147;
        }
        cursor.mUnknown0 = 0;
        cursor.mUnknown4 = 0;
        cursor.mUnknown8 = -1;
        cursor.mUnknown12 = 0;
        TDbCompilePerformOp(0, "use \x8c declare \x8a cursor for select * from \x8c where ('XPSU' >= 0) order by 'XPSU' asc\n",
                    database, &cursor, table);
        i = 0;
        while (i < count && TDbCompilePerformOp(0, "fetch from \x8a 'DPSU' into \x80\n", &cursor, &number) == 0) {
            sprintf(text, "%02d", number);
            for (unsigned int j = 0; j < count; j++) {
                PlayBookDbLoadPlay(tag, handle, j, &record);
                if (strncmp(record.mUnknown1F0, text, 2) == 0) {
                    pList[i] = j;
                    i++;
                    break;
                }
            }
        }
        if (cursor.mUnknown0) {
            TDbSQLDestroyCursor(&cursor);
        }
        if (i) i += 0; // FAKEMATCH: a no-op branch on the placed-play count; its block boundary lengthens pList's life so greg ranks the play-book tag above it (r27/r26)
    } else {
        for (i = 0; i < count; i++) {
            pList[i] = i;
        }
    }
    *pFirst = i;
    *pCount = count;
    for (; i < count; i++) {
        pList[i] = -1;
    }
}

int InGamePlayCallGetDefault(void)
{
    return -1;
}


void InGamePlayCallCreate(void)
{
    unsigned char i;
    unsigned char team;
    unsigned char index;

    switch (MiniGameGetType()) {
    case 0:
    case 1:
        return;
    }
    _InGameScreens_pPlayCall = (State_803EA58C *)fn_801D2BB0(0x40, sizeof(State_803EA58C), 0, 0);
    memset(_InGameScreens_pPlayCall, 0, sizeof(State_803EA58C));
    if (PracticeIsActive() == 0 &&
        (GameModeTypeIsSpecial() != 0 || PlyrCtrlGetTeamPad(0) == 0xFF || PlyrCtrlGetTeamPad(1) == 0xFF || MiniGameGetType() == 3)) {
        _InGameScreens_pPlayCall->mUnknown4E = 4;
        if (GameModeTypeIsSpecial()) {
            if (InGamePlayCallGetDefault()) {
                _InGameScreens_pPlayCall->mUnknown4F = 1;
            } else {
                _InGameScreens_pPlayCall->mUnknown4F = 0;
            }
        } else if (PlyrCtrlGetTeamPad(0) != 0xFF) {
            _InGameScreens_pPlayCall->mUnknown4F = 1;
        } else {
            _InGameScreens_pPlayCall->mUnknown4F = 0;
        }
    } else {
        _InGameScreens_pPlayCall->mUnknown4E = 2;
        _InGameScreens_pPlayCall->mUnknown4F = 2;
    }
    _InGameScreens_pPlayCall->mpEntries[0] =
        (Entry_803EA58C *)fn_801D2BB0(0x40, _InGameScreens_pPlayCall->mUnknown4E * 2 * sizeof(Entry_803EA58C), 0, 0);
    _InGameScreens_pPlayCall->mpEntries[1] =
        (Entry_803EA58C *)fn_801D2BB0(0x40, _InGameScreens_pPlayCall->mUnknown4E * 2 * sizeof(Entry_803EA58C), 0, 0);
    _InGameScreens_pPlayCall->mpTexts[0] = (char **)fn_801D2BB0(0x40, _InGameScreens_pPlayCall->mUnknown4E * 2 * sizeof(char *), 0, 0);
    for (i = 0; i < _InGameScreens_pPlayCall->mUnknown4E * 2; i++) {
        _InGameScreens_pPlayCall->mpTexts[0][i] = (char *)fn_801D2BB0(0x40, 25, 0, 0);
    }
    _InGameScreens_pPlayCall->mpTexts[1] = (char **)fn_801D2BB0(0x40, _InGameScreens_pPlayCall->mUnknown4E * 2 * sizeof(char *), 0, 0);
    for (i = 0; i < _InGameScreens_pPlayCall->mUnknown4E * 2; i++) {
        _InGameScreens_pPlayCall->mpTexts[1][i] = (char *)fn_801D2BB0(0x40, 25, 0, 0);
    }
    _InGameScreens_pPlayCall->mUnknown46[0] = 5;
    _InGameScreens_pPlayCall->mUnknown46[1] = 5;
    _InGameScreens_pPlayCall->mUnknown48[0] = 5;
    _InGameScreens_pPlayCall->mUnknown48[1] = 5;
    _InGameScreens_pPlayCall->mUnknown8[0] = 0;
    _InGameScreens_pPlayCall->mUnknown8[1] = 0;
    _InGameScreens_pPlayArt = (State_803EA590 *)fn_801D2BB0(0x40, sizeof(State_803EA590), 0, 0);
    memset(_InGameScreens_pPlayArt, 0, sizeof(State_803EA590));
    _InGameScreens_pPlayArt->mUnknown1E = 0;
    _InGameScreens_pPlayArt->mpSlots[0] =
        (Slot_803EA590 *)fn_801D2BB0(0x40, _InGameScreens_pPlayCall->mUnknown4E * 2 * sizeof(Slot_803EA590), 0, 0);
    _InGameScreens_pPlayArt->mpSlots[1] =
        (Slot_803EA590 *)fn_801D2BB0(0x40, _InGameScreens_pPlayCall->mUnknown4E * 2 * sizeof(Slot_803EA590), 0, 0);
    _InGameScreens_pPlayLists = (Table_803EA594 *)fn_801D2BB0(0x40, sizeof(Table_803EA594), 0, 0);
    for (team = 0; team <= 1; team++) {
        for (index = 0; index <= 3; index++) {
            _InGameScreens_pPlayLists->mpUnknown20[team][index] = 0;
            _InGameScreens_pPlayLists->mpUnknown0[team][index] = 0;
            _InGameScreens_pPlayLists->mUnknown48[team][index] = 0;
            _InGameScreens_pPlayLists->mUnknown40[team][index] = 0;
        }
    }
    for (team = 0; team <= 1; team++) {
        for (index = 0; index <= 3; index++) {
            InGamePlayCallLoadList(team, index, 1);
            InGamePlayCallLoadList(team ^ 1, index, 0);
        }
    }
}


void InGamePlayCallDestroy(void)
{
    unsigned char i;
    unsigned char team;
    unsigned char index;

    _InGameScreens_bPlayClockStarted = 0;
    if (_InGameScreens_pPlayCall) {
        for (team = 0; team <= 1; team++) {
            for (index = 0; index <= 3; index++) {
                if (_InGameScreens_pPlayLists->mpUnknown20[team][index]) {
                    fn_801D2BD0(_InGameScreens_pPlayLists->mpUnknown20[team][index]);
                }
                if (_InGameScreens_pPlayLists->mpUnknown0[team][index]) {
                    fn_801D2BD0(_InGameScreens_pPlayLists->mpUnknown0[team][index]);
                }
            }
        }
        fn_801D2BD0(_InGameScreens_pPlayLists);
        _InGameScreens_pPlayLists = 0;
        fn_801D2BD0(_InGameScreens_pPlayArt->mpSlots[0]);
        fn_801D2BD0(_InGameScreens_pPlayArt->mpSlots[1]);
        fn_801D2BD0(_InGameScreens_pPlayArt);
        _InGameScreens_pPlayArt = 0;
        fn_801D2BD0(_InGameScreens_pPlayCall->mpEntries[0]);
        fn_801D2BD0(_InGameScreens_pPlayCall->mpEntries[1]);
        for (i = 0; i < _InGameScreens_pPlayCall->mUnknown4E * 2; i++) {
            fn_801D2BD0(_InGameScreens_pPlayCall->mpTexts[0][i]);
        }
        fn_801D2BD0(_InGameScreens_pPlayCall->mpTexts[0]);
        for (i = 0; i < _InGameScreens_pPlayCall->mUnknown4E * 2; i++) {
            fn_801D2BD0(_InGameScreens_pPlayCall->mpTexts[1][i]);
        }
        fn_801D2BD0(_InGameScreens_pPlayCall->mpTexts[1]);
        fn_801D2BD0(_InGameScreens_pPlayCall);
        _InGameScreens_pPlayCall = 0;
    }
}

int InGamePlayCallMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult)
{
    switch (id) {
    case 0x80000002:
        InGamePlayCallClose(pArgs[0].i, (int *)(pArgs[1].i + (*pArgs[1].pi + 1) * 4), pArgs[2].i, pArgs[3].i, pArgs[4].i,
                    (int *)(pArgs[5].i + (*pArgs[5].pi + 1) * 4), pArgs[6].i, pArgs[7].i);
        break;
    case 0x80000003:
        *pResult = InGamePlayCallChoose(pArgs[0].i, pArgs[1].i, (int *)(pArgs[2].i + (*pArgs[2].pi + 1) * 4));
        break;
    case 0x80000004:
        InGamePlayCallToggleFlip(pArgs[0].i);
        break;
    case 0x80000005:
        InGamePlayCallSetPage(pArgs[0].i, pArgs[1].i);
        break;
    case 0x80000001:
        InGamePlayCallOpen(pArgs[0].pi, (int *)(pArgs[1].i + (*pArgs[1].pi + 1) * 4), pArgs[2].pi, pArgs[3].pi,
                    pArgs[4].pi, pArgs[5].pi, pArgs[6].pi);
        break;
    case 0x80000008:
        *pResult = PracticeIsActive();
        break;
    case 0x80000006:
        InGamePlayCallSetMenu(pArgs[0].i, pArgs[1].i, pArgs[2].pi);
        break;
    case 0x80000007:
        InGamePlayCallGetSideInfo(pArgs[0].i, pArgs[1].pi, pArgs[2].pi, pArgs[3].pi, pArgs[4].pi,
                    (int *)(pArgs[5].i + (*pArgs[5].pi + 1) * 4));
        break;
    case 0x80000009:
        *pResult = InGamePlayCallGetDefault();
        break;
    case 0x8000000A:
        InGamePlayCallSetMode(pArgs[0].i, pArgs[1].i);
        break;
    default:
        return 0;
    }
    return 1;
}

int InGamePlayCallStreamSlots(void)
{
    int result = 0;

    if (_InGameScreens_pPlayArt) {
        for (unsigned char pass = 0; pass < 1; pass++) {
            unsigned char team = _InGameScreens_pPlayArt->mUnknown1E;
            unsigned char other = !team;
            if (_InGameScreens_pPlayArt->mUnknown1C[team]) {
                if (_InGameScreens_pPlayArt->mUnknown2[team] < _InGameScreens_pPlayCall->mUnknown4E * 2) {
                    result = 1;
                    InGamePlayCallShowSlot(team, _InGameScreens_pPlayArt->mUnknown0[team], _InGameScreens_pPlayArt->mUnknown2[team]);
                    _InGameScreens_pPlayArt->mUnknown2[team]++;
                }
            } else if (_InGameScreens_pPlayArt->mUnknown1C[other]) {
                if (_InGameScreens_pPlayArt->mUnknown2[other] < _InGameScreens_pPlayCall->mUnknown4E * 2) {
                    result = 1;
                    InGamePlayCallShowSlot(other, _InGameScreens_pPlayArt->mUnknown0[other], _InGameScreens_pPlayArt->mUnknown2[other]);
                    _InGameScreens_pPlayArt->mUnknown2[other]++;
                }
            }
            _InGameScreens_pPlayArt->mUnknown1E = !_InGameScreens_pPlayArt->mUnknown1E;
        }
    }
    return result;
}

void InGameFindPlayName(char *pDest, int size, int number, int flag)
{
    PlayBookFormation_t object;
    PlayBookPlay_t record;
    char text[3];
    int handle;
    int found = 0;
    int kind = flag ? 1 : 11;
    int tag = flag ? 0x31544250 : 0x31444250;

    PlayBookDbLoadFormation(tag, kind, 0, &object);
    for (unsigned char index = 0; index <= 3; index++) {
        unsigned int j = 0;
        TDbCompilePerformOp(0, "use \x8c select 'TSBP' into \x85 from 'TSBP' where '_dro' = \x85 and 'MFBP' = \x85\n", tag,
                    &handle, index + 1, object.mUnknown0);
        unsigned short count = PlayBookDbCountPlays(tag, handle);
        sprintf(text, "%02d", number);
        for (; j < count; j++) {
            PlayBookDbLoadPlay(tag, handle, j, &record);
            if (strncmp(record.mUnknown1F0, text, 2) == 0) {
                found = 1;
                break;
            }
        }
        if (found) {
            break;
        }
    }
    if (found) {
        strnzcpy(pDest, record.mUnknown1F3, size);
    } else {
        strnzcpy(pDest, "Unknown Play", size);
    }
}

void InGamePlayCallClearSaved(void)
{
    if (_InGameScreens_pPlayCall) {
        _InGameScreens_pPlayCall->mUnknown50 = 0;
    }
}

void InGamePlayCallSetMode(int a, int b)
{
    if (b == 7) {
        ScrmSetConversionKind(1);
    } else {
        ScrmSetConversionKind(2);
    }
}

int InGamePauseGetModeFlags(int *pA, int *pB)
{
    int mode = MiniGameGetType();
    int active = 1;

    if (mode == 15) {
        active = 0;
    }
    if (!active || mode == 5 || mode == 4 || mode == 3) {
        *pA = 1;
    } else {
        *pA = 0;
    }
    if (!active || mode == 5 || mode == 4 || mode == 3 || mode == 2) {
        *pB = 1;
    } else {
        *pB = 0;
    }
    return active;
}


void InGamePauseGetRules(int *pCount, char *pTitle, int titleSize, char *pLine1, int size1, char *pLine2, int size2,
                 char *pLine3, int size3, char *pLine4, int size4, char *pLine5, int size5, char *pLine6, int size6,
                 char *pLine7, int size7, char *pLine8, int size8)
{
    switch (MiniGameGetType()) {
    case 4:
        strnzcpy(pTitle, "4 on 4", titleSize);
        strnzcpy(pLine1, "- Ball starts on the 5 yard line", size1);
        strnzcpy(pLine2, "- First down at midfield", size2);
        strnzcpy(pLine3, "- Turnovers are worth 3 points", size3);
        strnzcpy(pLine4, "- Play ends after a turnover", size4);
        strnzcpy(pLine5, "- QB must pass within 5 seconds", size5);
        strnzcpy(pLine6, "- QB cannot run with the ball", size6);
        *pCount = 6;
        break;
    case 3:
        strnzcpy(pTitle, "2 Minute Challenge", titleSize);
        strnzcpy(pLine1, "- Using only passing plays, score as many times as you can in two minutes", size1);
        strnzcpy(pLine2, "", size2);
        strnzcpy(pLine3,
                    "- Interceptions, fumble recoveries and safeties by the defense will cause you to lose points",
                    size3);
        *pCount = 3;
        break;
    case 0:
        strnzcpy(pTitle, "Crush the Carrier", titleSize);
        strnzcpy(pLine1, "- Score more points than your opponents to win the game", size1);
        strnzcpy(pLine2, "- You'll earn the most points by Stylin' and holding onto the ball", size2);
        strnzcpy(pLine3, "- Keep in mind that tackles are worth big points too", size3);
        *pCount = 3;
        break;
    case 5:
        strnzcpy(pTitle, "Quick Strike", titleSize);
        strnzcpy(pLine1, "- Each team puts the ball in play from their opponent's end of the field", size1);
        strnzcpy(pLine2, "", size2);
        strnzcpy(pLine3, "- Each team retains the ball until they score or run out of downs", size3);
        strnzcpy(pLine4, "- The game continues until the tie is broken", size4);
        *pCount = 4;
        break;
    case 1:
        strnzcpy(pTitle, "Jump Ball Battle", titleSize);
        strnzcpy(pLine1, "- Catch as many passes as possible", size1);
        strnzcpy(pLine2, "- The NFL STREET ball is worth double points", size2);
        *pCount = 2;
        break;
    case 2:
        strnzcpy(pTitle, "Open Field Showdown", titleSize);
        strnzcpy(pLine1, "- Score against your opponent in an open field situation", size1);
        strnzcpy(pLine2, "- Try to prevent your opponent from scoring in the very same situation", size2);
        *pCount = 2;
        break;
    }
}


void InGamePauseOpen(char *pText, int size, int *pActive, int *pSide)
{
    _InGameScreens_bQuitChosen = 0;
    _InGameScreens_bRestartChosen = 0;
    _InGameScreens_bForfeitChosen = 0;
    int pad = PauseGetValue();
    int value = 0;
    UISProcessHint(gUISMainInfo, 0x8000000E, 1, &value);
    if (pad != -1) {
        sprintf(pText, "Pause - Controller Socket %d", ConGetChannelInfo(pad, 0) + 1);
        int active = 1;
        if (PlyrCtrlGetPadTeam(pad) == 0) {
            active = 0;
        }
        *pActive = active;
        if (active == 0) {
            if (ScrmGetOffenseTeam()) {
                *pSide = 0;
            } else {
                *pSide = 1;
            }
        } else {
            if (ScrmGetOffenseTeam() == 0) {
                *pSide = 0;
            } else {
                *pSide = 1;
            }
        }
    } else {
        sprintf(pText, "Pause");
    }
}

void InGamePauseClose(void)
{
    PauseRequestClose();
    if (_InGameScreens_bQuitChosen) {
        if (GameModeTypeGet() == 6) {
            ChallengeRecordResult(1, 7);
        }
        PlyrNameTagEnable(0);
        FieldLinesEnable(0);
        InGameStop();
    } else {
        AudmonEventPostArgs(0x72, 0, PauseGetQuitFlag(), 0, 0);
        if (PauseGetSavedMode() != 5) {
            int value = 1;
            UISProcessHint(gUISMainInfo, 0x8000000E, 1, &value);
        }
        if (GameModeTypeGet() == 6 && GamePlayGetMode() == 2) {
            ChallengeSendGoalList(1);
        }
    }
}

void InGamePauseIgnore(void)
{
}

void InGamePauseQuit(void)
{
    _InGameScreens_bQuitChosen = 1;
    PassIconsHide();
    PassIconsClearReplayFlag();
    AudmonEventPost(0x72, 0);
    SndgMusicFadeOut(250, 0);
}

void InGamePauseRestart(void)
{
    _InGameScreens_bRestartChosen = 1;
    GameClockStopTimer(4);
    GameClockSetTimer(4, 0);
    GameTipClose();
    PauseSetSavedRumble(0);
    PauseBlock();
}

int InGamePauseGetOption(int a)
{
    return 0;
}

void InGamePauseGetChallengeGoals(int *pCount, MenuText_t *pName, MenuText_t *pText0, MenuText_t *pText1,
                 MenuText_t *pText2, MenuText_t *pText3, int *pResults, MenuArg_t team)
{
    MenuText_t *pTeam = team.pParams;
    Challenge_t *pRecord = ChalGetCurrent();
    MenuText_t *texts[4] = {pText0, pText1, pText2, pText3};
    int results[4];
    char names[4][64];

    strncpy(pName->mpText, pRecord->mUnknownCB, pName->mLength);
    strncpy(pTeam->mpText, pRecord->mUnknown1, pTeam->mLength);
    *pCount = ChallengeGetGoalTexts(results, names);
    for (unsigned char i = 0; i <= 3; i++) {
        strnzcpy(texts[i]->mpText, names[i], texts[i]->mLength);
        pResults[i] = results[i];
    }
    ChallengeSendGoalList(0);
}

void InGamePauseForfeit(int a)
{
    _InGameScreens_bForfeitChosen = 1;
    ScrmAwardWin(a);
}

unsigned char InGamePauseIsRestart(void)
{
    return _InGameScreens_bRestartChosen;
}

unsigned char InGamePauseIsForfeit(void)
{
    return _InGameScreens_bForfeitChosen;
}

void InGamePauseClearRestart(void)
{
    _InGameScreens_bRestartChosen = 0;
}

void InGamePauseClearForfeit(void)
{
    _InGameScreens_bForfeitChosen = 0;
}

int InGamePauseIsLocked(void)
{
    return 0;
}


int InGamePauseMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult)
{
    switch (id) {
    case 0x80000001:
        InGamePauseOpen(pArgs[0].pParams->mpText, pArgs[0].pParams->mLength, pArgs[1].pi, pArgs[2].pi);
        break;
    case 0x80000002:
        InGamePauseClose();
        break;
    case 0x80000003:
        InGamePauseIgnore();
        break;
    case 0x80000004:
        InGamePauseQuit();
        break;
    case 0x80000008:
        InGamePauseRestart();
        break;
    case 0x80000009:
        InGamePauseForfeit(1);
        break;
    case 0x80000015:
        PauseNullHook(1);
        DepthChartSave();
        break;
    case 0x8000000A:
        DepthChartGetSideNames(pArgs[0].i, pArgs[1].i, (int *)(pArgs[2].i + (*pArgs[2].pi + 1) * 4));
        break;
    case 0x8000000B:
        DepthChartCyclePending(pArgs[0].i, pArgs[1].i, pArgs[2].i, pArgs[3].i, pArgs[4].pParams->mpText,
                    pArgs[4].pParams->mLength);
        break;
    case 0x8000000C:
        DepthChartLoad(0);
        DepthChartRevertSide(pArgs[0].i);
        break;
    case 0x80000012:
        *pResult = InGamePauseGetOption(pArgs[0].i);
        break;
    case 0x8000000E:
        *pResult = 1;
        break;
    case 0x8000000F:
    case 0x80000010:
        break;
    case 0x80000011:
        *pResult = -1;
        break;
    case 0x80000014:
        *pResult = ChallengeIsActive();
        break;
    case 0x80000005:
        InGamePauseGetChallengeGoals(pArgs[0].pi, pArgs[1].pParams, pArgs[2].pParams, pArgs[3].pParams, pArgs[4].pParams,
                    pArgs[5].pParams, (int *)(pArgs[6].i + (*pArgs[6].pi + 1) * 4), pArgs[7]);
        break;
    case 0x8000000D:
    case 0x80000016:
        *pResult = 0;
        break;
    case 0x80000017:
        *pResult = InGamePauseGetModeFlags(pArgs[0].pi, pArgs[1].pi);
        break;
    case 0x80000018:
        InGamePauseGetRules(pArgs[0].pi, pArgs[1].pParams->mpText, pArgs[1].pParams->mLength, pArgs[2].pParams->mpText,
                    pArgs[2].pParams->mLength, pArgs[3].pParams->mpText, pArgs[3].pParams->mLength,
                    pArgs[4].pParams->mpText, pArgs[4].pParams->mLength, pArgs[5].pParams->mpText,
                    pArgs[5].pParams->mLength, pArgs[6].pParams->mpText, pArgs[6].pParams->mLength,
                    pArgs[7].pParams->mpText, pArgs[7].pParams->mLength, pArgs[8].pParams->mpText,
                    pArgs[8].pParams->mLength, pArgs[9].pParams->mpText, pArgs[9].pParams->mLength);
        break;
    case 0x80000019:
        PauseSetAltAction(1);
        break;
    case 0x8000001A: {
        int mode = GamePlayGetMode();
        if (mode == 2 || mode == 4 || mode == 5) {
            PauseSetQuitFlag(1);
        }
        break;
    }
    case 0x8000001B:
        if (GamePlayGetMode() == 4) {
            ReplayHandleCommand(gpReplay, 3, 0);
        } else {
            *pResult = ReplayIsHalted(gpReplay);
        }
        break;
    case 0x8000001C:
        *pResult = TutorialIsActive();
        break;
    case 0x147:
        *pResult = DepthChartScreenIsSideShown(pArgs[0].i);
        break;
    case 0x149:
        DepthChartScreenGetSideName(pArgs[0].i, pArgs[1].i, pArgs[2].pParams->mpText, pArgs[2].pParams->mLength);
        *pArgs[3].pi = ScrmGetActivePlayerCount(pArgs[0].i ? ScrmGetOffenseTeam() : ScrmGetDefenseTeam());
        break;
    case 0x14A: {
        int *pList = (int *)(pArgs[1].i + (*pArgs[1].pi + 1) * 4);
        DepthChartScreenGetSpot(pArgs[0].i, pArgs[4].i, pArgs[3].i, pList, pList + 1, pArgs[2].pParams->mpText,
                    pArgs[2].pParams->mLength);
        break;
    }
    default:
        return 0;
    }
    return 1;
}


int InGameOptionsMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult)
{
    switch (id) {
    case 0x80000001:
        OptAudioHandleMessage(0x80000001, 0, 0, 0);
        OptionsScreenMsg(0x80000001, 0, 0, 0);
        break;
    case 0x80000002:
        OptionsScreenMsg(0x80000002, 0, 0, 0);
        OptAudioHandleMessage(0x80000002, 0, 0, 0);
        break;
    case 0x80000005:
        OptAudioHandleMessage(0x80000003, pArgs, unused, pResult);
        OptionsScreenMsg(0x80000005, pArgs, unused, pResult);
        break;
    case 0x80000006:
        OptionsScreenMsg(0x80000003, pArgs, unused, pResult);
        break;
    case 0x80000007:
        OptionsScreenMsg(0x80000004, pArgs, unused, pResult);
        break;
    default:
        return 0;
    }
    return 1;
}

int InGameScreensDispatch(int group, unsigned int id, MenuArg_t *pArgs, int unused, int *pResult)
{
    switch (group) {
    case 2:
        return InGamePlayCallMsg(id, pArgs, unused, pResult);
    case 0:
        return InGamePauseMsg(id, pArgs, unused, pResult);
    case 3:
        return InGameHudMsg(id, pArgs, unused, pResult);
    case 0x10:
        return InGameClockMsg(id, pArgs, unused, pResult);
    case 5:
        return InGameScoreMsg(id, pArgs, unused, pResult);
    case 6:
        return GameStatsMsg(id, (GameStatsArgs_t *)pArgs, unused, pResult);
    case 7:
        return InGameEndGameMsg(id, pArgs, unused, pResult);
    case 0xA:
        return InGameRewardMsg(id, pArgs, unused, pResult);
    case 8:
        return InGameVenueMsg(id, pArgs, unused, pResult);
    case 0xB:
        return InGameOptionsMsg(id, pArgs, unused, pResult);
    case 0xF:
        return InGameResetMsg(id, pArgs, unused, pResult);
    case 0x13:
        return InGameJumpBallMsg(id, pArgs, unused, pResult);
    case 0x14:
        return InGamePlayerStatsMsg(id, pArgs, unused, pResult);
    case 0x12:
        return InGameTimedStatsMsg(id, pArgs, unused, pResult);
    case 0x11:
        return InGameOffenseTotalsMsg(id, pArgs, unused, pResult);
    case 0x18:
        return InGameDefenseTotalsMsg(id, pArgs, unused, pResult);
    case 0x19:
        return InGameScoringSummaryMsg(id, pArgs, unused, pResult);
    case 0x16:
        return InGameLegendUnlockMsg(id, pArgs, unused, pResult);
    case 9:
        return InGameOverlayMsg(9, id, pArgs, unused, pResult);
    case 0xC:
        return InGameOverlayMsg(0xC, id, pArgs, unused, pResult);
    case 0x17:
        return InGameOverlayMsg(0x17, id, pArgs, unused, pResult);
    }
    return 0;
}


int InGameGetScoreInfo(int *pId1, int *pId0, char *pName1, int size1, char *pName0, int size0,
                int *pValue1, int *pValue0)
{
    int ok = 1;
    char name1[17];
    char name0[17];
    int id0 = GameInfoGetTeamId(0);
    int id1 = GameInfoGetTeamId(1);

    GameTextGetTeamDisplayName(id1, name1, 16);
    GameTextGetTeamDisplayName(id0, name0, 16);
    name1[16] = 0;
    name0[16] = 0;
    if (GameOptionsGet(14) == 1) {
        ok = 0;
    }
    int value0 = ScrmGetRuleScore(0);
    int value1 = ScrmGetRuleScore(1);
    *pId1 = id1;
    *pId0 = id0;
    *pValue1 = value1;
    *pValue0 = value0;
    strncpy(pName1, name1, size1);
    strncpy(pName0, name0, size0);
    return ok;
}

int InGameScoreMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult)
{
    if (id == 0x80000001) {
        *pResult = InGameGetScoreInfo(pArgs[0].pi, pArgs[1].pi, pArgs[2].pParams->mpText, pArgs[2].pParams->mLength,
                               pArgs[3].pParams->mpText, pArgs[3].pParams->mLength, pArgs[4].pi, pArgs[5].pi);
        return 1;
    }
    return 0;
}

void InGameGetPadOrder(int *pList)
{
    unsigned int i;
    int high = 3;
    int low = 0;

    for (i = 0; i < 4; i++) {
        pList[i] = -1;
    }
    for (i = 0; i <= 3; i++) {
        int id = GameTextFindPlayerPad(i);
        if (id != -1) {
            unsigned int side = PlyrCtrlGetPadTeam(id);
            if ((unsigned int)MiniGameGetType() > 1) {
                if (side == 1) {
                    pList[low++] = i;
                } else if (side == 0) {
                    pList[high--] = i;
                }
            } else if (side <= 1) {
                pList[i] = i;
            }
        }
    }
}


struct Stats_8005A7EC {
    float mUnknown0;
    int mUnknown4;
    int mStats[12];
    float mValues[11];
    int mIndices[11];
};
struct Weight_8005A8D0 {int mTag;int mColumn;float mWeight;};
struct Category_8005AB04 {char mName[20];unsigned char mEnabled;unsigned int mCount;int mIndices[2];};
Object_8008044C _InGameScreens_LeaderCursor;
static Stats_8005A7EC _InGameScreens_aLeaderStats[2];
static const Weight_8005A8D0 _InGameScreens_aLeaderStatWeights[12] = {
    {0x464F4750, 0x64746167, 6.0f}, {0x464F4750, 0x64747567, 6.0f}, {0x464F4750, 0x64746367, 6.0f},
    {0x464F4750, 0x6E696167, 0.0f}, {0x464F4750, 0x75667567, 0.0f}, {0x45444750, 0x6E697367, 6.0f},
    {0x45444750, 0x66666C67, 3.0f}, {0x45444750, 0x72666C67, 3.0f}, {0x45444750, 0x6B736C67, 3.0f},
    {0x45444750, 0x61746467, 1.0f}, {0x45444750, 0x74697367, 6.0f}, {0x45444750, 0x74666C67, 6.0f},
};
static const Category_8005AB04 _InGameScreens_aLeaderCategories[11] = {
    {"Tackles", 1, 1, {9, 13}},
    {"Rushing TDs", 1, 1, {1, 13}},
    {"Receiving TDs", 1, 1, {2, 13}},
    {"Forced Fumbles", 1, 1, {6, 13}},
    {"Interceptions", 1, 1, {5, 13}},
    {"Fumble Recoveries", 0, 1, {7, 13}},
    {"Sacks", 1, 1, {8, 13}},
    {"Defensive TDs", 1, 2, {10, 11}},
    {"Passing TDs", 1, 1, {0, 13}},
    {"Thrown INTs", 0, 1, {3, 13}},
    {"Fumbles", 0, 1, {4, 13}},
};
extern int _InGameScreens_aHudOffsets[4];
extern const char *_InGameScreens_apRewardFormats[9];
extern const float lbl_803ED6A4,lbl_803ED6A8;
void GamebreakerCheckEarned(void);
void PlyrCtrlCountTeamPads(int side);
int GameTextGetHomeTeam(void);
int GameTextGetAwayTeam(void);
int ScrmGetTeamScore(int team);
int GamebreakerIsActive(int team);
int GamebreakerIsDisabled(void);
void HudSetGameBreakerHalf(int team,int mode);
int TurboGetSlotPad(int team,unsigned char index);
float TurboGetMeterFraction(int team, int index);
int ScrmIsTimed(void);
unsigned int GameClockGetTimerTicks(int key);
int GameClockGetTimerRate(int key);
PlayBookPlay_t *PlayBookGetAudiblePlay(int team,int index);
int HotRtFindReceiver(void);
int ScrmAllowsPrediction(void);
int HotRtIsCalled(int team);
int InGameIsDemo(void);
Object_80039F5C *PlyrFindById(int id);
int PlayerDbFindNextPicked(Object_8008044C *pObject,int a,int b,int *pResult,int *pPosition);
void PlayerDbGetFirstName(Object_8008044C *pObject,char *pText,int size);
void ScrmSetOffenseTeam(int enabled);
void ScrmSetSnapOffense(int enabled);
void GameRestartClearFlag(void);
int ChallengeIsPairingGame(void);
int ChallengeEvaluateGoals(void);
int ScrmGetWinner(void);
void *DbUserGetCurrent(void);
void *UserProfileFindIndex(void *p);
int GauntletScreenGetSelection(void);
void GauntletMarkTeamBeaten(void *p,int id);
void GauntletAdvance(void *p);
int GauntletIsTeamBeaten(void *p,int id);
int GauntletGetTeamsLeft(void *p);
int StadiumGetVenue(void);
void EnvSelect(int id);
void EnvGetUIName(char *pText,int size);
void EnvGetEVLO(char *pText,int size);
void EnvRelease(void);
void TeamDbOpenQuery(DbCursor *pObject,TeamQuery *pQuery);
int TeamDbSeekTmur(DbCursor *pObject,int id,int *pResult);
int TeamDbGetId(DbCursor *pObject);
void ChalFormatGearReward(char *pText,int size,int id);
void ChalSetDevPoints(int value);
int ChalGetDevPoints(void);
int ChalGetGearReward(int id);
void GearUnlock(int key);
void PlaybookUnlockPlay(int a,int value);
int GameInfoGetTeamToid(int team);
void TeamFilterSet(void);
void LogoUnlock(int value);
void GearDbUpgradeItem(int value);
int ChalHasMedalGoal(Challenge_t *pRecord);
int ChallengeBonusGet(void);
void ChalCloseCursors(void);

void InGameHudOpen(int *pList, int *pValues, MenuArg_t *pNames, int *pScores, int *pZero, int *pModes, int *pState, int *pFlags, int *pEnabled, int *pLast);
void InGameGetPadRatings(float *pValues);
void InGameGetHudOffsets(int *pA, int *pB, int *pC, int *pD);
void InGameFormatClock(char *pText, int *pRed, int *pGreen, int *pBlue);
void InGameGetAudibles(unsigned int team, int *pEnabled, MenuText_t **pNames, int *pMode, MenuText_t **ppText);
int InGameHudMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameClockMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult);
int InGameQueryStat(int tag, int column, int id);
void InGameLeaderSortCategories(int team);
int InGameLeaderFind(int team);
Object_80039F5C *InGameLeaderGetPlayer(int team);
void InGameLeaderScore(int team);
void InGameLeaderGetCategories(int team, MenuArg_t *pNames, int *pValues);
void InGameLeaderGetName(int team,int *pId,char *pFirst,int firstSize,char *pLast,int lastSize);
void InGameLeaderOpen(int team);
void InGameLeaderClose(void);
void InGameLeaderGetInfo(int team,int *pId,char *pFirst,int firstSize,char *pLast,int lastSize,MenuArg_t *pNames,int *pValues);
void InGameEndGameApplyChoice(int index);
void InGameEndGameGetChoices(int *pEnabled,int *pCount,MenuText_t *pFirst,MenuText_t *pSecond,int *pAllowed);
void InGameEndGameGauntletResult(int *pResult,int *pId,MenuText_t *pText);
int InGameEndGameMsg(unsigned int id,MenuArg_t *pArgs,int unused,int *pResult);
void InGameGetVenueInfo(char *pFirst,int firstSize,char *pLast,int lastSize,int *pValue,char *pLabel,int labelSize,int *pResult);
int InGameVenueMsg(unsigned int id,MenuArg_t *pArgs,int unused,int *pResult);
void InGameRewardGetTeamCount(int *pResult);
void InGameRewardFormatLogo(char *pText,int size,int id);
void InGameRewardFormatPlay(char *pText,int size,int id,int defensive);
int InGameRewardFormat(char *pText,int size,int kind,int value);
void InGameRewardGrant(int kind,int value);
int InGameRewardGrantAll(MenuText_t **pText);
void InGameRewardGetTexts(int *pResult,MenuText_t **pNames);

void InGameHudOpen(int *pList, int *pValues, MenuArg_t *pNames, int *pScores, int *pZero, int *pModes, int *pState, int *pFlags, int *pEnabled, int *pLast)
{
    if (ChallengeIsActive()) {
        if (ChalGetCurrent()->mUnknown1C3) { StyleTrackerSetMeterFraction(0, lbl_803ED6A4, 0); GamebreakerCheckEarned(); }
        if (ChalGetCurrent()->mUnknown1C2) { StyleTrackerSetMeterFraction(1, lbl_803ED6A4, 0); GamebreakerCheckEarned(); }
    }
    PlyrCtrlCountTeamPads(0); PlyrCtrlCountTeamPads(1);
    InGameGetPadOrder(pList);
    pValues[0] = GameTextGetHomeTeam(); pValues[1] = GameTextGetAwayTeam();
    if (GameOptionsGet(14) != 1) {
        {MenuText_t *pText = ((MenuText_t **)pNames[0].pi)[*pNames[0].pi + 1];
        snprintf(pText->mpText, pText->mLength + 1, "%d", ScrmGetTeamScore(0));}
        {MenuText_t *pText = ((MenuText_t **)pNames[0].pi)[*pNames[0].pi + 2];
        snprintf(pText->mpText, pText->mLength + 1, "%d", ScrmGetTeamScore(1));}
    } else {
        strcpy(((MenuText_t **)pNames[0].pi)[*pNames[0].pi + 1]->mpText, "");
        strcpy(((MenuText_t **)pNames[0].pi)[*pNames[0].pi + 2]->mpText, "");
    }
    pScores[0] = StyleTrackerGetTotal(0); pScores[1] = StyleTrackerGetTotal(1);
    pZero[0] = 0; pZero[1] = 0; pModes[0] = 0; pModes[1] = 0;
    *pState = ScrmGetDown();
    pFlags[0] = GamebreakerIsActive(0); pFlags[1] = GamebreakerIsActive(1);
    *pEnabled = GamebreakerIsDisabled() == 0;
    if (*pEnabled == 1) {
        for (int i = 0; i < 2; i++) {
            if (StyleTrackerGetMeterFraction(i) >= lbl_803ED6A8) pModes[i] = 2;
            else if (StyleTrackerGetMeterFraction(i) >= lbl_803ED6A4) pModes[i] = 1;
            else pModes[i] = 0;
            HudSetGameBreakerLevel((unsigned char)i, (unsigned char)pModes[i]);
            if (StyleTrackerGetMeterFraction(i) >= lbl_803ED6A4) HudSetGameBreakerHalf((unsigned char)i, 2);
            else HudSetGameBreakerHalf((unsigned char)i, 1);
        }
    }
    pLast[0] = 0; pLast[1] = 0;
}

void InGameGetPadRatings(float *pValues)
{
    int lo = 0, hi = 3;
    unsigned int i;
    for (i = 0; i < 4; i++) pValues[i] = 1.0f;
    for (i = 0; i < 4; i++) {
        int id = GameTextFindPlayerPad(i);
        if (id != -1) {
            int team = PlyrCtrlGetPadTeam(id);
            if (team != 255) {
                if ((unsigned int)MiniGameGetType() > 1) {
                    if (team == 1) {pValues[lo] = TurboGetMeterFraction(1, lo); lo++;}
                    else if (team == 0) {pValues[hi] = TurboGetMeterFraction(0, 3 - hi); hi--;}
                } else {
                    for (unsigned char j = 0; j < 4; j++) {
                        if (TurboGetSlotPad(team, j) == id) {pValues[i] = TurboGetMeterFraction(team, j); break;}
                    }
                }
            }
        }
    }
}

void InGameGetHudOffsets(int *pA, int *pB, int *pC, int *pD)
{
    *pA = _InGameScreens_aHudOffsets[0]; *pB = _InGameScreens_aHudOffsets[1]; *pC = _InGameScreens_aHudOffsets[2]; *pD = _InGameScreens_aHudOffsets[3];
}

void InGameFormatClock(char *pText, int *pRed, int *pGreen, int *pBlue)
{
    int key;
    int mode = MiniGameGetType();
    if (mode == 2 || mode == 4) key = 5;
    else { key = 4; if (ScrmIsTimed()) key = 1; }
    unsigned int time = GameClockGetTimerValue(key);
    unsigned int elapsed = GameClockGetTimerTicks(key);
    int duration = GameClockGetTimerRate(key);
    float fraction = (float)elapsed / (float)duration;
    if (!(1.0f - fraction > 0.0000001f)) fraction = 1.0f;
    unsigned short remainder = (unsigned int)(fraction * 1000.0f) % 1000;
    unsigned short minutes = time / 60;
    unsigned short seconds = time % 60;
    if (minutes == 0 && seconds == 0) remainder = 0;
    if (remainder) {
        if (seconds) seconds--;
        else {minutes--; seconds = 59;}
    }
    sprintf(pText, "%d:%02d.%01d", minutes, seconds, remainder / 100);
    if (pRed && pGreen && pBlue) {
        if (minutes == 0 && (seconds <= 9 || (seconds == 10 && remainder == 0))) {
            *pRed = 200; *pGreen = 0; *pBlue = 0;
        } else {*pRed = 255; *pGreen = 255; *pBlue = 255;}
    }
}

void InGameGetAudibles(unsigned int team, int *pEnabled, MenuText_t **pNames, int *pMode, MenuText_t **ppText)
{
    MenuText_t *pText = *ppText;
    for (unsigned int i = 0; i < 4; i++) {
        int mode = MiniGameGetType();
        pEnabled[i] = mode != 2 || i < 2;
        if (pEnabled[i] == 1) {
            PlayBookPlay_t *pRecord = PlayBookGetAudiblePlay((unsigned char)team, i);
            strncpy(pNames[i]->mpText, pRecord->mUnknown1F3, pNames[i]->mLength);
        }
    }
    if ((unsigned int)ScrmGetOffenseTeam() == team) {
        *pMode = HotRtFindReceiver() != 0;
        if (*pMode == 1) strncpy(pText->mpText, "Max Protect", pText->mLength);
    } else {
        *pMode = ScrmAllowsPrediction();
        strncpy(pText->mpText, "Prediction", pText->mLength);
    }
}

int InGameHudMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult)
{
    switch (id) {
    case 0x80000001:
        InGameHudOpen((int *)(pArgs[0].i + (*pArgs[0].pi + 1) * 4), (int *)(pArgs[1].i + (*pArgs[1].pi + 1) * 4), &pArgs[2],
                   (int *)(pArgs[3].i + (*pArgs[3].pi + 1) * 4), (int *)(pArgs[4].i + (*pArgs[4].pi + 1) * 4),
                   (int *)(pArgs[5].i + (*pArgs[5].pi + 1) * 4), pArgs[6].pi,
                   (int *)(pArgs[7].i + (*pArgs[7].pi + 1) * 4), pArgs[8].pi,
                   (int *)(pArgs[9].i + (*pArgs[9].pi + 1) * 4));
        break;
    case 0x80000008:
        ((int *)(pArgs[0].i + (*pArgs[0].pi + 1) * 4))[0] = HotRtIsCalled(0);
        ((int *)(pArgs[0].i + (*pArgs[0].pi + 1) * 4))[1] = HotRtIsCalled(1);
        if (InGameIsDemo()) *pArgs[1].pi = 1; else *pArgs[1].pi = 0;
        ((int *)(pArgs[2].i + (*pArgs[2].pi + 1) * 4))[0] = 0;
        ((int *)(pArgs[2].i + (*pArgs[2].pi + 1) * 4))[1] = 0;
        ((float *)(pArgs[3].i + (*pArgs[3].pi + 1) * 4))[0] = 0.0f;
        ((float *)(pArgs[3].i + (*pArgs[3].pi + 1) * 4))[1] = 0.0f;
        ((float *)(pArgs[4].i + (*pArgs[4].pi + 1) * 4))[0] = 0.0f;
        ((float *)(pArgs[4].i + (*pArgs[4].pi + 1) * 4))[1] = 0.0f;
        ((int *)(pArgs[5].i + (*pArgs[5].pi + 1) * 4))[0] = 0;
        ((int *)(pArgs[5].i + (*pArgs[5].pi + 1) * 4))[1] = 0;
        break;
    case 0x80000002: InGameGetPadRatings((float *)(pArgs[0].i + (*pArgs[0].pi + 1) * 4)); break;
    case 0x80000005: InGameGetHudOffsets(pArgs[0].pi,pArgs[1].pi,pArgs[2].pi,pArgs[3].pi); break;
    case 0x80000007:
        if (ChallengeIsActive()) *pResult = ChalGetCurrent()->mUnknown1A4;
        else {int mode = MiniGameGetType(); if (mode == 2 || mode == 4) *pResult = 1; else *pResult = ScrmIsTimed();}
        break;
    case 0x80000006: InGameFormatClock(pArgs[0].pParams->mpText,0,0,0); break;
    case 0x80000009:
        {MenuText_t *pText = pArgs[4].pParams;
        InGameGetAudibles(pArgs[0].i, (int *)(pArgs[1].i + (*pArgs[1].pi + 1) * 4),
                   (MenuText_t **)(pArgs[2].i + (*pArgs[2].pi + 1) * 4), pArgs[3].pi, &pText);}
        break;
    case 0x80000003: InGameGetPadOrder((int *)(pArgs[0].i + (*pArgs[0].pi + 1) * 4)); break;
    default: return 0;
    }
    return 1;
}

int InGameClockMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult)
{
    switch(id) {
    case 0x80000001: break;
    case 0x80000003: InGameGetPadOrder((int *)(pArgs[0].i + (*pArgs[0].pi + 1) * 4)); break;
    case 0x80000005: InGameGetPadRatings((float *)(pArgs[0].i + (*pArgs[0].pi + 1) * 4)); break;
    case 0x80000002: {int mode=MiniGameGetType(); if(mode==2||mode==4) *pResult=1; else *pResult=ScrmIsTimed();} break;
    case 0x80000004: InGameFormatClock(pArgs[0].pParams->mpText,pArgs[1].pi,pArgs[2].pi,pArgs[3].pi); break;
    case 0x80000006: {MenuText_t *pText=pArgs[4].pParams;
        InGameGetAudibles(pArgs[0].i,(int *)(pArgs[1].i+(*pArgs[1].pi+1)*4),
                   (MenuText_t **)(pArgs[2].i+(*pArgs[2].pi+1)*4),pArgs[3].pi,&pText);} break;
    default:return 0;
    }
    return 1;
}

int InGameQueryStat(int tag, int column, int id)
{
    int value;
    if (TDbCompilePerformOp(0,"select \x8c into \x82 from \x8c where 'DIGP' = \x82\n",column,&value,tag,id)) value=0;
    return value;
}

void InGameLeaderSortCategories(int team)
{
    int swapped;
    do {
        swapped=0;
        for (int i=0;i<10;i++) {
            if (!(_InGameScreens_aLeaderStats[team].mValues[i]>=_InGameScreens_aLeaderStats[team].mValues[i+1])) {
                float value=_InGameScreens_aLeaderStats[team].mValues[i];
                _InGameScreens_aLeaderStats[team].mValues[i]=_InGameScreens_aLeaderStats[team].mValues[i+1];
                _InGameScreens_aLeaderStats[team].mValues[i+1]=value;
                int index=_InGameScreens_aLeaderStats[team].mIndices[i];
                _InGameScreens_aLeaderStats[team].mIndices[i]=_InGameScreens_aLeaderStats[team].mIndices[i+1];
                _InGameScreens_aLeaderStats[team].mIndices[i+1]=index;
                swapped=1;
            }
        }
    } while(swapped==1);
}

int InGameLeaderFind(int team)
{
    InGameLeaderOpen(team); InGameLeaderScore(team); InGameLeaderClose();
    return _InGameScreens_aLeaderStats[team].mUnknown4;
}
Object_80039F5C *InGameLeaderGetPlayer(int team)
{
    return PlyrFindById(InGameLeaderFind(team));
}

void InGameLeaderScore(int team)
{
    int row;
    float scores[11];
    int values[12];
    if (PlayerDbFindNextPicked(&_InGameScreens_LeaderCursor,0,team,&row,0)) {
        do {
            for (int i=0;i<12;i++) values[i]=InGameQueryStat(_InGameScreens_aLeaderStatWeights[i].mTag,_InGameScreens_aLeaderStatWeights[i].mColumn,row);
            float sum=0.0f;
            for (int i=0;i<11;i++) {
                float value=0.0f;
                for (unsigned int j=0;j<_InGameScreens_aLeaderCategories[i].mCount;j++) {
                    int index=_InGameScreens_aLeaderCategories[i].mIndices[j];
                    if(index!=13) value += values[index]*_InGameScreens_aLeaderStatWeights[index].mWeight;
                }
                scores[i]=value; sum+=value;
            }
            Object_80039F5C *p=PlyrFindById(row);
            if(p && p->mUnknown9[2]) sum+=1.0f;
            if(!(sum<=_InGameScreens_aLeaderStats[team].mUnknown0)) {
                _InGameScreens_aLeaderStats[team].mUnknown0=sum;
                _InGameScreens_aLeaderStats[team].mUnknown4=row;
                for(int i=0;i<12;i++) _InGameScreens_aLeaderStats[team].mStats[i]=values[i];
                for(int i=0;i<11;i++) _InGameScreens_aLeaderStats[team].mValues[i]=scores[i];
            }
        } while(PlayerDbFindNextPicked(&_InGameScreens_LeaderCursor,1,team,&row,0));
    }
}

void InGameLeaderGetCategories(int team, MenuArg_t *pNames, int *pValues)
{
    InGameLeaderSortCategories(team);
    unsigned int count=0;
    for(int i=0;count<4;i++) {
        int category=_InGameScreens_aLeaderStats[team].mIndices[i];
        if(_InGameScreens_aLeaderCategories[category].mEnabled) {
            MenuText_t *pText=((MenuText_t **)(pNames[0].pi+*pNames[0].pi))[count+1];
            strncpy(pText->mpText,_InGameScreens_aLeaderCategories[category].mName,pText->mLength);
            int value=0;
            for(unsigned int j=0;j<_InGameScreens_aLeaderCategories[category].mCount;j++) {
                int index=_InGameScreens_aLeaderCategories[category].mIndices[j];
                if(index!=13) value+=_InGameScreens_aLeaderStats[team].mStats[index];
            }
            pValues[count++]=value;
        }
    }
}

void InGameLeaderGetName(int team,int *pId,char *pFirst,int firstSize,char *pLast,int lastSize)
{
    int key;
    PlayerDbSeekId(&_InGameScreens_LeaderCursor,_InGameScreens_aLeaderStats[team].mUnknown4,&key);
    *pId=GameInfoGetTeamId(team);
    char first[16],last[16];
    PlayerDbGetFirstName(&_InGameScreens_LeaderCursor,first,12); strncpy(pFirst,first,firstSize);
    PlayerDbGetLastName(&_InGameScreens_LeaderCursor,last,15); strncpy(pLast,last,lastSize);
}
void InGameLeaderClose(void) {PlayerCursorClose(&_InGameScreens_LeaderCursor);}
void InGameLeaderOpen(int team)
{
    Desc_8008044C desc;
    desc.mUnknown4=1; desc.mUnknown8=team;
    PlayerCursorOpen(&_InGameScreens_LeaderCursor,&desc,0x454D4147);
    _InGameScreens_aLeaderStats[team].mUnknown4=0; _InGameScreens_aLeaderStats[team].mUnknown0=-3.4028234663852886e38f;
    for(int i=11;i>=0;i--) _InGameScreens_aLeaderStats[team].mStats[i]=0;
    for(int i=0;i<11;i++) {_InGameScreens_aLeaderStats[team].mIndices[i]=i;_InGameScreens_aLeaderStats[team].mValues[i]=0.0f;}
}
void InGameLeaderGetInfo(int team,int *pId,char *pFirst,int firstSize,char *pLast,int lastSize,MenuArg_t *pNames,int *pValues)
{
    int side=team!=0;
    InGameLeaderOpen(side); InGameLeaderScore(side);
    InGameLeaderGetName(side,pId,pFirst,firstSize,pLast,lastSize); InGameLeaderGetCategories(side,pNames,pValues); InGameLeaderClose();
}

void InGameEndGameApplyChoice(int index)
{
    switch(_InGameScreens_aEndChoices[index]) {
    case 1: break;
    case 2:
        if(GameModeTypeGet()==8) {GameRestart();ScrmSetOffenseTeam(1);ScrmSetSnapOffense(1);}
        else GameRestart();
        break;
    }
    _InGameScreens_aEndChoices[0]=_InGameScreens_aEndChoices[1]=0;
}

void InGameEndGameGetChoices(int *pEnabled,int *pCount,MenuText_t *pFirst,MenuText_t *pSecond,int *pAllowed)
{
    GameRestartClearFlag();InGamePauseClearForfeit();
    if(GameModeTypeIsSpecial() || (ChallengeIsPairingGame() && !ChallengeEvaluateGoals())) *pEnabled=0;
    else if((GameModeTypeGet()==7 || GameModeTypeGet()==10) && PlyrCtrlGetTeamPad(ScrmGetWinner())!=255) *pEnabled=0;
    else *pEnabled=1;
    unsigned int score1,score0;
    if(GameOptionsGet(14)==1) {score1=StyleTrackerGetTotal(1);score0=StyleTrackerGetTotal(0);}
    else {score1=ScrmGetTeamScore(1);score0=ScrmGetTeamScore(0);}
    if((score1<score0 && PlyrCtrlGetTeamPad(1)!=255)||(score0<score1 && PlyrCtrlGetTeamPad(0)!=255)) *pAllowed=0; else *pAllowed=1;
    if(GameModeTypeGet()==8) {
        if(score1>score0) {*pCount=1;strncpy(pFirst->mpText,"Continue",pFirst->mLength);_InGameScreens_aEndChoices[0]=3;}
        else {*pCount=2;strncpy(pFirst->mpText,"Rematch",pFirst->mLength);_InGameScreens_aEndChoices[0]=2;
              strncpy(pSecond->mpText,"Exit",pSecond->mLength);_InGameScreens_aEndChoices[1]=1;}
        return;
    }
    if(GameModeTypeGet()==11) {
        if(*pEnabled==1) {
            *pCount=2;strncpy(pFirst->mpText,"Rematch",pFirst->mLength);_InGameScreens_aEndChoices[0]=2;
            strncpy(pSecond->mpText,"Continue",pSecond->mLength);_InGameScreens_aEndChoices[1]=1;
        } else {
            *pCount=1;strncpy(pFirst->mpText,"Continue",pSecond->mLength);_InGameScreens_aEndChoices[0]=1;_InGameScreens_aEndChoices[1]=0;
        }
    } else {
        if(*pEnabled==1) {
            *pCount=2;strncpy(pFirst->mpText,"Rematch",pFirst->mLength);_InGameScreens_aEndChoices[0]=2;
            strncpy(pSecond->mpText,"Exit",pSecond->mLength);_InGameScreens_aEndChoices[1]=1;
        } else {
            *pCount=1;strncpy(pFirst->mpText,"Exit",pSecond->mLength);_InGameScreens_aEndChoices[0]=1;_InGameScreens_aEndChoices[1]=0;
        }
    }
}

void InGameEndGameGauntletResult(int *pResult,int *pId,MenuText_t *pText)
{
    unsigned int score1,score0;
    if(GameOptionsGet(14)==1) {score1=StyleTrackerGetTotal(1);score0=StyleTrackerGetTotal(0);}
    else {score1=ScrmGetTeamScore(1);score0=ScrmGetTeamScore(0);}
    if(GameModeTypeGet()==8) {
        if(score1>score0) {
            void *p=UserProfileFindIndex(DbUserGetCurrent());
            GauntletMarkTeamBeaten(p,GauntletScreenGetSelection());
            GauntletAdvance(UserProfileFindIndex(DbUserGetCurrent()));
            *pResult=1;
            if(GauntletIsTeamBeaten(UserProfileFindIndex(DbUserGetCurrent()),34)) *pResult=3;
            else if(!GauntletGetTeamsLeft(UserProfileFindIndex(DbUserGetCurrent()))) *pResult=2;
        } else *pResult=0;
        DbCursor query;
        TeamDbOpen(&query,0,0x54415453);
        if(TeamDbSeekId(&query,*pId,0)) {char name[32];TeamDbGetName(&query,name,32);strnzcpy(pText->mpText,name,pText->mLength);}
        else strnzcpy(pText->mpText,"",pText->mLength);
        TeamDbClose(&query);
    } else *pResult=-1;
}
int InGameEndGameMsg(unsigned int id,MenuArg_t *pArgs,int unused,int *pResult)
{
    switch(id) {
    case 0x80000001:_InGameScreens_bEndGameOpen=1;InGameEndGameGetChoices(pArgs[0].pi,pArgs[1].pi,pArgs[2].pParams,pArgs[3].pParams,pArgs[4].pi);break;
    case 0x80000003:InGameLeaderGetInfo(pArgs[0].i,pArgs[1].pi,pArgs[2].pParams->mpText,pArgs[2].pParams->mLength,
        pArgs[3].pParams->mpText,pArgs[3].pParams->mLength,&pArgs[4],(int *)(pArgs[5].i+(*pArgs[5].pi+1)*4));break;
    case 0x80000002:InGameEndGameApplyChoice(pArgs[0].i);_InGameScreens_bEndGameOpen=0;break;
    case 0x80000004:InGameEndGameGauntletResult(pArgs[0].pi,pArgs[1].pi,pArgs[2].pParams);break;
    default:return 0;
    }
    return 1;
}
unsigned char InGameEndGameIsOpen(void) {return _InGameScreens_bEndGameOpen;}
void InGameGetVenueInfo(char *pFirst,int firstSize,char *pLast,int lastSize,int *pValue,char *pLabel,int labelSize,int *pResult)
{
    EnvSelect(StadiumGetVenue());EnvGetUIName(pFirst,firstSize);EnvGetEVLO(pLast,lastSize);EnvRelease();
    TDbCompilePerformOp(0,"use 'EVAS' select 'KTFH' into \x82 from 'DFSH' where 'DIVE' = \x80\n",pValue,StadiumGetVenue());
    switch(GameOptionsGet(14)) {
    case 0:sprintf(pLabel,"Touchdowns");*pResult=GameOptionsGet(1);break;
    case 1:sprintf(pLabel,"Style Points");*pResult=GameOptionsGet(2);break;
    }
}
int _InGameScreens_aHudOffsets[4] = {0, 0, 0x40, 0x40};
const char *_InGameScreens_apRewardFormats[9] = {
    "", "", "", "The %s offensive play", "A new NFL player", "The %s logo", "A new NFL Legend player",
    "The %s defensive play", "Impact Gear Modifier",
};
int InGameVenueMsg(unsigned int id,MenuArg_t *pArgs,int unused,int *pResult)
{
    switch(id) {
    case 0x80000001:InGameGetVenueInfo(pArgs[0].pParams->mpText,pArgs[0].pParams->mLength,pArgs[1].pParams->mpText,
        pArgs[1].pParams->mLength,pArgs[2].pi,pArgs[3].pParams->mpText,pArgs[3].pParams->mLength,pArgs[4].pi);break;
    case 0x80000002:EnvSelect(StadiumGetVenue());EnvGetUIName(pArgs[0].pParams->mpText,pArgs[0].pParams->mLength);EnvRelease();break;
    default:return 0;
    }
    return 1;
}
void InGameRewardGetTeamCount(int *pResult)
{
    DbCursor query;
    TeamDbOpenQuery(&query,0);TeamDbSeekTmur(&query,1,0);*pResult=TeamDbGetId(&query);TeamDbClose(&query);GameRestartClearFlag();
}
void InGameRewardClose(int clear) {PauseRequestClose();if(clear) GameRestart();}
void InGameRewardFormatLogo(char *pText,int size,int id)
{
    char name[24];DbCursor query;
    LogoListOpen(&query);LogoListFind(&query,id+45,0);LogoListGetName(&query,name,21);LogoListClose(&query);
    snprintf(pText,size,_InGameScreens_apRewardFormats[5],name);
}
void InGameRewardFormatPlay(char *pText,int size,int id,int defensive)
{
    char name[64];InGameFindPlayName(name,64,(unsigned char)id,defensive);
    if(defensive) snprintf(pText,size,_InGameScreens_apRewardFormats[3],name);
    else snprintf(pText,size,_InGameScreens_apRewardFormats[7],name);
}
int InGameRewardFormat(char *pText,int size,int kind,int value)
{
    int result=0;char text[256];text[0]=0;
    if(kind==1) result=value;
    else
    switch(kind) {
    case 2:ChalFormatGearReward(text,255,value);break;
    case 3:InGameRewardFormatPlay(text,255,value,1);break;
    case 7:InGameRewardFormatPlay(text,255,value,0);break;
    case 5:InGameRewardFormatLogo(text,255,value);break;
    default:strnzcpy(text,_InGameScreens_apRewardFormats[kind],255);break;
    }
    if((int)strlen(text)>0) strncpy(pText,text,size);
    return result;
}
void InGameRewardGrant(int kind,int value)
{
    switch(kind) {
    case 1:ChalSetDevPoints(ChalGetDevPoints()+value);break;
    case 2:GearUnlock(ChalGetGearReward(value));break;
    case 8:GearDbUpgradeItem(value);break;
    case 7:PlaybookUnlockPlay(1,value);break;
    case 3:PlaybookUnlockPlay(0,value);break;
    case 5:LogoUnlock(value);break;
    case 4:GameInfoGetTeamToid(0);TeamFilterSet();break;
    case 6:break;
    }
}
int InGameRewardGrantAll(MenuText_t **pText)
{
    int result=0;Challenge_t *p=ChalGetCurrent();
    if(ChalHasMedalGoal(p)) {
        ChalMedalGoal_t *pGoal=&p->mUnknown20C;
        int index=ChallengeBonusGet();
        if(index<3) {
            result=InGameRewardFormat(pText[0]->mpText,pText[0]->mLength,pGoal->mUnknown1C,pGoal->mUnknown20[index]);
            InGameRewardGrant(pGoal->mUnknown1C,pGoal->mUnknown20[index]);
        }
    } else {
        int n=0;
        for(int i=0;i<2;i++) {
            if(p->mUnknown1F4[i].mId) {
                result+=InGameRewardFormat(pText[n]->mpText,pText[n]->mLength,p->mUnknown1F4[i].mId,p->mUnknown1F4[i].mUnknown4);
                InGameRewardGrant(p->mUnknown1F4[i].mId,p->mUnknown1F4[i].mUnknown4);
                if(strlen(pText[n]->mpText)) n++;
            }
        }
    }
    return result;
}
void InGameRewardGetTexts(int *pResult,MenuText_t **pNames)
{
    for(int i=0;i<4;i++) strnzcpy(pNames[i]->mpText,"",pNames[i]->mLength);
    *pResult=InGameRewardGrantAll(pNames);ChalCloseCursors();
}

}

/* Shared with the 28-byte records initialized by fn_80156400. */
class QuickStrikeScoreRecord {
public:
    QuickStrikeScoreRecord() : mOrdinal(0), mEvent(11), mPlayer(32767), mConversion(11), mOther(32767), mFlag(0) {}
    virtual ~QuickStrikeScoreRecord() {}
    unsigned int mOrdinal;
    int mEvent;
    int mPlayer;
    int mConversion;
    int mOther;
    unsigned char mFlag;
};
struct Stats_8005C4A4 {
    Object_80039F5C *mpPlayer;
    int mUnknown4;
    unsigned int mTime;
    int mUnknown12;
    unsigned char mColor;
    Stats_8005C4A4() : mpPlayer(0), mUnknown4(0), mTime(0), mColor(255) {}
};
struct Stats_8005C844 {
    Stats_8005C844() {
        mValues[0]=0; mValues[1]=0; mValues[2]=0; mValues[3]=0;
        memset(mpPlayers,0,sizeof(mpPlayers));
    }
    Object_80039F5C *mpPlayers[3];
    int mValues[4];
};
struct Stats_8005CAE4 {
    Stats_8005CAE4() {
        mValues[0]=0; mValues[1]=0; mValues[2]=0; mValues[3]=0;
        memset(mpPlayers,0,sizeof(mpPlayers));
    }
    Object_80039F5C *mpPlayers[4];
    int mValues[4];
};
struct StoryTextArgs_t;
extern "C" {
void StoryEventsCopyRewardText(StoryTextArgs_t *p);
void StoryEventsClearResult(int unused);
void StoryEventsGetHomeTeam(int *pHome);
int ChallengeEvaluateBonus(void);
int GameOutcomeGet(void);
int GamebreakerGetActivatingTeam(void);
int GamebreakerGetLevel(int team);
struct TeamPairArgs_t;
int TeamPairHandleMessage(int,TeamPairArgs_t *,int,int *);
void PauseOpenScreenArgs(unsigned short,unsigned short,int,unsigned int,int *,int);
int ScrmGetGoalCount(int team);
int ScrmGetGoalTotal(int team);
int MiniGameOpenFieldGetPlayerColor(MiniGameC *,int,int);
int ScrmGetActivePlayerCount(int team);
int GameInfoGet(int team);
void MiniGameCrushCarrierGetScoreInfo(MiniGameC *,int,Stats_8005C4A4 *);
void MiniGame2MinuteGetTeamStats(MiniGameC *,int,Stats_8005C844 *);
void MiniGame4On4GetTeamStats(MiniGameC *,int,Stats_8005CAE4 *);
void MiniGameQuickStrikeGetTeamScore(MiniGameC *,int,int *,int *);
void MiniGameQuickStrikeGetScoreRecord(MiniGameC *,int,int,QuickStrikeScoreRecord *);
int MiniGameQuickStrikeGetScoreCount(MiniGameC *,int);

void InGameRewardSetNameText(MenuArg_t *p) {strncpy(p->pParams->mpText,"Name: FIX ME",p->pParams->mLength);}
void InGameRewardSetOtherNameText(MenuArg_t *p) {strncpy(p->pParams->mpText,"Name: FIX ME",p->pParams->mLength);}
void InGameRewardGetNamePair(MenuArg_t *p,int *pValue,MenuArg_t *pOther) {InGameRewardSetNameText(p);InGameRewardSetOtherNameText(pOther);*pValue=0;}
void InGameRewardGetNameTriple(MenuArg_t *p,int *a,int *b,int *c) {InGameRewardSetNameText(p);*a=0;*b=0;*c=0;}
void InGameRewardGetNameDouble(MenuArg_t *p,int *a,int *b) {InGameRewardSetNameText(p);*a=0;*b=0;}
int InGameRewardGetMedal(void) {
    int value=0;
    if(!_InGameScreens_bAltRewards) {
        if(ChalHasMedalGoal(ChalGetCurrent())) {switch(ChallengeBonusGet()) {case 0:value=1;break;case 1:value=2;break;case 2:value=3;break;}}
    }
    return value;
}
void InGameRewardOpen(int value) {
    int won=0;
    if(InGamePauseIsForfeit()) {ChallengeRecordResult(0,0);InGamePauseClearForfeit();}
    else {int a=ChallengeEvaluateGoals();int b=ChallengeEvaluateBonus();ChallengeRecordResult(a,b);}
    if(GameOutcomeGet()==0) won=1;
    int args[2];args[0]=won;args[1]=value;
    PauseOpenScreenArgs(3,10,-1,2,args,0);
}
int InGameRewardMsg(unsigned int id,MenuArg_t *p,int unused,int *result) {
    switch(id) {
    case 0x80000001:if(_InGameScreens_bAltRewards)StoryEventsGetHomeTeam(p[0].pi);else InGameRewardGetTeamCount(p[0].pi);break;
    case 0x80000002:if(_InGameScreens_bAltRewards)StoryEventsClearResult(p[0].i);else InGameRewardClose(p[0].i);break;
    case 0x80000003:if(!_InGameScreens_bAltRewards)InGameRewardGetTexts(p[0].pi,(MenuText_t **)(p[1].i+(*p[1].pi+1)*4));break;
    case 0x80000007:if(_InGameScreens_bAltRewards)StoryEventsCopyRewardText((StoryTextArgs_t *)p);break;
    case 0x80000004:{int *pValue=p[1].pi;if(!_InGameScreens_bAltRewards)InGameRewardGetNamePair(p,pValue,p+2);}break;
    case 0x80000008:*result=InGameRewardGetMedal();break;
    case 0x80000005:{int *a=p[1].pi;int *b=p[2].pi;int *c=p[3].pi;if(!_InGameScreens_bAltRewards)InGameRewardGetNameTriple(p,a,b,c);}break;
    case 0x80000006:{int *a=p[1].pi;int *b=p[2].pi;if(!_InGameScreens_bAltRewards)InGameRewardGetNameDouble(p+1,a,b);}break;
    default:return 0;
    }
    return 1;
}
void InGameRewardSetAlt(unsigned char value) {_InGameScreens_bAltRewards=value;}
int InGameOverlayOpen(int value) {
    int ok=1;
    if(_InGameScreens_iOverlayScreen==3) {
        _InGameScreens_iOverlayScreen=value;
        switch(value) {
        case 0:UISLoadScreen(gUISMainInfo,3,9,0,0);_InGameScreens_iOverlayState=0;break;
        case 1:UISLoadScreen(gUISMainInfo,3,12,0,0);_InGameScreens_iOverlayState=0;break;
        case 2:UISLoadScreen(gUISMainInfo,3,23,0,0);_InGameScreens_iOverlayState=0;break;
        default:ok=0;break;
        }
    } else ok=0;
    return ok;
}
void InGameOverlayReset(void) {UISProcessHint(gUISMainInfo,0x8000001C,0,0);_InGameScreens_iOverlayState=4;_InGameScreens_iOverlayScreen=3;}
void InGameOverlayShow(void) {UISProcessHint(gUISMainInfo,0x80000029,0,0);_InGameScreens_iOverlayState=2;}
void InGameOverlayHide(void) {UISProcessHint(gUISMainInfo,0x8000002A,0,0);_InGameScreens_iOverlayState=0;}
int InGameOverlayGetState(void) {return _InGameScreens_iOverlayState;}
int InGameOverlayMsg(int group,unsigned int id,MenuArg_t *p,int unused,int *result) {
    int ret=1;
    if(id==0x80000002) {
        switch(_InGameScreens_iOverlayState) {
        case 0:_InGameScreens_iOverlayState=1;break;
        case 2:_InGameScreens_iOverlayState=3;break;
        default:ret=0;break;
        }
    } else {
        switch(group) {
        case 9:ret=TeamPairHandleMessage(id,(TeamPairArgs_t *)p,unused,result);break;
        case 12:if(id==0x80000003) {if(GamebreakerGetLevel(GamebreakerGetActivatingTeam())==2)*result=1;else *result=0;}break;
        case 23:break;
        default:ret=0;break;
        }
    }
    return ret;
}
int InGameResetMsg(unsigned int id,MenuArg_t *,int,int *) {
    switch(id){case 0x80000001: break; case 0x80000002: if(_InGameScreens_bResetPending) {
        GameRestart();if(GameModeTypeGet()==8) {ScrmSetOffenseTeam(1);ScrmSetSnapOffense(1);}_InGameScreens_bResetPending=0;
    }
    PauseRequestClose(); break; default: return 0;}
    return 1;
}
void InGameFormatCompletions(int team,char *text,int size) {int a=ScrmGetGoalCount(team);int b=ScrmGetGoalTotal(team);snprintf(text,size,"%d for %d",a,b);}
void InGameGetPlayerColor(int team,unsigned char index,int *color) {
    HudLookupColor(MiniGameOpenFieldGetPlayerColor(MiniGameGetCurrent(),team,index),(unsigned char *)(color+0),(unsigned char *)(color+1),(unsigned char *)(color+2));
}
int InGameGetPlayerStats(int team,unsigned char index,char *name,int nameSize,char *text,int size,char *first,char *second,char *third,char *fourth,int firstSize,int secondSize) {
    int result=0;Object_80039F5C *p=PlyrGet(team,index);
    *name=0;*first=0;*second=0;*third=0;*fourth=0;*text=0;
    if(p && p->mUnknown9[2]) {
        GameTextFormatInitialAndName((Object_80056584 *)p,name,nameSize);
        MiniGameGetCurrent()->GetPlayerStatText(team,index,0,first,(unsigned char)firstSize,second,(unsigned char)secondSize);
        MiniGameGetCurrent()->GetPlayerStatText(team,index,1,third,(unsigned char)firstSize,fourth,(unsigned char)secondSize);
        MiniGameGetCurrent()->GetPlayerAwardsText(team,index,text,size);
        result=MsgGameGetPlayerPortrait(p->mUnknown2908);
    }
    return result;
}
int InGamePlayerStatsMsg(unsigned int id,MenuArg_t *p,int unused,int *result) {
    switch(id) {
    case 0x80000006:break;
    case 0x80000001:GameTextQueuePlayerPortraits();if(p[0].i==1)GameRestart();PauseRequestClose();break;
    case 0x80000002:InGameFormatCompletions((unsigned char)p[0].i,p[1].pParams->mpText,p[1].pParams->mLength);break;
    case 0x80000003:InGameGetPlayerColor((unsigned char)p[0].i,(unsigned char)p[1].i,(int *)(p[2].i+(*p[2].pi+1)*4));break;
    case 0x80000004:*result=InGameGetPlayerStats((unsigned char)p[0].i,(unsigned char)p[1].i,p[2].pParams->mpText,p[2].pParams->mLength,p[3].pParams->mpText,p[3].pParams->mLength,p[4].pParams->mpText,p[5].pParams->mpText,p[6].pParams->mpText,p[7].pParams->mpText,p[4].pParams->mLength,p[5].pParams->mLength);break;
    case 0x80000005:*result=ScrmGetActivePlayerCount((unsigned char)p[0].i);break;
    default:return 0;
    }return 1;
}
void InGameGetTimedStats(int team,char *name,int nameSize,char *first,int firstSize,char *time,int timeSize,char *last,int lastSize,int *color,int unused,char *text,int textSize,int *result) {
    unsigned char foundTeam=0,foundIndex=0;bool found=false;
    Stats_8005C4A4 stats;MiniGameCrushCarrierGetScoreInfo(MiniGameGetCurrent(),team,&stats);
    unsigned int minutes=stats.mTime/60,seconds=stats.mTime%60;
    snprintf(first,firstSize,"%d",stats.mUnknown4);
    if(seconds<10)snprintf(time,timeSize,"%d:0%d",minutes,seconds);else snprintf(time,timeSize,"%d:%d",minutes,seconds);
    snprintf(last,lastSize,"%d",stats.mUnknown12);
    Object_80039F5C *pPlayer=stats.mpPlayer;
    if(pPlayer) {
        GameTextFormatInitialAndName((Object_80056584 *)pPlayer,name,nameSize);
        for(unsigned char t=0;t<2 && !found;t++)for(unsigned char i=0;i<6 && !found;i++) {
            Object_80039F5C *p=PlyrGet(t,i);
            if((unsigned short)pPlayer->mUnknown2908==(unsigned short)p->mUnknown2908) {found=true;foundIndex=i;foundTeam=t;}
        }
        MiniGameGetCurrent()->GetPlayerAwardsText(foundTeam,foundIndex,text,textSize);
        *result=MsgGameGetPlayerPortrait(pPlayer->mUnknown2908);
    } else {*name=0;*result=0;}
    unsigned char r=0,g=0,b=0;HudLookupColor(stats.mColor,&r,&g,&b);color[0]=r;color[1]=g;color[2]=b;
}
int InGameTimedStatsMsg(unsigned int id,MenuArg_t *p,int unused,int *result) {
    switch(id) {
    case 0x80000004:break;
    case 0x80000001:InGameGetTimedStats((unsigned char)p[0].i,p[2].pParams->mpText,p[2].pParams->mLength,p[3].pParams->mpText,p[3].pParams->mLength,p[5].pParams->mpText,p[5].pParams->mLength,p[7].pParams->mpText,p[7].pParams->mLength,(int *)(p[1].i+(*p[1].pi+1)*4),p[1].pi[1],p[8].pParams->mpText,p[8].pParams->mLength,result);strncpy(p[4].pParams->mpText,"Time of Possession",p[4].pParams->mLength);strncpy(p[6].pParams->mpText,"Tackles",p[6].pParams->mLength);break;
    case 0x80000002:*result=6;break;
    case 0x80000003:GameTextQueuePlayerPortraits();if(p[0].i==1)GameRestart();PauseRequestClose();break;
    default:return 0;
    }return 1;
}
void InGameGetOffenseTotals(int team,int *value,char *score,char *first,char *second,char *third,int *values,unsigned char scoreSize,unsigned char textSize) {
    Stats_8005C844 stats;MiniGame2MinuteGetTeamStats(MiniGameGetCurrent(),team,&stats);
    values[0]=stats.mValues[1];values[1]=stats.mValues[2];values[2]=stats.mValues[3];
    snprintf(score,scoreSize,"%d",stats.mValues[0]);if(!team)*value=GameInfoGet(0);else *value=GameInfoGet(1);
    MiniGameGetCurrent()->GetTeamAwardText(team,0,first,textSize);MiniGameGetCurrent()->GetTeamAwardText(team,1,second,textSize);MiniGameGetCurrent()->GetTeamAwardText(team,2,third,textSize);
}
int InGameOffenseTotalsMsg(unsigned int id,MenuArg_t *p,int unused,int *result) {
    switch(id) {
    case 0x80000003: {
        MenuText_t **texts=(MenuText_t **)(p[3].i+(*p[3].pi+1)*4);
        InGameGetOffenseTotals((unsigned char)p[0].i,p[1].pi,p[2].pParams->mpText,texts[0]->mpText,texts[1]->mpText,texts[2]->mpText,(int *)(p[4].i+(*p[4].pi+1)*4),(unsigned char)p[2].pParams->mLength,(unsigned char)texts[0]->mLength);
        MenuText_t **labels=(MenuText_t **)(p[5].i+(*p[5].pi+1)*4);
        strncpy(labels[0]->mpText,"TDs",labels[0]->mLength);strncpy(labels[1]->mpText,"Fumble Recs",labels[1]->mLength);strncpy(labels[2]->mpText,"INTs",labels[2]->mLength);
        break;
    }
    case 0x80000004:GameTextQueuePlayerPortraits();if(p[0].i==1)GameRestart();PauseRequestClose();break;
    case 0x80000001:break;
    default:return 0;
    }
    return 1;
}
void InGameGetDefenseTotals(int team,int *value,char *score,char *first,char *second,char *third,unsigned char scoreSize,unsigned char textSize,int *values) {
    Stats_8005CAE4 stats;
    DbCursor cursor;
    MiniGame4On4GetTeamStats(MiniGameGetCurrent(),team,&stats);
    snprintf(score,scoreSize,"%d",stats.mValues[0]);if(!team)*value=GameInfoGet(0);else *value=GameInfoGet(1);
    MiniGameGetCurrent()->GetTeamAwardText(team,0,first,textSize);MiniGameGetCurrent()->GetTeamAwardText(team,1,second,textSize);MiniGameGetCurrent()->GetTeamAwardText(team,2,third,textSize);
    values[0]=stats.mValues[1];values[1]=stats.mValues[2];values[2]=stats.mValues[3];
}
int InGameDefenseTotalsMsg(unsigned int id,MenuArg_t *p,int unused,int *result) {
    switch(id) {
    case 0x80000003: {
        InGameGetDefenseTotals((unsigned char)p[0].i,p[1].pi,p[2].pParams->mpText,p[3].pParams->mpText,p[4].pParams->mpText,p[5].pParams->mpText,(unsigned char)p[2].pParams->mLength,(unsigned char)p[3].pParams->mLength,(int *)(p[6].i+(*p[6].pi+1)*4));
        MenuText_t **labels=(MenuText_t **)(p[7].i+(*p[7].pi+1)*4);
        strncpy(labels[0]->mpText,"TDs",labels[0]->mLength);strncpy(labels[1]->mpText,"Tackles",labels[1]->mLength);strncpy(labels[2]->mpText,"INTs",labels[2]->mLength);
        break;
    }
    case 0x80000004:GameTextQueuePlayerPortraits();if(p[0].i==1)GameRestart();PauseRequestClose();break;
    case 0x80000001:break;
    default:return 0;
    }
    return 1;
}
void InGameFormatPossessionCount(int team,int *other,char *text,int size) {
    DbCursor query; int value;MiniGameQuickStrikeGetTeamScore(MiniGameGetCurrent(),team,other,&value);snprintf(text,size,"%d",value);
}
void InGameFormatPossession(int team,int index,char *ordinal,int ordinalSize,char *text,int size) {
    QuickStrikeScoreRecord record;MiniGameQuickStrikeGetScoreRecord(MiniGameGetCurrent(),team,index,&record);
    unsigned int value=record.mOrdinal;
    Object_80039F5C *p=PlyrFindById(record.mPlayer),*other=PlyrFindById(record.mOther);
    if(record.mEvent==11) {*ordinal=0;*text=0;}
    else {
    if(value-11<9 || value%10>3 || value%10==0)snprintf(ordinal,ordinalSize,"%dth Possession",value);
    else if(value%10==1)snprintf(ordinal,ordinalSize,"%dst Possession",value);
    else if(value%10==2)snprintf(ordinal,ordinalSize,"%dnd Possession",value);
    else if(value%10==3)snprintf(ordinal,ordinalSize,"%drd Possession",value);
    char event[32],player[32],conversion[32],outcome[32];
    switch(record.mEvent) {case 0:sprintf(event,"Receiving TD ");break;case 1:sprintf(event,"Rushing TD ");break;case 6:sprintf(event,"Interception ");break;case 5:sprintf(event,"Safety ");break;case 7:sprintf(event,"Fumble Recovered ");break;case 8:sprintf(event,"Turnover On Downs");break;}
    if(!p)*player=0;else sprintf(player,"by %s",p->mUnknown2927+21);
    if(record.mConversion==9) {*outcome=0;*conversion=0;}
    else {
        switch(record.mConversion) {case 4:sprintf(conversion,"Two Point Conversion ");break;case 3:sprintf(conversion,"One Point Conversion ");break;case 2:if(record.mFlag)sprintf(conversion,"Defensive Conversion ");else sprintf(conversion,"Defensive TD ");break;}
        if(record.mFlag || record.mConversion==2)sprintf(outcome,"by %s",other->mUnknown2927+21);else sprintf(outcome,"Failed");
    }
    snprintf(text,size,"%s%s\n%s%s",event,player,conversion,outcome);
    }
}
int InGameScoringSummaryMsg(unsigned int id,MenuArg_t *p,int unused,int *result) {
    switch(id) {
    case 0x80000002:InGameFormatPossessionCount((unsigned char)p[0].i,p[1].pi,p[2].pParams->mpText,p[2].pParams->mLength);*result=MiniGameQuickStrikeGetScoreCount(MiniGameGetCurrent(),(unsigned char)p[0].i);break;
    case 0x80000003:InGameFormatPossession((unsigned char)p[0].i,(unsigned char)p[1].i,p[2].pParams->mpText,p[2].pParams->mLength,p[3].pParams->mpText,p[3].pParams->mLength);break;
    case 0x80000001:if(p[0].i==1)GameRestart();PauseRequestClose();break;
    default:return 0;
    }return 1;
}
void InGameSetLegendsUnlocked(unsigned char value) {_InGameScreens_bLegendsUnlocked=value;}
int InGameLegendUnlockMsg(unsigned int id,MenuArg_t *p,int unused,int *result) {
    switch(id) {
    case 0x80000001: {
        char name[20]="";const char *extra="";char *text=p[1].pParams->mpText;int size=p[1].pParams->mLength;
        *p[0].pi=StadiumGetVenue();
        switch(StadiumGetVenue()) {case 0:sprintf(name,"Randall Cunningham");break;case 1:sprintf(name,"Mike Singletary");break;case 2:sprintf(name,"Cris Carter");break;case 3:sprintf(name,"Jack Lambert");break;case 4:sprintf(name,"Anthony Munoz");break;case 5:sprintf(name,"Darrell Green");break;case 6:sprintf(name,"Mean Joe Greene");break;case 7:sprintf(name,"Bo Jackson");break;case 8:sprintf(name,"Joey Browner");break;case 9:sprintf(name,"Sterling Sharpe");break;default:sprintf(name,"Super Secret");break;}
        if(_InGameScreens_bLegendsUnlocked) {_InGameScreens_bLegendsUnlocked=0;extra="\n\nYou have unlocked the NFL Legends Team!";}
        snprintf(text,size,"You have unlocked\n%s for\nthe Pickup Pool!%s",name,extra);break;
    }
    case 0x80000002:break;
    case 0x80000003:PauseRequestClose();break;
    default:return 0;
    }return 1;
}
}
