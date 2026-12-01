/* Ball possession rules: catch, pitch and fumble rolls, giving the ball to a player, spotting the ball and the out-of-bounds check.
   Also holds the game clock stop rules (flag word 'clkr') and the per-drive play log behind the play-by-play summary lines. */
#include "game/Vec2Distance.h"
#include "game/StyleTracker.h"
#include "game/ScrmGetBallSpot.h"
#include "game/PlyrStateQueueFind.h"
#include "game/GamePlayGetMode.h"
#include "game/ScrmGetTeamPlayerCount.h"
#include "game/GameModeType.h"
#include "game/AudmonEvent.h"
#include "game/SyncRandGetRange.h"
#include "game/Object_80039F5C.h"
#include "game/PostPlayPhase.h"
#include "game/Point2.h"
#include <string.h>
#include "game/Vec3Magnitude.h"
#include "game/Vec2Add.h"
#include "game/Message_800F01CC.h"
#include "game/Record_800B15FC.h"
#include "game/Record_8011F518.h"
#include "game/Record_8011F4F8.h"
#include "game/ReplayEvent.h"
#include "game/TDbCompilePerformOp.h"
#include "game/SyncStateRegister.h"
#include "game/ScrmPlayResult.h"
#include "game/State_803EB098.h"
#include "game/AnimStCalls.h"
#include <stdio.h>
#include <string.h>
#include "game/PlyrCtrlGetTeamPad.h"
#include "game/GameClockGetTimerValue.h"
#include "game/Possession.h"

struct PossBallView_t {
    char mUnknown0[12];
    Vector_80039F5C mUnknownC;
    char mUnknown18[180];
    int mUnknownCC;
    char mUnknownD0[36];
    int mUnknownF4;
};

/* One logged play: its type (DriveLogAddPlay counts type 8 separately), two
 * signed halfword values and two player references from DriveLogGetPlayerNum. */
struct DriveLogPlay_t {
    int mType;
    short mUnknown4;
    short mUnknown6;
    unsigned short mUnknown8;
    unsigned short mUnknownA;
};

/* One block of the log: up to 40 plays and the block state. DriveLogEndDrive
 * copies a finished block into the entry after its +0x1E4 index. */
struct DriveLog_t {
    DriveLogPlay_t mPlays[40];
    int mUnknown1E0;
    unsigned short mUnknown1E4;
    unsigned short mCount;
    unsigned short mUnknown1E8;
    unsigned char mUnknown1EA;
    unsigned char mUnknown1EB;
};

extern "C" {
extern float gPlyrMoveFwdSpeed;

double fabs(double);

void PlyrClearPendingMsg(Object_80039F5C *p, int a);
unsigned char CheatFlagsIsSet(int index);
void HotspotResolvePending(Object_80039F5C *p);
void SndgSpchSetPlayFlags(int a);
void SndgEventPostBallContact(Object_80039F5C *p, void *pBall);
void SndgEventPostBallValue(Object_80039F5C *p, void *pBall);
void AnmsSetContextValue(int a, short b, Object_80039F5C *p);
void PlyrReachHoldWrists(Object_80039F5C *p);
int PlyrReachIsActive(Object_80039F5C *p);
int CatchAnimGetSide(int handle);
int CatchAnimGetAngle(int handle);
int CatchAnimGetType(int handle);
int CatchAnimIsSpecialRecord(int handle);
void CatchAnimUnpackHandle(int a, int b, void *pA, int *pB);
int CatchUpAdjustFumbleChance(int team, int value);
void PlyrRefSetPlayer(Object_80039F5C *p, int *pOut);
void PlyrGetJointBallTransform(Object_80039F5C *p, Vector_80039F5C *pA, Vector_80039F5C *pB, int a);
int GameClockGetPeriod(void);
void DefCoverResetDefenders(void);
void PlyrOverlayAnimNotify(Object_80039F5C *p, int a, int b);
int GamebreakerGetFumbleFlag(int team);
int GamebreakerGetCatchFlag(int team);
int GamebreakerGetPickFlag(int team);
int GamebreakerIsPlayer(int team, Object_80039F5C *p);
void GamebreakerOnEvent(int event, int team, Object_80039F5C *p);
unsigned int GameSkillGetTeamLevel(int team);
float GameSkillScaleCatchChance(Object_80039F5C *p, float value);
float GameSkillScaleJarChance(int team, float value);
float GameSkillBoostCatchChance(int team, float value);
float GameSkillOffsetCatchChance(Object_80039F5C *p, float value);
float GameSkillAdjustJarChance(int team, float value);
void GameSkillScaleFumbleChance(Object_80039F5C *p, unsigned int *pValue);
void GameEventPostTackle(Object_80039F5C *p, Object_80039F5C *pOther);
void PlyrCtrlAssignPad(Object_80039F5C *p, int port);
int PlayerMoveGetKind(Object_80039F5C *p);
void PlyrBallHandUpdate(Object_80039F5C *p);
int PlayerActionIsUserCatch(Object_80039F5C *p);
int PlayerActionIsCatchBlocked(Object_80039F5C *p);
void fn_801039D8(Object_80039F5C *p);
int AssignEngageIsEngaged(Object_80039F5C *p);
Object_80039F5C *AssignFindNearestPlayer(Object_80039F5C *p, int team, unsigned char a, unsigned char count, float *pOut, int b);
void *BallGetCurrent(void);
int BallGetIndex(void *pBall);
void BallRelease(void *pBall, int a, int b);
void BallGiveToPlayer(void *pBall, Object_80039F5C *p);
Object_80039F5C *BallGetHolder(void *pBall);
Object_80039F5C *BallGetLastHolder(void *pBall);
Object_80039F5C *BallGetCurrentHolder(void);
Object_80039F5C *BallGetCurrentLastHolder(void);
Object_80039F5C *BallGetTarget(void *pBall);
void BallSetTarget(void *pBall, int a);
void BallSetCurrentTarget(int a);
void *BallFindHeldBy(Object_80039F5C *p);
void BallGetPosition(void *pBall, Vector_80039F5C *pOut);
void BallGetVelocity(void *pBall, Vector_80039F5C *pOut);
void BallSetVelocity(void *pBall, Vector_80039F5C *pVelocity);
unsigned int BallGetStateFrames(void *pBall);
void BallSetTransferKind(void *pBall, int a);
int BallGetTransferKind(void *pBall);
int BallGetLastToucher(void *pBall);
void BallKickUp(void *pBall, int a);
void BallLaunchWithVelocity(void *pBall, Vector_80039F5C *pVelocity, int a, float b, float c);
int BallIsContactRaised(void *pBall);
void BallSetSpinMode(void *pBall, int a);
void BallStateChange(void *pBall, int a, int b);
int BallStateGet(void *pBall, int *pOut);
int BallStateGetPrev(void *pBall, int *pOut);
void CamGameSetModeAll(int a);
void CamGameResumeAll(void);
void PassIconsHide(void);
void PassIconsClearReplayFlag(void);
int MiniGameIsEnabled(void);
int MiniGameGetType(void);
int TutorialIsActive(void);
void TutorialSetMoveDone(int a, int b);
float ScrmSpotGetLine(void);
void DriveLogEndDrive(void);
void DriveLogAddPlay(int a, short b, short c, int d, int e);
void DriveLogStampTime(void);
void ScrmChangePossession(int a);
int ScrmGetDown(void);
void ScrmSetDeadBallSpot(Point2_t pos);
int ScrmGetOffenseTeam(void);
int ScrmGetDefenseTeam(void);
int ScrmGetSnapOffense(void);
int ScrmGetSnapDefense(void);
void ScrmEndPlay(void);
int ScrmTestPlayFlag(int bit);
void ScrmSetPlayFlag(int bit, int on);
int ScrmClassifyPosition(void *pPos, float *pOut, int a);
void ScrmSetTackler(Object_80039F5C *p);
Object_80039F5C *ScrmGetTackler(void);
int ScrmIsNotReplay(void);
float ScrmGetSidelineX(void);
float ScrmGetGoalLineY(void);
float ScrmGetDistanceToBounds(Point2_t *pPos);
void BannerClear(int a);
int BannerIsActive(int a);
void BannerSetText(int a, int b, const char *pText);
void HudShowAlert(const char *pText);
void HudShowCallout(const char *pText);
int CharSkelGetJointByName(void *p, const char *pName);
int MathArcTan2(float y, float x);
int MathAngleDiff(int a, int b);
void Vec2FromAngle(Point2_t *pOut, int angle, float length);
void Vec3Scale(Vector_80039F5C *pOut, Vector_80039F5C *pV, float scale);
void Vec2Sub(void *pOut, void *pA, void *pB);
float Vec3DistanceSqr(Vector_80039F5C *pA, Vector_80039F5C *pB);
float SyncRandGetFloat(int stream);

int PossIsCatchInBounds(Object_80039F5C *p);
int PossCanFumble(Object_80039F5C *p);
float PossCalcHitFactor(Object_80039F5C *p);
void PossFumble(Object_80039F5C *p);
void PossReleaseBall(Object_80039F5C *p);
void PossStartFumble(void);
void PossGiveBall(Object_80039F5C *p, void *pBall);
void PossLogBallResult(Object_80039F5C *p);
int PossCheckDownedBall(Object_80039F5C *p);
int ScrmCarrierInEndZone(Object_80039F5C *p, Vector_80039F5C *pPos);
int CatchAnimIsSidelineRecord(int handle);
float ScrmGetEndLineY(void);
int BallIsClearOfHands(void *pBall);
int ChallengeIsActive(void);
void ChallengePostOutcome(void);
Object_80039F5C *PlyrRefGetPlayer(int *pRef);
int GameClockUpdate(int a);
void GameClockSetPeriod(int state);
void GameClockStartTimer(int index, int a);
void GameClockStopTimer(int index);
void GameClockSetTimer(int index, int value);
int GameClockGetTimerStart(int index);
int GameClockIsTimerRunning(int index);
void GamePlaySetMode(int a, float b);
int PenaltyCallGetKind(int a);
int PenaltyCallHasDefenseFoul(void);
int PostPlayIsReplayAllowed(void *pHandle);
void PostPlaySetShortDelay(void *pHandle);
int PracticeIsActive(void);
void ScrmStartPlay(void);
int ScrmCanSnap(void);
int ScrmGetTeamScore(int team);
int ScrmGetWinner(void);
int ScrmIsTimed(void);
void *SyncStateGetData(void *pHandle);
void ClockRuleSetFlags(unsigned int mask);
unsigned int ClockRuleTestFlags(unsigned int mask);
void ClockRuleClearFlags(unsigned int mask);
void ClockRuleSetStopMode(void);
int ClockRuleCanEndPeriod(void);
unsigned char ClockRuleIsEndHeld(void);
void DriveLogClearSaved(void);
int DriveLogGetElapsed(void);
int DriveLogGetPlayerNum(int id);
int ScrmGetPlayTurnovers(void);
void ScrmStatAddDriveStart(unsigned short a, short b);
void ScrmStatAddLongPlay(unsigned short a);
int DbFnigWriteBlock(int tag, void *data);
}

