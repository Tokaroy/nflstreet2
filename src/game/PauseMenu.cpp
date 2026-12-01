/* Pause manager: opens a menu screen over the running game (the pause menu,
   tutorials and other popups), holds the game state, camera, rumble and audio
   while it is up, and puts everything back when it closes. */

#include "engine/Speech.h"
#include "game/PadInput.h"
#include "game/PauseMenu.h"
#include "game/AudmonEvent.h"
#include "game/GameEventFlags.h"
#include "game/GamePlayGetMode.h"
#include <string.h>
#include "game/fn_801D2B7C.h"
#include "game/AnimPlayback.h"
#include "game/UISLoadScreen.h"
#include "game/SyncRandGetRange.h"
#include "game/InGame.h"
#include "game/PreSnapPhase.h"

typedef void (*PauseNotifyFn_t)(int value);

/* Camera returned by CamGameGetCamera (defined in src/game/camgame.cpp). */
struct GameCamera_t;

/* Object at gPreSnapPhase (declared in include/game/PreSnapPhase.h). */
class PreSnapPhase;

/* mId is also read as one word, compared with 0x10002, 0x30001 and 0x30016;
   mArgs holds mArgCount words for UISLoadScreen. */
struct PauseState_t {
    int mUnknown0;
    int mState;
    union {
        int mId;
        struct {
            unsigned short mHigh;
            unsigned short mLow;
        } mPair;
    };
    int mArgCount;
    int mArgs[4];
    int mUnknown32;
    int mUnknown36;
    int mUnknown40;
    int mUnknown44;
    PauseNotifyFn_t mCallbacks[1];
    void *mHandlers[20];
    unsigned char mUnknown132;
    int mUnknown136;
    int mUnknown140;
    int mUnknown144;
};

extern "C" {
extern void *gpReplay;
extern void *gUISMainInfo;

void ReplayHandleCommand(void *p, int a, int b);
void ReplayHandleControl(void *p, int a, int b);
int ReplayIsShowing(void *p);
int ReplayIsRecording(void *p);
void ReplayRequestExit(void *p);
int ReplayIsHalted(void *p);
int InGamePauseIsRestart(void);
int InGamePauseIsForfeit(void);
void PauseRequestInit(void);
void SndgEventSetSfx5Volume(int a);
void SndgEventSetSfx34Volume(void);
void SpchIGPauseChannel(int index);
void SpchIGResumeChannel(int index);
void SpchIGSetEnabled(unsigned char value);
void AnmsQueueFlush(void);
void CelebrationBlocksStopAll(void);
void CelebrationSetReplayPrompt(int a);
unsigned char CelebrationGetReplayPrompt(void);
int StadiumGetVenue(void);
int GamebreakerIsActive(int a);
int GamebreakerIsEarned(int a);
void GameSkillRefresh(void);
void GamePlaySetMode(int a, float b);
void PenaltyCallInitOdds(void);
void PlayCallStopHuddleScene(void);
void PlayCallRestartHuddleScene(void);
int PlyrCtrlFindUnpluggedPad(void);
void PracticeApplyOptions(void);
void PreSnapResumeLookMode(int a);
void PreSnapCancelLookMode(int a);
int PreSnapIsSlotLooking(int a);
void PreSnapCloseMenus(void *p);
void GameRestart(void);
int GameRestartGetFlag(void);
int CamMainGetMode(GameCamera_t *pCamera);
void CamMainWarpToDest(GameCamera_t *pCamera);
void CamGameSelectCamera(int a);
int CamGameGetCurrentSlot(void);
GameCamera_t *CamGameGetCamera(int index);
void CamGameProcess(void);
void CamGameSetModeAll(int a);
void CamGameResumeAll(void);
void PlyrStarSetShown(int a, int b);
unsigned char PlyrStarGetRingsShown(void);
void ScrmEndPlay(void);
void BannerClear(int a);
void HudHideMashPrompts(void);
void HudShowPressPrompt(int a);
void HudHidePressPrompt(int a);
void CoinTossOnShotStart(void);
unsigned char GameEventFlagsSetFlag1(unsigned char value);
void GameTextSetPauseState(int a);
void UISGameSetLastPad(int a);
void UISGameLockPad(int value);
void UISGameUnlockPad(void);
void UISHeldObjEnable(unsigned char value);
void RumbleStopAll(void);
void RumbleInit(void);
void RumbleInitAllPorts(void);
void RumbleShutdown(void);
void RumbleEnable(int a);
unsigned char RumbleIsEnabled(void);
int ScreenTransGetMode(void);
void UISActivateScreen(void *p, unsigned short a, unsigned short b);
}

