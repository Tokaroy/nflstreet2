/* The six mini-game modes of NFL Street 2: 4 on 4, 2 Minute Challenge, Crush the Carrier,
   Quick Strike, Open Field Showdown and Jump Ball Battle. MiniGameC is the shared base: it picks
   the current mode, lines up and benches players, swaps and reloads them, and scores the end-of-game
   awards. Each mode class builds its rule set and its game phases (pre-game, play call, pre-play,
   during play, post play, game end), sets up its depth chart, and keeps its own scores and HUD text. */

#include "game/PlyrInfo.h"
#include "game/PlyrStateMsg.h"
#include "game/MiniGameC.h"
#include "game/Ball.h"
#include "game/ScrmGetTeamPlayerCount.h"
#include "game/AutoDepth.h"
#include "game/AudmonEvent.h"
#include "game/GameClockGetTimerValue.h"
#include "game/PlyrCtrlGetTeamPad.h"
#include "game/SyncRandGetRange.h"
#include "game/StyleTracker.h"
#include "game/TDbCompilePerformOp.h"
#include "game/GameModeType.h"
#include <string.h>
#include "game/UISProcessHint.h"
#include "game/PauseMenu.h"
#include "game/LivePlayPhase.h"
#include "game/PlayCallPhase.h"
#include "game/GameEndPhase.h"
#include "game/PreGamePhase.h"
#include "game/PostPlayPhase.h"
#include "game/PreSnapPhase.h"
#include "game/ScrmRuleSet.h"
#include "game/PlayerCursor.h"
#include "game/GameOptions.h"
#include "game/PlyrStateQueueFind.h"
#include "game/UISLoadScreen.h"
#include "game/ScrmPlayResult.h"
#include "game/GameCamera.h"
#include "game/cammain.h"
#include "game/GameEventRecord.h"
#include "game/ScrmGetBallSpot.h"
#include "game/Vec2Distance.h"
#include "engine/MemAlloc.h"
#include "game/SyncStateRegister.h"
#include "game/DbTableCursorInline.h"

struct Vec3_t;
struct FieldPoint_t;
struct ObjModel_t;
class QuickStrikeScoreRecord;

struct PlaybookTeamView {
    char mUnknown0[0x40];
    int mUnknown40;
};

struct MiniGame2MinuteTeamStats_t {
    PlyrInfo_t *mpPlayers[3];
    int mValues[4];
};

struct MiniGame4On4TeamStats_t {
    PlyrInfo_t *mpPlayers[4];
    int mValues[4];
};

struct MiniGameAwardTitles_t {
    unsigned char mCount;
    char mUnknown1[3];
    const char *mpText[5];
};

struct CrushCarrierScoreInfo_t {
    PlyrInfo_t *mpUnknown0;
    unsigned int mUnknown4;
    unsigned int mUnknown8;
    unsigned int mUnknown12;
    unsigned char mUnknown16;
};

struct MiniGameSlotInfo_t {
    MiniGameSlotInfo_t() : mpObject(0), mUnknown4(0), mUnknown12(0), mUnknown16(0), mUnknown20(0xFF) {}
    PlyrInfo_t *mpObject;
    int mUnknown4;
    int mUnknown8;
    int mUnknown12;
    int mUnknown16;
    unsigned char mUnknown20;
    unsigned char mUnknown21;
};

struct JumpBallScoreEntry_t {
    int mUnknown0;
    unsigned int mUnknown4;
    unsigned short mUnknown8;
    unsigned short mUnknown10;
    unsigned char mUnknown12;
    char mUnknown13;
    unsigned short mUnknown14;
    unsigned short mUnknown16;
    char mUnknown18[2];
};

struct JumpBallScoreTable_t {
    JumpBallScoreEntry_t mEntries[4];
    Vec3_t mUnknown80;
    FieldPoint_t mUnknown92[3];
    unsigned char mUnknown116;
    unsigned char mUnknown117;
    unsigned char mCount;
    unsigned char mUnknown119;
    int mUnknown120;
    unsigned char mUnknown124;
    unsigned char mUnknown125;
    unsigned char mUnknown126;
};

struct MiniGameOpenFieldScore_t {
    int mUnknown0[2];
    int mUnknown8;
    unsigned int mUnknown12;
    unsigned int mUnknown16;
    unsigned short mUnknown20[2];
    unsigned short mUnknown24[2];
    unsigned short mUnknown28[2];
    unsigned char mUnknown32;
};

class QuickStrikeScoreRecord {
public:
    QuickStrikeScoreRecord() : mOrdinal(0), mEvent(11), mPlayer(32767), mConversion(11), mOther(32767), mFlag(0) {}
    virtual ~QuickStrikeScoreRecord() {}
    unsigned int mOrdinal;
    unsigned int mEvent;
    int mPlayer;
    int mConversion;
    int mOther;
    unsigned char mFlag;
};

class MiniGame2MinuteC;
class MiniGame4On4C;
class MiniGameCrushCarrierC;
class MiniGameQuickStrikeC;
class MiniGameJumpBallC;
class MiniGameOpenFieldC;
class MiniGame2MinutePreGameC;
class MiniGame2MinutePlayCallC;
class MiniGame2MinutePrePlayC;
class MiniGame2MinuteDuringPlayC;
class MiniGame2MinutePostPlayC;
class MiniGame2MinuteScrmRulesC;
class MiniGame2MinuteGameEndC;
struct MiniGame2MinuteData;
class MiniGame4On4PreGameC;
class MiniGame4On4PlayCallC;
class MiniGame4On4PrePlayC;
class MiniGame4On4DuringPlayC;
class MiniGame4On4PostPlayC;
class MiniGame4On4ScrmRulesC;
class MiniGame4On4GameEndC;
class MiniGame4On4Data;
class MiniGameCrushCarrierRulesC;
class MiniGameCrushCarrierPreGameC;
class MiniGameCrushCarrierPrePlayC;
class MiniGameCrushCarrierDuringPlayC;
class MiniGameCrushCarrierPostPlayC;
class MiniGameCrushCarrierScore;
class MiniGameCrushCarrierGameEndC;
class MiniGameCrushCarrierData;
class MiniGameJumpBallRulesC;
class MiniGameJumpBallPreGameC;
class MiniGameJumpBallPrePlayC;
class MiniGameJumpBallDuringPlayC;
class MiniGameJumpBallPostPlayC;
class MiniGameJumpBallGameEndC;
struct MiniGameJumpBallData;
class MiniGameOpenFieldPreGameC;
class MiniGameOpenFieldPrePlayC;
class MiniGameOpenFieldPlayCallC;
class MiniGameOpenFieldDuringPlayC;
class MiniGameOpenFieldPostPlayC;
class MiniGameOpenFieldGameEndC;
class MiniGameOpenFieldRulesC;
struct MiniGameOpenFieldData;
class MiniGameQuickStrikePreGameC;
class MiniGameQuickStrikeGameEndC;
class MiniGameQuickStrikeRulesC;
class MiniGameQuickStrikeData;

extern MiniGameJumpBallC gMiniGameJumpBall;

class MiniGame2MinuteC : public MiniGameC {
public:
    MiniGame2MinuteC();
    virtual ~MiniGame2MinuteC();
    virtual void Start();
    virtual void Stop();
    virtual int GetActivePlayerCount(int team);
    virtual int GetPlayType(int a);
    virtual void FillDepthChart(int value, int *pList, int *pIds);
    virtual void AutoFillDepthChart(int value, int *pList, int *pIds, unsigned int count, int slot);
    virtual int AllowsHotspotEffects();
    virtual int CheckTeamAward(int team, int kind);
    virtual int GetTeamStat(int kind, int team);

    MiniGame2MinuteData *mpUnknown1C;
};

class MiniGame4On4C : public MiniGameC {
public:
    MiniGame4On4C();
    virtual ~MiniGame4On4C() { }
    virtual void Start();
    virtual void Stop();
    virtual int GetTotalPlayerCount();
    virtual unsigned int GetTeamPlayerCount(int team);
    virtual int GetActivePlayerCount(int team);
    virtual unsigned int GetRosterPlayerCount();
    virtual void SetOption(int a, int b);
    virtual int GetPlayType(int a);
    virtual void FillDepthChart(int value, int *pList, int *pIds);
    virtual void AutoFillDepthChart(int value, int * list, int * ids, unsigned int count, int b);
    virtual void ResetPlayTimer();
    virtual int CheckTeamAward(int team, int kind);
    virtual int GetTeamStat(int kind, int team);

    MiniGame4On4Data *mpUnknown1C;
    int mUnknown20;
};

class MiniGameCrushCarrierC : public MiniGameC {
public:
    MiniGameCrushCarrierC();
    void RestorePlayerOrder();
    virtual ~MiniGameCrushCarrierC() { }
    virtual void Start();
    virtual void Stop();
    virtual int GetActivePlayerCount(int team);
    virtual void FillDepthChart(int value, int *pList, int *pIds);
    virtual void AutoFillDepthChart(int value, int *pList, int *pIds, unsigned int a, int b);
    virtual void UpdateRecords();
    virtual int IsWinnerUserTeam();
    virtual int AllowsHotspotEffects();
    virtual int CheckAward(int team, int index, PlyrInfo_t *pPlayer, int kind);
    virtual int GetPlayerStat(int kind, int team, int index, PlyrInfo_t *pPlayer);
    virtual int IsBestPlayerStat(int kind, int team, int index, PlyrInfo_t *pPlayer, int threshold, int mode);

    MiniGameCrushCarrierData *mpUnknown1C;
};

class MiniGameQuickStrikeC : public MiniGameC {
public:
    MiniGameQuickStrikeC() : mpUnknown1C(0) {}
    virtual ~MiniGameQuickStrikeC() { }
    virtual void Start();
    virtual void Stop();
    virtual int GetPlayType(int a);

    MiniGameQuickStrikeData *mpUnknown1C;
};

class MiniGameJumpBallC : public MiniGameC {
public:
    MiniGameJumpBallC();
    virtual ~MiniGameJumpBallC() { }
    virtual void Start();
    virtual void Stop();
    virtual int GetActivePlayerCount(int team);
    virtual void FillDepthChart(int value, int *list, int *ids);
    virtual void AutoFillDepthChart(int value, int *list, int *ids, unsigned int a, int b);
    virtual void UpdateRecords();
    virtual int IsWinnerUserTeam();
    virtual int AllowsHotspotEffects();
    virtual int AllowsPause(int value);
    virtual int SelectDepthRecord(AutoDepthPlayer_t *pRecords, unsigned int count);
    virtual int CheckAward(int team, int index, PlyrInfo_t * pPlayer, int kind);
    virtual int GetPlayerStat(int kind, int team, int index, PlyrInfo_t *pPlayer);

    MiniGameJumpBallData *mpUnknown1C;
    unsigned int mUnknown32;
    int mUnknown36;
    int mUnknown40;
    unsigned char mUnknown44[4];
};

class MiniGameOpenFieldC : public MiniGameC {
public:
    MiniGameOpenFieldC();
    virtual void Start();
    virtual void Stop();
    virtual int GetActivePlayerCount(int team);
    virtual void SetOption(int kind, int value);
    virtual const float * GetAssignDirections(int index);
    virtual void FillDepthChart(int value, int *pList, int *pIds);
    virtual void AutoFillDepthChart(int value, int *pList, int *pIds, unsigned int count, int b);
    virtual void ResetPlayTimer();
    virtual void GetPlayerStatText(int team, unsigned char index, int kind, char *pFirst, unsigned char firstLength, char *pSecond, unsigned char secondLength);
    virtual int AllowsHotspotEffects();
    virtual int CheckAward(int team, int index, PlyrInfo_t *pPlayer, int kind);
    virtual int GetPlayerStat(int kind, int team, int index, PlyrInfo_t *pPlayer);
    virtual void UpdateScoreRows(int team, int showColors);

    MiniGameOpenFieldData *mpUnknown1C;
    int mUnknown20;
    unsigned char mUnknown24;
    unsigned char mUnknown25;
};

class MiniGame2MinutePreGameC : public PreGamePhase {
public:
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void ShowIntroScreen();
};

class MiniGame2MinutePlayCallC : public PlayCallPhase {
public:
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void OnExit(float dt);
    virtual int GetPlayCallTime();
};

class MiniGame2MinutePrePlayC : public PreSnapPhase {
public:
    virtual ~MiniGame2MinutePrePlayC() { }
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
};

class MiniGame2MinuteDuringPlayC : public LivePlayPhase {
public:
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
};

class MiniGame2MinutePostPlayC : public PostPlayPhase {
public:
    virtual void OnUpdate(float dt);
    virtual int GetResultText(char *pText);
    virtual void Finish(float dt);
};

class MiniGame2MinuteScrmRulesC : public ScrmRuleSet {
public:
    virtual int GetScoreLimit();
    virtual int GetWinner();
    virtual void AwardWin(int team);
    virtual int IsTimed();
    virtual int GetGameTime();
    virtual void ResetPlaySpot();
    virtual void ResetGame(int team);
    virtual int AllowsAudibles() { return 0; }
    virtual int IsWinAwarded();
};

class MiniGame2MinuteGameEndC : public GameEndPhase {
public:
    virtual void OnEnter(float dt);
    virtual void ShowEndScreen() { }
    virtual void HideEndScreen() { }
    virtual void OpenSummaryScreen();
    virtual void CloseSummaryScreen();
    virtual int SkipsLeaderScene() { return 1; }
    virtual int SkipsCelebration() { return 1; }
};

struct MiniGame2MinuteData {
    MiniGame2MinutePreGameC mUnknown0;
    MiniGame2MinutePlayCallC mUnknown4;
    MiniGame2MinutePrePlayC mUnknown8;
    MiniGame2MinuteDuringPlayC mUnknownC;
    MiniGame2MinutePostPlayC mUnknown10;
    MiniGame2MinuteGameEndC mUnknown14;
    MiniGame2MinuteScrmRulesC mUnknown18;
    int mUnknown1C;
    int mUnknown20[2][3];
    unsigned char mUnknown38;
};

class MiniGame4On4PreGameC : public PreGamePhase {
public:
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void ShowIntroScreen();
    virtual void HideIntroScreen();
};

class MiniGame4On4PlayCallC : public PlayCallPhase {
public:
    virtual void OnEnter(float dt);
};

class MiniGame4On4PrePlayC : public PreSnapPhase {
public:
    virtual ~MiniGame4On4PrePlayC() { }
    virtual void OnEnter(float dt);
};

class MiniGame4On4DuringPlayC : public LivePlayPhase {
public:
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);

    unsigned char mUnknown4;
};

class MiniGame4On4PostPlayC : public PostPlayPhase {
public:
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void ShowResultText();
};

class MiniGame4On4ScrmRulesC : public ScrmRuleSet {
public:
    virtual int GetTeamSize();
    virtual int AllowsPrediction();
};

class MiniGame4On4GameEndC : public GameEndPhase {
public:
    virtual void OnEnter(float dt);
    virtual void ShowEndScreen() { }
    virtual void HideEndScreen() { }
    virtual void OpenSummaryScreen();
    virtual void CloseSummaryScreen();
    virtual int SkipsLeaderScene() { return 1; }
    virtual int SkipsCelebration() { return 1; }
};

class MiniGame4On4Data {
public:
    MiniGame4On4Data() : mUnknown20(0), mUnknown24(0) {}
    virtual ~MiniGame4On4Data() {}

    MiniGame4On4PreGameC mUnknown0;
    MiniGame4On4PlayCallC mUnknown4;
    MiniGame4On4PrePlayC mUnknown8;
    MiniGame4On4DuringPlayC mUnknownC;
    MiniGame4On4PostPlayC mUnknown14;
    MiniGame4On4ScrmRulesC mUnknown18;
    MiniGame4On4GameEndC mUnknown1C;
    int mUnknown20;
    int mUnknown24;
};

class MiniGameCrushCarrierRulesC : public ScrmRuleSet {
public:
    virtual int GetScoreLimit() { return 0x7FFFFFFF; }
    virtual int GetWinner();
    virtual void AwardWin(int team);
    virtual int IsNearWin(int team) { return 0; }
    virtual int GetScoreType() { return 1; }
    virtual int GetScore(int team) { return 0; }
    virtual int IsTimed() { return 1; }
    virtual int GetGameTime();
    virtual void ResetPlaySpot();
    virtual void ResetGame(int team);
    virtual int AllowsAudibles() { return 0; }
};

class MiniGameCrushCarrierPreGameC : public PreGamePhase {
public:
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void OnExit();
    virtual void ShowIntroScreen();
    virtual void HideIntroScreen() { }
    virtual void EnterFirstPhase(float dt);
    void ReloadAllPlayers();
};

class MiniGameCrushCarrierPrePlayC : public PreSnapPhase {
public:
    virtual ~MiniGameCrushCarrierPrePlayC() {}
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void ReleaseHeldBalls() { }
    virtual void AssignControlledPlayers();

    unsigned char mUnknown4;
};

class MiniGameCrushCarrierDuringPlayC : public LivePlayPhase {
public:
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);

    unsigned char mUnknown4;
};

class MiniGameCrushCarrierPostPlayC : public PostPlayPhase {
public:
    MiniGameCrushCarrierPostPlayC() : mpUnknown4(0), mpUnknown8(0), mUnknown12(1) {}
    virtual ~MiniGameCrushCarrierPostPlayC() {}
    virtual void OnEnter(float dt);
    virtual void OnExit();
    virtual void ShowResultText() { }
    virtual void UpdateCue(float dt) { }
    virtual int IsHeld(float dt) { return 0; }
    virtual int GetBusy(float dt) { return 0; }
    virtual int IsFinished(int busy);
    virtual void Finish(float dt);

    PlyrInfo_t *mpUnknown4;
    PlyrInfo_t *mpUnknown8;
    unsigned char mUnknown12;
};

class MiniGameCrushCarrierScore {
public:
    MiniGameCrushCarrierScore() : mUnknown0(0), mUnknown4(0), mUnknown8(255) { memset(mUnknown12, 0, sizeof(mUnknown12)); }
    virtual ~MiniGameCrushCarrierScore() {}

    int mUnknown0;
    unsigned int mUnknown4;
    unsigned char mUnknown8;
    unsigned int mUnknown12[10];
};

class MiniGameCrushCarrierGameEndC : public GameEndPhase {
public:
    virtual void OnEnter(float dt);
    virtual void ShowEndScreen() { }
    virtual void HideEndScreen() { }
    virtual void OpenSummaryScreen();
    virtual void CloseSummaryScreen();
    virtual int SkipsLeaderScene() { return 1; }
    virtual int SkipsCelebration() { return 0; }
};

class MiniGameCrushCarrierData {
public:
    MiniGameCrushCarrierData() : mUnknown2C(0), mUnknown30(1), mpUnknown34(0), mUnknown38(0), mpUnknown3C(0) { memset(mUnknown40, 0, sizeof(mUnknown40)); }
    virtual ~MiniGameCrushCarrierData() {}

    MiniGameCrushCarrierRulesC mUnknown0;
    MiniGameCrushCarrierPreGameC mUnknown4;
    MiniGameCrushCarrierPrePlayC mUnknown8;
    MiniGameCrushCarrierDuringPlayC mUnknown10;
    MiniGameCrushCarrierPostPlayC mUnknown18;
    MiniGameCrushCarrierGameEndC mUnknown28;
    int mUnknown2C;
    unsigned char mUnknown30;
    MiniGameCrushCarrierScore *mpUnknown34;
    unsigned int mUnknown38;
    PlyrInfo_t *mpUnknown3C;
    int mUnknown40[2][7];
};

class MiniGameJumpBallRulesC : public ScrmRuleSet {
public:
    virtual ~MiniGameJumpBallRulesC() { }
    virtual int GetScoreLimit() { return 0x7FFFFFFF; }
    virtual int GetWinner();
    virtual void AwardWin(int value);
    virtual int IsNearWin(int team) { return 0; }
    virtual int GetScore(int team) { return 0; }
    virtual int IsTimed()
    {
        if (gMiniGameJumpBall.mUnknown36 != 0) {
            return 1;
        }
        return 0;
    }
    virtual int GetGameTime() { return gMiniGameJumpBall.mUnknown36; }
    virtual void ResetGame(int team);
    virtual int AllowsAudibles() { return 0; }
    virtual void EndPlay();
};

class MiniGameJumpBallPreGameC : public PreGamePhase {
public:
    MiniGameJumpBallPreGameC() : mUnknown4(1) {}
    virtual ~MiniGameJumpBallPreGameC() { }
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float value);
    virtual void OnExit();
    virtual void ShowIntroScreen();
    virtual void HideIntroScreen();
    virtual void EnterFirstPhase(float value);

    unsigned char mUnknown4;
};

class MiniGameJumpBallPrePlayC : public PreSnapPhase {
public:
    virtual ~MiniGameJumpBallPrePlayC() { }
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void AssignControlledPlayers();
    virtual void SetupCamera();
};

class MiniGameJumpBallDuringPlayC : public LivePlayPhase {
public:
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void OnExit();

    unsigned char mUnknown4;
    char mUnknown5[3];
    unsigned char mUnknown8;
    unsigned char mUnknown9;
};

class MiniGameJumpBallPostPlayC : public PostPlayPhase {
public:
    virtual void OnExit();
    virtual void SetupCamera();
    virtual int GetBusy(float dt);
    virtual int IsFinished(int busy);
    virtual void Finish(float dt);
};

class MiniGameJumpBallGameEndC : public GameEndPhase {
public:
    virtual void OnEnter(float dt);
    virtual void ShowEndScreen() { }
    virtual void HideEndScreen() { }
    virtual void OpenSummaryScreen();
    virtual void CloseSummaryScreen();
    virtual int SkipsLeaderScene() { return 1; }
    virtual int SkipsCelebration() { return 0; }
};

struct MiniGameJumpBallData {
    MiniGameJumpBallPreGameC mUnknown0;
    MiniGameJumpBallPrePlayC mUnknown8;
    MiniGameJumpBallDuringPlayC mUnknown12;
    MiniGameJumpBallPostPlayC mUnknown24;
    MiniGameJumpBallGameEndC mUnknown28;
    MiniGameJumpBallRulesC mUnknown32;
    JumpBallScoreTable_t *mpUnknown36;
};

class MiniGameOpenFieldPreGameC : public PreGamePhase {
public:
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void OnExit();
    virtual void ShowIntroScreen();
    virtual void HideIntroScreen();
};

class MiniGameOpenFieldPrePlayC : public PreSnapPhase {
public:
    virtual ~MiniGameOpenFieldPrePlayC() {}
    virtual void OnEnter(float dt);
    virtual void AssignControlledPlayers();

    ObjModel_t *mpUnknown4[2][2];
    signed char mUnknown20[2][2];
};

class MiniGameOpenFieldPlayCallC : public PlayCallPhase {
public:
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void OnExit(float dt);
};

class MiniGameOpenFieldDuringPlayC : public LivePlayPhase {
public:
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void OnExit();

    int mUnknown4;
};

class MiniGameOpenFieldPostPlayC : public PostPlayPhase {
public:
    virtual int GetResultText(char *pText);
};

class MiniGameOpenFieldGameEndC : public GameEndPhase {
public:
    virtual void OnEnter(float dt);
    virtual void ShowEndScreen() { }
    virtual void HideEndScreen() { }
    virtual void OpenSummaryScreen();
    virtual void CloseSummaryScreen();
    virtual int SkipsLeaderScene() { return 1; }
    virtual int SkipsCelebration() { return 0; }
};

class MiniGameOpenFieldRulesC : public ScrmRuleSet {
public:
    virtual int GetScoreLimit();
    virtual int GetWinner();
    virtual void AwardWin(int team);
    virtual int IsNearWin(int team);
    virtual int IsOpponentNearWin(int team);
    virtual int GetScoreType();
    virtual int GetScore(int team);
    virtual void ResetPlaySpot();
    virtual void ResetGame(int team);
    virtual int AllowsAudibles();
    virtual unsigned int GetGoalLimit();
    virtual int GetGoalTotal(int team);
    virtual int GetGoalCount(int team);
    virtual unsigned short GetStopCount(int team);
};

struct MiniGameOpenFieldData {
    MiniGameOpenFieldPreGameC mUnknown0;
    MiniGameOpenFieldPrePlayC mUnknown4;
    MiniGameOpenFieldPlayCallC mUnknown28;
    MiniGameOpenFieldDuringPlayC mUnknown32;
    MiniGameOpenFieldPostPlayC mUnknown40;
    MiniGameOpenFieldRulesC mUnknown44;
    MiniGameOpenFieldGameEndC mUnknown48;
    MiniGameOpenFieldScore_t *mpUnknown52;
};

class MiniGameQuickStrikePreGameC : public PreGamePhase {
public:
    virtual void OnEnter(float dt);
    virtual void OnUpdate(float dt);
    virtual void ShowIntroScreen();
    virtual void HideIntroScreen();
};

class MiniGameQuickStrikeGameEndC : public GameEndPhase {
public:
    virtual void OnEnter(float dt);
    virtual void ShowEndScreen() { }
    virtual void HideEndScreen() { }
    virtual void OpenSummaryScreen();
    virtual void CloseSummaryScreen();
    virtual int SkipsLeaderScene() { return 1; }
    virtual int SkipsCelebration() { return 1; }
};

class MiniGameQuickStrikeRulesC : public ScrmRuleSet {
public:
    virtual int GetScoreLimit();
    virtual int GetWinner();
    virtual void AwardWin(int team);
    virtual int IsNearWin(int team);
    virtual void ResetPlaySpot();
    virtual void ResetGame(int team);
    virtual void PlaceBallForDrive(int flip);

    unsigned char mUnknown4;
};

class MiniGameQuickStrikeData {
public:

    MiniGameQuickStrikePreGameC mObject0;
    MiniGameQuickStrikeRulesC mObject4;
    MiniGameQuickStrikeGameEndC mObject12;
    int mUnknown16;
    QuickStrikeScoreRecord mRecords[2][3];
    unsigned char mUnknown188;
    unsigned char mUnknown189[2];
};

extern "C" const char *_MiniGame_pJumpBallIntro;
extern MiniGameDepthRecord_t _MiniGame_a2MinuteDepth[];
void *operator new(unsigned int size, int unknown);
extern MiniGameDepthRecord_t _MiniGame_a4On4Depth[];
extern MiniGameDepthRecord_t _MiniGame_aCrushCarrierDepth[];
void *operator new[](unsigned int size, int unknown);
extern "C" JumpBallScoreTable_t *MiniGameJumpBallGetTable(void);
extern MiniGameDepthRecord_t _MiniGame_aJumpBallDepth[];
extern MiniGameDepthRecord_t _MiniGame_aOpenFieldDepth[];

