/* Player state 20: a player plants and cuts to a new direction with a table-driven
   animation, then hands over to the next state or keeps running on his facing. Also holds
   the lookups other code uses to read the cut table and the cut in progress. */

#include "engine/animchan.h"
#include "game/StyleTracker.h"
#include "game/OptionRunControl.h"
#include "game/PlyrStateMsg.h"
#include "game/PlyrInfo.h"
#include "game/AnimMomentumActor.h"
#include "game/ScrmPlayResult.h"
#include "game/AssignGapPlan.h"
#include "game/AnimFileStateAnimList.h"
#include "engine/AnimStateAnimList.h"
#include "game/AudmonEvent.h"
#include "game/ReplayEvent.h"
#include "game/Ball.h"
#include "game/GamePlayGetMode.h"
#include "game/GameOptions.h"
#include "game/ScrmGetBallSpot.h"
#include "game/ScrmGetTeamPlayerCount.h"
#include <string.h>
#include "game/Vec2Add.h"
#include "game/Vec3Magnitude.h"
#include "game/Vec2Distance.h"
#include "game/SyncRandGetRange.h"
#include "game/AnimStCalls.h"
#include "game/PlyrCtrlGetTeamPad.h"
#include "game/PlyrStateQueueFind.h"
#include <math.h>

extern "C" {
void DefReactOnOffenseMove(int a, void *pA, void *pB);
void PlyrStateQueuePush(int a, PlyrStateQueueEntry_t *pState, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
float AnimSeqGetOpcodeTime(void *p, int key);
float AnimSeqGetTimeToOpcode(AnimSeq_t *p, int key);
int MathAngleDiff(int a, int b);
float PlyrMoveGetRatedSpeed(PlyrInfo_t *p, float a, float b);
void Vec2Rotate(FieldPoint_t *pOut, FieldPoint_t *pIn, int angle);
void PlyrResetAnimKeys(PlyrInfo_t *p);
int PlyrCtrlRollWeakMove(PlyrInfo_t *p);
int PlyrSurfaceRollSlip(PlyrInfo_t *p);
int PlyrChaseBallTryStart(PlyrInfo_t *p);
extern float gPlyrMoveFwdSpeed;

void PlayerCutStartAnim(PlyrInfo_t *p);
AnimFileStateAnimInfo_t *PlayerCutFindAnimInfo(int a, int b);
void PlayerCutInitHeadings(PlyrInfo_t *p);
void PlayerCutPostChainedCut(PlyrInfo_t *p, int value);
void PlayerCutPostTurn(PlyrInfo_t *p, int angle);
int PlayerCutEnter(PlyrInfo_t *p);
int PlayerCutUpdate(PlyrInfo_t *p);
int PlayerCutExit();
void PlayerCutMirrorMessage(unsigned char *p);
int PlayerCutGetTargetHeading(PlyrInfo_t *p);
int PlayerCutGetStartHeading(PlyrInfo_t *p);
int PlayerCutGetRunHeading(PlyrInfo_t *p);
int PlayerCutGetMessageTurn(PlyrStateMsg_t *pMessage);
void PlayerCutGetAnimOffset(int a, unsigned char b, int angle, FieldPoint_t *pOut);
int PlayerCutGetAnimLength(unsigned char a);
int PlayerCutGetTimeLeft(PlyrInfo_t *p);
int PlayerCutGetAnimTime(PlyrInfo_t *p);
void PlayerCutGetEndPoint(PlyrInfo_t *p, FieldPoint_t *pOut);
float PlayerCutGetRunSpeed(PlyrInfo_t *p, float value);
}

/* Player block at +336 as used by PlayerCutInitHeadings, PlayerCutEnter, PlayerCutGetTargetHeading,
   PlayerCutGetStartHeading and PlayerCutGetEndPoint. Only the accessed fields are declared; the
   size is unknown. */
struct PlayerCutState_t {
    FieldPoint_t mUnknown0;
    int mUnknown8;
    int mUnknown12;
    int mUnknown16;
    int mUnknown20;
};

/* The list AnimFileGetStateAnimList fills with the cut animations (object type 1, state 153). The game
   declaration of AnimFileGetStateAnimList takes the AnimFileStateAnimList_t view, and the entries' +4 words are
   AnimFileStateAnimInfo_t pointers. */
static AnimStateAnimList_t _PlayerCut_sAnimList;

extern "C" void PlayerCutStartAnim(PlyrInfo_t *p)
{
    PlayerCutState_t *state = (PlayerCutState_t *)&p->mUnknown336;

    p->mUnknown512.mUnknown14 = 6;
    p->mUnknown512.mUnknown4 = state->mUnknown12;
    p->mUnknown512.mUnknown8 = state->mUnknown12;
    p->mUnknown512.mUnknown0 = 1.0f;
    PlyrResetAnimKeys(p);
    p->mUnknown1008.mUnknown0 = p->mpState->mUnknown1;
    p->mUnknown1008.mUnknown1 = p->mpState->mUnknown2;
    if (p->mpState->mUnknown3[0] == 1) {
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 198, 1.0f, p);
    } else if (p->mpState->mUnknown3[0] == 2) {
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 199, 1.0f, p);
    } else if (PlyrCtrlRollWeakMove(p)) {
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 239, 1.0f, p);
    } else {
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 153, 1.0f, p);
    }
    p->mUnknown512.mUnknown14 = 0;
    p->mFlags &= ~1;
    p->mFlags &= ~4;
}

