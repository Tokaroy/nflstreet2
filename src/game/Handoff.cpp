/* Player states run through the state handler table. The turn-to-play
   state plays a turning animation towards the ball, the ball carrier or the
   player's huddle spot. The handoff state lets the ball carrier give the
   ball to a teammate next to him, with a paired two-player animation when
   one fits. The huddle states walk every player to his spot on a ring
   around the huddle point and hold the first player of the formation
   there. */

#include "engine/animchan.h"
#include "game/PlyrContactCommand.h"
#include "game/AnimStStateData.h"
#include "game/PlyrCtrlInput.h"
#include "game/PlyrStateMsg.h"
#include "game/PlyrInfo.h"
#include "game/ScrmPlayResult.h"
#include "game/PlyrContactQuery.h"
#include "game/GameEventRecord.h"
#include "game/AudmonEvent.h"
#include "game/Ball.h"
#include "game/GamePlayGetMode.h"
#include "game/PlyrStateQueueFind.h"
#include <string.h>
#include "game/PlayBookDb.h"
#include "game/PlaySet.h"
#include "game/ScrmGetTeamPlayerCount.h"
#include "game/Vec3Magnitude.h"
#include "game/Vec2Distance.h"
#include "game/Vec2Add.h"
#include "game/SyncRandGetRange.h"
#include <math.h>
#include "game/AnimStCalls.h"
#include "game/PlyrCtrlGetTeamPad.h"
#include "game/AnimChanStartAnim.h"
#include "game/PlyrContactRecord.h"

/* Player block at +336 in the turn-to-play state. */
struct TurnToPlayBlock_t {
    int mUnknown0;
    unsigned char mUnknown4;
};

/* Player block at +336 in the handoff state. */
struct HandoffBlock_t {
    int mUnknown0;
    unsigned short mUnknown4;
    unsigned char mUnknown6;
    unsigned char mUnknown7;
    unsigned int mUnknown8;
};

/* Player block at +336 in the huddle states. */
struct HuddleBlock_t {
    short mUnknown0;
    unsigned char mUnknown2;
    char mUnknown3[5];
    FieldPoint_t mUnknown8;
    int mUnknown16;
    char mUnknown20[4];
    float mUnknown24;
    char mUnknown28[20];
    unsigned char mUnknown48;
    unsigned char mUnknown49;
    unsigned char mUnknown50;
    char mUnknown51[1];
    int mUnknown52;
};