extern "C" {
void MemCopy(void *pDst, const void *pSrc, int size);
extern int _MiniGame_iState;
extern int _MiniGame_iType;
extern MiniGameC *_MiniGame_apModes[];
void PlyrStateQueueClear(int a, PlyrStateQueueEntry_t *pQueue);
void PlyrSwapStateData(PlyrInfo_t *pA, PlyrInfo_t *pB);
void MiniGameReloadPlayer(PlyrInfo_t *p);
void PlyrCtrlSetPadTeam(int index, unsigned char team);
void PlyrCtrlReleasePlayer(PlyrInfo_t *p);
void PlyrCtrlAssignPad(PlyrInfo_t *p, int index);
void MiniGameBenchPlayer(PlyrInfo_t *p);
int ScrmGetWinner(void);
int DbMttsGetPlayerColumn(int handle, unsigned int tag, int *pValue);
void MiniGameDepthRatePlayer(AutoDepthPlayer_t *pRecords, int *pValues,
                 DbCursor *pQuery);
void MiniGameDepthSelectPlayer(AutoDepthPlayer_t *pRecords, int count, int *pExcluded,
                 int *pId, int *pCategory);
int MiniGameGetType(void);
int EditMenuIsStoryTeam(void);
void *memmove(void *dst, const void *src, unsigned int n);
extern int _MiniGame_aPlayerAwards[14][3];
extern unsigned char _MiniGame_aAwardCounts[54];
extern int _MiniGame_aTeamIds[2];
extern unsigned char _MiniGame_b2MinuteSecondDrive;
extern MiniGameAwardTitles_t _MiniGame_aAwardTitles[];
void PlyrLoadDbRecord(QueryCursor cursor, int index, void *pOut);
void PlyrFetchDbRatings(QueryCursor cursor, int index, short *pRatings, void *pOut);
void PlyrAdjustRatings(short *pRatings, int team, unsigned char index, void *pContext);
void PlyrSetNameTagAndScale(PlyrInfo_t *p);
void PlyrAttachModel(PlyrInfo_t *p);
int GameInfoGetTeamIds(int *pFirst, int *pSecond);
int GameInfoGetTeamId(int team);
int DbMttsGetTeamColumn(int handle, unsigned int tag, int *pValue);
int snprintf(char *pText, int capacity, const char *pFormat, ...);
void ScrmSetDown(int value);
int PlayResultGetSummaryKind(void);
void ScrmPlaceBallForDrive(int value);
int ScrmGetOffenseTeam(void);
int ScrmGetSnapOffense(void);
void ScrmSetOffenseTeam(int team);
extern unsigned char _MiniGame_b2MinuteOvertime;
extern char *_MiniGame_p2MinuteIntro;
extern void *gUISMainInfo;
extern int _MiniGame_a2MinuteAwards[];
int ScrmGetTeamScore(int team);
void ScrmSetTeamScore(int team, short value);
void GameInfoSetTeamScore(int team, int value);
void ClockRuleClearFlags(unsigned int mask);
void ClockRuleSetFlags(unsigned int mask);
void GameClockStopTimer(int index);
void GameClockSetTimer(int index, int value);
void GameClockStartTimer(int index, int value);
void GameClockResumeTimer(int index);
float ScrmGetGoalLineY(void);
void ScrmSetFirstDownInterval(float value);
void ScrmSetDriveStartDistance(float v);
int ScrmGetDefenseTeam(void);
int ScrmGetSnapDefense(void);
void ScrmEndPlay(void);
int ScrmTestPlayFlag(int bit);
void ScrmSetSetupDepth(int team, float a, float b);
void HudClearEvent71(void);
void TutorialReleasePause(void);
int MsgBoxIsClosed(void);
int GameRestartGetFlag(void);
void MsgBoxShow(const char *pTitle, const char *pText, const char *pButtons);
void UISUnloadScreen(void *p, int a, int b, int c);
void MiniGameLineUpPlayers(void);
void MiniGameBenchPlayersFrom(int team, int begin);
void BallResetToSpot(void);
void PlayBookSetFormationType(int team, int kind);
int PlayCallScriptRunOffense(int mode);
void PlayBookLoadCurrentPlay(int team);
void PlayBookSetIndices(int team, unsigned int a, unsigned int b, unsigned int c);
PlaybookTeamView *PlayBookGetTeam(int team);
int FormationLineupApplyUser(int formation, int team);
void PlayCallSetupTeam(int team);
void GamePlaySetMode(int a, float b);
void CamGameResumeAll(void);
void ScrmTeamPlaceInHuddle(int team);
PlyrInfo_t *PlyrFindNearest(Vec3_t *pPos, float *pOut, int team);
int AssignPlayHasSlots(void);
void HudShowAlert(const char *pText);
void PlyrMgrClearStates(void);
int InGameOverlayGetState(void);
void InGameOverlayReset(void);
void ClockRuleEndPeriod(void);
void PreGameSetPhase(PreGamePhase *pObject);
void PlayCallSetPhase(PlayCallPhase *pObject);
void PreSnapSetPhase(PreSnapPhase *pObject);
void LivePlayPhaseSetActive(LivePlayPhase *pObject);
void PostPlaySetPhase(PostPlayPhase *pObject);
void GameEndSetPhase(GameEndPhase *pObject);
void ScrmSetRuleSet(ScrmRuleSet *pObject);
unsigned char DepthChartGetEntry(int group, int index, int *pValue);
int PlayerDbSeekOriginalId(PlayerCursor *pObject, int a, int *pResult);
int PlayerDbGetId(PlayerCursor *pObject);
PlyrInfo_t *PlyrFindById(int id);
void MiniGameDepthEnsureOffense(const int *pValues, int *pOrder, unsigned int count);
void MiniGameDepthEnsureStarters(const int *pValues, int *pOrder, unsigned int count);
extern unsigned char _MiniGame_b4On4InsideFive;
extern unsigned char _MiniGame_b4On4ScreenOpen;
extern char *_MiniGame_pPasserCannotRun;
extern char *_MiniGame_pPassClockExpired;
extern char *_MiniGame_pInsideTheFive;
extern char *_MiniGame_p3PtTurnover;
extern char *_MiniGame_pTurnoverTD;
int GamebreakerSceneIsQueued(void);
int GamebreakerIsActive(int team);
int GamebreakerGetLevel(int team);
int MiniGame4On4IsPassOnly(void);
int PostPlayIsReplayAllowed(PostPlayPhase *p);
void PostPlayAnnounceResult(void *p, char *pText);
extern char *_MiniGame_p4On4Intro;
extern int _MiniGame_a4On4Awards[];
void MiniGame4On4DepthEnsureOffense(const int *pValues, int *pOrder, unsigned int count);
void MiniGame4On4DepthEnsureDefense(const int *pValues, int *pOrder, unsigned int count);
MiniGameCrushCarrierData *MiniGameCrushCarrierGetData(MiniGameC *p);
void MiniGameCrushCarrierSortScoreUp(unsigned short index);
void MiniGameCrushCarrierAddStat(MiniGameC *p, PlyrInfo_t *pPlayer, int kind, int value);
void HudShowPlayerPopup(PlyrInfo_t *p, int team, const char *pText, int value, int d);
int sprintf(char *pBuffer, const char *pFormat, ...);
void HudSetScoreTableRow(int slot, const char *pText0, const char *pText1, const char *pText2, int key);
void PlyrStateQueueExitAndClear(int a, PlyrStateQueueEntry_t *pQueue, PlyrInfo_t *pPlayer);
void PlyrClearPendingMsg(PlyrInfo_t *pPlayer, int value);
void Vec2FromAngle(float *pOut, int angle, float length);
float ScrmGetSidelineX(void);
extern int _MiniGame_iCrushCarrierHoldStart;
extern PlyrInfo_t *_MiniGame_pCrushCarrierHolder;
extern int _MiniGame_aCrushCarrierAwards[];
void MiniGameSwapPlayers(PlyrInfo_t *p, PlyrInfo_t *pOther);
int MiniGameCrushCarrierGetTime(void);
extern char *_MiniGame_pCrushCarrierIntro;
void CamGameSetModeAll(int a);
void CamGameSelectCamera(int a);
GameCamera_t *CamGameGetCamera(int index);
void CamPlaySetYOffset(float value);
void PlaceSixPlayerFormation(void);
void PlyrStarSetShown(int a, int b);
float ScrmGetEndLineY(void);
void ScrmSetBallSpot(FieldPoint_t pos);
void CamGameSetFocusAll(int a, int b);
void PlayerMoveResetAll(void);
void GameEventClear(void);
void DivotRestartRecords(void);
void AudmonEventClear(void);
void ClockRuleSnap(void);
void TurboResetForPlay(void);
void PauseUnblock(void);
extern int _MiniGame_iCrushCarrierTime;
void HudShowCallout(const char *pText);
void ParticleTrailStartAfterimage(ObjModel_t *p);
void PlyrStateQueueRemove(int a, PlyrStateQueueEntry_t *pQueue, int id);
void PlyrStateQueueInsertAt(int a, PlyrStateQueueEntry_t *pQueue, PlyrStateMsg_t *pMessage, PlyrInfo_t *p,
                 unsigned char position);
void AssignPursueReset(void);
void PlyrRefSetPlayer(PlyrInfo_t *p, int *pRef);
int ScrmIsNotReplay(void);
int ScrmClassifyPosition(void *pPos, float *pOut, int a);
void ScrmSetPlayFlag(int bit, int on);
void PossFumble(PlyrInfo_t *p);
void MiniGameCrushCarrierAddScore(PlyrInfo_t *p, int a, int b);
void ScrmSetPlayTurnovers(int value);
void RefreshSixPlayerScoreRows(void *p);
int BallStateGet(Ball_t *pBall, int *pOut);
float Vec3Distance(Vec3_t *pPos, Vec3_t *pOther);
void PauseBlock(void);
int InGameOverlayOpen(int value);
void InGameOverlayShow(void);
void GamebreakerSetDisabled(int value);
int StoryEventsGetCurrentEvent(void);
void StoryEventsSetRewardPenalty(int value);
int MiniGameCrushCarrierGetUserRank(MiniGameCrushCarrierC *p);
int GameTextGetPadPlayer(int index);
int UserProfileGetPadName(unsigned char index, char *pText, int count);
int UserProfileGetFreeKey(int kind, int key, int first, int last);
unsigned int MiniGameCrushCarrierFindScore(MiniGameC *p, PlyrInfo_t *pPlayer);
int RecordsGetValue(int a);
float StadiumGetSidelineX(void);
float SyncRandGetFloatRange(int selector, float first, float last);
extern MiniGameJumpBallC gMiniGameJumpBall;
void MiniGameJumpBallEliminate(MiniGameJumpBallC *p, unsigned int index, unsigned char value);
void MiniGameJumpBallResetScores(MiniGameJumpBallC *p);
void MiniGameJumpBallEndRound(void *p);
int MiniGameJumpBallIsTied(MiniGameJumpBallC *p);
int GameClockGetTimerStart(int index);
void PlyrMgrResetAll(void);
void MiniGameJumpBallBenchUnused(MiniGameJumpBallC *p, int value);
void MiniGameJumpBallStartRound(MiniGameJumpBallDuringPlayC *p);
void ResetBallsAndFieldPositions(MiniGameJumpBallDuringPlayC *p);
void PlyrBallReleaseStart(PlyrInfo_t *p, int kind, int b, int c, int d);
void SndgEventSetCrowdCycle(int value);
void OSReport(const char *pMessage, ...);
void RefreshFourPlayerScoreRows(MiniGameJumpBallDuringPlayC *p);
void MiniGameJumpBallClampLineup(MiniGameJumpBallC *p);
void MiniGameJumpBallCheckRoundEnd(MiniGameJumpBallC *p);
void MiniGameJumpBallSetBallThrown(MiniGameJumpBallC *p, int index, unsigned char value);
int BallStateGetPrev(Ball_t *p, int *pOut);
void MiniGameJumpBallAddCatch(MiniGameJumpBallData *p, int id, int flag);
void BallRestAtAngles(Ball_t *pBall, int *pAngles);
void BallSetSpinMode(Ball_t *pBall, int value);
void BallPrimeKickUp(Ball_t *pBall);
void MiniGameJumpBallPickLandingSpot(FieldPoint_t *pPoint);
extern int _MiniGame_aJumpBallAwards[];
int ScrmGetPlayTurnovers(void);
void ScrmChangePossession(int a);
void AssignEngageSysReset(void);
void PlayBookRestoreSelection(int team);
void CelebrationBlocksStopAll(void);
int MiniGameJumpBallGetUserRank(MiniGameJumpBallC *p);
void *SyncStateGetData(void *pHandle);
void PlyrStarSetBallRingEnabled(unsigned char value);
FieldPoint_t ScrmGetTeamSetupSpot(int team);
void HudSetScoreTableRows(int a);
void Vec2Sub(void *pOut, void *pA, void *pB);
int MathAngleDiff(int a, int b);
int MiniGameJumpBallPickBallAhead(PlyrInfo_t *p, unsigned char *pIndex);
void MiniGameJumpBallGetEntryInfo(MiniGameJumpBallC *p, int index, MiniGameSlotInfo_t *pInfo);
MiniGameOpenFieldData *MiniGameOpenFieldGetData(MiniGameC *p);
int AnmsGetPlayOutcome(ScrmPlayResult_t *p);
void ScrmMirrorField(int a, int b);
int FormationLineupSwapAllUser(int a, int b, int c, int d);
void HudPost3AOff(void);
void HudSetScoreTableHeaders(const char *pText0, const char *pText1);
int GameTextFindPlayerPad(int index);
int PortDbGetControlledPlayer(int key);
void PortDbSetControlledPlayer(int key, int value);
PlyrInfo_t *PlyrFindByRole(int team, int a, unsigned char n);
void FieldLinesEnable(unsigned char enabled);
extern char *_MiniGame_pOpenFieldIntro;
unsigned char PortDbCountSidePlayers(int team);
unsigned char PlyrCtrlFindOtherTeamPad(int team);
void PlyrCtrlSetTeamPad(int team, unsigned char index);
extern int _MiniGame_iOpenFieldLastSecond;
void PlayBookLoadAudibles(int team);
extern int _MiniGame_aOpenFieldAwards[];
char *strcpy(char *pDest, const char *pSource);
extern int _MiniGame_aOpenFieldSlots[];
extern int _MiniGame_aOpenFieldSlotOrder[];
int ScrmGetGoalTotal(int team);
int ScrmGetGoalCount(int team);
int MiniGameOpenFieldGetPlayerColor(MiniGameC *p, int team, unsigned char index);
PlyrInfo_t *MiniGameOpenFieldGetTeammate(MiniGameOpenFieldC *p, int team, int index);
extern unsigned char _MiniGame_bQuickStrikeSpotSet;
extern unsigned char _MiniGame_iQuickStrikeDrives;
int ScrmGetDown(void);
float SyncRandGetFloat(int stream);
unsigned short ScrmGetDriveCount(void);
void MiniGameQuickStrikeClearScores(MiniGameC *p);
extern char *_MiniGame_pQuickStrikeIntro;
void MiniGameQuickStrikeAddScore(MiniGameC *p, unsigned char team, int kind, int value);
void MiniGameQuickStrikeAddConversion(MiniGameC *p, unsigned char team, int kind, int value, int flag);
void ScrmStatSetEventCallback(void (*pCallback)(unsigned int, int, int));
void MiniGameQuickStrikeLogScore(unsigned int kind, int value, int flag);
unsigned char MiniGameQuickStrikeGetScoreCount(MiniGameC *p, int team);
}

extern "C" {

void PlyrSwapStateData(PlyrInfo_t *pA, PlyrInfo_t *pB)
{
    PlyrStateMsg_t message;
    PlyrStateQueueEntry_t queue[10];
    unsigned char state[88];
    unsigned char block1244[12];
    unsigned char block1256[1240];
    unsigned char block2496[404];
    unsigned char *pBytesA = (unsigned char *)pA;
    unsigned char *pBytesB = (unsigned char *)pB;

    MemCopy(&message, pA->mUnknown3044, sizeof(message));
    MemCopy(pA->mUnknown3044, pB->mUnknown3044, sizeof(message));
    MemCopy(pB->mUnknown3044, &message, sizeof(message));
    MemCopy(queue, pA->mQueue, sizeof(queue));
    MemCopy(pA->mQueue, pB->mQueue, sizeof(queue));
    MemCopy(pB->mQueue, queue, sizeof(queue));
    MemCopy(state, pBytesA + 336, sizeof(state));
    MemCopy(pBytesA + 336, pBytesB + 336, sizeof(state));
    MemCopy(pBytesB + 336, state, sizeof(state));
    MemCopy(block1244, pBytesA + 1244, sizeof(block1244));
    MemCopy(pBytesA + 1244, pBytesB + 1244, sizeof(block1244));
    MemCopy(pBytesB + 1244, block1244, sizeof(block1244));
    MemCopy(block1256, pBytesA + 1256, sizeof(block1256));
    MemCopy(pBytesA + 1256, pBytesB + 1256, sizeof(block1256));
    MemCopy(pBytesB + 1256, block1256, sizeof(block1256));
    MemCopy(block2496, pBytesA + 2496, sizeof(block2496));
    MemCopy(pBytesA + 2496, pBytesB + 2496, sizeof(block2496));
    MemCopy(pBytesB + 2496, block2496, sizeof(block2496));
}

void MiniGameEnable(void)
{
    _MiniGame_iState = 1;
}

void MiniGameDisable(void)
{
    _MiniGame_iState = 0;
    _MiniGame_iType = 15;
}

int MiniGameIsEnabled(void)
{
    return _MiniGame_iState != 0;
}

void MiniGameSetType(int value)
{
    _MiniGame_iType = value;
}

void MiniGameStart(void)
{
    _MiniGame_iState = 2;
    _MiniGame_apModes[_MiniGame_iType]->Start();
}

void MiniGameStop(void)
{
    _MiniGame_apModes[_MiniGame_iType]->Stop();
    _MiniGame_iState = 1;
    MiniGameDisable();
}

int MiniGameAdjustRating(short *pRatings, PlyrInfo_t *p, int value)
{
    return value;
}

int MiniGameGetType(void)
{
    return _MiniGame_iType;
}

void MiniGameLineUpPlayers(void)
{
    for (unsigned short team = 0; team < 2; ++team) {
        for (unsigned short index = 0; index < 7; ++index) {
            PlyrInfo_t *p = PlyrGet((unsigned char)team, index);
            p->mMotion.mPos.mX = 0.0f;
            p->mMotion.mPos.mY = -((float)(int)index * 3.0f);
            p->mpUnknown4->mUnknown20 |= 1;
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = 0x800000;
            p->mUnknown512.mUnknown4 = 0x800000;
            p->mUnknown512.mUnknown0 = 0.14f;
            p->mFlags &= ~0x40000U;
            p->mUnknown9[2] = (unsigned int)index < (unsigned int)ScrmGetActivePlayerCount((unsigned char)team);
        }
    }
}

void MiniGameBenchPlayersFrom(int team, int begin)
{
    for (unsigned char index = begin; index < 7; ++index) {
        MiniGameBenchPlayer(PlyrGet(team, index));
    }
}

void MiniGameBenchPlayer(PlyrInfo_t *p)
{
    Ball_t *pBall = BallFindHeldBy(p);
    if (pBall) {
        Vec3_t velocity;
        velocity.mX = velocity.mY = velocity.mZ = 0.0f;
        BallSetVelocity(pBall, &velocity);
        BallReleaseStill(pBall, 5, 0);
    }
    p->mMotion.mPos.mY = p->mMotion.mPos.mX = -100.0f;
    p->mpUnknown4->mUnknown20 &= ~1U;
    PlyrStateQueueClear(0, p->mpState);
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown0 = 0.0f;
    p->mUnknown512.mUnknown8 = 0;
    p->mUnknown512.mUnknown4 = 0;
    p->mUnknown9[2] = 0;
    p->mFlags |= 0x40000;
}

void MiniGameSwapPlayers(PlyrInfo_t *pA, PlyrInfo_t *pB)
{
    unsigned char motion[88];
    unsigned char control[16];
    unsigned char *pBytesA = (unsigned char *)pA;
    unsigned char *pBytesB = (unsigned char *)pB;
    unsigned short id = pA->mUnknown2908;
    pA->mUnknown2908 = pB->mUnknown2908;
    pB->mUnknown2908 = id;

    MemCopy(motion, pBytesA + 424, sizeof(motion));
    MemCopy(pBytesA + 424, pBytesB + 424, sizeof(motion));
    MemCopy(pBytesB + 424, motion, sizeof(motion));
    MemCopy(control, &pA->mUnknown512, sizeof(control));
    MemCopy(&pA->mUnknown512, &pB->mUnknown512, sizeof(control));
    MemCopy(&pB->mUnknown512, control, sizeof(control));
    MemCopy(control, &pA->mUnknown528, sizeof(control));
    MemCopy(&pA->mUnknown528, &pB->mUnknown528, sizeof(control));
    MemCopy(&pB->mUnknown528, control, sizeof(control));

    unsigned char byte = pA->mUnknown9[0];
    pA->mUnknown9[0] = pB->mUnknown9[0];
    pB->mUnknown9[0] = byte;
    unsigned int flags = pA->mFlags;
    pA->mFlags = pB->mFlags;
    pB->mFlags = flags;
    PlyrSwapStateData(pA, pB);
    MiniGameReloadPlayer(pA);
    MiniGameReloadPlayer(pB);

    unsigned char indexA = pA->mUnknown8;
    unsigned char indexB = pB->mUnknown8;
    if (indexA != 0xFF) {
        PlyrCtrlSetPadTeam(indexA, pB->mIdBytes[2]);
        PlyrCtrlAssignPad(pB, indexA);
    } else {
        PlyrCtrlReleasePlayer(pB);
    }
    if (indexB != 0xFF) {
        PlyrCtrlSetPadTeam(indexB, pA->mIdBytes[2]);
        PlyrCtrlAssignPad(pA, indexB);
    } else {
        PlyrCtrlReleasePlayer(pA);
    }
}

MiniGameC *MiniGameGetCurrent(void)
{
    int index = MiniGameGetType();
    if (index != 15) {
        return _MiniGame_apModes[index];
    }
    return 0;
}

} /* extern "C" */

MiniGameC::MiniGameC()
{
    mUnknown0 = 2;
    mUnknown4 = 1;
    mState.mCount = 0;
    mState.mCachedValue = 0;
    mState.mpRecords = 0;
    mState.mUnknownC = 1;
}

int MiniGameC::GetTotalPlayerCount()
{
    return 14;
}

unsigned int MiniGameC::GetTeamPlayerCount(int team)
{
    return 7;
}

int MiniGameC::GetActivePlayerCount(int team)
{
    return 7;
}

unsigned int MiniGameC::GetRosterPlayerCount()
{
    return 7;
}

int MiniGameC::GetPlayType(int a)
{
    return 0;
}

extern "C" {

void MiniGameSetDepthCallbacks(MiniGameC *p)
{
    if (p->mState.mCount && p->mState.mpRecords) {
        AutoDepthSetRateCallback(MiniGameDepthRatePlayer);
        AutoDepthSetSelectCallback(MiniGameDepthSelectPlayer);
    }
}

} /* extern "C" */

void MiniGameC::FillDepthChart(int value, int *pList, int *pIds)
{
    AutoDepthFillChart(value, pList, pIds);
}

void MiniGameC::AutoFillDepthChart(int value, int *pList, int *pIds, unsigned int count, int b)
{
    AutoDepthFillChart(value, pList, pIds);
}

int MiniGameC::IsWinnerUserTeam()
{
    unsigned char result = 0;
    unsigned char team = (unsigned char)ScrmGetWinner();
    if (team != 2) {
        result = PlyrCtrlGetTeamPad(team) != 255;
    }
    return result;
}

void MiniGameC::UpdateCountdown()
{
    int value = (int)GameClockGetTimerValue(1);
    if (value != mState.mCachedValue && value >= 0) {
        mState.mCachedValue = value;
        if (value <= 10) {
            AudmonEventPost(20, 0);
        }
    }
}

int MiniGameC::SelectDepthRecord(AutoDepthPlayer_t *pRecords, unsigned int count)
{
    unsigned int index;
    for (index = 0; index < mState.mCount && mState.mpRecords[index].mUnknown2C; ++index) {
    }
    if (index == mState.mCount) {
        index = 0;
    }
    return index;
}

int MiniGameC::SumPlayerColumn(int team, unsigned int tag)
{
    int value = 0;
    int result = 0;
    for (unsigned char index = 0; index <= 6; ++index) {
        PlyrInfo_t *p = PlyrGet((unsigned char)team, index);
        if (p->mUnknown9[2]) {
            DbMttsGetPlayerColumn(p->mUnknown2908, tag, &value);
            result += value;
        }
    }
    return result;
}

extern "C" {

void MiniGameDepthRatePlayer(AutoDepthPlayer_t *pRecord, int *pValues, DbCursor *)
{
    MiniGameC *p = MiniGameGetCurrent();
    unsigned int i;
    unsigned int j;

    for (j = 0; j < 14; j++) {
        pRecord->values[j] = 0;
    }
    for (i = 0; i < p->mState.mCount; i++) {
        pRecord->values[p->mState.mpRecords[i].mUnknown0] = 0;
        for (j = 0; j < 10; j++) {
            pRecord->values[p->mState.mpRecords[i].mUnknown0] +=
                p->mState.mpRecords[i].mUnknown4[j] * pValues[j];
            p->mState.mpRecords[i].mUnknown2C = 0;
        }
    }
}

void MiniGameDepthSelectPlayer(AutoDepthPlayer_t *pRecords, int count, int *, int *pId, int *pCategory)
{
    MiniGameC *p = MiniGameGetCurrent();
    int index = p->SelectDepthRecord(pRecords, count);
    unsigned int values[4];
    int ids[4];
    int categories[4];
    unsigned int found;
    unsigned int i;
    unsigned char k;

    for (unsigned char m = 0; m <= 3; m++) {
        ids[m] = 32767;
        values[m] = 0;
        categories[m] = 0;
    }
    found = 0;
    for (i = 0; i < count; i++) {
        if (!pRecords[i].excluded) {
            for (k = 0; k <= 3; k++) {
                if (pRecords[i].values[p->mState.mpRecords[index].mUnknown0] > values[k]) {
                    found++;
                    memmove(&values[k] + 1, &values[k], (3 - k) * 4);
                    memmove(&ids[k] + 1, &ids[k], (3 - k) * 4);
                    memmove(&categories[k] + 1, &categories[k], (3 - k) * 4);
                    ids[k] = pRecords[i].id;
                    values[k] = pRecords[i].values[p->mState.mpRecords[index].mUnknown0];
                    categories[k] = p->mState.mpRecords[index].mUnknown0;
                    *pCategory = categories[k];
                    p->mState.mpRecords[index].mUnknown2C = 1;
                    break;
                }
            }
        }
    }
    *pId = ids[0];
    *pCategory = categories[0];
    if (!EditMenuIsStoryTeam() && *pCategory) {
        switch (MiniGameGetType()) {
        case 0:
        case 1:
        case 2: {
            unsigned int n = found;
            if (n > 4) {
                n = 4;
            }
            unsigned int pick = SyncRandGetRange(0, n);
            *pId = ids[pick];
            *pCategory = categories[pick];
            break;
        }
        }
    }
}

} /* extern "C" */

int MiniGameC::IsTutorial()
{
    return GameModeTypeGet() == 11;
}

extern "C" {

void MiniGameReloadPlayer(PlyrInfo_t *p)
{
    QueryCursor cursor;
    cursor.mUnknown0 = 0;
    cursor.mUnknown4 = 0;
    cursor.mUnknown8 = -1;
    cursor.mUnknown12 = 0;
    TDbCompilePerformOp(0,"declare \x8A cursor for select * from 'AGLP' where ('DIGP' = \x84)\n",&cursor,p->mUnknown2908);
    PlyrLoadDbRecord(cursor,0,&p->mUnknown2900);
    p->mUnknown508 = p->mUnknown2904Float;
    PlyrFetchDbRatings(cursor,0,p->mRatings,p->mUnknown3020);
    PlyrAdjustRatings(p->mRatings,(p->mId >> 8) & 0xFF,(p->mId >> 16) & 0xFF,&p->mUnknown2900);
    if(cursor.mUnknown0)TDbSQLDestroyCursor(&cursor);
    PlyrAttachModel(p);
    PlyrSetNameTagAndScale(p);
}

MiniGameAwardTitles_t _MiniGame_aAwardTitles[54] = {
    {1, {0}, {""}},
    {3, {0}, {"Tackling Machine", "Bruiser", "Trampler"}},
    {2, {0}, {"Scoring Machine", "Scoreboard"}},
    {2, {0}, {"Tank", "Powerhouse"}},
    {2, {0}, {"Hoppy", "Spring-Loaded", "Got Hops", "High Flyer"}},
    {2, {0}, {"Slippery", "Shifty"}},
    {2, {0}, {"Grabby", "Scoops"}},
    {2, {0}, {"Superfly", "Zero Gravity"}},
    {3, {0}, {"Completely Useless", "Worthless", "Should've Stayed Home"}},
    {1, {0}, {"Weak Tackler"}},
    {5, {0}, {"Unimpressive", "Boring", "Forgettable", "Bench Warmer", "Uninspired"}},
    {2, {0}, {"Butterfingers", "Dropsy"}},
    {2, {0}, {"Showstopper", "Show-Off"}},
    {1, {0}, {"D-Fensive"}},
    {2, {0}, {"QBs Fear Him", "Sack Master"}},
    {2, {0}, {"Interceptor", "Pick Machine"}},
    {4, {0}, {"So Close!", "Not Quite", "Maybe Next Time", "Almost"}},
    {2, {0}, {"High Score!", "Top Scorer"}},
    {1, {0}, {"Champion"}},
    {3, {0}, {"Top Dawg", "Street Legend", "MVP"}},
    {1, {0}, {"Centurion"}},
    {1, {0}, {"Stay Home"}},
    {1, {0}, {"Opportunist"}},
    {1, {0}, {"Marathon Man"}},
    {1, {0}, {"Minute Man"}},
    {2, {0}, {"Keeper", "Kung-Fu Grip"}},
    {1, {0}, {"Waxed!"}},
    {1, {0}, {"E for Effort"}},
    {3, {0}, {"Ka-Ching!", "Street Ball Magnet", "Money"}},
    {2, {0}, {"Bankrupt", "Penniless"}},
    {1, {0}, {"Jackpot!"}},
    {1, {0}, {"Owned the Walls"}},
    {3, {0}, {"Dropsy", "Butterfingers", "You're No Receiver"}},
    {4, {0}, {"Eeked It Out", "Barely Won", "Ya Got Lucky", "Pure Luck"}},
    {1, {0}, {"Clutch Victory"}},
    {1, {0}, {"Unstoppable Force"}},
    {1, {0}, {"Brick Wall"}},
    {1, {0}, {"Gold Star for Teamwork"}},
    {1, {0}, {"Ball Hog"}},
    {1, {0}, {"Completely Dominating"}},
    {1, {0}, {"Favorite Player:"}},
    {1, {0}, {"Safety Dancer"}},
    {1, {0}, {"Expert Marksman"}},
    {1, {0}, {"Brick Hands"}},
    {1, {0}, {"Likes the Long Ball"}},
    {1, {0}, {"Runs the West Coast"}},
    {1, {0}, {"Can't find the Bull's Eye!"}},
    {1, {0}, {"Didn't Try Hard Enough"}},
    {1, {0}, {"Afraid to Pass?"}},
    {1, {0}, {"Gatling Gunner"}},
    {1, {0}, {"Can't Convert"}},
    {1, {0}, {"Coast to Coast"}},
    {1, {0}, {"Perfect Execution"}},
    {1, {0}, {"Beyond Perfect Execution"}},
};

int _MiniGame_iState = 0;
int _MiniGame_iType = 15;
char *_MiniGame_p2MinuteIntro = "2 Minute Challenge\n\nUsing only passing plays, score as many times as you can in two minutes. Interceptions, fumble recoveries and safeties by the defense will cause you to lose points.";
unsigned char _MiniGame_b2MinuteSecondDrive = 0;
unsigned char _MiniGame_b2MinuteOvertime = 0;

} /* extern "C" */

void MiniGameC::AssignPlayerAwards(const int *pKinds)
{
    memset(_MiniGame_aPlayerAwards,0,168);
    memset(_MiniGame_aAwardCounts,0,54);
    GameInfoGetTeamIds(&_MiniGame_aTeamIds[0],&_MiniGame_aTeamIds[1]);
    for(unsigned char k=0;pKinds[k]!=0;k++) {
        for(unsigned char i=0;i<14;i++) {
            unsigned char team=i/7;
            PlyrInfo_t *player=PlyrGet(team,i%7);
            if(player->mUnknown9[2]) {
                unsigned int count=GetAwardCount(team,i%7);
                if(count<=2 && CheckAward(team,i%7,player,pKinds[k])) {
                    _MiniGame_aPlayerAwards[i][count]=pKinds[k];
                    _MiniGame_aAwardCounts[k]++;
                }
            }
        }
    }
}

void MiniGameC::AssignTeamAwards(const int *pKinds)
{
    memset(_MiniGame_aPlayerAwards,0,168);
    memset(_MiniGame_aAwardCounts,0,54);
    GameInfoGetTeamIds(&_MiniGame_aTeamIds[0],&_MiniGame_aTeamIds[1]);
    for(unsigned char k=0;pKinds[k]!=0;k++) {
        for(unsigned char team=0;team<2;team++) {
            unsigned int count=GetAwardCount(0,team);
            if(count<=2 && CheckTeamAward(team,pKinds[k])) {
                _MiniGame_aPlayerAwards[team][count]=pKinds[k];
                _MiniGame_aAwardCounts[k]++;
            }
        }
    }
}

void MiniGameC::GetPlayerAwardsText(int team, unsigned char index, char *text, unsigned char capacity)
{
    *text=0;
    for(unsigned char i=0;i<3 && _MiniGame_aPlayerAwards[team*7+index][i];i++) {
        const char *name=GetAwardTitle(_MiniGame_aPlayerAwards[team*7+index][i]);
        unsigned char length=strlen(name);
        if(i)length+=2;
        if(capacity>length) {
            if(i) {
                text[0]=',';text[1]=' ';text+=2;length-=2;capacity-=2;
            }
            strncpy(text,name,capacity);
            text+=length;
            capacity-=length;
        }
    }
}

void MiniGameC::GetTeamAwardText(int team, int column, char *text, int capacity)
{
    snprintf(text,capacity,GetAwardTitle(_MiniGame_aPlayerAwards[team][column]));
}

unsigned char MiniGameC::GetAwardCount(int team, int index)
{
    unsigned char row=index+team*7,count=0;
    while(count<3 && _MiniGame_aPlayerAwards[row][count])count++;
    return count;
}

int MiniGameC::CheckAward(int team, int index, PlyrInfo_t *player, int kind)
{
    int result=0;
    switch(kind) {
    case 1:result=IsBestPlayerStat(kind,team,index,player,1,0);break;
    case 2:result=IsBestPlayerStat(kind,team,index,player,0,0);break;
    case 3:result=IsBestPlayerStat(kind,team,index,player,10,0);break;
    case 4:result=IsBestPlayerStat(kind,team,index,player,2,0);break;
    case 5:result=IsBestPlayerStat(kind,team,index,player,2,0);break;
    case 6:result=IsBestPlayerStat(kind,team,index,player,1,0);break;
    case 7:result=IsBestPlayerStat(kind,team,index,player,3,0);break;
    case 8:result=IsBestPlayerStat(kind,team,index,player,1,1);break;
    case 9:
        result=IsBestPlayerStat(kind,team,index,player,2,1);
        if(result && GetAwardWinnerCount(8))result=0;
        break;
    case 10:result=GetAwardCount(team,index)==0;break;
    case 11:result=IsBestPlayerStat(kind,team,index,player,3,0);break;
    case 12:result=IsBestPlayerStat(kind,team,index,player,0,0);break;
    case 13:result=IsBestPlayerStat(kind,team,index,player,1,0);break;
    case 14:result=IsBestPlayerStat(kind,team,index,player,1,0);break;
    case 15:result=IsBestPlayerStat(kind,team,index,player,1,0);break;
    }
    return result;
}

int MiniGameC::PlayerHasAward(int team, int index, int value)
{
    int found=0;
    index=(unsigned char)(index+team*7);
    for(unsigned char i=0;i<3;i++)if(_MiniGame_aPlayerAwards[index][i]==value)found=1;
    return found;
}

const char * MiniGameC::GetAwardTitle(int kind)
{
    unsigned char index=0;
    if(_MiniGame_aAwardTitles[kind].mCount>1)index=SyncRandGetRange(0,_MiniGame_aAwardTitles[kind].mCount);
    return _MiniGame_aAwardTitles[kind].mpText[index];
}

unsigned char MiniGameC::GetAwardWinnerCount(int index)
{
    return _MiniGame_aAwardCounts[index];
}

