#ifndef GAME_ANIMALIGNSTATE_H
#define GAME_ANIMALIGNSTATE_H

#include "game/AnimStStateData.h"

/* Records of the table AnimFileGetStateData returns. */

struct AnimAlignNode_t {
    unsigned short mUnknown0;
    unsigned char mUnknown2;
    char mUnknown3[17];
};

struct AnimAlignNodeTable_t {
    char mUnknown0[4];
    unsigned short mCount;
    char mUnknown6[2];
    AnimAlignNode_t mEntries[1];
};

/* Per-key block that AnimStGetStateData returns and PlayerActionAnimBuildAlignCommand fills. */

struct AnimAlignState_t {
    float mUnknown0;
    Vec2_t mUnknown4, mUnknownC;
    int mUnknown14;
    int mUnknown18;
    unsigned char mUnknown1C, mUnknown1D, mUnknown1E, mUnknown1F;
    AnimMomentum_t mUnknown20;
    int mUnknown38;
    unsigned char mUnknown3C, mUnknown3D;
    signed char mUnknown3E, mUnknown3F;
};

#endif