extern "C" AnimFileStateAnimInfo_t *PlayerCutFindAnimInfo(int a, int b)
{
    unsigned int i;

    AnimFileGetStateAnimList(1, 153, (AnimFileStateAnimList_t *)&_PlayerCut_sAnimList);
    for (i = 0; i < _PlayerCut_sAnimList.mCount; i++) {
        AnimFileStateAnimInfo_t *pInfo = (AnimFileStateAnimInfo_t *)_PlayerCut_sAnimList.mEntries[i].mpUnknown4;

        if (pInfo->mType == a && pInfo->mValue == b) {
            return pInfo;
        }
    }
    return (AnimFileStateAnimInfo_t *)_PlayerCut_sAnimList.mEntries[0].mpUnknown4;
}

extern "C" void PlayerCutInitHeadings(PlyrInfo_t *p)
{
    PlayerCutState_t *state = (PlayerCutState_t *)&p->mUnknown336;
    AnimFileStateAnimInfo_t *pInfo = PlayerCutFindAnimInfo(p->mpState->mUnknown2, p->mpState->mUnknown1);

    state->mUnknown8 = p->mMotion.mFacing & 0xFFFFFF;
    state->mUnknown12 = state->mUnknown8 + pInfo->mUnknown12 & 0xFFFFFF;
    state->mUnknown16 = 0;
}

extern "C" void PlayerCutPostChainedCut(PlyrInfo_t *p, int value)
{
    PlyrStateMsg_t message;
    int kind;

    AudmonEventPostId(38, &p->mMotion.mPos, p->mId, 0, 0, 0);
    StyleTrackerOnCarrierActionTwo(p);
    memset(&message, 0, 4);
    message.mId = 20;
    kind = p->mpState->mUnknown2;
    if (kind == 4) {
        message.mUnknown1[1] = 1;
    } else {
        message.mUnknown1[1] = kind;
    }

    message.mUnknown1[0] = p->mpState->mUnknown1;
    message.mUnknown1[2] = value;
    PlyrStateQueuePush(0, p->mpState, &message, p);
}