int MiniGameC::GetPlayerStat(int kind, int team, int index, PlyrInfo_t *pPlayer)
{
    int result=0;
    unsigned short id=pPlayer->mUnknown2908;
    switch(kind) {
    case 1:case 9:DbMttsGetPlayerColumn(id,0x61746467,&result);break;
    case 2: {
        int value;
        DbMttsGetPlayerColumn(id,0x64747567,&result);
        DbMttsGetPlayerColumn(id,0x64746167,&value);result+=value;
        break;
    }
    case 3: {
        int value;
        DbMttsGetPlayerColumn(id,0x74627567,&result);
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team],0x61737374,&value);
        result+=value*10;
        break;
    }
    case 4: {
        int value;
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team],0x68647374,&result);
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team],0x68777374,&value);result+=value;
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team],0x68737374,&value);result+=value;
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team],0x68327374,&value);result+=value;
        break;
    }
    case 5: {
        int value;
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team],0x6A737374,&result);
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team],0x6A777374,&value);result+=value;
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team],0x73737374,&value);result+=value;
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team],0x73327374,&value);result+=value;
        break;
    }
    case 6:DbMttsGetPlayerColumn(id,0x72666C67,&result);break;
    case 7: {
        int value;
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team],0x68777374,&result);
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team],0x6A777374,&value);result+=value;
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team],0x70777374,&value);result+=value;
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team],0x63777374,&value);result+=value;
        break;
    }
    case 8: {
        int second,third,fourth,fifth;
        DbMttsGetPlayerColumn(id,0x64747567,&result);
        DbMttsGetPlayerColumn(id,0x64746167,&second);result+=second;
        DbMttsGetPlayerColumn(id,0x61746467,&third);result+=third;
        DbMttsGetPlayerColumn(id,0x66666C67,&fourth);result+=fourth;
        DbMttsGetPlayerColumn(id,0x6E696167,&fifth);result+=fifth;
        break;
    }
    case 10:break;
    case 11:DbMttsGetPlayerColumn(id,0x75667567,&result);break;
    case 12:result=StyleTrackerGetTotal(team);break;
    case 13: {
        int value;
        DbMttsGetPlayerColumn(id,0x72666C67,&result);
        DbMttsGetPlayerColumn(id,0x6E696167,&value);result+=value;
        break;
    }
    case 14:DbMttsGetPlayerColumn(id,0x6B736C67,&result);break;
    case 15:DbMttsGetPlayerColumn(id,0x6E696167,&result);break;
    }
    return result;
}

int MiniGameC::IsBestPlayerStat(int kind, int team, int index, PlyrInfo_t *player, int threshold, int mode)
{
    int best=0,result=0,found=0;
    int value=GetPlayerStat(kind,team,index,player);
    int count;
    switch(MiniGameGetType()) {
    case 1:count=4;break;
    case 0:count=6;break;
    case 2:count=7;break;
    default:count=7;break;
    }
    for(unsigned char t=0;t<2;t++) {
        for(unsigned char i=0;i<(unsigned int)count;i++) {
            PlyrInfo_t *other=PlyrGet(t,i);
            if(other->mUnknown9[2]) {
                if(!found) {
                    best=GetPlayerStat(kind,t,i,other);found=1;
                } else {
                    int next=GetPlayerStat(kind,t,i,other);
                    if((mode==0 && next>best) || (mode==1 && next<best))best=next;
                }
            }
        }
    }
    if((mode==0 && best>threshold) || (mode==1 && best<threshold))result=value==best;
    return result;
}

int MiniGameC::CheckTeamAward(int team, int kind)
{
    int result=0;
    if(kind!=21 && PlayerHasAward(0,team,8))return 0;
    switch(kind) {
    case 15:result=IsBetterTeamStat(kind,team,1,0);break;
    case 14:result=IsBetterTeamStat(kind,team,1,0);break;
    case 13:result=IsBetterTeamStat(kind,team,1,0);break;
    case 12:result=IsBetterTeamStat(kind,team,1,0);break;
    case 11:result=IsBetterTeamStat(kind,team,3,0);break;
    case 9:
        result=!GetAwardWinnerCount(8) && IsBetterTeamStat(kind,team,100,1);
        break;
    case 8:result=GetTeamStat(8,team)==0;break;
    case 7:result=IsBetterTeamStat(kind,team,3,0);break;
    case 6:result=IsBetterTeamStat(kind,team,1,0);break;
    case 5:result=IsBetterTeamStat(kind,team,2,0);break;
    case 4:result=IsBetterTeamStat(kind,team,4,0);break;
    case 3:result=IsBetterTeamStat(kind,team,10,0);break;
    case 2:result=IsBetterTeamStat(kind,team,1,0);break;
    case 1:result=IsBetterTeamStat(kind,team,1,0);break;
    case 10:result=GetAwardCount(0,team)==0;break;
    }
    return result;
}

int MiniGameC::GetTeamStat(int kind, int team)
{
    int result=0;
    int handle=GameInfoGetTeamId(team);
    switch(kind) {
    case 15: {
        int a=StyleTrackerGetEventCount(team,74),b=StyleTrackerGetEventCount(team,75);
        int c=StyleTrackerGetEventCount(team,105);result=a+b+c;break;
    }
    case 14: {
        int a=StyleTrackerGetEventCount(team,77),b=StyleTrackerGetEventCount(team,103);result=a+b;break;
    }
    case 13:
        DbMttsGetTeamColumn(handle,0x69447374,&result);
        result+=SumPlayerColumn(team,0x72666C67);break;
    case 12:result=StyleTrackerGetTotal(team);break;
    case 11: {
        int value;
        DbMttsGetTeamColumn(handle,0x75667374,&value);result+=value*5;
        DbMttsGetTeamColumn(handle,0x70447374,&value);result+=value;break;
    }
    case 8: {
        int value;
        DbMttsGetTeamColumn(handle,0x74727374,&value);result+=value;
        DbMttsGetTeamColumn(handle,0x74507374,&value);result+=value;
        DbMttsGetTeamColumn(handle,0x64647374,&value);result+=value;
        DbMttsGetTeamColumn(handle,0x69707374,&value);result+=value;
        result+=SumPlayerColumn(team,0x61746467);
        result+=SumPlayerColumn(team,0x72666C67);break;
    }
    case 7: {
        int a=StyleTrackerGetEventCount(team,63),b=StyleTrackerGetEventCount(team,11);
        int c=StyleTrackerGetEventCount(team,42),d=StyleTrackerGetEventCount(team,113);
        int e=StyleTrackerGetEventCount(team,110);result=a+b+c+d+e;break;
    }
    case 6:DbMttsGetTeamColumn(handle,0x72667374,&result);break;
    case 5: {
        int a=StyleTrackerGetEventCount(team,34),b=StyleTrackerGetEventCount(team,46);
        int c=StyleTrackerGetEventCount(team,42);result=a+b+c;break;
    }
    case 4: {
        int a=StyleTrackerGetEventCount(team,57),b=StyleTrackerGetEventCount(team,63);result=a+b;break;
    }
    case 3: {
        int a=StyleTrackerGetEventCount(team,30),b=StyleTrackerGetEventCount(team,31);
        int c=StyleTrackerGetEventCount(team,29);result=a+b+c;break;
    }
    case 2: {
        int value;
        DbMttsGetTeamColumn(handle,0x74727374,&result);
        DbMttsGetTeamColumn(handle,0x74507374,&value);result+=value;
        DbMttsGetTeamColumn(handle,0x64647374,&value);result+=value;break;
    }
    case 1:case 9:result=SumPlayerColumn(team,0x61746467);break;
    case 10:break;
    }
    return result;
}

int MiniGameC::IsBetterTeamStat(int kind, int team, int threshold, int mode)
{
    int other=(team+1)&1;
    int value=GetTeamStat(kind,team);
    int result=1;
    if((mode==0 && value<GetTeamStat(kind,other)) || (mode==1 && value>GetTeamStat(kind,other)))result=0;
    if((mode==0 && value<threshold) || (mode==1 && value>threshold))result=0;
    return result;
}

extern "C" {

void MiniGameDepthEnsureOffense(const int *pValues,int *pOrder,unsigned int count)
{
    int has0=0,has2=0,has3=0,has1=0,has4=0,has5=0,has6=0;
    for(unsigned char i=0;i<count;i++) {
        if(pOrder[0]==pValues[i])has0=1;
        else if(pOrder[2]==pValues[i])has2=1;
        else if(pOrder[3]==pValues[i])has3=1;
        else if(pOrder[1]==pValues[i])has1=1;
        else if(pOrder[4]==pValues[i])has4=1;
        else if(pOrder[5]==pValues[i])has5=1;
        else if(pOrder[6]==pValues[i])has6=1;
    }
    int temp;
    if(!has0) {
        if(has1) {temp=pOrder[0];pOrder[0]=pOrder[1];pOrder[1]=temp;has1=0;}
        else if(has4) {temp=pOrder[0];pOrder[0]=pOrder[4];pOrder[4]=temp;has4=0;}
        else if(has5) {temp=pOrder[0];pOrder[0]=pOrder[5];pOrder[5]=temp;has5=0;}
        else if(has6) {temp=pOrder[0];pOrder[0]=pOrder[6];pOrder[6]=temp;has6=0;}
    }
    if(!has2) {
        if(has1) {temp=pOrder[2];pOrder[2]=pOrder[1];pOrder[1]=temp;has1=0;}
        else if(has6) {temp=pOrder[2];pOrder[2]=pOrder[6];pOrder[6]=temp;has6=0;}
        else if(has4) {temp=pOrder[2];pOrder[2]=pOrder[4];pOrder[4]=temp;has4=0;}
        else if(has5) {temp=pOrder[2];pOrder[2]=pOrder[5];pOrder[5]=temp;has5=0;}
    }
    if(!has3) {
        if(has1) {temp=pOrder[3];pOrder[3]=pOrder[1];pOrder[1]=temp;}
        else if(has6) {temp=pOrder[3];pOrder[3]=pOrder[6];pOrder[6]=temp;}
        else if(has4) {temp=pOrder[3];pOrder[3]=pOrder[4];pOrder[4]=temp;}
        else if(has5) {temp=pOrder[3];pOrder[3]=pOrder[5];pOrder[5]=temp;}
    }
}

void MiniGameDepthEnsureStarters(const int *pValues,int *pOrder,unsigned int count)
{
    int has11=0,has9=0,has13=0,has10=0,has7=0,has12=0,has8=0;
    for(unsigned char i=0;i<count;i++) {
        if(pOrder[11]==pValues[i])has11=1;
        else if(pOrder[13]==pValues[i])has13=1;
        else if(pOrder[9]==pValues[i])has9=1;
        else if(pOrder[10]==pValues[i])has10=1;
        else if(pOrder[7]==pValues[i])has7=1;
        else if(pOrder[12]==pValues[i])has12=1;
        else if(pOrder[8]==pValues[i])has8=1;
    }
    int temp;
    if(!has11) {
        if(has12) {temp=pOrder[11];pOrder[11]=pOrder[12];pOrder[12]=temp;has12=0;}
        else if(has9) {temp=pOrder[11];pOrder[11]=pOrder[9];pOrder[9]=temp;has9=0;}
        else if(has10) {temp=pOrder[11];pOrder[11]=pOrder[10];pOrder[10]=temp;has10=0;}
        else if(has7) {temp=pOrder[11];pOrder[11]=pOrder[7];pOrder[7]=temp;has7=0;}
        else if(has8) {temp=pOrder[11];pOrder[11]=pOrder[8];pOrder[8]=temp;has8=0;}
    }
    if(!has13) {
        if(has12) {temp=pOrder[13];pOrder[13]=pOrder[12];pOrder[12]=temp;}
        else if(has9) {temp=pOrder[13];pOrder[13]=pOrder[9];pOrder[9]=temp;}
        else if(has10) {temp=pOrder[13];pOrder[13]=pOrder[10];pOrder[10]=temp;}
        else if(has7) {temp=pOrder[13];pOrder[13]=pOrder[7];pOrder[7]=temp;}
        else if(has8) {temp=pOrder[13];pOrder[13]=pOrder[8];pOrder[8]=temp;}
    }
}

} /* extern "C" */

int MiniGame2MinuteScrmRulesC::IsTimed()
{return 1;}

int MiniGame2MinuteScrmRulesC::IsWinAwarded()
{return _MiniGame_b2MinuteSecondDrive;}

int MiniGame2MinuteScrmRulesC::GetGameTime()
{return 120;}

void MiniGame2MinuteScrmRulesC::ResetPlaySpot()
{
    ScrmRuleSet::ResetPlaySpot();
    ScrmSetDown(1);
    if(PlayResultGetSummaryKind()==0 || PlayResultGetSummaryKind()==11)ScrmPlaceBallForDrive(1);
    int team=ScrmGetOffenseTeam();
    if(team!=ScrmGetSnapOffense()) {
        ScrmSetOffenseTeam(ScrmGetSnapOffense());
        ScrmPlaceBallForDrive(1);
    }
}

int MiniGame2MinuteScrmRulesC::GetScoreLimit()
{return 0x7FFFFFFF;}

int MiniGame2MinuteScrmRulesC::GetWinner()
{
    int result = 2;
    int first = ScrmGetTeamScore(0);
    int second = ScrmGetTeamScore(1);
    if (_MiniGame_b2MinuteSecondDrive && GameClockGetTimerValue(1) == 0) {
        if (first > second) {
            result = 0;
        } else if (first < second) {
            result = 1;
        }
    } else {
        result = 2;
    }
    return result;
}

void MiniGame2MinuteScrmRulesC::ResetGame(int team)
{
    ScrmRuleSet::ResetGame(team);
    _MiniGame_b2MinuteSecondDrive = 0;
}

void MiniGame2MinuteScrmRulesC::AwardWin(int team)
{
    _MiniGame_b2MinuteSecondDrive = 1;
    unsigned short points;
    if (team == 0) {
        points = ScrmGetTeamScore(1);
    } else {
        points = ScrmGetTeamScore(0);
    }
    int score = points + 1;
    ScrmSetTeamScore(team, score);
    GameInfoSetTeamScore(team, score);
    ClockRuleClearFlags(2048);
    GameClockStopTimer(1);
    GameClockSetTimer(1, 0);
}

void MiniGame2MinutePreGameC::OnEnter(float dt)
{
    PreGamePhase::OnEnter(dt);
    ScrmSetDriveStartDistance(ScrmGetGoalLineY() * 2.0f - 20.0f);
    ScrmSetSetupDepth(ScrmGetOffenseTeam(), 0.0f, 0.0f);
    ScrmSetSetupDepth(ScrmGetDefenseTeam(), 5.0f, 3.0f);
    ScrmSetFirstDownInterval(ScrmGetGoalLineY() * 2.0f);
    ClockRuleSetFlags(2048);
    _MiniGame_b2MinuteSecondDrive = 0;
    ScrmSetOffenseTeam(1);
    _MiniGame_b2MinuteOvertime = 0;
    HudClearEvent71();
    TutorialReleasePause();
}

void MiniGame2MinutePreGameC::OnUpdate(float dt)
{
    if (MsgBoxIsClosed()) {
        PreGamePhase::OnUpdate(dt);
    }
}

void MiniGame2MinutePreGameC::ShowIntroScreen()
{
    if (GameRestartGetFlag() == 0) {
        MsgBoxShow("2 Minute Challenge", _MiniGame_p2MinuteIntro, "|^Done");
    }
}

MiniGameDepthRecord_t _MiniGame_a2MinuteDepth[14] = {
    {0, {0, 0, 0, 0, 0, 0, 10, 0, 0, 0}, 0},
    {1, {8, 8, 5, 10, 10, 5, 0, 0, 10, 0}, 0},
    {2, {8, 8, 5, 10, 10, 5, 0, 0, 10, 0}, 0},
    {3, {8, 8, 5, 10, 10, 5, 0, 0, 10, 0}, 0},
    {4, {8, 8, 5, 10, 10, 5, 0, 0, 10, 0}, 0},
    {5, {8, 8, 5, 10, 10, 5, 0, 0, 10, 0}, 0},
    {6, {8, 8, 5, 10, 10, 5, 0, 0, 10, 0}, 0},
    {7, {8, 8, 5, 10, 10, 5, 0, 0, 10, 0}, 0},
    {8, {8, 8, 5, 10, 10, 5, 0, 0, 10, 0}, 0},
    {9, {8, 8, 5, 10, 10, 5, 0, 0, 10, 0}, 0},
    {10, {8, 8, 5, 10, 10, 5, 0, 0, 10, 0}, 0},
    {11, {8, 8, 5, 10, 10, 5, 0, 0, 10, 0}, 0},
    {12, {8, 8, 5, 10, 10, 5, 0, 0, 10, 0}, 0},
    {13, {8, 8, 5, 10, 10, 5, 0, 0, 10, 0}, 0},
};

int _MiniGame_a2MinuteAwards[19] = {21, 20, 16, 15, 14, 13, 2, 1, 9, 11, 3, 7, 4, 5, 6, 8, 12, 10, 0};

void MiniGame2MinuteGameEndC::OnEnter(float dt)
{
    ClockRuleClearFlags(2048);
    GameClockStopTimer(1);
    MiniGameGetCurrent()->UpdateRecords();
    MiniGameGetCurrent()->AssignTeamAwards(_MiniGame_a2MinuteAwards);
    UISProcessHint(gUISMainInfo, 0x8000003A, 0, 0);
    GameEndPhase::OnEnter(dt);
}

void MiniGame2MinuteGameEndC::OpenSummaryScreen()
{
    PauseOpenScreen(3, 17, -1);
}

void MiniGame2MinuteGameEndC::CloseSummaryScreen()
{
    UISUnloadScreen(gUISMainInfo, 3, 17, 1);
}

void MiniGame2MinutePlayCallC::OnEnter(float dt)
{
    MiniGameBenchPlayersFrom(ScrmGetOffenseTeam(), 3);
    MiniGameBenchPlayersFrom(ScrmGetDefenseTeam(), 2);
    if (PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) != 255) {
        PlayCallPhase::OnEnter(dt);
    } else {
        BallResetToSpot();
    }
}

void MiniGame2MinutePlayCallC::OnUpdate(float dt)
{
    if (PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) != 255) {
        PlayCallPhase::OnUpdate(dt);
    } else {
        int team = ScrmGetOffenseTeam();
        int other = team == 0;
        PlayBookSetFormationType(team, 1);
        PlayBookSetFormationType(other, 11);
        PlayCallScriptRunOffense(0);
        PlayBookLoadCurrentPlay(team);
        PlayBookSetIndices(other, 0, 0, 0);
        PlayBookLoadCurrentPlay(other);
        FormationLineupApplyUser(PlayBookGetTeam(0)->mUnknown40, 0);
        FormationLineupApplyUser(PlayBookGetTeam(1)->mUnknown40, 1);
        PlayCallSetupTeam(team);
        PlayCallSetupTeam(other);
        GamePlaySetMode(2, dt);
    }
    MiniGameGetCurrent()->UpdateCountdown();
}

void MiniGame2MinutePlayCallC::OnExit(float dt)
{
    if (PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) != 255) {
        PlayCallPhase::OnExit(dt);
    } else {
        GameClockStartTimer(0, 10);
        CamGameResumeAll();
        ScrmTeamPlaceInHuddle(ScrmGetOffenseTeam());
        ScrmTeamPlaceInHuddle(ScrmGetDefenseTeam());
        GameClockResumeTimer(1);
        GameClockResumeTimer(0);
        short value = 9 - SyncRandGetRange(0, 5);
        gPreSnapPhase->SetSnapTime(value);
    }
}

int MiniGame2MinutePlayCallC::GetPlayCallTime()
{
    return 10;
}

void MiniGame2MinutePrePlayC::OnEnter(float dt)
{
    MiniGameLineUpPlayers();
    PreSnapPhase::OnEnter(dt);
    MiniGameBenchPlayersFrom(ScrmGetOffenseTeam(), 3);
    MiniGameBenchPlayersFrom(ScrmGetDefenseTeam(), 2);
    short value = 9 - SyncRandGetRange(0, 5);
    gPreSnapPhase->SetSnapTime(value);
    Ball_t *pBall = BallGetCurrent();
    Vec3_t pos;
    BallGetPosition(pBall, &pos);
    BallGiveToPlayer(pBall, PlyrFindNearest(&pos, 0, ScrmGetOffenseTeam()));
}

void MiniGame2MinutePrePlayC::OnUpdate(float dt)
{
    PreSnapPhase::OnUpdate(dt);
    MiniGameGetCurrent()->UpdateCountdown();
    if (GameClockGetTimerValue(1) == 0) {
        ScrmEndPlay();
    }
}

void MiniGame2MinuteDuringPlayC::OnEnter(float dt)
{
    ClockRuleSetFlags(2048);
    LivePlayPhase::OnEnter(dt);
}

void MiniGame2MinuteDuringPlayC::OnUpdate(float dt)
{
    LivePlayPhase::OnUpdate(dt);
    MiniGameGetCurrent()->UpdateCountdown();
    if (AssignPlayHasSlots() && ScrmTestPlayFlag(0) && !ScrmTestPlayFlag(13) && !ScrmTestPlayFlag(1) &&
        !ScrmTestPlayFlag(20)) {
        ScrmEndPlay();
        HudShowAlert("Passer Cannot Run!");
    } else if (ScrmGetOffenseTeam() != ScrmGetSnapOffense()) {
        ScrmEndPlay();
    }
}

int MiniGame2MinutePostPlayC::GetResultText(char *pText)
{
    if (GameClockGetTimerValue(1) != 0 || _MiniGame_b2MinuteSecondDrive != 0) {
        return PostPlayPhase::GetResultText(pText);
    }
    strcpy(pText, "Switch Sides!");
    return 1;
}

void MiniGame2MinutePostPlayC::OnUpdate(float dt)
{
    PostPlayPhase::OnUpdate(dt);
    MiniGameGetCurrent()->UpdateCountdown();
}

void MiniGame2MinutePostPlayC::Finish(float dt)
{
    PlyrMgrClearStates();
    if (InGameOverlayGetState() != 4) {
        InGameOverlayReset();
    }
    if (GameClockGetTimerValue(1)) {
        GamePlaySetMode(5, dt);
    } else {
        int pending = 0;
        ClockRuleClearFlags(2048);
        GameClockStopTimer(1);
        ClockRuleClearFlags(16);
        if (ScrmGetWinner() == 2) {
            if (_MiniGame_b2MinuteSecondDrive) {
                _MiniGame_b2MinuteOvertime = 1;
            }
            if (_MiniGame_b2MinuteOvertime) {
                GameClockSetTimer(1, 30);
            } else {
                GameClockSetTimer(1, 120);
            }
            ScrmSetOffenseTeam(ScrmGetSnapDefense());
            ScrmPlaceBallForDrive(1);
            _MiniGame_b2MinuteSecondDrive = !_MiniGame_b2MinuteSecondDrive;
            GamePlaySetMode(5, 0.0f);
        } else {
            pending = 1;
        }
        if (pending) {
            ClockRuleEndPeriod();
        }
    }
}

char *_MiniGame_p4On4Intro = "4 on 4\n\nThe game rules are a little different than the normal game.  First team to %d points wins this game.  Touchdowns are worth 6 points, and turnovers are worth 3 points each.  The QB only has 5 seconds to pass and cannot run with the ball.";
char *_MiniGame_pPasserCannotRun = "Passer Cannot Run!";
char *_MiniGame_pPassClockExpired = "Pass Clock Expired";
char *_MiniGame_pInsideTheFive = "Inside the Five!";
char *_MiniGame_p3PtTurnover = "3 Pt. Turnover";
char *_MiniGame_pTurnoverTD = "Turnover TD";
unsigned char _MiniGame_b4On4InsideFive = 0;
unsigned char _MiniGame_b4On4ScreenOpen = 0;

MiniGame2MinuteC::MiniGame2MinuteC()
{
    mState.mCount = 14;
    mState.mpRecords = _MiniGame_a2MinuteDepth;
}

MiniGame2MinuteC::~MiniGame2MinuteC()
{
    mState.mCount = 0;
    mState.mpRecords = 0;
}

void MiniGame2MinuteC::Start()
{
    unsigned int i;
    int id;

    mUnknown0 = 13;
    mUnknown4 = 12;
    mState.mUnknownC = 0;
    mpUnknown1C = new (0) MiniGame2MinuteData;
    mpUnknown1C->mUnknown1C = GameOptionsGet(14);
    if (mpUnknown1C->mUnknown1C != 0) {
        GameOptionsSet(14, 0);
    }
    PreGameSetPhase(&mpUnknown1C->mUnknown0);
    PlayCallSetPhase(&mpUnknown1C->mUnknown4);
    PreSnapSetPhase(&mpUnknown1C->mUnknown8);
    LivePlayPhaseSetActive(&mpUnknown1C->mUnknownC);
    PostPlaySetPhase(&mpUnknown1C->mUnknown10);
    GameEndSetPhase(&mpUnknown1C->mUnknown14);
    mpUnknown1C->mUnknown18.ResetGame(2);
    ScrmSetRuleSet(&mpUnknown1C->mUnknown18);
    mpUnknown1C->mUnknown38 = GameOptionsGet(19);
    if (mpUnknown1C->mUnknown38 != 0) {
        GameOptionsSet(19, 0);
    }
    id = 0;
    for (i = 0; i < 2; i++) {
        PlayerCursor cursor;
        PlayerCursorQuery desc;
        desc.mUnknown0 = 0;
        desc.mUnknown4 = 1;
        desc.mUnknown12 = 0;
        desc.mUnknown8 = i;
        PlayerCursorOpenDefault(&cursor, &desc);
        if (DepthChartGetEntry(i, 0, &id)) {
            PlayerDbSeekOriginalId(&cursor, id, 0);
            id = PlayerDbGetId(&cursor);
        }
        mpUnknown1C->mUnknown20[i][0] = id;
        if (DepthChartGetEntry(i, 2, &id)) {
            PlayerDbSeekOriginalId(&cursor, id, 0);
            id = PlayerDbGetId(&cursor);
        }
        mpUnknown1C->mUnknown20[i][1] = id;
        if (DepthChartGetEntry(i, 3, &id)) {
            PlayerDbSeekOriginalId(&cursor, id, 0);
            id = PlayerDbGetId(&cursor);
        }
        mpUnknown1C->mUnknown20[i][2] = id;
        PlayerCursorClose(&cursor);
    }
}

void MiniGame2MinuteC::Stop()
{
    if (mpUnknown1C->mUnknown38 != 0) {
        GameOptionsSet(19, 1);
    }
    PreGameSetPhase(0);
    PlayCallSetPhase(0);
    PreSnapSetPhase(0);
    LivePlayPhaseSetActive(0);
    PostPlaySetPhase(0);
    GameEndSetPhase(0);
    if (mpUnknown1C->mUnknown1C != 0) {
        GameOptionsSet(14, mpUnknown1C->mUnknown1C);
    }
    ScrmSetRuleSet(0);
    delete mpUnknown1C;
    mpUnknown1C = 0;
}

int MiniGame2MinuteC::GetPlayType(int a)
{
    return 2;
}

int MiniGame2MinuteC::GetActivePlayerCount(int team)
{
    if (team == ScrmGetOffenseTeam()) {
        return 3;
    }
    return 2;
}

void MiniGame2MinuteC::FillDepthChart(int value, int *pList, int *pIds)
{
    AutoDepthFillChart(value, pList, pIds);
    MiniGameDepthEnsureOffense(pList, pIds, 3);
    MiniGameDepthEnsureStarters(pList, pIds, 3);
}

void MiniGame2MinuteC::AutoFillDepthChart(int value, int *pList, int *pIds, unsigned int count, int slot)
{
    AutoDepthFillChart(value, pList, pIds);
    int first = pList[0];
    switch (slot) {
    case 0:
    case 2:
    case 3:
        break;
    default:
        slot = 3;
        break;
    }
    for (unsigned char i = 0; i < 7; i++) {
        if (pIds[i] == first) {
            pIds[i] = pIds[slot];
            pIds[slot] = first;
            break;
        }
    }
    MiniGameDepthEnsureOffense(pList, pIds, count);
    int values[3];
    values[0] = pIds[0];
    values[1] = pIds[2];
    values[2] = pIds[3];
    MiniGameDepthEnsureStarters(values, pIds, 3);
}

extern "C" {

void MiniGame2MinuteGetTeamStats(MiniGame2MinuteC *p, int team, MiniGame2MinuteTeamStats_t *pStats)
{
    int value = 0;
    int handle = GameInfoGetTeamId(team);
    for (unsigned char i = 0; i < 3; i++) {
        pStats->mpPlayers[i] = PlyrFindById(p->mpUnknown1C->mUnknown20[team][i]);
    }
    pStats->mValues[0] = ScrmGetTeamScore((unsigned char)team);
    DbMttsGetTeamColumn(handle, 0x74727374, &value);
    pStats->mValues[1] += value;
    DbMttsGetTeamColumn(handle, 0x74507374, &value);
    pStats->mValues[1] += value;
    DbMttsGetTeamColumn(handle, 0x64647374, &value);
    pStats->mValues[1] += value;
    DbMttsGetTeamColumn(handle, 0x69447374, &value);
    pStats->mValues[3] = value;
    DbMttsGetTeamColumn(handle, 0x72667374, &value);
    pStats->mValues[2] = value;
}

} /* extern "C" */

int MiniGame2MinuteC::CheckTeamAward(int team, int kind)
{
    int result = 0;
    switch (kind) {
    case 16:
        if (ScrmGetTeamScore(team) >= ScrmGetTeamScore((team + 1) & 1) - 3 && IsBetterTeamStat(2, team, 100, 1)) {
            result = 1;
        }
        break;
    case 20:
        if (ScrmGetTeamScore(team) > 99) {
            result = 1;
        }
        break;
    case 21:
        if (ScrmGetTeamScore(team) < 0) {
            result = 1;
        }
        break;
    default:
        result = MiniGameC::CheckTeamAward(team, kind);
        break;
    }
    return result;
}

int MiniGame2MinuteC::GetTeamStat(int kind, int team)
{
    switch (kind) {
    case 16:
    case 20:
    case 21:
        return ScrmGetTeamScore(team);
    default:
        return MiniGameC::GetTeamStat(kind, team);
    }
}

int MiniGame2MinuteC::AllowsHotspotEffects()
{
    return 0;
}