#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

float _Poss_fSpotPad = 0.075f;
float _Poss_fSpotPadHandoff = 0.12f;
int _Poss_aiSpotJoints[11] = {6, 2, 5, 1, 24, 18, 22, 16, 21, 15, 26};

unsigned char _Poss_bAllowCatch = 1;
unsigned char _Poss_bMissArmed = 0;
int _Poss_iMissedCatchId = 0;

extern "C" {
void PossCalcBallSpot(Object_80039F5C *p, void *pBall, Point2_t *pOut, int a)
{
    Vector_80039F5C ballPos;
    unsigned char unknown;
    int handle;

    BallGetPosition(pBall, &ballPos);
    pOut->mX = ballPos.mX;
    pOut->mY = ballPos.mY;
    if (p == 0) {
        return;
    }
    CatchAnimUnpackHandle(p->mpState->mUnknown1, p->mpState->mUnknown2, &unknown, &handle);
    if (!(p->mMotion.mPos.mZ > 0.0f)) {
        Vector_80039F5C left;
        Vector_80039F5C right;
        Vector_80039F5C joint;
        Vector_80039F5C extra;
        float onSide;
        float limit;
        int leftDown;
        int rightDown;
        int handoff;
        unsigned char i;

        pOut->mX = 0.0f;
        pOut->mY = p->mMotion.mPos.mY;
        PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "lball"), &left, 0);
        PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "rball"), &right, 0);
        if (a == 0) {
            limit = p->mUnknown768 * 0.1275f;
        } else {
            limit = 10.0f;
        }
        if (p->mpState->mId == 0x1C && CatchAnimIsSidelineRecord(handle) == 1) {
            limit += 0.03f;
        }
        if (!(left.mZ > limit)) {
            pOut->mX = left.mX;
            pOut->mY = left.mY;
            leftDown = 1;
        } else {
            leftDown = 0;
        }
        if (!(right.mZ > limit)) {
            rightDown = 1;
            if (fabsf(right.mX) > fabsf(pOut->mX)) {
                pOut->mX = right.mX;
            }
            if (fabsf(right.mY) > fabsf(pOut->mY)) {
                pOut->mY = right.mY;
            }
        } else {
            rightDown = 0;
        }
        if (!leftDown && !rightDown) {
            pOut->mX = p->mMotion.mPos.mX;
            pOut->mY = p->mMotion.mPos.mY;
        }
        handoff = BallGetTransferKind(pBall);
        if (handoff != 0 && handoff != 4) {
            int leftHit;
            int result;
            int region;

            if (!leftDown && !rightDown) {
                pOut->mX = 0.0f;
                pOut->mY = CLAMP(pOut->mY, -ScrmGetEndLineY(), ScrmGetEndLineY());
            }
            leftHit = leftDown || handoff == 2;
            rightDown = rightDown || handoff == 3;
            if (leftHit || rightDown) {
                handoff = 4;
            } else {
                PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "lknee"), &left, 0);
                PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "rknee"), &right, 0);
                if (left.mZ <= 0.18f) {
                    handoff = 4;
                    if (fabsf(left.mX) > fabsf(pOut->mX)) {
                        pOut->mX = left.mX;
                    }
                    if (fabsf(left.mY) > fabsf(pOut->mY)) {
                        pOut->mY = left.mY;
                    }
                }
                if (right.mZ <= 0.18f) {
                    handoff = 4;
                    if (fabsf(right.mX) > fabsf(pOut->mX)) {
                        pOut->mX = right.mX;
                    }
                    if (fabsf(right.mY) > fabsf(pOut->mY)) {
                        pOut->mY = right.mY;
                    }
                }
            }
            if (pOut->mX < 0.0f) {
                pOut->mX -= _Poss_fSpotPadHandoff;
            } else {
                pOut->mX += _Poss_fSpotPadHandoff;
            }
            if (pOut->mY < 0.0f) {
                pOut->mY -= _Poss_fSpotPadHandoff;
            } else {
                pOut->mY += _Poss_fSpotPadHandoff;
            }
            result = ScrmClassifyPosition(pOut, (float *)&region, 0);
            if (result == 3) {
                result = ScrmClassifyPosition(pOut, (float *)&region, 0);
            }
            if (result == 2 || result == 0 || result == 1) {
                BallSetTransferKind(pBall, handoff);
                if (handoff == 4) {
                    BallGetPosition(BallGetCurrent(), &joint);
                    if (joint.mY > ScrmGetGoalLineY() && p->mIdBytes[2] == ScrmGetOffenseTeam()) {
                        p->mFlags |= 0x800000;
                    }
                }
            }
            return;
        }
        if (pOut->mX < 0.0f) {
            pOut->mX -= _Poss_fSpotPad;
        } else {
            pOut->mX += _Poss_fSpotPad;
        }
        if (pOut->mY < 0.0f) {
            pOut->mY -= _Poss_fSpotPad;
        } else {
            pOut->mY += _Poss_fSpotPad;
        }
        if (leftDown || rightDown) {
            return;
        }
        if (fabsf(pOut->mX) < ScrmGetSidelineX()) {
            return;
        }
        if (fabsf(ballPos.mX) >= ScrmGetSidelineX()) {
            return;
        }
        onSide = right.mZ;
        if (onSide > left.mZ) {
            onSide = left.mZ;
        }
        for (i = 0; i <= 10; i++) {
            PlyrGetJointWorldPos(p, _Poss_aiSpotJoints[i], &joint, &extra);
            if (joint.mZ < onSide) {
                onSide = joint.mZ;
            }
        }
        if (onSide <= p->mUnknown768 * 0.165f) {
            return;
        }
        if (fabsf(ballPos.mX) < fabsf(pOut->mX)) {
            pOut->mX = ballPos.mX;
        }
        if (ballPos.mY > pOut->mY) {
            pOut->mY = ballPos.mY;
        }
    } else if (fabsf(p->mMotion.mPos.mX) < fabsf(pOut->mX)) {
        pOut->mX = p->mMotion.mPos.mX;
    }
}


int PossTestCarrierBall(Object_80039F5C *p)
{
    int result = 0;

    if (p == BallGetCurrentHolder()) {
        Vector_80039F5C pos;

        BallGetPosition(BallGetCurrent(), &pos);
        result = ScrmCarrierInEndZone(p, &pos);
    }
    return result;
}

int PossIsCatchInBounds(Object_80039F5C *p)
{
    float zoneInfo;
    Point2_t point;

    if (!GamebreakerGetPickFlag(p->mId >> 8 & 0xFF)) {
        return 0;
    }
    if (GamebreakerGetPickFlag(p->mId >> 8 & 0xFF) == 2) {
        return 1;
    }
    if (ScrmClassifyPosition(&p->mMotion.mPos, &zoneInfo, 0) > 2) {
        return 0;
    }
    Vec2FromAngle(&point, p->mMotion.mFacing, 4.0f);
    Vec2Add(&point, &point, &p->mMotion.mPos);
    if (ScrmClassifyPosition(&point, &zoneInfo, 0) > 2) {
        return 0;
    }
    Vec2FromAngle(&point, p->mMotion.mUnknown32, 4.0f);
    Vec2Add(&point, &point, &p->mMotion.mPos);
    return ScrmClassifyPosition(&point, &zoneInfo, 0) <= 2;
}

int PossCanFumble(Object_80039F5C *p)
{
    int allowed = 1;
    void *pBall = BallFindHeldBy(p);
    int handoff = BallGetTransferKind(pBall);

    if (BallStateGetPrev(pBall, 0) == 4) {
        if (!handoff) {
            if (ScrmGetSnapDefense() == (p->mId >> 8 & 0xFF)) {
                allowed = BallGetStateFrames(pBall) > 0x13;
            }
        } else {
            allowed = 0;
        }
    }
    if (GamebreakerGetFumbleFlag(p->mId >> 8 & 0xFF) == 2) {
        allowed = 0;
    }
    if (AnimStGetCurrentState(p->mpUnknown792) == 0xEA) {
        allowed = 0;
    }
    if ((p->mId >> 8 & 0xFF) == ScrmGetOffenseTeam() && p == BallGetCurrentHolder() && p->mMotion.mPos.mY >= ScrmGetGoalLineY()) {
        allowed = 0;
    }
    return allowed;
}

float PossCalcHitFactor(Object_80039F5C *p)
{
    float factor = 0.0f;
    float timing;
    void *pBall = BallGetCurrent();
    unsigned int frames;
    Block_80170374 *pBlock;
    int unknown;
    int handle;
    int slot;

    if (BallGetHolder(pBall)) {
        frames = BallGetStateFrames(pBall);
    } else {
        frames = 0;
    }
    if (frames < 10) {
        timing = (10 - frames) * 0.1f;
        timing = timing * 0.85f + 0.15f;
    } else {
        timing = 0.0f;
    }
    pBlock = &p->mUnknown560;
    CatchAnimUnpackHandle(p->mpState->mUnknown1, p->mpState->mUnknown2, &unknown, &handle);
    slot = handle;
    if (p->mpState->mId == 0x1C) {
        CatchAnimGetSide(slot);
    }
    if (p->mUnknown560.mFlags.mBytes[0]) {
        switch (pBlock->mUnknown54) {
        case 0:
            factor = 0.2f;
            break;
        case 1:
        case 3:
            factor = 0.45f;
            break;
        case 2:
        case 4:
        case 9:
        case 10:
            factor = 0.65f;
            break;
        default:
            factor = 0.0f;
            break;
        }
    }
    factor *= p->mUnknown560.mUnknown28 / (gPlyrMoveFwdSpeed * 100621.117f) * 0.85f + 0.15f;
    if (pBlock->mFlags.mAll & 0xC0000) {
        factor = 0.87f;
    } else if (pBlock->mFlags.mBytes[1] & 1 || pBlock->mFlags.mBytes[1] & 2) {
        factor = 0.7f;
    } else if (pBlock->mFlags.mAll & 0x300000) {
        factor = 0.5f;
    }
    return factor * timing;
}

