#ifndef ENGINE_SNDGS_H
#define ENGINE_SNDGS_H

#include "engine/saramman.h"

typedef struct SndParams_t {
    unsigned char mUnknown0[4];
    unsigned int m4;
    unsigned short m8;
    unsigned short mA;
    unsigned char mUnknownC[2];
    unsigned char mE;
    unsigned char mUnknownF[3];
    unsigned char m12;
    unsigned char m13;
    float m14;
    unsigned char m18;
    unsigned char mUnknown19[8];
    unsigned char m21;
    unsigned char m22;
    unsigned char m23;
    unsigned char m24;
    unsigned char m25;
    unsigned char mUnknown26;
    unsigned char m27;
    unsigned char m28;
    unsigned char mUnknown29;
    unsigned short m2A[2];
    unsigned char mUnknown2E[0xA];
    unsigned int m38;
    unsigned int m3C;
    unsigned char mUnknown40[0x2C];
    unsigned short m6C;
    unsigned short m6E;
    unsigned short m70;
    unsigned char mUnknown72[0x2A];
} SndParams_t;

/* The play options record that SNDplaysetdef fills (also read by SNDPKTPLAY_start). */
typedef struct SndPlayOpts_t {
    unsigned char m0;
    unsigned char m1;
    unsigned char m2;
    unsigned char m3;
    unsigned char m4;
    unsigned char m5;
    unsigned char unk_0x6[2];
    unsigned short m8;
    unsigned short mA;
    unsigned short mC;
    unsigned short mE;
    unsigned short m10;
    unsigned char unk_0x12[2];
    unsigned short m14;
    unsigned short m16;
} SndPlayOpts_t;

/* A packet player's stream format (copied whole into the player at +0x60): halfword +0x0, channel
   count +0x2, byte +0x3. */
typedef struct SndPacketFormat_t {
    unsigned short m0;
    unsigned char m2;
    unsigned char m3;
} SndPacketFormat_t;

/* The per-channel start parameters of a packet player: per-channel halfwords +0xC and data
   pointers +0x18. */
typedef struct SndPacketAttr_t {
    unsigned short m0;
    unsigned char mUnknown2;
    unsigned char m3;
    unsigned char mUnknown4[2];
    signed char m6;
    unsigned char m7;
    unsigned short m8;
    unsigned char mUnknownA[2];
    unsigned short mC[6];
    void *m18[8];
} SndPacketAttr_t;

#include "engine/chanpub.h"

typedef struct SndGlobalState_t {
    unsigned short m0;
    unsigned short m2;
    unsigned char m4;
    unsigned char m5;
    unsigned char m6;
    unsigned char mUnknown7[3];
    unsigned char mA;
    unsigned char mUnknownB;
    unsigned char mC;
    unsigned char mUnknownD;
    unsigned short mE;
    unsigned short m10;
    unsigned char mUnknown12[0xA];
    SndParams_t m1C;
    void *(*mB8)(int size);
    // FAKEMATCH: volatile only for the target's reload of the release callback in SNDPLATFORM_memfree
    void (*volatile mBC)(void *p);
    unsigned char mUnknownC0[0xC];
    SndParams_t mCC;
    signed char m168;
    unsigned char m169;
    signed char m16A;
    signed char m16B;
    short m16C;
    signed char mBankUserDataCallbackCount;
    unsigned char m16F;
    volatile unsigned int m170;
    void (*m174[6])(void);
    void (*m18C[6])(void);
    void (*mBankUserDataCallbacks[4])(void *);
    void (*m1B4[3])(void);
    int (*m1C0)(int bank);
    void (*m1C4)(void);
    void (*m1C8)(void);
    CHANPUB *m1CC;
    struct SndBankSlot_t *m1D0;
    struct SndMemPool_t *m1D4;
    short m1D8[6][6];
    void (*m220)(void);
    void (*m224)(void);
    unsigned char mUnknown228[9];
    unsigned char m231;
    unsigned char mUnknown232[2];
    int m234;
    unsigned char mUnknown238[4];
} SndGlobalState_t;

typedef struct SndMixerSetup_t {
    int m0;
    void (*m4)(int);
    unsigned char m8;
    unsigned char m9;
    unsigned char mA;
} SndMixerSetup_t;

typedef struct SndFilterNode_t SndFilterNode_t;

struct SndFilterNode_t {
    int (*m0)(SndFilterNode_t *node, int count, float *a, float *b, int flag);
    void (*m4)(SndFilterNode_t *node);
    SndFilterNode_t *m8;
    int mC;
    SndFilterNode_t *m10;
    int m14;
    unsigned short m18;
    unsigned char m1A;
    unsigned char m1B;
};

typedef struct SNDFILTERDEF {
    int m0;
    int m4;
    unsigned char mUnknown8[2];
    unsigned short mA;
    void (*mC)(SndFilterNode_t *node, int a, int slot);
    int (*m10)(SndFilterNode_t *node, int count, float *a, float *b, int flag);
    void (*m14)(SndFilterNode_t *node);
} SNDFILTERDEF;

