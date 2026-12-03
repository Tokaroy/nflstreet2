#include "engine/system.h"
/* Console start-up: the intro movies, the progressive-scan display prompt, the reset button while the front end runs, and the layout of the memory pools. */

#include <dolphin/vi.h>
#include "game/UISTextEntry.h"
#include "engine/viewport.h"
#include "game/MsgGame.h"
#include "engine/MemAlloc.h"
#include "game/ResOpenDevice.h"
#include "game/UISLoadScreen.h"
#include <string.h>
#include <dolphin/os/OSResetSW.h>

#include "game/MemPoolDesc.h"
#include <dolphin/os.h>

class RcmpCodec;
RcmpCodec *MAD_CODEC_create();

extern "C" {
void MemCardAllocateIOBuffer(void);
extern char File_MoviedatStr[];
extern void *gUISMainInfo;
extern unsigned char Per_BtnMask[8];
extern int Per_MaxAxis;

int ChallengeGoalCheckMargin(int side, int limit, int flag);
int ProgressivePopupIsOn(void);
int MemCardUIIsResetLocked(void);
void UISGameRefreshAll(void);
int AuxRamInit(void);
void AuxRamShutdown(void);
int ConUpdateChannel(int a);
int ConProcessChannel(int a);
void FileDebugProcess(void);
void GlibSetVsyncFlipEnable(int a);
void GlibSwapBuffers(void);
int GlibGetFrameBufferAddr(int a);
int GlibGetScreenWidth(void);
void GlibSwitchToSingle(void);
void GlibSwitchToDouble(int a);
int GlibGetXFBHeight(void);
void MemCardMgrUpdate(void);
void MovieRcmpPlay(int a, int b, int c, int (*pCallback)(int), int d);
int MovieRcmpInstallMADCOWCodec(RcmpCodec *(*pCreate)(void));
int PerPollSingleDevice(int a);
int PerGetDeviceData(int a, struct PerDeviceData_t *pState);
int PerSizeofPerDataT(void);
int PerGetDeviceStatus(int a);
unsigned int PerGetDeviceTypeT(int a);
void PerCheckConnectSingle(unsigned char a);
int PerIsDeviceConnected(unsigned char a);
int STREAM_create(int a, int b, int c, void *pBuffer, int size);
void STREAM_setfilter(int a, int b, int c, int d, int e);
void STREAM_destroy(int a);
int STREAM_taphandle(int a, int b);
int STREAM_queuefile(int a, struct MovieStreamDesc_t *pDesc, int b, int c);
int UISLoadModalScreen(void *p, int a, int b, int c, struct UISTextEntry_t **ppEntries);
void UISActivateScreen(void *p, short a, short b);
void UISGetActiveScreen(void *p, unsigned short *pA, unsigned short *pB);
}

/* Filled by PerGetDeviceData; the byte array at +8 is indexed by Per_MaxAxis + 1. */
struct PerDeviceData_t {
    unsigned char mUnknown0[8];
    unsigned char mUnknown8[24];
};

/* Second argument of STREAM_queuefile. */
struct MovieStreamDesc_t {
    void *mpUnknown0;
    int mUnknown4;
};

static char _Boot_szBlankLine[] = " ";
static void (*_Boot_pPrevResetCallback)(void) = 0;
static unsigned char _Boot_bResetPressed = 0;
static unsigned char _Boot_bMovieAbort;
static void *_Boot_pMovieFile;
static UISTextEntry_t *_Boot_apMessageLines[3];
static UISTextEntry_t _Boot_aMessageLines[3];
static char _Boot_szProgressiveMode[] = "Screen display has been set to\nProgressive Mode.";
static char _Boot_szInterlacedMode[] = "Screen display has been set to Interlaced Mode.";
static char _Boot_szContinue[] = "|^Continue";