void PossClassifyCatch(Object_80039F5C *p, int *pFlags, int *pAngle, int move, int handle)
{
    Vector_80039F5C velocity;

    BallGetVelocity(BallGetCurrent(), &velocity);
    *pAngle = 0;
    *pFlags = 0;
    switch (AnimStGetCurrentState(p->mpUnknown792)) {
    case 0x43:
    case 0xE1:
    case 0xE3:
        if (p->mpState->mId == 0x1C) {
            int kind = CatchAnimGetType(handle);

            if (kind != 6 && kind != 7) {
                if (CatchAnimGetSide(handle) != 2
                    && ((CatchAnimGetSide(handle) == 0 && (move == 9 || move == 4 || move == 3))
                        || (CatchAnimGetSide(handle) == 1 && (move == 10 || move == 2 || move == 1)))) {
                    *pFlags = 0x100;
                } else {
                    *pFlags = 0;
                }
            } else {
                *pFlags = 0x100;
                if (kind == 7) {
                    ReplayEventInWindow(gpReplay, 0x2A);
                }
            }
            int ballAngle = MathArcTan2(velocity.mY, velocity.mX);
            int backAngle = p->mMotion.mFacing - 0x800000;

            *pAngle = ballAngle - backAngle;
            *pAngle += CatchAnimGetAngle(handle);
            *pAngle = MathAngleDiff(*pAngle, 0);
        } else {
            *pFlags = 0x100;
        }
        break;
    case 0x44:
        if ((ScrmGetDefenseTeam() != (p->mId >> 8 & 0xFF) || ScrmTestPlayFlag(0)) && p->mpState->mUnknown2 == 1) {
            *pFlags = 0x10;
            *pAngle = MathAngleDiff(MathArcTan2(velocity.mY, velocity.mX) + 0x800000, p->mMotion.mFacing);
        } else {
            *pFlags = 0x100;
        }
        break;
    case 0x46:
        *pFlags = 0x10;
        break;
    default:
        *pFlags = 0x100;
        break;
    }
    if (_Poss_bAllowCatch == 0) {
        *pFlags = 0x100;
    }
}

void PossCalcBallTerms(Object_80039F5C *p, float *pA, float *pB, int angle)
{
    Vector_80039F5C velocity;

    *pB = 0.0f;
    *pA = 0.0f;
    BallGetVelocity(BallGetCurrent(), &velocity);
    *pB = (Vec2Magnitude(&velocity) - 0.19f) * 3.3333333f;
    *pB = *pB < 0.0f ? 0.0f : (*pB > 1.0f ? 1.0f : *pB);
    *pA = (angle - 0x200000) / 6291456.0f;
    *pA = *pA < 0.0f ? 0.0f : (*pA > 1.0f ? 1.0f : *pA);
}

unsigned short PossApplyCoverage(Object_80039F5C *p, float *pChance)
{
    float pressure = 0.0f;
    unsigned short count = 0;
    unsigned short i = 0;
    unsigned int n = ScrmGetTeamPlayerCount((p->mId >> 8 & 0xFF) ^ 1);

    for (; i < n && count <= 3; i++) {
        Object_80039F5C *pOther = PlyrGet((p->mId >> 8 & 0xFF) ^ 1, i);

        if (Vec2Distance(&pOther->mMotion.mPos, &p->mMotion.mPos) < 2.5f && !AssignEngageIsEngaged(pOther)) {
            short *pRatings = pOther->mRatings;
            float value = (pRatings[8] + pRatings[5] / 2) / 382.0f;
            unsigned int state;

            switch (pOther->mUnknown2916) {
            case 0xD:
            case 0xE:
            case 0xF:
            case 0x10:
            case 0x11:
            case 0x12:
                break;
            default:
                value *= 0.5f;
                break;
            }
            value *= 0.1f;
            state = pOther->mpState->mId;
            if (pOther->mFlags & 0x4000) {
                state = 0x18;
            }
            switch (state) {
            case 0x13:
            case 0x14:
            case 0x15:
            case 0x16:
            case 0x28:
            case 0x55:
            case 0x5C:
                value *= 0.75f;
            case 5:
            case 0xC:
            case 0x17:
            case 0x18:
            case 0x1C:
            case 0x58:
                count++;
                break;
            default:
                value = 0.0f;
                break;
            }
            pressure += value;
        }
    }
    if (count > 1) {
        pressure *= count * 0.5f - 0.5f + 1.0f;
    }
    *pChance -= *pChance * pressure;
    if (count == 0) {
        if ((p->mId >> 8 & 0xFF) == ScrmGetSnapOffense()) {
            *pChance += 0.7f;
        } else {
            *pChance += p->mRatings[8] / 255.0f * 0.1f;
        }
    }
    return count;
}

float PossCalcCatchChance(Object_80039F5C *p, Object_80039F5C *pReceiver, int flags, int angle)
{
    int offense = ScrmGetOffenseTeam() == (p->mId >> 8 & 0xFF);
    Vector_80039F5C velocity;
    float a;
    float b;
    int rating;
    float scale;
    float chance;

    BallGetVelocity(BallGetCurrent(), &velocity);
    PossCalcBallTerms(p, &a, &b, angle);
    if (MiniGameGetType() == 1) {
        rating = p->mRatings[8] >= p->mRatings[3] ? p->mRatings[8] : p->mRatings[3];
    } else if ((p->mId >> 8 & 0xFF) == ScrmGetOffenseTeam()) {
        rating = p->mRatings[3];
    } else {
        rating = p->mRatings[8];
    }
    scale = rating;
    scale /= 255.0f;
    if (offense || MiniGameGetType() == 1) {
        chance = 0.3f + (1.05f - 0.3f) * scale;
    } else if ((ScrmTestPlayFlag(0xB) || ScrmTestPlayFlag(0xC)) && velocity.mZ < 0.0f) {
        chance = 0.25f + 0.55f * scale;
    } else {
        chance = 0.25f + 0.25f * scale;
    }
    if (rating >= 191.25f) {
        chance += 0.1f;
    }
    if (PlayerActionIsUserCatch(p)) {
        chance += 0.15f;
    }
    PossApplyCoverage(p, &chance);
    chance -= PossCalcHitFactor(p) * 0.3f;
    if (offense ? GamebreakerGetCatchFlag(p->mId >> 8 & 0xFF) == 2 && GamebreakerIsPlayer(p->mId >> 8 & 0xFF, p)
                : GamebreakerGetPickFlag(p->mId >> 8 & 0xFF) == 2 && GamebreakerIsPlayer(p->mId >> 8 & 0xFF, p)) {
        chance = chance < 1.0f ? 1.0f : chance;
    }
    if (MiniGameGetType() == 1) {
        chance = GameSkillOffsetCatchChance(p, chance);
    } else if (offense) {
        chance = GameSkillBoostCatchChance(p->mId >> 8 & 0xFF, chance);
    } else {
        chance = GameSkillScaleCatchChance(p, chance);
    }
    if (PlyrCtrlGetTeamPad(p->mId >> 8 & 0xFF) != 0xFF && TutorialIsActive() && !MiniGameIsEnabled()) {
        chance = 1.0f;
    }
    chance = chance < 0.0f ? 0.0f : (chance > 1.0f ? 1.0f : chance);
    return chance;
}

int PossIsWristNearJoint(void *pUnused, Object_80039F5C *p, int right)
{
    int result = 1;
    Vector_80039F5C wrist;
    Vector_80039F5C a;
    Vector_80039F5C b;

    if (right) {
        PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "rwrist"), &wrist, 0);
        PlyrGetJointBallTransform(p, &a, &b, 0x12);
    } else {
        PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "lwrist"), &wrist, 0);
        PlyrGetJointBallTransform(p, &a, &b, 0x18);
    }
    if (Vec3DistanceSqr(&wrist, &a) > 0.09f) {
        result = 0;
    }
    return result;
}

void PossEndIncompletePass(void)
{
    if (GamePlayGetMode() == 3) {
        void *pBall = BallGetCurrent();
        Vector_80039F5C pos;
        Object_80039F5C *pReceiver;
        Record_800B15FC *pRecord;

        BallGetPosition(pBall, &pos);
        pReceiver = BallGetTarget(pBall);
        pRecord = GameEventNewRecord();
        pRecord->mUnknown14 = 0x15;
        pRecord->mUnknownC = pos.mX;
        pRecord->mUnknown10 = pos.mY;
        if (pReceiver) {
            pRecord->mUnknown4 = pReceiver->mMotion.mPos.mX;
            pRecord->mUnknown8 = pReceiver->mMotion.mPos.mY;
            if (pReceiver->mMotion.mPos.mY < pos.mY && !ScrmTestPlayFlag(0xC) && !ScrmTestPlayFlag(0xB)) {
                SndgSpchSetPlayFlags(0x20);
            }
        } else {
            pRecord->mUnknown4 = pos.mX;
            pRecord->mUnknown8 = pos.mY;
        }
        pRecord->mUnknown0 = BallGetLastToucher(pBall);
        GameEventCommit();
        BallSetCurrentTarget(0);
        ScrmEndPlay();
    }
}

int PossTryCatch(void *pBall, Object_80039F5C *p, unsigned int move)
{
    int handle = 0xFFFF;
    int unknown;
    Object_80039F5C *pReceiver = 0;
    int caught = 0;
    int flags;
    int angle;
    Vector_80039F5C pos;

    if (pBall == BallGetCurrent() || MiniGameGetType() == 1) {
        if ((p->mId & 0xFF) == 1) {
            float chance;

            if (p->mpState->mId == 0x1C) {
                CatchAnimUnpackHandle(p->mpState->mUnknown1, p->mpState->mUnknown2, &unknown, &handle);
            }
            if (BallStateGet(pBall, 0) == 4 && !ScrmTestPlayFlag(0xB) && !ScrmTestPlayFlag(0xC)) {
                pReceiver = BallGetLastHolder(pBall);
            }
            PossClassifyCatch(p, &flags, &angle, move, handle);
            if (flags <= 0xFF) {
                chance = PossCalcCatchChance(p, pReceiver, flags, angle);
                if (ScrmGetOffenseTeam() == (p->mId >> 8 & 0xFF)) {
                    if (PlayerActionIsCatchBlocked(p)) {
                        chance = 0.0f;
                        if (PlyrReachIsActive(p)) {
                            PlyrReachHoldWrists(p);
                        }
                    }
                    if (SyncRandGetFloat(0) < chance) {
                        caught = 1;
                    } else {
                        _Poss_iMissedCatchId = p->mId;
                    }
                } else if (PossIsCatchInBounds(p) == 1 && SyncRandGetFloat(0) < chance) {
                    caught = 1;
                } else {
                    _Poss_iMissedCatchId = p->mId;
                }
            } else if (ScrmGetDefenseTeam() == (p->mId >> 8 & 0xFF)) {
                switch (move) {
                case 0:
                case 1:
                case 2:
                case 3:
                case 4:
                case 9:
                case 10:
                    switch (p->mpState->mId) {
                    case 5:
                    case 0xC:
                    case 0x1C:
                    case 0x5E:
                        _Poss_iMissedCatchId = p->mId;
                        break;
                    }
                    break;
                }
            }
        }
    } else {
        caught = _Poss_bAllowCatch;
    }
    if (caught == 1) {
        SndgEventPostBallContact(p, pBall);
        PossGiveBall(p, pBall);
        BallSetTarget(pBall, 0);
        if (handle == 0xFFFF || !CatchAnimIsSpecialRecord(handle)) {
            BallGetPosition(pBall, &pos);
        }
        CamGameSetModeAll(1);
    } else {
        SndgEventPostBallValue(p, pBall);
    }
    return caught;
}

