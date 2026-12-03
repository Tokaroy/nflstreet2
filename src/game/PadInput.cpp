/* Controller input: reads each pad into 34 remapped stick and button values per frame and saves or restores the pad handlers. */

#include "engine/MemAlloc.h"
#include <string.h>
#include "game/PadInput.h"
#include "game/ControllerMaps.h"

struct PerDeviceData_t;

extern "C" {
int ConSetChannelInfo(int a, int b, void *p);
int ConGetChannelInfo(int a, int b);
int PerPollSingleDevice(int a);
int PerGetDeviceData(int a, PerDeviceData_t *pState);
int PerSizeofPerDataT(void);
int PerGetDeviceStatus(int a);
unsigned int PerGetDeviceTypeT(int a);
void PerCheckConnectSingle(unsigned char a);
int PerIsDeviceConnected(unsigned char a);
int RemapSetupEntries(int a, int b, int count, void *p);
float RemapCheckEntry(int a, int b, char *p);
int SyncTimeGetGameTime(void);
}

static void *_PadInput_apRemapStandard[4] = {gPadInputRemapStandard, gPadInputRemapStandard, gPadInputRemapStandard, gPadInputRemapStandard};
static void *_PadInput_apRemapType2[4] = {gPadInputRemapType2, gPadInputRemapType2, gPadInputRemapType2, gPadInputRemapType2};
static unsigned char _PadInput_abResetSlot[10];
static char *_PadInput_pDeviceData = 0;
static int (*_PadInput_pAxisCallback)();

extern "C" {

float PadInputGetCallbackAxis(int slot)
{
    int value = 0;

    if (_PadInput_pAxisCallback) {
        value = _PadInput_pAxisCallback();
    }
    return PadInputAxisFromFixed(value);
}

float PadInputSnapAxis(float x)
{
    float magnitude = x < 0.0f ? -x : x;

    if (magnitude < 1e-7f) {
        x = 0.0f;
    }
    if (x < 0.0f) {
        if (x > -1.0f / 7.0f) {
            x = -1.0f / 7.0f;
        }
    } else if (x > 0.0f) {
        if (x < 1.0f / 7.0f) {
            x = 1.0f / 7.0f;
        }
    }
    return x;
}

inline void Dequantize(float *pValue, unsigned int step)
{
    float x = step * (1.0f / 7.0f) - 1.0f;
    float magnitude = x < 0.0f ? -x : x;

    if (magnitude >= 1e-7f) {
        *pValue = x;
    } else {
        *pValue = 0.0f;
    }
}

static float DequantizeStep(unsigned int step)
{
    float value;

    Dequantize(&value, step);
    return value;
}

void PadInputCopyValues(InputValues *pDst, InputValues *pSrc)
{
    *pDst = *pSrc;
}

int PadInputIsDeviceReady(int handle)
{
    int ready = 0;

    PerCheckConnectSingle(handle);
    if (PerIsDeviceConnected(handle)) {
        ready = PerPollSingleDevice(handle) == 0;
    }
    if (!ready || PerGetDeviceStatus(handle) != 2 || !(PerGetDeviceTypeT(handle) >> 16)) {
        return 0;
    }
    return 1;
}

int PadInputInit(void)
{
    int i;

    _PadInput_pDeviceData = (char *)MemAllocMem(PerSizeofPerDataT(), 0, 0);
    for (i = 0; i < 10; i++) {
        _PadInput_abResetSlot[i] = 0;
    }
    return 34;
}

void PadInputShutdown(void)
{
    MemFree(_PadInput_pDeviceData);
    _PadInput_pDeviceData = 0;
}

void PadInputRead(int slot, InputValues *pPrevious, InputValues *pCurrent)
{
    char *pState = _PadInput_pDeviceData;
    unsigned int i;
    unsigned int step;
    int handle;
    int ready;

    SyncTimeGetGameTime();
    handle = ConGetChannelInfo(slot, 0);
    ready = PadInputIsDeviceReady(handle);
    if (ready) {
        PerGetDeviceData(handle, (PerDeviceData_t *)pState);
    } else {
        memset(pState, 0, 12);
    }
    if (ready) {
        if (!_PadInput_abResetSlot[slot]) {
            PadInputCopyValues(pPrevious, pCurrent);
        }
        for (i = 0; i <= 22; i++) {
            pCurrent->mValue[i] = RemapCheckEntry(slot, i, pState + 8);
        }
        for (; i <= 32; i++) {
            step = (unsigned int)((PadInputSnapAxis(RemapCheckEntry(slot, i, pState + 8)) + 1.0001f) * 7.0f);
            Dequantize(&pCurrent->mValue[i], step);
        }
        step = (unsigned int)((PadInputGetCallbackAxis(slot) + 1.0001f) * 7.0f);
        Dequantize(&pCurrent->mValue[33], step);
        if (_PadInput_abResetSlot[slot]) {
            PadInputCopyValues(pPrevious, pCurrent);
            _PadInput_abResetSlot[slot] = 0;
        }
    } else {
        *pPrevious = *pCurrent;
        memset(pCurrent, 0, sizeof(InputValues));
    }
}

void PadInputSetupRemap(int slot, int index)
{
    switch (PerGetDeviceTypeT(ConGetChannelInfo(slot, 0)) >> 16) {
    case 2:
        RemapSetupEntries(slot, 0, 34, _PadInput_apRemapType2[index]);
        break;
    case 1:
    default:
        RemapSetupEntries(slot, 0, 34, _PadInput_apRemapStandard[index]);
        break;
    }
}

void PadInputSetDefaultHandler(void)
{
    ConSetChannelInfo(-1, 3, gDefaultConEntries);
}

void PadInputSaveHandlers(void **pHandlers)
{
    unsigned int i;

    for (i = 0; i < 10; i++) {
        pHandlers[i] = (void *)ConGetChannelInfo(i, 2);
        pHandlers[i + 10] = (void *)ConGetChannelInfo(i, 3);
    }
}

void PadInputRestoreHandlers(void **pHandlers)
{
    unsigned int i;

    for (i = 0; i < 10; i++) {
        ConSetChannelInfo(i, 2, pHandlers[i]);
        ConSetChannelInfo(i, 3, pHandlers[i + 10]);
    }
}

void PadInputSetAxisCallback(int (*pCallback)())
{
    _PadInput_pAxisCallback = pCallback;
}

float PadInputAxisFromFixed(int value)
{
    return (float)((value + 0x7FFFF) & 0xFFFFFF) * (1.0f / 16777216.0f) * 2.0f - 1.0f;
}

int PadInputAxisToFixed(float x)
{
    if (x < -1.0f) {
        x = -1.0f;
    } else if (x > 1.0f) {
        x = 1.0f;
    }
    x += 1.0f;
    x *= 0.5f;
    x *= 16777216.0f;
    return (int)x & 0xFFFFFF;
}

void PadInputResetSlot(int slot)
{
    unsigned int i;

    if (slot == -1) {
        for (i = 0; i < 10; i++) {
            _PadInput_abResetSlot[i] = 1;
        }
    } else {
        _PadInput_abResetSlot[slot] = 1;
    }
}

char *PadInputGetDeviceData(void)
{
    return _PadInput_pDeviceData;
}

int PadInputGetValueCount(void)
{
    return 34;
}
}