extern "C" {
static float _Handoff_fTurnCloseRange = 5.0f;
static unsigned char _Handoff_auTurnDirections[8] = {1, 2, 3, 4, 9, 5, 6, 7};
// FAKEMATCH: the target has this int (300) in the file's .sdata (0x803EADF0) but no code reads or writes it
static int _Handoff_iUnusedValue = 300;
static unsigned char _Handoff_auHuddleSlots[8] = {0, 1, 2, 3, 4, 5, 6, 0};
static float _Handoff_fHuddleWalkSpeed = 0.3f;
extern float gPlyrMoveFwdSpeed;
void Vec2Sub(void *pOut, void *pA, void *pB);
int MathArcTan2(float y, float x);
int MathAngleDiff(int a, int b);
void PlyrRefSetPlayer(PlyrInfo_t *p, int *pRef);
PlyrInfo_t *PlyrCtrlGetPadPlayer(int index);
void PlyrCtrlSwapTo(PlyrInfo_t *p, PlyrInfo_t *pOther);
int PlyrCtrlNonCarrierSwitchInput(PlyrInfo_t *p);
void PlyrStateQueuePush(int a, PlyrStateQueueEntry_t *pState, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
void PlyrStateQueueReplaceHead(int a, PlyrStateQueueEntry_t *pState, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
void AssignSetPostPlayCarrier(PlyrInfo_t *p);
void Vec2Rotate(void *pOut, void *pIn, int angle);
void PlyrBallHandSet(PlyrInfo_t *p, int a);
int AssignPlayInfoGetSpotIndex(void);
float AssignPlayInfoGetSpotX(void);
int PlyrContactQueryPairRecords(PlyrContactQuery_t *pQuery, PlyrContactRecord_t *pA, PlyrContactRecord_t *pB);
void PlyrContactApplyRecord(PlyrInfo_t *p, PlyrContactRecord_t *pRecord);
void PlyrCollideAddExempt(PlyrInfo_t *p, PlyrInfo_t *pOther);
void Vec2FromAngle(FieldPoint_t *pOut, int angle, float length);
void AssignEngageStart(PlyrInfo_t *p, PlyrInfo_t *pOther, int a, int b);
void AssignEngageSetMode(PlyrInfo_t *p, int a);
int PlyrTryQueueMsg62(PlyrInfo_t *p, int a, short b);
int MiniGameGetType(void);
void PlyrCollideRemoveExempt(PlyrInfo_t *p, PlyrInfo_t *pOther);
int ScrmGetOffenseTeam(void);
int ScrmGetDefenseTeam(void);
int AnimStStartState(void *a, void *b, void *c, unsigned short d, float f, void *e);
float SyncRandGetFloat(int stream);
void PlyrResetAnimKeys(PlyrInfo_t *p);
void TurnToPlayStartAnim(PlyrInfo_t *p, int a, int b);
float ScrmGetDistanceToBounds(FieldPoint_t *pPos);
int PlayResultGetSummaryKind(void);
int ScrmGetSnapOffense(void);
int ScrmIsNotReplay(void);
int BallStateGet(Ball_t *pBall, int *pOut);
int AnimChanIsMirrored(AnimChannel_t *entry);
void AnimChanSetMirrored(AnimChannel_t *entry, int value);
void HuddleSetSpot(HuddleBlock_t *pState, PlyrInfo_t *p, FieldPoint_t *pPoint, int value);
void HuddleArrive(PlyrInfo_t *p, HuddleBlock_t *pState);
float MathCos(int angle);
void PlayerActionAnimSteerPassReady(PlyrInfo_t *p, int angle, float value);
int PassIconsAreShown(void);
int AssignIsPlayType2(void);
void DefReactOnOffenseMove(int a, void *pA, void *pB);
void HandoffCamStart(PlyrInfo_t *p, PlyrInfo_t *pOther);
int PlayerActionRunCrossesLine(PlyrInfo_t *p, Vec3_t *pTarget);
int PlyrGotoPointUpdate(PlyrInfo_t *p);
int PlyrTurnAnimFindArrive(PlyrInfo_t *p, int *pOut, FieldPoint_t point, int angle, int a);
int PlyrTurnAnimFindStart(PlyrInfo_t *p, int *pOut, FieldPoint_t point, int angle, int a);
void PlyrTurnAnimBegin(PlyrInfo_t *p, int value, FieldPoint_t point, int angle, int a);
void HuddleGetSpot(FieldPoint_t *pOut, int *pFacing, PlyrInfo_t *p, int value);
int HuddleMoveUpdate(PlyrInfo_t *p);
int PlayerActionAnimIsPassReady(PlyrInfo_t *p);
FieldPoint_t ScrmGetMarkerSpot(void);
float ScrmGetGoalLineY(void);
void PlyrMoveToPointStart(HuddleBlock_t *pState, PlyrInfo_t *p, FieldPoint_t *pPoint, int value, float scale);
int AssignIsPlayType11To18(void);
PlayBookFormation_t *PlayBookGetFormation(int team);
FieldPoint_t ScrmGetBallSpot(void);
}

extern "C" int TurnToPlayPickVariant(PlyrInfo_t *p) {
    if (ScrmGetDistanceToBounds((FieldPoint_t *)&p->mMotion.mPos) < _Handoff_fTurnCloseRange)
        return 5;
    int mode = PlayResultGetSummaryKind();
    if (p->mIdBytes[2] == ScrmGetSnapOffense()) {
        switch (mode) {
        case 0:
        case 1:
        case 3:
        case 13:
            return 2;
        case 2:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 14:
        case 15:
        case 16:
        case 17:
            return 3;
        }
    } else {
        switch (mode) {
        case 7:
        case 8:
        case 9:
        case 10:
        case 16:
            return 4;
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 11:
        case 12:
        case 13:
        case 14:
        case 15:
        case 17:
            return 3;
        }
    }
    return 3;
}

extern "C" int TurnToPlayPickAnim(PlyrInfo_t *p, int value) {
    return ScrmIsNotReplay() == 0 ? 208 : 209;
}

extern "C" unsigned char TurnToPlayPickDirection(PlyrInfo_t *p) {
    FieldPoint_t delta;
    int angle;
    Vec3_t pos;
    int sector;
    PlyrInfo_t *pCarrier;
    if (ScrmIsNotReplay()) {
        HuddleGetSpot(&delta, &angle, p, 0);
        Vec2Sub(&delta, &delta, &p->mMotion.mPos);
        angle = (MathArcTan2(delta.mY, delta.mX) - p->mMotion.mFacing) & 0xFFFFFF;
        sector = ((angle + 0x100000) >> 21) & 7;
    } else if (p->mIdBytes[2] == ScrmGetDefenseTeam() || p->mpState[1].mId == 33 || p->mpState[1].mId == 31) {
        pCarrier = BallGetCurrentHolder();
        if (!pCarrier)
            goto ball;
        Vec2FromAngle(&delta, pCarrier->mMotion.mUnknown32, pCarrier->mMotion.mUnknown28 * 15.0f);
        Vec2Add(&delta, &delta, &pCarrier->mMotion.mPos);
        Vec2Sub(&delta, &delta, &p->mMotion.mPos);
        angle = (MathArcTan2(delta.mY, delta.mX) - p->mMotion.mFacing) & 0xFFFFFF;
        sector = ((angle + 0x100000) >> 21) & 7;
    } else if (BallStateGet(BallGetCurrent(), 0) != 5) {
        goto facing;
    } else {
    ball:
        BallGetPosition(BallGetCurrent(), &pos);
        Vec2Sub(&delta, &pos, &p->mMotion.mPos);
        angle = (MathArcTan2(delta.mY, delta.mX) - p->mMotion.mFacing) & 0xFFFFFF;
        sector = ((angle + 0x100000) >> 21) & 7;
    }
    goto lookup;
facing:
    if (!MiniGameGetType())
        angle = (MathArcTan2(p->mMotion.mPos.mY, p->mMotion.mPos.mX) + 0x800000) & 0xFFFFFF;
    else
        angle = (0x400000 - p->mMotion.mFacing) & 0xFFFFFF;
    sector = ((angle + 0x100000) >> 21) & 7;
lookup:
    return _Handoff_auTurnDirections[sector];
}

extern "C" void TurnToPlayStartAnim(PlyrInfo_t *p, int kind, int flag) {
    int mirror = 0;
    int alternate = 0;
    PlyrResetAnimKeys(p);
    p->mUnknown512.mUnknown14 = mirror;
    if (AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, AnimStGetCurrentState(p->mpUnknown792))) {
        if (AnimStGetCurrentState(p->mpUnknown792) == 192) {
            mirror = p->mUnknown776 == 1;
        } else {
            AnimChannel_t *pEntries = p->mpUnknown800;
            mirror = AnimChanIsMirrored(&pEntries[AnimChanGetStateChannelByIndex(p->mpUnknown796, pEntries, AnimStGetCurrentState(p->mpUnknown792), 0)]);
        }
    }
    if (kind == 3)
        p->mUnknown1008.mUnknown1 = 3;
    else
        p->mUnknown1008.mUnknown1 = 2;
    int animation = TurnToPlayPickAnim(p, kind);
    if (animation == 209) {
        p->mUnknown1008.mUnknown2 = TurnToPlayPickVariant(p);
        if (p->mUnknown1008.mUnknown2 == 5) {
            alternate = 1;
            if (!flag && BallGetCurrentHolder() == p)
                flag = 1;
        }
    }
    if (animation == 208 || alternate) {
        int direction = TurnToPlayPickDirection(p);
        if (mirror) {
            switch (direction) {
            case 7:
                direction = 2;
                break;
            case 2:
                direction = 7;
                break;
            case 6:
                direction = 3;
                break;
            case 5:
                direction = 4;
                break;
            case 4:
                direction = 5;
                break;
            case 3:
                direction = 6;
                break;
            }
        }
        if (alternate)
            p->mUnknown1011 = direction;
        else
            p->mUnknown1008.mUnknown2 = direction;
    }
    if (p == BallGetCurrentHolder() && !flag)
        p->mUnknown1008.mUnknown0 = 1;
    else
        p->mUnknown1008.mUnknown0 = 2;
    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, animation, 1.0f, p);
    if (AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, animation)) {
        AnimChannel_t *pEntries = p->mpUnknown800;
        int index = AnimChanGetStateChannelByIndex(p->mpUnknown796, pEntries, animation, 0);
        if (mirror) {
            AnimChannel_t *pEntry = &pEntries[index];
            AnimChanSetMirrored(pEntry, AnimChanIsMirrored(pEntry) == 0);
        }
    }
    p->mUnknown9[0] = 1;
    if (flag)
        p->mFlags |= 0x1000;
}

