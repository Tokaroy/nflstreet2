#ifndef GAME_ANIMSTSTATEDATA_H
#define GAME_ANIMSTSTATEDATA_H

#include "game/AnimMomentumActor.h"
#include "game/AnimFileStateData.h"

struct AnimMomentum_t {
    Vec2_t mUnknown0;
    union {
        float mUnknown8;
        unsigned char mUnknown8Bytes[2];
    };
    float mUnknownC;
    float mUnknown10;
    union {
        struct {
            unsigned char mUnknown14;
            unsigned char mUnknown15;
        };
        short mUnknown14Half;
    };
    unsigned char mUnknown16;
    unsigned char mUnknown17;
};

/* Payload returned by AnimStGetStateData. */
struct AnimStStateData_t {
    /* PlayerActionAnimFacingCallback reads and writes +0 and +4 as words for its key; the
       other callers use the byte and float views. */
    union {
        struct {
            unsigned char mUnknown0;
            unsigned char mUnknown1;
            unsigned char mUnknown2;
            unsigned char mUnknown3;
        };
        int mUnknown0Word;
    };
    union {
        float mUnknown4;
        int mUnknown4Word;
        unsigned int mUnknown4Unsigned;
    };
    union {
        float mUnknown8;
        unsigned char mUnknown8Byte;
    };
    union {
        struct {
            float mUnknownC;
            float mUnknown10;
            int mUnknown14;
            char mUnknown18[4];
        };
        struct {
            AnimFileStateData_t *mpUnknownC;
            AnimFileStateData_t *mpUnknown10;
            AnimFileStateData_t *mpUnknown14;
            AnimFileStateData_t *mpUnknown18;
        };
        struct {
            int mUnknownCWord;
            int mUnknown10Word;
        };
        struct {
            short mUnknownCHalf;
            signed char mUnknownE[11];
            unsigned char mUnknown19;
        };
    };
    /* 0x800D7E9C writes +0x1C as a word and +0x20/+0x24 as floats and
       passes +0x28 to AnimMomentumInit; 0x800D7A4C reads +0x1C..+0x24. */
    union {
        struct {
            unsigned char mUnknown1C;
            unsigned char mUnknown1D;
            char mUnknown1E[2];
            AnimMomentum_t mUnknown20;
            unsigned char mUnknown38;
            unsigned char mUnknown39;
            char mUnknown3A[2];
            unsigned char mUnknown3C;
            unsigned char mUnknown3D;
        };
        struct {
            int mUnknown1CWord;
            float mUnknown20Float;
            float mUnknown24Float;
            AnimMomentum_t mUnknown28;
        };
    };
};

#endif
