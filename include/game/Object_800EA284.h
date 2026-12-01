#ifndef GAME_OBJECT_800EA284_H
#define GAME_OBJECT_800EA284_H

#include "game/PlyrInfo.h"
#include "game/BallSweep.h"

/* 48-byte record of the arrays that words +32 and +36 of the player's +3092
   object point to. The two points at +16 and +32 are also read as one
   BallSegment_t. */
struct Record_800EA284 {
    float mUnknown0;
    float mUnknown4;
    float mUnknown8;
    char mUnknown12[4];
    union {
        struct {
            Vec3_t mUnknown16;
            char mUnknown28[4];
            Vec3_t mUnknown32;
            char mUnknown44[4];
        };
        BallSegment_t mSegment16;
    };
};

struct Object_800EA284 {
    char mUnknown0[32];
    Record_800EA284 *mpUnknown32;
    Record_800EA284 *mpUnknown36;
};

#endif
