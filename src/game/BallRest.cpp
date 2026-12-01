/* Finds the lowest point of the ball's shape so the ball can rest on the ground. */

#include "game/Ball.h"

extern "C" {
void MatSetStack(int a);
void MatResetStack(void);
void MatRotQuat(Quat_t *pRot);
void MatTranslate(void *a);
void Vec3Mat34Mul(Vec3_t *pOut, Vec3_t *pIn);
void BallFindLowestPoint(Ball_t *pBall, Vec3_t *pOut, int *pIndex);
}

Vec3_t _BallRest_vShapePoints[6] = {
    {0.0f, 0.0f, 0.16666667f},
    {-0.097261354f, 0.0f, 0.0f},
    {0.0f, 0.097261354f, 0.0f},
    {0.097261354f, 0.0f, 0.0f},
    {0.0f, -0.097261354f, 0.0f},
    {0.0f, 0.0f, -0.16666667f},
};

extern "C" void BallTransformShapePoint(Vec3_t *pPos, Quat_t *pRot, int index, Vec3_t *pOut)
{
    MatSetStack(3);
    MatResetStack();
    MatTranslate(pPos);
    MatRotQuat(pRot);
    Vec3Mat34Mul(pOut, &_BallRest_vShapePoints[index]);
}

extern "C" void BallUpdateGroundPoint(Ball_t *pBall)
{
    Vec3_t pos;
    int index;

    pos.mX = pBall->mState.mPos.mX;
    pos.mY = pBall->mState.mPos.mY;
    pos.mZ = pBall->mState.mPos.mZ - 0.16666667f;
    index = 0;
    if (pos.mZ <= 0.0f) {
        BallFindLowestPoint(pBall, &pos, &index);
    }
    pBall->mState.mUnknown94.mX = pos.mX;
    pBall->mState.mUnknown94.mY = pos.mY;
    pBall->mState.mUnknown94.mZ = pos.mZ;
    pBall->mState.mUnknownA0 = index;
}

extern "C" void BallFindLowestPoint(Ball_t *pBall, Vec3_t *pOut, int *pIndex)
{
    Vec3_t point;
    int i;

    MatSetStack(3);
    MatResetStack();
    MatTranslate(&pBall->mState.mPos);
    MatRotQuat(&pBall->mState.mUnknown18);
    pOut->mZ = pBall->mState.mPos.mZ;
    *pIndex = 0;
    for (i = 0; i <= 5; i++) {
        Vec3Mat34Mul(&point, &_BallRest_vShapePoints[i]);
        if (point.mZ < pOut->mZ) {
            pOut->mX = point.mX;
            pOut->mY = point.mY;
            pOut->mZ = point.mZ;
            *pIndex = i;
        }
    }
}
