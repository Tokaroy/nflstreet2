#ifndef GAME_ASSIGNGAPPLAN_H
#define GAME_ASSIGNGAPPLAN_H

#include "game/ScrmPlayResult.h"

/* 48-byte entry of AssignGapPlan_t; the array fills +0 to +1440. */
struct AssignGapPoint_t {
    FieldPoint_t *mpUnknown0;
    FieldPoint_t *mpUnknown4;
    FieldPoint_t mUnknown8;
    int mUnknown16;
    int mUnknown20;
    int mUnknown24;
    float mUnknown28;
    float mUnknown32;
    int mUnknown36;
    int mUnknown40;
    int mUnknown44;
};

/* 32-byte entry of AssignGapPlan_t; the array fills +1444 to +2372. AssignGapBuildGaps
   fills one per pair of neighbouring AssignGapPoint_t records: their midpoint,
   the angle and distance to it from the player, and the gap between them. */
struct AssignGap_t {
    AssignGapPoint_t *mpUnknown0;
    AssignGapPoint_t *mpUnknown4;
    FieldPoint_t mUnknown8;
    int mUnknown16;
    float mUnknown20;
    float mUnknown24;
    float mUnknown28;
};

/* 2376-byte record cleared and filled by AssignGapCollectPoints (AssignGapGetHeading keeps one
   on its stack). */
struct AssignGapPlan_t {
    AssignGapPoint_t mUnknown0[30];
    unsigned int mUnknown1440;
    AssignGap_t mUnknown1444[29];
    unsigned int mUnknown2372;
};

#endif
