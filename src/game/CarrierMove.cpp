/* Ball-carrier move state. While the ball is live the ball carrier can do a
   move: the controlling player starts it with a button, and the computer
   starts it when a defender is near. This file decides whether he may,
   starts the player state for it, picks the move animation (a wall move
   next to a wall, otherwise one of the open-field moves), and runs that
   state: its start, each frame, its end and its button input. */

#include "engine/animchan.h"
#include "game/PlyrContactCommand.h"
#include "game/LevelData.h"
#include "game/PlayerActionArmState.h"
#include "game/StyleTracker.h"
#include "game/PlyrCtrlInput.h"
#include "game/PlyrStateMsg.h"
#include "game/PlyrInfo.h"
#include "game/AudmonEvent.h"
#include "game/Ball.h"
#include "game/GamePlayGetMode.h"
#include <string.h>
#include "game/PlyrCtrlGetTeamPad.h"
#include "game/SyncRandGetRange.h"

/* Partial view of the opaque player block at +336 used by the handlers
   below. */
struct CarrierMoveBlock_t {
    PlayerActionArmState_t mRecord;
    unsigned char mUnknown24;
    unsigned char mUnknown25;
    unsigned short mUnknown26;
};

extern "C" {
void GamebreakerOnEvent(int event, int team, PlyrInfo_t *p);
int PlyrSurfaceTrySlip(PlyrInfo_t *p);
int PlayerMoveGetKind(PlyrInfo_t *p);
void PlayerMoveBegin(PlyrInfo_t *p, int a, int b);
void PlayerActionAnimPitchInit(void *pBlock, PlyrInfo_t *p, PlyrInfo_t *pOther, float value);
void PlayerActionAnimPitchUpdate(void *pBlock, PlyrInfo_t *p);
void CarrierMoveStartWallAnim(PlyrInfo_t *p);
void CarrierMoveStartAnim(PlyrInfo_t *p);
void PlyrStateQueuePush(int a, PlyrStateQueueEntry_t *pState, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
void PlyrStateQueueReplaceHead(int a, PlyrStateQueueEntry_t *pState, PlyrStateMsg_t *pMessage, PlyrInfo_t *p);
float AssignDirGetTotalCostVs(PlyrInfo_t *p, PlyrInfo_t *a, int b);
int AnimStStartState(void *a, void *b, void *c, unsigned short d, float f, void *e);
void PlyrResetAnimKeys(PlyrInfo_t *p);
void AnimSeqSetSpeed(void *p, float value);
float MathInverse(float value);
int GamebreakerGetSpeedFlag(int team);
int TurboTrySpend(PlyrInfo_t *p, int a, int b);
float PlayerGetActionScale(int kind, PlyrInfo_t *p);
float LevelGetWallHeight(LevelWall_t *pRecord);
int PlyrCtrlRollMovesRating(PlyrInfo_t *p);
int GamebreakerIsActive(int team);
void PlayerMoveSetResult(PlyrInfo_t *p, int a);

static float _CarrierMove_fBaseAnimTime = 0.25f;
static float _CarrierMove_fRatedAnimScale = 1.15f;
static float _CarrierMove_fAnimWeight = 1.0f;
static int _CarrierMove_iUnused = 5;
static float _CarrierMove_fPickRange = 9.0f;
}


extern "C" void CarrierMoveStartWallAnim(PlyrInfo_t *p) {
    int flag = 0;
    int kind;
    if (PlyrCtrlRollMovesRating(p)) {
        kind = 228;
        if (GamebreakerIsActive(p->mIdBytes[2]))
            p->mUnknown1008.mUnknown0 = 3;
        else
            p->mUnknown1008.mUnknown0 = 2;
    } else {
        p->mUnknown1008.mUnknown0 = 0;
        kind = 230;
    }
    flag = p->mUnknown776 == 1;
    PlyrContactCommand_t command;
    int value;
    int unused;
    PlyrContactCommandInit(&command, p, 0, 0, 0, kind, flag);
    int index = PlyrAnimPickWallAnim(p, &command, &value, &unused);
    LevelWall_t *pRecord = &LevelGetData()->mUnknown140[p->mUnknown1160.mUnknown28];
    if (kind == 228) {
        if (index == -1 || (p->mUnknown1008.mUnknown0 == 3 && LevelGetWallHeight(pRecord) < 5.0f)) {
            p->mUnknown1008.mUnknown0 = 2;
            index = PlyrAnimPickWallAnim(p, &command, &value, &unused);
        }
        if (p->mUnknown1160.mUnknown24 < 2.0f) {
            p->mUnknown1008.mUnknown0 = 1;
            index = PlyrAnimPickWallAnim(p, &command, &value, &unused);
        }
    }
    if (index != -1) {
        PlyrAnimStartStateWithArgs(p, kind, index, value, flag);
        if (AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, 228)) {
            AnimChannel_t *pRecords = p->mpUnknown800;
            int entry = AnimChanGetStateChannelByIndex(p->mpUnknown796, pRecords, 228, 0);
            float speed;
            if (GamebreakerGetSpeedFlag(p->mIdBytes[2]) == 0) {
                speed = _CarrierMove_fBaseAnimTime;
            } else {
                speed = 1.0f;
                float rating = p->mRatings[4];
                if (rating < 200.0f)
                    speed = rating * 0.0004999998f + 0.8f;
                speed *= _CarrierMove_fRatedAnimScale;
            }
            if (TurboTrySpend(p, 11, 1))
                speed *= PlayerGetActionScale(12, p);
            AnimChannel_t *pEntry = &pRecords[entry];
            AnimSeqSetSpeed(&pEntry->mUnknown4C, MathInverse(speed));
            pEntry->mUnknown2C = _CarrierMove_fAnimWeight;
            PlayerMoveSetResult(p, 0);
        }
        if (kind != 230) {
            AudmonEventPostId(51, &p->mMotion.mPos, p->mId, 0, 0, 0);
            AudmonEventPostId(56, &p->mMotion.mPos, p->mId, 0, 0, 0);
        }
        p->mFlags |= 8;
    } else {
        PlayerMoveBegin(p, 1, 36);
        CarrierMoveStartAnim(p);
        AudmonEventPostId(59, &p->mMotion.mPos, p->mId, 0, 0, 0);
    }
}