extern "C" {

int MiniGame4On4IsPassOnly(void)
{
    return 0;
}

void MiniGame4On4DepthEnsureOffense(const int *pValues, int *pOrder, unsigned int count)
{
    int has0 = 0, has2 = 0, has3 = 0, has1 = 0, has4 = 0, has5 = 0, has6 = 0;
    for (unsigned char i = 0; i < count; i++) {
        if (pOrder[0] == pValues[i]) {
            has0 = 1;
        } else if (pOrder[2] == pValues[i]) {
            has2 = 1;
        } else if (pOrder[3] == pValues[i]) {
            has3 = 1;
        } else if (pOrder[1] == pValues[i]) {
            has1 = 1;
        } else if (pOrder[4] == pValues[i]) {
            has4 = 1;
        } else if (pOrder[5] == pValues[i]) {
            has5 = 1;
        } else if (pOrder[6] == pValues[i]) {
            has6 = 1;
        }
    }
    int temp;
    if (!has0) {
        if (has4) {
            temp = pOrder[0];
            pOrder[0] = pOrder[4];
            pOrder[4] = temp;
            has4 = 0;
        } else if (has5) {
            temp = pOrder[0];
            pOrder[0] = pOrder[5];
            pOrder[5] = temp;
            has5 = 0;
        } else if (has6) {
            temp = pOrder[0];
            pOrder[0] = pOrder[6];
            pOrder[6] = temp;
            has6 = 0;
        }
    }
    if (!has2) {
        if (has4) {
            temp = pOrder[2];
            pOrder[2] = pOrder[4];
            pOrder[4] = temp;
            has4 = 0;
        } else if (has5) {
            temp = pOrder[2];
            pOrder[2] = pOrder[5];
            pOrder[5] = temp;
            has5 = 0;
        } else if (has6) {
            temp = pOrder[2];
            pOrder[2] = pOrder[6];
            pOrder[6] = temp;
            has6 = 0;
        }
    }
    if (!has3) {
        if (has4) {
            temp = pOrder[3];
            pOrder[3] = pOrder[4];
            pOrder[4] = temp;
            has4 = 0;
        } else if (has5) {
            temp = pOrder[3];
            pOrder[3] = pOrder[5];
            pOrder[5] = temp;
            has5 = 0;
        } else if (has6) {
            temp = pOrder[3];
            pOrder[3] = pOrder[6];
            pOrder[6] = temp;
            has6 = 0;
        }
    }
    if (!has1) {
        if (has4) {
            temp = pOrder[1];
            pOrder[1] = pOrder[4];
            pOrder[4] = temp;
        } else if (has5) {
            temp = pOrder[1];
            pOrder[1] = pOrder[5];
            pOrder[5] = temp;
        } else if (has6) {
            temp = pOrder[1];
            pOrder[1] = pOrder[6];
            pOrder[6] = temp;
        }
    }
}

void MiniGame4On4DepthEnsureDefense(const int *pValues, int *pOrder, unsigned int count)
{
    int has11 = 0, has9 = 0, has13 = 0, has10 = 0, has7 = 0, has12 = 0, has8 = 0;
    for (unsigned char i = 0; i < count; i++) {
        if (pOrder[11] == pValues[i]) {
            has11 = 1;
        } else if (pOrder[9] == pValues[i]) {
            has9 = 1;
        } else if (pOrder[13] == pValues[i]) {
            has13 = 1;
        } else if (pOrder[10] == pValues[i]) {
            has10 = 1;
        } else if (pOrder[7] == pValues[i]) {
            has7 = 1;
        } else if (pOrder[12] == pValues[i]) {
            has12 = 1;
        } else if (pOrder[8] == pValues[i]) {
            has8 = 1;
        }
    }
    int temp;
    if (!has11) {
        if (has7) {
            temp = pOrder[11];
            pOrder[11] = pOrder[7];
            pOrder[7] = temp;
            has7 = 0;
        } else if (has12) {
            temp = pOrder[11];
            pOrder[11] = pOrder[12];
            pOrder[12] = temp;
            has12 = 0;
        } else if (has8) {
            temp = pOrder[11];
            pOrder[11] = pOrder[8];
            pOrder[8] = temp;
            has8 = 0;
        }
    }
    if (!has9) {
        if (has7) {
            temp = pOrder[9];
            pOrder[9] = pOrder[7];
            pOrder[7] = temp;
            has7 = 0;
        } else if (has12) {
            temp = pOrder[9];
            pOrder[9] = pOrder[12];
            pOrder[12] = temp;
            has12 = 0;
        } else if (has8) {
            temp = pOrder[9];
            pOrder[9] = pOrder[8];
            pOrder[8] = temp;
            has8 = 0;
        }
    }
    if (!has13) {
        if (has7) {
            temp = pOrder[13];
            pOrder[13] = pOrder[7];
            pOrder[7] = temp;
            has7 = 0;
        } else if (has12) {
            temp = pOrder[13];
            pOrder[13] = pOrder[12];
            pOrder[12] = temp;
            has12 = 0;
        } else if (has8) {
            temp = pOrder[13];
            pOrder[13] = pOrder[8];
            pOrder[8] = temp;
            has8 = 0;
        }
    }
    if (!has10) {
        if (has7) {
            temp = pOrder[10];
            pOrder[10] = pOrder[7];
            pOrder[7] = temp;
        } else if (has12) {
            temp = pOrder[10];
            pOrder[10] = pOrder[12];
            pOrder[12] = temp;
        } else if (has8) {
            temp = pOrder[10];
            pOrder[10] = pOrder[8];
            pOrder[8] = temp;
        }
    }
}

} /* extern "C" */

void MiniGame4On4PlayCallC::OnEnter(float dt)
{
    PlayCallPhase::OnEnter(dt);
    MiniGameBenchPlayersFrom(0, 4);
    MiniGameBenchPlayersFrom(1, 4);
}

int MiniGame4On4ScrmRulesC::GetTeamSize()
{
    return 4;
}

int MiniGame4On4ScrmRulesC::AllowsPrediction()
{
    return 1;
}

void MiniGame4On4PostPlayC::OnEnter(float dt)
{
    PostPlayPhase::OnEnter(dt);
    GameClockStopTimer(5);
}

void MiniGame4On4PostPlayC::ShowResultText()
{
    char text[32];
    int changed = PostPlayPhase::GetResultText(text);
    if (PlayResultGetSummaryKind() == 14) {
        changed = 1;
        strcpy(text, _MiniGame_pTurnoverTD);
    } else if (ScrmGetOffenseTeam() != ScrmGetSnapOffense()) {
        changed = 1;
        strcpy(text, _MiniGame_p3PtTurnover);
    }
    if (changed) {
        PostPlayAnnounceResult(this, text);
    }
}

void MiniGame4On4PostPlayC::OnUpdate(float dt)
{
    PostPlayPhase::OnUpdate(dt);
    if ((unsigned char)PostPlayIsReplayAllowed(gPostPlayPhase)) {
        if (MiniGame4On4IsPassOnly()) {
            if (!_MiniGame_b4On4InsideFive) {
                HudShowAlert(_MiniGame_pInsideTheFive);
                _MiniGame_b4On4InsideFive = 1;
            }
        } else {
            _MiniGame_b4On4InsideFive = 0;
        }
    }
}

void MiniGame4On4DuringPlayC::OnEnter(float dt)
{
    LivePlayPhase::OnEnter(dt);
    if (GamebreakerSceneIsQueued() == 0) {
        GameClockStartTimer(5, 0);
    }
    unsigned char blocked = 0;
    if ((GamebreakerIsActive(0) && GamebreakerGetLevel(0) == 2) || (GamebreakerIsActive(1) && GamebreakerGetLevel(1) == 2)) {
        blocked = 1;
    }
    mUnknown4 = blocked;
}

void MiniGame4On4DuringPlayC::OnUpdate(float dt)
{
    int clear = 1;
    LivePlayPhase::OnUpdate(dt);
    if (GamebreakerSceneIsQueued() == 0) {
        unsigned char i;
        for (i = 0; i <= 6; i++) {
            PlyrInfo_t *pPlayer = PlyrGet(ScrmGetOffenseTeam(), i);
            if (PlyrStateQueueFind(0, pPlayer->mpState, 18, 0xFFFF) != 0xFFFF) {
                clear = 0;
            }
            if (PlyrStateQueueFind(0, pPlayer->mpState, 26, 0xFFFF) != 0xFFFF) {
                clear = 0;
            }
        }
        if (clear || ScrmTestPlayFlag(13) || ScrmTestPlayFlag(1)) {
            GameClockStopTimer(5);
        }
        PlyrInfo_t *pCarrier = BallGetCurrentHolder();
        int special = 0;
        if (pCarrier) {
            special = pCarrier->mpState->mId == 16;
        }
        if (AssignPlayHasSlots() && ScrmTestPlayFlag(0) && !ScrmTestPlayFlag(13) && !ScrmTestPlayFlag(1) &&
            !ScrmTestPlayFlag(20) && !mUnknown4 && !special) {
            ScrmEndPlay();
            HudShowAlert(_MiniGame_pPasserCannotRun);
        } else if (ScrmGetOffenseTeam() != ScrmGetSnapOffense()) {
            ScrmEndPlay();
        } else if (GameClockGetTimerValue(5) == 0 && !mUnknown4) {
            ScrmEndPlay();
            HudShowAlert(_MiniGame_pPassClockExpired);
        }
    }
}

void MiniGame4On4PrePlayC::OnEnter(float dt)
{
    MiniGameLineUpPlayers();
    PreSnapPhase::OnEnter(dt);
    MiniGameBenchPlayersFrom(0, 4);
    MiniGameBenchPlayersFrom(1, 4);
    GameClockSetTimer(5, 5);
}

void MiniGame4On4PreGameC::OnEnter(float dt)
{
    PreGamePhase::OnEnter(dt);
    ScrmSetDriveStartDistance(5.0f);
    ScrmSetSetupDepth(ScrmGetOffenseTeam(), 0.0f, 0.0f);
    ScrmSetSetupDepth(ScrmGetDefenseTeam(), 3.0f, 0.0f);
    ScrmSetFirstDownInterval(ScrmGetGoalLineY());
    GameClockSetTimer(5, 5);
    _MiniGame_b4On4InsideFive = 1;
    _MiniGame_b4On4ScreenOpen = 0;
    TutorialReleasePause();
}

void MiniGame4On4PreGameC::OnUpdate(float dt)
{
    if (MsgBoxIsClosed()) {
        if (!_MiniGame_b4On4ScreenOpen && GameRestartGetFlag() == 0) {
            UISLoadScreen(gUISMainInfo, 3, 8, 0, 0);
            _MiniGame_b4On4ScreenOpen = 1;
        }
        PreGamePhase::OnUpdate(dt);
    }
}

MiniGameDepthRecord_t _MiniGame_a4On4Depth[14] = {
    {0, {0, 0, 6, 0, 2, 0, 10, 0, 0, 0}, 0},
    {4, {6, 0, 9, 3, 7, 4, 0, 3, 4, 3}, 0},
    {5, {8, 6, 6, 8, 10, 6, 0, 0, 6, 0}, 0},
    {6, {6, 6, 6, 6, 10, 6, 0, 0, 8, 0}, 0},
    {1, {6, 0, 10, 6, 6, 0, 0, 0, 0, 0}, 0},
    {2, {6, 8, 4, 8, 10, 6, 0, 0, 0, 0}, 0},
    {3, {4, 4, 6, 8, 8, 0, 0, 6, 0, 0}, 0},
    {7, {4, 0, 6, 8, 10, 6, 0, 0, 8, 0}, 0},
    {8, {4, 0, 0, 0, 10, 6, 0, 0, 8, 0}, 0},
    {9, {0, 0, 0, 0, 2, 2, 10, 0, 0, 0}, 0},
    {10, {0, 2, 0, 0, 8, 10, 0, 0, 6, 0}, 0},
    {11, {0, 8, 0, 0, 10, 6, 0, 0, 8, 0}, 0},
    {12, {4, 0, 0, 0, 10, 6, 0, 0, 8, 0}, 0},
    {13, {0, 6, 0, 0, 10, 6, 0, 0, 8, 0}, 0},
};

MiniGameDepthRecord_t _MiniGame_a4On4AutoDepth[14] = {
    {0, {0, 0, 0, 0, 0, 0, 10, 0, 0, 0}, 0},
    {4, {6, 0, 9, 3, 7, 4, 0, 3, 4, 3}, 0},
    {5, {8, 6, 6, 8, 10, 6, 0, 0, 6, 0}, 0},
    {6, {6, 6, 6, 6, 10, 6, 0, 0, 8, 0}, 0},
    {1, {6, 0, 10, 6, 6, 0, 0, 0, 0, 0}, 0},
    {2, {6, 8, 4, 8, 10, 6, 0, 0, 0, 0}, 0},
    {3, {4, 4, 6, 8, 8, 0, 0, 6, 0, 0}, 0},
    {7, {4, 0, 6, 8, 10, 6, 0, 0, 8, 0}, 0},
    {8, {4, 0, 0, 0, 10, 6, 0, 0, 8, 0}, 0},
    {9, {0, 0, 0, 0, 2, 2, 10, 0, 0, 0}, 0},
    {10, {0, 2, 0, 0, 8, 10, 0, 0, 6, 0}, 0},
    {11, {0, 8, 0, 0, 10, 6, 0, 0, 8, 0}, 0},
    {12, {4, 0, 0, 0, 10, 6, 0, 0, 8, 0}, 0},
    {13, {0, 6, 0, 0, 10, 6, 0, 0, 8, 0}, 0},
};

MiniGame4On4C::MiniGame4On4C()
{
    mpUnknown1C = 0;
    mUnknown20 = -1;
    mState.mCount = 14;
    mState.mpRecords = _MiniGame_a4On4Depth;
}

void MiniGame4On4C::Start()
{
    mUnknown0 = 10;
    mUnknown4 = 9;
    mpUnknown1C = new (0) MiniGame4On4Data;
    mpUnknown1C->mUnknown20 = GameOptionsGet(14);
    if (mpUnknown1C->mUnknown20 != 0) {
        GameOptionsSet(14, 0);
    }
    if (mUnknown20 != -1) {
        mpUnknown1C->mUnknown24 = GameOptionsGet(1);
        GameOptionsSet(1, mUnknown20);
    } else {
        mpUnknown1C->mUnknown24 = -1;
    }
    PreGameSetPhase(&mpUnknown1C->mUnknown0);
    PlayCallSetPhase(&mpUnknown1C->mUnknown4);
    PreSnapSetPhase(&mpUnknown1C->mUnknown8);
    LivePlayPhaseSetActive(&mpUnknown1C->mUnknownC);
    PostPlaySetPhase(&mpUnknown1C->mUnknown14);
    GameEndSetPhase(&mpUnknown1C->mUnknown1C);
    mpUnknown1C->mUnknown18.ResetGame(2);
    ScrmSetRuleSet(&mpUnknown1C->mUnknown18);
}

void MiniGame4On4PreGameC::ShowIntroScreen()
{
    char text[300];

    if (GameRestartGetFlag() == 0) {
        int value = GameOptionsGet(1);
        snprintf(text, sizeof(text), _MiniGame_p4On4Intro, value);
        MsgBoxShow("4 on 4", text, "|^Done");
    }
}

char *_MiniGame_pCrushCarrierIntro = "Crush the Carrier\n\nScore more points than your opponents to win the game.  You'll earn the most points by Stylin' and holding onto the ball.  Keep in mind that tackles are worth big points too.";
int _MiniGame_iCrushCarrierTime = 0;
int _MiniGame_iCrushCarrierHoldStart = 0;
PlyrInfo_t *_MiniGame_pCrushCarrierHolder = 0;

void MiniGame4On4PreGameC::HideIntroScreen()
{
    if (_MiniGame_b4On4ScreenOpen) {
        UISUnloadScreen(gUISMainInfo, 3, 8, 1);
        _MiniGame_b4On4ScreenOpen = 0;
    }
}

int _MiniGame_a4On4Awards[16] = {41, 15, 14, 13, 12, 11, 9, 7, 6, 5, 4, 3, 2, 1, 10, 0};

void MiniGame4On4GameEndC::OnEnter(float dt)
{
    ClockRuleClearFlags(2048);
    GameClockStopTimer(1);
    MiniGameGetCurrent()->UpdateRecords();
    MiniGameGetCurrent()->AssignTeamAwards(_MiniGame_a4On4Awards);
    UISProcessHint(gUISMainInfo, 0x8000003A, 0, 0);
    GameEndPhase::OnEnter(dt);
}

void MiniGame4On4GameEndC::OpenSummaryScreen()
{
    PauseOpenScreen(3, 24, -1);
}

void MiniGame4On4GameEndC::CloseSummaryScreen()
{
    UISUnloadScreen(gUISMainInfo, 3, 24, 1);
}

void MiniGame4On4C::Stop()
{
    PreGameSetPhase(0);
    PlayCallSetPhase(0);
    PreSnapSetPhase(0);
    LivePlayPhaseSetActive(0);
    PostPlaySetPhase(0);
    GameEndSetPhase(0);
    if (mpUnknown1C->mUnknown20 != 0) {
        GameOptionsSet(14, mpUnknown1C->mUnknown20);
    }
    if (mpUnknown1C->mUnknown24 != -1) {
        GameOptionsSet(1, mpUnknown1C->mUnknown24);
    }
    mUnknown20 = -1;
    ScrmSetRuleSet(0);
    delete mpUnknown1C;
    mpUnknown1C = 0;
}

unsigned int MiniGame4On4C::GetRosterPlayerCount()
{
    return 7;
}

unsigned int MiniGame4On4C::GetTeamPlayerCount(int team)
{
    return 7;
}

int MiniGame4On4C::GetActivePlayerCount(int team)
{
    return 4;
}

int MiniGame4On4C::GetTotalPlayerCount()
{
    return 14;
}

int MiniGame4On4C::GetPlayType(int a)
{
    int result = 0;
    if (MiniGame4On4IsPassOnly()) {
        result = 2;
    }
    return result;
}

void MiniGame4On4C::FillDepthChart(int value, int *pList, int *pIds)
{
    AutoDepthFillChart(value, pList, pIds);
    MiniGame4On4DepthEnsureOffense(pList, pIds, 4);
    MiniGame4On4DepthEnsureDefense(pList, pIds, 4);
}

void MiniGame4On4C::AutoFillDepthChart(int value, int *list, int *ids, unsigned int count, int b)
{
    mState.mpRecords = _MiniGame_a4On4AutoDepth;
    AutoDepthFillChart(value, list, ids);
    mState.mpRecords = _MiniGame_a4On4Depth;
    int first = list[0];
    int offense;
    switch (b) {
    case 0:
    case 1:
    case 2:
    case 3:
        offense = 1;
        break;
    case 9:
    case 10:
    case 11:
    case 13:
        offense = 0;
        break;
    default:
        b = 3;
        offense = 1;
        break;
    }
    unsigned char i;
    int values[4];
    if (offense) {
        for (i = 0; i <= 6; i++) {
            if (ids[i] == first) {
                switch (i) {
                case 0:
                case 1:
                case 2:
                case 3:
                    break;
                default:
                    ids[i] = ids[b];
                    ids[b] = first;
                    break;
                }
            }
        }
        MiniGame4On4DepthEnsureOffense(list, ids, count);
        values[0] = ids[0];
        values[1] = ids[2];
        values[2] = ids[3];
        values[3] = ids[1];
        MiniGame4On4DepthEnsureDefense(values, ids, 4);
    } else {
        for (i = 7; i <= 13; i++) {
            if (ids[i] == first) {
                switch (i) {
                case 9:
                case 10:
                case 11:
                case 13:
                    break;
                default:
                    ids[i] = ids[b];
                    ids[b] = first;
                    break;
                }
            }
        }
        MiniGame4On4DepthEnsureDefense(list, ids, count);
        values[0] = ids[11];
        values[1] = ids[9];
        values[2] = ids[13];
        values[3] = ids[10];
        MiniGame4On4DepthEnsureOffense(values, ids, 4);
    }
}

extern "C" {

void MiniGame4On4GetTeamStats(MiniGameC *p, int team, MiniGame4On4TeamStats_t *pStats)
{
    int ids[4];
    PlayerCursor cursor;
    int id = 0;
    int found = 0;
    int handle = GameInfoGetTeamId(team);
    int value = 0;
    PlayerCursorOpenDefault(&cursor, 0);
    found = DepthChartGetEntry(team, 0, &id);
    if (found) {
        PlayerDbSeekOriginalId(&cursor, id, 0);
        id = PlayerDbGetId(&cursor);
    }
    ids[0] = id;
    found = DepthChartGetEntry(team, 2, &id);
    if (found) {
        PlayerDbSeekOriginalId(&cursor, id, 0);
        id = PlayerDbGetId(&cursor);
    }
    ids[1] = id;
    found = DepthChartGetEntry(team, 3, &id);
    if (found) {
        PlayerDbSeekOriginalId(&cursor, id, 0);
        id = PlayerDbGetId(&cursor);
    }
    ids[2] = id;
    found = DepthChartGetEntry(team, 1, &id);
    if (found) {
        PlayerDbSeekOriginalId(&cursor, id, 0);
        id = PlayerDbGetId(&cursor);
    }
    ids[3] = id;
    PlayerCursorClose(&cursor);
    for (unsigned char i = 0; i < 4; i++) {
        pStats->mpPlayers[i] = PlyrFindById(ids[i]);
    }
    pStats->mValues[0] = ScrmGetTeamScore((unsigned char)team);
    DbMttsGetTeamColumn(handle, 0x74727374, &value);
    pStats->mValues[1] += value;
    DbMttsGetTeamColumn(handle, 0x74507374, &value);
    pStats->mValues[1] += value;
    DbMttsGetTeamColumn(handle, 0x64647374, &value);
    pStats->mValues[1] += value;
    DbMttsGetTeamColumn(handle, 0x69447374, &value);
    pStats->mValues[3] = value;
    pStats->mValues[2] = p->SumPlayerColumn(team, 0x61746467);
}

} /* extern "C" */

void MiniGame4On4C::ResetPlayTimer()
{
    if (MiniGameGetType() == 4) {
        GameClockStopTimer(5);
        GameClockSetTimer(5, 5);
    }
}

int MiniGame4On4C::CheckTeamAward(int team, int kind)
{
    int result;
    if (kind == 41) {
        result = IsBetterTeamStat(41, team, 1, 0);
    } else {
        result = MiniGameC::CheckTeamAward(team, kind);
    }
    return result;
}

int MiniGame4On4C::GetTeamStat(int kind, int team)
{
    int result;
    if (kind == 41) {
        result = StyleTrackerGetEventCount(team, 101);
    } else {
        result = MiniGameC::GetTeamStat(kind, team);
    }
    return result;
}

void MiniGame4On4C::SetOption(int a, int b)
{
    if (a == 0) {
        mUnknown20 = b;
    }
}

extern "C" {

void MiniGameCrushCarrierSortScoreUp(unsigned short index)
{
    for (; index != 0; index--) {
        if (MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[index].mUnknown4 >
            MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[index - 1].mUnknown4) {
            MiniGameCrushCarrierScore temp = MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[index];
            MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[index] = MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[index - 1];
            MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[index - 1] = temp;
        } else {
            break;
        }
    }
}

void MiniGameCrushCarrierAddScore(PlyrInfo_t *p, int kind, int value)
{
    unsigned short i;
    for (i = 0; i <= 5; i++) {
        if (MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown0 == p->mUnknown2908) {
            MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown4 += value;
            break;
        }
    }
    MiniGameCrushCarrierSortScoreUp(i);
}

void MiniGameCrushCarrierStyleAward(int kind, int unused, const char *pText, int value, int addValue, int d, int addText)
{
    int credit = 0;
    PlyrInfo_t *pFirst = 0;
    PlyrInfo_t *pSecond = 0;
    int statA = 11;
    int statB = 11;
    switch (kind) {
    case 29:
        statA = 3;
        credit = 1;
        break;
    case 27:
    case 28:
    case 32:
    case 33:
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
    case 44:
    case 45:
    case 48:
    case 49:
    case 55:
    case 56:
    case 58:
    case 59:
    case 61:
    case 62:
    case 64:
    case 65:
    case 66:
    case 108:
        credit = 1;
        break;
    case 30:
    case 31:
        statA = 2;
        credit = 1;
        break;
    case 34:
    case 35:
    case 46:
    case 47:
    case 50:
    case 51:
    case 109:
    case 111:
        statA = 5;
        credit = 1;
        break;
    case 42:
    case 43:
    case 110:
        statA = 5;
        statB = 6;
        credit = 1;
        break;
    case 57:
    case 60:
    case 112:
        statA = 4;
        credit = 1;
        break;
    case 63:
    case 113:
        statA = 4;
        statB = 6;
        credit = 1;
        break;
    case 86:
    case 87:
    case 88:
    case 89:
        statA = 1;
        credit = 1;
        break;
    case 78:
    case 84:
    case 85:
    case 96:
    case 98:
    case 120: {
        PlyrInfo_t *pBallPlayer = BallGetCurrentLastHolder();
        if (pBallPlayer) {
            if (pBallPlayer->mpState->mId == 16) {
                for (unsigned short i = 0; i <= 4; i++) {
                    if (!pFirst) {
                        pFirst = PlyrGet(0, i);
                        if (pBallPlayer->mpState->mUnknown3[0] != i && pFirst->mpState->mId != 17) {
                            pFirst = 0;
                        } else {
                            MiniGameCrushCarrierAddStat(MiniGameGetCurrent(), pFirst, 0, 1);
                        }
                    } else if (!pSecond) {
                        pSecond = PlyrGet(0, i);
                        if (pBallPlayer->mpState->mUnknown3[0] != i && pSecond->mpState->mId != 17) {
                            pSecond = 0;
                        } else {
                            MiniGameCrushCarrierAddStat(MiniGameGetCurrent(), pSecond, 0, 1);
                        }
                    } else {
                        break;
                    }
                }
            } else if (pBallPlayer->mUnknown560.mUnknown48) {
                pFirst = PlyrRefGetPlayer(&pBallPlayer->mUnknown560.mUnknown48);
                MiniGameCrushCarrierAddStat(MiniGameGetCurrent(), pFirst, 0, 1);
            }
        }
        MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mUnknown18.mpUnknown8 = pFirst;
        break;
    }
    }
    if (credit == 1) {
        pFirst = BallGetCurrentHolder();
        if (!pFirst) {
            pFirst = BallGetCurrentLastHolder();
        }
        if (statA != 11) {
            MiniGameCrushCarrierAddStat(MiniGameGetCurrent(), pFirst, statA, 1);
        }
        if (statB != 11) {
            MiniGameCrushCarrierAddStat(MiniGameGetCurrent(), pFirst, statB, 1);
        }
    }
    if (pFirst) {
        if (pSecond) {
            value /= 2;
        }
        if (addValue) {
            MiniGameCrushCarrierAddScore(pFirst, kind, value);
        }
        if (addText) {
            HudShowPlayerPopup(pFirst, pFirst->mIdBytes[2], pText, value, d);
        }
        if (pSecond) {
            if (addValue) {
                MiniGameCrushCarrierAddScore(pSecond, kind, value);
            }
            if (addText) {
                HudShowPlayerPopup(pSecond, pSecond->mIdBytes[2], pText, value, d);
            }
        }
    }
}

void PlaceSixPlayerFormation(void)
{
    unsigned int first = SyncRandGetRange(0, 6);
    float sectorWidth = 60.0f;
    PlyrInfo_t *pPlayer = PlyrGet(1, 0);
    PlyrStateQueueExitAndClear(0, pPlayer->mpState, pPlayer);
    PlyrClearPendingMsg(pPlayer, 0);
    pPlayer->mMotion.mPos.mX = 0.0f;
    pPlayer->mMotion.mPos.mY = 0.0f;
    int sectorAngle = (int)(sectorWidth * 46603.378f);
    // FAKEMATCH: never-compiled 1.0f store (deleted by the first jump pass, before cse) only creates the 1.0f
    // literal-pool entry here, ahead of the 2^31 entry of the unsigned conversion below, as in the target's
    // .rodata (60.0, 0.0, 46603.378, 1.0, 2^31, 2^52, 8.0); the real store stays last (Xbox 0x13BFB0 order).
    if (0) {
        pPlayer->mUnknown512.mUnknown0 = 1.0f;
    }
    int angle = (first * sectorAngle + ((unsigned int)(-(sectorWidth / 2) * 46603.378f) & 0xFFFFFF)) & 0xFFFFFF;
    pPlayer->mMotion.mFacing = angle;
    pPlayer->mUnknown512.mUnknown14 = 1;
    pPlayer->mUnknown512.mUnknown8 = angle;
    pPlayer->mUnknown512.mUnknown4 = angle;
    pPlayer->mUnknown512.mUnknown0 = 1.0f;

    for (unsigned char i = 0; i <= 4; i++) {
        PlyrInfo_t *pPlayer = PlyrGet(0, i);
        PlyrStateQueueExitAndClear(0, pPlayer->mpState, pPlayer);
        PlyrClearPendingMsg(pPlayer, 0);
        unsigned int sector = (i + first) % 6;
        unsigned int spread = SyncRandGetRange(0, 2);
        float radius = spread + 8.0f;
        float degrees = sector * sectorWidth + SyncRandGetRange(0, (unsigned int)sectorWidth);
        Vec2FromAngle(&pPlayer->mMotion.mPos.mX, (int)(degrees * 46603.378f), radius);
        pPlayer->mMotion.mPos.mX = pPlayer->mMotion.mPos.mX < -ScrmGetSidelineX() ? -ScrmGetSidelineX() :
            (pPlayer->mMotion.mPos.mX > ScrmGetSidelineX() ? ScrmGetSidelineX() : pPlayer->mMotion.mPos.mX);
        pPlayer->mMotion.mPos.mY = pPlayer->mMotion.mPos.mY < -ScrmGetGoalLineY() ? -ScrmGetGoalLineY() :
            (pPlayer->mMotion.mPos.mY > ScrmGetGoalLineY() ? ScrmGetGoalLineY() : pPlayer->mMotion.mPos.mY);
        int angle = ((int)(degrees * 46603.378f) + 0x800000) & 0xFFFFFF;
        pPlayer->mMotion.mFacing = angle;
        pPlayer->mUnknown512.mUnknown8 = angle;
        pPlayer->mUnknown512.mUnknown14 = 1;
        pPlayer->mUnknown512.mUnknown4 = angle;
        pPlayer->mUnknown512.mUnknown0 = 1.0f;
    }
}

void RefreshSixPlayerScoreRows(void *p)
{
    for (unsigned char i = 0; i <= 5; i++) {
        char name[24];
        char score[16];
        strcpy(name, PlyrFindById(MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown0)->mUnknown2927 + 21);
        sprintf(score, "%d", MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown4);
        if (MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown8 != 255) {
            MiniGameCrushCarrierGetData(MiniGameGetCurrent());
        }
        HudSetScoreTableRow(i + 1, name, score, "",
                    MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown8);
    }
}

} /* extern "C" */

void MiniGameCrushCarrierPreGameC::ReloadAllPlayers()
{
    for (unsigned char team = 0; team <= 1; team++) {
        for (unsigned short i = 0; i <= 6; i++) {
            PlyrInfo_t *pPlayer = PlyrGet(team, i);
            MiniGameReloadPlayer(pPlayer);
            PlyrStateQueueExitAndClear(0, pPlayer->mpState, pPlayer);
        }
    }
}

void MiniGameCrushCarrierC::RestorePlayerOrder()
{
    MiniGameCrushCarrierData *pBlock = MiniGameCrushCarrierGetData(MiniGameGetCurrent());
    for (unsigned int team = 0; team <= 1; team++) {
        for (unsigned int i = 0; i <= 6; i++) {
            PlyrInfo_t *pPlayer = PlyrGet((unsigned char)team, i);
            int id = pBlock->mUnknown40[team][i];
            if (id != pPlayer->mUnknown2908) {
                MiniGameSwapPlayers(pPlayer, PlyrFindById(id));
            }
        }
    }
}

MiniGameDepthRecord_t _MiniGame_aCrushCarrierDepth[1] = {
    {1, {8, 8, 10, 0, 10, 10, 0, 0, 0, 0}, 0},
};

int _MiniGame_aCrushCarrierAwards[19] = {26, 19, 16, 17, 18, 22, 23, 24, 25, 1, 3, 4, 5, 6, 7, 8, 9, 10, 0};

void MiniGameCrushCarrierGameEndC::OnEnter(float dt)
{
    ClockRuleClearFlags(2048);
    GameClockStopTimer(1);
    UISProcessHint(gUISMainInfo, 0x8000003A, 0, 0);
    MiniGameGetCurrent()->UpdateRecords();
    MiniGameGetCurrent()->AssignPlayerAwards(_MiniGame_aCrushCarrierAwards);
    GameEndPhase::OnEnter(dt);
}

void MiniGameCrushCarrierGameEndC::OpenSummaryScreen()
{
    PauseOpenScreen(3, 18, -1);
}

void MiniGameCrushCarrierGameEndC::CloseSummaryScreen()
{
    UISUnloadScreen(gUISMainInfo, 3, 18, 1);
}

int MiniGameCrushCarrierRulesC::GetWinner()
{
    if (GameClockGetTimerValue(1) == 0) {
        return 1;
    }
    return 2;
}

int MiniGameCrushCarrierRulesC::GetGameTime()
{
    return MiniGameCrushCarrierGetTime();
}

void MiniGameCrushCarrierRulesC::ResetGame(int team)
{
    ScrmRuleSet::ResetGame(2);
    for (unsigned char i = 0; i <= 5; i++) {
        MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown4 = 0;
        memset(MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown12, 0, 40);
    }
    _MiniGame_iCrushCarrierHoldStart = 0;
    _MiniGame_pCrushCarrierHolder = 0;
}

void MiniGameCrushCarrierRulesC::ResetPlaySpot()
{
    ScrmRuleSet::ResetPlaySpot();
    ScrmPlaceBallForDrive(0);
}

