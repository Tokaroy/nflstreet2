/* Player state in which the ball carrier runs with a partner beside him and decides, on his
   own or from the pad, whether to keep running, pitch or pass to the partner, or end the run. */

#include <math.h>
#include "game/StyleTracker.h"
#include "game/OptionRunControl.h"
#include "game/Input_800B6D34.h"
#include "game/Message_800F01CC.h"
#include "game/Object_80039F5C.h"
#include "game/ScrmPlayResult.h"
#include "game/Ball.h"
#include "game/PlayBookDb.h"
#include "game/PlaySet.h"
#include <string.h>
#include "game/Vec2Distance.h"
#include "game/ScrmGetTeamPlayerCount.h"



extern "C" {
unsigned char *PlyrGetPendingMsg(Object_80039F5C *p);
int PlyrCtrlRunInput(Object_80039F5C *p);
void PlyrCtrlOffenseInput(Object_80039F5C *p);
void PlyrCtrlFlagCarrierInput(Object_80039F5C *p);
void PlayerMoveUpdateRun(Object_80039F5C *p);
void PlayerMoveGetRunMode(Object_80039F5C *p, unsigned char *pOut);
int PlayerMoveTryStartRun(Object_80039F5C *p);
void PlayerMoveBegin(Object_80039F5C *p, int a, int b);
void PlyrStateQueuePush(int a, State_80039F5C *pState, Message_800F01CC *pMessage, Object_80039F5C *p);
int PitchIsTargetValid(Object_80039F5C *p, Object_80039F5C *pTarget, int kind);
int PitchIsLaneClear(Object_80039F5C *p, Object_80039F5C *pTarget, int kind);
int fn_801067D8(Object_80039F5C *p);
int PlyrTryQueueMsg62(Object_80039F5C *p, int a, short b);
void AssignEngageStart(Object_80039F5C *p, Object_80039F5C *pOther, int a, int b);
void AssignEngageSetMode(Object_80039F5C *p, int a);
void AssignPlayInfoSetSpotIndex(int a);
int AssignGapGetHeading(Object_80039F5C *p, int angle);
void AssignDirEvaluate(Directions_8012430C *pOut, int kind, Object_80039F5C *p);
unsigned char AssignDirGetBestOctant(Directions_8012430C *pValues, int angle);
Object_80039F5C *AssignFindNearestPlayer(Object_80039F5C *p, int team, unsigned char a, unsigned char count, float *pOut, int b);
Object_80039F5C *AssignFindNearestInCone(Object_80039F5C *p, int team, unsigned char a, unsigned char count, int angle, float *pOut, int b);
int AssignIsLaneClear(Object_80039F5C *p, Object_80039F5C *pOther, Object_80039F5C **pOut);
float AssignDirGetTotalCost(Object_80039F5C *p, int kind);
int AssignDirGetBestHeading(Directions_8012430C *pValues);
void CamGameSetModeAll(int a);
void PassIconsShow(int mode);
PlayBookFormation_t *PlayBookGetFormation(int team);
FieldPoint_t ScrmGetBallSpot(void);
int ScrmGetOffenseTeam(void);
int ScrmGetDown(void);
float ScrmGetLineToGain(void);
float ScrmGetSidelineX(void);
float ScrmGetGoalLineY(void);
int ScrmTestPlayFlag(int bit);
int MathArcTan2(float y, float x);
int MathAngleDiff(int a, int b);
void Vec2Sub(void *pOut, void *pA, void *pB);
float Vec2DotProduct(FieldPoint_t *pA, FieldPoint_t *pB);
float SyncRandGetFloat(int stream);
}

extern float gPlyrMoveFwdSpeed;

static float _OptionRun_NearSpotCosts[2][8] = {
    {20.0f, 12.0f, 3.0f, 0.0f, -1.0f, 3.0f, 30.0f, 25.0f},
    {-1.0f, 0.0f, 3.0f, 12.0f, 20.0f, 25.0f, 30.0f, 5.0f},
};

