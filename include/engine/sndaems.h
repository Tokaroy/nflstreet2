#ifndef ENGINE_SNDAEMS_H
#define ENGINE_SNDAEMS_H

/* Declarations shared by the sound files of 0x80266E88-0x8026A664: saems.c, salloc.c and
   sbadd.c (once one neutral file, src/engine/cu_80266A2C.c). */

#include "engine/chanpub.h"

typedef struct SndGlobalVoiceView_t {
    unsigned char mUnknown0[0x34];
    unsigned char m34;
    unsigned char mUnknown35[0x137];
    short mUnknown16C;
    signed char mUnknown16E;
    unsigned char mUnknown16F;
    int m170;
    unsigned char mUnknown174[48];
    void (*mUnknown1A4[10])(void *);
    CHANPUB *mUnknown1CC;
} SndGlobalVoiceView_t;

#ifdef __cplusplus
extern "C" {
#endif

extern SndGlobalVoiceView_t sndgs;

#ifdef __cplusplus
}
#endif

#endif