extern "C" void PlayerCutPostTurn(PlyrInfo_t *p, int angle)
{
    PlyrStateMsg_t message;

    memset(&message, 0, 4);
    if (((angle - p->mMotion.mFacing) & 0xFFFFFF) > 0x800000) {
        message.mUnknown1[0] = 1;
    } else {
        message.mUnknown1[0] = 2;
    }
    message.mUnknown1[2] = 0;
    unsigned short value = (unsigned short)ceilf(floorf((float)((float)MathAngleDiff(angle, p->mMotion.mFacing)
                                                   * 0.000021457672119140625f * (16.0 / 180.0))) * 0.5f);

    switch (value) {
    case 1: case 15: message.mUnknown1[1] = 3; break;
    case 2: case 14: message.mUnknown1[1] = 1; break;
    case 3: case 13: message.mUnknown1[1] = 4; break;
    case 4: case 12: message.mUnknown1[1] = 2; break;
    case 5: case 11: message.mUnknown1[1] = 7; break;
    case 6: case 10: message.mUnknown1[1] = 5; break;
    case 7: case 8: case 9: message.mUnknown1[1] = 11; break;
    case 0: case 16: default: return;
    }
    message.mId = 20;
    PlyrStateQueueSet(0, p->mpState, &message, p);
}

extern "C" int PlayerCutEnter(PlyrInfo_t *p)
{
    PlayerCutState_t *state = (PlayerCutState_t *)&p->mUnknown336;

    state->mUnknown20 = 0;
    PlayerCutInitHeadings(p);
    PlayerCutStartAnim(p);
    PlayerCutGetAnimOffset(p->mpState->mUnknown2, p->mpState->mUnknown1, state->mUnknown8 + state->mUnknown16,
                &state->mUnknown0);
    Vec2Add(&state->mUnknown0, &state->mUnknown0, &p->mMotion.mPos);
    if (AnimStGetCurrentState(p->mpUnknown792) == 153) {
        DefReactOnOffenseMove(10, p, p);
    }
    return 0;
}

extern "C" int PlayerCutUpdate(PlyrInfo_t *p)
{
    PlayerCutState_t *state = (PlayerCutState_t *)&p->mUnknown336;
    int animation = AnimStGetCurrentState(p->mpUnknown792);
    int held = (p->mFlags >> 14) & 1;

    if (held == 1) {
        if (!p->mUnknown512.mUnknown14) {
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown0 = 1.0f;
        }
        return 1;
    }
    if (p->mFlags & 1) {
        p->mFlags &= ~1;
        int value = PlyrSurfaceRollSlip(p);

        if (value) {
            PlayerCutPostChainedCut(p, value);
            return 1;
        }
    }
    if (p->mFlags & 4) {
        p->mFlags &= ~4;
        if (p->mpState[1].mId == 51) {
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
            p->mUnknown512.mUnknown0 = 1.0f;
        } else {
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
            p->mUnknown512.mUnknown4 = p->mMotion.mUnknown32;
            p->mUnknown512.mUnknown0 = 1.0f;
        }
        if (!p->mpState[1].mId) {
            PlyrStateMsg_t message;

            memset(&message, 0, 4);
            message.mId = 21;
            PlyrStateQueuePush(0, p->mpState, &message, p);
        }
        return 1;
    }
    if ((animation == 153 || animation == 239) && --state->mUnknown20 < 0) {
        state->mUnknown20 = (int)((int)((1.0f - p->mRatings[3] * (1.0f / 255.0f)) * 5.0f) + 2.0f);
        if (PlyrChaseBallTryStart(p)) {
            return 0;
        }
    }
    return 0;
}

extern "C" int PlayerCutExit()
{
    return 1;
}

extern "C" void PlayerCutMirrorMessage(unsigned char *p)
{
    if (p[1] == 1) {
        p[1] = 2;
    } else {
        p[1] = 1;
    }
}

extern "C" int PlayerCutGetTargetHeading(PlyrInfo_t *p)
{
    return ((PlayerCutState_t *)&p->mUnknown336)->mUnknown12;
}

extern "C" int PlayerCutGetStartHeading(PlyrInfo_t *p)
{
    return ((PlayerCutState_t *)&p->mUnknown336)->mUnknown8;
}

