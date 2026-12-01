/* What happens when the ball hits a part of a player's body: it bounces off the part and may
   pop up loose. */

#include "game/Object_800EA284.h"
#include "game/Record_800B15FC.h"
#include "game/CollideContacts.h"
#include "game/Ball.h"
#include "game/CollideBounce.h"
#include "game/Vec3Magnitude.h"

#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

extern "C" {
void PlyrRefSetPlayer(Object_80039F5C *p, int *pRef);
void PlyrContactSendKnock(Object_80039F5C *p);
void BallRecordBounce(Ball_t *pBall);
int BallStateGet(Ball_t *pBall, int *pOut);
int BallStateCheckPlayerHit(Ball_t *pBall, void *pData, int value);
int ScrmGetSnapOffense(void);
int CharSkelGetJointByName(void *p, const char *pName);
void Vec3Scale(Vector_80039F5C *pOut, Vector_80039F5C *pV, float scale);
void Vec3Normalize(Vector_80039F5C *pOut, Vector_80039F5C *pIn);
void Vec3Add(Vector_80039F5C *pOut, Vector_80039F5C *pA, Vector_80039F5C *pB);
float Vec3DistanceSqr(Vector_80039F5C *pA, Vector_80039F5C *pB);
void Vec3Lerp(Vector_80039F5C *pOut, Vector_80039F5C *pA, Vector_80039F5C *pB, float t);
void Vec3ClosestPointOnSegment(Vector_80039F5C *pA, Vector_80039F5C *pB, Vector_80039F5C *pPoint, Vector_80039F5C *pOut, float *pDist,
                 float *pT);
}

extern "C" void BallPrimeKickUp(Ball_t *pBall)
{
    if (pBall) {
        pBall->mState.mUnknownF0 = 0.1f;
    }
}

extern "C" int BallIsClearOfHands(Ball_t *pBall)
{
    int result = 0;

    if (pBall) {
        Object_80039F5C *p = BallGetHolder(pBall);

        if (p) {
            Vector_80039F5C pos;
            Vector_80039F5C left;
            Vector_80039F5C right;

            BallGetPosition(pBall, &pos);
            PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "lwrist"), &left, 0);
            PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "rwrist"), &right, 0);
            if (Vec3DistanceSqr(&pos, &left) > 0.09f) {
                result = Vec3DistanceSqr(&pos, &right) > 0.09f;
            }
        }
    }
    return result;
}

extern "C" void BallDeflect(Ball_t *pBall, Vector_80039F5C *pCenter, Vector_80039F5C *pDir,
                            CollideContact_t *pContact, int push, float value)
{
    float x = pBall->mState.mUnknown54.mX;
    float y = pBall->mState.mUnknown54.mY;
    float z = pBall->mState.mUnknown54.mZ;
    BounceBody_t motion;
    float length;
    float scale;

    motion.mUnknown0.mX = x - pCenter->mX;
    motion.mUnknown0.mY = y - pCenter->mY;
    motion.mUnknown0.mZ = z - pCenter->mZ;
    motion.mUnknown36 = 0.875f;
    BounceBody3D(&motion, pDir, value);
    if (push && Vec3Magnitude(&motion.mUnknown12) < 0.040000003f) {
        Vector_80039F5C step;

        BounceScatterVector(&step, pDir, 0.040000003f);
        if (step.mZ >= 0.0f) {
            step.mZ = 0.0f;
        }
        Vec3Add(&motion.mUnknown12, &motion.mUnknown12, &step);
    }
    scale = Vec3Magnitude(&motion.mUnknown12);
    length = scale;
    if (scale > 0.20000002f) {
        scale = 0.20000002f;
    }
    Vec3Scale(&motion.mUnknown12, &motion.mUnknown12, scale / length);
    motion.mUnknown12.mX += pCenter->mX;
    motion.mUnknown12.mY += pCenter->mY;
    motion.mUnknown12.mZ += pCenter->mZ;
    motion.mUnknown12.mX = CLAMP(motion.mUnknown12.mX, -0.17f, 0.17f);
    motion.mUnknown12.mY = CLAMP(motion.mUnknown12.mY, -0.17f, 0.17f);
    motion.mUnknown12.mZ = CLAMP(motion.mUnknown12.mZ, -0.2f, 0.05f);
    pBall->mState.mUnknown54.mX = motion.mUnknown12.mX;
    pBall->mState.mUnknown54.mY = motion.mUnknown12.mY;
    pBall->mState.mUnknown54.mZ = motion.mUnknown12.mZ;
}

