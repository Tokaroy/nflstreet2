/* The loose-ball player state, run through the state handler table. When
   the ball has no carrier every player is told to go after it; each one
   steers to where the ball will be, picks a recovery animation from the
   loose-ball animation table that reaches the ball from where he stands,
   may engage a nearby player on the way, and once someone holds the ball
   sends the message that moves him to the right next state. */

#include "game/StyleTracker.h"
#include "engine/animchan.h"
#include "game/Block_801BE60C.h"
#include "game/Input_800B6D34.h"
#include "game/Message_800F01CC.h"
#include "game/Object_80039F5C.h"
#include "game/ScrmPlayResult.h"
#include "game/Ball.h"
#include "game/PlyrStateQueueFind.h"
#include <string.h>
#include "game/ScrmGetTeamPlayerCount.h"
#include "game/Vec3Magnitude.h"
#include "game/Vec2Distance.h"
#include "game/Vec2Add.h"
#include "game/SyncRandGetRange.h"
#include <math.h>
#include "game/AnimStCalls.h"
#include "game/PlyrCtrlGetTeamPad.h"
#include "game/AnimChanStartAnim.h"
#include "game/Table_80089904.h"
#include "engine/AnimStateAnimList.h"

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

/* Player block at +336 in the loose-ball state. */
struct LooseBallBlock_t {
    Vector_80039F5C mUnknown0;
    Vector_80039F5C mUnknown12;
    float mUnknown24;
    int mUnknown28;
    float mUnknown32;
    int mUnknown36;
    unsigned short mUnknown40;
    unsigned char mUnknown42;
    unsigned char mUnknown43;
    signed char mUnknown44;
    signed char mUnknown45;
    char mUnknown46[2];
    char mUnknown48[12];
};

extern "C" {
static int _LooseBall_aiTrimKeys[4] = {74, 160, 159, 157};
static float _LooseBall_fEngageAngle = 90.0f;
static float _LooseBall_fEngageRange = 3.0f;
static float _LooseBall_fEngageMinDist = 1.0f;
static int _LooseBall_iPriorityBase = 150;
static int _LooseBall_iPriorityFacing = 15;
static float _LooseBall_fPriorityPerDist = 10.0f;
static float _LooseBall_fPriorityPerRating = 0.16f;
static int _LooseBall_iPriorityRandom = 10;
static float _LooseBall_fLeadScale = 4.0f;
static float _LooseBall_fThreatRange = 2.0f;
static float _LooseBall_fThreatAngle = 15.0f;
static AnimStateAnimList_t _LooseBall_AnimTable;
extern float gPlyrMoveFwdSpeed;
int PlyrRollContestedCatch(Object_80039F5C *p);
float Vec3Distance(Vector_80039F5C *pA, Vector_80039F5C *pB);
int CatchFindAnim(Object_80039F5C *p, Ball_t *pBall, int a, int mode, void *pBlock, int b, int c, int d, int e,
                float f);
int CatchStartAnim(Object_80039F5C *p, int a, unsigned char index);
Object_80039F5C *AssignFindNearestPlayer(Object_80039F5C *p, int team, unsigned char a, unsigned char count, float *pOut, int b);
void BallSolveFallToHeight(Ball_t *pBall, float height, float *pTime, Vector_80039F5C *pLanding);
int CharSkelGetJointByName(void *p, const char *pName);
int BallStateCheckPlayerHit(Ball_t *pBall, void *pData, int value);
void Vec2Sub(void *pOut, void *pA, void *pB);
void Vec3Scale(Vector_80039F5C *pOut, Vector_80039F5C *pV, float scale);
void Vec3Add(Vector_80039F5C *pOut, Vector_80039F5C *pA, Vector_80039F5C *pB);
int MathArcTan2(float y, float x);
int MathAngleDiff(int a, int b);
void CatchResetSearch(void *p);
int PlyrCtrlDefenseInput(Object_80039F5C *p);
void PlyrStateQueuePush(int a, State_80039F5C *pState, Message_800F01CC *pMessage, Object_80039F5C *p);
void Vec2Rotate(void *pOut, void *pIn, int angle);
void Vec3ScaleAcc(void *pOut, void *pV, float scale);
int DefCoverIsBallInView(Object_80039F5C *p, int angle);
void PlyrFindNearest(void *pPos, float *pExtra, int team);
void PlyrSetPendingMsg(Object_80039F5C *p, Message_800F01CC *pMessage, int value);
int ScrmGetSnapDefense(void);
void AssignEngageEnd(Object_80039F5C *p);
void AssignEngageSetMode(Object_80039F5C *p, int a);
int PlyrTryQueueMsg62(Object_80039F5C *p, int a, short b);
int BallStateGet(Ball_t *pBall, int *pOut);
int MiniGameGetType(void);
int ScrmGetOffenseTeam(void);
int ScrmIsNotReplay(void);
int AnimStStartState(void *a, void *b, void *c, unsigned short d, float f, void *e);
float ScrmGetSidelineX(void);
float ScrmGetEndLineY(void);
float ScrmGetDistanceToBounds(FieldPoint_t *pPos);
Object_80039F5C *AssignFindNearestInCone(Object_80039F5C *p, int team, unsigned char a, unsigned char count, int angle, float *pOut, int b);
int fn_8011EAC0(Object_80039F5C *p, Object_80039F5C *pOther);
int AssignEngageIsFree(Object_80039F5C *p);
void AssignEngageRelease(Object_80039F5C *p);
int LooseBallStartAnim(Object_80039F5C *p, int a, int b, int c);
int LooseBallGetEdge(Ball_t *pBall);
int LooseBallFindAnim(Object_80039F5C *p, LooseBallBlock_t *pState, Ball_t *pBall, int a, int b);
}