extern "C" int TurnToPlayEnter(PlyrInfo_t *p) {
    TurnToPlayBlock_t *state = (TurnToPlayBlock_t *)&p->mUnknown336;
    int flag = p->mpState->mUnknown1 == 4 || p->mpState->mUnknown1 == 5;
    if (BallGetCurrentHolder() == p)
        AssignSetPostPlayCarrier(p);
    if (GamePlayGetMode() == 4) {
        state->mUnknown0 = p->mpState->mUnknown2;
        state->mUnknown4 = 1;
    } else {
        state->mUnknown0 = p->mpState->mUnknown2;
        state->mUnknown4 = 1;
    }
    if (p->mIdBytes[3] == 1)
        p->mFlags &= ~0x1000;
    TurnToPlayStartAnim(p, p->mpState->mUnknown1, flag);
    p->mUnknown772 = 1.0f;
    return 0;
}

extern "C" int TurnToPlayUpdate(PlyrInfo_t *p) {
    int result = 0;
    if (p->mUnknown336 != 0) {
        p->mUnknown336--;
        return 0;
    }
    PlyrTryQueueMsg62(p, 0, 0);
    if (p->mIdBytes[3] == 1 && (p->mFlags & 0x1000)) {
        p->mFlags &= ~0x1000;
        Ball_t *pBall = BallFindHeldBy(p);
        if (pBall && MiniGameGetType())
            BallReleaseStill(pBall, 5, 0);
    }
    int kind = p->mUnknown9[0];
    unsigned int flags = p->mFlags;
    if (kind == 8 || (flags & 4)) {
        p->mUnknown9[0] = 1;
        p->mUnknown512.mUnknown14 = 1;
        p->mFlags = flags & ~0x10804;
        p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
        p->mUnknown512.mUnknown4 = p->mMotion.mUnknown32;
        p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
        result = 1;
    } else if (kind != 1) {
        TurnToPlayStartAnim(p, kind, 0);
    }
    return result;
}

extern "C" int TurnToPlayExit() {
    return 0;
}

extern "C" int TurnToPlayNotify() {
    return 0;
}

extern "C" int TurnToPlayInput(PlyrInfo_t *p) {
    int mode = GamePlayGetMode();
    int index = PlyrCtrlGetTeamPad(p->mIdBytes[2]);
    if (p->mIdBytes[2] == ScrmGetDefenseTeam() || mode == 3
        || (mode == 2 && index != 255 && PlyrCtrlGetPadPlayer(index) != p))
        return PlyrCtrlNonCarrierSwitchInput(p);
    return 0;
}

extern "C" float HandoffPickSide(PlyrInfo_t *p, HandoffBlock_t *state) {
    float speed = 1.0f;
    if (BallFindHeldBy(p)) {
        PlyrInfo_t *pOther = PlyrRefGetPlayer(&state->mUnknown0);
        int sideFlag = 0;
        int wideFlag = 0;
        FieldPoint_t delta;
        Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        int angle = MathArcTan2(delta.mY, delta.mX);
        if (AssignIsPlayType11To18() && p->mUnknown2914 == 0) {
            float x = AssignPlayInfoGetSpotX();
            sideFlag = x > p->mMotion.mPos.mX;
            wideFlag = fabsf(x - p->mMotion.mPos.mX) < fabsf(x - pOther->mMotion.mPos.mX);
            wideFlag |= p->mMotion.mPos.mY - pOther->mMotion.mPos.mY > 5.0f;
            wideFlag |= (unsigned int)AssignPlayInfoGetSpotIndex() <= 3;
        } else {
            if (p->mUnknown2914 == 0)
                angle = (angle - 0x400000) & 0xFFFFFF;
            else
                angle = (angle - p->mMotion.mFacing) & 0xFFFFFF;
            if (angle > 0x800000)
                sideFlag = 1;
            if (angle > 0x600000 && angle < 0xA00000)
                wideFlag = 1;
        }
        state->mUnknown7 = sideFlag ? 6 : 3;
        switch (state->mUnknown6) {
        case 0:
            break;
        case 1:
            if (!sideFlag)
                speed = 1.6f;
            sideFlag = 1;
            wideFlag = 1;
            break;
        case 2:
            if (sideFlag == 1)
                speed = 1.6f;
            sideFlag = 0;
            wideFlag = 1;
            break;
        }
        switch (state->mUnknown8) {
        case 2:
        case 3:
        case 8:
        case 9:
            state->mUnknown7 = 6;
            sideFlag = 1;
            break;
        case 4:
        case 5:
        case 10:
        case 11:
            state->mUnknown7 = 3;
            sideFlag = 0;
            break;
        }
        if (sideFlag)
            state->mUnknown7 = wideFlag ? 5 : 6;
        else
            state->mUnknown7 = wideFlag ? 4 : 3;
    }
    return speed;
}

extern "C" int HandoffIsMirrored(PlyrInfo_t *p, HandoffBlock_t *state) {
    int result = 0;
    unsigned int kind = state->mUnknown8;
    if (kind == 1 || kind == 3 || kind == 5 || kind == 7 || kind == 9 || kind == 11) {
        if (kind >= 6 && kind <= 11)
            result = 1;
        if (!result) {
            int pending = PlyrStateQueueFind(0, &p->mpState[1], 26, 0xFFFF) != 0xFFFF;
            if (pending)
                result = 1;
        }
        if (!result && PlyrStateQueueFind(0, p->mpState, 18, 0xFFFF) != 0xFFFF) {
            if (p->mUnknown2913 == 1) {
                if (state->mUnknown7 == 3 || state->mUnknown7 == 4)
                    result = 1;
            } else if (state->mUnknown7 == 5 || state->mUnknown7 == 6) {
                result = 1;
            }
        }
    }
    return result;
}

