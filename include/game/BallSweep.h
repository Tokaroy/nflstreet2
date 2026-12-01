#ifndef GAME_BALL_SWEEP_H
#define GAME_BALL_SWEEP_H

#include "game/PlyrInfo.h"

/* Two points 16 bytes apart with a float after the first; BallSegmentsTouch
   passes both points of two of these to CollideSegmentClosestPoints, and BallSweepToPart copies
   one as a 32-byte block from +16 of a CollideShape_t and adds the floats at
   +12 of two of them. These 32 bytes are the region +16..+48 that
   include/game/Collide.h declares as separate floats. */
struct BallSegment_t {
    Vec3_t mUnknown0;
    float mUnknownC;
    Vec3_t mUnknown10;
    char mUnknown1C[4];
};

extern "C" {
int BallSegmentsTouch(BallSegment_t *pA, BallSegment_t *pB, float limit);
int BallSweepLinear(Vec3_t *pOut, BallSegment_t *pA, BallSegment_t *pB, Vec3_t *pStep, float limit);
int BallSweepBisect(Vec3_t *pPos, BallSegment_t *pA, BallSegment_t *pB, Vec3_t *pStep, float limit);
}

#endif