extern "C" int PlayerCutGetRunHeading(PlyrInfo_t *p)
{
    int angle = 0;
    PlyrStateQueueEntry_t *pState = p->mpState;
    int other = 0;

    switch (pState->mUnknown2) {
    case 8:
    case 9: {
        int count = PlayerCutGetAnimTime(p);

        if (pState->mUnknown2 == 8) {
            if (count <= 55) {
                angle = PlayerCutGetTargetHeading(p) + 0x800000;
                angle &= 0xFFFFFF;
            } else {
                other = 1;
            }
        } else {
            if (count <= 51) {
                angle = PlayerCutGetTargetHeading(p) + 0x800000;
                angle &= 0xFFFFFF;
            } else {
                other = 1;
            }
        }
        break;
    }
    default:
        other = 1;
        break;
    }
    if (other) {
        angle = PlayerCutGetTargetHeading(p);
    }
    return angle;
}

extern "C" int PlayerCutGetMessageTurn(PlyrStateMsg_t *pMessage)
{
    int angle = 0;
    AnimFileStateAnimInfo_t *pInfo = PlayerCutFindAnimInfo(pMessage->mUnknown1[1], pMessage->mUnknown1[0]);

    if (pInfo) {
        angle = pInfo->mUnknown12 & 0xFFFFFF;
    }
    return angle;
}

extern "C" void PlayerCutGetAnimOffset(int a, unsigned char b, int angle, FieldPoint_t *pOut)
{
    FieldPoint_t point;
    AnimFileStateAnimInfo_t *pInfo;

    point.mX = 0.0f;
    point.mY = 0.0f;
    pInfo = PlayerCutFindAnimInfo(a, b);

    if (pInfo) {
        point.mX = pInfo->mUnknown28;
        point.mY = pInfo->mUnknown32;
    }
    Vec2Rotate(pOut, &point, angle);
}

extern "C" int PlayerCutGetAnimLength(unsigned char a)
{
    int result = 0;
    AnimFileStateAnimInfo_t *pInfo = PlayerCutFindAnimInfo(a, 1);

    if (pInfo) {
        result = (int)pInfo->mUnknown24;
    }
    return result;
}

extern "C" int PlayerCutGetTimeLeft(PlyrInfo_t *p)
{
    int result = 0;
    int count = PlayerCutGetAnimTime(p);
    int limit = PlayerCutGetAnimLength(p->mpState->mUnknown2);

    if (limit > count) {
        result = limit - count;
    }
    return result;
}

extern "C" int PlayerCutGetAnimTime(PlyrInfo_t *p)
{
    int result = 0;

    if (AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, 153)) {
        int index = AnimChanGetStateChannelByIndex(p->mpUnknown796, p->mpUnknown800, 153, 0);
        float start = AnimSeqGetTimeToOpcode(&p->mpUnknown800[index].mUnknown4C, 0xC004);

        result = (int)(AnimSeqGetOpcodeTime(p->mpUnknown800[index].mUnknown4C.mpUnknown0, 0xC004) - start);
    }
    return result;
}

extern "C" void PlayerCutGetEndPoint(PlyrInfo_t *p, FieldPoint_t *pOut)
{
    PlayerCutState_t *state = (PlayerCutState_t *)&p->mUnknown336;

    pOut->mX = state->mUnknown0.mX;
    pOut->mY = state->mUnknown0.mY;
}

extern "C" float PlayerCutGetRunSpeed(PlyrInfo_t *p, float value)
{
    PlyrStateQueueEntry_t *state = p->mpState;
    int limit = PlayerCutGetAnimLength(state->mUnknown2);
    float fraction = 1.0f - (unsigned int)PlayerCutGetTimeLeft(p) / (float)(unsigned int)limit;
    float speed;

    switch (state->mUnknown2) {
    case 11:
        if (!(fraction < 0.64f)) {
            speed = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
        } else {
            speed = value;
        }
        break;
    case 5:
        if (fraction >= 0.8f) {
            speed = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
        } else {
            speed = value;
        }
        break;
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    default:
        speed = value;
        break;
    }
    return PlyrMoveGetRatedSpeed(p, speed, 0.72f);
}