extern "C" void HandoffStartAnim(PlyrInfo_t *p, HandoffBlock_t *state, unsigned int mode) {
    PlyrResetAnimKeys(p);
    unsigned int kind = state->mUnknown8;
    float speed = 1.0f;
    unsigned short animation;
    switch (kind) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 15:
        speed = HandoffPickSide(p, state);
        animation = 77;
        switch (mode) {
        case 1:
            p->mUnknown1008.mUnknown1 = 1;
            break;
        case 2:
            p->mUnknown1008.mUnknown1 = 2;
            break;
        case 3:
            if (kind == 2 || kind == 4 || kind == 0 || p->mpState[1].mId != 18)
                p->mUnknown1008.mUnknown1 = 3;
            else
                p->mUnknown1008.mUnknown1 = 4;
            break;
        }
        p->mUnknown1008.mUnknown0 = state->mUnknown7;
        if (state->mUnknown4 != 1) {
            if (state->mUnknown7 == 5)
                p->mUnknown1008.mUnknown0 = 6;
            else if (state->mUnknown7 == 4)
                p->mUnknown1008.mUnknown0 = 3;
        }
        switch (p->mUnknown2913) {
        case 0:
            p->mUnknown1008.mUnknown2 = 1;
            break;
        case 1:
            p->mUnknown1008.mUnknown2 = 2;
            break;
        }
        break;
    case 14:
        animation = 34;
        if (MiniGameGetType() == 3)
            p->mUnknown1008.mUnknown0 = 5;
        else if (MiniGameGetType() == 2)
            p->mUnknown1008.mUnknown0 = 6;
        else
            p->mUnknown1008.mUnknown0 = 1;
        break;
    default:
        animation = 77;
        break;
    }
    if (HandoffIsMirrored(p, state)) {
        if (state->mUnknown7 == 5 || state->mUnknown7 == 6)
            PlyrBallHandSet(p, 2);
        else
            PlyrBallHandSet(p, 1);
    } else {
        if (state->mUnknown7 == 5 || state->mUnknown7 == 6)
            PlyrBallHandSet(p, 1);
        else
            PlyrBallHandSet(p, 2);
    }
    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, animation, 1.0f, p);
    unsigned char count = AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, animation);
    for (unsigned char i = 0; i < count; i++)
        p->mpUnknown800[AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, animation, i)].mUnknown20 = (int)(speed * 16777216.0f);
}

extern "C" int HandoffTryPairAnim(PlyrInfo_t *p, PlyrInfo_t *pOther, HandoffBlock_t *state) {
    int angle = 0x155555;
    if (BallFindHeldBy(p) && pOther->mpState->mId == 27) {
        int id;
        float speed;
        if (state->mUnknown8 == 15) {
            FieldPoint_t delta;
            Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
            int heading = (MathArcTan2(delta.mY, delta.mX) - p->mMotion.mFacing) & 0xFFFFFF;
            speed = 0.9f;
            if (heading > 0x800000) {
                state->mUnknown6 = 6;
                id = 30;
            } else {
                state->mUnknown6 = 3;
                id = 31;
            }
        } else if (state->mUnknown8 == 6 || state->mUnknown8 == 8 || state->mUnknown8 == 10) {
            id = 202;
            speed = 1.5f;
            angle = 0x200000;
        } else if (state->mUnknown8 == 7 || state->mUnknown8 == 9 || state->mUnknown8 == 11) {
            id = 200;
            speed = 1.5f;
            angle = 0x200000;
        } else {
            switch (state->mUnknown7) {
            case 3:
            case 4:
                id = 30;
                break;
            case 5:
            case 6:
                id = 31;
                break;
            default:
                id = 30;
                break;
            }
            if (state->mUnknown8 == 12 || !p->mUnknown560.mFlags.mBytes[0])
                speed = 0.85f;
            else
                speed = 0.85f;
        }
        PlyrContactQuery_t query;
        PlyrContactRecord_t a;
        PlyrContactRecord_t b;
        PlyrContactQueryInit(&query);
        query.mUnknown52 = id;
        query.mUnknown36 = angle;
        query.mUnknown44 = speed;
        query.mpUnknown0 = p;
        query.mpUnknown4 = pOther;
        if (PlyrContactQueryPairRecords(&query, &a, &b)) {
            PlyrCollideAddExempt(p, pOther);
            PlyrCollideAddExempt(pOther, p);
            PlyrContactApplyRecord(p, &a);
            PlyrContactApplyRecord(pOther, &b);
            p->mUnknown512.mUnknown14 = 0;
            pOther->mUnknown512.mUnknown14 = 0;
            p->mFlags &= ~4;
            p->mFlags &= ~1;
            return 1;
        }
    }
    return 0;
}