static PauseRequestFn_t *_Pause_apfnRequest = 0;
static unsigned char _Pause_bSavedSwap0 = 0;
static unsigned char _Pause_bSavedSwapUnused = 0;
static unsigned char _Pause_bSavedSwap1 = 0;
static unsigned char _Pause_bSavedRumble = 0;
static int _Pause_iValue = -1;
static unsigned char _Pause_bUnused = 0;
static unsigned char _Pause_bOpened = 1;
static unsigned char _Pause_bSavedViewFlag = 0;
static unsigned char _Pause_bResetFlag = 0;
static unsigned char _Pause_bCallOnClose = 0;
static unsigned char _Pause_bResumeHook = 0;
static unsigned char _Pause_bAudioPaused = 0;
static unsigned char _Pause_bQuit = 0;
static unsigned char _Pause_bAltAction = 0;
static int _Pause_iPollDelay = 0;
static PauseState_t _Pause_State;

extern "C" {

void PauseEnterAudio(void)
{
    SndgEventSetSfx5Volume(0);
    SndgEventSetSfx34Volume();
    SpchClearEventQueue();
    SpchIGPauseChannel(0);
    SpchIGPauseChannel(1);
    SpchIGPauseChannel(2);
    SpchIGSetEnabled(0);
    AudmonEventPost(0x71, 0);
    _Pause_bAudioPaused = 1;
}

void PauseExitAudio(void)
{
    SpchIGSetEnabled(1);
    SpchIGResumeChannel(0);
    SpchIGResumeChannel(1);
    SpchIGResumeChannel(2);
    _Pause_bAudioPaused = 0;
}

void PauseResetState(void)
{
    _Pause_State.mPair.mHigh = 0xFFFF;
    _Pause_State.mPair.mLow = 0xFFFF;
    _Pause_State.mState = 0;
    _Pause_State.mUnknown0 = GamePlayGetMode();
    if (_Pause_State.mUnknown132) {
        PadInputRestoreHandlers(_Pause_State.mHandlers);
        PadInputResetSlot(-1);
        _Pause_State.mUnknown132 = 0;
    }
}

int PauseIsActive(void)
{
    return _Pause_State.mState > 0;
}

void PauseInstallRequests(void)
{
    PauseRequestInit();
}

void PauseCameraStart(void)
{
    AnimPlaybackParams_t params;

    _Pause_State.mUnknown136 = -1;
    if (GamePlayGetMode() == 1) {
        return;
    }
    CamGameResumeAll();
    PlayCallStopHuddleScene();
    _Pause_State.mUnknown136 = -1;
    _Pause_State.mUnknown140 = CamGameGetCurrentSlot();
    _Pause_State.mUnknown144 = CamMainGetMode(CamGameGetCamera(5));
    memset(&params, 0, sizeof(params));
    params.mUnknown40 = 0xFFFF;
    params.mUnknown42 = 0xFFFF;
    switch (StadiumGetVenue()) {
    case 0:
        params.mUnknown0 = 13;
        break;
    case 2:
        params.mUnknown0 = 1;
        break;
    case 3:
        params.mUnknown0 = 25;
        break;
    case 1:
        params.mUnknown0 = 19;
        break;
    case 4:
        params.mUnknown0 = 7;
        break;
    case 5:
        params.mUnknown0 = 32;
        break;
    case 6:
        params.mUnknown0 = 35;
        break;
    case 7:
        params.mUnknown0 = 29;
        break;
    case 8:
        params.mUnknown0 = 10;
        break;
    case 10:
        params.mUnknown0 = 16;
        break;
    case 11:
        params.mUnknown0 = 22;
        break;
    case 9:
    default:
        params.mUnknown0 = 4;
        break;
    }
    params.mUnknown28 = SyncRandGetRange(1, 3);
    params.mUnknown20 = 2;
    params.mUnknown24 = 0;
    if (_Pause_State.mPair.mHigh != 7 && ScreenTransGetMode() != 5 && !ReplayIsRecording(gpReplay)
        && GamePlayGetMode() != 7) {
        params.mUnknown12 |= 2;
    }
    params.mUnknown12 |= 0x10;
    params.mUnknown32 = 60.0f;
    _Pause_State.mUnknown136 = AnimPlaybackStart(&params);
}

int PauseCameraUpdate(void)
{
    int result;

    if (_Pause_State.mUnknown136 != -1 && GamePlayGetMode() != 1) {
        result = AnimPlaybackUpdate(_Pause_State.mUnknown136);
        if (result) {
            CamGameProcess();
        }
    } else {
        result = 0;
    }
    return result;
}

int PauseCameraRestore(void)
{
    if (!InGameIsStopped() && GamePlayGetMode() != 1) {
        if ((GameRestartGetFlag() && GamePlayGetMode() == 7) || GamePlayGetMode() != 7) {
            if (_Pause_State.mUnknown136 != -1) {
                AnimPlaybackStop(_Pause_State.mUnknown136);
                _Pause_State.mUnknown136 = -1;
            }
            PlyrStarSetShown(_Pause_bSavedViewFlag, _Pause_bSavedViewFlag);
            CamGameSelectCamera(_Pause_State.mUnknown140);
            CamGameSetModeAll(_Pause_State.mUnknown144);
            CamMainWarpToDest(CamGameGetCamera(_Pause_State.mUnknown140));
        }
        if (GamePlayGetMode() == 5 && !InGamePauseIsRestart() && !InGamePauseIsForfeit()) {
            PlayCallRestartHuddleScene();
        }
    }
    return 0;
}

void PauseCloseHook(void) {}

void PauseCloseRequestHook(void) {}

void PausePollRequests(void)
{
    unsigned int i;
    int enabled = 1;

    if (_Pause_apfnRequest && !InGameIsStopped()) {
        for (i = 0; i < 1; i++) {
            if (_Pause_apfnRequest[i]) {
                unsigned short a;
                unsigned short b;
                int c;

                if (_Pause_apfnRequest[i](&a, &b, &c) && _Pause_State.mUnknown44 == 0) {
                    PauseOpenScreen(a, b, c);
                }
            }
        }
        int value = PlyrCtrlFindUnpluggedPad();
        if (value != 0xFF && _Pause_State.mUnknown44 == 0 && enabled) {
            int args[2];

            args[0] = value;
            args[1] = 1;
            PauseOpenScreenArgs(1, 2, value, 2, args, 0);
        }
    }
}

void PauseSetRequestCallback(int index, PauseRequestFn_t pCallback)
{
    _Pause_apfnRequest[index] = pCallback;
}

void PauseClearRequestCallback(int index)
{
    if (PauseIsActive()) {
        PauseClose();
    }
    _Pause_apfnRequest[index] = 0;
}

void PauseInit(void)
{
    int i;

    _Pause_apfnRequest = (PauseRequestFn_t *)fn_801D2B7C(sizeof(PauseRequestFn_t), 0, 0);
    memset(_Pause_apfnRequest, 0, sizeof(PauseRequestFn_t));
    _Pause_State.mUnknown132 = 0;
    PauseResetState();
    PauseInstallRequests();
    _Pause_State.mUnknown44 = 0;
    for (i = 0; i < 1; i++) {
        _Pause_State.mCallbacks[i] = 0;
    }
    _Pause_bResetFlag = 0;
    _Pause_bCallOnClose = 0;
}

void PauseShutdown(void)
{
    int i;

    if (_Pause_apfnRequest) {
        for (i = 0; i < 1; i++) {
            PauseClearRequestCallback(i);
        }
        fn_801D2BD0(_Pause_apfnRequest);
    }
    _Pause_apfnRequest = 0;
    PauseResetState();
}

void PauseOpenScreen(unsigned short a, unsigned short b, int c)
{
    if (a == 10 && b == 0) {
        int arg = 0;

        PauseOpenScreenArgs(10, 0, c, 1, &arg, 0);
    } else {
        PauseOpenScreenArgs(a, b, c, 0, 0, 0);
    }
}

void PauseOpenScreenArgs(unsigned short a, unsigned short b, int c, unsigned int count, int *pArgs, int keep)
{
    int i;
    unsigned char j;

    for (i = 0; i < 1; i++) {
        if (_Pause_State.mCallbacks[i]) {
            _Pause_State.mCallbacks[i](1);
        }
    }
    _Pause_State.mPair.mHigh = a;
    _Pause_State.mPair.mLow = b;
    _Pause_State.mUnknown32 = c;
    _Pause_State.mArgCount = count;
    for (j = 0; j < count && j <= 3; j++) {
        _Pause_State.mArgs[j] = pArgs[j];
    }
    _Pause_State.mState = 1;
    _Pause_bQuit = 0;
    _Pause_bAltAction = 0;
    UISGameSetLastPad(c);
    UISGameLockPad(c);
    PreSnapCloseMenus(gPreSnapPhase);
    _Pause_bSavedSwap1 = GameEventFlagsSetFlag1(0);
    _Pause_bSavedSwap0 = GameEventFlagsSetFlag0(2);
    _Pause_State.mUnknown0 = GamePlayGetMode();
    PadInputSaveHandlers(_Pause_State.mHandlers);
    _Pause_State.mUnknown132 = 1;
    PadInputSetDefaultHandler();
    if (!keep) {
        PauseCameraStart();
        _Pause_bSavedViewFlag = PlyrStarGetRingsShown();
    }
    _Pause_bOpened = 1;
    if (ReplayIsShowing(gpReplay)) {
        ReplayRequestExit(gpReplay);
    }
    InGamePause();
    _Pause_bSavedRumble = RumbleIsEnabled();
    RumbleStopAll();
    if (_Pause_State.mId == 0x10002 || _Pause_State.mId == 0x30001) {
        PauseEnterAudio();
        RumbleShutdown();
        RumbleInitAllPorts();
    }
    if (_Pause_State.mUnknown0 == 2) {
        if (GamebreakerIsEarned(0) && !GamebreakerIsActive(0)) {
            HudHidePressPrompt(0);
        }
        if (GamebreakerIsEarned(1) && !GamebreakerIsActive(1)) {
            HudHidePressPrompt(1);
        }
    }
    _Pause_bResumeHook = CelebrationGetReplayPrompt();
    if (_Pause_bResumeHook == 1) {
        CelebrationSetReplayPrompt(0);
    }
    HudHideMashPrompts();
    ReplayHandleCommand(gpReplay, 4, 0);
    PauseBlock();
    _Pause_iValue = c;
    UISHeldObjEnable(1);
}

void PauseUpdate(void)
{
    if (!PauseIsActive() && PauseIsUnblocked() && _Pause_iPollDelay == 0) {
        PausePollRequests();
    }
    if (_Pause_iPollDelay != 0) {
        _Pause_iPollDelay--;
    }
    if (PauseIsActive()) {
        ReplayHandleCommand(gpReplay, 4, 0);
        switch (_Pause_State.mState) {
        case 1:
            BannerClear(7);
            UISLoadScreen(gUISMainInfo, _Pause_State.mPair.mHigh, _Pause_State.mPair.mLow,
                        _Pause_State.mArgCount, _Pause_State.mArgs);
            UISActivateScreen(gUISMainInfo, _Pause_State.mPair.mHigh, _Pause_State.mPair.mLow);
            _Pause_State.mState = 2;
            break;
        case 2:
            if (_Pause_State.mId != 0x10002) {
                PauseCameraUpdate();
            }
            break;
        case 3:
            PauseCloseRequestHook();
            PauseClose();
            break;
        }
    }
}

void PauseRequestClose(void)
{
    if (PauseIsActive()) {
        _Pause_State.mState = 3;
    }
}

void PauseClose(void)
{
    int i;

    _Pause_iValue = -1;
    UISGameUnlockPad();
    UISHeldObjEnable(0);
    PauseCameraRestore();
    if (_Pause_bResetFlag == 1) {
        _Pause_bResetFlag = 0;
    }
    PauseUnblock();
    PadInputRestoreHandlers(_Pause_State.mHandlers);
    PadInputResetSlot(-1);
    _Pause_State.mUnknown132 = 0;
    InGameResume();
    RumbleShutdown();
    RumbleInit();
    RumbleEnable(_Pause_bSavedRumble);
    CoinTossOnShotStart();
    GameSkillRefresh();
    PenaltyCallInitOdds();
    GameTextSetPauseState(0);
    if (PauseIsAudioPaused()) {
        PauseExitAudio();
    }
    if (_Pause_State.mId == 0x30016) {
        AudmonEventPostArgs(0x72, 0, _Pause_bQuit, 0, 0);
    }
    if (_Pause_State.mUnknown0 == 2) {
        if (GamebreakerIsEarned(0) && !GamebreakerIsActive(0)) {
            HudShowPressPrompt(0);
        }
        if (GamebreakerIsEarned(1) && !GamebreakerIsActive(1)) {
            HudShowPressPrompt(1);
        }
    }
    if (_Pause_State.mUnknown0 != GamePlayGetMode()) {
        GamePlaySetMode(_Pause_State.mUnknown0, 0.0f);
    }
    PauseResetState();
    PracticeApplyOptions();
    ReplayHandleCommand(gpReplay, 5, 0);
    GameEventFlagsSetFlag1(_Pause_bSavedSwap1);
    GameEventFlagsSetFlag0(_Pause_bSavedSwap0);
    PauseCloseHook();
    if (PreSnapIsSlotLooking(1)) {
        int busy = InGameIsStopped() || _Pause_bQuit || _Pause_bAltAction || _Pause_bCallOnClose;

        if (busy) {
            PreSnapCancelLookMode(1);
        } else {
            PreSnapResumeLookMode(1);
        }
    }
    for (i = 0; i < 1; i++) {
        if (_Pause_State.mCallbacks[i]) {
            _Pause_State.mCallbacks[i](0);
        }
    }
    if (_Pause_bCallOnClose) {
        ScrmEndPlay();
        _Pause_bCallOnClose = 0;
    }
    if (_Pause_bResumeHook == 1) {
        CelebrationSetReplayPrompt(1);
    }
    if (_Pause_bQuit) {
        ReplayHandleCommand(gpReplay, 3, 0);
        if (ReplayIsHalted(gpReplay) && !ReplayIsShowing(gpReplay)) {
            CelebrationBlocksStopAll();
            AnmsQueueFlush();
            ReplayHandleControl(gpReplay, 10, PauseGetValue());
            ReplayHandleControl(gpReplay, 11, 0);
            ReplayHandleControl(gpReplay, 7, 0);
        }
    } else if (_Pause_bAltAction) {
        GameRestart();
    }
}

void PauseBlock(void)
{
    _Pause_State.mUnknown44++;
}

void PauseUnblock(void)
{
    _Pause_State.mUnknown44--;
}

void PauseClearBlocks(void)
{
    _Pause_State.mUnknown44 = 0;
}

int PauseIsUnblocked(void)
{
    return _Pause_State.mUnknown44 == 0;
}

int PauseIsOpen(void)
{
    return PauseIsActive();
}

int PauseGetSavedMode(void)
{
    return _Pause_State.mUnknown0;
}

void PauseNullHook(void) {}

void PauseClearSavedFlags(void)
{
    _Pause_bSavedSwap0 = 0;
    _Pause_bSavedSwapUnused = 0;
    _Pause_bSavedSwap1 = 0;
}

int PauseGetValue(void)
{
    return _Pause_State.mUnknown32;
}

unsigned char PauseIsAudioPaused(void)
{
    return _Pause_bAudioPaused;
}

void PauseSetQuitFlag(unsigned char value)
{
    if (PauseIsActive()) {
        _Pause_bQuit = value;
    }
}

unsigned char PauseGetQuitFlag(void)
{
    return _Pause_bQuit;
}

void PauseSetSavedRumble(unsigned char value)
{
    _Pause_bSavedRumble = value;
}

void PauseSetAltAction(unsigned char value)
{
    if (PauseIsActive()) {
        _Pause_bAltAction = value;
    }
}

void PauseSetPollDelay(int value)
{
    _Pause_iPollDelay = value;
}

}