typedef struct SndMixVoice_t {
    unsigned char m0;
    unsigned char m1;
    unsigned char mUnknown2[2];
    float m4[6];
    float m1C[6];
    float *m34;
    float *m38;
    float m3C;
    SndFilterNode_t *m40;
    int (*m44)(SndFilterNode_t *node);
    SndFilterNode_t *m48;
    SndFilterNode_t *m4C;
    SndFilterNode_t *m50;
    SndFilterNode_t *m54;
    SndFilterNode_t *m58;
} SndMixVoice_t;

typedef struct SndUnpackInitParams_t {
    int m0;
    int m4;
    int m8;
    int mC;
    int m10;
    int m14;
    int m18;
    int m1C;
    int m20;
    int m24;
    int (*m28)(SndFilterNode_t *node);
} SndUnpackInitParams_t;

typedef struct SndSoftwareMixerState_t {
    SndMixerSetup_t m0;
    unsigned short mC;
    unsigned char mE;
    unsigned char mUnknownF;
    void (*m10)(int count);
    int *m14;
    void (*m18[6][3])(SndFilterNode_t *node, SndUnpackInitParams_t *params);
    int m60[6][3];
    void *mA8[2];
    int *mB0[2];
    void *mB8[6];
    int *mD0[6];
    float mE8[6];
    float *m100;
    SndFilterNode_t *m104[6];
    SndFilterNode_t *m11C[6];
    SndFilterNode_t m134[6];
    SndMixVoice_t *m1DC;
    void (*m1E0)(int count, float *src, float *dst, float gain);
    void (*m1E4)(int count, short *src, float *dst);
} SndSoftwareMixerState_t;

/* A client of the variable-rate timer of sserver.c (a stream volume fade of sstautov.c and
   sstvol.c): linked on Snd::gVariableTimerList and called with its context on every new tick. */
typedef struct SndStreamFader_t SndStreamFader_t;

struct SndStreamFader_t {
    SndStreamFader_t *mpNext;
    SndStreamFader_t *mpPrev;
    void (*mpCallback)(void *context);
    void *mpContext;
};

#ifdef __cplusplus
/* The head of the variable-rate timer's client list; sserver.c's static initializer clears it. */
struct SndTimerClientList_t {
    SndStreamFader_t *mpHead;

    SndTimerClientList_t() : mpHead(0) {}

    /* Unlinks a client from the list. */
    void Remove(SndStreamFader_t *client)
    {
        if (client == mpHead) {
            mpHead = client->mpNext;
        }
        if (client->mpPrev != 0) {
            client->mpPrev->mpNext = client->mpNext;
        }
        if (client->mpNext != 0) {
            client->mpNext->mpPrev = client->mpPrev;
        }
    }
};

/* The variable-rate timer and the critical-section vector of sserver.c. */
namespace Snd {
extern SndTimerClientList_t gVariableTimerList;
extern int gVariableTimerTick;
extern float gVariableTimerPeriod;
extern void (*gMutexLockFn)(void);
extern void (*gMutexUnlockFn)(void);
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

extern void *(*lbl_803B53E4)(int size);
extern void (*lbl_803B53E8)(void *p);
extern int (*lbl_80301000)(void *dst, void *src, int size);
extern SndGlobalState_t sndgs;
extern SndSoftwareMixerState_t sndmix;

int SNDI_memcpy(void *dst, void *src, int size);

int SNDDRV_getmastervoice(int index);
int SNDDRV_getsamplechan(int index);
int SNDPLATFORM_packetoverhead(void);
void SndHalSetPan(int index);
int SNDPLATFORM_setpitch(int index);
void SNDPLATFORM_lowpass(int index, int value);
void SNDPLATFORM_highpass(int index, int value);
int SNDPLATFORM_packetplaydestroy(int index);
int SNDPLATFORM_filteradd(int index, SNDFILTERDEF *desc);

void decode16x87(int count, short *src, float *dst);
unsigned char *SNDPKTPLAYI_get(int index, int channel, int *length, int *b);
void SNDPKTPLAYI_freeframes(int index, int channel, int value);
void fn_802797F4(void *(*alloc)(int size));
void fn_80279800(void (*release)(void *p));
int fn_8027980C(int (*copy)(void *dst, void *src, int size));
void SFILTER_ft24_32init(SndFilterNode_t *node);
int SFILTER_createHPFFIR8(SndFilterNode_t *node);
void SFILTER_add(SndFilterNode_t **list, SndFilterNode_t *node);
void SFILTER_rsfsetpitch(SndFilterNode_t *node, int value);
void MIXI_initunpack16(void);
void MIXI_initunpackmt(void);
void MIXI_initunpackxa(void);
void mixc(int count, float *src, float *dst, float gain);

#ifdef __cplusplus
}
#endif

#endif