extern "C" int HandoffSteer(PlyrInfo_t *p, PlyrInfo_t *pOther, HandoffBlock_t *state) {
    int result;
    Ball_t *pBall = BallFindHeldBy(p);
    if (pBall) {
        result = 2;
        float speed = 1.0f;
        float x = p->mMotion.mPos.mX;
        float otherX = pOther->mMotion.mPos.mX;
        float otherVelX = pOther->mMotion.mUnknown40;
        int adjust = 1;
        int id;
        int turn;
        Vec3_t ballPos;
        FieldPoint_t delta;
        BallGetPosition(pBall, &ballPos);
        Vec2Sub(&delta, &pOther->mMotion.mPos, &ballPos);
        int angle = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
        float distance = Vec2Magnitude(&delta);
        if (AssignIsPlayType11To18() && p->mUnknown2914 == 0) {
            id = p->mpState->mUnknown2;
            if (id == 0 || id == 2 || id == 4 || id == 6 || id == 8 || id == 10) {
                FieldPoint_t point;
                point.mX = AssignPlayInfoGetSpotX();
                point.mY = ScrmGetBallSpot().mY;
                Vec2Sub(&point, &point, &p->mMotion.mPos);
                int pointAngle = MathArcTan2(point.mY, point.mX) & 0xFFFFFF;
                if (state->mUnknown8 == 12) {
                    adjust = 0;
                    if (state->mUnknown7 == 6) {
                        angle -= 0x71C71;
                        if (p->mUnknown2913 == 1)
                            angle -= 0x71C71;
                    } else {
                        angle += 0x71C71;
                        if (p->mUnknown2913 == 0)
                            angle += 0x71C71;
                    }
                    angle &= 0xFFFFFF;
                }
                if (adjust) {
                    turn = MathAngleDiff(angle, pointAngle);
                    turn = (int)(turn * MathCos(turn / 2));
                    if (turn > 0x38E38) {
                        if (p->mMotion.mFacing - angle <= 0x38E37) {
                            if ((otherX <= x + 0.2f && otherVelX > 0.0f)
                                || (otherX >= x - 0.2f && otherVelX < 0.0f))
                                turn = (int)(turn * 0.33333334f);
                        }
                        if (((pointAngle - p->mMotion.mFacing) & 0xFFFFFF) <= 0x7FFFFF)
                            angle += turn;
                        else
                            angle -= turn;
                    }
                }
            }
        } else {
            speed = 0.75f;
        }
        angle &= 0xFFFFFF;
        float range;
        id = p->mpState->mUnknown2;
        if (id == 1 || id == 3 || id == 5 || state->mUnknown8 == 12)
            range = 1.5f;
        else if (state->mUnknown8 == 7)
            range = 1.25f;
        else
            range = 1.5f;
        if (distance < range) {
            turn = MathAngleDiff(pOther->mMotion.mFacing, p->mMotion.mFacing);
            if (turn > 0x400000) {
                float scale;
                switch (p->mpState->mUnknown2) {
                case 0:
                case 2:
                case 4:
                case 6:
                case 8:
                case 10:
                case 13:
                    scale = 1.0f - distance * 0.6666667f;
                    result = 3;
                    break;
                case 1:
                case 3:
                case 5:
                case 7:
                case 9:
                case 11:
                    scale = 1.0f - distance * 0.16666667f;
                    result = 3;
                    break;
                default:
                    scale = 0.0f;
                    break;
                }
                scale *= MathCos(turn - 0x400000);
                speed -= scale;
            }
            PlyrCollideAddExempt(p, pOther);
            PlyrCollideAddExempt(pOther, p);
        }
        if (speed < 0.0f)
            speed = 0.0f;
        unsigned int kind = state->mUnknown8;
        if (kind == 15 || kind == 12) {
            if (distance > 4.0f && kind == 12) {
                PlayerActionAnimSteerPassReady(p, angle, speed);
            } else {
                speed = distance * 0.25f;
                p->mUnknown512.mUnknown0 = speed;
                p->mUnknown512.mUnknown8 = angle;
                p->mUnknown512.mUnknown4 = angle;
                p->mUnknown512.mUnknown14 = 1;
            }
        } else {
            p->mUnknown512.mUnknown0 = speed;
            p->mUnknown512.mUnknown4 = angle;
            p->mUnknown512.mUnknown8 = angle;
            p->mUnknown512.mUnknown14 = 4;
        }
    } else {
        result = 3;
    }
    return result;
}

static void _HandoffSteerClear(PlyrInfo_t *p, PlyrInfo_t *pOther, HandoffBlock_t *state) {
    if (p->mMotion.mPos.mY > pOther->mMotion.mPos.mY) {
        FieldPoint_t delta;
        Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        MathArcTan2(delta.mY, delta.mX);
        float distance = Vec2Magnitude(&delta);
        if (distance < 2.0f) {
            float speed = distance * 0.5f;
            int turn = (int)((1.0f - speed) * 0x355555);
            if (state->mUnknown6 == 6)
                turn = -turn;
            unsigned int kind = state->mUnknown8;
            if (kind == 15 || kind == 12) {
                if (distance > 4.0f && kind == 12) {
                    PlayerActionAnimSteerPassReady(p, (p->mMotion.mFacing + turn) & 0xFFFFFF, speed);
                } else {
                    int angle = (p->mMotion.mFacing + turn) & 0xFFFFFF;
                    p->mUnknown512.mUnknown0 = speed;
                    p->mUnknown512.mUnknown14 = 1;
                    p->mUnknown512.mUnknown4 = angle;
                    p->mUnknown512.mUnknown8 = angle;
                }
            } else {
                int angle = (p->mMotion.mFacing + turn) & 0xFFFFFF;
                p->mUnknown512.mUnknown0 = speed;
                p->mUnknown512.mUnknown14 = 4;
                p->mUnknown512.mUnknown4 = angle;
                p->mUnknown512.mUnknown8 = angle;
            }
        }
    } else {
        unsigned int kind = state->mUnknown8;
        if (kind == 3 || kind == 5 || kind == 1) {
            p->mUnknown512.mUnknown0 = 1.0f;
            p->mUnknown512.mUnknown14 = 4;
            p->mUnknown512.mUnknown4 = 0xC00000;
            p->mUnknown512.mUnknown8 = 0xC00000;
        }
    }
}

extern "C" void HandoffGiveBall(PlyrInfo_t *p, PlyrInfo_t *pOther, Ball_t *pBall, HandoffBlock_t *state) {
    if (pBall) {
        int mode = GamePlayGetMode();
        BallGiveToPlayer(pBall, pOther);
        BallSetTransferKind(pBall, 0);
        if (mode == 3) {
            switch (state->mUnknown8) {
            case 0:
            case 2:
            case 4:
            case 6:
            case 8:
            case 10:
            case 12:
            case 13:
            case 15: {
                GameEventRecord_t *pRecord = GameEventNewRecord();
                PlyrRefSetPlayer(pOther, &pRecord->mUnknown0);
                pRecord->mUnknownC = pOther->mMotion.mPos.mX;
                pRecord->mUnknown10 = pOther->mMotion.mPos.mY;
                pRecord->mUnknown14 = 8;
                GameEventCommit();
                AudmonEventPostId(30, &pOther->mMotion.mPos, pOther->mId, 1, 1, 0);
                break;
            }
            }
            PlyrCtrlSwapTo(p, pOther);
        }
    }
}

extern "C" int HandoffEnter(PlyrInfo_t *p) {
    HandoffBlock_t *state = (HandoffBlock_t *)&p->mUnknown336;
    state->mUnknown4 = 0;
    state->mUnknown8 = p->mpState->mUnknown2;
    state->mUnknown6 = p->mpState->mUnknown3[0];
    PlyrInfo_t *pOther = PlyrGet(p->mIdBytes[2], p->mpState->mUnknown1);
    PlyrRefSetPlayer(pOther, &state->mUnknown0);
    switch (state->mUnknown8) {
    case 12:
    case 13:
    case 15:
        BallSetCurrentTarget(pOther);
        if (p->mUnknown2914 != 0)
            state->mUnknown8 = 15;
        if (PlayerActionAnimIsPassReady(p)) {
            state->mUnknown8 = 12;
            if (p->mMotion.mPos.mY < pOther->mMotion.mPos.mY
                || ScrmGetBallSpot().mY - p->mMotion.mPos.mY > 3.0f)
                state->mUnknown8 = 13;
        }
        break;
    case 14:
        if (p->mpState[1].mId == 31) {
            AssignEngageStart(p, 0, 0, 1);
            AssignEngageSetMode(p, 1);
        } else if (p->mpState[1].mId == 33) {
            AssignEngageStart(p, 0, 0, 1);
            AssignEngageSetMode(p, 2);
        }
        break;
    }
    p->mUnknown512.mUnknown14 = 0;
    p->mFlags &= ~4;
    p->mFlags &= ~1;
    return 0;
}