extern "C" int LooseBallTryEngage(Object_80039F5C *p, Ball_t *pBall) {
    int result = 0;
    Vector_80039F5C pos;
    FieldPoint_t delta;
    float distance;
    BallGetPosition(pBall, &pos);
    Vec2Sub(&delta, &pos, &p->mMotion.mPos);
    if (Vec2Magnitude(&delta) > _LooseBall_fEngageMinDist) {
        Object_80039F5C *pOther = AssignFindNearestInCone(p, p->mIdBytes[2] ^ 1, 0, ScrmGetTeamPlayerCount(p->mIdBytes[2] ^ 1),
                                              (int)(_LooseBall_fEngageAngle * 46603.37890625f), &distance, 1);
        if (pOther && distance < _LooseBall_fEngageRange)
            result = fn_8011EAC0(p, pOther);
        if (!MiniGameGetType() && !result) {
            pOther = AssignFindNearestInCone(p, p->mIdBytes[2], 0, ScrmGetTeamPlayerCount(p->mIdBytes[2]),
                                 (int)(_LooseBall_fEngageAngle * 46603.37890625f), &distance, 1);
            if (pOther && distance < _LooseBall_fEngageRange)
                result = fn_8011EAC0(p, pOther);
        }
    }
    return result;
}

extern "C" int LooseBallCanQueueMessage(Object_80039F5C *p) {
    if (p->mpState->mId != 28)
        return 1;
    return 0;
}

extern "C" void LooseBallPredictPos(Vector_80039F5C *pOut, Ball_t *pBall, float scale) {
    Vector_80039F5C step;
    Vector_80039F5C velocity;
    BallGetPosition(pBall, pOut);
    BallGetVelocity(pBall, &velocity);
    Vec3Scale(&step, &velocity, scale);
    Vec3Add(pOut, pOut, &step);
}

