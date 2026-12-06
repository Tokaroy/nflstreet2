/* The in-game loop module: the per-frame game update, pausing, the idle state and the attract-mode demo. */

#include "game/GameOptions.h"
#include "engine/viewport.h"
#include "game/PadInput.h"
#include "game/FlowManagerC.h"
#include "game/GameEndPhase.h"
#include "game/PreGamePhase.h"
#include "game/GamePlayGetMode.h"
#include "game/GameModeType.h"
#include "game/TDbCompilePerformOp.h"
#include "game/InGame.h"
#include "game/GameModules.h"
#include "game/InGameModules.h"
#include "game/TimeScale.h"
#include "game/DepthChartSide.h"
#include "game/MemCardUtil.h"
#include "game/UISLoadScreen.h"
#include "game/AudmonEvent.h"
#include <dolphin/os.h>

extern "C" {
double fabs(double);
extern float gFrameTimeScale;
extern void *gpReplay;
extern void *gUISMainInfo;
extern void *gUISSubInfo;

void VptManagerMarketCamInit(void);
void ReplayHandleInput(void *p, int a, float c, int b);
void ReplayUpdate(void *p);
int ReplayIsShowing(void *p);
int ReplayIsSuspended(void);
void PlyrObjsDrawShadows(void);
void DivotUpdate(void);
void InGamePlayCallCreate(void);
void InGamePlayCallDestroy(void);
void InGameOverlayReset(void);
void MemCardScreenSetFlag(unsigned char a);
void PauseUpdate(void);
void PauseRequestClose(void);
int PauseIsOpen(void);
void PauseRequestHandleInput(int a, int b, float c);
void PlayBookDbResetState(void);
void SndgUpdate(int a);
void SndgMusicFlushSongText(void);
void SndgMusicUpdate(void);
void SndgMusicFadeOut(int a, int b);
void FormationLineupClearAll(void);
void FormationLineupRemapTeams(int a, DepthChartSide_t *pRecord0, int b, DepthChartSide_t *pRecord1);
void PlaybookSideClearAll(void);
void PlayerAnimInGameHook(int a);
void CatchLoadAnimLists(int a);
void PlayResultSetSummaryFlag(int a);
void StadiumUpdate(float a);
void GamebreakerUpdateEffects(void);
void GamebreakerDeactivateAll(void);
int GamebreakerSceneIsQueued(void);
void GamebreakerSceneEnd(int a);
int GamebreakerSceneIsRunning(void);
void GameEndCleanupPhase(void *p);
void GamePlayUpdate(float a);
void GamePlaySetMode(int a, float b);
void GameTipReset(void);
void CallbackListDispatch(int a, int b, float c);
void PlayCallResume(float a);
void PlayCallSuspend(void);
void PlayCallRequestClose(int a);
int PracticeIsActive(void);
void PreGamePlaybacksStart(void *p);
int GameRestartGetFlag(void);
void GameRestartClearFlag(void);
int GameInfoGetTeamIds(int *pA, int *pB);
void BallsPark(void);
void CamSetupAspect(void);
void CamGameApplyUserCamera(void);
int CamGameGetSideYaw();
void ParticleSysUpdate(float a);
void ParticlesProcess(float a);
void DriveLogInit(void);
void DriveLogEndDrive(void);
void ScoringLogInit(void);
void ScoringLogReset(void);
int BannerUpdate(float a);
void GameModeTypeInvalidate(void);
void GameTextReset(void);
void UISGameHandleInput(int a, unsigned int id, float value);
void UISGameLoadKeyItem(int a, int b);
void UISGameFreeKeyItem(int a, int b);
void UISGameRefreshAll(void);
void MemCardUtilInit(void);
void MemCardUtilShutdown(void);
void LoadingEnd(int a);
void RumbleInit(void);
void RumbleShutdown(void);
void RumbleProcess(void);
void RumbleEnable(int a);
void ScreenTransUpdate(void);
void ScreenTransFinish(void);
void PadStateSetValue(int a, int b, float c);
int ConUpdateChannel(int a);
int ConProcessChannel(int a);
int ConSetChannelInfo(int a, int b, void *pValue);
int ConGetChannelInfo(int a, int b);
void FileDebugProcess(void);
void GlibSwapBuffers(void);
void GlibSyncFrame(void);
void MemCardMgrUpdate(void);
int PerPollSingleDevice(int a);
int PerGetDeviceData(int a, char *p);
void PerCheckConnectSingle(unsigned char a);
int PerIsDeviceConnected(unsigned char a);
float RemapCheckEntry(int a, int b, char *p);
void UISUnloadScreen(void *p, int a, int b, int c);
void ModelLodSetBudgets(struct EngineParamWords *pDesc, int count);
void LLCacheLockedDisable(void);
void SyncTimeAdvance(int a);
unsigned int SyncTimeUpdateTicks(void);
}