extern "C" int HandoffUpdate(PlyrInfo_t *p) {
    int result = 0;
    HandoffBlock_t *state = (HandoffBlock_t *)&p->mUnknown336;
    PlyrInfo_t *pOther = PlyrRefGetPlayer(&state->mUnknown0);
    PlyrStateMsg_t message;
    if (state->mUnknown8 == 14 && !BallFindHeldBy(p))
        return 1;
    switch (state->mUnknown8) {
    case 0:
    case 2:
    case 4:
    case 12:
    case 13:
    case 15:
        if ((p->mUnknown560.mUnknown40 || pOther->mUnknown560.mUnknown40) && state->mUnknown4 != 3) {
            memset(&message, 0, 4);
            message.mId = 1;
            PlyrStateQueueSet(0, p->mpState, &message, p);
            return 0;
        }
        break;
    }
    if (PlyrStateQueueFind(0, pOther->mpState, 27, 0xFFFF) == 0xFFFF && state->mUnknown8 != 14 && state->mUnknown4 != 3) {
        memset(&message, 0, 4);
        message.mId = 1;
        PlyrStateQueueSet(0, p->mpState, &message, p);
        memset(&message, 0, 4);
        message.mId = 33;
        PlyrStateQueueSet(0, pOther->mpState, &message, p);
        return 0;
    }
    switch (state->mUnknown4) {
    case 0:
        if (BallFindHeldBy(p)) {
            if (state->mUnknown8 == 15 || state->mUnknown8 == 12) {
                state->mUnknown4 = 2;
                HandoffPickSide(p, state);
                break;
            }
            switch (state->mUnknown8) {
            case 14:
                state->mUnknown4 = 3;
                break;
            case 1:
            case 3:
            case 5: {
                int none = PlyrStateQueueFind(0, pOther->mpState, 27, 0xFFFF);
                if (none == 0xFFFF && PlyrStateQueueFind(0, pOther->mpState, 21, 0xFFFF) == none) {
                    if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) != 255 && !AssignIsPlayType11To18())
                        PassIconsAreShown();
                    memset(&message, 0, 4);
                    message.mId = 3;
                    message.mUnknown1[0] = 20;
                    message.mUnknown1[1] = 96;
                    message.mUnknown1[2] = 255;
                    PlyrStateQueueReplaceHead(0, p->mpState, &message, p);
                    return 0;
                }
                state->mUnknown4 = 1;
                break;
            }
            case 13:
                state->mUnknown4 = 2;
                HandoffPickSide(p, state);
                break;
            default:
                state->mUnknown4 = 1;
                break;
            }
            if (state->mUnknown4 == 1 && state->mUnknown6 == 3) {
                HandoffPickSide(p, state);
                state->mUnknown4 = 2;
            }
            HandoffStartAnim(p, state, state->mUnknown4);
            p->mFlags &= ~4;
        }
        break;
    case 1:
        if ((p->mFlags & 4) || state->mUnknown6 == 3) {
            p->mFlags &= ~4;
            state->mUnknown4 = 2;
            if (HandoffSteer(p, pOther, state) == 3)
                state->mUnknown4 = 3;
            HandoffStartAnim(p, state, state->mUnknown4);
        }
        break;
    case 2:
        if (HandoffTryPairAnim(p, pOther, state) == 1) {
            state->mUnknown4 = 3;
            BallSetCurrentTarget(0);
        } else if (HandoffSteer(p, pOther, state) == 3) {
            state->mUnknown4 = 3;
            HandoffStartAnim(p, state, 3);
        } else {
            FieldPoint_t delta;
            Vec2Sub(&delta, &p->mMotion.mPos, &pOther->mMotion.mPos);
            if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), pOther->mMotion.mUnknown32) > 0x400000
                && p->mMotion.mPos.mY < pOther->mMotion.mPos.mY) {
                switch (state->mUnknown8) {
                case 12:
                case 13:
                    if (pOther->mMotion.mPos.mY - p->mMotion.mPos.mY < 2.5f
                        && p->mMotion.mPos.mY < ScrmGetBallSpot().mY)
                        break;
                case 0:
                case 2:
                case 4:
                case 14:
                    if (PlyrStateQueueFind(0, pOther->mpState, 18, 0xFFFF) != 0xFFFF)
                        return 1;
                    memset(&message, 0, 4);
                    message.mId = 1;
                    PlyrStateQueueSet(0, p->mpState, &message, p);
                    break;
                case 1:
                case 3:
                case 5:
                    p->mUnknown512.mUnknown14 = 1;
                    p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                    p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
                    p->mUnknown512.mUnknown0 = 0.4f;
                default:
                    result = 1;
                    break;
                }
                PlyrCollideRemoveExempt(p, pOther);
                PlyrCollideRemoveExempt(pOther, p);
            }
        }
        if (state->mUnknown4 == 3) {
            unsigned int kind = state->mUnknown8;
            if (kind == 1 || kind == 3 || kind == 5 || kind == 7 || kind == 9 || kind == 11) {
                if (p->mUnknown2914 == 0 || p->mUnknown2914 == 7)
                    DefReactOnOffenseMove(0, p, pOther);
                HandoffCamStart(p, pOther);
            } else if (AssignIsPlayType2()) {
                DefReactOnOffenseMove(8, p, pOther);
            }
        }
        break;
    case 3:
        if (p->mFlags & 1) {
            p->mFlags &= ~1;
            unsigned int kind = state->mUnknown8;
            if (kind != 1 && kind != 3 && kind != 5 && kind != 7 && kind != 9 && kind != 11) {
                HandoffGiveBall(p, pOther, BallFindHeldBy(p), state);
                if (state->mUnknown8 != 14 && p->mUnknown2914 != 0)
                    DefReactOnOffenseMove(6, p, p);
            } else if (p->mUnknown2914 != 0 && p->mUnknown2914 != 7) {
                DefReactOnOffenseMove(7, p, pOther);
            }
        }
        if (p->mFlags & 4) {
            PlyrCollideRemoveExempt(p, pOther);
            PlyrCollideRemoveExempt(pOther, p);
            p->mFlags &= ~4;
            switch (state->mUnknown8) {
            case 0:
            case 2:
            case 4:
            case 12:
            case 13:
            case 15:
                if (p->mpState[1].mId == 0) {
                    memset(&message, 0, 4);
                    message.mId = 3;
                    message.mUnknown1[0] = 16;
                    message.mUnknown1[1] = p->mMotion.mUnknown32 >> 17;
                    message.mUnknown1[2] = 128;
                    PlyrStateQueueSet(0, p->mpState, &message, p);
                    break;
                }
                result = 1;
                break;
            case 1:
            case 3:
            case 5:
                p->mUnknown512.mUnknown14 = 1;
                p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
                p->mUnknown512.mUnknown0 = 0.4f;
                if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) != 255 && !AssignIsPlayType11To18())
                    PassIconsAreShown();
                result = 1;
                break;
            case 14:
                p->mUnknown512.mUnknown0 = 1.0f;
                p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
                p->mUnknown512.mUnknown14 = 1;
                result = 1;
                break;
            default:
                result = 1;
                break;
            }
        }
        break;
    }
    return result;
}