void MiniGameCrushCarrierRulesC::AwardWin(int team)
{
    int pad = PauseGetValue();
    unsigned short i;
    int value = MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[0].mUnknown4 + 1;
    for (i = 0; i <= 5; i++) {
        if (MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown8 == pad) {
            MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown4 = value;
            break;
        }
    }
    MiniGameCrushCarrierSortScoreUp(i);
    GameClockSetTimer(1, 0);
}

void MiniGameCrushCarrierPreGameC::OnEnter(float dt)
{
    MiniGameCrushCarrierData *pBlock = MiniGameCrushCarrierGetData(MiniGameGetCurrent());
    int keepIds = MiniGameGetCurrent()->IsTutorial();
    if (pBlock->mUnknown30) {
        pBlock->mUnknown30 = 0;
        StyleTrackerSetAwardCallback(MiniGameCrushCarrierStyleAward);
        int ids[2][7];
        int others[2][7];
        unsigned char team;
        unsigned short i;
        unsigned short k;
        for (team = 0; team <= 1; team++) {
            QueryCursor cursor;
            cursor.mUnknown0 = 0;
            cursor.mUnknown4 = 0;
            cursor.mUnknown8 = -1;
            cursor.mUnknown12 = 0;
            TDbCompilePerformOp(0, "declare \212 cursor for select * from 'YALP' where ('DIGT' = \203) order by 'DIGP'\n",
                                &cursor, team);
            for (k = 0; k <= 6; k++) {
                TDbCompilePerformOp(0, "fetch from \212 'DIGP' into \202 and 'DIOP' into \202\n", &cursor,
                                    &ids[team][k], &others[team][k]);
                PlyrInfo_t *pPlayer = PlyrGet(team, k);
                if (!keepIds) {
                    pPlayer->mUnknown2908 = ids[team][k];
                }
                pBlock->mUnknown40[team][k] = pPlayer->mUnknown2908;
            }
            if (cursor.mUnknown0) {
                TDbSQLDestroyCursor(&cursor);
            }
        }
        if (!keepIds) {
            PlyrInfo_t *pFirst;
            PlyrInfo_t *pSecond;
            unsigned short id;
            unsigned short j;
            pFirst = PlyrGet(1, 0);
            pSecond = PlyrGet(0, 2);
            id = pFirst->mUnknown2908;
            pFirst->mUnknown2908 = pSecond->mUnknown2908;
            pSecond->mUnknown2908 = id;
            for (k = 1, j = 3; k <= 2; k++, j++) {
                pFirst = PlyrGet(1, k);
                pSecond = PlyrGet(0, j);
                id = pFirst->mUnknown2908;
                pFirst->mUnknown2908 = pSecond->mUnknown2908;
                pSecond->mUnknown2908 = id;
            }
        } else {
            DbTableCursor table('YALP', 'DIGP', 0, 0, 'EMAG');
            PlyrInfo_t *pCarrier = PlyrFindByRole(1, 0, 0);
            table.FindColumnInt('DIGP', pCarrier->mUnknown2908, 0, 0);
            int other = table.GetColumnInt('DIOP');
            PortDbSetControlledPlayer(PlyrCtrlGetTeamPad(1), other);
            PlyrInfo_t *pFirst = PlyrGet(1, 0);
            if (pCarrier != pFirst) {
                MiniGameSwapPlayers(pCarrier, pFirst);
            }
            others[1][0] = other;
            ids[1][0] = pCarrier->mUnknown2908;
        }
        pBlock->mpUnknown34[0].mUnknown0 = PlyrGet(1, 0)->mUnknown2908;
        pBlock->mpUnknown34[0].mUnknown8 = 255;
        for (i = 1; i <= 5; i++) {
            pBlock->mpUnknown34[i].mUnknown0 = PlyrGet(0, i - 1)->mUnknown2908;
            pBlock->mpUnknown34[i].mUnknown8 = 255;
        }
        for (int pad = 0; pad <= 3; pad++) {
            int port = GameTextFindPlayerPad(pad);
            int id = PortDbGetControlledPlayer(port);
            if (id >= 0) {
                int found = 0;
                for (team = 0; team <= 1 && !found; team++) {
                    for (i = 0; i <= 6; i++) {
                        if (others[team][i] == id) {
                            id = ids[team][i];
                            found = 1;
                            break;
                        }
                    }
                }
                for (i = 0; i <= 5; i++) {
                    if (pBlock->mpUnknown34[i].mUnknown0 == id) {
                        pBlock->mpUnknown34[i].mUnknown8 = port;
                        break;
                    }
                }
            }
        }
        TutorialReleasePause();
    }
    ReloadAllPlayers();
    PreGamePhase::OnEnter(dt);
    HudSetScoreTableRows(6);
    HudSetScoreTableHeaders("Player", "Points");
    HudPost3AOff();
    FieldLinesEnable(0);
    GamebreakerSetDisabled(1);
}

void MiniGameCrushCarrierPreGameC::EnterFirstPhase(float dt)
{
    GamePlaySetMode(2, dt);
}

void MiniGameCrushCarrierPreGameC::OnExit()
{
    PreGamePhase::OnExit();
    CamGameSetModeAll(1);
    CamGameSelectCamera(0);
    CamMainWarpToDest(CamGameGetCamera(5));
    CamPlaySetYOffset(2.5f);
    PlaceSixPlayerFormation();
}

void MiniGameCrushCarrierPreGameC::OnUpdate(float dt)
{
    if (MsgBoxIsClosed()) {
        PreGamePhase::OnUpdate(dt);
    }
}

void MiniGameCrushCarrierPreGameC::ShowIntroScreen()
{
    if (GameRestartGetFlag() == 0) {
        MsgBoxShow("Crush the Carrier", _MiniGame_pCrushCarrierIntro, "|^Done");
    }
}

void MiniGameCrushCarrierPrePlayC::AssignControlledPlayers()
{
    for (unsigned char i = 0; i <= 5; i++) {
        PlyrInfo_t *pPlayer = PlyrFindById(MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown0);
        if (pPlayer) {
            unsigned char port = MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown8;
            if (port != 255) {
                PlyrCtrlSetPadTeam(port, pPlayer->mIdBytes[2]);
                PlyrCtrlAssignPad(pPlayer, port);
            } else {
                PlyrCtrlReleasePlayer(pPlayer);
            }
        }
    }
}

void MiniGameCrushCarrierPrePlayC::OnEnter(float dt)
{
    PreSnapPhase::OnEnter(dt);
    PlyrStarSetShown(1, 1);
    MiniGameBenchPlayersFrom(1, 1);
    MiniGameBenchPlayersFrom(0, 5);
    FieldPoint_t pos = {0.0f, 0.0f};
    pos.mY = -ScrmGetEndLineY();
    ScrmSetBallSpot(pos);
    ScrmSetOffenseTeam(1);
    PlyrInfo_t *pPlayer = PlyrGet(1, 0);
    if (pPlayer != BallGetCurrentHolder()) {
        BallGiveToPlayer(BallGetCurrent(), pPlayer);
        BallSetTransferKind(BallGetCurrent(), 0);
    }
    CamGameSetFocusAll(1, BallGetCurrentIndex());
    mUnknown4 = 1;
}

void MiniGameCrushCarrierPrePlayC::OnUpdate(float dt)
{
    if (mUnknown4) {
        mUnknown4 = 0;
        PlayerMoveResetAll();
        GameEventClear();
        DivotRestartRecords();
        AudmonEventClear();
        ClockRuleSnap();
        TurboResetForPlay();
        MiniGameGetCurrent()->UpdateCountdown();
    }
    if (InGameOverlayGetState() == 3 || InGameOverlayGetState() == 4) {
        if (InGameOverlayGetState() != 4) {
            InGameOverlayReset();
            PauseUnblock();
        }
        GamePlaySetMode(3, dt);
    }
}

void MiniGameCrushCarrierDuringPlayC::OnEnter(float dt)
{
    mUnknown4 = 0;
    LivePlayPhase::OnEnter(dt);
    PlyrInfo_t *pPlayer = PlyrGet(1, 0);
    PlyrClearPendingMsg(pPlayer, 0);
    if (PlyrStateQueueFind(0, pPlayer->mpState, 1, 0xFFFF) == 0xFFFF) {
        PlyrStateMsg_t message;
        if (MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mUnknown18.mUnknown12) {
            memset(&message, 0, 4);
            message.mId = 51;
            message.mUnknown1[0] = 16;
            PlyrStateQueueSet(0, pPlayer->mpState, &message, pPlayer);
            memset(&message, 0, 4);
            message.mId = 1;
            PlyrStateQueueInsertNext(0, pPlayer->mpState, &message, pPlayer);
        } else {
            memset(&message, 0, 4);
            message.mId = 1;
            PlyrStateQueueAppend(0, pPlayer->mpState, &message, pPlayer);
        }
    }
    char text[64];
    snprintf(text, 64, "Catch %s %s", pPlayer->mUnknown2927, pPlayer->mUnknown2927 + 21);
    HudShowCallout(text);
    ParticleTrailStartAfterimage(pPlayer->mpUnknown4);
    for (unsigned char i = 0; i <= 4; i++) {
        PlyrInfo_t *pOther = PlyrGet(0, i);
        int position = PlyrStateQueueFind(0, pOther->mpState, 97, 0xFFFF);
        PlyrClearPendingMsg(pOther, 0);
        PlyrStateQueueRemove(0, pOther->mpState, 51);
        PlyrStateQueueRemove(0, pOther->mpState, 2);
        PlyrStateQueueRemove(0, pOther->mpState, 97);
        PlyrStateMsg_t message;
        memset(&message, 0, 4);
        message.mId = 51;
        if (MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mUnknown18.mUnknown12) {
            message.mUnknown1[0] = 48;
        } else {
            message.mUnknown1[0] = 32;
        }
        if (position == 0xFFFF) {
            PlyrStateQueueAppend(0, pOther->mpState, &message, pOther);
            memset(&message, 0, 4);
            message.mId = 97;
            PlyrStateQueueAppend(0, pOther->mpState, &message, pOther);
        } else {
            PlyrStateQueueInsertAt(0, pOther->mpState, &message, pOther, position);
            memset(&message, 0, 4);
            message.mId = 97;
            PlyrStateQueueInsertAt(0, pOther->mpState, &message, pOther, position + 1);
        }
    }
    AssignPursueReset();
}

void MiniGameCrushCarrierDuringPlayC::OnUpdate(float dt)
{
    Vec3_t pos;
    PlyrInfo_t *pCarrier = BallGetCurrentHolder();
    if (pCarrier) {
        if (!mUnknown4) {
            mUnknown4 = 1;
            BallGetPosition(BallGetCurrent(), &pos);
            GameEventRecord_t *pRecord = GameEventNewRecord();
            pRecord->mUnknown14 = 3;
            pRecord->mUnknownC = pos.mX;
            pRecord->mUnknown10 = pos.mY;
            pRecord->mUnknown4 = 1;
            GameEventCommit();
            pRecord = GameEventNewRecord();
            pRecord->mUnknownC = pos.mX;
            pRecord->mUnknown10 = pos.mY;
            PlyrRefSetPlayer(pCarrier, &pRecord->mUnknown0);
            pRecord->mUnknown14 = 4;
            GameEventCommit();
        }
    } else if (mUnknown4) {
        mUnknown4 = 0;
        StyleTrackerEndPlay();
    }
    LivePlayPhase::OnUpdate(dt);
    GameEventClear();
    if (ScrmIsNotReplay() == 0) {
        BallGetPosition(BallGetCurrent(), &pos);
        if (pCarrier) {
            if (ScrmClassifyPosition(&pCarrier->mMotion, 0, 0) > 2) {
                ScrmSetPlayFlag(3, 1);
                ScrmEndPlay();
                StyleTrackerEndPlay();
            } else if ((pCarrier->mFlags & 0x800) &&
                       (pCarrier->mpState->mId == 10 || pCarrier->mpState->mId == 16 ||
                        pCarrier->mpState->mId == 25)) {
                PossFumble(pCarrier);
            } else {
                MiniGameCrushCarrierAddScore(pCarrier, 130, 10);
            }
        } else if (ScrmClassifyPosition(&pos, 0, 0) > 2) {
            ScrmSetPlayFlag(3, 1);
            ScrmEndPlay();
        }
        if (!GameClockGetTimerValue(1)) {
            ScrmSetPlayTurnovers(1);
            ScrmEndPlay();
            StyleTrackerEndPlay();
        }
    }
    MiniGameGetCurrent()->UpdateCountdown();
    RefreshSixPlayerScoreRows(this);
    if (BallStateGet(BallGetCurrent(), 0) == 1 && !_MiniGame_pCrushCarrierHolder) {
        int time = GameClockGetTimerValue(1);
        _MiniGame_pCrushCarrierHolder = BallGetCurrentHolder();
        _MiniGame_iCrushCarrierHoldStart = time;
    } else if (BallStateGet(BallGetCurrent(), 0) != 1 && _MiniGame_pCrushCarrierHolder) {
        unsigned int time = _MiniGame_iCrushCarrierHoldStart - GameClockGetTimerValue(1);
        PlyrInfo_t *pPlayer = _MiniGame_pCrushCarrierHolder;
        MiniGameCrushCarrierAddStat(MiniGameGetCurrent(), pPlayer, 8, time);
        MiniGameCrushCarrierAddStat(MiniGameGetCurrent(), pPlayer, 7, 1);
        if (time > MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mUnknown38) {
            MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mUnknown38 = time;
            MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown3C = pPlayer;
        }
        _MiniGame_iCrushCarrierHoldStart = 0;
        _MiniGame_pCrushCarrierHolder = 0;
    }
}

void MiniGameCrushCarrierPostPlayC::OnEnter(float dt)
{
    PlyrInfo_t *pPlayer = PlyrGet(1, 0);
    mpUnknown4 = BallGetCurrentHolder();
    mUnknown12 = 0;
    GameClockStopTimer(1);
    if (GameClockGetTimerValue(1)) {
        if (ScrmTestPlayFlag(3)) {
            unsigned int best = 0xFFFFFFFF;
            mUnknown12 = 1;
            for (unsigned short i = 0; i <= 5; i++) {
                PlyrInfo_t *pOther = PlyrFindById(MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown0);
                unsigned int value = MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown4;
                if (pOther != pPlayer && (value < best || (value == best && SyncRandGetRange(0, 100) > 50))) {
                    mpUnknown4 = pOther;
                    best = value;
                }
            }
        } else if (!mpUnknown4 || pPlayer == mpUnknown4) {
            mUnknown12 = 1;
            mpUnknown4 = mpUnknown8;
            if (!mpUnknown8) {
                Vec3_t pos;
                BallGetPosition(BallGetCurrent(), &pos);
                float best = 3.4028235e38f;
                for (unsigned short i = 0; i <= 4; i++) {
                    PlyrInfo_t *pOther = PlyrGet(0, i);
                    float distance = Vec3Distance(&pOther->mMotion.mPos, &pos);
                    if (distance < best) {
                        mpUnknown4 = pOther;
                        best = distance;
                    }
                }
            }
        } else if (ScrmTestPlayFlag(3)) {
            mUnknown12 = 1;
        }
        if (!GameClockGetTimerValue(1)) {
            mUnknown12 = 0;
        }
        if (mUnknown12) {
            PauseBlock();
            InGameOverlayOpen(2);
        }
    }
    PostPlayPhase::OnEnter(dt);
}

void MiniGameCrushCarrierPostPlayC::OnExit()
{
    PostPlayPhase::OnExit();
    if (GameClockGetTimerValue(1)) {
        MiniGameSwapPlayers(PlyrGet(1, 0), mpUnknown4);
        if (mUnknown12) {
            PlyrMgrClearStates();
            PlaceSixPlayerFormation();
            InGameOverlayShow();
        }
    } else {
        PlyrMgrClearStates();
        for (unsigned int team = 0; team <= 1; team++) {
            for (unsigned int i = 0; i <= 6; i++) {
                PlyrInfo_t *pPlayer = PlyrGet((unsigned char)team, i);
                PlyrStateQueueExitAndClear(0, pPlayer->mpState, pPlayer);
            }
        }
    }
    mpUnknown8 = 0;
}

int MiniGameCrushCarrierPostPlayC::IsFinished(int busy)
{
    if (!mUnknown12 || InGameOverlayGetState() == 1) {
        return 1;
    }
    return 0;
}

void MiniGameCrushCarrierPostPlayC::Finish(float dt)
{
    if (GameClockGetTimerValue(1)) {
        GamePlaySetMode(2, dt);
    } else {
        ClockRuleEndPeriod();
    }
}

extern "C" {

int MiniGameCrushCarrierGetTime(void)
{
    return _MiniGame_iCrushCarrierTime;
}

} /* extern "C" */

MiniGameCrushCarrierC::MiniGameCrushCarrierC()
{
    mState.mCount = 1;
    mState.mpRecords = _MiniGame_aCrushCarrierDepth;
    mpUnknown1C = 0;
}

void MiniGameCrushCarrierC::Start()
{
    MiniGameCrushCarrierData *pBlock = new (0) MiniGameCrushCarrierData;
    mpUnknown1C = pBlock;
    _MiniGame_pCrushCarrierHolder = 0;
    pBlock->mpUnknown34 = new (0) MiniGameCrushCarrierScore[6];
    ScrmSetRuleSet(&mpUnknown1C->mUnknown0);
    PreGameSetPhase(&mpUnknown1C->mUnknown4);
    PreSnapSetPhase(&mpUnknown1C->mUnknown8);
    LivePlayPhaseSetActive(&mpUnknown1C->mUnknown10);
    PostPlaySetPhase(&mpUnknown1C->mUnknown18);
    GameEndSetPhase(&mpUnknown1C->mUnknown28);
    mpUnknown1C->mUnknown2C = GameOptionsGet(14);
    if (mpUnknown1C->mUnknown2C != 1) {
        GameOptionsSet(14, 1);
    }
}

void MiniGameCrushCarrierC::Stop()
{
    GamebreakerSetDisabled(0);
    if (mpUnknown1C->mUnknown2C != 1) {
        GameOptionsSet(14, mpUnknown1C->mUnknown2C);
    }
    if (StoryEventsGetCurrentEvent()) {
        StoryEventsSetRewardPenalty(MiniGameCrushCarrierGetUserRank(this));
    }
    if (IsTutorial()) {
        RestorePlayerOrder();
    }
    StyleTrackerSetAwardCallback(0);
    ScrmSetRuleSet(0);
    PreGameSetPhase(0);
    PreSnapSetPhase(0);
    LivePlayPhaseSetActive(0);
    PostPlaySetPhase(0);
    GameEndSetPhase(0);
    delete[] mpUnknown1C->mpUnknown34;
    delete mpUnknown1C;
    mpUnknown1C = 0;
}

extern "C" {

MiniGameCrushCarrierData *MiniGameCrushCarrierGetData(MiniGameC *p)
{
    return static_cast<MiniGameCrushCarrierC *>(p)->mpUnknown1C;
}

} /* extern "C" */

int MiniGameCrushCarrierC::GetActivePlayerCount(int team)
{
    if (team == 0) {
        return 5;
    }
    return 1;
}

void MiniGameCrushCarrierC::FillDepthChart(int value, int *pList, int *pIds)
{
    for (unsigned char i = 0; i <= 6 && pList[i] != 32767; i++) {
        pIds[i] = pIds[i + 7] = pList[i];
    }
}

void MiniGameCrushCarrierC::AutoFillDepthChart(int value, int *pList, int *pIds, unsigned int a, int b)
{
    FillDepthChart(value, pList, pIds);
}

void MiniGameCrushCarrierC::UpdateRecords()
{
    for (unsigned short i = 0; i <= 5; i++) {
        if (mpUnknown1C->mpUnknown34[i].mUnknown8 == 255) {
            continue;
        }
        char name[32];
        if (!UserProfileGetPadName(GameTextGetPadPlayer(mpUnknown1C->mpUnknown34[i].mUnknown8), name, 31)) {
            continue;
        }
        QueryResult result;
        QueryCursor cursor;
        unsigned int score = 0;
        int key = 0;
        cursor.mUnknown0 = 0;
        cursor.mUnknown4 = 0;
        cursor.mUnknown8 = -1;
        cursor.mUnknown12 = 0;
        TDbCompilePerformOp(&result, "use 'EVAS' declare \212 fastcursor for select 'SRCH' into \205 and 'KPSH' into \202 from 'CCSH' where 'TRCH' = \203 order by 'SRCH' asc and 'KPSH' asc\n", &cursor, &score, &key,
                    (unsigned char)((unsigned int)_MiniGame_iCrushCarrierTime / 60));
        cursor.mUnknown4 = 0;
        TDbCompilePerformOp(0, "fetch from \212\n", &cursor);
        if (cursor.mUnknown0) {
            // FAKEMATCH: compiled-out assert; with the one below it ends cse's path into this block, so the
            // zero and &cursor are set once ahead of the tests and loop.c hoists them as in the target
            do { } while (0);
            TDbSQLDestroyCursor(&cursor);
        }
        // FAKEMATCH: compiled-out assert (see above)
        do { } while (0);
        if (score < mpUnknown1C->mpUnknown34[i].mUnknown4) {
            int id = 0;
            int code = 0; // FAKEMATCH: code only receives the dead store of the error status below
            int status = TDbCompilePerformOp(0, "use 'EVAS' select 'KPSH' into \202 from 'RCSH' where 'KUSH' = \210\n", &id, name);
            if (status != 0 && status != 23) {
                code = status; // FAKEMATCH: dead store of the error status (the target's status == 0 / == 23 tests)
            }
            if (status == 23) {
                id = UserProfileGetFreeKey(0x52435348, 0x4B505348, 0, 255);
                if (id == -1) {
                    continue;
                }
                TDbCompilePerformOp(0, "use 'EVAS' insert into 'RCSH' set 'KPSH' = \202 and 'KUSH' = \210 and 'WGSH' = 0 and 'LGSH' = 0 and 'PTSH' = 0 and 'TPSH' = 0 and 'TRSH' = 0 and 'TDSH' = 0 and 'TSSH' = 0 and 'CISH' = 0 and 'RFSH' = 0 and 'GTSH' = 0 and '2TSH' = 0 and 'TTSH' = 0 and 'CNWH' = 0\n", id, name);
            }
            if (id != -1) {
                TDbCompilePerformOp(&result, "use 'EVAS' update 'CCSH' set 'SRCH' = \205 and 'UCCH' = \202 where 'KPSH' = \202\n",
                            mpUnknown1C->mpUnknown34[i].mUnknown4, id, key);
            }
        }
    }
}

const char *_MiniGame_pJumpBallIntro = "Jump Ball Battle\n\nCatch as many passes as possible. The NFL STREET ball is worth double points.";
const char *gMiniGameJumpBallLimitText = "5 Points|10 Points|15 Points|20 Points|25 Points|30 Points|35 Points|40 Points|45 Points|50 Points|60 Points|70 Points|80 Points|90 Points|100 Points|^60 Seconds|90 Seconds|120 Seconds|150 Seconds|180 Seconds";
extern const int gMiniGameJumpBallLimits[20] = {5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 60, 70, 80, 90, 100, 60, 90, 120, 150, 180};
extern const char *const _MiniGame_apJumpBallPointText[15] = {"5", "10", "15", "20", "25", "30", "35", "40", "45", "50", "60", "70", "80", "90", "100"};
int _MiniGame_iJumpBallLastSecond = 0;

int MiniGameCrushCarrierC::IsWinnerUserTeam()
{
    if (GameModeTypeGet() == 7) {
        return MiniGameCrushCarrierGetUserRank(this) <= 4;
    }
    return MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[0].mUnknown8 != 255;
}

extern "C" {

void MiniGameCrushCarrierSetTime(int value)
{
    _MiniGame_iCrushCarrierTime = value;
}

void MiniGameCrushCarrierGetScoreInfo(MiniGameC *p, int index, CrushCarrierScoreInfo_t *pInfo)
{
    MiniGameCrushCarrierScore *pRecord = &static_cast<MiniGameCrushCarrierC *>(p)->mpUnknown1C->mpUnknown34[index];
    pInfo->mUnknown4 = pRecord->mUnknown4;
    pInfo->mUnknown8 = pRecord->mUnknown12[8];
    pInfo->mUnknown12 = pRecord->mUnknown12[0];
    pInfo->mpUnknown0 = PlyrFindById(pRecord->mUnknown0);
    pInfo->mUnknown16 = pRecord->mUnknown8;
}

PlyrInfo_t *MiniGameCrushCarrierGetLeader(MiniGameC *p)
{
    return PlyrFindById(static_cast<MiniGameCrushCarrierC *>(p)->mpUnknown1C->mpUnknown34[0].mUnknown0);
}

unsigned int MiniGameCrushCarrierFindScore(MiniGameC *p, PlyrInfo_t *pPlayer)
{
    unsigned int i;
    for (i = 0; i <= 5; i++) {
        if (MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown0 == pPlayer->mUnknown2908) {
            break;
        }
    }
    return i;
}

void MiniGameCrushCarrierAddStat(MiniGameC *p, PlyrInfo_t *pPlayer, int kind, int value)
{
    unsigned int index = MiniGameCrushCarrierFindScore(MiniGameGetCurrent(), pPlayer);
    if (kind == 8 && value > MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[index].mUnknown12[9]) {
        MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[index].mUnknown12[9] = value;
    }
    MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[index].mUnknown12[kind] += value;
}

} /* extern "C" */

int MiniGameCrushCarrierC::CheckAward(int team, int index, PlyrInfo_t *pPlayer, int kind)
{
    int result = 0;
    unsigned int i = MiniGameCrushCarrierFindScore(this, pPlayer);
    MiniGameCrushCarrierScore *pRecord = &mpUnknown1C->mpUnknown34[i];
    switch (kind) {
    case 26:
        if (IsBestPlayerStat(26, team, index, pPlayer, 1, 0)) {
            unsigned int j;
            result = 1;
            for (j = 0; j <= 5; j++) {
                if (i != j && pRecord->mUnknown4 < mpUnknown1C->mpUnknown34[j].mUnknown4 * 2) {
                    result = 0;
                    break;
                }
            }
            if (pRecord->mUnknown8 != 255) {
                result = 0;
            }
        }
        break;
    case 19:
        if (IsBestPlayerStat(26, team, index, pPlayer, 1, 0)) {
            unsigned int j;
            result = 1;
            for (j = 0; j <= 5; j++) {
                if (i != j && pRecord->mUnknown4 < mpUnknown1C->mpUnknown34[j].mUnknown4 * 2) {
                    result = 0;
                    break;
                }
            }
        }
        break;
    case 16: {
        unsigned int max = 0;
        unsigned int j;
        for (j = 0; j < 4; j++) {
            if (mpUnknown1C->mpUnknown34[j].mUnknown4 >= max) {
                max = mpUnknown1C->mpUnknown34[j].mUnknown4;
            }
        }
        if (pRecord->mUnknown4 >= max - 2 && pRecord->mUnknown4 < max) {
            result = 1;
        }
        break;
    }
    case 17:
        {
            int ok = IsBestPlayerStat(17, team, index, pPlayer, 1, 0) && pRecord->mUnknown4 >= RecordsGetValue(22);
            result = ok;
        }
        break;
    case 18:
        result = IsBestPlayerStat(18, team, index, pPlayer, 1, 0);
        break;
    case 22:
        result = IsBestPlayerStat(22, team, index, pPlayer, 1, 0);
        break;
    case 23:
        result = IsBestPlayerStat(23, team, index, pPlayer, 1, 0);
        break;
    case 24:
        result = IsBestPlayerStat(24, team, index, pPlayer, 100, 1);
        break;
    case 25:
        result = IsBestPlayerStat(25, team, index, pPlayer, 1, 0);
        break;
    case 1:
        result = IsBestPlayerStat(1, team, index, pPlayer, 1, 0);
        break;
    case 3:
        result = IsBestPlayerStat(3, team, index, pPlayer, 1, 0);
        break;
    case 4:
        result = IsBestPlayerStat(4, team, index, pPlayer, 3, 0);
        break;
    case 5:
        result = IsBestPlayerStat(5, team, index, pPlayer, 3, 0);
        break;
    case 6:
        result = IsBestPlayerStat(6, team, index, pPlayer, 1, 0);
        break;
    case 7:
        result = IsBestPlayerStat(7, team, index, pPlayer, 3, 0);
        break;
    case 8:
        {
            int ok = IsBestPlayerStat(6, team, index, pPlayer, 100, 1) && IsBestPlayerStat(1, team, index, pPlayer, 100, 1);
            result = ok;
        }
        break;
    case 9:
        {
            int ok = IsBestPlayerStat(9, team, index, pPlayer, 100, 1) && !GetAwardWinnerCount(8);
            result = ok;
        }
        break;
    case 10:
    default:
        result = MiniGameC::CheckAward(team, index, pPlayer, kind);
        break;
    }
    return result;
}

int MiniGameCrushCarrierC::GetPlayerStat(int kind, int team, int index, PlyrInfo_t *pPlayer)
{
    int result = 0;
    unsigned int i = MiniGameCrushCarrierFindScore(this, pPlayer);
    switch (kind) {
    case 16:
    case 17:
    case 18:
    case 19:
    case 26:
        result = mpUnknown1C->mpUnknown34[i].mUnknown4;
        break;
    case 22:
        result = mpUnknown1C->mpUnknown34[i].mUnknown12[1] - mpUnknown1C->mpUnknown34[i].mUnknown12[0];
        break;
    case 23:
        result = mpUnknown1C->mpUnknown34[i].mUnknown12[9];
        break;
    case 24:
        if (mpUnknown1C->mpUnknown34[i].mUnknown12[7] != 0) {
            result = mpUnknown1C->mpUnknown34[i].mUnknown12[8] / mpUnknown1C->mpUnknown34[i].mUnknown12[7];
        } else {
            result = 10000;
        }
        break;
    case 25:
        result = mpUnknown1C->mpUnknown34[i].mUnknown12[8];
        break;
    case 1:
    case 9:
        result = mpUnknown1C->mpUnknown34[i].mUnknown12[0];
        break;
    case 3:
        result = mpUnknown1C->mpUnknown34[i].mUnknown12[2] + mpUnknown1C->mpUnknown34[i].mUnknown12[3] * 10;
        break;
    case 4:
        result = mpUnknown1C->mpUnknown34[i].mUnknown12[4];
        break;
    case 5:
        result = mpUnknown1C->mpUnknown34[i].mUnknown12[5];
        break;
    case 6:
        result = mpUnknown1C->mpUnknown34[i].mUnknown12[7];
        break;
    case 7:
        result = mpUnknown1C->mpUnknown34[i].mUnknown12[6];
        break;
    case 8:
        break;
    case 10:
    default:
        result = MiniGameC::GetPlayerStat(kind, team, index, pPlayer);
        break;
    }
    return result;
}

int MiniGameCrushCarrierC::IsBestPlayerStat(int kind, int team, int index, PlyrInfo_t *pPlayer, int threshold, int mode)
{
    int answer = 0;
    int original = GetPlayerStat(kind, team, index, pPlayer);
    int result = 0;
    bool found = false;
    int count = 6;
    unsigned char t = 0;
    for (t = 0; t <= 1; t++) {
        for (unsigned char i = 0; i < (unsigned int)count; i++) {
            PlyrInfo_t *pCandidate = PlyrGet(t, i);
            if (pCandidate->mUnknown9[2] != 0) {
                if (!found) {
                    result = GetPlayerStat(kind, t, i, pCandidate);
                    found = true;
                } else {
                    int value = GetPlayerStat(kind, t, i, pCandidate);
                    if ((mode == 0 && value > result) || (mode == 1 && value < result)) {
                        result = value;
                    }
                }
            }
        }
    }
    if ((mode == 0 && result > threshold) || (mode == 1 && result < threshold)) {
        answer = original == result;
    }
    return answer;
}

int MiniGameCrushCarrierC::AllowsHotspotEffects()
{
    return 0;
}

