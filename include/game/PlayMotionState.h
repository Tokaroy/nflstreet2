#ifndef GAME_PLAYMOTIONSTATE_H
#define GAME_PLAYMOTIONSTATE_H

#include "game/PlayBookTeam.h"
#include "game/PlayBookDb.h"

/* 72-byte entries of PlayMotionState_t. */
struct PlayMotionEntry_t {
    PlayBookPosition_t *mpUnknown0[5];
    PlayBookPosition_t *mpUnknown14[5];
    int mUnknown28[5];
    unsigned char mUnknown3C[5];
    unsigned char mUnknown41[5];
    unsigned char mUnknown46;
    unsigned char mUnknown47;
};

/* 744-byte block allocated under the id 'mmot' (PlayMotionInit). */
struct PlayMotionState_t {
    PlayMotionEntry_t mEntries[2][5];
    int mUnknown2D0;
    int mUnknown2D4;
    int mUnknown2D8;
    int mUnknown2DC;
    int mUnknown2E0;
    unsigned char mUnknown2E4;
    unsigned char mUnknown2E5;
    unsigned char mUnknown2E6[2];
};

extern "C" {
extern PlayMotionState_t *_PlayMotion_pState;
}

#endif