extern "C" int HandoffExit(PlyrInfo_t *p) {
    HandoffBlock_t *state = (HandoffBlock_t *)&p->mUnknown336;
    PlyrInfo_t *pOther = PlyrRefGetPlayer(&state->mUnknown0);
    if (BallFindHeldBy(p) == BallGetCurrent())
        BallSetCurrentTarget(0);
    PlyrCollideRemoveExempt(p, pOther);
    if (pOther)
        PlyrCollideRemoveExempt(pOther, p);
    return 1;
}

extern "C" void HandoffMirrorMessage(PlyrInfo_t *p) {
    if (p->mIdBytes[3] == 1)
        p->mIdBytes[3] = 2;
    else if (p->mIdBytes[3] == 2)
        p->mIdBytes[3] = 1;
    switch (p->mIdBytes[2]) {
    case 2:
        p->mIdBytes[2] = 4;
        break;
    case 4:
        p->mIdBytes[2] = 2;
        break;
    case 3:
        p->mIdBytes[2] = 5;
        break;
    case 5:
        p->mIdBytes[2] = 3;
        break;
    case 8:
        p->mIdBytes[2] = 10;
        break;
    case 10:
        p->mIdBytes[2] = 8;
        break;
    case 9:
        p->mIdBytes[2] = 11;
        break;
    case 11:
        p->mIdBytes[2] = 9;
        break;
    }
    PlayBookFormation_t *pObject = PlayBookGetFormation(ScrmGetOffenseTeam());
    unsigned int count = ScrmGetTeamPlayerCount(ScrmGetOffenseTeam());
    for (unsigned char i = 0; i < count; i++) {
        if (PlaySetGetEntry(pObject, i, 0)->mUnknownB == p->mIdBytes[1]) {
            p->mIdBytes[1] = i;
            break;
        }
    }
}

extern "C" int HandoffIsStarting(PlyrInfo_t *p) {
    return ((HandoffBlock_t *)&p->mUnknown336)->mUnknown4 == 1;
}

extern "C" void HuddleArrive(PlyrInfo_t *p, HuddleBlock_t *pState) {
    PlyrStateMsg_t message;
    memset(&message, 0, 4);
    message.mId = 64;
    message.mUnknown1[0] = 18;
    message.mUnknown1[1] = 1;
    PlyrStateQueueAppend(0, p->mpState, &message, p);
    if (AnimStGetCurrentState(p->mpUnknown792) != 74 && AnimStGetCurrentState(p->mpUnknown792) != 203)
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 74, 1.0f, p);
    memset(&message, 0, 4);
    message.mId = 51;
    message.mUnknown1[0] = (int)(SyncRandGetFloat(0) * 32.0f);
    PlyrStateQueueAppend(0, p->mpState, &message, p);
    memset(&message, 0, 4);
    message.mId = 9;
    message.mUnknown1[0] = 203;
    message.mUnknown1[1] = 0;
    message.mUnknown1[2] = 255;
    PlyrStateQueueAppend(0, p->mpState, &message, p);
    int index;
    if (p->mIdBytes[2] == ScrmGetOffenseTeam())
        index = 0;
    else
        index = 5;
    if (p->mIdBytes[1] == index) {
        memset(&message, 0, 4);
        message.mId = 71;
        PlyrStateQueueAppend(0, p->mpState, &message, p);
    }
}

extern "C" void HuddleSetSpot(HuddleBlock_t *pState, PlyrInfo_t *p, FieldPoint_t *pPoint, int value) {
    PlyrMoveToPointStart(pState, p, pPoint, value, 0.0f);
    pState->mUnknown0 = SyncRandGetRange(0, 40) + 20;
}

extern "C" int HuddleMoveEnter(PlyrInfo_t *p) {
    FieldPoint_t point;
    int facing;
    HuddleGetSpot(&point, &facing, p, 0);
    HuddleBlock_t *state = (HuddleBlock_t *)&p->mUnknown336;
    HuddleSetSpot(state, p, &point, facing);
    state->mUnknown48 = 0;
    state->mUnknown49 = 0;
    state->mUnknown50 = 0;
    state->mUnknown52 = 0;
    return 0;
}