static float _OptionRun_WideCosts[2][8] = {
    {-8.0f, -2.0f, -9.0f, -2.0f, 10.0f, 20.0f, 30.0f, 20.0f},
    {10.0f, -2.0f, -9.0f, -2.0f, -8.0f, 20.0f, 30.0f, 20.0f},
};

static int _OptionRun_iCount = 0;
static float _OptionRun_fMinPartnerDist = 1.5f;
static float _OptionRun_fMinWidth = 2.0f;
static float _OptionRun_fFacingLimitDeg = 60.0f;
static float _OptionRun_fLineMargin = 3.0f;

extern "C" int OptionRunCanPitchTo(Object_80039F5C *p, Vector_80039F5C *pPos, Object_80039F5C *pOther);

extern "C" int OptionRunHasQueuedRun(Object_80039F5C *p)
{
    State_80039F5C *pState = p->mpState;
    int result = 0;

    if (BallFindHeldBy(p) != 0 && pState[1].mId == 18) {
        result = ScrmTestPlayFlag(0) == 0;
    }
    return result;
}

extern "C" int OptionRunIsWide(Object_80039F5C *p, int a, int b)
{
    int result = 0;

    if (a != 0) {
        result = 1;
    } else {
        switch (b) {
        case 0:
        case 1:
            if (fabsf(p->mMotion.mPos.mX - ScrmGetBallSpot().mX) > 3.0f) {
                result = 1;
            } else {
                int flag = 0;

                if (fabsf(p->mMotion.mPos.mX - ScrmGetBallSpot().mX) > 1.0f) {
                    flag = p->mMotion.mPos.mY < ScrmGetBallSpot().mY - 5.0f;
                }
                if (flag) {
                    result = 1;
                }
            }
            break;
        }
    }
    return result;
}

extern "C" void OptionRunScoreDirections(Object_80039F5C *p, int index, int side, Directions_8012430C *pValues)
{
    float *pA = 0;
    float *pB = 0;
    int i;

    AssignDirEvaluate(pValues, 3, p);
    if (fabsf(p->mMotion.mPos.mX - ScrmGetBallSpot().mX) < 7.0f) {
        pA = _OptionRun_NearSpotCosts[index];
    }
    if (OptionRunIsWide(p, side, index)) {
        pB = _OptionRun_WideCosts[index];
    }
    for (i = 0; i < 8; i++) {
        if (pA != 0) {
            pValues->mCost[i] += pA[i];
        }
        if (pB != 0) {
            pValues->mCost[i] += pB[i];
        }
    }
}

extern "C" int OptionRunIsThreat(Object_80039F5C *p, Object_80039F5C *pOther)
{
    Object_80039F5C *pFound;
    FieldPoint_t delta;
    int result = 1;

    if (AssignIsLaneClear(pOther, p, &pFound) == 0 && pFound->mIdBytes[2] == p->mIdBytes[2]) {
        result = 0;
    }
    if (result) {
        Vec2Sub(&delta, &p->mMotion.mPos, &pOther->mMotion.mPos);
        if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), pOther->mMotion.mFacing) > 0x400000) {
            result = 0;
        }
    }
    return result;
}

extern "C" Object_80039F5C *OptionRunFindThreat(Object_80039F5C *p, int angle, float maxA, float maxB)
{
    float distance;
    Object_80039F5C *pOther =
        AssignFindNearestInCone(p, p->mIdBytes[2] ^ 1, 0, ScrmGetTeamPlayerCount(p->mIdBytes[2] ^ 1), angle, &distance, 1);

    if (pOther != 0) {
        if (distance > maxA || !OptionRunIsThreat(p, pOther)) {
            pOther = 0;
        }
    }
    if (pOther == 0) {
        pOther = AssignFindNearestPlayer(p, p->mIdBytes[2] ^ 1, 0, ScrmGetTeamPlayerCount(p->mIdBytes[2] ^ 1), &distance, 1);
        if (distance > maxB || !OptionRunIsThreat(p, pOther)) {
            pOther = 0;
        }
    }
    return pOther;
}

/* True when the spot is more than 5.0f short of the goal line value
   ScrmGetGoalLineY returns. */
static inline int IsShortOfGoal(FieldPoint_t spot)
{
    return spot.mY < ScrmGetGoalLineY() - 5.0f;
}