extern "C" int LooseBallStartAnim(Object_80039F5C *p, int a, int b, int c) {
    int result = 0xFFFF;
    if (AssignEngageIsFree(p)) {
        AssignEngageRelease(p);
        p->mUnknown1008.mUnknown0 = a;
        p->mUnknown1008.mUnknown1 = b;
        p->mUnknown1008.mUnknown2 = c;
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 48, 1.0f, p);
        result = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, 48, 0);
        p->mFlags &= ~4;
        p->mUnknown512.mUnknown14 = 0;
        if (((LooseBallBlock_t *)&p->mUnknown336)->mUnknown45 == 5)
            p->mFlags |= 8;
        p->mUnknown9[0] = 1;
    }
    return result;
}

extern "C" int LooseBallCanReach(Object_80039F5C *p, Ball_t *pBall) {
    return 1;
}

extern "C" int LooseBallGetEdge(Ball_t *pBall) {
    int result = 5;
    Vector_80039F5C pos;
    BallGetPosition(pBall, &pos);
    if (pos.mX > ScrmGetSidelineX() - 3.0f)
        result = 0;
    else if (pos.mX < 3.0f - ScrmGetSidelineX())
        result = 1;
    else if (pos.mY > ScrmGetEndLineY() - 3.0f)
        result = 2;
    else if (pos.mY < 3.0f - ScrmGetEndLineY())
        result = 3;
    return result;
}

extern "C" int LooseBallGetEdgeFacing(Ball_t *pBall, Object_80039F5C *p) {
    switch (LooseBallGetEdge(pBall)) {
    case 0:
        if (MathAngleDiff(p->mMotion.mFacing, 0xC00000) <= 0xFFFFF)
            return 7;
        if (MathAngleDiff(p->mMotion.mFacing, 0xA00000) <= 0xFFFFF)
            return 1;
        if (MathAngleDiff(p->mMotion.mFacing, 0x800000) <= 0xFFFFF)
            return 1;
        if (MathAngleDiff(p->mMotion.mFacing, 0x600000) <= 0xFFFFF)
            return 1;
        if (MathAngleDiff(p->mMotion.mFacing, 0x400000) <= 0xFFFFF)
            return 2;
        if (MathAngleDiff(p->mMotion.mFacing, 0x200000) <= 0xFFFFF)
            return 3;
        if (MathAngleDiff(p->mMotion.mFacing, 0) <= 0xFFFFF)
            return 4;
        return 6;
    case 1:
        if (MathAngleDiff(p->mMotion.mFacing, 0xC00000) <= 0xFFFFF)
            return 2;
        if (MathAngleDiff(p->mMotion.mFacing, 0xA00000) <= 0xFFFFF)
            return 3;
        if (MathAngleDiff(p->mMotion.mFacing, 0x800000) <= 0xFFFFF)
            return 5;
        if (MathAngleDiff(p->mMotion.mFacing, 0x600000) <= 0xFFFFF)
            return 6;
        if (MathAngleDiff(p->mMotion.mFacing, 0x400000) <= 0xFFFFF)
            return 7;
        if (MathAngleDiff(p->mMotion.mFacing, 0x200000) <= 0xFFFFF)
            return 1;
        if (MathAngleDiff(p->mMotion.mFacing, 0) <= 0xFFFFF)
            return 1;
        return 1;
    case 3:
        if (MathAngleDiff(p->mMotion.mFacing, 0xC00000) <= 0xFFFFF)
            return 4;
        if (MathAngleDiff(p->mMotion.mFacing, 0xA00000) <= 0xFFFFF)
            return 6;
        if (MathAngleDiff(p->mMotion.mFacing, 0x800000) <= 0xFFFFF)
            return 7;
        if (MathAngleDiff(p->mMotion.mFacing, 0x600000) <= 0xFFFFF)
            return 1;
        if (MathAngleDiff(p->mMotion.mFacing, 0x400000) <= 0xFFFFF)
            return 1;
        if (MathAngleDiff(p->mMotion.mFacing, 0x200000) <= 0xFFFFF)
            return 1;
        if (MathAngleDiff(p->mMotion.mFacing, 0) <= 0xFFFFF)
            return 2;
        return 3;
    case 2:
        if (MathAngleDiff(p->mMotion.mFacing, 0xC00000) <= 0xFFFFF)
            return 1;
        if (MathAngleDiff(p->mMotion.mFacing, 0xA00000) <= 0xFFFFF)
            return 1;
        if (MathAngleDiff(p->mMotion.mFacing, 0x800000) <= 0xFFFFF)
            return 2;
        if (MathAngleDiff(p->mMotion.mFacing, 0x600000) <= 0xFFFFF)
            return 3;
        if (MathAngleDiff(p->mMotion.mFacing, 0x400000) <= 0xFFFFF)
            return 4;
        if (MathAngleDiff(p->mMotion.mFacing, 0x200000) <= 0xFFFFF)
            return 6;
        if (MathAngleDiff(p->mMotion.mFacing, 0) <= 0xFFFFF)
            return 7;
        break;
    }
    return 1;
}

