/* Puts balls in place: at a point, on the spot, or parked off the field, and pushes them with
   impulses. */

#include "game/Ball.h"
#include "game/Vec3Magnitude.h"
#include "game/ScrmPlayResult.h"

extern "C" {
void BallRestAtAngles(Ball_t *pBall, int *pAngles);
void BallSetSpinMode(Ball_t *pBall, int a);
FieldPoint_t ScrmGetBallSpot(void);
void Vec3Add(Vec3_t *pOut, Vec3_t *pA, Vec3_t *pB);
void Vec3CrossProduct(Vec3_t *pOut, Vec3_t *pA, Vec3_t *pB);

void BallPlaceAt(Ball_t *pBall, Vec3_t *pPos)
{
    Vec3_t v;
    int angles[3];

    v.mZ = 0.0f;
    v.mY = 0.0f;
    v.mX = 0.0f;
    angles[0] = 0;
    angles[1] = 0xFFC00000;
    angles[2] = 0xFFC00000;
    BallClearSpin(pBall);
    BallReleaseStill(pBall, 6, 0);
    BallSetPosition(pBall, pPos);
    BallSetVelocity(pBall, &v);
    BallRestAtAngles(pBall, angles);
    BallSetSpinMode(pBall, 0);
}

void BallsPark(void)
{
    Vec3_t pos;
    int count;
    int i;

    count = BallsGetCount();
    pos.mX = -150.0f;
    pos.mY = -150.0f;
    pos.mZ = 0.0f;
    for (i = 0; i < count; i++) {
        Ball_t *pBall = BallGet(i);
        BallPlaceAt(pBall, &pos);
        BallSetVisible(pBall, 0);
        pos.mX += 10.0f;
    }
}

void BallPlaceAtSpot(void)
{
    Vec3_t pos;
    FieldPoint_t point;
    Ball_t *pBall = BallGetCurrent();

    point = ScrmGetBallSpot();
    pos.mX = point.mX;
    pos.mY = point.mY;
    pos.mZ = 0.3f;
    BallPlaceAt(pBall, &pos);
}

void BallResetToSpot(void)
{
    BallPlaceAtSpot();
}

void BallApplyImpulse(Ball_t *pBall, Vec3_t *pA, Vec3_t *pB)
{
    Vec3_t offset;
    Vec3_t cross;

    Vec3Sub(&offset, pB, &pBall->mState.mPos);
    Vec3CrossProduct(&cross, &offset, pA);
    Vec3Add(&pBall->mState.mUnknown7C, &pBall->mState.mUnknown7C, pA);
    Vec3Add(&pBall->mState.mUnknown88, &pBall->mState.mUnknown88, &cross);
}

}