extern "C" {

int MiniGameCrushCarrierGetUserRank(MiniGameCrushCarrierC *p)
{
    int result = 0;
    unsigned int i = 0;
    for (i = 0; i <= 5; i++) {
        if (MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown8 != 255) {
            result = MiniGameCrushCarrierFindScore(p, PlyrFindById(MiniGameCrushCarrierGetData(MiniGameGetCurrent())->mpUnknown34[i].mUnknown0));
            break;
        }
    }
    return result;
}

void MiniGameJumpBallPickLandingSpot(FieldPoint_t *p)
{
    float width = StadiumGetSidelineX();
    float originY = ScrmGetBallSpot().mY;
    if (!(width <= 6.0f)) {
        width = 6.0f;
    }
    p->mY = SyncRandGetFloatRange(0, originY + 20.0f, originY + 40.0f);
    p->mX = SyncRandGetFloatRange(0, -width, width);
}

void MiniGameJumpBallSortScoreUp(MiniGameJumpBallData *p, int index)
{
    for (; index != 0; index--) {
        JumpBallScoreEntry_t *pEntries = p->mpUnknown36->mEntries;
        unsigned int score = pEntries[index].mUnknown10 + pEntries[index].mUnknown8 * 2;
        unsigned int prevScore = pEntries[index - 1].mUnknown10 + pEntries[index - 1].mUnknown8 * 2;
        if (score > prevScore) {
            JumpBallScoreEntry_t temp = pEntries[index];
            pEntries[index] = pEntries[index - 1];
            p->mpUnknown36->mEntries[index - 1] = temp;
        } else {
            break;
        }
    }
}

void MiniGameJumpBallAddCatch(MiniGameJumpBallData *p, int id, int flag)
{
    unsigned short i;
    for (i = 0; i < p->mpUnknown36->mCount; i++) {
        if (p->mpUnknown36->mEntries[i].mUnknown0 == id) {
            if (flag) {
                p->mpUnknown36->mEntries[i].mUnknown8++;
            } else {
                p->mpUnknown36->mEntries[i].mUnknown10++;
            }
            break;
        }
    }
    MiniGameJumpBallSortScoreUp(p, i);
}

} /* extern "C" */

int MiniGameJumpBallRulesC::GetWinner()
{
    return MiniGameJumpBallGetTable()->mUnknown125;
}

void MiniGameJumpBallRulesC::AwardWin(int value)
{
    MiniGameJumpBallGetTable()->mUnknown125 = value;
    int count = gMiniGameJumpBall.mUnknown32;
    if (count != 0) {
        MiniGameJumpBallGetTable()->mEntries[0].mUnknown8 += count;
    } else {
        MiniGameJumpBallGetTable()->mEntries[0].mUnknown8++;
        GameClockSetTimer(1, 0);
    }
    if (gMiniGameJumpBall.mUnknown40 == 1) {
        unsigned int n = MiniGameJumpBallGetTable()->mCount;
        unsigned int i;
        for (i = 1; i < n; i++) {
            MiniGameJumpBallEliminate(&gMiniGameJumpBall, i, 0);
        }
    }
    MiniGameJumpBallEndRound(this);
}

extern "C" void MiniGameJumpBallEndRound(void *p)
{
    for (unsigned int i = 0; i <= 3; i++) {
        JumpBallScoreTable_t *pTable = MiniGameJumpBallGetTable();
        // FAKEMATCH: the entry address is built in pEntry in two steps (byte offset, then the table); reusing the
        // user variable keeps loop.c from strength-reducing i * 20, so the target's per-pass mulli stays
        JumpBallScoreEntry_t *pEntry = (JumpBallScoreEntry_t *)(i * sizeof(JumpBallScoreEntry_t));
        pEntry = (JumpBallScoreEntry_t *)((unsigned int)pEntry + (unsigned int)pTable->mEntries);
        unsigned int score = pEntry->mUnknown10 + pEntry->mUnknown8 * 2;
        if (score > pEntry->mUnknown4) {
            pEntry->mUnknown4 = score;
        }
        pEntry->mUnknown14 += pEntry->mUnknown8;
        pEntry->mUnknown16 += pEntry->mUnknown10;
        pEntry->mUnknown8 = 0;
        pEntry->mUnknown10 = 0;
    }
    MiniGameJumpBallGetTable()->mUnknown125 = 1;
}

void MiniGameJumpBallRulesC::ResetGame(int team)
{
    ScrmRuleSet::ResetGame(2);
    MiniGameJumpBallResetScores(&gMiniGameJumpBall);
}

void MiniGameJumpBallRulesC::EndPlay()
{
    if (MiniGameJumpBallGetTable()->mUnknown117) {
        ScrmRuleSet::EndPlay();
    }
}

void MiniGameJumpBallPreGameC::OnEnter(float dt)
{
    GamebreakerSetDisabled(1);
    ScrmSetOffenseTeam(0);
    PreGamePhase::OnEnter(dt);
    HudSetScoreTableRows(4);
    HudSetScoreTableHeaders("Player", "Points");
    HudPost3AOff();
    StyleTrackerSetEnabled(0);
    if (mUnknown4) {
        JumpBallScoreTable_t *pTable = MiniGameJumpBallGetTable();
        int ids[2][7];
        int others[2][7];
        unsigned char team;
        unsigned short i;
        for (team = 0; team <= 1; team++) {
            QueryCursor cursor;
            cursor.mUnknown0 = 0;
            cursor.mUnknown4 = 0;
            cursor.mUnknown8 = -1;
            cursor.mUnknown12 = 0;
            TDbCompilePerformOp(0, "declare \212 cursor for select * from 'YALP' where ('DIGT' = \203)\n", &cursor, team);
            for (unsigned short i = 0; i <= 6; i++) {
                TDbCompilePerformOp(0, "fetch from \212 'DIGP' into \202 and 'DIOP' into \202\n", &cursor,
                                    &ids[team][i], &others[team][i]);
                PlyrGet(team, i)->mUnknown2908 = ids[team][i];
            }
            if (cursor.mUnknown0) {
                TDbSQLDestroyCursor(&cursor);
            }
        }
        for (unsigned short i = 0, j = 2; i <= 1; i++, j++) {
            PlyrInfo_t *pFirst = PlyrGet(0, i);
            PlyrInfo_t *pSecond = PlyrGet(1, j);
            unsigned short id = pFirst->mUnknown2908;
            pFirst->mUnknown2908 = pSecond->mUnknown2908;
            pSecond->mUnknown2908 = id;
        }
        for (i = 0; i <= 3; i++) {
            PlyrInfo_t *pPlayer = PlyrGet(1, i);
            JumpBallScoreEntry_t *pEntry = &pTable->mEntries[i];
            pEntry->mUnknown0 = pPlayer->mUnknown2908;
            pEntry->mUnknown12 = 255;
            pEntry->mUnknown16 = 0;
            pEntry->mUnknown14 = 0;
            pEntry->mUnknown10 = 0;
            pEntry->mUnknown8 = 0;
            pEntry->mUnknown4 = 0;
            pEntry->mUnknown13 = 0;
        }
        for (int pad = 0; pad <= 3; pad++) {
            int port = GameTextFindPlayerPad(pad);
            int id = PortDbGetControlledPlayer(port);
            if (id >= 0) {
                int found = 0;
                for (team = 0; team <= 1 && !found; team++) {
                    for (i = 0; i <= 6; i++) {
                        if (others[team][i] == id) {
                            id = ids[team][i];
                            found = 1;
                            break;
                        }
                    }
                }
                for (i = 0; i <= 3; i++) {
                    if (pTable->mEntries[i].mUnknown0 == id) {
                        pTable->mEntries[i].mUnknown12 = port;
                        break;
                    }
                }
            }
        }
        TutorialReleasePause();
        mUnknown4 = 0;
    }
    ScrmSetDriveStartDistance(ScrmGetGoalLineY() + -15.0f);
    ScrmPlaceBallForDrive(0);
    for (unsigned char team = 0; team <= 1; team++) {
        for (unsigned short i = 0; i <= 6; i++) {
            PlyrGet(team, i)->mpUnknown4->mUnknown20 &= ~1U;
        }
    }
    FieldLinesEnable(0);
}

void MiniGameJumpBallPreGameC::OnUpdate(float value)
{
    if (MsgBoxIsClosed()) {
        EnterFirstPhase(value);
    }
}

void MiniGameJumpBallPreGameC::OnExit()
{
    PreGamePhase::OnExit();
    // FAKEMATCH: compiled-out assert; its empty do-while keeps team = 0 after the base call, as the target schedules it
    do { } while (0);
    for (unsigned char team = 0; team <= 1; team++) {
        for (unsigned short i = 0; i <= 6; i++) {
            PlyrInfo_t *pPlayer = PlyrGet(team, i);
            MiniGameReloadPlayer(pPlayer);
            PlyrStateQueueExitAndClear(0, pPlayer->mpState, pPlayer);
        }
    }
}

void MiniGameJumpBallPreGameC::ShowIntroScreen()
{
    if (GameRestartGetFlag() == 0) {
        MsgBoxShow("Jump Ball Battle", _MiniGame_pJumpBallIntro, "|^Done");
    }
}

void MiniGameJumpBallPreGameC::HideIntroScreen()
{
}

void MiniGameJumpBallPreGameC::EnterFirstPhase(float value)
{
    GamePlaySetMode(2, value);
}

void MiniGameJumpBallPrePlayC::OnEnter(float dt)
{
    unsigned int i;
    unsigned int count;
    FieldPoint_t point;

    PlyrMgrResetAll();
    count = MiniGameJumpBallGetTable()->mCount;
    MiniGameLineUpPlayers();
    PreSnapPhase::OnEnter(dt);
    MiniGameJumpBallGetTable()->mUnknown117 = 0;
    MiniGameJumpBallBenchUnused(&gMiniGameJumpBall, 1);
    point = ScrmGetBallSpot();
    for (i = 0; i < count; i++) {
        PlyrInfo_t *pPlayer = PlyrFindById(MiniGameJumpBallGetTable()->mEntries[i].mUnknown0);
        pPlayer->mMotion.mPos.mX = -(float)count * 1.125f + (float)i * 2.25f;
        pPlayer->mMotion.mPos.mY = point.mY + 30.0f;
    }
}

void MiniGameJumpBallPrePlayC::OnUpdate(float dt)
{
    GamePlaySetMode(3, dt);
    if (gMiniGameJumpBall.mUnknown36 != 0) {
        MiniGameGetCurrent()->UpdateCountdown();
    }
}

void MiniGameJumpBallPrePlayC::AssignControlledPlayers()
{
    unsigned char i;

    for (i = 0; i <= 3; i++) {
        PlyrInfo_t *pPlayer = PlyrFindById(MiniGameJumpBallGetTable()->mEntries[i].mUnknown0);
        if (pPlayer) {
            unsigned char value = MiniGameJumpBallGetTable()->mEntries[i].mUnknown12;
            if (value != 255 && MiniGameJumpBallGetTable()->mEntries[i].mUnknown13 == 0) {
                PlyrCtrlSetPadTeam(value, pPlayer->mIdBytes[2]);
                PlyrCtrlAssignPad(pPlayer, value);
            } else {
                PlyrCtrlReleasePlayer(pPlayer);
            }
        }
    }
}

void MiniGameJumpBallPrePlayC::SetupCamera()
{
}

void MiniGameJumpBallDuringPlayC::OnEnter(float dt)
{
    LivePlayPhase::OnEnter(dt);
    PlyrStarSetShown(1, 1);
    mUnknown8 = 0;
    mUnknown9 = 0;
    mUnknown4 = 0;
    MiniGameJumpBallStartRound(this);
}

void MiniGameJumpBallDuringPlayC::OnUpdate(float dt)
{
    unsigned char i;
    Ball_t *pBall;
    for (i = 0; i < BallsGetCount(); i++) {
        if (BallStateGet(BallGet(i), 0) == 4) {
            if (!mUnknown8) {
                mUnknown8 = 1;
                ClockRuleSetFlags(0x800);
                ClockRuleSnap();
            }
            MiniGameJumpBallSetBallThrown(&gMiniGameJumpBall, i, 1);
        }
    }
    if (gMiniGameJumpBall.mUnknown36) {
        int time = GameClockGetTimerValue(1);
        if (time != _MiniGame_iJumpBallLastSecond && (unsigned int)time <= 5) {
            _MiniGame_iJumpBallLastSecond = time;
            AudmonEventPost(20, 0);
        }
    }
    LivePlayPhase::OnUpdate(dt);
    if (gMiniGameJumpBall.mUnknown36) {
        MiniGameGetCurrent()->UpdateCountdown();
    }
    unsigned int count = BallsGetCount();
    int noneFree = 1;
    GameEventClear();
    for (unsigned int k = 0; k <= 3; k++) {
        PlyrInfo_t *pPlayer = PlyrGet(1, k);
        pBall = BallFindHeldBy(pPlayer);
        if (pBall) {
            i = BallGetIndex(pBall);
            if (!mUnknown5[i]) {
                mUnknown5[i] = 1;
                MiniGameJumpBallAddCatch(gMiniGameJumpBall.mpUnknown1C, pPlayer->mUnknown2908, BallGetCurrent() == pBall);
            }
        }
    }
    float minX = 3.4028235e38f;
    float maxX = 1.17549435e-38f;
    Vec3_t pos = {0.0f, 0.0f, 0.0f};
    Vec3_t *pTarget = &MiniGameJumpBallGetTable()->mUnknown80;
    i = 0;
    pTarget->mY = minX;
    for (; i < count;) {
        pBall = BallGet(i);
        if (BallIsVisible(pBall)) {
            int prev = BallStateGetPrev(pBall, 0);
            int state = BallStateGet(pBall, 0);
            if (state != 5 && !(prev == 4 && state == 1)) {
                BallGetPosition(pBall, &pos);
                noneFree = 0;
                if (pos.mX < minX) {
                    minX = pos.mX;
                }
                if (pos.mX > maxX) {
                    maxX = pos.mX;
                }
            }
            if (pos.mY < pTarget->mY) {
                *pTarget = pos;
            }
        }
        // FAKEMATCH: (holdout draft) one run-once do-while(0) around the increment raises its loop-depth weight in
        // global-alloc (compiled-out assert shape); the draft keeps it, the linked bytes are the original
        do {
            i++;
        } while (0);
    }
    if (!noneFree) {
        pTarget->mX = (maxX - minX) * 0.5f + minX;
    } else {
        pTarget->mX = 0.0f;
        pTarget->mY = -15.0f;
        pTarget->mZ = 2.0f;
    }
    RefreshFourPlayerScoreRows(this);
    MiniGameJumpBallC *pRules = &gMiniGameJumpBall;
    MiniGameJumpBallClampLineup(pRules);
    if (noneFree) {
        MiniGameJumpBallCheckRoundEnd(pRules);
        if (ScrmGetWinner() == 2) {
            MiniGameJumpBallStartRound(this);
        } else {
            MiniGameJumpBallGetTable()->mUnknown117 = 1;
            ScrmEndPlay();
        }
    }
}

void MiniGameJumpBallDuringPlayC::OnExit()
{
    LivePlayPhase::OnExit();
}

extern "C" {

void ResetBallsAndFieldPositions(MiniGameJumpBallDuringPlayC *p)
{
    unsigned int count = BallsGetCount();
    JumpBallScoreTable_t *pTable = MiniGameJumpBallGetTable();
    Vec3_t position;
    int angles[3];
    FieldPoint_t origin;
    origin.mX = 0.0f;
    origin.mY = -15.0f;
    ScrmSetBallSpot(origin);
    Ball_t *pCurrent = BallGetCurrent();
    unsigned char i;
    for (i = 0; i < count; i++) {
        Ball_t *pBall = BallGet(i);
        if (BallGetHolder(pBall)) {
            BallReleaseStill(pBall, 5, 0);
        }
        if (pBall == pCurrent) {
            BallReleaseStill(pBall, 6, 0);
        }
        position.mX = origin.mX + i * 0.33f;
        position.mY = origin.mY;
        position.mZ = 0.3f;
        BallSetPosition(pBall, &position);
        angles[0] = 0;
        angles[1] = 0xFFC00000;
        angles[2] = 0xFFC00000;
        BallRestAtAngles(pBall, angles);
        BallSetSpinMode(pBall, 0);
        BallPrimeKickUp(pBall);
    }
    for (i = 0; i <= 2; i++) {
        MiniGameJumpBallPickLandingSpot(&pTable->mUnknown92[i]);
        unsigned int j = 0;
        while (j < i) {
            if (Vec2Distance(&pTable->mUnknown92[i], &pTable->mUnknown92[j]) < 4.0f) {
                MiniGameJumpBallPickLandingSpot(&pTable->mUnknown92[i]);
                j = 0;
            } else {
                j++;
            }
        }
    }
}

void MiniGameJumpBallStartRound(MiniGameJumpBallDuringPlayC *p)
{
    MiniGameJumpBallBenchUnused(&gMiniGameJumpBall, 1);
    ResetBallsAndFieldPositions(p);
    FieldPoint_t origin = ScrmGetBallSpot();
    unsigned int count = BallsGetCount();
    memset(p->mUnknown5, 0, 3);
    unsigned char first = SyncRandGetRange(0, 3);
    unsigned int players = MiniGameJumpBallGetTable()->mUnknown119;
    unsigned int i;
    unsigned char ball;
    PlyrStateMsg_t message;
    for (i = 0; i < players; i++) {
        PlyrInfo_t *pPlayer = PlyrGet(0, i);
        if (i == first) {
            ball = 0;
        } else if (i == 0) {
            ball = first;
        } else {
            ball = i;
        }
        Ball_t *pBall = BallGet(ball);
        BallSetVisible(pBall, 1);
        BallGiveToPlayer(pBall, pPlayer);
        MiniGameJumpBallSetBallThrown(&gMiniGameJumpBall, ball, 0);
        pPlayer->mMotion.mPos.mX = -((float)players * 0.5f * 2.0f) + (float)i * 2.0f;
        pPlayer->mMotion.mPos.mY = origin.mY;
        if (pPlayer->mUnknown2913 == 0) {
            pPlayer->mMotion.mFacing = 0;
        } else {
            pPlayer->mMotion.mFacing = 0x800000;
            pPlayer->mMotion.mPos.mX = pPlayer->mMotion.mPos.mX + 0.5f;
        }
        PlyrStateQueueExitAndClear(0, pPlayer->mpState, pPlayer);
        memset(&message, 0, 4);
        message.mId = 51;
        float delay = (signed char)SyncRandGetRange(0, 15) * (1.0f / 60.0f);
        if (p->mUnknown8 == 1) {
            if (p->mUnknown9 == 1) {
                message.mUnknown1[0] = (int)((delay + 1.5f) * 32.0f);
            } else {
                message.mUnknown1[0] = (int)((delay + 0.4f) * 32.0f);
            }
        } else {
            message.mUnknown1[0] = (int)((delay + 2.0f) * 32.0f);
        }
        PlyrStateQueueSet(0, pPlayer->mpState, &message, pPlayer);
        PlyrBallReleaseStart(pPlayer, 8, 15, 5, 0);
        memset(&message, 0, 4);
        message.mId = 62;
        message.mUnknown1[0] = 0;
        message.mUnknown1[1] = 0;
        PlyrStateQueueAppend(0, pPlayer->mpState, &message, pPlayer);
        // FAKEMATCH: store order of the control block chosen by search to match the target's schedule
        if (pPlayer->mUnknown2913 == 0) {
            pPlayer->mUnknown512.mUnknown0 = 1.0f;
            pPlayer->mUnknown512.mUnknown14 = 3;
            pPlayer->mUnknown512.mUnknown8 = 0;
            pPlayer->mUnknown512.mUnknown4 = 0xC38E39;
        } else {
            pPlayer->mUnknown512.mUnknown0 = 1.0f;
            pPlayer->mUnknown512.mUnknown14 = 3;
            pPlayer->mUnknown512.mUnknown8 = 0x800000;
            pPlayer->mUnknown512.mUnknown4 = 0xBC71C7;
        }
    }
    p->mUnknown4 += players;
    if (p->mUnknown4 > 2) {
        p->mUnknown4 = 0;
        SndgEventSetCrowdCycle(1);
    }
    Vec3_t offField = {2048.0f, 2048.0f, 0.0f};
    for (; i < count; i++) {
        if (i == first) {
            ball = 0;
        } else {
            ball = i;
        }
        Ball_t *pBall = BallGet(ball);
        BallSetVisible(pBall, 0);
        BallSetPosition(pBall, &offField);
        MiniGameJumpBallSetBallThrown(&gMiniGameJumpBall, ball, 1);
    }
    unsigned int total = MiniGameJumpBallGetTable()->mCount;
    for (i = 0; i < total; i++) {
        PlyrInfo_t *pPlayer = PlyrFindById(MiniGameJumpBallGetTable()->mEntries[i].mUnknown0);
        if (MiniGameJumpBallGetTable()->mEntries[i].mUnknown12 == 0xFF &&
            PlyrStateQueueFind(0, pPlayer->mpState, 95, 0xFFFF) == 0xFFFF) {
            memset(&message, 0, 4);
            message.mId = 95;
            PlyrStateQueueAppend(0, pPlayer->mpState, &message, pPlayer);
        }
    }
    CamGameSetModeAll(12);
    CamGameSelectCamera(0);
    CamGameSetFocusAll(7, BallGetCurrentIndex());
    p->mUnknown9 = 0;
}

void RefreshFourPlayerScoreRows(MiniGameJumpBallDuringPlayC *p)
{
    for (unsigned char i = 0; i <= 3; i++) {
        if (MiniGameJumpBallGetTable()->mEntries[i].mUnknown13 == 0) {
            char score[16];
            char name[20];
            strncpy(name, PlyrFindById(MiniGameJumpBallGetTable()->mEntries[i].mUnknown0)->mUnknown2927 + 21, sizeof(name));
            JumpBallScoreEntry_t *pEntries = MiniGameJumpBallGetTable()->mEntries;
            snprintf(score, sizeof(score), "%d",
                        pEntries[i].mUnknown10 + pEntries[i].mUnknown8 * 2);
            HudSetScoreTableRow(i + 1, name, score, "", MiniGameJumpBallGetTable()->mEntries[i].mUnknown12);
        } else {
            HudSetScoreTableRow(i + 1, "", "", "", 255);
        }
    }
}

} /* extern "C" */

int MiniGameJumpBallPostPlayC::IsFinished(int busy)
{
    ForceFinish();
    return 1;
}

void MiniGameJumpBallPostPlayC::OnExit()
{
    unsigned char team;

    PostPlayPhase::OnExit();
    if (ScrmGetPlayTurnovers() == 1 || ScrmGetPlayTurnovers() == 3) {
        ScrmChangePossession(1);
        ScrmSetPlayTurnovers(0);
    }
    AssignEngageSysReset();
    team = ScrmGetOffenseTeam();
    PlayBookRestoreSelection(team);
}

void MiniGameJumpBallPostPlayC::Finish(float dt)
{
    if (InGameOverlayGetState() != 4) {
        InGameOverlayReset();
    }
    if (ScrmGetWinner() == 2) {
        GamePlaySetMode(2, dt);
    } else {
        ClockRuleEndPeriod();
    }
}

void MiniGameJumpBallPostPlayC::SetupCamera()
{
}

int MiniGameJumpBallPostPlayC::GetBusy(float dt)
{
    CelebrationBlocksStopAll();
    return 0;
}

MiniGameDepthRecord_t _MiniGame_aJumpBallDepth[2] = {
    {2, {8, 5, 0, 10, 8, 0, 0, 0, 5, 0}, 0},
    {0, {0, 0, 0, 0, 0, 0, 10, 0, 0, 0}, 0},
};

int _MiniGame_aJumpBallAwards[12] = {17, 33, 19, 18, 30, 27, 28, 29, 31, 32, 10, 0};

void MiniGameJumpBallGameEndC::OnEnter(float dt)
{
    unsigned int i;

    ClockRuleClearFlags(2048);
    GameClockStopTimer(1);
    for (i = 0; i < 4; i++) {
        PlyrFindById(MiniGameJumpBallGetTable()->mEntries[i].mUnknown0)->mUnknown9[2] = 1;
    }
    MiniGameGetCurrent()->UpdateRecords();
    MiniGameGetCurrent()->AssignPlayerAwards(_MiniGame_aJumpBallAwards);
    UISProcessHint(gUISMainInfo, 0x8000003A, 0, 0);
    if (StoryEventsGetCurrentEvent()) {
        StoryEventsSetRewardPenalty(MiniGameJumpBallGetUserRank(&gMiniGameJumpBall));
    }
    GameEndPhase::OnEnter(dt);
}

void MiniGameJumpBallGameEndC::OpenSummaryScreen()
{
    PauseOpenScreen(3, 19, -1);
}

void MiniGameJumpBallGameEndC::CloseSummaryScreen()
{
    UISUnloadScreen(gUISMainInfo, 3, 19, 1);
}

MiniGameJumpBallC::MiniGameJumpBallC()
{
    mpUnknown1C = 0;
    mUnknown32 = 0;
    mUnknown36 = 0;
    mUnknown40 = 0;
    mState.mCount = 2;
    mState.mpRecords = _MiniGame_aJumpBallDepth;
}

void MiniGameJumpBallC::Start()
{
    void *pHandle = 0;
    int allocate = IsTutorial() == 0;
    JumpBallScoreTable_t *pTable;

    mpUnknown1C = new (0) MiniGameJumpBallData;
    if (allocate) {
        pHandle = SyncStateRegister(0, (void **)&mpUnknown1C->mpUnknown36, sizeof(JumpBallScoreTable_t), 0, 0x4D474A42);
        pTable = (JumpBallScoreTable_t *)SyncStateGetData(pHandle);
    } else {
        mpUnknown1C->mpUnknown36 = (JumpBallScoreTable_t *)MemAllocMem(sizeof(JumpBallScoreTable_t), 0, 0);
        pTable = mpUnknown1C->mpUnknown36;
    }
    memset(pTable, 0, sizeof(JumpBallScoreTable_t));
    pTable->mCount = 4;
    pTable->mUnknown119 = 3;
    pTable->mUnknown125 = 2;
    pTable->mUnknown124 = 0;
    pTable->mUnknown126 = 0;
    pTable->mUnknown120 = GameOptionsGet(14);
    if (pTable->mUnknown120 != 0) {
        GameOptionsSet(14, 0);
    }
    if (allocate) {
        SyncStateCommit(pHandle);
    }
    ScrmSetRuleSet(&mpUnknown1C->mUnknown32);
    PreGameSetPhase(&mpUnknown1C->mUnknown0);
    PreSnapSetPhase(&mpUnknown1C->mUnknown8);
    LivePlayPhaseSetActive(&mpUnknown1C->mUnknown12);
    PostPlaySetPhase(&mpUnknown1C->mUnknown24);
    GameEndSetPhase(&mpUnknown1C->mUnknown28);
    mpUnknown1C->mpUnknown36->mUnknown116 = GameOptionsGet(19);
    if (mpUnknown1C->mpUnknown36->mUnknown116 != 0) {
        GameOptionsSet(19, 0);
    }
    PlyrStarSetBallRingEnabled(0);
}

void MiniGameJumpBallC::Stop()
{
    PlyrStarSetBallRingEnabled(1);
    if (mpUnknown1C->mpUnknown36->mUnknown116 != 0) {
        GameOptionsSet(19, 1);
    }
    PreGameSetPhase(0);
    PreSnapSetPhase(0);
    LivePlayPhaseSetActive(0);
    PostPlaySetPhase(0);
    GameEndSetPhase(0);
    if (mpUnknown1C->mpUnknown36->mUnknown120 != 0) {
        GameOptionsSet(14, mpUnknown1C->mpUnknown36->mUnknown120);
    }
    ScrmSetRuleSet(0);
    if (IsTutorial()) {
        MemFree(mpUnknown1C->mpUnknown36);
    }
    delete mpUnknown1C;
    mpUnknown1C = 0;
}