extern "C" {
/* Runs frames until the first id reported by UISGetActiveScreen for p is no longer a. */
static void _BootWaitForScreen(void *p, unsigned short a, unsigned short b, int unused)
{
    unsigned short current = a;
    unsigned short other = b;

    while (current == a) {
        UISGameRefreshAll();
        ConUpdateChannel(-1);
        ConProcessChannel(-1);
        MemCardMgrUpdate();
        VptProcessViewports();
        FileDebugProcess();
        GlibSwapBuffers();
        UISGetActiveScreen(p, &current, &other);
    }
}

static void _BootDelay(void)
{
    unsigned int i;

    for (i = 0; i < 60; i++) {
        ConUpdateChannel(-1);
        ConProcessChannel(-1);
        VptProcessViewports();
        FileDebugProcess();
        GlibSwapBuffers();
    }
}

/* Shows the progressive/interlaced display-mode message. */
static void _BootProgressiveCheck(void)
{
    unsigned int i = 0;
    PerDeviceData_t *pState = (PerDeviceData_t *)MemAllocMem(PerSizeofPerDataT(), 0, 0);
    int found = OSGetProgressiveMode() == 1;

    for (; !found && i < 4; i++) {
        if (PerGetDeviceStatus(i) == 2) {
            PerPollSingleDevice(i);
            PerGetDeviceData(i, pState);
            if (Per_BtnMask[1] & pState->mUnknown8[Per_MaxAxis + 1]) {
                found = 1;
            }
        }
    }
    MemFree(pState);
    if (VIGetDTVStatus() && found) {
        void *p;

        MsgGameSetMemCardActive(1);
        p = gUISMainInfo;
        UISLoadScreen(p, 1, 0xE, 0, 0);
        UISActivateScreen(p, 1, 0xE);
        _BootWaitForScreen(p, 1, 0xE, -1);
        _Boot_aMessageLines[0].mUnknown0 = 0;
        _Boot_aMessageLines[0].mpText = _Boot_szBlankLine;
        _Boot_aMessageLines[0].mLength = strlen(_Boot_aMessageLines[0].mpText) + 1;
        _Boot_aMessageLines[1].mUnknown0 = 0;
        if (ProgressivePopupIsOn() == 1) {
            _Boot_aMessageLines[1].mpText = _Boot_szProgressiveMode;
        } else {
            _Boot_aMessageLines[1].mpText = _Boot_szInterlacedMode;
        }
        _Boot_aMessageLines[1].mLength = strlen(_Boot_aMessageLines[1].mpText) + 1;
        _Boot_aMessageLines[2].mUnknown0 = 0;
        _Boot_aMessageLines[2].mpText = _Boot_szContinue;
        _Boot_aMessageLines[2].mLength = strlen(_Boot_aMessageLines[2].mpText) + 1;
        _Boot_apMessageLines[0] = &_Boot_aMessageLines[0];
        _Boot_apMessageLines[1] = &_Boot_aMessageLines[1];
        _Boot_apMessageLines[2] = &_Boot_aMessageLines[2];
        UISLoadModalScreen(gUISMainInfo, 1, 3, 3, _Boot_apMessageLines);
        _BootWaitForScreen(gUISMainInfo, 1, 3, -1);
        MsgGameSetMemCardActive(0);
    } else {
        OSSetProgressiveMode(0);
    }
}

static void _BootResetCallback(void)
{
    if ((unsigned char)OSGetResetButtonState()) {
        _Boot_bResetPressed = 1;
    } else {
        OSSetResetCallback(_BootResetCallback);
    }
}

static unsigned char _BootPlayMovie(int index, int a, int b, int c, int d, void *pBuffer, int e);

void BootPlayIntroMovies(void)
{
    _BootPlayMovie(0, 0, 0, 0, 0, 0, 0);
    _BootPlayMovie(2, 0, 0, 0, 0, 0, 0);
    _BootPlayMovie(1, 1, 0, 0, 0, 0, 0);
}

void BootShowStartupScreens(void)
{
    void *p = gUISMainInfo;

    GlibSetVsyncFlipEnable(1);
    _BootDelay();
    _BootProgressiveCheck();
    UISLoadScreen(p, 1, 4, 0, 0);
    UISActivateScreen(p, 1, 4);
    _BootWaitForScreen(p, 1, 4, -1);
    GlibSetVsyncFlipEnable(0);
}

void BootInstallResetCallback(void)
{
    _Boot_pPrevResetCallback = OSSetResetCallback(_BootResetCallback);
}

void BootHandleReset(void);

void BootUpdateReset(void)
{
    BootHandleReset();
}

void BootRemoveResetCallback(void)
{
    OSSetResetCallback(_Boot_pPrevResetCallback);
    _Boot_pPrevResetCallback = 0;
}

void BootHandleReset(void)
{
    int previous = SysEnableReset(1);

    if (previous && !MemCardUIIsResetLocked() && _Boot_bResetPressed) {
        if (!OSGetResetButtonState()) {
            SysResetSystem(0);
            _Boot_bResetPressed = 0;
        }
    }
    SysEnableReset(previous);
}

/* Sets the base (+12) and size (+16) words of the eight memory records. */
void BootSetupMemPools(void)
{
    MemPoolDesc_t *pState = MemPoolGetDesc(4);
    MemPoolDesc_t *pDb = MemPoolGetDesc(2);
    MemPoolDesc_t *pMain = MemPoolGetDesc(1);
    MemPoolDesc_t *pDebug = MemPoolGetDesc(8);
    MemPoolDesc_t *pMisc = MemPoolGetDesc(0x20);
    MemPoolDesc_t *pAuxRam = MemPoolGetDesc(0x10);
    MemPoolDesc_t *pUnload = MemPoolGetDesc(0x40);
    MemPoolDesc_t *pSound = MemPoolGetDesc(0x100);
    unsigned int limit = 0x1800000;
    int lo = (int)OSGetArenaLo();
    int hi = (int)OSGetArenaHi();
    unsigned int top = hi - 0x80000000;
    unsigned int end;

    if (limit > top) {
        limit = top;
    }
    end = limit + 0x80000000;
    pSound->mUnknownC = lo;
    pSound->mUnknown10 = 0x3800;
    pState->mUnknownC = pSound->mUnknownC + pSound->mUnknown10;
    pState->mUnknown10 = 0x44000;
    pDb->mUnknown10 = 0x104000;
    pDb->mUnknownC = 0x7E000000;
    pMisc->mUnknownC = pState->mUnknownC + pState->mUnknown10;
    pMisc->mUnknown10 = 0x7000;
    pMain->mUnknownC = pMisc->mUnknownC + pMisc->mUnknown10;
    pMain->mUnknown10 = end - pMain->mUnknownC;
    pDebug->mUnknownC = pMain->mUnknownC + pMain->mUnknown10;
    pDebug->mUnknown10 = hi - pDebug->mUnknownC;
    if (pDebug->mUnknownC + pDebug->mUnknown10 - 0x80000000 > top) {
        pDebug->mUnknown10 = 0;
    }
    pUnload->mUnknownC = (int)MemCardAllocateIOBuffer;
    pUnload->mUnknown10 = (char *)ChallengeGoalCheckMargin - (char *)MemCardAllocateIOBuffer;
    pAuxRam->mUnknownC = AuxRamInit();
    pAuxRam->mUnknown10 = 0xAFC000 - pAuxRam->mUnknownC;
}

void BootShutdownMemPools(void)
{
    AuxRamShutdown();
}

static void _BootCheckMovieAbort(int a)
{
    PerDeviceData_t state;
    PerDeviceData_t *pState = &state;
    unsigned int i;
    int status;

    for (i = 0; i < 4; i++) {
        PerCheckConnectSingle(i);
        if (PerIsDeviceConnected(i)) {
            PerPollSingleDevice(i);
            if (PerGetDeviceTypeT(i) >> 16 && PerGetDeviceStatus(i) == 2 && a == 1) {
                PerGetDeviceData(i, pState);
                if (Per_BtnMask[4] & pState->mUnknown8[Per_MaxAxis + 1]
                    || Per_BtnMask[0] & pState->mUnknown8[Per_MaxAxis + 1]
                    || Per_BtnMask[1] & pState->mUnknown8[Per_MaxAxis + 1]
                    || Per_BtnMask[2] & pState->mUnknown8[Per_MaxAxis + 1]
                    || Per_BtnMask[3] & pState->mUnknown8[Per_MaxAxis + 1]) {
                    _Boot_bMovieAbort = 1;
                }
            }
        }
    }
    status = DVDGetDriveStatus();
    if ((unsigned int)(status - 4) <= 2 || status == 11 || status == -1) {
        _Boot_bMovieAbort = 1;
    }
}

static int _BootMovieCallback(int a)
{
    _BootCheckMovieAbort(a != 0);
    SysCheckReset();
    return _Boot_bMovieAbort == 0;
}

/* Returns 1 when _BootCheckMovieAbort flagged a button press or drive status during playback. */
static unsigned char _BootPlayMovie(int index, int a, int b, int c, int d, void *pBuffer, int e)
{
    int handle;
    int unknown0;
    int unknown1;
    MovieStreamDesc_t desc;
    int frameBuffer;
    int height;

    MovieRcmpInstallMADCOWCodec(MAD_CODEC_create);
    if (pBuffer == 0) {
        pBuffer = MemAllocMem(0x100000, 0, 0);
    }
    handle = STREAM_create(2, 2, 2, pBuffer, 0x100000);
    unknown0 = STREAM_taphandle(handle, 2);
    STREAM_setfilter(handle, 1, 0xFFFF, 0x4353, 2);
    _Boot_pMovieFile = ResOpenDevice(File_MoviedatStr, 0x2C);
    desc.mpUnknown0 = _Boot_pMovieFile;
    desc.mUnknown4 = index;
    unknown1 = STREAM_queuefile(handle, &desc, 0, 0);
    if (b == 1) {
        GlibSwitchToDouble(1);
    } else {
        GlibSwitchToDouble(0);
    }
    frameBuffer = GlibGetFrameBufferAddr(1);
    height = GlibGetXFBHeight();
    DCFlushRange((void *)frameBuffer, height * (unsigned short)((GlibGetScreenWidth() + 15) & ~15) * 4);
    _Boot_bMovieAbort = 0;
    MovieRcmpPlay(handle, unknown0, unknown1, _BootMovieCallback, a == 1);
    GlibSwitchToSingle();
    STREAM_destroy(handle);
    MemFree(pBuffer);
    ResClose(_Boot_pMovieFile);
    return _Boot_bMovieAbort;
}
}