extern "C" int OptionRunDecide(Object_80039F5C *p, OptionRunControl_t *pControl)
{
    int result = 0;

    if (p == BallGetCurrentHolder()) {
        Object_80039F5C *pTarget = PlyrRefGetPlayer(&pControl->mUnknown64);
        float own = AssignDirGetTotalCost(p, 3);
        float target = AssignDirGetTotalCost(pTarget, 3);
        Object_80039F5C *pOther;

        if (pControl->mUnknown81 == 0 && own < 42.0f && OptionRunFindThreat(p, 0x200000, 5.5f, 0.0f) != 0 &&
            PitchIsLaneClear(p, pTarget, 9) && OptionRunCanPitchTo(p, 0, 0)) {
            float rating = p->mRatings[6] / 255.0f;
            float chance;

            rating *= 0.5f;
            chance = rating * 0.08f + 0.02f;

            if (SyncRandGetFloat(0) <= chance && MathAngleDiff(p->mMotion.mFacing, 0x400000) <= 0x4E38E2) {
                result = 5;
            }
        }

        pOther = OptionRunFindThreat(p, 0x400000, 2.5f, 1.5f);
        if (pOther != 0) {
            FieldPoint_t toOther;
            FieldPoint_t toTarget;

            Vec2Sub(&toOther, &pOther->mMotion.mPos, &p->mMotion.mPos);
            Vec2Sub(&toTarget, &pTarget->mMotion.mPos, &p->mMotion.mPos);
            if (Vec2DotProduct(&toOther, &toTarget) > 0.0f) {
                result = 4;
            } else if (target < 30.0f && PitchIsLaneClear(p, pTarget, 9) &&
                       OptionRunCanPitchTo(p, &pTarget->mMotion.mPos, 0)) {
                result = 2;
            }
        } else {
            int flag = 0;

            if (IsShortOfGoal(ScrmGetBallSpot())) {
                if (OptionRunHasQueuedRun(p)) {
                    flag = own < 12.0f;
                }
            }
            if (flag) {
                result = 6;
            } else if (own > 65.0f) {
                if (target < 30.0f && PitchIsLaneClear(p, pTarget, 9) &&
                    OptionRunCanPitchTo(p, &pTarget->mMotion.mPos, 0)) {
                    result = 2;
                } else if (MathAngleDiff(AssignGapGetHeading(p, 0x400000), 0x400000) <= 0x71C70) {
                    result = 4;
                }
            }
        }
    } else {
        result = 1;
        if (pControl->mUnknown76 <= 0) {
            result = 3;
        }
    }
    return result;
}

extern "C" int OptionRunThrow(Object_80039F5C *p, int kind, int arg)
{
    OptionRunControl_t *pControl = (OptionRunControl_t *)&p->mUnknown336;
    Object_80039F5C *pTarget = PlyrRefGetPlayer(&pControl->mUnknown64);
    int result = 0;
    Object_80039F5C *pCurrent = BallGetCurrentHolder();

    if (pCurrent == p) {
        if (PitchIsTargetValid(pCurrent, pTarget, kind)) {
            Message_800F01CC message;

            result = 1;
            PlayerMoveBegin(pCurrent, arg, 25);
            memset(&message, 0, 4);
            message.mId = 25;
            message.mUnknown1[0] = pTarget->mIdBytes[1];
            message.mUnknown1[1] = kind;
            PlyrStateQueuePush(0, pCurrent->mpState, &message, pCurrent);
        }
        if (kind == 9) {
            if (pControl->mUnknown68 == 0) {
                AssignPlayInfoSetSpotIndex(13);
            } else {
                AssignPlayInfoSetSpotIndex(12);
            }
        }
    }
    return result;
}