extern "C" int LooseBallFindAnim(Object_80039F5C *p, LooseBallBlock_t *state, Ball_t *pBall, int type, int force) {
    Vector_80039F5C target;
    Vector_80039F5C offset;
    Vector_80039F5C ballPos;
    Vector_80039F5C velocity;
    Ball_t *pCurrent = BallGet(state->mUnknown43);
    BallGetPosition(pCurrent, &ballPos);
    float dist = 0.0f;
    float best = 1000.0f;
    state->mUnknown44 = -1;
    if (!ScrmIsNotReplay() && (force || ballPos.mZ < 0.5f)) {
        BallGetVelocity(pCurrent, &velocity);
        if (!force && (Vec3Magnitude(&velocity) >= 100.0f || !LooseBallCanReach(p, pCurrent)))
            goto done;
        AnimFileGetStateAnimList(1, 48, (Table_80089904 *)&_LooseBall_AnimTable);
        for (signed char i = 0; i < _LooseBall_AnimTable.mCount; i++) {
            Info_80089904 *pInfo = (Info_80089904 *)_LooseBall_AnimTable.mEntries[i].mpUnknown4;
            if (type != pInfo->mType)
                continue;
            float time = pInfo->mUnknown32;
            state->mUnknown24 = time;
            LooseBallPredictPos(&target, pCurrent, time);
            if (type == 5) {
                if (LooseBallGetEdgeFacing(pCurrent, p) != pInfo->mUnknown6)
                    continue;
                float lane = ScrmGetDistanceToBounds((FieldPoint_t *)&target);
                float own = ScrmGetDistanceToBounds((FieldPoint_t *)&p->mMotion.mPos);
                int level = fabsf(lane - own) < 0.5f;
                switch (pInfo->mValue) {
                case 0:
                    if (!level)
                        continue;
                    break;
                case 1:
                    if (lane > own)
                        continue;
                    break;
                case 2:
                    if (lane < own)
                        continue;
                    break;
                default:
                    continue;
                }
            }
            if (Vec2Distance(&target, &p->mMotion.mPos) < 0.75f || Vec2Distance(&ballPos, &p->mMotion.mPos) < 0.75f)
                force = 1;
            offset.mX = pInfo->mUnknown8Float;
            offset.mY = pInfo->mUnknown12Float;
            offset.mZ = pInfo->mUnknown16Float;
            Vec2Rotate(&offset, &offset, p->mMotion.mFacing);
            Vec3Add(&offset, &offset, &p->mMotion.mPos);
            Vec3Sub(&offset, &target, &offset);
            dist = Vec2Magnitude(&offset);
            float reach = Vec2Magnitude(&pInfo->mUnknown8Float);
            reach = MIN(reach, 0.75f);
            if (type != 2 && type != 5)
                reach = MIN(reach * 2.0f, 0.75f);
            if (!force && dist >= reach)
                continue;
            float ratio = dist / reach;
            if (ratio >= best)
                continue;
            best = ratio;
            Vec3Scale(&state->mUnknown0, &offset, 0.75f / (state->mUnknown24 * dist));
            state->mUnknown12.mX = target.mX;
            state->mUnknown12.mY = target.mY;
            state->mUnknown12.mZ = target.mZ;
            Vec3ScaleAcc(&state->mUnknown12, &offset, 0.75f / dist - 1.0f);
            state->mUnknown0.mZ = 0.0f;
            state->mUnknown44 = i;
            state->mUnknown45 = type;
        }
    }
done:
    return state->mUnknown44 != -1;
}