int PossTryReceivePitch(void *pBall, Object_80039F5C *p)
{
    int caught = 0;
    Record_8011F518 *pPitch = AssignPlayInfoGetPassRecord();

    if (pBall == BallGetCurrent() && !ScrmIsNotReplay()) {
        Object_80039F5C *pReceiver = BallGetTarget(pBall);

        if (pReceiver == p || (p->mId >> 8 & 0xFF) == ScrmGetDefenseTeam()) {
            if (p->mpState->mId == 0x1C || p->mpState->mId == 0x44
                || (pPitch->mUnknown4 != 0xB && pPitch->mUnknown4 != 9 && (p->mId >> 8 & 0xFF) == ScrmGetOffenseTeam())) {
                caught = 1;
                PlyrOverlayAnimNotify(p, 8, 0);
            }
        } else if (pReceiver && (pReceiver->mId >> 8 & 0xFF) == (p->mId >> 8 & 0xFF)) {
            return 1;
        }
    } else if (BallGetTarget(pBall) == p) {
        caught = 1;
    } else if (ScrmIsNotReplay() && (p->mId & 0xFF) == 1) {
        return 1;
    }
    if (caught == 1) {
        SndgEventPostBallContact(p, pBall);
        Object_80039F5C *pPasser = BallGetCurrentLastHolder();

        AudmonEventPostId(0x1E, &p->mMotion.mPos, p->mId, 0, (p->mId >> 8 & 0xFF) == (pPasser->mId >> 8 & 0xFF), 0);
        PossGiveBall(p, pBall);
        PossLogBallResult(p);
    } else {
        SndgEventPostBallValue(p, pBall);
    }
    return caught;
}

void PossTryJarBall(Object_80039F5C *p)
{
    void *pBall = 0;
    float chance = 0.0f;
    int hit = 0;
    Object_80039F5C *pHitter = 0;
    int contact;
    float ratingScale;

    switch (AnimStGetCurrentState(p->mpUnknown792)) {
    case 0x5F:
    case 0xA4:
    case 0xAC:
    case 0xAD:
    case 0xAE:
    case 0xAF:
    case 0xB5:
        hit = 1;
    case 0xC4:
    case 0xC5:
        contact = 1;
        break;
    default:
        contact = 0;
        break;
    }
    if (!ScrmIsNotReplay() && ScrmGetSnapOffense() == (p->mId >> 8 & 0xFF)) {
        pBall = BallFindHeldBy(p);
        if (BallStateGetPrev(pBall, 0) == 4 && contact) {
            chance = 0.1f;
            ratingScale = p->mRatings[3];
            ratingScale /= 255.0f;
            ratingScale *= 0.75f;
            chance -= ratingScale * chance;
            if (p->mUnknown1160.mUnknown53) {
                chance = GameSkillScaleJarChance(p->mId >> 8 & 0xFF, chance);
            }
            if (p->mUnknown1160.mUnknown54) {
                chance *= 1.5f;
            }
            if (hit && (pHitter = PlyrRefGetPlayer(&p->mUnknown336)) != 0) {
                float hitterScale = pHitter->mRatings[5];

                hitterScale *= 0.5f;
                hitterScale /= 127.5f;
                hitterScale *= 0.75f;
                chance += chance * hitterScale;
                if (AnimStGetCurrentState(p->mpUnknown792) == 0x5F && pHitter->mUnknown1218 == 2) {
                    Vector_80039F5C toBall;
                    Point2_t toHitter;
                    int ballAngle;

                    Vec2Sub(&toHitter, &pHitter->mMotion.mPos, &p->mMotion.mPos);
                    BallGetPosition(pBall, &toBall);
                    toBall.mZ = 0.0f;
                    Vec2Sub(&toBall, &toBall, &p->mMotion.mPos);
                    ballAngle = MathArcTan2(toBall.mY, toBall.mX);
                    if (MathAngleDiff(ballAngle, MathArcTan2(toHitter.mY, toHitter.mX)) <= 0x300000) {
                        chance *= 3.0f;
                    }
                }
            }
            chance = GameSkillAdjustJarChance(p->mId >> 8 & 0xFF, chance);
            if (BallGetStateFrames(pBall) <= 0x13) {
                unsigned int frames = 20 - BallGetStateFrames(pBall);
                float perFrame = chance * 0.05f;

                chance = perFrame * frames;
            } else {
                chance = 0.0f;
            }
        }
    }
    if ((GamebreakerGetCatchFlag(p->mId >> 8 & 0xFF) != 2 && chance != 0.0f && SyncRandGetFloat(0) < chance)
        || (pHitter && !GamebreakerGetFumbleFlag(p->mId >> 8 & 0xFF) && GamebreakerIsPlayer(pHitter->mId >> 8 & 0xFF, pHitter))) {
        int unknown;
        int state = BallStateGetPrev(pBall, &unknown);

        PossReleaseBall(p);
        if (state == 4 && !ScrmTestPlayFlag(0xB) && !ScrmTestPlayFlag(0xC)) {
            Record_800B15FC *pRecord;

            ScrmSetPlayFlag(0xC, 1);
            pRecord = GameEventNewRecord();
            PlyrRefSetPlayer(p, &pRecord->mUnknown0);
            pRecord->mUnknownC = p->mMotion.mPos.mX;
            pRecord->mUnknown10 = p->mMotion.mPos.mY;
            pRecord->mUnknown14 = 0x24;
            pRecord->mUnknown4 = 1;
            GameEventCommit();
        }
        BallStateChange(pBall, state, unknown);
        BallKickUp(pBall, 1);
        BallSetSpinMode(pBall, 3);
    }
}

void PossFumble(Object_80039F5C *p)
{
    int cleared = 0;

    PossReleaseBall(p);
    if ((p->mFlags & 0x10000) || p->mpState->mId == 0x10) {
        StyleTrackerOnFumble(p, ScrmGetDefenseTeam());
    }
    if ((p->mFlags & 0x10800) == 0x10000) {
        if (!ScrmGetTackler()) {
            ScrmSetTackler(PlyrRefGetPlayer(&p->mUnknown560.mUnknown48));
        }
        cleared = 1;
        GameEventPostTackle(p, ScrmGetTackler());
        p->mFlags &= ~0x10000;
    }
    PossStartFumble();
    if (cleared) {
        ScrmSetTackler(0);
    }
}

void PossTryFumble(Object_80039F5C *p, Object_80039F5C *pTackler)
{
    unsigned int chance = 0;
    Block_801718E8 *pBlock = 0;
    int forced = 0;

    if (MiniGameGetType() == 0 && BallGetCurrentHolder() == p && !ScrmIsNotReplay()
        && ((p->mFlags & 0x10000) || p->mpState->mId == 0x10) && !p->mUnknown1219) {
        forced = 1;
    }
    if (CheatFlagsIsSet(0x17) && !GameModeTypeGet()) {
        forced = 1;
    }
    if (!GamebreakerGetFumbleFlag(p->mId >> 8 & 0xFF) && pTackler && GamebreakerIsPlayer(pTackler->mId >> 8 & 0xFF, pTackler)) {
        forced = 1;
    }
    if (!PossCheckDownedBall(p) && !ScrmIsNotReplay() && PossCanFumble(p)) {
        int eligible = 1;
        void *pBall = BallFindHeldBy(p);
        int handoff = BallGetTransferKind(pBall);
        int unknown;
        int state;

        if (p->mpState->mId == 0x10) {
            unsigned char result = p->mUnknown392;

            if (result != 0 && result != 3) {
                eligible = result == 5;
            }
            if (p->mUnknown1219) {
                eligible = 0;
            }
        }
        if (CheatFlagsIsSet(0x18) && !GameModeTypeGet()) {
            forced = 0;
            eligible = 0;
        }
        if (eligible) {
            int style;
            unsigned char styling;

            chance = 0;
            if (p->mpState->mId == 0x10 && pTackler == PlyrRefGetPlayer(&p->mUnknown336) && pTackler->mUnknown1218 == 2) {
                Vector_80039F5C toBall;
                Point2_t toTackler;
                int ballAngle;
                int angle;

                Vec2Sub(&toTackler, &pTackler->mMotion.mPos, &p->mMotion.mPos);
                BallGetPosition(pBall, &toBall);
                toBall.mZ = 0.0f;
                Vec2Sub(&toBall, &toBall, &p->mMotion.mPos);
                ballAngle = MathArcTan2(toBall.mY, toBall.mX);
                angle = MathAngleDiff(ballAngle, MathArcTan2(toTackler.mY, toTackler.mX));
            }
            style = PlayerMoveGetKind(p);
            styling = style == 1 || style == 2;
            if (!styling && p->mpState->mId == 0x10) {
                styling = p->mUnknown360;
            }
            if (styling && AnimStGetCurrentState(p->mpUnknown792) == 0xE3) {
                styling = 0;
            }
            if (styling) {
                if (GameSkillGetTeamLevel(!(p->mId >> 8 & 0xFF)) == 0) {
                    chance += 5;
                } else {
                    chance += 65;
                }
            }
            if (pTackler) {
                pBlock = &pTackler->mUnknown1160;
            }
            if (pBlock && pBlock->mUnknown52) {
                int behind = 0;

                if (p->mMotion.mPos.mY < ScrmGetBallSpot().mY) {
                    behind = 1;
                } else if (MathAngleDiff(p->mMotion.mFacing, pTackler->mMotion.mFacing) > 0x200000) {
                    behind = 1;
                }
                if (behind) {
                    chance += 30;
                }
                if (pTackler->mFlags & 0x400) {
                    TutorialSetMoveDone(0x29, 1);
                }
                pBlock->mUnknown52 = 0;
            }
            if (p->mFlags & 0x10000000) {
                if (p->mMotion.mPos.mY < ScrmGetBallSpot().mY) {
                    if (p->mpState->mId == 0x10 && !p->mUnknown1219
                        && MathAngleDiff(p->mMotion.mFacing, pTackler->mMotion.mFacing) <= 0x2AAAA9) {
                        chance += 10;
                    }
                }
            }
            chance = CatchUpAdjustFumbleChance(p->mId >> 8 & 0xFF, chance);
            GameSkillScaleFumbleChance(p, &chance);
            chance = chance > 95 ? 95 : chance;
        }
        if (forced || SyncRandGetRange(0, 100) < chance) {
            Record_8011F4F8 *pRequest;

            state = BallStateGetPrev(pBall, &unknown);
            pRequest = AssignPlayInfoGetBallRelease(BallGetIndex(pBall));
            if (handoff == 0 && (p->mFlags & 0x2000) && pRequest->mUnknownB) {
                fn_801039D8(p);
            } else if (handoff == 0) {
                PossFumble(p);
            } else {
                if (state == 4 && !ScrmTestPlayFlag(0xB) && !ScrmTestPlayFlag(0xC)) {
                    Record_800B15FC *pRecord;

                    ScrmSetPlayFlag(0xC, 1);
                    pRecord = GameEventNewRecord();
                    PlyrRefSetPlayer(p, &pRecord->mUnknown0);
                    pRecord->mUnknownC = p->mMotion.mPos.mX;
                    pRecord->mUnknown10 = p->mMotion.mPos.mY;
                    pRecord->mUnknown14 = 0x24;
                    GameEventCommit();
                }
                BallStateChange(pBall, state, unknown);
            }
        }
    }
}

