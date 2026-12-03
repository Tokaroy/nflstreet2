#ifndef GAME_PLYRCOLLIDEOBJECT_H
#define GAME_PLYRCOLLIDEOBJECT_H

#include "game/PlyrInfo.h"
#include "game/BallSweep.h"

/* 48-byte record of the arrays that words +32 and +36 of the player's +3092
   object point to. The two points at +16 and +32 are also read as one
   BallSegment_t. */
struct PlyrCollideShape_t {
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

struct PlyrCollideObject_t {
    char mUnknown0[32];
    PlyrCollideShape_t *mpUnknown32;
    PlyrCollideShape_t *mpUnknown36;
};

#endif
