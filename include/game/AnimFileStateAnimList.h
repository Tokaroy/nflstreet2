#ifndef GAME_ANIMFILESTATEANIMLIST_H
#define GAME_ANIMFILESTATEANIMLIST_H

#include "game/AnimFileStateData.h"
#include "game/PlyrInfo.h"

/* Record an entry of AnimFileStateAnimList_t points to. Only the accessed bytes are
   declared; the size is unknown. */
struct AnimFileStateAnimInfo_t {
    unsigned char mUnknown0[4];
    union {
        struct {
            unsigned char mValue;
            unsigned char mType;
            unsigned char mUnknown6;
            unsigned char mUnknown7;
        };
        PlyrAnimKey_t mKey;
        float mUnknown4Float;
    };
    union { char mUnknown8[4]; float mUnknown8Float; };
    union { int mUnknown12; float mUnknown12Float; };
    union { int mUnknown16; float mUnknown16Float; };
    union { int mUnknown20; float mUnknown20Float; };
    float mUnknown24;
    union {
        struct { float mUnknown28; float mUnknown32; float mUnknown36; };
        Vec3_t mUnknown28Vector;
    };
    Vec3_t mUnknown40;
    unsigned char mUnknown52;
    char mUnknown53[3];
    union { int mUnknown56; unsigned char mUnknown56Byte; };
};

struct AnimFileStateAnimEntry_t {
    unsigned short mUnknown0;
    unsigned short mUnknown2;
    AnimFileStateAnimInfo_t *mpInfo;
};

/* Filled by AnimFileGetStateAnimList: an entry count followed by the entries. */
struct AnimFileStateAnimList_t {
    unsigned short mCount;
    unsigned char mUnknown2[2];
    AnimFileStateAnimEntry_t mEntries[1];
};

extern "C" {
int PlayerAnimTablePickBest(AnimFileStateAnimList_t *pTable, const unsigned char *pValues);
void AnimFileGetStateAnimList(int objectType, int state, AnimFileStateAnimList_t *pTable);
}

#endif