void PossReleaseBall(Object_80039F5C *p)
{
    void *pBall = BallFindHeldBy(p);
    Vector_80039F5C velocity;

    BallRelease(pBall, 0, 0);
    BallGetVelocity(pBall, &velocity);
    if (Vec3Magnitude(&velocity) > 0.2f) {
        Vec3Scale(&velocity, &velocity, 0.5f);
        BallSetVelocity(pBall, &velocity);
    }
}

void PossStartFumble(void)
{
    void *pBall = BallGetCurrent();
    Object_80039F5C *pCarrier = BallGetCurrentLastHolder();
    Vector_80039F5C pos;
    Vector_80039F5C velocity;
    Record_800B15FC *pRecord;
    Object_80039F5C *pForcer;
    int anim;

    BallGetPosition(pBall, &pos);
    pRecord = GameEventNewRecord();
    pRecord->mUnknown14 = 0x12;
    pRecord->mUnknownC = pos.mX;
    pRecord->mUnknown10 = pos.mY;
    pForcer = ScrmGetTackler();
    PlyrRefSetPlayer(pForcer, &pRecord->mUnknown0);
    if (pForcer) {
        pRecord->mUnknown4 = (pForcer->mFlags & 0x400) != 0;
        GamebreakerOnEvent(0x10, pForcer->mId >> 8 & 0xFF, pForcer);
    }
    GameEventCommit();
    AudmonEventPostId(0x68, &pos, pCarrier->mId, 0, 0, 0);
    GamebreakerOnEvent(0xE, pCarrier->mId >> 8 & 0xFF, pCarrier);
    ScrmSetPlayFlag(0x14, 1);
    BallStateChange(pBall, 5, 1);
    BallGetVelocity(pBall, &velocity);
    velocity.mX = velocity.mX < -0.2f ? -0.2f : (velocity.mX > 0.2f ? 0.2f : velocity.mX);
    velocity.mY = velocity.mY < -0.1f ? -0.1f : (velocity.mY > 0.15f ? 0.15f : velocity.mY);
    velocity.mZ = velocity.mZ < -0.1f ? -0.1f : (velocity.mZ > 0.15f ? 0.15f : velocity.mZ);
    BallSetVelocity(pBall, &velocity);
    BallLaunchWithVelocity(pBall, &velocity, 1, 2.0f, 1.0f);
    CamGameSetModeAll(1);
    anim = AnimStGetCurrentState(pForcer ? pForcer->mpUnknown792 : pCarrier->mpUnknown792);
    if (MiniGameGetType() == 0) {
        switch (anim) {
        case 0xEA:
            HudShowCallout("Gimme That!");
            break;
        case 0xEE:
            HudShowCallout("Mine!");
            break;
        default:
            HudShowCallout("Fumble");
            break;
        }
    } else {
        switch (anim) {
        case 0xEA:
            HudShowAlert("Gimme That!");
            break;
        case 0xEE:
            HudShowAlert("Mine!");
            break;
        default:
            HudShowAlert("Fumble");
            break;
        }
    }
    PassIconsHide();
    PassIconsClearReplayFlag();
}

void PossGrabBall(Object_80039F5C *p)
{
    AudmonEventPostId(0x69, &p->mMotion.mPos, p->mId, (p->mId >> 8 & 0xFF) == ScrmGetOffenseTeam(), 0, 0);
    if (!ScrmIsNotReplay() && (p->mId >> 8 & 0xFF) == ScrmGetDefenseTeam()) {
        GamebreakerOnEvent(0xF, p->mId >> 8 & 0xFF, p);
    }
    PossGiveBall(p, BallGetCurrent());
    PossLogBallResult(p);
}

void PossGiveBall(Object_80039F5C *p, void *pBall)
{
    int stolen;
    int resolved;
    int result;
    int status;
    Message_800F01CC message;
    Point2_t pos;

    BallGiveToPlayer(pBall, p);
    stolen = 0;
    BallSetTarget(pBall, 0);
    resolved = 0;
    if ((p->mId & 0xFF) == 1) {
        PlyrBallHandUpdate(p);
    }
    p->mFlags = (p->mFlags | 0x2000000) & ~0x800000;
    result = BallStateGetPrev(pBall, &status);
    if ((p->mId >> 8 & 0xFF) == ScrmGetOffenseTeam()) {
        if (result == 4) {
            int special = AnimStGetCurrentState(p->mpUnknown792) == 0xE1;
            StyleTrackerSetCatchFlags(PlayerActionIsUserCatch(p), special, PlayerMoveGetKind(p));
            GamebreakerOnEvent(7, p->mId >> 8 & 0xFF, p);
        }
        if (result == 3 && AssignPlayInfoGetPassRecord()) {
            StyleTrackerFinishPitch(ScrmGetOffenseTeam(), 0, 0);
        }
        if (result == 5 && status == 1) {
            StyleTrackerOnFumbleRecovery(p);
            ScrmGetDown();
            GameClockGetPeriod();
            ScrmSetPlayFlag(4, 0);
            PossCalcBallSpot(p, pBall, &pos, 0);
            PossCheckBallOut(pBall, &pos);
        }
    } else {
        stolen = 1;
        if (result == 5 && status == 1) {
            PossCalcBallSpot(p, pBall, &pos, 0);
            if (!PossCheckBallOut(pBall, &pos)) {
                stolen = 0;
            }
        }
        if (stolen) {
            if (result == 4) {
                if (MiniGameGetType() != 1) {
                    if (PlayerActionIsUserCatch(p)) {
                        HudShowAlert("User Pick");
                        StyleTrackerOnInterception(1, p);
                    } else {
                        HudShowAlert("Interception");
                        StyleTrackerOnInterception(0, p);
                    }
                }
                GamebreakerOnEvent(9, p->mId >> 8 & 0xFF, p);
                if (AnimStGetCurrentState(p->mpUnknown792) == 0xE1) {
                    AudmonEventPostId(0x37, &p->mpUnknown4->mUnknown4, p->mId, 0, 0, 0);
                }
                PossLogBallResult(p);
            } else if (result == 3) {
                if (PlayerActionIsUserCatch(p)) {
                    HudShowAlert("User Steal");
                    StyleTrackerFinishPitch(p->mId >> 8 & 0xFF, 1, 1);
                    ReplayEventAdd(gpReplay, 0x35, p, &p->mMotion.mPos, &p->mMotion.mFacing);
                } else {
                    StyleTrackerFinishPitch(p->mId >> 8 & 0xFF, 1, 0);
                    HudShowAlert("Stolen Pitch");
                }
                GamebreakerOnEvent(0xF, p->mId >> 8 & 0xFF, p);
                PossLogBallResult(p);
            } else {
                int offense;
                StyleTrackerOnFumbleRecovery(p);
                offense = ScrmGetSnapOffense();
                if (BannerIsActive(3)) {
                    BannerClear(5);
                    if ((p->mId >> 8 & 0xFF) == offense) {
                        BannerSetText(5, 0, "Offense Recovers");
                    } else {
                        BannerSetText(5, 0, "Defense Recovers");
                    }
                } else {
                    BannerClear(3);
                    if ((p->mId >> 8 & 0xFF) == offense) {
                        BannerSetText(3, 0, "Offense Recovers");
                    } else {
                        BannerSetText(3, 0, "Defense Recovers");
                    }
                }
            }
            ScrmSetPlayFlag(4, 0);
            ScrmChangePossession(1);
        }
    }
    if (result != 3) {
        if (result != 2) {
            resolved = 1;
        }
    } else {
        Record_8011F518 *pPitch = AssignPlayInfoGetPassRecord();
        if (pPitch->mUnknown4 == 0xB || pPitch->mUnknown4 == 9 || stolen) {
            resolved = 1;
        }
    }
    if (MiniGameGetType() == 1) {
        resolved = 0;
        if (PlyrStateQueueFind(0, p->mpState, 0x5F, 0xFFFF) == 0xFFFF) {
            memset(&message, 0, 4);
            message.mId = 0x5F;
            if (p->mpState->mId == 0x1C) {
                PlyrStateQueueInsertNext(0, p->mpState, &message, p);
            } else {
                PlyrStateQueueSet(0, p->mpState, &message, p);
            }
        }
    }
    if (resolved) {
        int i;
        int count;
        for (i = 0, count = ScrmGetActivePlayerCount(p->mId >> 8 & 0xFF); i < count; i++) {
            Object_80039F5C *pMate = PlyrGet(p->mId >> 8 & 0xFF, i);
            PlyrClearPendingMsg(pMate, 0);
            memset(&message, 0, 4);
            if (pMate == p) {
                message.mId = 1;
            } else if (MiniGameGetType()) {
                message.mId = 0x21;
            }
            switch (pMate->mpState->mId) {
            case 0x1F:
            case 0x21:
                if (pMate->mUnknown1032 != 4) {
                    PlyrStateQueueSet(0, pMate->mpState, &message, pMate);
                }
                break;
            case 0x20:
                if (pMate->mpState[1].mId == 0x21 || pMate->mpState[1].mId == 0x1F) {
                    break;
                }
            case 0x1C:
                PlyrStateQueueInsertNext(0, pMate->mpState, &message, pMate);
                break;
            default:
                PlyrStateQueueSet(0, pMate->mpState, &message, pMate);
                break;
            }
        }
    }
    if (!(p->mFlags & 0x400) && MiniGameGetType() && MiniGameGetType() != 1) {
        int port = PlyrCtrlGetTeamPad(p->mId >> 8 & 0xFF);
        if (port != 0xFF) {
            PlyrCtrlAssignPad(p, port);
        }
    }
    CamGameResumeAll();
    if (resolved) {
        DefCoverResetDefenders();
    }
}