/* Argument of ModelLodSetBudgets. */
struct EngineParamWords {
    int mUnknown0;
    int mUnknown4;
};

static unsigned char _InGame_bCancelRequest = 0;
/* Called by Update when non-null. */
static void (*_InGame_pFrameCallback)() = 0;
static unsigned char _InGame_bDemo = 0;
static unsigned int _InGame_uIdleFrames = 0;
static unsigned char _InGame_bIdle = 0;
static unsigned char _InGame_bRunning;
static int _InGame_iFrameCount;
static int _InGame_iPauseCount;
static int _InGame_bInputPaused;

static ModuleDependency sDependencies[] = { GetUIS(), GetPause(), GetReplay(), 0 };
InGame gInGame;

static void _InGamePadHandler(int a, int b, float c)
{
    MemCardUtilHandleEvent(a, b, c);
    if (b != 0x8F) {
        _InGame_uIdleFrames = 0;
    }
    if (_InGame_bInputPaused == 0) {
        PadStateSetValue(a, b, c);
        if (b != 0x8F) {
            CallbackListDispatch(a, b, c);
            PauseRequestHandleInput(a, b, c);
            if (!ReplayIsShowing(gpReplay) || ReplayIsSuspended()) {
                UISGameHandleInput(a, b, c);
            } else {
                ReplayHandleInput(gpReplay, a, c, b);
            }
        }
    } else if (b != 0x8F) {
        if (!ReplayIsShowing(gpReplay) || ReplayIsSuspended()) {
            UISGameHandleInput(a, b, c);
        } else {
            ReplayHandleInput(gpReplay, a, c, b);
        }
    }
    if (!PauseIsOpen() || ReplayIsShowing(gpReplay) || b == 0x8F) {
        PauseIsOpen();
    } else {
        UISGameRefreshAll();
    }
    if (_InGame_bCancelRequest == 1) {
        PauseRequestClose();
        _InGame_bCancelRequest = 0;
    }
}

static void _InGameEndDemo();
static void _InGameDemoPadHook();

static void _InGameDemoPadRead(int a, InputValues *pPrevious, InputValues *pCurrent)
{
    char *p;
    int count;
    int handle;
    int i;
    int done;

    PadInputRead(a, pPrevious, pCurrent);
    p = PadInputGetDeviceData();
    count = PadInputGetValueCount();
    handle = ConGetChannelInfo(a, 0);
    PerCheckConnectSingle(handle);
    if (PerIsDeviceConnected(handle)) {
        PerPollSingleDevice(handle);
        PerGetDeviceData(handle, p);
        _InGameDemoPadHook();
        if (_InGame_bDemo && PadInputIsDeviceReady(handle)) {
            done = 0;
            for (i = 0; i < count; i++) {
                float value = fabs(RemapCheckEntry(handle, i, p + 8));

                if (value <= 0.5f || done) {
                    continue;
                }
                done = 1;
                _InGameEndDemo();
            }
        }
    }
}

static void _InGameUpdateHook1() {}
static void _InGameUpdateHook2() {}
static void _InGameUpdateHook3() {}

