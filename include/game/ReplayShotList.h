#ifndef GAME_REPLAYSHOTLIST_H
#define GAME_REPLAYSHOTLIST_H

#include "game/PlyrInfo.h"

/* Timing block at ReplayShot_t +0x04: filled by ReplayInitShotTimer and the
   replay script, applied by ReplayStartShot. */
struct ReplayShotTimer_t {
    int mUnknown00;
    int mUnknown04;
    int mUnknown08;
    int mUnknown0C;
    int mUnknown10;
};

/* One view of a record (+0x1C and +0x5C). */
struct ReplayShotView_t {
    float mUnknown00[3];
    float mUnknown0C[3];
    float mUnknown18;
    float mUnknown1C[3];
    float mUnknown28[3];
    int mUnknown34;
    PlyrInfo_t *mUnknown38;
    int mUnknown3C;
};

/* One 0x9C-byte entry of ReplayShotList_t. */
struct ReplayShot_t {
    int mUnknown00;
    ReplayShotTimer_t mUnknown04;
    int mUnknown18;
    ReplayShotView_t mUnknown1C;
    ReplayShotView_t mUnknown5C;
};

/* The replay camera's script records (camera +0x128), 0x588 bytes. */
struct ReplayShotList_t {
    ReplayShot_t mUnknown000[9];
    int mUnknown57C;
    int mUnknown580;
    int mUnknown584;
};

extern "C" {
ReplayShot_t *ReplayShotListGetCurrent(ReplayShotList_t *pList);
int ReplayShotListHasNext(ReplayShotList_t *pList);
}

#endif