void PossLogBallResult(Object_80039F5C *p)
{
    int mode = GamePlayGetMode();
    void *pBall;
    int unknown;
    int handle = 0xFFFF;
    int done = 0;

    if (mode == 3 && (pBall = BallFindHeldBy(p)) != 0) {
        Vector_80039F5C pos;
        Vector_80039F5C target;
        int status;
        int team;
        Record_800B15FC *pRecord;

        if (p->mpState->mId == 0x1C) {
            CatchAnimUnpackHandle(p->mpState->mUnknown1, p->mpState->mUnknown2, &unknown, &handle);
        }
        team = ScrmGetOffenseTeam();
        BallGetPosition(pBall, &pos);
        pRecord = GameEventNewRecord();
        PlyrRefSetPlayer(p, &pRecord->mUnknown0);
        pRecord->mUnknownC = pos.mX;
        pRecord->mUnknown10 = pos.mY;
        pRecord->mUnknown14 = 2;
        BallSetTransferKind(pBall, 0);
        switch (BallStateGetPrev(pBall, &status)) {
        case 4:
            if (team == (p->mId >> 8 & 0xFF)) {
                target.mX = p->mMotion.mPos.mX;
                target.mY = p->mMotion.mPos.mY;
                target.mZ = p->mMotion.mUnknown32;
                ReplayEventAdd(gpReplay, 3, p, &target, &p->mMotion.mFacing);
                pRecord->mUnknown14 = 6;
                if (p->mpState->mId == 0x1C) {
                    pRecord->mUnknown4 = CatchAnimGetType(handle);
                } else {
                    pRecord->mUnknown4 = 2;
                }
            } else {
                Object_80039F5C *pReceiver;
                ReplayEventAdd(gpReplay, 4, p, &p->mMotion.mPos, &p->mMotion.mFacing);
                pReceiver = BallGetLastHolder(pBall);
                if (pReceiver) {
                    PlyrOverlayAnimNotify(pReceiver, 0xA, 0);
                }
                ScrmSetPlayFlag(0x13, 1);
                pRecord->mUnknown14 = 0x14;
                if (p->mpState->mId == 0x1C) {
                    pRecord->mUnknown4 = CatchAnimGetType(handle);
                } else {
                    pRecord->mUnknown4 = 2;
                }
                DriveLogAddPlay(4, 0, 0, 0, 0);
                DriveLogEndDrive();
            }
            break;
        case 3:
            pRecord->mUnknown14 = 8;
            break;
        case 2:
            break;
        case 5:
            if (status == 1) {
                pRecord->mUnknown14 = 0x13;
                DriveLogStampTime();
            }
            break;
        }
        if (pRecord->mUnknown14 == 6 && ScrmTestPlayFlag(1)) {
            pRecord->mUnknown14 = 8;
        }
        {
            unsigned short kind = pRecord->mUnknown14;
            if (kind == 0x14 && handle != 0xFFFF && CatchAnimIsSpecialRecord(handle)) {
                ScrmGetBallSpot();
                pRecord = GameEventNewRecord();
                PlyrRefSetPlayer(p, &pRecord->mUnknown0);
                pRecord->mUnknownC = pos.mX;
                pRecord->mUnknown10 = pos.mY;
                pRecord->mUnknown14 = kind;
            }
        }
        if (pRecord->mUnknown14 != 2) {
            GameEventCommit();
            if (pRecord->mUnknown14 == 6) {
                StyleTrackerAwardCatch(p);
                TutorialSetMoveDone(0x2B, 1);
            }
            HotspotResolvePending(p);
        }
    }
    if (done) {
        ScrmEndPlay();
    }
}

int PossCheckBallOut(void *pBall, Point2_t *pPos)
{
    Object_80039F5C *pCarrier = 0;
    int done = 0;

    if (pBall == BallGetCurrent()) {
        Vector_80039F5C pos;
        int unknown;
        float zoneInfo;
        int state;
        int zone;
        Record_800B15FC *pRecord;

        state = BallStateGet(pBall, &unknown);
        zone = ScrmClassifyPosition(pPos, &zoneInfo, state == 5);
        if (zone > 2) {
            done = ScrmGetDistanceToBounds(pPos) <= -2.0f;
            done |= !BallIsContactRaised(pBall);
            switch (state) {
            case 4:
                if (!ScrmTestPlayFlag(3) && ScrmTestPlayFlag(1)) {
                    PossStartFumble();
                }
                break;
            case 1: {
                int mode = GamePlayGetMode();
                pCarrier = BallGetHolder(pBall);
                if (mode == 3) {
                    if (BallGetTransferKind(pBall) == 4) {
                        PossLogBallResult(pCarrier);
                        if (pPos->mY > ScrmGetGoalLineY() && fabs(pPos->mX) >= ScrmGetSidelineX()) {
                            pPos->mX = 0.0f;
                        }
                    } else if (BallGetTransferKind(pBall)) {
                        if (BallStateGetPrev(pBall, 0) == 4) {
                            BallGetPosition(pBall, &pos);
                            pRecord = GameEventNewRecord();
                            pRecord->mUnknown14 = 0x36;
                            pRecord->mUnknownC = pos.mX;
                            pRecord->mUnknown10 = pos.mY;
                            if (pCarrier) {
                                pRecord->mUnknown4 = pCarrier->mMotion.mPos.mX;
                                pRecord->mUnknown8 = pCarrier->mMotion.mPos.mY;
                            } else {
                                pRecord->mUnknown4 = pos.mX;
                                pRecord->mUnknown8 = pos.mY;
                            }
                            pRecord->mUnknown0 = BallGetLastToucher(pBall);
                            GameEventCommit();
                            pRecord = GameEventNewRecord();
                            pRecord->mUnknown14 = 0x15;
                            pRecord->mUnknownC = pos.mX;
                            pRecord->mUnknown10 = pos.mY;
                            if (pCarrier) {
                                pRecord->mUnknown4 = pCarrier->mMotion.mPos.mX;
                                pRecord->mUnknown8 = pCarrier->mMotion.mPos.mY;
                            } else {
                                pRecord->mUnknown4 = pos.mX;
                                pRecord->mUnknown8 = pos.mY;
                            }
                            pRecord->mUnknown0 = BallGetLastToucher(pBall);
                            GameEventCommit();
                        }
                    } else {
                        if (pPos->mY < ScrmGetGoalLineY() && fabs(pPos->mX) >= ScrmGetSidelineX()) {
                            pPos->mY = ScrmSpotGetLine();
                        }
                        if (pCarrier && pCarrier->mFlags & 0x10000000) {
                            int below = 0;
                            if (pPos->mY < ScrmGetBallSpot().mY) {
                                below = !ScrmTestPlayFlag(0);
                            }
                            if (below) {
                                Record_800B15FC *pEntry;
                                Object_80039F5C *pOpponent;
                                int other;
                                float dist;

                                pEntry = GameEventNewRecord();
                                pEntry->mUnknown14 = 0x3C;
                                other = (pCarrier->mId >> 8 & 0xFF) ^ 1;
                                pOpponent = AssignFindNearestPlayer(pCarrier, other, 0, ScrmGetTeamPlayerCount(other), &dist, 0);
                                PlyrRefSetPlayer(pOpponent, &pEntry->mUnknown0);
                                if (pOpponent) {
                                    pEntry->mUnknown4 = pOpponent->mUnknown8 != 0xFF;
                                }
                                PlyrRefSetPlayer(pCarrier, &pEntry->mUnknown8);
                                GameEventCommit();
                            }
                        }
                    }
                }
                done = 1;
                break;
            }
            case 5:
                break;
            }
            if (!ScrmTestPlayFlag(3)) {
                ScrmSetPlayFlag(3, 1);
                ScrmSetDeadBallSpot(*pPos);
            }
            if (done) {
                pRecord = GameEventNewRecord();
                if (pCarrier && !BallGetTransferKind(pBall)) {
                    PlyrRefSetPlayer(pCarrier, &pRecord->mUnknown0);
                    if (pCarrier->mMotion.mPos.mY > -ScrmGetGoalLineY() && pCarrier->mMotion.mPos.mY < ScrmGetGoalLineY()) {
                        AudmonEventPostId(0x2A, &pCarrier->mMotion.mPos, pCarrier->mId, 0, 0, 0);
                    }
                } else {
                    PlyrRefSetPlayer(0, &pRecord->mUnknown0);
                }
                pRecord->mUnknownC = ScrmGetDeadBallSpot().mX;
                pRecord->mUnknown10 = ScrmGetDeadBallSpot().mY;
                pRecord->mUnknown14 = 0x16;
                PlyrRefSetPlayer(pCarrier, &pRecord->mUnknown4);
                GameEventCommit();
                if (pCarrier) {
                    StyleTrackerOnCarrierStopped(ScrmGetDeadBallSpot().mY);
                }
                if (state != 1) {
                    BallStateChange(pBall, 5, 0);
                }
            }
        } else {
            ScrmSetPlayFlag(3, 0);
            if (state == 1) {
                pCarrier = BallGetHolder(pBall);
                if (pCarrier && zone == 2 && (pCarrier->mId >> 8 & 0xFF) == ScrmGetSnapDefense()
                    && (pCarrier->mpState->mId == 0x1C || pCarrier->mpState->mId == 0x39)) {
                    ScrmSetPlayFlag(2, 0);
                } else if (zone) {
                    if (pCarrier) {
                        BallGetPosition(pBall, &pos);
                        if (ScrmClassifyPosition(&pos, &zoneInfo, 0)) {
                            ScrmSetPlayFlag(2, 1);
                        }
                    } else {
                        ScrmSetPlayFlag(2, 1);
                    }
                }
            }
        }
        if (done) {
            ScrmEndPlay();
        }
    }
    return !done;
}

void PossResetMissedCatch(void)
{
    _Poss_bMissArmed = 0;
    _Poss_iMissedCatchId = 0;
}

void PossUpdateMissedCatch(PossBallView_t *pEvent)
{
    if (!_Poss_bMissArmed) {
        if (_Poss_iMissedCatchId) {
            _Poss_bMissArmed = 1;
        }
    } else if (!_Poss_iMissedCatchId) {
        Object_80039F5C *pTackler = PlyrRefGetPlayer(&pEvent->mUnknownCC);
        Record_800B15FC *pRecord;

        _Poss_bMissArmed = 0;
        if ((pEvent->mUnknownCC >> 8 & 0xFF) == ScrmGetOffenseTeam()) {
            if (!ScrmTestPlayFlag(0xB) && !ScrmTestPlayFlag(0xC)) {
                ScrmSetPlayFlag(0xC, 1);
                ScrmSetPlayFlag(0xB, 1);
                AnmsSetContextValue(1, 0xA, pTackler);
                pRecord = GameEventNewRecord();
                PlyrRefSetPlayer(pTackler, &pRecord->mUnknown0);
                pRecord->mUnknownC = pTackler->mMotion.mPos.mX;
                pRecord->mUnknown10 = pTackler->mMotion.mPos.mY;
                pRecord->mUnknown14 = 0x24;
                GameEventCommit();
            }
            AudmonEventPostId(0x2F, &pEvent->mUnknownC, pEvent->mUnknownCC, 0, 0, pEvent->mUnknownF4);
            GamebreakerOnEvent(8, pEvent->mUnknownCC >> 8 & 0xFF, PlyrRefGetPlayer(&pEvent->mUnknownCC));
        } else {
            if (!ScrmTestPlayFlag(0xB) && !ScrmTestPlayFlag(0xC)) {
                ScrmSetPlayFlag(0xB, 1);
                pRecord = GameEventNewRecord();
                PlyrRefSetPlayer(pTackler, &pRecord->mUnknown0);
                pRecord->mUnknownC = pTackler->mMotion.mPos.mX;
                pRecord->mUnknown10 = pTackler->mMotion.mPos.mY;
                pRecord->mUnknown14 = 0x23;
                GameEventCommit();
                ReplayEventAdd(gpReplay, 0x26, pTackler, &pTackler->mMotion.mPos, &pTackler->mMotion.mFacing);
            }
            AudmonEventPostId(0x2F, &pEvent->mUnknownC, pEvent->mUnknownCC, 0, 0, pEvent->mUnknownF4);
            GamebreakerOnEvent(8, pEvent->mUnknownCC >> 8 & 0xFF, PlyrRefGetPlayer(&pEvent->mUnknownCC));
            StyleTrackerOnCarrierContact(pTackler);
        }
    }
    _Poss_iMissedCatchId = 0;
}
}