extern "C" void LooseBallUserRecover(Object_80039F5C *p) {
    LooseBallBlock_t *state = (LooseBallBlock_t *)&p->mUnknown336;
    if (LooseBallFindAnim(p, state, BallGet(state->mUnknown43), 1, 1))
        state->mUnknown40 = LooseBallStartAnim(p, 0, 0, 0);
}

extern "C" int LooseBallCanChase(Object_80039F5C *p, LooseBallBlock_t *state) {
    int result = 1;
    int value;
    BallStateGet(BallGet(state->mUnknown43), &value);
    if (p->mIdBytes[2] != ScrmGetOffenseTeam() && !LooseBallCanReach(p, BallGet(state->mUnknown43)))
        result = 0;
    return result;
}

extern "C" void LooseBallSteer(Object_80039F5C *p, LooseBallBlock_t *state, Vector_80039F5C *pTarget) {
    Vector_80039F5C delta;
    delta.mX = CLAMP(pTarget->mX, -ScrmGetSidelineX(), ScrmGetSidelineX());
    delta.mY = CLAMP(pTarget->mY, -ScrmGetEndLineY(), ScrmGetEndLineY());
    delta.mZ = pTarget->mZ;
    Vec3Sub(&delta, &delta, &p->mMotion.mPos);
    float dist = Vec3Magnitude(&delta);
    state->mUnknown36 = MathArcTan2(delta.mY, delta.mX);
    if (LooseBallCanChase(p, state)) {
        state->mUnknown32 = 0.72f;
        if (dist < 3.0f) {
            if (dist < 0.75f) {
                state->mUnknown32 = 0.0f;
                p->mMotion.mUnknown28 = 0.0f;
            } else {
                state->mUnknown32 = state->mUnknown32 * (dist / 3.0f);
                state->mUnknown32 = state->mUnknown32 < 0.4f ? 0.4f : state->mUnknown32;
            }
        }
    } else {
        state->mUnknown32 = 0.4f;
        if (dist < 15.0f) {
            if (dist < 10.0f)
                state->mUnknown36 = (state->mUnknown36 + 0x800000) & 0xFFFFFF;
            else
                state->mUnknown32 = 0.0f;
        }
    }
}

extern "C" void LooseBallBroadcast(int id) {
    Message_800F01CC message;
    Vector_80039F5C pos;
    Vector_80039F5C delta;
    int owner;
    Object_80039F5C *pOther;
    if (ScrmIsNotReplay())
        return;
    Ball_t *pBall = BallGet(id);
    BallStateGet(pBall, &owner);
    if (BallGetLandingPoint(pBall, &pos))
        PlyrFindNearest(&pos, 0, ScrmGetSnapDefense());
    StyleTrackerRefreshUserPlayers();
    for (unsigned char team = 0; team <= 1; team++) {
        int count = ScrmGetActivePlayerCount(team);
        for (int i = 0; i < count; i++) {
            pOther = PlyrGet(team, (unsigned char)i);
            Vec3Sub(&delta, &pos, &pOther->mMotion.mPos);
            memset(&message, 0, 4);
            message.mId = 57;
            message.mUnknown1[0] = id;
            int value = DefCoverIsBallInView(pOther, 0x3C71C7) ? _LooseBall_iPriorityFacing : _LooseBall_iPriorityBase;
            value += (unsigned int)(Vec2Magnitude(&delta) * _LooseBall_fPriorityPerDist);
            value += (int)((255 - pOther->mRatings[0]) * _LooseBall_fPriorityPerRating);
            value += SyncRandGetRange(0, _LooseBall_iPriorityRandom);
            if ((pOther->mFlags & 0x400) || !MiniGameGetType())
                value = 0;
            switch (pOther->mpState->mId) {
            case 0:
            case 11:
            case 23:
            case 24:
            case 28:
            case 68:
            case 90:
                value = 0;
                break;
            }
            if (pOther->mQueue[0].mId != message.mId && (unsigned char)pOther->mUnknown3044[0] != message.mId) {
                if (LooseBallCanQueueMessage(pOther))
                    PlyrSetPendingMsg(pOther, &message, value);
                else
                    PlyrStateQueueInsertNext(0, pOther->mpState, &message, (Object_80039F5C *)&pOther);
            }
        }
    }
}

