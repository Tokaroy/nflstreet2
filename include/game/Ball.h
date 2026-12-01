#ifndef GAME_BALL_H
#define GAME_BALL_H

#include "game/PlyrInfo.h"
#include "game/Collide.h"

/* The part of a Ball_t entry that the block snapshot saves,
   restores and checksums. */
struct BallState_t {
    CollideObject_t *mpRecord;
    unsigned int mFlags;
    Vec3_t mPos;
    Quat_t mUnknown18;
    Vec3_t mUnknown28;
    Quat_t mUnknown34;
    float mUnknown44;
    Vec3_t mUnknown48;
    Vec3_t mUnknown54;
    Quat_t mUnknown60;
    Vec3_t mUnknown70;
    Vec3_t mUnknown7C;
    Vec3_t mUnknown88;
    Vec3_t mUnknown94;
    int mUnknownA0;
    /* State machine of src/game/BallState.cpp: current state and its
       argument, then the previous state and its argument. */
    int mState;
    int mStateArg;
    int mPrevState;
    int mPrevStateArg;
    int mUnknownB4;
    int mUnknownB8;
    int mUnknownBC;
    int mUnknownC0;
    int mUnknownC4;
    int mUnknownC8;
    int mUnknownCC;
    int mUnknownD0;
    int mUnknownD4;
    int mUnknownD8;
    float mUnknownDC;
    float mUnknownE0;
    int mUnknownE4;
    float mUnknownE8;
    float mUnknownEC;
    float mUnknownF0;
    int mIndex;
};

/* 0xF8-byte entry of BallBlock_t; BallGet returns entry i. */
struct Ball_t {
    ObjModel_t *mpUnknown00;
    BallState_t mState;
};

/* Header of the 'ball' block that BallsStart allocates: entry count, the
   current entry and the collision record set of the entries. */
struct BallBlockHeader_t {
    unsigned char mCount;
    unsigned char mCurrent;
    CollideSet_t *mpRecords;
};

/* Allocated with room for mCount entries. */
struct BallBlock_t {
    BallBlockHeader_t mHeader;
    Ball_t mEntries[1];
};

extern "C" {
void BallsReplayRecord(int a);
void BallsReplayPlayback(int a, int b, int c, int d, float e);
void BallsReplayRegister(void);
void BallSetCurrent(unsigned char index);
Ball_t *BallGetCurrent(void);
unsigned char BallGetCurrentIndex(void);
unsigned char BallGetIndex(Ball_t *pBall);
unsigned char BallFindByModel(ObjModel_t *pBlock);
void BallsCreateModels(int a);
void BallsDestroyModels(int a);
void BallsProcessMotion(float step);
void BallsProcessStates(float step);
void BallsProcessCollision(float step);
void BallsSyncModels(float step);
void BallsResetScales(void);
void BallReleaseStill(Ball_t *pBall, int a, int b);
void BallRelease(Ball_t *pBall, int a, int b);
void BallGiveToPlayer(Ball_t *pBall, PlyrInfo_t *p);
Ball_t *BallGet(int index);
PlyrInfo_t *BallGetHolder(Ball_t *pBall);
PlyrInfo_t *BallGetLastHolder(Ball_t *pBall);
PlyrInfo_t *BallGetCurrentHolder(void);
PlyrInfo_t *BallGetCurrentLastHolder(void);
PlyrInfo_t *BallGetTarget(Ball_t *pBall);
void BallSetTarget(Ball_t *pBall, PlyrInfo_t *p);
PlyrInfo_t *BallGetCurrentTarget(void);
void BallSetCurrentTarget(PlyrInfo_t *p);
Ball_t *BallFindHeldBy(PlyrInfo_t *p);
Ball_t *BallFindTargeting(PlyrInfo_t *p);
void BallGetPosition(Ball_t *pBall, Vec3_t *pOut);
void BallSetPosition(Ball_t *pBall, Vec3_t *pPos);
void BallGetTopPosition(Ball_t *pBall, Vec3_t *pOut);
void BallSetPrevPosition(Ball_t *pBall, Vec3_t *p);
void BallSetRotation(Ball_t *pBall, int *pAngles);
void BallGetVelocity(Ball_t *pBall, Vec3_t *pOut);
void BallSetVelocity(Ball_t *pBall, Vec3_t *p);
void BallGetSpin(Ball_t *pBall, Vec3_t *pOut);
void BallClearSpin(Ball_t *pBall);
int BallGetStateFrames(Ball_t *pBall);
int BallGetStateStartTick(Ball_t *pBall);
void BallsStart(int count);
int BallGetLandingPoint(Ball_t *pBall, Vec3_t *pOut);
int BallGetLandingTime(Ball_t *pBall, float *pOut);
void BallUpdateCollRecord(CollideObject_t *pRecord);
ObjModel_t *BallGetModel(Ball_t *pBall);
CollideSet_t *BallGetCollRecords(void);
void BallsMirror(void);
void BallSetTransferKind(Ball_t *pBall, int value);
int BallGetTransferKind(Ball_t *pBall);
int BallGetLastToucher(Ball_t *pBall);
int BallsExist(void);
unsigned char BallsGetCount(void);
void BallsSetVisible(int on);
void BallSetVisible(Ball_t *pBall, int on);
unsigned char BallIsVisible(Ball_t *pBall);
void BallKickUp(Ball_t *pBall, int decay);
}

#endif