extern "C" {
int PossCheckDownedBall(Object_80039F5C *p)
{
    int result = 0;
    int down = 0;
    int handoff;

    if (p->mIdBytes[2] == ScrmGetOffenseTeam() && p == BallGetCurrentHolder() && p->mMotion.mPos.mY >= ScrmGetGoalLineY()) {
        return 0;
    }
    handoff = BallGetTransferKind(BallGetCurrent());
    if (CheatFlagsIsSet(0x18) && !GameModeTypeGet()) {
        return 0;
    }
    if (PlayerMoveGetKind(p)) {
        down = 1;
    }
    if (down && GamebreakerGetFumbleFlag(p->mIdBytes[2]) != 2 && !ScrmIsNotReplay() && BallGetCurrentHolder() == p && handoff == 0) {
        result = BallIsClearOfHands(BallGetCurrent());
    }
    if (result) {
        PossFumble(p);
    }
    return result;
}
}

/* Clock-stop rule flags, allocated under the id 'clkr'. */
static unsigned int *_ClockRule_puFlags;

extern "C" {

void ClockRuleDbSetTimeouts(int a, int b)
{
    TDbCompilePerformOp(0, "update 'FNIG' set 'OTHG' = \x82 and 'OTAG' = \x82\n", a, b);
}

void ClockRuleInit(void)
{
    void *pHandle = SyncStateRegister(0, (void **)&_ClockRule_puFlags, sizeof(*_ClockRule_puFlags), 0, 0x636C6B72);

    SyncStateGetData(pHandle);
    SyncStateCommit(pHandle);
}

void ClockRuleShutdown(void)
{
}

void ClockRuleUpdate(unsigned int a)
{
    int flags;

    if (GameClockGetPeriod() != 6) {
        flags = GameClockUpdate(a);
    } else {
        flags = 0;
    }
    if (flags & 2) {
        if (ScrmCanSnap()) {
            ScrmStartPlay();
        }
    }
    if (flags & 1) {
        if (!ClockRuleTestFlags(0x10) && ClockRuleCanEndPeriod() && !ClockRuleIsEndHeld() && GamePlayGetMode() != 3) {
            GameClockStopTimer(1);
            GameClockStopTimer(0);
            ClockRuleSetFlags(1);
            ScrmEndPlay();
            ClockRuleSetFlags(0x10);
            ClockRuleClearFlags(0x100);
            PostPlaySetShortDelay(gPostPlayPhase);
            if (ChallengeIsActive()) {
                ChallengePostOutcome();
            }
        }
    }
}

void ClockRuleNextPeriod(void)
{
    int state;

    GameClockStopTimer(1);
    ScrmGetTeamScore(0);
    ScrmGetTeamScore(1);
    state = GameClockGetPeriod();
    switch (state) {
    case 0:
        state = 4;
        ClockRuleDbSetTimeouts(0, 0);
        break;
    case 2:
        ClockRuleDbSetTimeouts(3, 3);
    case 1:
    case 3:
        state++;
        GamePlaySetMode(6, 0.0f);
        break;
    case 4:
        GameModeTypeGet();
        if (ScrmGetWinner() == 2 && !ChallengeIsActive()) {
            ClockRuleSetFlags(0x40);
            state = 5;
            ClockRuleDbSetTimeouts(2, 2);
            TDbCompilePerformOp(0, "update 'FNIG' set 'TOFG' = \x83\n", 1);
        } else {
            state = 6;
        }
        GamePlaySetMode(7, 0.0f);
        break;
    case 5:
        state = 6;
        GamePlaySetMode(6, 0.0f);
        break;
    }
    if (state != 6) {
        GameClockSetTimer(1, GameClockGetTimerStart(1));
    }
    if (state == 1 || state == 3 || state == 5) {
        ScrmGetPlayResult()->mUnknown1D = 0;
    }
    GameClockSetPeriod(state);
    ClockRuleClearFlags(4);
    ClockRuleClearFlags(0x80);
    if (GameClockGetTimerValue(1) <= 120 && !PracticeIsActive()) {
        ClockRuleSetFlags(4);
        ClockRuleSetFlags(0x80);
    }
}

void ClockRuleSetFlags(unsigned int mask)
{
    *_ClockRule_puFlags |= mask;
}

unsigned int ClockRuleTestFlags(unsigned int mask)
{
    return *_ClockRule_puFlags & mask;
}

void ClockRuleClearFlags(unsigned int mask)
{
    *_ClockRule_puFlags &= ~mask;
}

unsigned char ClockRuleIsOvertime(void)
{
    return ClockRuleTestFlags(0x40);
}

void ClockRuleSnap(void)
{
    int allow;

    ClockRuleClearFlags(0x32B);
    if (GameClockIsTimerRunning(0) == 1) {
        GameClockStopTimer(0);
    }
    if (GameClockIsTimerRunning(1) == 0) {
        allow = 1;
        if (!ScrmIsTimed()) {
            allow = 0;
        }
        if (ScrmGetDown() == 6 || ScrmGetDown() == 0) {
            allow = 0;
        }
        if (allow) {
            GameClockStartTimer(1, 0);
        }
    }
}

void ClockRuleRestartOnReady(void)
{
    int allow;
    int mode;

    if (GameClockIsTimerRunning(1) == 0 && !ClockRuleTestFlags(1) && ClockRuleTestFlags(2)) {
        allow = 1;
        switch (GameClockGetPeriod()) {
        case 2:
            if (GameClockGetTimerValue(1) <= 119 && !ClockRuleTestFlags(0x100)) {
                allow = 0;
            }
            break;
        case 4:
        case 5:
            if (GameClockGetTimerValue(1) <= 299 && !ClockRuleTestFlags(0x100)) {
                allow = 0;
            }
            break;
        }
        mode = ScrmGetDown();
        if (mode == 0 || mode == 6) {
            allow = 0;
        }
        if (!ScrmIsTimed()) {
            allow = 0;
        }
        if (allow) {
            GameClockStartTimer(1, 0);
        }
    }
}

void ClockRuleApplyPlayEvents(void)
{
    unsigned int count = GameEventGetCount();
    int found = 0;
    int seen3 = 0;
    int check = 0;
    unsigned short i;

    for (i = 0; i < count; i++) {
        Record_800B15FC *pRecord = GameEventGetRecord(i);

        switch (pRecord->mUnknown14) {
        case 3:
            seen3 = 1;
            break;
        case 11:
        case 13:
        case 20:
        case 21:
        case 30:
            found = 1;
            ClockRuleSetFlags(1);
            break;
        case 25:
            found = 1;
            ClockRuleClearFlags(0x100);
            if (seen3) {
                switch (GameClockGetPeriod()) {
                case 2:
                    if (pRecord->mUnknown18 <= 119) {
                        ClockRuleSetFlags(1);
                    } else {
                        ClockRuleSetFlags(2);
                    }
                    break;
                case 4:
                case 5:
                    if (pRecord->mUnknown18 <= 299) {
                        ClockRuleSetFlags(1);
                    } else {
                        ClockRuleSetFlags(2);
                    }
                    break;
                default:
                    ClockRuleSetFlags(2);
                    break;
                }
                if (PenaltyCallGetKind(0) == 2) {
                    check = 1;
                }
            } else {
                check = 1;
            }
            if (check) {
                switch (GameClockGetPeriod()) {
                case 2:
                case 4:
                case 5:
                    if (GameClockIsTimerRunning(1) && GameClockGetTimerValue(1) <= 44 && PenaltyCallHasDefenseFoul()) {
                        Object_80039F5C *p = PlyrRefGetPlayer(&pRecord->mUnknown0);
                        int score = ScrmGetTeamScore(p->mId >> 8 & 0xFF);

                        if (score < ScrmGetTeamScore((p->mId >> 8 & 0xFF) ^ 1)) {
                            ClockRuleClearFlags(1);
                            ClockRuleSetFlags(0x100);
                            ClockRuleSetFlags(2);
                        }
                    }
                    break;
                }
            }
            break;
        case 22:
        case 39:
            found = 1;
            if (seen3) {
                if (pRecord->mUnknown0) {
                    ClockRuleSetStopMode();
                } else {
                    ClockRuleSetFlags(1);
                }
            }
            break;
        }
    }
    if (found) {
        GameClockStopTimer(1);
    }
    GameClockStopTimer(0);
}

void ClockRuleSetStopMode(void)
{
    switch (GameClockGetPeriod()) {
    case 2:
        if (GameClockGetTimerValue(1) <= 119) {
            ClockRuleSetFlags(1);
        } else {
            ClockRuleSetFlags(2);
        }
        break;
    case 4:
    case 5:
        if (GameClockGetTimerValue(1) <= 299) {
            ClockRuleSetFlags(1);
        } else {
            ClockRuleSetFlags(2);
        }
        break;
    default:
        ClockRuleSetFlags(2);
        break;
    }
}

void ClockRuleStopGameClock(void)
{
    GameClockStopTimer(1);
    ClockRuleSetFlags(1);
    GameClockSetTimer(0, 10);
}

int ClockRuleCanEndPeriod(void)
{
    int allow = 1;
    int mode = GamePlayGetMode();
    int state = GameClockGetPeriod();

    if (PracticeIsActive() || mode == 3 || (!(unsigned char)PostPlayIsReplayAllowed(gPostPlayPhase) && mode != 2)) {
        allow = 0;
    }
    if (MiniGameGetType() == 3 && GameClockGetTimerValue(1) != 0) {
        allow = 0;
    }
    if (state == 2 || state == 4 || state == 5) {
        if (PenaltyCallHasDefenseFoul() && !ClockRuleTestFlags(0x100)) {
            ClockRuleSetFlags(0x20);
            allow = 0;
        } else {
            ClockRuleClearFlags(0x20);
        }
    }
    return allow;
}

unsigned char ClockRuleIsEndHeld(void)
{
    return ClockRuleTestFlags(0x20);
}

void ClockRuleEndPeriod(void)
{
    GameClockStopTimer(0);
    ClockRuleSetFlags(1);
    GameClockStopTimer(1);
    ClockRuleNextPeriod();
    ClockRuleClearFlags(0x10);
}

void ClockRuleSetTwoMinuteFlags(void)
{
    ClockRuleSetFlags(4);
    ClockRuleSetFlags(0x80);
}

void ClockRuleSetTwoMinuteFlag(void)
{
    ClockRuleSetFlags(4);
}

void ClockRuleResetFlags(void)
{
    *_ClockRule_puFlags = 0;
}

/* Player-name lookup ("select 'ANLP' into ... from 'AGLP' where 'DIGP' = ...")
 * It has no code in the GameCube target. */
void GetPlayerName(unsigned short id, char *pName)
{
    if (id != 0xFFFF) {
        TDbCompilePerformOp(0, "select 'ANLP' into \x88 from 'AGLP' where 'DIGP' = \x84\n", pName, id);
    } else {
        pName[0] = ' ';
        pName[1] = 0;
    }
}

}