extern "C" {

static inline unsigned int JumpBallScore(JumpBallScoreEntry_t *pEntry)
{
    return pEntry->mUnknown10 + pEntry->mUnknown8 * 2;
}

int MiniGameJumpBallIsTied(MiniGameJumpBallC *p)
{
    int result;
    if (p->mUnknown40 == 0) {
        JumpBallScoreTable_t *pTable = p->mpUnknown1C->mpUnknown36;

        result = JumpBallScore(&pTable->mEntries[0]) == JumpBallScore(&pTable->mEntries[1]);
    } else {
        JumpBallScoreTable_t *pTable = p->mpUnknown1C->mpUnknown36;
        unsigned int score = JumpBallScore(&pTable->mEntries[0]);
        int lower = 0;
        unsigned int i;

        for (i = 1; i < pTable->mCount; i++) {
            if (JumpBallScore(&pTable->mEntries[i]) < score) {
                lower = 1;
            }
        }
        result = !lower;
    }
    return result;
}

void MiniGameJumpBallClampLineup(MiniGameJumpBallC *p)
{
    unsigned int i;
    unsigned int count;
    PlyrInfo_t *pPlayer;

    count = p->mpUnknown1C->mpUnknown36->mUnknown119;
    for (i = 0; i < count; i++) {
        pPlayer = PlyrGet(0, i);
        float limit = ScrmGetTeamSetupSpot(0).mY;
        if (pPlayer->mMotion.mPos.mY > limit) {
            pPlayer->mMotion.mPos.mY = limit;
        }
    }
    count = p->mpUnknown1C->mpUnknown36->mCount;
    for (i = 0; i < count; i++) {
        pPlayer = PlyrFindById(p->mpUnknown1C->mpUnknown36->mEntries[i].mUnknown0);
        float limit = ScrmGetTeamSetupSpot(1).mY + 5.0f;
        if (pPlayer->mMotion.mPos.mY < limit) {
            pPlayer->mMotion.mPos.mY = limit;
        }
    }
}

void MiniGameJumpBallEliminate(MiniGameJumpBallC *p, unsigned int index, unsigned char value)
{
    PlyrInfo_t *pPlayer;
    PlyrInfo_t *pOther;

    p->mpUnknown1C->mpUnknown36->mEntries[index].mUnknown13 = 1;
    p->mpUnknown1C->mpUnknown36->mCount--;
    p->mpUnknown1C->mpUnknown36->mUnknown119--;
    pPlayer = PlyrFindById(p->mpUnknown1C->mpUnknown36->mEntries[index].mUnknown0);
    PlyrCtrlReleasePlayer(pPlayer);
    if (value) {
        pOther = PlyrGet(1, p->mpUnknown1C->mpUnknown36->mCount);
        if (pOther != pPlayer) {
            MiniGameSwapPlayers(pPlayer, pOther);
        }
        MiniGameBenchPlayer(pOther);
        HudSetScoreTableRows(p->mpUnknown1C->mpUnknown36->mCount);
    }
}

void MiniGameJumpBallCheckRoundEnd(MiniGameJumpBallC *p)
{
    char text[83];
    char line[83];
    int over = 0;
    unsigned char sudden = 0;
    JumpBallScoreTable_t *pTable;
    PlyrInfo_t *pPlayer;
    unsigned int i;
    bool last;
    MiniGameJumpBallDuringPlayC *pState;
    JumpBallScoreEntry_t *pEntries;
    JumpBallScoreEntry_t *pRows;

    if ((p->mUnknown36 != 0 && GameClockGetTimerValue(1) == 0) ||
        (p->mUnknown32 != 0 &&
         p->mpUnknown1C->mpUnknown36->mEntries[0].mUnknown10 +
                 p->mpUnknown1C->mpUnknown36->mEntries[0].mUnknown8 * 2 >= p->mUnknown32)) {
        if (MiniGameJumpBallIsTied(p)) {
            pTable = p->mpUnknown1C->mpUnknown36;
            if (pTable->mUnknown124 == 0) {
                pTable->mUnknown124 = 1;
                HudShowCallout("Sudden Death!");
            }
        } else {
            over = 1;
            pTable = p->mpUnknown1C->mpUnknown36;
            if (pTable->mUnknown124 != 0) {
                sudden = 1;
            }
            pTable->mUnknown124 = 0;
        }
    }
    if (!over) {
        return;
    }
    if (p->mUnknown40 == 0) {
        p->mpUnknown1C->mpUnknown36->mUnknown126 = sudden;
        MiniGameJumpBallEndRound(&p->mpUnknown1C->mUnknown32);
        return;
    }
    strncpy(text, "Starting next round.\n", sizeof(text));
    for (i = 3; i != 0; i--) {
        if (p->mpUnknown1C->mpUnknown36->mEntries[i].mUnknown13 == 0) {
            pPlayer = PlyrFindById(p->mpUnknown1C->mpUnknown36->mEntries[i].mUnknown0);
            snprintf(line, sizeof(line), "Eliminated %s %s.\n", pPlayer->mUnknown2927,
                        pPlayer->mUnknown2927 + 21);
            strncat(text, line, sizeof(text) - strlen(text));
            pEntries = p->mpUnknown1C->mpUnknown36->mEntries;
            if (pEntries[i].mUnknown10 + pEntries[i].mUnknown8 * 2 !=
                pEntries[i - 1].mUnknown10 + pEntries[i - 1].mUnknown8 * 2) {
                break;
            }
        }
    }
    last = i == 1;
    for (; i <= 3; i++) {
        if (p->mpUnknown1C->mpUnknown36->mEntries[i].mUnknown13 == 0) {
            MiniGameJumpBallEliminate(p, i, !last);
        }
    }
    if (last) {
        p->mpUnknown1C->mpUnknown36->mUnknown126 = sudden;
        MiniGameJumpBallEndRound(&p->mpUnknown1C->mUnknown32);
        return;
    }
    HudShowCallout(text);
    for (i = 0; i < 4; i++) {
        pRows = p->mpUnknown1C->mpUnknown36->mEntries;
        if (pRows[i].mUnknown10 + pRows[i].mUnknown8 * 2 > pRows[i].mUnknown4) {
            pRows[i].mUnknown4 = pRows[i].mUnknown10 + pRows[i].mUnknown8 * 2;
        }
        pRows[i].mUnknown14 += pRows[i].mUnknown8;
        pRows[i].mUnknown16 += pRows[i].mUnknown10;
        pRows[i].mUnknown8 = 0;
        pRows[i].mUnknown10 = 0;
    }
    ClockRuleClearFlags(0x800);
    GameClockStopTimer(1);
    GameClockSetTimer(1, GameClockGetTimerStart(1));
    pState = &p->mpUnknown1C->mUnknown12;
    pState->mUnknown9 = 1;
    pState->mUnknown8 = 0;
}

void MiniGameJumpBallGetLandingSpot(int index, Vec3_t *pOut)
{
    pOut->mX = (MiniGameJumpBallGetTable()->mUnknown92 + index)->mX;
    pOut->mY = (MiniGameJumpBallGetTable()->mUnknown92 + index)->mY;
    pOut->mZ = 0.0f;
}

int MiniGameJumpBallPickBall(PlyrInfo_t *p, unsigned char *pIndex)
{
    unsigned int count = BallsGetCount();
    int result = 0;
    float best = -3.4028234663852886e38f;

    if (p->mUnknown8 != 255) {
        return MiniGameJumpBallPickBallAhead(p, pIndex);
    }
    *pIndex = 0;
    unsigned int players = MiniGameJumpBallGetTable()->mCount;
    unsigned char i;

    for (i = 0; i < count; i++) {
        Ball_t *pBall = BallGet(i);
        float score = 0.0f;

        if (BallIsVisible(pBall) && BallStateGet(pBall, 0) == 4) {
            Vec3_t position;
            BallGetLandingPoint(pBall, &position);
            float distance = Vec2Distance(&position, &p->mMotion.mPos);
            score = SyncRandGetFloatRange(0, score, 0.75f);
            if (i == 0) {
                score += 0.5f;
            }
            unsigned char closer = 0;
            unsigned char j;
            for (j = 0; j < players; j++) {
                PlyrInfo_t *pOther = PlyrGet(1, j);
                if (pOther != p && !(Vec2Distance(&position, &pOther->mMotion.mPos) >= distance)) {
                    closer++;
                }
            }
            score -= closer * closer * 1.5f;
            if (!(score <= best)) {
                *pIndex = i;
                best = score;
                result = 1;
            }
        }
    }
    return result;
}

int MiniGameJumpBallPickBallAhead(PlyrInfo_t *p, unsigned char *pIndex)
{
    unsigned int count = BallsGetCount();
    int result = 0;
    *pIndex = 0;
    float best = -3.4028234663852886e38f;
    MiniGameJumpBallGetTable();
    unsigned char i;

    for (i = 0; i < count; i++) {
        Ball_t *pBall = BallGet(i);
        if (BallIsVisible(pBall) && BallStateGet(pBall, 0) == 4) {
            Vec3_t position;
            FieldPoint_t delta;
            BallGetLandingPoint(pBall, &position);
            Vec2Sub(&delta, &position, &p->mMotion.mPos);
            int direction = delta.Heading();
            float weight = MathAngleDiff(direction, p->mUnknown512.mUnknown4);
            weight *= 0.00000011920928955078125f;
            weight = 1.0f - weight;
            weight *= 5.0f;
            weight *= p->mUnknown512.mUnknown0;
            float score = weight - Vec2Distance(&position, &p->mMotion.mPos);
            if (!(score <= best)) {
                *pIndex = i;
                best = score;
                result = 1;
            }
        }
    }
    return result;
}

} /* extern "C" */

void MiniGameJumpBallC::FillDepthChart(int value, int *list, int *ids)
{
    unsigned char i;

    for (i = 0; i < 7 && list[i] != 32767; i++) {
        ids[i] = ids[i + 7] = list[i];
    }
}

void MiniGameJumpBallC::AutoFillDepthChart(int value, int *list, int *ids, unsigned int a, int b)
{
    FillDepthChart(value, list, ids);
}

void MiniGameJumpBallC::UpdateRecords()
{
    for (unsigned short i = 0; i <= 3; i++) {
        if (mpUnknown1C->mpUnknown36->mEntries[i].mUnknown12 == 255) {
            continue;
        }
        char name[32];
        if (!UserProfileGetPadName(GameTextGetPadPlayer(mpUnknown1C->mpUnknown36->mEntries[i].mUnknown12), name, 31)) {
            continue;
        }
        QueryResult result;
        QueryCursor cursor;
        unsigned int score = 0;
        int key = 0;
        cursor.mUnknown0 = 0;
        cursor.mUnknown4 = 0;
        cursor.mUnknown8 = -1;
        cursor.mUnknown12 = 0;
        TDbCompilePerformOp(&result, "use 'EVAS' declare \x8a fastcursor for select 'SJSH' into \x85 and 'KPSH' into \x82 from 'BJSH' order by 'SJSH' asc and 'KPSH' asc\n",
                    &cursor, &score, &key);
        cursor.mUnknown4 = 0;
        TDbCompilePerformOp(0, "fetch from \212\n", &cursor);
        // FAKEMATCH: never-read clamp of a copy of score after the fetch (no code is left for it); it keeps score read here, so
        // sched1 issues the cursor -1 store after the declare call argument copies as in the target.
        {
            unsigned int t = score;
            if (t > 9)
                t = 9;
        }
        if (cursor.mUnknown0) {
            // FAKEMATCH: compiled-out assert; with the one below it ends the cse path into this
            // block, so the zero, &cursor and &info are set once ahead of the tests and loop.c hoists them
            do { } while (0);
            TDbSQLDestroyCursor(&cursor);
        }
        // FAKEMATCH: compiled-out assert (see above)
        do { } while (0);
        MiniGameSlotInfo_t info;
        MiniGameJumpBallGetEntryInfo(this, i, &info);
        if (score < (unsigned int)info.mUnknown8) {
            int id = 0;
            int code = 0; // FAKEMATCH: code only receives the dead store of the error status below
            int status = TDbCompilePerformOp(0, "use 'EVAS' select 'KPSH' into \202 from 'RCSH' where 'KUSH' = \210\n", &id, name);
            if (status != 0 && status != 23) {
                code = status; // FAKEMATCH: dead store of the error status (the target's status == 0 / == 23 tests)
            }
            if (status == 23) {
                id = UserProfileGetFreeKey(0x52435348, 0x4B505348, 0, 255);
                if (id == -1) {
                    continue;
                }
                TDbCompilePerformOp(0, "use 'EVAS' insert into 'RCSH' set 'KPSH' = \202 and 'KUSH' = \210 and 'WGSH' = 0 and 'LGSH' = 0 and 'PTSH' = 0 and 'TPSH' = 0 and 'TRSH' = 0 and 'TDSH' = 0 and 'TSSH' = 0 and 'CISH' = 0 and 'RFSH' = 0 and 'GTSH' = 0 and '2TSH' = 0 and 'TTSH' = 0 and 'CNWH' = 0\n", id, name);
            }
            if (id != -1) {
                TDbCompilePerformOp(&result, "use 'EVAS' update 'BJSH' set 'SJSH' = \x85 and 'UBJH' = \x82 where 'KPSH' = \x82\n",
                            info.mUnknown8, id, key);
            }
        }
    }
}

extern "C" {

PlyrInfo_t *MiniGameJumpBallGetLeader(MiniGameJumpBallC *p)
{
    return PlyrFindById(gMiniGameJumpBall.mpUnknown1C->mpUnknown36->mEntries[0].mUnknown0);
}

} /* extern "C" */

int MiniGameJumpBallC::IsWinnerUserTeam()
{
    if (GameModeTypeGet() == 7) {
        return MiniGameJumpBallGetUserRank(this) <= 2;
    }
    return gMiniGameJumpBall.mpUnknown1C->mpUnknown36->mEntries[0].mUnknown12 != 255;
}

extern "C" {

void MiniGameJumpBallResetScores(MiniGameJumpBallC *p)
{
    unsigned char i;

    p->mpUnknown1C->mpUnknown36->mCount = 4;
    p->mpUnknown1C->mpUnknown36->mUnknown119 = 3;
    p->mpUnknown1C->mpUnknown36->mUnknown124 = 0;
    p->mpUnknown1C->mpUnknown36->mUnknown125 = 2;
    for (i = 0; i <= 3; i++) {
        JumpBallScoreEntry_t *pEntries = p->mpUnknown1C->mpUnknown36->mEntries;

        pEntries[i].mUnknown4 = pEntries[i].mUnknown8 = pEntries[i].mUnknown10 =
            pEntries[i].mUnknown14 = pEntries[i].mUnknown16 = 0;
        p->mpUnknown1C->mpUnknown36->mEntries[i].mUnknown13 = 0;
        PlyrGet(1, i)->mUnknown9[2] = 1;
    }
}

void MiniGameJumpBallGetCameraSpot(MiniGameJumpBallC *p, Vec3_t *pOut)
{
    *pOut = p->mpUnknown1C->mpUnknown36->mUnknown80;
}

void MiniGameJumpBallBenchUnused(MiniGameJumpBallC *p, int value)
{
    unsigned char begin = MiniGameJumpBallGetTable()->mUnknown119;

    MiniGameBenchPlayersFrom(1, 4);
    if (value) {
        unsigned int i;

        for (i = 0; i < 4; i++) {
            if (MiniGameJumpBallGetTable()->mEntries[i].mUnknown13) {
                MiniGameBenchPlayer(PlyrFindById(MiniGameJumpBallGetTable()->mEntries[i].mUnknown0));
            }
        }
    }
    MiniGameBenchPlayersFrom(0, begin);
}

PlyrInfo_t *MiniGameJumpBallGetPlayer(MiniGameJumpBallC *p, int index)
{
    return PlyrFindById(p->mpUnknown1C->mpUnknown36->mEntries[index].mUnknown0);
}

} /* extern "C" */

int MiniGameJumpBallC::SelectDepthRecord(AutoDepthPlayer_t *pRecords, unsigned int count)
{
    unsigned int n = 0;
    unsigned int i;

    for (i = 0; i < count; i++) {
        if (pRecords[i].excluded) {
            n++;
        }
    }
    return n > 3;
}

extern "C" {

void MiniGameJumpBallGetPassSpot(MiniGameJumpBallC *p, FieldPoint_t *pOut)
{
    pOut->mX = 0.0f;
    pOut->mY = ScrmGetBallSpot().mY + 20.0f + 10.0f;
}

char *_MiniGame_pOpenFieldIntro = "Open Field Showdown\n\nScore against your opponent in an open field situation, then stop your opponent from scoring in the very same situation.";
int _MiniGame_iOpenFieldLastSecond = 0;

void MiniGameJumpBallGetEntryInfo(MiniGameJumpBallC *p, int index, MiniGameSlotInfo_t *pInfo)
{
    JumpBallScoreEntry_t *pEntry = &p->mpUnknown1C->mpUnknown36->mEntries[index];

    pInfo->mUnknown4 = pEntry->mUnknown16 + pEntry->mUnknown14 * 2;
    pInfo->mUnknown8 = pEntry->mUnknown4;
    pInfo->mUnknown12 = pEntry->mUnknown14;
    pInfo->mUnknown16 = pEntry->mUnknown16;
    pInfo->mpObject = PlyrFindById(pEntry->mUnknown0);
    pInfo->mUnknown20 = pEntry->mUnknown12;
    pInfo->mUnknown21 = index;
}

int MiniGameJumpBallGetUserRank(MiniGameJumpBallC *p)
{
    MiniGameSlotInfo_t info;
    unsigned char result = 0;
    int i;

    for (i = 0; i <= 3; i++) {
        if (MiniGameJumpBallGetTable()->mEntries[i].mUnknown12 != 255) {
            MiniGameJumpBallGetEntryInfo(p, i, &info);
            result = info.mUnknown21;
            break;
        }
    }
    return result;
}

} /* extern "C" */

int MiniGameJumpBallC::GetPlayerStat(int kind, int team, int index, PlyrInfo_t *pPlayer)
{
    MiniGameSlotInfo_t info;
    int result = 0;

    MiniGameJumpBallGetEntryInfo(this, index, &info);
    if (info.mpObject != 0) {
        switch (kind) {
        case 27:
            result = info.mUnknown16 + info.mUnknown12;
            break;
        case 28:
        case 29:
            result = info.mUnknown12;
            break;
        case 31:
            result = 0;
            break;
        case 32:
            DbMttsGetPlayerColumn(pPlayer->mUnknown2908, 0x64706467, &result);
            break;
        case 18:
            result = 4 - info.mUnknown21;
            break;
        case 17:
        case 19:
            result = info.mUnknown4;
            break;
        default:
            result = MiniGameC::GetPlayerStat(kind, team, index, pPlayer);
            break;
        }
    }
    return result;
}

int MiniGameJumpBallC::CheckAward(int team, int index, PlyrInfo_t *pPlayer, int kind)
{
    int result = 0;
    MiniGameSlotInfo_t info;

    if (team == 1 && (unsigned int)index <= 3) {
        MiniGameJumpBallGetEntryInfo(this, index, &info);
        PlyrInfo_t *pSlotPlayer = info.mpObject;
        if (pSlotPlayer != 0) {
            switch (kind) {
            case 27:
                {
                    int ok = pSlotPlayer != MiniGameJumpBallGetLeader(this) && IsBestPlayerStat(27, 1, index, pSlotPlayer, 1, 0);
                    result = ok;
                }
                break;
            case 28:
                {
                    int ok = !PlayerHasAward(1, index, 30) && IsBestPlayerStat(28, 1, index, pSlotPlayer, 3, 0);
                    result = ok;
                }
                break;
            case 29:
                result = GetPlayerStat(29, 1, index, pSlotPlayer) == 0;
                break;
            case 30:
                {
                    int ok = info.mUnknown16 == 0 && (unsigned int)info.mUnknown12 > 2;
                    result = ok;
                }
                break;
            case 31:
                result = IsBestPlayerStat(31, 1, index, pSlotPlayer, 1, 0);
                break;
            case 32:
                result = IsBestPlayerStat(32, 1, index, pSlotPlayer, 1, 0);
                break;
            case 17:
                {
                    int ok = IsBestPlayerStat(17, 1, index, pSlotPlayer, 1, 0) &&
                             (unsigned int)info.mUnknown4 >= (unsigned int)RecordsGetValue(23);
                    result = ok;
                }
                break;
            case 18:
                {
                    int ok = !PlayerHasAward(1, index, 33) && !PlayerHasAward(1, index, 19) &&
                             IsBestPlayerStat(18, 1, index, pSlotPlayer, 1, 0);
                    result = ok;
                }
                break;
            case 33:
                {
                    int ok = IsBestPlayerStat(18, 1, index, pSlotPlayer, 1, 0) && mpUnknown1C->mpUnknown36->mUnknown126;
                    result = ok;
                }
                break;
            case 19:
                if (IsBestPlayerStat(19, 1, index, pSlotPlayer, 1, 0)) {
                    MiniGameSlotInfo_t other;
                    unsigned int i;
                    result = 1;
                    for (i = 0; i <= 3; i++) {
                        if (index == i) {
                            continue;
                        }
                        MiniGameJumpBallGetEntryInfo(this, i, &other);
                        if ((unsigned int)info.mUnknown4 < (unsigned int)(other.mUnknown4 * 2)) {
                            result = 0;
                            break;
                        }
                    }
                }
                break;
            default:
                result = MiniGameC::CheckAward(team, index, pSlotPlayer, kind);
                break;
            }
        }
    }
    return result;
}

int MiniGameJumpBallC::GetActivePlayerCount(int team)
{
    if (team == 0) {
        return mpUnknown1C ? mpUnknown1C->mpUnknown36->mUnknown119 : 3;
    }
    return mpUnknown1C ? mpUnknown1C->mpUnknown36->mCount : 4;
}

int MiniGameJumpBallC::AllowsHotspotEffects()
{
    return 0;
}

int MiniGameJumpBallC::AllowsPause(int value)
{
    int result = 0;

    if (value != 255) {
        JumpBallScoreEntry_t *pEntry = MiniGameJumpBallGetTable()->mEntries;
        JumpBallScoreEntry_t *pEnd = pEntry + 3;
        int count = 0;

        for (; pEntry <= pEnd; pEntry++) {
            unsigned char kind = pEntry->mUnknown12;

            if (kind != 255 && pEntry->mUnknown13 == 0) {
                count++;
                if (kind == value) {
                    result = 1;
                    break;
                }
            }
        }
        if (count == 0) {
            result = 1;
        }
    }
    return result;
}

extern "C" {

JumpBallScoreTable_t *MiniGameJumpBallGetTable(void)
{
    return gMiniGameJumpBall.mpUnknown1C->mpUnknown36;
}

int MiniGameJumpBallAllBallsThrown(MiniGameJumpBallC *p)
{
    int result = 1;
    unsigned char i;

    for (i = 0; i < BallsGetCount(); i++) {
        if (p->mUnknown44[i] == 0) {
            result = 0;
            break;
        }
    }
    return result;
}

void MiniGameJumpBallSetBallThrown(MiniGameJumpBallC *p, int index, unsigned char value)
{
    p->mUnknown44[index] = value;
}

} /* extern "C" */

int MiniGameOpenFieldRulesC::GetScoreLimit()
{
    unsigned short score0 = ScrmGetTeamScore(0);
    unsigned short score1 = ScrmGetTeamScore(1);

    unsigned short high;

    if (score0 > score1) {
        high = score0;
    } else {
        high = score1;
    }
    return high + 8;
}

int MiniGameOpenFieldRulesC::GetWinner()
{
    return MiniGameOpenFieldGetData(MiniGameGetCurrent())->mpUnknown52->mUnknown32;
}

int MiniGameOpenFieldRulesC::IsNearWin(int team)
{
    MiniGameOpenFieldScore_t *pScore = MiniGameOpenFieldGetData(MiniGameGetCurrent())->mpUnknown52;
    int other = !team;
    unsigned int score = pScore->mUnknown24[team];
    unsigned int otherScore = pScore->mUnknown24[other];

    if (pScore->mUnknown20[team] < pScore->mUnknown16) {
        score++;
    }
    otherScore += pScore->mUnknown16 - pScore->mUnknown20[other];
    return score > otherScore;
}

int MiniGameOpenFieldRulesC::IsOpponentNearWin(int team)
{
    MiniGameOpenFieldScore_t *pScore = MiniGameOpenFieldGetData(MiniGameGetCurrent())->mpUnknown52;
    int other = !team;
    unsigned int score = pScore->mUnknown24[team];
    unsigned int otherScore = pScore->mUnknown24[other];

    score += pScore->mUnknown16 - pScore->mUnknown20[team];
    return score <= otherScore;
}

int MiniGameOpenFieldRulesC::GetScoreType()
{
    return 2;
}

int MiniGameOpenFieldRulesC::GetScore(int team)
{
    return MiniGameOpenFieldGetData(MiniGameGetCurrent())->mpUnknown52->mUnknown24[team];
}

unsigned int MiniGameOpenFieldRulesC::GetGoalLimit()
{
    return MiniGameOpenFieldGetData(MiniGameGetCurrent())->mpUnknown52->mUnknown16;
}

int MiniGameOpenFieldRulesC::GetGoalTotal(int team)
{
    return MiniGameOpenFieldGetData(MiniGameGetCurrent())->mpUnknown52->mUnknown20[team];
}

int MiniGameOpenFieldRulesC::GetGoalCount(int team)
{
    return MiniGameOpenFieldGetData(MiniGameGetCurrent())->mpUnknown52->mUnknown24[team];
}

unsigned short MiniGameOpenFieldRulesC::GetStopCount(int team)
{
    return MiniGameOpenFieldGetData(MiniGameGetCurrent())->mpUnknown52->mUnknown28[team];
}

int MiniGameOpenFieldRulesC::AllowsAudibles()
{
    unsigned int count0 = 0;
    unsigned int count1 = 0;
    int mode = MiniGameGetCurrent()->GetActivePlayerCount(0);
    int i;

    for (i = 0; i <= 6; i++) {
        if (PlyrGet(0, i)->mUnknown8 != 255) {
            count0++;
        } else if (PlyrGet(1, i)->mUnknown8 != 255) {
            count1++;
        }
    }
    if (mode == 2 && count0 <= 1 && count1 <= 1) {
        return 1;
    }
    return 0;
}

void MiniGameOpenFieldRulesC::ResetPlaySpot()
{
    int a = 1;
    MiniGameOpenFieldData *pRules = MiniGameOpenFieldGetData(MiniGameGetCurrent());
    ScrmPlayResult_t *o = ScrmGetPlayResult();
    if (ScrmGetSnapOffense() == ScrmGetOffenseTeam()) {
        a = 0;
    }
    int kind = AnmsGetPlayOutcome(o);
    ScrmRuleSet::ResetPlaySpot();
    if (pRules->mpUnknown52->mUnknown32 == 2) {
        pRules->mpUnknown52->mUnknown20[ScrmGetSnapOffense()]++;
        if (kind == 2) {
            if (a == 0) {
                pRules->mpUnknown52->mUnknown24[ScrmGetSnapOffense()]++;
            } else {
                pRules->mpUnknown52->mUnknown28[ScrmGetSnapDefense()]++;
                if (pRules->mpUnknown52->mUnknown24[ScrmGetSnapOffense()] != 0) {
                    pRules->mpUnknown52->mUnknown24[ScrmGetSnapOffense()]--;
                }
            }
        } else {
            pRules->mpUnknown52->mUnknown28[ScrmGetSnapDefense()]++;
        }
        MiniGameOpenFieldScore_t *pScore = pRules->mpUnknown52;
        if (pScore->mUnknown20[0] >= pScore->mUnknown16 && pScore->mUnknown20[1] >= pScore->mUnknown16) {
            if (pScore->mUnknown24[0] > pScore->mUnknown24[1]) {
                pScore->mUnknown32 = 0;
            } else if (pScore->mUnknown24[1] > pScore->mUnknown24[0]) {
                pScore->mUnknown32 = 1;
            } else {
                pScore->mUnknown16++;
            }
        }
        if (a == 0 ? kind != 8 : kind == 8) {
            ScrmSetOffenseTeam(ScrmGetDefenseTeam());
        } else if (kind != 8) {
            ScrmMirrorField(0, 1);
        }

        int team = ScrmGetOffenseTeam();
        if (ScrmGetActivePlayerCount(team) == 2) {
            FormationLineupSwapAllUser(1, team, 0, 2);
        }
        ScrmPlaceBallForDrive(1);
    }
    ((MiniGameOpenFieldC *)MiniGameGetCurrent())->UpdateScoreRows(ScrmGetSnapOffense(), 0);
}

void MiniGameOpenFieldRulesC::ResetGame(int team)
{
    MiniGameOpenFieldData *pRules = MiniGameOpenFieldGetData(MiniGameGetCurrent());

    ScrmRuleSet::ResetGame(team);
    memset(pRules->mpUnknown52->mUnknown20, 0, sizeof(pRules->mpUnknown52->mUnknown20));
    memset(pRules->mpUnknown52->mUnknown24, 0, sizeof(pRules->mpUnknown52->mUnknown24));
    memset(pRules->mpUnknown52->mUnknown28, 0, sizeof(pRules->mpUnknown52->mUnknown28));
    pRules->mpUnknown52->mUnknown32 = 2;
    pRules->mpUnknown52->mUnknown16 = pRules->mpUnknown52->mUnknown12;
    StyleTrackerSetEnabled(0);
}

void MiniGameOpenFieldPreGameC::OnEnter(float dt)
{
    PreGamePhase::OnEnter(dt);
    MiniGameGetCurrent()->ResetPlayTimer();
    HudSetScoreTableRows(ScrmGetActivePlayerCount(0) * 2);
    ((MiniGameOpenFieldC *)MiniGameGetCurrent())->UpdateScoreRows(0, 0);
    ((MiniGameOpenFieldC *)MiniGameGetCurrent())->UpdateScoreRows(1, 0);
    HudPost3AOff();
    GamebreakerSetDisabled(1);
    TutorialReleasePause();
}

void MiniGameOpenFieldRulesC::AwardWin(int team)
{
    MiniGameOpenFieldData *pRules = MiniGameOpenFieldGetData(MiniGameGetCurrent());
    int other = !team;

    pRules->mpUnknown52->mUnknown24[team] = pRules->mpUnknown52->mUnknown20[team] = pRules->mpUnknown52->mUnknown20[other] = pRules->mpUnknown52->mUnknown16;
    if (pRules->mpUnknown52->mUnknown24[other] >= pRules->mpUnknown52->mUnknown24[team]) {
        pRules->mpUnknown52->mUnknown24[other] = pRules->mpUnknown52->mUnknown24[team] - 1;
    }
    pRules->mpUnknown52->mUnknown32 = team;
}

void MiniGameOpenFieldPreGameC::OnExit()
{
    PreGamePhase::OnExit();
    CamGameSetModeAll(1);
    CamGameSelectCamera(0);
    CamMainWarpToDest(CamGameGetCamera(5));
    CamPlaySetYOffset(2.5f);
}

void MiniGameOpenFieldPreGameC::OnUpdate(float dt)
{
    if (MsgBoxIsClosed()) {
        PreGamePhase::OnUpdate(dt);
    }
}

void MiniGameOpenFieldPreGameC::ShowIntroScreen()
{
    if (GameRestartGetFlag() == 0) {
        MsgBoxShow("Open Field Showdown", _MiniGame_pOpenFieldIntro, "|^Done");
    }
}

void MiniGameOpenFieldPreGameC::HideIntroScreen()
{
}

void MiniGameOpenFieldPrePlayC::OnEnter(float dt)
{
    MiniGameOpenFieldData *pRules = MiniGameOpenFieldGetData(MiniGameGetCurrent());
    int team = ScrmGetOffenseTeam();

    MiniGameLineUpPlayers();
    PreSnapPhase::OnEnter(dt);
    MiniGameBenchPlayersFrom(0, MiniGameGetCurrent()->GetActivePlayerCount(0));
    MiniGameBenchPlayersFrom(1, MiniGameGetCurrent()->GetActivePlayerCount(1));
    do {
        pRules->mpUnknown52->mUnknown8 = SyncRandGetRange(0, 3);
    } while (pRules->mpUnknown52->mUnknown8 == pRules->mpUnknown52->mUnknown0[team] && SyncRandGetRange(0, 100) > 20);
    pRules->mpUnknown52->mUnknown0[team] = pRules->mpUnknown52->mUnknown8;
    ((MiniGameOpenFieldC *)MiniGameGetCurrent())->UpdateScoreRows(ScrmGetOffenseTeam(), 1);
    ((MiniGameOpenFieldC *)MiniGameGetCurrent())->UpdateScoreRows(ScrmGetDefenseTeam(), 0);

    unsigned int limit = pRules->mpUnknown52->mUnknown12;
    if (pRules->mUnknown44.GetGoalLimit() > limit && pRules->mpUnknown52->mUnknown20[0] == pRules->mpUnknown52->mUnknown20[1]) {
        HudShowAlert("Playoff Round!");
    }
    if ((unsigned int)ScrmGetActivePlayerCount(0) > 1) {
        unsigned int value = GameClockGetTimerValue(0);
        gPreSnapPhase->SetPickTime(value - 2);
        value = GameClockGetTimerValue(0);
        gPreSnapPhase->SetSnapTime(value - 4);
    } else {
        gPreSnapPhase->SetSnapTime(39);
    }
    BallResetToSpot();
    Ball_t *pBall = BallGetCurrent();
    Vec3_t pos;
    BallGetPosition(pBall, &pos);
    BallGiveToPlayer(pBall, PlyrFindNearest(&pos, 0, ScrmGetOffenseTeam()));
}

void MiniGameOpenFieldPrePlayC::AssignControlledPlayers()
{
    PreSnapPhase::AssignControlledPlayers();
    int team = ScrmGetOffenseTeam();
    unsigned char kind = PortDbCountSidePlayers(team);
    unsigned char first = PlyrCtrlGetTeamPad(team);
    unsigned char second = PlyrCtrlFindOtherTeamPad(team);
    PlyrInfo_t *p0 = PlyrGet(team, 0);
    PlyrInfo_t *p1 = PlyrGet(team, 1);

    if (kind == 2) {
        if (!mpUnknown4[team][0]) {
            mpUnknown4[team][0] = p0->mpUnknown4;
            mUnknown20[team][0] = first;
        }
        if (!mpUnknown4[team][1]) {
            mpUnknown4[team][1] = p1->mpUnknown4;
            mUnknown20[team][1] = second;
        }
        if (mpUnknown4[team][0] == p0->mpUnknown4 || mUnknown20[team][0] != first) {
            PlyrCtrlAssignPad(p0, first);
            PlyrCtrlAssignPad(p1, second);
            PlyrCtrlSetTeamPad(team, first);
        } else {
            PlyrCtrlAssignPad(p1, first);
            PlyrCtrlAssignPad(p0, second);
            PlyrCtrlSetTeamPad(team, second);
        }
    }
    team = ScrmGetDefenseTeam();
    kind = PortDbCountSidePlayers(team);
    first = PlyrCtrlGetTeamPad(team);
    second = PlyrCtrlFindOtherTeamPad(team);
    p0 = PlyrGet(team, 0);
    p1 = PlyrGet(team, 1);
    if (kind == 2) {
        if (!mpUnknown4[team][0]) {
            mpUnknown4[team][0] = p0->mpUnknown4;
            mUnknown20[team][0] = first;
        }
        if (!mpUnknown4[team][1]) {
            mpUnknown4[team][1] = p1->mpUnknown4;
            mUnknown20[team][1] = second;
        }
        PlyrCtrlAssignPad(p0, first);
        PlyrCtrlAssignPad(p1, second);
        PlyrCtrlSetTeamPad(team, first);
    }
    // FAKEMATCH: dead debug output; the target keeps these two format strings in .rodata with no code using them
    if (0) {
        OSReport("%s, %s", p0->mUnknown2927, p1->mUnknown2927);
        OSReport("%s-%s, %s", p0->mUnknown2927, p1->mUnknown2927, p0->mUnknown2927);
    }
}

void MiniGameOpenFieldPlayCallC::OnEnter(float dt)
{
}