extern "C" void CarrierMoveStartAnim(PlyrInfo_t *p) {
    int mode = PlayerMoveGetKind(p);
    PlyrResetAnimKeys(p);
    if (BallGetCurrentHolder() == p) {
        int kind = 1;
        if (!mode)
            kind = 12;
        p->mUnknown1008.mUnknown0 = kind;
        if (p->mUnknown776 == 1)
            p->mUnknown1008.mUnknown1 = 2;
        else
            p->mUnknown1008.mUnknown1 = 1;
    } else {
        p->mUnknown1008.mUnknown1 = 0;
        p->mUnknown1008.mUnknown0 = 1;
    }
    if (mode) {
        unsigned int roll = SyncRandGetRange(0, 100);
        if (roll <= 32)
            p->mUnknown1008.mUnknown2 = 1;
        else if (roll <= 66)
            p->mUnknown1008.mUnknown2 = 2;
        else
            p->mUnknown1008.mUnknown2 = 3;
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 180, 1.0f, p);
        switch (p->mUnknown1008.mUnknown2) {
        case 1:
            if (p->mUnknown1008.mUnknown1 == 2)
                PlayerMoveSetResult(p, 1);
            else
                PlayerMoveSetResult(p, 2);
            break;
        case 2:
            if (p->mUnknown1008.mUnknown1 == 2)
                PlayerMoveSetResult(p, 7);
            else
                PlayerMoveSetResult(p, 8);
            break;
        case 3:
            if (p->mUnknown1008.mUnknown1 == 2)
                PlayerMoveSetResult(p, 3);
            else
                PlayerMoveSetResult(p, 4);
            break;
        }
    } else {
        PlayerMoveSetResult(p, 0);
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 24, 1.0f, p);
    }
    if (AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, 24) || AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, 180)) {
        AnimChannel_t *pRecords = p->mpUnknown800;
        int index;
        if (mode)
            index = AnimChanGetStateChannelByIndex(p->mpUnknown796, pRecords, 180, 0);
        else
            index = AnimChanGetStateChannelByIndex(p->mpUnknown796, pRecords, 24, 0);
        float speed;
        if (GamebreakerGetSpeedFlag(p->mIdBytes[2]) == 0) {
            speed = _CarrierMove_fBaseAnimTime;
        } else {
            float rating = p->mRatings[4];
            speed = 1.0f;
            if (rating < 200.0f)
                speed = rating * 0.0004999998f + 0.8f;
            speed *= _CarrierMove_fRatedAnimScale;
        }
        if (TurboTrySpend(p, 11, 1))
            speed *= PlayerGetActionScale(12, p);
        AnimChannel_t *pRecord = &pRecords[index];
        AnimSeqSetSpeed(&pRecord->mUnknown4C, MathInverse(speed));
        pRecord->mUnknown2C = _CarrierMove_fAnimWeight;
    }
}