static void _InGameEndDemo()
{
    SndgMusicFadeOut(0xFA, 1);
    _InGame_uIdleFrames = 0;
    if (_InGame_bIdle) {
        _InGame_bIdle = 0;
        GameOptionsSet(9, 1);
        RumbleShutdown();
        RumbleInit();
        RumbleEnable(1);
    }
    InGameStop();
    ConSetChannelInfo(-1, 2, (void *)PadInputRead);
}

static void _InGameDemoPadHook() {}

ModuleDependency *InGame::GetDependencies() { return sDependencies; }
ModuleDependency *InGame::GetLinks() { return 0; }
const char *InGame::GetName() { return "InGame"; }

void InGameStop()
{
    AudmonEventPost(0x84, 0);
    GameRestartClearFlag();
    _InGame_bRunning = 0;
}

int InGameIsStopped()
{
    return !_InGame_bRunning;
}

int InGame::Init()
{
    DepthChartSide_t record0;
    DepthChartSide_t record1;
    int a;
    int b;
    int result;

    result = 0;
    _InGame_iFrameCount = 0;
    _InGame_uIdleFrames = 0;
    _InGame_bIdle = 0;
    GameOptionsSetDeferWrites(1);
    PlayerAnimInGameHook(0);
    CatchLoadAnimLists(1);
    CamSetupAspect();
    MemCardUtilInit();
    PlayBookDbResetState();
    PlayResultSetSummaryFlag(1);
    GameTipReset();
    VptManagerMarketCamInit();
    ConSetChannelInfo(-1, 1, (void *)_InGamePadHandler);
    _InGame_bRunning = 1;
    GameInfoGetTeamIds(&a, &b);
    DepthChartGetSide(0, &record0);
    DepthChartGetSide(1, &record1);
    FormationLineupRemapTeams(a, &record0, b, &record1);
    DriveLogInit();
    DriveLogEndDrive();
    ScoringLogInit();
    ScoringLogReset();
    BallsPark();
    _InGame_iPauseCount = 0;
    InGameSetInputPaused(0);
    PadInputSetAxisCallback(CamGameGetSideYaw);
    TDbCompilePerformOp(0, "select 'PNIG' into \x82 from 'FNIG'\n", &result);
    InGamePlayCallCreate();
    if (result) {
        GamePlaySetMode(10, 0.0f);
    } else {
        unsigned int value = GameModeTypeGet();

        if (value <= 11 || value == 13) {
            GamePlaySetMode(1, 0.0f);
        }
    }
    GameTextReset();
    InGameOverlayReset();
    if (!PracticeIsActive()) {
        CamGameApplyUserCamera();
        if (!result && !GameRestartGetFlag()) {
            PreGamePlaybacksStart(gPreGamePhase);
        }
    } else {
        CamGameApplyUserCamera();
    }
    if (InGameIsDemo()) {
        ConSetChannelInfo(-1, 2, (void *)_InGameDemoPadRead);
    }
    LoadingEnd(0);
    DCFlushRange((void *)0x80000000, (u32)OSGetArenaHi() + 0x80000000);
    EngineParamWords desc = { 4, 14 };
    ModelLodSetBudgets(&desc, 2);
    UISGameLoadKeyItem(1, 3);
    UISGameLoadKeyItem(1, 0);
    AudmonEventPost(0x6A, 0);
    UISLoadScreen(gUISSubInfo, 1, 5, 0, 0);
    return _InGame_bRunning;
}