extern "C" void OptionRunSteerCarrier(Object_80039F5C *p, Directions_8012430C *pValues, OptionRunControl_t *pControl)
{
    int angle;

    pControl->mUnknown52 = 1;
    pControl->mUnknown40 = 1.0f;
    angle = AssignDirGetBestHeading(pValues);
    pControl->mUnknown44 = angle;
    pControl->mUnknown48 = ((angle + 0x100000) >> 21) & 7;
    if (pControl->mUnknown76 <= 0 && pControl->mUnknown49 <= 0) {
        pControl->mUnknown49--;
        if ((angle & 0xFFFFFF) <= 0x7FFFFF) {
            angle = AssignGapGetHeading(p, angle);
            pControl->mUnknown44 = angle;
            pControl->mUnknown48 = ((angle + 0x100000) >> 21) & 7;
        }
        CarrierRunKeepInBounds(p, pControl, 0);
        pControl->mUnknown0 = CarrierRunFindLeadBlocker(p);
        CarrierRunSetSpeed(p, pControl, 0);
        PlayerMoveTryStartRun(p);
    }
    PlayerMoveUpdateRun(p);
    PlayerMoveGetRunMode(p, &pControl->mUnknown52);
    p->mUnknown512.mUnknown15 = pControl->mUnknown52;
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = pControl->mUnknown44;
    p->mUnknown512.mUnknown4 = pControl->mUnknown44;
    p->mUnknown512.mUnknown0 = pControl->mUnknown40;
    CarrierRunTryMoves(p, 0, &pControl->mUnknown56);
}

extern "C" void OptionRunSteerTrailer(Object_80039F5C *p, Directions_8012430C *pValues, OptionRunControl_t *pControl)
{
    pControl->mUnknown44 = AssignDirGetBestOctant(pValues, -1) << 21;
    pControl->mUnknown40 = 0.72f;
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = pControl->mUnknown44;
    p->mUnknown512.mUnknown4 = pControl->mUnknown44;
    p->mUnknown512.mUnknown0 = pControl->mUnknown40;
}

extern "C" void OptionRunEnd(Object_80039F5C *p, int a, int b)
{
    Message_800F01CC message;

    memset(&message, 0, 4);
    message.mId = 1;
    PlyrStateQueueSet(0, p->mpState, &message, p);
}

extern "C" void OptionRunGiveUp(Object_80039F5C *p)
{
    Message_800F01CC message;

    AssignEngageStart(p, 0, 0, 1);
    AssignEngageSetMode(p, 2);
    memset(&message, 0, 4);
    message.mId = 33;
    message.mUnknown1[0] = 0;
    PlyrStateQueueSet(0, p->mpState, &message, p);
}

extern "C" void OptionRunSwitchCamera(Object_80039F5C *p)
{
    CamGameSetModeAll(2);
}

extern "C" int OptionRunIsOutOfRoom(Object_80039F5C *p, OptionRunControl_t *pControl)
{
    int result;

    PlyrRefGetPlayer(&pControl->mUnknown64);
    result = ScrmGetSidelineX() - fabsf(p->mMotion.mPos.mX) < 1.5f;
    switch (pControl->mUnknown68) {
    case 0:
        if (p->mMotion.mPos.mX > ScrmGetBallSpot().mX) {
            if (p->mMotion.mFacing < 0x400000 || p->mMotion.mFacing > 0xC00000) {
                result = 1;
            }
        }
        break;
    case 1:
        if (p->mMotion.mPos.mX < ScrmGetBallSpot().mX) {
            if (p->mMotion.mFacing > 0x400000 && p->mMotion.mFacing < 0xC00000) {
                result = 1;
            }
        }
        break;
    }
    return result;
}

extern "C" int OptionRunUseCarryGait(Object_80039F5C *p, int a)
{
    float y = p->mMotion.mPos.mY;
    int result = 1;
    float spotY = ScrmGetBallSpot().mY;

    if (y > spotY + 10.0f) {
        result = 0;
    } else if (y > spotY + 5.0f) {
        if (p->mMotion.mFacing > 0x200000 && p->mMotion.mFacing < 0x600000) {
            result = 0;
        }
    }
    if (BallGetCurrentHolder() != p) {
        result = 0;
    }
    return result;
}