extern "C" int LooseBallEnter(Object_80039F5C *p) {
    LooseBallBlock_t *state = (LooseBallBlock_t *)&p->mUnknown336;
    state->mUnknown40 = 0xFFFF;
    state->mUnknown45 = -1;
    state->mUnknown42 = state->mUnknown28 = 0;
    state->mUnknown43 = p->mpState->mUnknown1;
    if (p->mIdBytes[3] == 1) {
        AssignEngageSetMode(p, 0);
        if (p->mIdBytes[2] == ScrmGetOffenseTeam()) {
            AssignEngageEnd(p);
        } else {
            Object_80039F5C *pOther = PlyrRefGetPlayer(&p->mUnknown1036);
            if (pOther)
                AssignEngageEnd(pOther);
        }
    }
    state->mUnknown44 = -1;
    CatchResetSearch(state->mUnknown48);
    return 0;
}

extern "C" int LooseBallExit(Object_80039F5C *p) {
    LooseBallBlock_t *state = (LooseBallBlock_t *)&p->mUnknown336;
    if (state->mUnknown40 != 0xFFFF) {
        state->mUnknown42 = 1;
        return 0;
    }
    p->mFlags &= ~8;
    return 1;
}

extern "C" int LooseBallUpdate(Object_80039F5C *p) {
    LooseBallBlock_t *state = (LooseBallBlock_t *)&p->mUnknown336;
    Vector_80039F5C target;
    Vector_80039F5C predicted;
    Vector_80039F5C ballPos;
    Vector_80039F5C delta;
    Message_800F01CC message;
    Vector_80039F5C velocity;
    Vector_80039F5C left;
    Vector_80039F5C right;
    int owner;
    float distance;
    int result = 0;
    int found = 0;
    PlyrTryQueueMsg62(p, 0, -1);
    Ball_t *pBall = BallGet(state->mUnknown43);
    int kind = BallStateGet(pBall, &owner);
    BallGetPosition(pBall, &ballPos);
    BallGetVelocity(pBall, &velocity);
    if (ballPos.mZ > 3.15f) {
        BallSolveFallToHeight(pBall, 2.65f, 0, &target);
        target.mZ = 2.65f;
    } else {
        BallSolveFallToHeight(pBall, 0.0f, 0, &ballPos);
        ballPos.mZ = 0.0f;
        distance = Vec3Distance(&ballPos, &p->mMotion.mPos);
        LooseBallPredictPos(&target, pBall, distance * _LooseBall_fLeadScale);
    }
    if (state->mUnknown40 != 0xFFFF) {
        if (AnimStGetCurrentState(p->mpUnknown792) != 48) {
            result = 1;
            goto done;
        }
        if (kind == 5) {
            if ((state->mUnknown24 -= 1.0f) > 0.0f) {
                LooseBallPredictPos(&predicted, pBall, state->mUnknown24);
                Vec3Sub(&delta, &predicted, &state->mUnknown12);
                distance = Vec2Magnitude(&delta);
                if (distance > 0.05f) {
                    Vec3ScaleAcc(&state->mUnknown0, &delta, 0.05f / (state->mUnknown24 * distance));
                    Vec3ScaleAcc(&state->mUnknown12, &delta, 0.05f / distance);
                } else {
                    Vec3ScaleAcc(&state->mUnknown0, &delta, 1.0f / state->mUnknown24);
                    state->mUnknown12.mX = predicted.mX;
                    state->mUnknown12.mY = predicted.mY;
                    state->mUnknown12.mZ = predicted.mZ;
                }
                state->mUnknown0.mZ = 0.0f;
                Vec3Add(&p->mMotion.mPos, &p->mMotion.mPos, &state->mUnknown0);
            } else if (!ScrmIsNotReplay()) {
                PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "LFOOTBALL"), &left, 0);
                PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "RFOOTBALL"), &right, 0);
                float reach = (p->mFlags & 0x400) ? 0.4f : 0.15f;
                if (Vec3Distance(&target, &right) < reach || Vec3Distance(&target, &left) < reach)
                    BallStateCheckPlayerHit(pBall, p, 4);
            }
        }
        switch (p->mUnknown9[0]) {
        default:
            state->mUnknown40 = 0xFFFF;
            if (kind == 5 && LooseBallFindAnim(p, state, pBall, 3, 0))
                state->mUnknown40 = LooseBallStartAnim(p, 0, 0, 0);
            if (state->mUnknown40 == 0xFFFF) {
                memset(&message, 0, 4);
                message.mId = 11;
                message.mUnknown1[0] = p->mUnknown9[0];
                PlyrStateQueuePush(0, p->mpState, &message, p);
            }
            break;
        case 1:
            if (p->mFlags & 4) {
                p->mFlags &= ~4;
                state->mUnknown40 = 0xFFFF;
                state->mUnknown28 = 0;
            }
            break;
        case 8:
            break;
        }
        if (ScrmIsNotReplay() && p->mIdBytes[3] == 1 && (p->mFlags & 0x1000)) {
            p->mFlags &= ~0x1000;
            Ball_t *pHeld = BallFindHeldBy(p);
            if (pHeld)
                BallReleaseStill(pHeld, 5, 0);
        }
        goto done;
    }
    if (p->mFlags & 0x800) {
        if (p->mUnknown9[0] != 1 && p->mUnknown9[0] != 8) {
            memset(&message, 0, 4);
            message.mId = 11;
            message.mUnknown1[0] = p->mUnknown9[0];
            PlyrStateQueuePush(0, p->mpState, &message, p);
        }
        result = 0;
        goto done;
    }
    if (state->mUnknown42 == 0) {
        if (kind == 4 || kind == 5) {
            if (!ScrmIsNotReplay() && velocity.mZ < 0.0f) {
                int handle = CatchFindAnim(p, pBall, 0, 3, state->mUnknown48, 1, 0, 0, PlyrRollContestedCatch(p), 120.0f);
                if (handle != 0x1FFFFFFF && CatchStartAnim(p, handle, BallGetIndex(pBall)) == 1) {
                    result = 0;
                    goto done;
                }
            }
            if (--state->mUnknown28 <= 0 || (p->mFlags & 0x400)) {
                state->mUnknown28 = (255 - p->mRatings[0]) / 12;
                int type = 2;
                if (LooseBallGetEdge(pBall) != 5)
                    type = 5;
                int team = p->mIdBytes[2] ^ 1;
                Object_80039F5C *pOther = AssignFindNearestPlayer(p, team, 0, ScrmGetTeamPlayerCount(team), &distance, 0);
                if (pOther) {
                    FieldPoint_t offset;
                    Vec2Sub(&offset, &ballPos, &pOther->mMotion.mPos);
                    int angle = MathArcTan2(offset.mY, offset.mX);
                    if (pOther->mMotion.mUnknown28 != 0.0f && distance < _LooseBall_fThreatRange &&
                        MathAngleDiff(angle, pOther->mMotion.mUnknown32) < (int)(_LooseBall_fThreatAngle * 46603.37890625f) &&
                        !(p->mFlags & 0x4000))
                        type = 1;
                }
                LooseBallSteer(p, state, &target);
                if (LooseBallFindAnim(p, state, pBall, type, 0))
                    state->mUnknown40 = LooseBallStartAnim(p, 0, 0, 0);
                else if ((MiniGameGetType() || !(p->mFlags & 0x400)) && LooseBallTryEngage(p, pBall)) {
                    result = 0;
                    goto done;
                }
            } else if ((MiniGameGetType() || !(p->mFlags & 0x400)) && LooseBallTryEngage(p, pBall)) {
                result = 0;
                goto done;
            }
            int *pAnimation = _LooseBall_aiTrimKeys;
            for (unsigned int i = 0; i <= 3; pAnimation++, i++) {
                if (AnimStGetCurrentState(p->mpUnknown792) == *pAnimation) {
                    found = 1;
                    break;
                }
            }
            if (state->mUnknown40 == 0xFFFF && (!(p->mFlags & 0x4000) || (((p->mFlags >> 14) & 1) && !found)) &&
                (MiniGameGetType() || p->mUnknown8 == 0xFF)) {
                p->mUnknown512.mUnknown14 = 1;
                p->mUnknown512.mUnknown8 = state->mUnknown36;
                p->mUnknown512.mUnknown4 = state->mUnknown36;
                p->mUnknown512.mUnknown0 = state->mUnknown32;
            }
            goto done;
        }
        if (pBall == BallGetCurrent()) {
            Object_80039F5C *pHolder = BallGetHolder(pBall);
            if (pHolder) {
                if (pHolder != p) {
                    if (MiniGameGetType()) {
                    if (pHolder->mIdBytes[2] == p->mIdBytes[2]) {
                        memset(&message, 0, 4);
                        message.mId = 33;
                        PlyrStateQueueSet(0, p->mpState, &message, p);
                    } else {
                        memset(&message, 0, 4);
                        message.mId = 2;
                        PlyrStateQueueSet(0, p->mpState, &message, p);
                    }
                    } else {
                        memset(&message, 0, 4);
                        message.mId = 97;
                        PlyrStateQueueSet(0, p->mpState, &message, p);
                    }
                } else {
                    memset(&message, 0, 4);
                    message.mId = 1;
                    PlyrStateQueueSet(0, p->mpState, &message, p);
                }
            } else if (MiniGameGetType()) {
                memset(&message, 0, 4);
                message.mId = 2;
                PlyrStateQueueSet(0, p->mpState, &message, p);
            } else {
                memset(&message, 0, 4);
                message.mId = 97;
                PlyrStateQueueSet(0, p->mpState, &message, p);
            }
        }
    }
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
    p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
    result = 1;
