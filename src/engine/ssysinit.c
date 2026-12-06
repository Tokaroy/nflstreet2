/* Sound system options and start-up (ssysinit.c): the default options the sound library starts
   from, reading and applying them, bringing the sound system up on the memory the game hands it
   and taking it down again, and the per-channel records with their speaker level tables. */

#include <string.h>

#include "engine/ssysinit.h"
#include "engine/sndbank.h"
#include "engine/ssys.h"

namespace Snd {
/* The master volume scale, the number of effect buses and the output channel count start-up sets up. */
float gMasterVol = 1.0f;
int gMaxFxBuses = 1;
unsigned char gTotalOutputChannels;
}

extern "C" {

extern char sndlibauthor[];

int SNDPLATFORM_init(int mode);
int SNDPLATFORM_outputcaps(void);
int SNDPLATFORM_outputset(void);
int SNDPLATFORM_restore(int flag);
void SNDI_mutexalloc(void);
void SNDI_mutexfree(void);
void SNDI_spkrconfig(void);
void SNDI_precalcaztospkrvol(void);
void SNDI_freespkrtable(void);

int SNDSYS_getopts(SNDSYSOPTS *opts)
{
    static int gotcaps = 0;
    static int ret = 0;

    if (gotcaps == 0) {
        sndgs.m1C.m8 = 16;
        sndgs.m1C.m27 = 90;
        sndgs.m1C.m18 = 1;
        sndgs.m1C.m13 = 0;
        sndgs.m1C.m14 = -1.0f;
        sndgs.mCC = sndgs.m1C;
        ret = SNDPLATFORM_outputcaps();
        gotcaps = 1;
    }
    *opts = *(SNDSYSOPTS *)&sndgs;
    return ret;
}

int SNDSYS_setopts(SNDSYSOPTS *opts)
{
    sndgs.m1C = opts->mParams;
    ((SNDSYSOPTS *)&sndgs)->mMem = opts->mMem;
    SNDPLATFORM_outputset();
    sndgs.mCC = sndgs.m1C;
    return 0;
}

int SNDSYSI_init(void *memory, int size, int unused)
{
    int result;

    sndlibauthor[0] = 'S';
    if (sndgs.m168 != 0) {
        return 0;
    }
    memset(memory, 0, size);
    SNDMEMI_init(memory, size);
    if (sndgs.m16C == 0) {
        result = SNDSYS_getopts((SNDSYSOPTS *)&sndgs);
        if (result < 0) {
            return result;
        }
        SNDSYS_setopts((SNDSYSOPTS *)&sndgs);
    }
    SNDI_randomseed(sndgs.m1C.m4);
    SNDI_mutexalloc();
    sndgs.m168 = 1;
    SNDSYS_entercritical();
    SNDSYSI_chanpubinit();
    sndgs.m1D0 = (struct SndBankSlot_t *)SNDMEMI_allocz(sndgs.m1C.m8 * 12);
    SNDSYS_leavecritical();
    Snd::gMasterVol = 1.0f;
    sndgs.m170 = 0;
    sndgs.mBankUserDataCallbackCount = 0;
    sndgs.m16A = 0;
    sndgs.m16B = 0;
    result = SNDPLATFORM_init(0);
    if (result < 0) {
        SNDPLATFORM_restore(0);
        SNDI_mutexfree();
        sndgs.m168 = 0;
        return result;
    }
    Snd::gTotalOutputChannels = sndgs.m1C.m23 + sndgs.m1C.m24;
    SNDI_spkrconfig();
    SNDI_precalcaztospkrvol();
    return 0;
}

int SNDSYS_restore(void)
{
    int result;
    // FAKEMATCH: share the zero for platform restore and the initialized flag to match register allocation.
    int zero = 0;

    if (!Snd::System::IsInited()) {
        return -14;
    }
    if (sndgs.m1B4[0] != 0) {
        sndgs.m1B4[0]();
    }
    if (sndgs.m1B4[1] != 0) {
        sndgs.m1B4[1]();
    }
    if (sndgs.m1B4[2] != 0) {
        sndgs.m1B4[2]();
    }
    if (sndgs.m1C8 != 0) {
        sndgs.m1C8();
    }
    if (sndgs.m1C4 != 0) {
        sndgs.m1C4();
    }
    SNDI_freespkrtable();
    if (sndgs.m1C0 != 0) {
        sndgs.m1C0(-1);
    }
    SNDPLATFORM_restore(zero);
    SNDSYS_entercritical();
    SNDMEMI_free(sndgs.m1CC);
    SNDMEMI_free(sndgs.m1D0);
    SNDSYS_leavecritical();
    result = SNDMEMI_restore();
    sndgs.m168 = zero;
    SNDI_mutexfree();
    return result;
}

int SNDSYSI_chanpubinit(void)
{
    int size;
    float *levels;
    int i;
    int j;

    size = sndgs.m16C * 144 + Snd::gMaxFxBuses * (sndgs.m16C << 2);
    sndgs.m1CC = (CHANPUB *)SNDMEMI_allocz(size);
    memset(sndgs.m1CC, 0, size);
    levels = (float *)(sndgs.m1CC + sndgs.m16C);
    for (i = 0; i < sndgs.m16C; i++) {
        sndgs.m1CC[i].m64 = levels;
        for (j = 0; j < Snd::gMaxFxBuses; j++) {
            sndgs.m1CC[i].m64[j] = 1.0f;
        }
        levels += Snd::gMaxFxBuses;
    }
    return 0;
}

}