extern "C" void OptionRunFacePartner(Object_80039F5C *p, OptionRunControl_t *pControl)
{
    Object_80039F5C *pTarget = PlyrRefGetPlayer(&pControl->mUnknown64);

    if (pTarget != 0) {
        FieldPoint_t delta;

        Vec2Sub(&delta, &pTarget->mMotion.mPos, &p->mMotion.mPos);
        MathArcTan2(delta.mY, delta.mX);
    }
}

extern "C" int OptionRunEnter(Object_80039F5C *p)
{
    OptionRunControl_t *pControl = (OptionRunControl_t *)&p->mUnknown336;

    pControl->mUnknown68 = p->mpState->mUnknown1;
    pControl->mUnknown64 = 1 | p->mIdBytes[2] << 8 | p->mpState->mUnknown2 << 16;
    pControl->mUnknown80 = 1;
    pControl->mUnknown72 = 0;
    pControl->mUnknown81 = p->mpState->mUnknown3[0];
    CarrierRunResetControl(p, pControl);
    if (p == BallGetCurrentHolder()) {
        pControl->mUnknown76 = 10;
        _OptionRun_iCount = 0;
    } else {
        pControl->mUnknown76 = 20;
    }
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown15 = 10;
    p->mUnknown528.mUnknown15 = 10;
    p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
    p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
    p->mUnknown512.mUnknown4 = p->mMotion.mUnknown32;
    return 0;
}

extern "C" int OptionRunExit(Object_80039F5C *p)
{
    OptionRunControl_t *pControl = (OptionRunControl_t *)&p->mUnknown336;

    p->mpState->mUnknown3[0] = pControl->mUnknown81;
    return 1;
}

extern "C" int OptionRunUpdate(Object_80039F5C *p)
{
    OptionRunControl_t *pControl = (OptionRunControl_t *)&p->mUnknown336;
    int done = 0;

    PlyrCtrlFlagCarrierInput(p);
    if (PlyrTryQueueMsg62(p, 0, -1)) {
        return 0;
    }
    OptionRunScoreDirections(p, pControl->mUnknown68, pControl->mUnknown81, &pControl->mValues);
    if (pControl->mUnknown76 > 0) {
        Ball_t *pBall = BallFindHeldBy(p);

        if (!(p->mFlags & 0x4000) || pBall == 0) {
            if (pBall != 0) {
                pControl->mUnknown72 = 0;
                OptionRunSteerCarrier(p, &pControl->mValues, pControl);
            } else {
                pControl->mUnknown72 = 1;
                OptionRunSteerTrailer(p, &pControl->mValues, pControl);
            }
        }
        pControl->mUnknown76--;
    } else if (OptionRunIsOutOfRoom(p, pControl)) {
        if (!OptionRunHasQueuedRun(p)) {
            OptionRunEnd(p, pControl->mUnknown68, pControl->mUnknown80);
        }
        done = 1;
    } else if (!(p->mFlags & 0x4000)) {
        pControl->mUnknown72 = OptionRunDecide(p, pControl);
        switch (pControl->mUnknown72) {
        case 5:
            pControl->mUnknown81 = 1;
            OptionRunThrow(p, 10, 0);
            break;
        case 2:
            if (OptionRunThrow(p, 9, fn_801067D8(p))) {
                break;
            }
        case 0:
            OptionRunSteerCarrier(p, &pControl->mValues, pControl);
            break;
        case 1:
            OptionRunSteerTrailer(p, &pControl->mValues, pControl);
            break;
        case 4:
            OptionRunEnd(p, pControl->mUnknown68, pControl->mUnknown80);
            done = 1;
            break;
        case 3:
            OptionRunGiveUp(p);
            done = 1;
            break;
        case 6:
            OptionRunSwitchCamera(p);
            done = 1;
            break;
        }
    } else if (PlayerMoveTryStartRun(p)) {
        unsigned char mode;

        PlayerMoveUpdateRun(p);
        PlayerMoveGetRunMode(p, &mode);
        p->mUnknown512.mUnknown15 = mode;
    }

    if (!done) {
        if (pControl->mUnknown80 != 0 && OptionRunUseCarryGait(p, pControl->mUnknown68)) {
            if (p->mUnknown512.mUnknown15 != 20 && p->mUnknown512.mUnknown15 != 21) {
                if (BallFindHeldBy(p) != 0) {
                    OptionRunFacePartner(p, pControl);
                }
                if (p->mUnknown512.mUnknown15 == 1 || p->mUnknown512.mUnknown15 == 11) {
                    p->mUnknown512.mUnknown15 = 11;
                } else {
                    p->mUnknown512.mUnknown15 = 10;
                }
            }
        } else {
            pControl->mUnknown80 = 0;
        }
    }
    return done;
}