unsigned char InGame::Update()
{
    int handled;
    unsigned int count;

    LLCacheLockedDisable();
    handled = 0;
    UISGameRefreshAll();
    _InGameUpdateHook1();
    _InGameUpdateHook2();
    _InGameUpdateHook3();
    MemCardMgrUpdate();
    if (_InGame_uIdleFrames > 10800) {
        if (GameOptionsGet(9)) {
            _InGame_bIdle = 1;
            GameOptionsSet(9, 0);
            RumbleShutdown();
            RumbleInit();
            RumbleEnable(0);
        }
    } else {
        if (_InGame_bIdle) {
            _InGame_bIdle = 0;
            GameOptionsSet(9, 1);
            RumbleShutdown();
            RumbleInit();
            RumbleEnable(1);
        }
        _InGame_uIdleFrames++;
    }
    RumbleProcess();
    TimeScaleUpdate();
    if (_InGame_iPauseCount == 0) {
        _InGame_iFrameCount++;
        SyncTimeAdvance(1);
    }
    while ((count = SyncTimeUpdateTicks()) != 0) {
        float value = count;

        handled = 1;
        GamePlayUpdate(value * gFrameTimeScale);
        BannerUpdate(value);
    }
    if (!handled) {
        ConUpdateChannel(-1);
        ConProcessChannel(-1);
    }
    PauseUpdate();
    ReplayUpdate(gpReplay);
    if (!ReplayIsShowing(gpReplay)) {
        ParticlesProcess(gFrameTimeScale);
        ParticleSysUpdate(gFrameTimeScale);
        StadiumUpdate(gFrameTimeScale);
    }
    FileDebugProcess();
    PlyrObjsDrawShadows();
    DivotUpdate();
    GamebreakerUpdateEffects();
    SndgMusicUpdate();
    SndgMusicFlushSongText();
    ScreenTransUpdate();
    SndgUpdate(1);
    GlibSwapBuffers();
    VptProcessViewports();
    LLCacheLockedDisable();
    if (_InGame_pFrameCallback) {
        _InGame_pFrameCallback();
    }
    if (!_InGame_bRunning) {
        if (GamebreakerSceneIsQueued() || GamebreakerSceneIsRunning()) {
            GamebreakerSceneEnd(1);
        }
    }
    return _InGame_bRunning;
}

int InGame::Shutdown()
{
    TimeScaleReset();
    GamebreakerDeactivateAll();
    if (_InGame_bDemo) {
        _InGame_uIdleFrames = 0;
        if (_InGame_bIdle) {
            _InGame_bIdle = 0;
            GameOptionsSet(9, 1);
            RumbleShutdown();
            RumbleInit();
            RumbleEnable(1);
        }
    }
    UISGameFreeKeyItem(1, 0);
    UISGameFreeKeyItem(1, 3);
    UISUnloadScreen(gUISSubInfo, 1, 5, 0);
    EngineParamWords desc = { 6, 14 };
    ModelLodSetBudgets(&desc, 2);
    FormationLineupClearAll();
    GameOptionsSetDeferWrites(0);
    PadInputSetAxisCallback(0);
    ScreenTransFinish();
    PauseUpdate();
    GlibSyncFrame();
    InGamePlayCallDestroy();
    GameEndCleanupPhase(gGameEndPhase);
    PlaybookSideClearAll();
    MemCardUtilShutdown();
    ConSetChannelInfo(-1, 2, (void *)PadInputRead);
    GameModeTypeInvalidate();
    MemCardScreenSetFlag(_InGame_bDemo);
    _InGame_bDemo = 0;
    return 1;
}

void InGamePause()
{
    _InGame_iPauseCount++;
    InGameSetInputPaused(1);
    if (GamePlayGetMode() == 5) {
        PlayCallSuspend();
        UISUnloadScreen(gUISMainInfo, 3, 2, 1);
    }
}

void InGameResume()
{
    if (--_InGame_iPauseCount == 0) {
        InGameSetInputPaused(0);
        if (GamePlayGetMode() == 5 && _InGame_bRunning) {
            PlayCallResume(0.0f);
        } else {
            PlayCallRequestClose(1);
        }
    }
}

void InGameSetInputPaused(int unknown)
{
    _InGame_bInputPaused = unknown;
}

void InGameSetDemo()
{
    _InGame_bDemo = 1;
}

unsigned char InGameIsDemo()
{
    return _InGame_bDemo;
}

int InGameIsPaused()
{
    return _InGame_iPauseCount != 0;
}

int InGameIsPlaying()
{
    int result = 0;
    GSFlowManagerC *p = &gGSFlowManager;

    if (p->IsGroupStarted(1)) {
        result = !p->IsGroupStarted(3);
    }
    return result;
}

int InGameGetFrameCount()
{
    return _InGame_iFrameCount;
}
