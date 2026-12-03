#ifndef GAME_PLYRLINEUPSTATE_H
#define GAME_PLYRLINEUPSTATE_H
#include "game/ScrmPlayResult.h"

struct PlyrLineUpState_t {
    union { short mUnknown0; unsigned char mUnknown0Bytes[2]; };
    unsigned char mUnknown2;
    union { char mUnknown3[1]; unsigned char mUnknown3Byte; };
    int mUnknown4;
    float mUnknown8;
    float mUnknown12;
    int mUnknown16;
    union { char mUnknown20[28]; struct { float mUnknown20Float, mUnknown24, mUnknown28; FieldPoint_t mUnknown32; float mUnknown40, mUnknown44; }; };
    int mUnknown48;
    unsigned char mUnknown52;
    unsigned char mUnknown53;
};

struct PlyrLinemanSetState_t {
    int mUnknown0;
    unsigned char mUnknown4;
};

struct PlyrEscortState_t {
    unsigned char mUnknown0;
    char mUnknown1[3];
    float mUnknown4;
    float mUnknown8;
};

#endif