extern "C" void BallGetDeflectNormal(Vector_80039F5C *pOut, Object_80039F5C *p, Vector_80039F5C *pPos, unsigned char sub)
{
    BallSegment_t *pSegment = &p->mpUnknown3092->mpUnknown36[sub].mSegment16;
    Vector_80039F5C down;
    Vector_80039F5C nearest;
    float dist;
    float value;

    Vec3ClosestPointOnSegment(&pSegment->mUnknown0, &pSegment->mUnknown10, pPos, &nearest, &dist, &value);
    Vec3Sub(pOut, pPos, &nearest);
    Vec3Normalize(pOut, pOut);
    switch (sub) {
    case 0:
        value = 0.2f;
        break;
    case 2:
    case 4:
    case 9:
    case 10:
        value = 0.5f;
        break;
    case 1:
    case 3:
        value = 0.25f;
        break;
    case 5:
    case 7:
        value = 0.25f;
        break;
    case 6:
    case 8:
        value = 0.35f;
        break;
    default:
        value = 0.5f;
        break;
    }
    down.mX = 0.0f;
    down.mY = 0.0f;
    down.mZ = -1.0f;
    Vec3Lerp(pOut, &down, pOut, value);
    Vec3Normalize(pOut, pOut);
}

extern "C" void BallHitPlayerPart(Ball_t *pBall, Object_80039F5C *p, CollideContact_t *pContact, unsigned char sub,
                            Vector_80039F5C *pPos)
{
    BounceSegment_t ball;
    BounceSegment_t target;
    Vector_80039F5C dir;
    Vector_80039F5C span;
    unsigned char hitA;
    unsigned char hitB;
    int flag = 0;
    float value;

    ball.mUnknown0.mX = pBall->mState.mPos.mX;
    ball.mUnknown0.mY = pBall->mState.mPos.mY;
    ball.mUnknown0.mZ = pBall->mState.mPos.mZ;
    ball.mUnknown12.mX = pBall->mState.mUnknown28.mX;
    ball.mUnknown12.mY = pBall->mState.mUnknown28.mY;
    ball.mUnknown12.mZ = pBall->mState.mUnknown28.mZ;
    target.mUnknown0.mX = p->mpUnknown3092->mpUnknown32[sub].mUnknown0;
    target.mUnknown0.mY = p->mpUnknown3092->mpUnknown32[sub].mUnknown4;
    target.mUnknown0.mZ = p->mpUnknown3092->mpUnknown32[sub].mUnknown8;
    target.mUnknown12.mX = p->mpUnknown3092->mpUnknown36[sub].mUnknown0;
    target.mUnknown12.mY = p->mpUnknown3092->mpUnknown36[sub].mUnknown4;
    target.mUnknown12.mZ = p->mpUnknown3092->mpUnknown36[sub].mUnknown8;
    if (BounceCheckApproach(&ball, &target, &hitA, &hitB) && !BallStateCheckPlayerHit(pBall, p, sub)) {
        PlyrRefSetPlayer(p, &pBall->mState.mUnknownCC);
        BallGetDeflectNormal(&dir, p, &pBall->mState.mUnknown28, sub);
        if (hitA) {
            pBall->mState.mPos = pPos ? *pPos : pBall->mState.mUnknown28;
        }
        switch (sub) {
        case 0:
            value = 0.12f;
            break;
        case 2:
        case 4:
        case 9:
        case 10:
            flag = 1;
            value = 0.05f;
            break;
        case 1:
        case 3:
        case 6:
        case 8:
            value = 0.08f;
            break;
        case 5:
        case 7:
            value = 0.09f;
            break;
        default:
            value = 0.08f;
            break;
        }
        Vec3Sub(&span, &target.mUnknown0, &target.mUnknown12);
        BallRecordBounce(pBall);
        BallDeflect(pBall, &span, &dir, pContact, 1, value);
        if (BallStateGet(pBall, 0) == 4 && flag && p->mpState->mId == 28) {
            BallKickUp(pBall, 1);
            if (ScrmGetSnapOffense() == p->mIdBytes[2]) {
                Record_800B15FC *pRecord = GameEventNewRecord();

                PlyrRefSetPlayer(p, &pRecord->mUnknown0);
                pRecord->mUnknownC = p->mMotion.mPos.mX;
                pRecord->mUnknown10 = p->mMotion.mPos.mY;
                pRecord->mUnknown14 = 36;
                GameEventCommit();
            }
        }
        if (BallStateGet(pBall, 0) == 4) {
            int id = p->mpState->mId;

            if (id != 28 && id != 58 && id != 5) {
                PlyrContactSendKnock(p);
            }
        }
    }
}