int _DriveLog_iCurrent;
DriveLog_t _DriveLog_aLogs[3];
int _DriveLog_aiElapsed[3];

extern "C" {
void DriveLogInit(void)
{
    int resume = 0;

    _DriveLog_iCurrent = 0;
    memset(_DriveLog_aLogs, 0, sizeof(_DriveLog_aLogs));
    if (resume) {
        int found;

        TDbCompilePerformOp(0, "select 'PNIG' into \x82 from 'FNIG'\n", &found);
        resume = found;
    }
    DriveLogClearSaved();
    if (resume) {
        TDbCompilePerformOp(0, "select 'MSDG' into \x89 from 'NIBG'\n", &_DriveLog_aLogs[_DriveLog_iCurrent]);
    }
}

void DriveLogClearSaved(void)
{
    memset(&_DriveLog_aLogs[1], 0, sizeof(DriveLog_t));
    memset(&_DriveLog_aLogs[2], 0, sizeof(DriveLog_t));
}

int DriveLogGetElapsed(void)
{
    unsigned int count = GameClockGetPeriod();

    count = count ? count : 1;
    if (count > 5) {
        count = 5;
    }
    return count * GameClockGetTimerStart(1) - GameClockGetTimerValue(1);
}

void DriveLogEndDrive(void)
{
    DriveLog_t *pLog = &_DriveLog_aLogs[_DriveLog_iCurrent];
    int value;

    if (pLog->mUnknown1E4 <= 1) {
        _DriveLog_aLogs[pLog->mUnknown1E4 + 1] = *pLog;
    }
    _DriveLog_aLogs[_DriveLog_iCurrent].mUnknown1E4 = 0xFFFF;
    _DriveLog_aLogs[_DriveLog_iCurrent].mCount = 0;
    _DriveLog_aLogs[_DriveLog_iCurrent].mUnknown1E8 = 0;
    _DriveLog_aLogs[_DriveLog_iCurrent].mUnknown1EA = 0;
    _DriveLog_aLogs[_DriveLog_iCurrent].mUnknown1EB = 0;
    value = DriveLogGetElapsed();
    _DriveLog_aLogs[_DriveLog_iCurrent].mUnknown1E0 = value;
    _DriveLog_aiElapsed[_DriveLog_iCurrent] = value;
    DbFnigWriteBlock(0x4D534447, &_DriveLog_aLogs[_DriveLog_iCurrent]);
}

void DriveLogUpdateTeam(void)
{
    int team = ScrmGetOffenseTeam();
    DriveLog_t *pLog = &_DriveLog_aLogs[_DriveLog_iCurrent];

    if (pLog->mUnknown1E4 != team && pLog->mUnknown1EB == 0) {
        DriveLogEndDrive();
        _DriveLog_aLogs[_DriveLog_iCurrent].mUnknown1E4 = team;
        ScrmStatAddDriveStart(team, (short)ScrmGetBallSpot().mY);
    }
    DbFnigWriteBlock(0x4D534447, &_DriveLog_aLogs[_DriveLog_iCurrent]);
}

void DriveLogAddPlay(int type, short a, short b, int c, int d)
{
    DriveLog_t *pLog = &_DriveLog_aLogs[_DriveLog_iCurrent];

    if (pLog->mCount < 40) {
        _DriveLog_aLogs[_DriveLog_iCurrent].mPlays[pLog->mCount].mType = type;
        _DriveLog_aLogs[_DriveLog_iCurrent].mPlays[pLog->mCount].mUnknown4 = a;
        _DriveLog_aLogs[_DriveLog_iCurrent].mPlays[pLog->mCount].mUnknown6 = b;
        _DriveLog_aLogs[_DriveLog_iCurrent].mPlays[_DriveLog_aLogs[_DriveLog_iCurrent].mCount].mUnknown8 = DriveLogGetPlayerNum(c);
        _DriveLog_aLogs[_DriveLog_iCurrent].mPlays[_DriveLog_aLogs[_DriveLog_iCurrent].mCount].mUnknownA = DriveLogGetPlayerNum(d);
        if (_DriveLog_aLogs[_DriveLog_iCurrent].mUnknown1EA == 0 && (float)a >= 30.0f && ScrmGetPlayTurnovers() == 0) {
            _DriveLog_aLogs[_DriveLog_iCurrent].mUnknown1EA = 1;
            ScrmStatAddLongPlay(_DriveLog_aLogs[_DriveLog_iCurrent].mUnknown1E4);
        }
        if (type == 8) {
            _DriveLog_aLogs[_DriveLog_iCurrent].mUnknown1E8++;
        }
        _DriveLog_aLogs[_DriveLog_iCurrent].mCount++;
        DbFnigWriteBlock(0x4D534447, &_DriveLog_aLogs[_DriveLog_iCurrent]);
    }
}

void DriveLogStampTime(void)
{
    _DriveLog_aiElapsed[_DriveLog_iCurrent] = DriveLogGetElapsed();
}

/* Returns one field of play [index] of the current drive. No code in the
 * GameCube target. */
int GetPlayField(int index, int field)
{
    switch (field) {
    case 0:
        return _DriveLog_aLogs[_DriveLog_iCurrent].mPlays[index].mType;
    case 1:
        return _DriveLog_aLogs[_DriveLog_iCurrent].mPlays[index].mUnknown4;
    case 2:
        return _DriveLog_aLogs[_DriveLog_iCurrent].mPlays[index].mUnknown6;
    case 3:
        return _DriveLog_aLogs[_DriveLog_iCurrent].mPlays[index].mUnknown8;
    case 4:
        return _DriveLog_aLogs[_DriveLog_iCurrent].mPlays[index].mUnknownA;
    }
    return 0;
}

/* Writes the play-by-play line for a play. No code in the GameCube target;
 * its strings remain in this unit's .rodata. */
void FormatPlay(int type, short yards, unsigned short player, unsigned short other, char *pOut)
{
    char name[16];
    char otherName[16];

    GetPlayerName(player, name);
    switch (type) {
    case 0:
        if (other != 0xFFFF) {
            GetPlayerName(other, otherName);
            sprintf(pOut, "%d yard pass from %s to %s", yards, name, otherName);
        } else {
            sprintf(pOut, "Incomplete pass by %s", name);
        }
        break;
    case 1:
        sprintf(pOut, "%d yard run by %s", yards, name);
        break;
    case 5:
        sprintf(pOut, "%d yard field goal by %s", yards, name);
        break;
    case 4:
        sprintf(pOut, "%d yard interception return by %s", yards, name);
        break;
    case 3:
        sprintf(pOut, "%d yard fumble return by %s", yards, name);
        break;
    case 2:
        sprintf(pOut, "Punt by %s", name);
        break;
    case 6:
        sprintf(pOut, "%d yard kick return by %s", yards, name);
        break;
    case 7:
        sprintf(pOut, "%d yard punt return by %s", yards, name);
        break;
    case 8:
        sprintf(pOut, "%d yard penalty", yards);
        break;
    case 9:
        sprintf(pOut, "Safety");
        break;
    case 10:
        sprintf(pOut, "%s missed extra point", name);
        break;
    case 11:
        sprintf(pOut, "2pt conversion by %s failed", name);
        break;
    case 12:
        sprintf(pOut, "%s was sacked for a %d yard loss", name, -yards);
        break;
    default:
        strcpy(pOut, "");
        break;
    }
}

/* Writes the scoring-play suffix. No code in the GameCube target; its
 * strings remain in this unit's .rodata. */
void FormatPlaySuffix(int type, short yards, unsigned short player, unsigned short other, char *pOut)
{
    char name[16];
    char otherName[16];

    GetPlayerName(player, name);
    switch (type) {
    case 0:
        if (other != 0xFFFF) {
            GetPlayerName(other, otherName);
            sprintf(pOut, " (%s Pass to %s)", name, otherName);
        } else {
            strcpy(pOut, "");
        }
        break;
    case 1:
        sprintf(pOut, " (%s Run)", name);
        break;
    case 5:
        sprintf(pOut, " (%s Kick)", name);
        break;
    case 10:
        sprintf(pOut, " (Extra Point failed)");
        break;
    case 11:
        sprintf(pOut, " (Conversion failed)");
        break;
    case 8:
        sprintf(pOut, " (%s Penalty)", name);
        break;
    default:
        strcpy(pOut, "");
        break;
    }
}

int DriveLogHasLongPlay(void)
{
    return _DriveLog_aLogs[_DriveLog_iCurrent].mUnknown1EA;
}

void DriveLogSetHold(int value)
{
    DriveLog_t *pLog = &_DriveLog_aLogs[_DriveLog_iCurrent];

    if (pLog->mUnknown1EB == 0) {
        pLog->mUnknown1EB = value;
        DbFnigWriteBlock(0x4D534447, pLog);
    }
}

int DriveLogGetPlayerNum(int id)
{
    if (id != 0 && (id & 0xFF) == 1) {
        return PlyrGet(id >> 8 & 0xFF, id >> 16 & 0xFF)->mUnknown2908;
    }
    return 0xFFFF;
}

unsigned char DriveLogGetTeam(void)
{
    return _DriveLog_aLogs[_DriveLog_iCurrent].mUnknown1E4;
}

void DriveLogSetLongPlay(void)
{
    _DriveLog_aLogs[_DriveLog_iCurrent].mUnknown1EA = 1;
}
}

/* Player joint names, read in this order by another unit. */
const char *gPossJointNames[5] = {"headend", "rwrist", "lwrist", "lball", "rball"};