extern "C" int CarrierMoveCanStart(PlyrInfo_t *p)
{
    int result = 0;

    if (GamePlayGetMode() == 3) {
        switch (p->mpState->mId) {
        case 5:
        case 10:
        case 11:
        case 15:
        case 16:
        case 17:
        case 25:
        case 26:
        case 27:
        case 34:
        case 35:
            result = 0;
            break;
        default:
            result = 1;
            break;
        }
        if (result && p->mUnknown1032 == 4) {
            result = 0;
        }
    }
    return result;
}

extern "C" int CarrierMoveStart(PlyrInfo_t *p, int a)
{
    int result = 0;

    if (CarrierMoveCanStart(p)) {
        PlyrStateMsg_t message;

        PlayerMoveBegin(p, a, 36);
        result = 1;
        memset(&message, 0, 4);
        message.mId = 36;
        PlyrStateQueuePush(0, p->mpState, &message, p);
    }
    return result;
}

extern "C" int CarrierMoveEnter(PlyrInfo_t *p)
{
    CarrierMoveBlock_t *pBlock = (CarrierMoveBlock_t *)&p->mUnknown336;
    int mode = PlayerMoveGetKind(p);

    if (p == BallGetCurrentHolder()) {
        pBlock->mUnknown24 = 1;
    } else {
        pBlock->mUnknown24 = 0;
    }
    pBlock->mUnknown25 = 0;
    pBlock->mUnknown26 = 0;
    PlayerActionAnimPitchInit(pBlock, p, 0, 0.0f);
    if (mode == 4) {
        CarrierMoveStartWallAnim(p);
    } else {
        CarrierMoveStartAnim(p);
    }
    AudmonEventPostId(97, &p->mMotion.mPos, p->mId, p->mpState->mId, 0, 0);
    GamebreakerOnEvent(3, p->mIdBytes[2], p);
    p->mUnknown512.mUnknown14 = 0;
    p->mFlags &= ~4;
    return 0;
}

extern "C" int CarrierMoveUpdate(PlyrInfo_t *p)
{
    CarrierMoveBlock_t *pBlock = (CarrierMoveBlock_t *)&p->mUnknown336;

    pBlock->mUnknown26++;
    PlayerActionAnimPitchUpdate(pBlock, p);
    if (pBlock->mUnknown24) {
        int result = (int)BallFindHeldBy(p);

        if (result == 0) {
            p->mFlags |= 0x4000000;
            pBlock->mUnknown24 = result;
        }
    }
    if (p->mFlags & 1) {
        p->mFlags &= ~1;
        if (pBlock->mUnknown25) {
            if (PlyrSurfaceTrySlip(p)) {
                return 1;
            }
        } else {
            pBlock->mUnknown25 = 1;
        }
    }
    if (p->mFlags & 0x40000000) {
        p->mFlags &= ~0x40000000;
        StyleTrackerFinishHurdle(p);
    }
    if (p->mFlags & 4) {
        p->mFlags &= ~4;
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown0 = 0.72f;
        return 1;
    }
    if (p->mUnknown9[0] != 1) {
        PlyrStateMsg_t message;

        p->mFlags &= ~0x80000;
        memset(&message, 0, 4);
        message.mId = 11;
        message.mUnknown1[0] = p->mUnknown9[0];
        PlyrStateQueueReplaceHead(0, p->mpState, &message, p);
        return 1;
    }
    return 0;
}

extern "C" int CarrierMoveExit(PlyrInfo_t *p)
{
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
    p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
    p->mUnknown512.mUnknown0 = 0.72f;
    p->mUnknown512.mUnknown15 = 0;
    p->mFlags &= ~8;
    return 1;
}

extern "C" int CarrierMoveInput(PlyrInfo_t *p)
{
    CarrierMoveBlock_t *pBlock = (CarrierMoveBlock_t *)&p->mUnknown336;
    PlyrCtrlInput_t input;

    PlyrCtrlGetTeamPad(p->mIdBytes[2]);
    PlyrCtrlReadInput(p, &input);
    if (input.mUnknown95 & 64) {
        PlayerActionAnimPitchTryStart(&pBlock->mRecord, p);
    }
    return 0;
}

extern "C" int CarrierMovePickKind(PlyrInfo_t *p, PlyrInfo_t *a)
{
    return AssignDirGetTotalCostVs(p, a, 6) < _CarrierMove_fPickRange;
}