void MiniGameOpenFieldPlayCallC::OnUpdate(float dt)
{
    int team = ScrmGetOffenseTeam();
    int other = !team;
    unsigned int flag = SyncRandGetRange(0, 100) & 1;

    PlayBookSetFormationType(team, 1);
    PlayBookSetFormationType(other, 11);
    PlayBookSetIndices(team, 0, 0, PlyrCtrlGetTeamPad(team) == 255 ? flag : 0);
    PlayBookLoadCurrentPlay(team);
    FormationLineupApplyUser(PlayBookGetTeam(team)->mUnknown40, team);
    PlayBookSetIndices(other, 0, 0, 0);
    PlayBookLoadCurrentPlay(other);
    PlayCallSetupTeam(team);
    PlayCallSetupTeam(other);
    PlayBookLoadAudibles(ScrmGetOffenseTeam());
    GamePlaySetMode(2, dt);
}

void MiniGameOpenFieldPlayCallC::OnExit(float dt)
{
    GameClockStartTimer(0, 10);
    CamGameResumeAll();
    ScrmTeamPlaceInHuddle(ScrmGetOffenseTeam());
    ScrmTeamPlaceInHuddle(ScrmGetDefenseTeam());
    ScrmSetSetupDepth(ScrmGetOffenseTeam(), 0.0f, 0.0f);
    ScrmSetSetupDepth(ScrmGetDefenseTeam(), 18.0f, 0.0f);
}

void MiniGameOpenFieldDuringPlayC::OnEnter(float dt)
{
    LivePlayPhase::OnEnter(dt);
    mUnknown4 = 0;
    GameClockStartTimer(5, 0);
}

void MiniGameOpenFieldDuringPlayC::OnUpdate(float dt)
{
    LivePlayPhase::OnUpdate(dt);
    if (ScrmIsNotReplay() == 0) {
        if (GameClockGetTimerValue(5) == 0) {
            HudShowAlert("Time Expired");
            ScrmEndPlay();
        } else {
            unsigned int value;

            if (ScrmGetPlayTurnovers() % 2 != (mUnknown4 & 1)) {
                mUnknown4++;
                GameClockStopTimer(5);
                GameClockSetTimer(5, 20);
                GameClockStartTimer(5, 0);
            }
            value = GameClockGetTimerValue(5);
            if (value != _MiniGame_iOpenFieldLastSecond) {
                _MiniGame_iOpenFieldLastSecond = value;
                if (value <= 5) {
                    AudmonEventPost(20, 0);
                }
            }
        }
    }
}

void MiniGameOpenFieldDuringPlayC::OnExit()
{
    LivePlayPhase::OnExit();
    GameClockStopTimer(5);
}

int MiniGameOpenFieldPostPlayC::GetResultText(char *pText)
{
    char touchdown[10] = "Touchdown";
    char defensive[13] = "Defensive TD";
    int result = 0;
    int kind = PlayResultGetSummaryKind();

    if (kind == 0) {
        StyleTrackerOnTouchdown();
        result = 1;
        strcpy(pText, touchdown);
    } else if (kind == 14) {
        StyleTrackerOnTouchdown();
        result = 1;
        strcpy(pText, defensive);
    }
    return result;
}

MiniGameDepthRecord_t _MiniGame_aOpenFieldDepth[2] = {
    {0, {6, 0, 6, 0, 10, 8, 0, 2, 1, 1}, 0},
    {1, {6, 0, 6, 0, 10, 8, 0, 2, 1, 1}, 0},
};

int _MiniGame_aOpenFieldSlots[14] = {0, 2, 1, 3, 4, 5, 6, 9, 10, 7, 8, 11, 12, 13};

int _MiniGame_aOpenFieldSlotOrder[14] = {1, 11, 12, 13, 9, 10, 2, 3, 0, 7, 8, 4, 5, 6};

int _MiniGame_aOpenFieldAwards[22] = {37, 39, 35, 16, 34, 36, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14, 15, 0, 0};

void MiniGameOpenFieldGameEndC::OnEnter(float dt)
{
    ClockRuleClearFlags(2048);
    GameClockStopTimer(1);
    MiniGameGetCurrent()->UpdateRecords();
    MiniGameGetCurrent()->AssignPlayerAwards(_MiniGame_aOpenFieldAwards);
    UISProcessHint(gUISMainInfo, 0x8000003A, 0, 0);
    GameEndPhase::OnEnter(dt);
}

void MiniGameOpenFieldGameEndC::OpenSummaryScreen()
{
    PauseOpenScreen(3, 20, -1);
}

void MiniGameOpenFieldGameEndC::CloseSummaryScreen()
{
    UISUnloadScreen(gUISMainInfo, 3, 20, 1);
}

MiniGameOpenFieldC::MiniGameOpenFieldC()
{
    mState.mUnknownC = 0;
    mState.mCount = 2;
    mState.mpRecords = _MiniGame_aOpenFieldDepth;
}

void MiniGameOpenFieldC::Start()
{
    void *pHandle = 0;
    int allocate = IsTutorial() == 0;
    MiniGameOpenFieldScore_t *pScore;

    mpUnknown1C = new (0) MiniGameOpenFieldData;
    if (allocate) {
        pHandle = SyncStateRegister(0, (void **)&mpUnknown1C->mpUnknown52, sizeof(MiniGameOpenFieldScore_t), 0, 0x4D474F46);
        pScore = (MiniGameOpenFieldScore_t *)SyncStateGetData(pHandle);
    } else {
        mpUnknown1C->mpUnknown52 = (MiniGameOpenFieldScore_t *)MemAllocMem(sizeof(MiniGameOpenFieldScore_t), 0, 0);
        pScore = mpUnknown1C->mpUnknown52;
    }
    memset(pScore, 0, sizeof(MiniGameOpenFieldScore_t));
    pScore->mUnknown8 = 3;
    pScore->mUnknown0[0] = 3;
    pScore->mUnknown0[1] = 3;
    pScore->mUnknown16 = pScore->mUnknown12 = mUnknown25;
    pScore->mUnknown32 = 2;
    mpUnknown1C->mUnknown4.mpUnknown4[0][0] = 0;
    mpUnknown1C->mUnknown4.mpUnknown4[0][1] = 0;
    mpUnknown1C->mUnknown4.mpUnknown4[1][0] = 0;
    mpUnknown1C->mUnknown4.mpUnknown4[1][1] = 0;
    mpUnknown1C->mUnknown4.mUnknown20[0][0] = -1;
    mpUnknown1C->mUnknown4.mUnknown20[0][1] = -1;
    mpUnknown1C->mUnknown4.mUnknown20[1][0] = -1;
    mpUnknown1C->mUnknown4.mUnknown20[1][1] = -1;
    if (allocate) {
        SyncStateCommit(pHandle);
    }
    PreGameSetPhase(&mpUnknown1C->mUnknown0);
    PreSnapSetPhase(&mpUnknown1C->mUnknown4);
    PlayCallSetPhase(&mpUnknown1C->mUnknown28);
    LivePlayPhaseSetActive(&mpUnknown1C->mUnknown32);
    PostPlaySetPhase(&mpUnknown1C->mUnknown40);
    GameEndSetPhase(&mpUnknown1C->mUnknown48);
    ScrmSetRuleSet(&mpUnknown1C->mUnknown44);
    ScrmSetDriveStartDistance(ScrmGetGoalLineY() * 2.0f - 18.0f);
    mUnknown20 = GameOptionsGet(14);
    GameOptionsSet(14, 2);
}

void MiniGameOpenFieldC::Stop()
{
    PreGameSetPhase(0);
    PreSnapSetPhase(0);
    PlayCallSetPhase(0);
    LivePlayPhaseSetActive(0);
    PostPlaySetPhase(0);
    GameEndSetPhase(0);
    GameOptionsSet(14, mUnknown20);
    ScrmSetRuleSet(0);
    if (IsTutorial()) {
        MemFree(mpUnknown1C->mpUnknown52);
    }
    delete mpUnknown1C;
    mpUnknown1C = 0;
    GamebreakerSetDisabled(0);
}

int MiniGameOpenFieldC::GetActivePlayerCount(int team)
{
    return mUnknown24;
}

void MiniGameOpenFieldC::SetOption(int kind, int value)
{
    // FAKEMATCH: the unsigned switch index and the empty case 2 only shape GCC's case tree (root 1, the case-0 node bounded below by 0) as in the target.
    switch ((unsigned int)kind) {
    case 0:
        switch (value) {
        case 0:
            mUnknown0 = 8;
            mUnknown4 = 7;
            mUnknown24 = 2;
            break;
        case 1:
            mUnknown0 = 6;
            mUnknown4 = 5;
            mUnknown24 = 1;
            break;
        }
        break;
    case 1:
        mUnknown25 = value;
        break;
    case 2:
        break;
    }
}

static const float _MiniGame_aOpenFieldDirections[3][8] = {
    {10.0f, 10.0f, 0.0f, -10.0f, -5.0f, 85.0f, 200.0f, 85.0f},
    {-5.0f, -10.0f, 0.0f, 10.0f, 10.0f, 85.0f, 200.0f, 85.0f},
    {-5.0f, -6.0f, -8.0f, -6.0f, -5.0f, 85.0f, 200.0f, 85.0f},
};

const float * MiniGameOpenFieldC::GetAssignDirections(int index)
{
    if (index == 1) {
        return _MiniGame_aOpenFieldDirections[MiniGameOpenFieldGetData(MiniGameGetCurrent())->mpUnknown52->mUnknown8];
    }
    return 0;
}

void MiniGameOpenFieldC::FillDepthChart(int value, int *pList, int *pIds)
{
    unsigned char i;

    for (i = 0; i < 7 && pList[i] != 32767; i++) {
        pIds[_MiniGame_aOpenFieldSlots[i]] = pIds[_MiniGame_aOpenFieldSlots[i + 7]] = pList[i];
    }
}

void MiniGameOpenFieldC::AutoFillDepthChart(int value, int *pList, int *pIds, unsigned int count, int b)
{
    int second = pList[1];
    int found = 0;
    int first;
    unsigned char i;

    AutoDepthFillChart(value, pList, pIds);
    first = pList[0];
    if (ScrmGetActivePlayerCount(0) == 1) {
        for (i = 0; i <= 6; i++) {
            if (pIds[i] == first) {
                pIds[i] = pIds[_MiniGame_aOpenFieldSlots[0]];
                pIds[_MiniGame_aOpenFieldSlots[0]] = first;
                break;
            }
        }
        for (i = 7; i <= 13; i++) {
            if (pIds[i] == first) {
                pIds[i] = pIds[_MiniGame_aOpenFieldSlots[7]];
                pIds[_MiniGame_aOpenFieldSlots[7]] = first;
                break;
            }
        }
    } else {
        unsigned char j;

        for (j = 0; j <= 13; j++) {
            unsigned char k;

            for (k = 1; k < count; k++) {
                if (pIds[_MiniGame_aOpenFieldSlotOrder[j]] == pList[k]) {
                    second = pIds[_MiniGame_aOpenFieldSlotOrder[j]];
                    found = 1;
                    break;
                }
            }
            if (found) {
                break;
            }
        }
        for (i = 0; i <= 6; i++) {
            if (pIds[i] == first) {
                pIds[i] = pIds[_MiniGame_aOpenFieldSlots[0]];
                pIds[_MiniGame_aOpenFieldSlots[0]] = first;
            }
        }
        for (i = 0; i <= 6; i++) {
            if (pIds[i] == second) {
                pIds[i] = pIds[_MiniGame_aOpenFieldSlots[1]];
                pIds[_MiniGame_aOpenFieldSlots[1]] = second;
            }
        }
        for (i = 7; i <= 13; i++) {
            if (pIds[i] == first) {
                pIds[i] = pIds[_MiniGame_aOpenFieldSlots[7]];
                pIds[_MiniGame_aOpenFieldSlots[7]] = first;
            }
        }
        for (i = 7; i <= 13; i++) {
            if (pIds[i] == second) {
                pIds[i] = pIds[_MiniGame_aOpenFieldSlots[8]];
                pIds[_MiniGame_aOpenFieldSlots[8]] = second;
            }
        }
    }
}

void MiniGameOpenFieldC::UpdateScoreRows(int team, int showColors)
{
    char text[16];
    int first = ScrmGetGoalCount(team);
    int color = 255;
    int second = ScrmGetGoalTotal(team);

    sprintf(text, "%d / %d", first, second);
    if (mUnknown24 == 1) {
        int slot = team == 1 ? 1 : 2;
        PlyrInfo_t *pPlayer = PlyrGet(team, 0);

        if (showColors) {
            color = MiniGameOpenFieldGetPlayerColor(this, team, 0);
            if (color == 255) {
                color = 254;
            }
        }
        HudSetScoreTableRow(slot, pPlayer->mUnknown2927 + 21, text, "", color);
    } else {
        int slot = team == 1 ? 1 : 3;
        PlyrInfo_t *pPlayer = PlyrGet(team, 0);

        if (showColors) {
            color = MiniGameOpenFieldGetPlayerColor(this, team, 0);
            if (color == 255) {
                color = 254;
            }
        }
        HudSetScoreTableRow(slot, pPlayer->mUnknown2927 + 21, text, "", color);
        pPlayer = PlyrGet(team, 1);
        if (showColors) {
            color = MiniGameOpenFieldGetPlayerColor(this, team, 1);
            if (color == 255) {
                color = 254;
            }
        }
        HudSetScoreTableRow(slot + 1, pPlayer->mUnknown2927 + 21, "",
                   "", color);
    }
}

void MiniGameOpenFieldC::ResetPlayTimer()
{
    GameClockStopTimer(5);
    GameClockSetTimer(5, 20);
}

int MiniGameOpenFieldC::CheckAward(int team, int index, PlyrInfo_t *pPlayer, int kind)
{
    int other = !team;
    int result = 0;

    switch (kind) {
    case 1:
        if (PlayerHasAward(team, index, 36) == 0 && PlayerHasAward(team, index, 39) == 0) {
            result = MiniGameC::CheckAward(team, index, pPlayer, kind);
        }
        break;
    case 9:
        result = MiniGameC::CheckAward(team, index, pPlayer, kind);
        break;
    case 2:
        if (mUnknown24 > 1 && PlayerHasAward(team, index, 35) == 0) {
            result = MiniGameC::CheckAward(team, index, pPlayer, kind);
        }
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 10:
    case 11:
    case 13:
    case 14:
    case 15:
        result = MiniGameC::CheckAward(team, index, pPlayer, kind);
        break;
    case 16: {
        int value = 0;
        if (mpUnknown1C->mUnknown44.GetWinner() != team &&
            mpUnknown1C->mUnknown44.GetGoalLimit() > 10) {
            MiniGameOpenFieldRulesC *pRules = &mpUnknown1C->mUnknown44;
            unsigned char selected = pRules->MiniGameOpenFieldRulesC::GetWinner();
            value = pRules->MiniGameOpenFieldRulesC::GetGoalCount(selected);
            value = value - mpUnknown1C->mUnknown44.GetGoalCount(team) == 1;
        }
        result = value;
        break;
    }
    case 34: {
        int value = 0;
        if (mpUnknown1C->mUnknown44.GetWinner() == team &&
            mpUnknown1C->mUnknown44.GetGoalLimit() > 10) {
            MiniGameOpenFieldRulesC *pRules = &mpUnknown1C->mUnknown44;
            unsigned char selected = pRules->MiniGameOpenFieldRulesC::GetWinner();
            value = pRules->MiniGameOpenFieldRulesC::GetGoalCount(selected);
            value = value - mpUnknown1C->mUnknown44.GetGoalCount(other) == 1;
        }
        result = value;
        break;
    }
    case 35: {
        int value = 0;
        if (PlayerHasAward(team, index, 39) == 0) {
            value = mpUnknown1C->mUnknown44.GetGoalCount(team);
            value = value == mpUnknown1C->mUnknown44.GetGoalTotal(team);
        }
        result = value;
        break;
    }
    case 36: {
        int value = 0;
        if (PlayerHasAward(team, index, 39) == 0) {
            value = ScrmGetGoalCount(other) == 0;
        }
        result = value;
        break;
    }
    case 37:
        if (mUnknown24 > 1) {
            int value = 0;
            PlyrInfo_t *pOther = MiniGameOpenFieldGetTeammate(this, team, index);
            if (GetPlayerStat(1, team, index, pPlayer) > 2 && GetPlayerStat(1, team, index, pOther) > 2 &&
                GetPlayerStat(2, team, index, pPlayer) > 2 && GetPlayerStat(2, team, index, pOther) > 2) {
                value = GetPlayerStat(37, team, index, pPlayer) > 3;
            }
            result = value;
        }
        break;
    case 38:
        break;
    case 39: {
        int value = 0;
        if (CheckAward(team, index, pPlayer, 35) && CheckAward(team, index, pPlayer, 36)) {
            value = 1;
        }
        result = value;
        break;
    }
    }
    return result;
}

int MiniGameOpenFieldC::GetPlayerStat(int kind, int team, int index, PlyrInfo_t *pPlayer)
{
    int value;

    if (kind == 37) {
        DbMttsGetTeamColumn(_MiniGame_aTeamIds[team], 0x7A707374, &value);
    } else {
        value = MiniGameC::GetPlayerStat(kind, team, index, pPlayer);
    }
    return value;
}

extern "C" {

PlyrInfo_t *MiniGameOpenFieldGetTeammate(MiniGameOpenFieldC *p, int team, int index)
{
    PlyrInfo_t *result = 0;

    if (p->mUnknown24 > 1) {
        result = PlyrGet(team, index == 0);
    }
    return result;
}

} /* extern "C" */

void MiniGameOpenFieldC::GetPlayerStatText(int team, unsigned char index, int kind, char *pFirst, unsigned char firstLength, char *pSecond, unsigned char secondLength)
{
    PlyrInfo_t *pPlayer = PlyrGet(team, index);
    switch (kind) {
    case 0:
        snprintf(pFirst, firstLength, "TDs");
        snprintf(pSecond, secondLength, "%d",
                    GetPlayerStat(2, team, index, pPlayer));
        break;
    case 1:
        snprintf(pFirst, firstLength, "Tackles");
        snprintf(pSecond, secondLength, "%d",
                    GetPlayerStat(1, team, index, pPlayer));
        break;
    }
}

char *_MiniGame_pQuickStrikeIntro = "Quick Strike\n\nThe game consists of two series with each team putting the ball in play from their opponent's end of the field. Each team retains the ball until they score or run out of downs. The game continues until the tie is broken. If the game results in a tie the spot of the ball will be moved back a little further until someone finally wins.";
unsigned char _MiniGame_bQuickStrikeSpotSet = 0;
unsigned char _MiniGame_iQuickStrikeDrives = 0;

extern "C" {

MiniGameOpenFieldData *MiniGameOpenFieldGetData(MiniGameC *p)
{
    return static_cast<MiniGameOpenFieldC *>(p)->mpUnknown1C;
}

int MiniGameOpenFieldGetPlayerColor(MiniGameC *p, int team, unsigned char index)
{
    int color = 255;

    if (PlyrCtrlGetTeamPad(team) != 255) {
        if (PortDbCountSidePlayers(team) == 2) {
            PlyrInfo_t *pPlayer = PlyrGet(team, index);
            MiniGameOpenFieldData *pRules = static_cast<MiniGameOpenFieldC *>(p)->mpUnknown1C;

            if (pRules->mUnknown4.mpUnknown4[team][index] != pPlayer->mpUnknown4) {
                color = (unsigned char)pRules->mUnknown4.mUnknown20[team][index ^ 1];
            } else {
                color = (unsigned char)pRules->mUnknown4.mUnknown20[team][index];
            }
        } else {
            color = PlyrCtrlGetTeamPad(team);
        }
    }
    return color;
}

} /* extern "C" */

int MiniGameOpenFieldC::AllowsHotspotEffects()
{
    return 0;
}

int MiniGameQuickStrikeRulesC::GetScoreLimit()
{
    int mode = ScrmGetDown();
    int team = ScrmGetOffenseTeam();
    int other = !team;
    unsigned short score = ScrmGetTeamScore(team);
    unsigned short otherScore = ScrmGetTeamScore(other);

    int result;

    if (mode == 6) {
        if (GamebreakerIsActive(team)) {
            result = score + 2;
        } else if (score == otherScore + 6) {
            result = SyncRandGetFloat(0) < 0.5f ? otherScore + 7 : otherScore + 8;
        } else {
            result = score == otherScore ? score + 1 : score + 2;
        }
    } else {
        result = (otherScore < score ? score : otherScore) + 8;
    }
    return result;
}

void MiniGameQuickStrikeRulesC::PlaceBallForDrive(int flip)
{
    if (!_MiniGame_bQuickStrikeSpotSet) {
        float distance = ScrmGetGoalLineY() * 2.0f -
                         ((_MiniGame_iQuickStrikeDrives / 2) * 10.0f + 18.0f);
        if (!(distance >= 1.0f)) {
            distance = 1.0f;
        }
        ScrmSetDriveStartDistance(distance);
        _MiniGame_bQuickStrikeSpotSet = 1;
        ++_MiniGame_iQuickStrikeDrives;
    }
    ScrmRuleSet::PlaceBallForDrive(flip);
}

int MiniGameQuickStrikeRulesC::GetWinner()
{
    return mUnknown4;
}

void MiniGameQuickStrikeRulesC::AwardWin(int team)
{
    mUnknown4 = team;
}

int MiniGameQuickStrikeRulesC::IsNearWin(int team)
{
    return 1;
}

void MiniGameQuickStrikeRulesC::ResetPlaySpot()
{
    int a = 1;
    ScrmPlayResult_t *o = ScrmGetPlayResult();
    if (ScrmGetSnapOffense() == ScrmGetOffenseTeam()) {
        a = 0;
    }
    unsigned int score0 = ScrmGetTeamScore(0);
    unsigned int score1 = ScrmGetTeamScore(1);
    unsigned short flags = ScrmGetDriveCount();
    _MiniGame_bQuickStrikeSpotSet = 0;
    ScrmRuleSet::ResetPlaySpot();
    if (mUnknown4 == 2) {
        if (o->mUnknown1D == -2) {
            int team = ScrmGetDefenseTeam();
            if ((team == 0 && score0 > score1) || (team == 1 && score0 < score1)) {
                mUnknown4 = team;
            }
        } else if (o->mUnknown1D > 0) {
            int team = ScrmGetOffenseTeam();
            if (a) {
                if ((team == 0 && score0 > score1) || (team == 1 && score0 < score1)) {
                    mUnknown4 = team;
                }
            } else if (flags & 1) {
                if (team == 0) {
                    if (score0 > score1) {
                        mUnknown4 = 0;
                    } else if (o->mUnknown1D != 6 && score0 < score1) {
                        mUnknown4 = 1;
                    }
                } else {
                    if (score0 < score1) {
                        mUnknown4 = 1;
                    } else if (o->mUnknown1D != 6 && score0 > score1) {
                        mUnknown4 = 0;
                    }
                }
            }
        } else if ((a && (flags & 1) == 0) || ((o->mUnknown18 & 4) && (flags & 1))) {
            if (score0 > score1) {
                mUnknown4 = 0;
            } else if (score0 < score1) {
                mUnknown4 = 1;
            }
        }
        if (mUnknown4 != 2 && ScrmGetDown() == 6) {
            ScrmSetDown(1);
        }
    }
    if (a && ScrmGetDown() == 1) {
        ScrmPlaceBallForDrive(1);
    } else if (o->mUnknown18 & 0x900) {
        ScrmPlaceBallForDrive(0);
    }
}

void MiniGameQuickStrikeRulesC::ResetGame(int team)
{
    ScrmRuleSet::ResetGame(team);
    mUnknown4 = 2;
    MiniGameQuickStrikeClearScores(MiniGameGetCurrent());
}

void MiniGameQuickStrikePreGameC::OnEnter(float dt)
{
    ScrmSetDriveStartDistance(ScrmGetGoalLineY() * 2.0f - 18.0f);
    PreGamePhase::OnEnter(dt);
    ScrmSetFirstDownInterval(ScrmGetGoalLineY() * 2.0f);
    MiniGameQuickStrikeClearScores(MiniGameGetCurrent());
    _MiniGame_bQuickStrikeSpotSet = _MiniGame_iQuickStrikeDrives = 0;
    TutorialReleasePause();
}

void MiniGameQuickStrikePreGameC::OnUpdate(float dt)
{
    if (MsgBoxIsClosed()) {
        PreGamePhase::OnUpdate(dt);
    }
}

void MiniGameQuickStrikePreGameC::ShowIntroScreen()
{
    if (GameRestartGetFlag() == 0) {
        MsgBoxShow("Quick Strike", _MiniGame_pQuickStrikeIntro, "|^Done");
    }
}

void MiniGameQuickStrikePreGameC::HideIntroScreen()
{
}

extern "C" {

void MiniGameQuickStrikeLogScore(unsigned int kind, int value, int flag)
{
    int team = ScrmGetSnapOffense();

    if (kind <= 1 || kind == 6 || kind == 7 || kind == 5 || kind == 8) {
        MiniGameQuickStrikeAddScore(MiniGameGetCurrent(), team, kind, value);
    } else if (kind >= 2 && kind <= 4) {
        MiniGameQuickStrikeAddConversion(MiniGameGetCurrent(), team, kind, value, flag);
    }
}

} /* extern "C" */

void MiniGameQuickStrikeGameEndC::OnEnter(float dt)
{
    UISProcessHint(gUISMainInfo, 0x8000003A, 0, 0);
    MiniGameGetCurrent()->UpdateRecords();
    GameEndPhase::OnEnter(dt);
}

void MiniGameQuickStrikeGameEndC::OpenSummaryScreen()
{
    PauseOpenScreen(3, 25, -1);
}

void MiniGameQuickStrikeGameEndC::CloseSummaryScreen()
{
    UISUnloadScreen(gUISMainInfo, 3, 25, 1);
}

void MiniGameQuickStrikeC::Start()
{
    mpUnknown1C = new (0) MiniGameQuickStrikeData;
    mpUnknown1C->mUnknown188 = 2;
    mpUnknown1C->mUnknown189[0] = 0;
    mpUnknown1C->mUnknown189[1] = 0;
    mpUnknown1C->mUnknown16 = GameOptionsGet(14);
    if (mpUnknown1C->mUnknown16 != 0) {
        GameOptionsSet(14, 0);
    }
    PreGameSetPhase(&mpUnknown1C->mObject0);
    GameEndSetPhase(&mpUnknown1C->mObject12);
    ScrmStatSetEventCallback(MiniGameQuickStrikeLogScore);
    mpUnknown1C->mObject4.ResetGame(2);
    ScrmSetRuleSet(&mpUnknown1C->mObject4);
}

void MiniGameQuickStrikeC::Stop()
{
    PreGameSetPhase(0);
    GameEndSetPhase(0);
    if (mpUnknown1C->mUnknown16 != 0) {
        GameOptionsSet(14, mpUnknown1C->mUnknown16);
    }
    ScrmSetRuleSet(0);
    ScrmStatSetEventCallback(0);
    delete mpUnknown1C;
    mpUnknown1C = 0;
}

int MiniGameQuickStrikeC::GetPlayType(int a)
{
    int result = 0;

    if (a && ScrmGetDown() == 6) {
        unsigned int first = ScrmGetTeamScore(ScrmGetOffenseTeam());
        unsigned int second = ScrmGetTeamScore(ScrmGetDefenseTeam());

        if (first < second) {
            if (second - first > 1) {
                result = 2;
            } else {
                result = SyncRandGetFloat(0) <= 0.5f ? 1 : 2;
            }
        } else if (first > second) {
            result = SyncRandGetFloat(0) <= 0.5f ? 1 : 2;
        } else {
            result = SyncRandGetFloat(0) <= 0.7f ? 1 : 2;
        }
    }
    return result;
}

extern "C" {

void MiniGameQuickStrikeAddScore(MiniGameC *p, unsigned char team, int kind, int value)
{
    unsigned char i;

    if (static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][0].mEvent <= 1
        && static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][0].mConversion == 9
        && (kind == 6 || kind == 7)) {
        return;
    }
    if (static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mUnknown188 != team) {
        for (i = 2; i != 0; i--) {
            if (static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i - 1].mEvent != 11) {
                static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i].mOrdinal = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i - 1].mOrdinal;
                static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i].mEvent = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i - 1].mEvent;
                static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i].mPlayer = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i - 1].mPlayer;
                static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i].mConversion = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i - 1].mConversion;
                static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i].mOther = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i - 1].mOther;
                static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i].mFlag = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i - 1].mFlag;
            }
        }
        static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mUnknown188 = team;
        static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mUnknown189[team]++;
    }
    static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][0].mOrdinal = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mUnknown189[team];
    static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][0].mEvent = kind;
    static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][0].mPlayer = value;
    static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][0].mConversion = 9;
    static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][0].mOther = 32767;
    static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][0].mFlag = 0;
}

void MiniGameQuickStrikeAddConversion(MiniGameC *p, unsigned char team, int kind, int value, int flag)
{
    if (static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][0].mConversion != 9 && kind == 2) {
        flag = 1;
    }
    static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][0].mConversion = kind;
    static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][0].mOther = value;
    static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][0].mFlag = flag;
}

void MiniGameQuickStrikeGetScoreRecord(MiniGameC *p, int team, int index, QuickStrikeScoreRecord *pOut)
{
    unsigned char count = MiniGameQuickStrikeGetScoreCount(p, team);
    int depth = index + 1;
    int slot = count - depth;

    pOut->mOrdinal = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][slot].mOrdinal;
    pOut->mEvent = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][slot].mEvent;
    pOut->mPlayer = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][slot].mPlayer;
    pOut->mConversion = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][slot].mConversion;
    pOut->mOther = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][slot].mOther;
    pOut->mFlag = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][slot].mFlag;
}

void MiniGameQuickStrikeGetTeamScore(MiniGameC *p, int team, int *pFirst, int *pSecond)
{
    *pFirst = GameInfoGetTeamId(team);
    *pSecond = ScrmGetTeamScore(team);
}

unsigned char MiniGameQuickStrikeGetScoreCount(MiniGameC *p, int team)
{
    MiniGameQuickStrikeData *pBlock = static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C;
    unsigned char count = 0;
    unsigned char i;

    for (i = 0; i <= 2; i++) {
        if (pBlock->mRecords[team][i].mEvent != 11) {
            count++;
        }
    }
    return count;
}

void MiniGameQuickStrikeClearScores(MiniGameC *p)
{
    unsigned char team;
    unsigned char i;

    for (team = 0; team <= 1; team++) {
        for (i = 0; i <= 2; i++) {
            static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i].mOrdinal = 0;
            static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i].mEvent = 11;
            static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i].mPlayer = 32767;
            static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i].mConversion = 11;
            static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i].mOther = 32767;
            static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mRecords[team][i].mFlag = 0;
        }
    }
    static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mUnknown188 = 2;
    static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mUnknown189[0] = 0;
    static_cast<MiniGameQuickStrikeC *>(p)->mpUnknown1C->mUnknown189[1] = 0;
}

} /* extern "C" */

MiniGame4On4C _MiniGame_4On4;
MiniGame2MinuteC _MiniGame_2Minute;
MiniGameCrushCarrierC _MiniGame_CrushCarrier;
MiniGameQuickStrikeC _MiniGame_QuickStrike;
MiniGameOpenFieldC _MiniGame_OpenField;
// FAKEMATCH: reference casts to the base class give the target's static initializer for this table
MiniGameC *_MiniGame_apModes[6] = {&(MiniGameC &)_MiniGame_CrushCarrier, &(MiniGameC &)gMiniGameJumpBall, &(MiniGameC &)_MiniGame_OpenField, &(MiniGameC &)_MiniGame_2Minute, &(MiniGameC &)_MiniGame_4On4, &(MiniGameC &)_MiniGame_QuickStrike};
MiniGameJumpBallC gMiniGameJumpBall;
int _MiniGame_aPlayerAwards[14][3];
unsigned char _MiniGame_aAwardCounts[54];
int _MiniGame_aTeamIds[2];