done:
    return result;
}

extern "C" int LooseBallIsIdleOrKind2(Object_80039F5C *p) {
    LooseBallBlock_t *state = (LooseBallBlock_t *)&p->mUnknown336;
    int result = 1;
    if (state->mUnknown40 != 0xFFFF)
        result = state->mUnknown45 == 2;
    return result;
}

extern "C" int LooseBallAnimEvent(Table_80089904 *table, unsigned short key, void *record, void *entries,
                            Object_80039F5C *p, int phase) {
    if (phase == 0) {
        LooseBallBlock_t *state = (LooseBallBlock_t *)&p->mUnknown336;
        AnimChanStartAnim(record, entries, table->mEntries[state->mUnknown44].mUnknown0,
                    table->mEntries[state->mUnknown44].mUnknown2, key, p, 1.0f);
    }
    return 0;
}

extern "C" int LooseBallInput(Object_80039F5C *p) {
    if (((LooseBallBlock_t *)&p->mUnknown336)->mUnknown40 != 0xFFFF)
        return 0;
    Input_800B6D34 input;
    PlyrCtrlReadInput(p, &input);
    if (input.mBytes92[0] & 1) {
        LooseBallUserRecover(p);
        return 0;
    }
    int value;
    BallStateGet(BallGetCurrent(), &value);
    return PlyrCtrlDefenseInput(p);
}

extern "C" int LooseBallIsIdle(Object_80039F5C *p) {
    return ((LooseBallBlock_t *)&p->mUnknown336)->mUnknown40 == 0xFFFF;
}