extern "C" int OptionRunInput(Object_80039F5C *p)
{
    OptionRunControl_t *pControl = (OptionRunControl_t *)&p->mUnknown336;
    int result = 0;
    int flag = 0;

    if (pControl->mUnknown80 == 0) {
        if (*PlyrGetPendingMsg(p) == 57) {
            PlyrCtrlOffenseInput(p);
        } else {
            PlyrCtrlRunInput(p);
        }
    } else {
        Input_800B6D34 input;

        PlyrCtrlReadInput(p, &input);
        if ((input.mBytes92[4] & 1) || (input.mBytes92[4] & 0x10)) {
            flag = 1;
        }
        if (OptionRunHasQueuedRun(p) && (input.mBytes92[1] & 0x40)) {
            result = 1;
            PassIconsShow(0);
            OptionRunSwitchCamera(p);
        }
        if (!result) {
            if (input.mBytes92[3] & 0x40) {
                if (OptionRunThrow(p, 9, flag)) {
                    p->mFlags |= 0x4000;
                }
            } else if (input.mBytes92[4] & 8) {
                if (OptionRunThrow(p, 10, 0)) {
                    p->mFlags |= 0x4000;
                    StyleTrackerBeginPumpInteraction();
                }
            } else if (*PlyrGetPendingMsg(p) == 57) {
                PlyrCtrlOffenseInput(p);
            } else {
                PlyrCtrlRunInput(p);
            }
        }
    }
    return result;
}

extern "C" void OptionRunMirror(Object_80039F5C *p)
{
    unsigned char i;
    PlayBookFormation_t *pObject;
    unsigned int count;

    switch (p->mIdBytes[1]) {
    case 0:
        p->mIdBytes[1] = 1;
        break;
    case 1:
        p->mIdBytes[1] = 0;
        break;
    }
    i = 0;
    pObject = PlayBookGetFormation(ScrmGetOffenseTeam());
    count = ScrmGetTeamPlayerCount(ScrmGetOffenseTeam());
    for (; i < count; i++) {
        if (PlaySetGetEntry(pObject, i, 0)->mUnknownB == p->mIdBytes[2]) {
            p->mIdBytes[2] = i;
            break;
        }
    }
}

extern "C" int OptionRunCanPitchTo(Object_80039F5C *p, Vector_80039F5C *pPos, Object_80039F5C *pOther)
{
    signed char line = (signed char)(int)ScrmGetGoalLineY();
    signed char y = (signed char)(int)p->mMotion.mPos.mY;
    int allowed = (float)(line - y) >= 1.5f;
    if (pPos && pOther) {
        if (ScrmGetDown() > 2 && !(p->mMotion.mPos.mY <= ScrmGetLineToGain()) && !(pPos->mY >= ScrmGetLineToGain()))
            allowed = 0;
        if (pOther->mpState->mId != 90 && !(pPos->mY >= _OptionRun_fLineMargin - ScrmGetGoalLineY()))
            allowed = 0;
        if (!(fabsf(pPos->mX) >= fabsf(ScrmGetSidelineX())) && !(fabsf(pPos->mX) >= fabsf(pOther->mMotion.mPos.mX))
            && !(fabsf(pPos->mX) >= _OptionRun_fMinWidth))
            allowed = 0;
        if (!(Vec2Distance(&p->mMotion.mPos, &pOther->mMotion.mPos) >= _OptionRun_fMinPartnerDist))
            allowed = 0;
        if (MathAngleDiff(pOther->mMotion.mFacing, 0xC00000) < (int)(_OptionRun_fFacingLimitDeg * (16777216.0f / 360.0f)))
            allowed = 0;
    }
    return allowed;
}
