#ifndef GAME_PLAYRESULTSTATE_H
#define GAME_PLAYRESULTSTATE_H

#include "game/ScrmPlayResult.h"

/* 24 bytes cleared by PlayResultInitState. */
struct PlayResultState_t {
    unsigned char mUnknown0;
    unsigned char mUnknown1[3];
    int mUnknown4;
    union { unsigned char mUnknown8[4]; int mWord8; };
    int mUnknownC;
    int mUnknown10;
    union { unsigned char mUnknown14[4]; float mFloat14; };
};

/* 32 bytes cleared by PlayResultInit. */
struct PlayResultInfo_t {
    int mUnknown0;
    int mUnknown4;
    FieldPoint_t mUnknown8;
    unsigned char mUnknown10[12];
    unsigned char mUnknown1C;
};

struct PlayResultSummary_t {
    int mUnknown0;
    unsigned char mUnknown4;
    unsigned char mUnknown5;
    int mUnknown8;
};

#endif
