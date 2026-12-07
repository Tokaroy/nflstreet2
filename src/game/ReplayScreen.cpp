/* The instant replay screen: starts and ends replay playback and reports the replay position and
   length. */
#include "game/UISTextArg.h"
#include "game/EditMenu.h"
#include "game/GamePhase.h"

#include <stdio.h>
#include <string.h>


struct ReplayScreenArgs_t {
    int mUnknown0;
    UISTextArg_t *mpArgs;
};

extern "C" {
extern void *gpReplay;
extern AnmsScript_t _Anms_aPostPlayScripts[];
extern AnmsCastOverride_t _Anms_sCastOverride;

int ReplayHandleControl(void *p, int a, int b);
int ReplayGetLength(void *p);
int ReplayGetPosition(void *p);
void HudPost3AOn(void);
void UISGameLockPad(int value);
int UISGameUnlockPad(void);
unsigned char UISHeldObjEnable(unsigned char value);
}

extern AnmsState_t *_Anms_pState;

static unsigned char _ReplayScreen_bSavedFlag = 0;
static int _ReplayScreen_iSavedValue = -1;
static int _ReplayScreen_iPickedScript = 0;

extern "C" void ReplayScreenEnter(void)
{
    _ReplayScreen_iSavedValue = UISGameUnlockPad();
    _ReplayScreen_bSavedFlag = UISHeldObjEnable(0);
    ReplayHandleControl(gpReplay, 7, 0);
}

extern "C" int ReplayScreenGetPosition(void) { return ReplayGetLength(gpReplay); }

extern "C" void ReplayScreenExit(void)
{
    UISGameLockPad(_ReplayScreen_iSavedValue);
    _ReplayScreen_iSavedValue = -1;
    UISHeldObjEnable(_ReplayScreen_bSavedFlag);
    ReplayHandleControl(gpReplay, 9, 0);
    HudPost3AOn();
}

extern "C" int ReplayScreenGetLength(void) { return ReplayGetPosition(gpReplay); }

extern "C" void ReplayScreenNotify(int a, int b, int c) {}

extern "C" int ReplayScreenHandleMessage(unsigned int id, ReplayScreenArgs_t *pBlock, int c, int *pResult)
{
    switch (id) {
    case 0x80000001:
        ReplayScreenEnter();
        break;
    case 0x80000002:
        *pResult = ReplayScreenGetPosition();
        break;
    case 0x80000003:
        ReplayScreenExit();
        break;
    case 0x80000004:
        *pResult = ReplayScreenGetLength();
        break;
    case 0x80000005:
        ReplayScreenNotify(pBlock->mUnknown0, pBlock->mpArgs->mUnknown8, pBlock->mpArgs->mUnknown4);
        break;
    default:
        return 0;
    }
    return 1;
}

/* The debug menu of UIStudio group 5 (UISGroup2HandleMsg answers 0 for it): picks the post-play
   script that the next celebration plays. Nothing calls it, and the linker discards it. */
extern "C" int ReplayScreenPickScriptMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult)
{
    char text[64];
    unsigned short index;

    switch (id) {
    case 0x80000001:
        *pArgs[0].pi = _ReplayScreen_iPickedScript;
        strnzcpy(pArgs[1].pParams->mpText, "Pick Script", pArgs[1].pParams->mLength);
        return 1;
    case 0x80000002:
        return 1;
    case 0x80000003:
        *pResult = 66;
        return 1;
    case 0x80000004:
        index = pArgs[0].i;
        sprintf(text, "%s%s", _Anms_aPostPlayScripts[index].mUnknownC ? "" : "!! ",
                ((char **)_Anms_pState->mEntries[3].mUnknown4)[index + 1]);
        strnzcpy(pArgs[1].pParams->mpText, pArgs[0].i ? text : "<Disabled>", pArgs[1].pParams->mLength);
        return 1;
    case 0x80000005:
        if (pArgs[0].i == 0) {
            _Anms_sCastOverride.mUnknown0 = 0;
        } else {
            _Anms_sCastOverride.mUnknown0 = 1;
            _Anms_sCastOverride.mUnknown2 = pArgs[0].i;
        }
        _ReplayScreen_iPickedScript = pArgs[0].i;
        return 1;
    }
    return 0;
}

/* A debug pick list: up to ten 30-character names, their count and the function to call with the
   picked entry, shown through the same five menu messages as the Pick Script menu. Nothing calls
   these four functions and the linker discards them; the names, the count and the callback remain
   as this file's .bss and the tail of its .sdata. */
static int _ReplayScreen_iUnused = 0;
static int _ReplayScreen_iListCount = 0;
static void (*_ReplayScreen_pListCallback)(int index) = 0;
static int _ReplayScreen_aiUnused[2] = {0, 0};
static char _ReplayScreen_aListNames[10][30];

extern "C" void ReplayScreenListClear(void)
{
    memset(_ReplayScreen_aListNames, 0, sizeof(_ReplayScreen_aListNames));
    _ReplayScreen_iListCount = 0;
}

extern "C" void ReplayScreenListAdd(const char *pName)
{
    strnzcpy(_ReplayScreen_aListNames[_ReplayScreen_iListCount], pName, 30);
    _ReplayScreen_iListCount++;
}

extern "C" void ReplayScreenListSetCallback(void (*pCallback)(int index))
{
    _ReplayScreen_pListCallback = pCallback;
}

extern "C" int ReplayScreenListMsg(unsigned int id, MenuArg_t *pArgs, int unused, int *pResult)
{
    switch (id) {
    case 0x80000001:
    case 0x80000002:
        return 1;
    case 0x80000003:
        *pResult = _ReplayScreen_iListCount;
        return 1;
    case 0x80000004:
        strnzcpy(pArgs[1].pParams->mpText, _ReplayScreen_aListNames[pArgs[0].i], pArgs[1].pParams->mLength);
        return 1;
    case 0x80000005:
        if (_ReplayScreen_pListCallback) {
            _ReplayScreen_pListCallback(pArgs[0].i);
        }
        return 1;
    }
    return 0;
}