extern "C" int HuddleMoveUpdate(PlyrInfo_t *p) {
    HuddleBlock_t *state = (HuddleBlock_t *)&p->mUnknown336;
    int stopped = 0;
    int facing = 0;
    int ready = 0;
    int checked = 0;
    int value;
    state->mUnknown52--;
    switch (state->mUnknown48) {
    case 0: {
        if (PlayerActionRunCrossesLine(p, (Vec3_t *)&state->mUnknown8)) {
            p->mUnknown1008Word = 26;
            if (AnimStGetCurrentState(p->mpUnknown792) != 203)
                AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 203, 1.0f, p);
            state->mUnknown48 = 3;
            break;
        }
        float distance = Vec2Distance(&state->mUnknown8, &p->mMotion.mPos);
        FieldPoint_t delta;
        Vec2Sub(&delta, &state->mUnknown8, &p->mMotion.mPos);
        if (state->mUnknown49 == 0 && p->mMotion.mUnknown28 < 0.006f) {
            state->mUnknown2 = 3;
            stopped = 1;
            ready = PlyrGotoPointUpdate(p);
            checked = 1;
            facing = p->mUnknown512.mUnknown4;
        }
        if (stopped) {
            if (PlyrTurnAnimFindStart(p, &value, state->mUnknown8, facing, 0)) {
                PlyrTurnAnimBegin(p, value, state->mUnknown8, facing, 1);
                state->mUnknown48 = state->mUnknown49 = 1;
                break;
            }
        }
        if (distance < 6.0f && p->mMotion.mUnknown28 > 0.006f) {
            if (PlyrTurnAnimFindArrive(p, &value, state->mUnknown8, state->mUnknown16, 1)) {
                PlyrTurnAnimBegin(p, value, state->mUnknown8, state->mUnknown16, 1);
                state->mUnknown48 = 2;
                state->mUnknown50 = 1;
                break;
            }
        }
        state->mUnknown49 = 1;
        if (ready == 1 || (!checked && PlyrGotoPointUpdate(p) == 1)) {
            int done = 1;
            if (state->mUnknown50 == 0) {
                if (PlyrTurnAnimFindArrive(p, &value, state->mUnknown8, state->mUnknown16, 2)) {
                    PlyrTurnAnimBegin(p, value, state->mUnknown8, state->mUnknown16, 1);
                    state->mUnknown48 = 2;
                    state->mUnknown50 = 1;
                    done = 0;
                }
            }
            if (done) {
                state->mUnknown50 = state->mUnknown49 = 0;
                HuddleArrive(p, state);
                return 1;
            }
        }
        break;
    }
    case 2:
        if (p->mFlags & 4) {
            p->mFlags &= ~4;
            p->mUnknown512.mUnknown0 = 0.0f;
            p->mUnknown512.mUnknown14 = 3;
            p->mUnknown512.mUnknown8 = p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
            state->mUnknown48 = 0;
            state->mUnknown0 = 0;
            state->mUnknown8.mX = p->mMotion.mPos.mX;
            state->mUnknown8.mY = p->mMotion.mPos.mY;
        }
        break;
    case 1:
        if (p->mFlags & 4) {
            p->mUnknown512.mUnknown14 = 3;
            p->mFlags &= ~4;
            p->mUnknown512.mUnknown8 = p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown0 = _Handoff_fHuddleWalkSpeed;
            state->mUnknown24 = _Handoff_fHuddleWalkSpeed * 0.5f;
            state->mUnknown48 = 0;
            state->mUnknown0 = 0;
        }
        break;
    }
    return 0;
}

extern "C" int HuddleMoveAltEnter(PlyrInfo_t *p) {
    FieldPoint_t point;
    int facing;
    HuddleGetSpot(&point, &facing, p, 0);
    HuddleBlock_t *state = (HuddleBlock_t *)&p->mUnknown336;
    HuddleSetSpot(state, p, &point, facing);
    state->mUnknown48 = 0;
    state->mUnknown49 = 0;
    state->mUnknown50 = 0;
    state->mUnknown52 = 0;
    return 0;
}

extern "C" void HuddleGetSpot(FieldPoint_t *pOut, int *pFacing, PlyrInfo_t *p, int value) {
    unsigned int count = ScrmGetActivePlayerCount(p->mIdBytes[2]);
    FieldPoint_t origin;
    FieldPoint_t offset;
    float base;
    origin = ScrmGetMarkerSpot();
    int id = p->mId;
    if (((id >> 16) & 0xFF) < count) {
        if (((id >> 8) & 0xFF) == ScrmGetOffenseTeam()) {
            offset.mX = 0.0f;
            offset.mY = 0.0f;
            if (value)
                base = 2.5f;
            else
                base = 4.0f;
            Vec2FromAngle(pOut, 0, SyncRandGetRange(0, 100) * 0.003f + base);
            Vec2Rotate(pOut, pOut, ((_Handoff_auHuddleSlots[p->mIdBytes[1]] << 24) / count + 0x400000) & 0xFFFFFF);
            Vec2Sub(&offset, &offset, pOut);
            *pFacing = MathArcTan2(offset.mY, offset.mX);
            if (origin.mY < 3.0f - ScrmGetGoalLineY())
                pOut->mY -= 7.0f;
            else
                pOut->mY -= 10.0f;
            Vec2Add(pOut, pOut, &origin);
        } else {
            offset.mX = 0.0f;
            offset.mY = 0.0f;
            if (value)
                base = 2.5f;
            else
                base = 4.0f;
            Vec2FromAngle(pOut, 0, SyncRandGetRange(0, 100) * 0.003f + base);
            Vec2Rotate(pOut, pOut, ((_Handoff_auHuddleSlots[p->mIdBytes[1]] << 24) / count + 0x400000) & 0xFFFFFF);
            Vec2Sub(&offset, &offset, pOut);
            *pFacing = MathArcTan2(offset.mY, offset.mX);
            pOut->mY += 3.0f;
            Vec2Add(pOut, pOut, &origin);
        }
    } else {
        pOut->mX = p->mMotion.mPos.mX;
        pOut->mY = p->mMotion.mPos.mY;
        *pFacing = p->mMotion.mFacing;
    }
}

extern "C" int HuddleMoveAltUpdate(PlyrInfo_t *p) {
    return HuddleMoveUpdate(p);
}

extern "C" int HuddleHoldUpdate(PlyrInfo_t *p) {
    if (GamePlayGetMode() != 5) {
        if (p->mUnknown9[0] != 1) {
            PlyrStateMsg_t message;
            memset(&message, 0, 4);
            message.mId = 11;
            message.mUnknown1[0] = p->mUnknown9[0];
            PlyrStateQueuePush(0, p->mpState, &message, p);
            p->mUnknown512.mUnknown14 = 0;
        } else if (AnimStGetCurrentState(p->mpUnknown792) != 74 && AnimStGetCurrentState(p->mpUnknown792) != 203) {
            AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 74, 1.0f, p);
        }
        return 1;
    }
    return 0;
}

extern "C" int HuddleHoldExit(PlyrInfo_t *p) {
    if (AnimStGetCurrentState(p->mpUnknown792) != 74)
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 74, 1.0f, p);
    return 1;
}
