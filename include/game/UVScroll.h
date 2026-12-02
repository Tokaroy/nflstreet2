#ifndef GAME_UVSCROLL_H
#define GAME_UVSCROLL_H

#include "game/LightTracker.h"

struct DynObj;

struct UVScrollUV {
    float u;
    float v;
};

struct UVScrollFixedUV {
    short u;
    short v;
};

struct UVScrollMesh {
    union {
        UVScrollUV *mpUVs;
        UVScrollFixedUV *mpFixedUVs;
        void *mpData;
    };
    unsigned short mCount;
    unsigned char mUnknown6;
    unsigned char mStride;
    unsigned char mUnknown8;
    unsigned char mType;
};

/* Texture-scroll settings: frame lengths in seconds, then per-axis scroll
   values whose meaning depends on the scroll type. */
struct UVScrollState {
    unsigned char mUnknown0[4];
    float mDurations[11];
    unsigned int mPeriodV;
    unsigned int mPeriodU;
    unsigned char mUnknown38[8];
    unsigned int mFrame;
    unsigned int mFrameCount;
    float mTimer;
    int mAxis;
    int mType;
};

extern "C" {
void UVScrollFloat(UVScrollMesh *pMesh, UVScrollState *pScroll);
void UVScrollFixed(UVScrollMesh *pMesh, UVScrollState *pScroll);
void DynObjDrawEnvMap(DynObj *pObj, int value);
int DynObjSetupLight(LightTracker_t *pTracker, LightSource_t *pSource);
}

#endif
