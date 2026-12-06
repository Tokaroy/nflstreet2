/* Player action animation: the option-pitch decision and the animation-phase handlers that pick and
   blend the player's animation-table entries while an action move plays. */
#include "game/PlayerAction.h"

float _PlayerActionAnim_fPitchMaxTargetCost = 30.0f;
unsigned char _PlayerActionAnim_uMaxFailedPitches = 1;
unsigned char _PlayerActionAnim_uFailedPitchFlipChance = 100;
static unsigned int _PlayerActionAnim_iSteerFrames = 0;
float _PlayerActionAnim_fAlignStepScale = 0.35f;

extern "C" int PlayerActionAnimGetTurnSide(PlyrInfo_t *p)
{
    int result;
    if (AssignPlayInfoGetPassRecord()->mUnknown4 == 11) {
        result = 1;
        if (p->mUnknown776 == 1) {
            result = 2;
        }
    } else {
        int angle = MathAngleDiff(p->mMotion.mFacing, 0);
        result = 2;
        if (angle <= 0x3FFFFF) {
            result = 1;
        }
    }
    return result;
}

extern "C" int PlayerActionAnimDirectionPhase(AnimFileStateAnimList_t *pTable, int key, void *pContext,
    AnimChannel_t *pEntries, PlyrInfo_t *p, int phase)
{
    if (phase != 0) {
        return 0;
    }
    FieldPoint_t direction;
    direction.mX = (signed char)p->mUnknown1008.mUnknown1 * 0.1f;
    direction.mY = (signed char)p->mUnknown1008.mUnknown2 * 0.1f;
    int angle = (direction.Heading() - p->mMotion.mFacing) & 0xFFFFFF;
    int foot = PlayerLocoGetLowerAnkle(p);
    unsigned char side = (unsigned char)PlayerActionAnimGetTurnSide(p);
    int index = PlayerLocoFindTableEntry(pTable, angle, foot, side);
    AnimChanStartAnim(pContext, pEntries, pTable->mEntries[index].mUnknown0,
        pTable->mEntries[index].mUnknown2, key, p, 1.0f);
    return 0;
}

extern "C" void PlayerActionAnimReleasePitch(PlyrInfo_t *p, Ball_t *pBall, PlayerActionArmState_t *pRecord)
{
    AssignPassRecord_t *pPassRecord = AssignPlayInfoGetPassRecord();
    pPassRecord->mUnknown8 = pRecord->mUnknown16;
    PlyrInfo_t *pOther = PlyrRefGetPlayer(&pRecord->mUnknown12);
    if (pOther) {
        FieldPoint_t delta;
        Vec2Sub(&delta, &p->mMotion.mPos, &pOther->mMotion.mPos);
        pPassRecord->mUnknown12 = MathArcTan2(delta.mY, delta.mX);
    } else {
        pPassRecord->mUnknown12 = p->mMotion.mUnknown32;
    }
    PitchReleaseBall(p, pBall);
}

extern "C" void PlayerActionAnimAdjustToss(PlyrInfo_t *p, Ball_t *pBall, PlayerActionArmState_t *pRecord)
{
    Vec3_t ball;
    Vec3_t joint;

    BallGetPosition(pBall, &ball);
    PlyrGetJointWorldPos(p, 12, &joint, 0);
    if (ball.mZ < pRecord->mUnknown4 - 0.3f) {
        return;
    }
    if (ball.mZ <= joint.mZ - 0.15f) {
        return;
    }
    AssignBallRelease_t *pRequest = AssignPlayInfoGetBallRelease(BallGetIndex(pBall));
    if (pRequest->mUnknownB != 1) {
        return;
    }
    pRequest->mUnknown8 = (pRequest->mUnknown8 - 5) / 3 + 5;
    pRequest->mUnknownC = pRecord->mUnknown16;
    FieldPoint_t delta;
    delta.mX = 0.2f;
    delta.mY = pRecord->mUnknown8 - ball.mZ;
    delta.mY = delta.mY < 0.0f ? 0.0f : delta.mY;
    int angle = delta.Heading();
    pRequest->mUnknown10 = angle + SyncRandGetRange(0, 0xE38E3);
    float value = pRequest->mUnknownC;
    if (value == 0.0f) {
        value = pRequest->mUnknown10 * 2.3841858e-07f;
        pRequest->mUnknownC = value * 0.5f + 0.5f;
    }
    float scale = pRequest->mUnknownC * 0.5f;
    pRequest->mUnknown0 -= pRequest->mUnknown0 * scale;
    pRequest->mUnknown4 -= pRequest->mUnknown4 * scale;
    if (PlyrBallReleasePerform(p)) {
        PlyrInfo_t *pOther = PlyrRefGetPlayer(&pRecord->mUnknown12);
        if (pOther) {
            GameEventRecord_t *pMessage = GameEventNewRecord();
            PlyrRefSetPlayer(pOther, &pMessage->mUnknown0);
            pMessage->mUnknownC = p->mMotion.mPos.mX;
            pMessage->mUnknown10 = p->mMotion.mPos.mY;
            pMessage->mUnknown14 = 34;
            GameEventCommit();
        }
    }
}

extern "C" void PlayerActionAnimGetReleaseTime(PlyrInfo_t *p, float *pOut)
{
    float value = 12.0f;
    unsigned short kind = AnimStGetCurrentState(p->mpUnknown792);

    if (kind == 135 || kind == 191) {
        if (AnimChanGetNumActiveByState(p->mpUnknown796, p->mpUnknown800, kind)) {
            AnimChannel_t *pRecords = p->mpUnknown800;
            unsigned short index = AnimChanGetStateChannelByIndex(p->mpUnknown796, pRecords, kind, 0);
            value = AnimSeqGetKeyTime(pRecords[index].mUnknown4C.mpUnknown0, 0xC003);
            value -= AnimSeqGetTime(&pRecords[index].mUnknown4C);
            value = value < 0.0f ? 0.0f : (value > 12.0f ? 12.0f : value);
        }
    } else if (kind == 69 || kind == 178) {
        value = 0.0f;
    }
    if (pOut) {
        *pOut = value;
    }
}

extern "C" void PlayerActionAnimArmPitch(PlayerActionArmState_t *pRecord, PlyrInfo_t *p, Ball_t *pBall)
{
    PlayerActionAnimGetReleaseTime(p, &pRecord->mUnknown20);
    if (PitchIsReadyToRelease(p, pBall, pRecord->mUnknown20)) {
        pRecord->mUnknown1 = 1;
    }
    pRecord->mUnknown20 += (unsigned int)SyncTimeGetGameTime();
}

extern "C" void PlayerActionAnimArmToss(PlayerActionArmState_t *pRecord, PlyrInfo_t *p, Ball_t *pBall)
{
    Vec3_t pos;

    PlayerActionAnimGetReleaseTime(p, &pRecord->mUnknown20);
    pRecord->mUnknown0 = 1;
    BallGetPosition(pBall, &pos);
    pRecord->mUnknown8 = pRecord->mUnknown4 = pos.mZ;
    pRecord->mUnknown20 += (unsigned int)SyncTimeGetGameTime();
}

extern "C" void PlayerActionAnimPitchInit(PlayerActionArmState_t *pRecord, PlyrInfo_t *p, PlyrInfo_t *pOther, float value)
{
    pRecord->mUnknown0 = 0;
    pRecord->mUnknown1 = 0;
    pRecord->mUnknown4 = 0.0f;
    pRecord->mUnknown8 = 0.0f;
    PlyrRefSetPlayer(pOther, &pRecord->mUnknown12);
    pRecord->mUnknown16 = value / (gPlyrMoveFwdSpeed * 100621.12f);
    Ball_t *pBall = BallFindHeldBy(p);
    if (pBall) {
        int kind = AnimStGetCurrentState(p->mpUnknown792);
        if (kind == 69 || kind == 178) {
            if (AssignPlayInfoGetBallRelease(BallGetIndex(pBall))->mUnknownB == 1) {
                PlayerActionAnimArmToss(pRecord, p, pBall);
            }
        } else if (kind == 135 || kind == 191) {
            PlayerActionAnimArmPitch(pRecord, p, pBall);
        }
    }
}

extern "C" void PlayerActionAnimPitchTryStart(PlayerActionArmState_t *pRecord, PlyrInfo_t *p)
{
    if (pRecord->mUnknown0 != 1 && pRecord->mUnknown1 != 1) {
        Ball_t *pBall = BallFindHeldBy(p);
        if (pBall && PitchStartFromAction(p, (p->mFlags >> 14) & 1)) {
            PlayerActionAnimArmPitch(pRecord, p, pBall);
        }
    }
}

extern "C" void PlayerActionAnimTossUpdate(PlayerActionArmState_t *pRecord, PlyrInfo_t *p)
{
    int done = 0;

    if (pRecord->mUnknown0 == 1) {
        Ball_t *pBall = BallFindHeldBy(p);
        if (!pBall) {
            pRecord->mUnknown0 = 0;
        } else if (pRecord->mUnknown20 <= (unsigned int)SyncTimeGetGameTime()) {
            if (p->mFlags & 0x1000) {
                PlayerActionAnimAdjustToss(p, pBall, pRecord);
                p->mFlags &= ~0x3000;
                pRecord->mUnknown0 = 0;
            }
        } else if (!AssignIsBallHandActive(p)) {
            pRecord->mUnknown0 = 0;
        } else {
            Vec3_t pos;
            BallGetPosition(pBall, &pos);
            if (pRecord->mUnknown8 < pos.mZ) {
                pRecord->mUnknown8 = pos.mZ;
            }
        }
        if (!done && pRecord->mUnknown0 == 0) {
            p->mUnknown778 = -1;
            AssignPlayInfoGetBallRelease(BallGetIndex(BallGetCurrent()))->mUnknownB = 0;
        }
        if (p->mFlags & 0x1000) pBall++; // FAKEMATCH: dead increment (pBall is not read again); its use makes cse prefer pBall for the known 0 of the !pBall store, so the three mUnknown0 stores stay apart
    }
}

extern "C" void PlayerActionAnimPitchUpdate(PlayerActionArmState_t *pRecord, PlyrInfo_t *p)
{
    int done = 0;

    if (pRecord->mUnknown1 == 1) {
        int busy = ScrmIsNotReplay();
        if (!busy) {
            Ball_t *pBall = BallFindHeldBy(p);
            if (!pBall) {
                pRecord->mUnknown1 = 0;
            } else {
                if (pRecord->mUnknown20 <= (unsigned int)SyncTimeGetGameTime()) {
                    done = 1;
                    PlayerActionAnimReleasePitch(p, pBall, pRecord);
                    p->mFlags &= ~0x3000;
                    pRecord->mUnknown1 = 0;
                } else if (!AssignIsBallHandActive(p)) {
                    pRecord->mUnknown1 = 0;
                }
                if (AnimStGetCurrentState(p->mpUnknown792) == 234) {
                    pRecord->mUnknown1 = 0;
                }
                if (!done && pRecord->mUnknown1 == 0) {
                    p->mUnknown778 = -1;
                    PlyrRefSetPlayer(0, &AssignPlayInfoGetPassRecord()->mUnknown0);
                }
            }
        }
    }
}

extern "C" {
static void PlayerActionAnimSetSpeedRatio(PlayerActionArmState_t *pRecord, float value)
{
    pRecord->mUnknown16 = value / (gPlyrMoveFwdSpeed * 100621.12f);
}
}

extern "C" void PlayerActionAnimAiConsiderPitch(PlayerActionArmState_t *pRecord, PlyrInfo_t *p)
{
    int allow = 1;
    int failed = 0;
    if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) != 255 || pRecord->mUnknown1 == 1) {
        return;
    }
    switch (p->mpState->mId) {
    case 10:
    case 16:
    case 58:
        break;
    default:
        return;
    }
    if (!(AssignDirGetTotalCost(p, 3) <= 65.0f)) {
        allow = 0;
    }
    unsigned int roll = (unsigned int)SyncRandGetRange(0, 255);
    if (roll > (unsigned int)GameSkillGetPitchThreshold(p)) {
        failed = 1;
    }
    if (failed && (unsigned int)SyncRandGetRange(0, 100) < (unsigned int)_PlayerActionAnim_uFailedPitchFlipChance) {
        allow = allow == 0;
    }
    FieldPoint_t point;
    PlyrInfo_t *pOther = PitchFindTarget(p, 0, &point);
    if (!pOther) {
        return;
    }
    allow = allow && OptionRunCanPitchTo(p, &point, pOther);
    if (!allow) {
        return;
    }
    int ready = 0;
    if (PitchIsLaneClear(p, pOther, 9)) {
        ready = 1;
    }
    if (!ready) {
        return;
    }
    allow = AssignDirGetTotalCost(pOther, 5) < _PlayerActionAnim_fPitchMaxTargetCost;
    if (!allow) {
        return;
    }
    if (GameSkillGetTeamLevel(ScrmGetOffenseTeam()) == 0) {
        int count = AssignPlayInfoGetPitchCount(0);
        count += AssignPlayInfoGetPitchCount(1);
        if (count > 0) {
            allow = 0;
        }
    } else if (GameSkillGetTeamLevel(ScrmGetOffenseTeam()) == 1) {
        int count = AssignPlayInfoGetPitchCount(0);
        count += AssignPlayInfoGetPitchCount(1);
        if (count > 1) {
            allow = 0;
        }
    }
    if (!allow) {
        return;
    }
    if (failed) {
        if ((unsigned int)AssignPlayInfoGetPitchCount(1) < (unsigned int)_PlayerActionAnim_uMaxFailedPitches) {
            AssignPlayInfoAddPitch(1);
        } else {
            allow = 0;
        }
    } else {
        AssignPlayInfoAddPitch(0);
    }
    if (allow) {
        PlayerActionAnimPitchTryStart(pRecord, p);
    }
}

extern "C" int PlayerActionAnimIsPitchArmed(PlyrInfo_t *p)
{
    PlayerActionArmState_t *pRecord = 0;
    switch (p->mpState->mId) {
    case 16:
        pRecord = (PlayerActionArmState_t *)((char *)p + 368);
        break;
    case 10:
    case 58:
        pRecord = (PlayerActionArmState_t *)((char *)p + 356);
        break;
    case 36:
        pRecord = (PlayerActionArmState_t *)((char *)p + 336);
        break;
    }
    int result;
    // FAKEMATCH: result = 0 is written in both arms (one store before the test would do); the arm-local
    // stores put the li r3,0 after the pRecord compare in insn order, as the target schedules it
    if (!pRecord) {
        result = 0;
    } else {
        result = 0;
        if (pRecord->mUnknown1) result = pRecord->mUnknown20 >= 0.0f;
    }
    return result;
}

extern "C" int PlayerActionAnimIsAiPasser(PlyrInfo_t *p, unsigned char *pOut)
{
    int result;

    *pOut = 0;
    if (p->mUnknown8 == 255 || !(p->mFlags & 0x4000)) {
        int mode = GamePlayGetMode();
        result = 1;
        if (!ScrmTestPlayFlag(0)) {
            unsigned char kind = p->mUnknown2914;
            if ((kind == 0 || kind == 20 || kind == 1 || kind == 3)
                && (AssignPlayHasSlots() || AssignIsPlayType14())
                && mode == 3 && p->mpState->mId == 18 && p->mUnknown360 == 1) {
                *pOut = 1;
            }
        }
    } else {
        result = 0;
    }
    return result;
}

extern "C" void PlayerActionAnimSteerPassReady(PlyrInfo_t *p, int angle, float value)
{
    int dir = 0x755555;
    int result;
    int target;

    if (p->mUnknown2913 == 0) {
        dir = 0xAAAAA;
    }
    if (AnimStGetCurrentState(p->mpUnknown792) != 217 || value > 0.0f) {
        if (value <= 0.0f) {
            _PlayerActionAnim_iSteerFrames++;
            if (MathAngleDiff(p->mMotion.mFacing, dir) > 0x400000) {
                if (_PlayerActionAnim_iSteerFrames > 15) {
                    int base = 0x800000;
                    if (p->mUnknown2913 == 0) {
                        base = 0;
                    }
                    PlyrResetAnimKeys(p);
                    if (p->mUnknown2913 == 0) {
                        p->mUnknown1008.mUnknown0 = 1;
                    } else {
                        p->mUnknown1008.mUnknown0 = 2;
                    }
                    p->mUnknown512.mUnknown8 = p->mUnknown512.mUnknown4 = base;
                    p->mUnknown512.mUnknown14 = 6;
                    p->mUnknown512.mUnknown0 = 1.0f;
                    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 217, 1.0f, p);
                    p->mUnknown512.mUnknown14 = 0;
                    p->mFlags &= ~4;
                } else {
                    if ((p->mFlags & 4) || AnimStGetCurrentState(p->mpUnknown792) != 222) {
                        p->mFlags &= ~4;
                        if (p->mUnknown2913 == 0) {
                            p->mUnknown1008.mUnknown0 = 1;
                        } else {
                            p->mUnknown1008.mUnknown0 = 2;
                        }
                        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 222, 1.0f, p);
                    }
                    p->mUnknown512.mUnknown14 = 0;
                }
                return;
            }
            angle = -0x400000;
        } else {
            _PlayerActionAnim_iSteerFrames = 0;
        }
        result = PlayerActionAnimIsPassReady(p);
        if (result == 1 && p->mUnknown512.mUnknown15 != 1) {
            if (MathAngleDiff(angle, -0x38E38E) <= 0x155554) {
                if (p->mUnknown2913 == 0) {
                    int facing = p->mMotion.mFacing & 0xFFFFFF;
                    if (facing >= 0x6E38E4 && facing <= 0xC38E38
                        && p->mMotion.mUnknown28 <= PlyrMoveGetRatedSpeed(p, 0.0f, 1.0f)) {
                        target = 0x6AAAAB;
                    } else {
                        target = (angle + 0x38E38E) & 0xFFFFFF;
                    }
                } else {
                    int facing = p->mMotion.mFacing & 0xFFFFFF;
                    if ((facing < 0x11C71C || facing > 0xBC71C7)
                        && p->mMotion.mUnknown28 <= PlyrMoveGetRatedSpeed(p, 0.0f, 1.0f)) {
                        target = 0x155555;
                    } else {
                        target = (angle - 0x38E38E) & 0xFFFFFF;
                    }
                }
                p->mUnknown512.mUnknown14 = 3;
                p->mUnknown512.mUnknown4 = angle;
                p->mUnknown512.mUnknown8 = target;
                p->mUnknown512.mUnknown0 = value;
            } else {
                p->mUnknown512.mUnknown14 = result;
                p->mUnknown512.mUnknown8 = angle;
                p->mUnknown512.mUnknown4 = angle;
                p->mUnknown512.mUnknown0 = value;
                if (p->mUnknown512.mUnknown15 != 1) {
                    PlyrTurnSetTarget(p, 0x400000, 2, 0, 1.0f);
                }
            }
        } else if (p->mMotion.mUnknown28 <= PlyrMoveGetRatedSpeed(p, 0.0f, 1.0f)) {
            angle = -0x400000;
            if (p->mUnknown2913 == 0) {
                int facing = p->mMotion.mFacing & 0xFFFFFF;
                if (facing >= 0x6E38E4 && facing <= 0xC38E38
                    && p->mMotion.mUnknown28 <= PlyrMoveGetRatedSpeed(p, 0.0f, 1.0f)) {
                    target = 0x6AAAAB;
                } else {
                    target = (angle + 0x38E38E) & 0xFFFFFF;
                }
            } else {
                int facing = p->mMotion.mFacing & 0xFFFFFF;
                if ((facing < 0x11C71C || facing > 0xBC71C7)
                    && p->mMotion.mUnknown28 <= PlyrMoveGetRatedSpeed(p, 0.0f, 1.0f)) {
                    target = 0x155555;
                } else {
                    target = (angle - 0x38E38E) & 0xFFFFFF;
                }
            }
            p->mUnknown512.mUnknown14 = 3;
            p->mUnknown512.mUnknown4 = angle;
            p->mUnknown512.mUnknown8 = target;
            p->mUnknown512.mUnknown0 = value;
        } else {
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = angle;
            p->mUnknown512.mUnknown4 = angle;
            p->mUnknown512.mUnknown0 = value;
            if (p->mUnknown512.mUnknown15 != 1) {
                PlyrTurnSetTarget(p, 0x400000, 2, 0, 1.0f);
            }
        }
    } else if (p->mFlags & 4) {
        p->mFlags &= ~4;
        p->mUnknown512.mUnknown14 = 3;
        p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
        p->mUnknown512.mUnknown8 = dir;
        p->mUnknown512.mUnknown0 = value;
    }
}

extern "C" int PlayerActionAnimIsPassReady(PlyrInfo_t *p)
{
    int result = 0;
    unsigned char flag;

    if (p->mIdBytes[3] == 1) {
        int mode = GamePlayGetMode();
        PlayBookFormation_t *pTeam = PlayBookGetFormation(p->mIdBytes[2]);
        if (!ScrmTestPlayFlag(0) && BallFindHeldBy(p)
            && (p == PlaySetGetKeyPlayer(pTeam)
                || ((p->mUnknown2914 == 1 || p->mUnknown2914 == 3) && AssignIsPlayType2()
                    && (PassIconsAreShown() || !(p->mFlags & 0x400))))
            && (AssignPlayHasSlots() || AssignIsPlayType14())
            && mode == 3 && p->mpState->mId != 1 && p->mUnknown512.mUnknown15 != 1) {
            if (!PlayerActionAnimIsAiPasser(p, &flag)) {
                if (!PassIconsWereShown()) {
                    result = 1;
                } else if (PassIconsAreShown() == 1) {
                    if (!(p->mFlags & 0x200000)) {
                        result = 1;
                    } else if (p->mMotion.mUnknown28 < gPlyrMoveFwdSpeed * 0.4f) {
                        p->mFlags &= ~0x200000;
                        result = 1;
                    }
                } else {
                    p->mFlags |= 0x200000;
                }
            } else {
                result = flag == 0;
            }
        } else if (MiniGameGetType() == 1 && p->mpState->mId == 51) {
            result = 1;
        }
    }
    return result;
}

extern "C" int PlayerActionAnimIsPassPending(PlyrInfo_t *p)
{
    int result = 0;
    unsigned char flag;
    unsigned char shown;
    int mode = GamePlayGetMode();
    PlayBookFormation_t *pTeam = PlayBookGetFormation(p->mIdBytes[2]);

    if (!ScrmTestPlayFlag(0) && BallFindHeldBy(p)
        && (p == PlaySetGetKeyPlayer(pTeam)
            || ((p->mUnknown2914 == 1 || p->mUnknown2914 == 3) && AssignIsPlayType2()
                && (PassIconsAreShown() || !(p->mFlags & 0x400))))
        && AssignPlayHasSlots() && mode == 3 && p->mpState->mId != 1 && p->mpState->mId != 91) {
        if (!PlayerActionAnimIsAiPasser(p, &flag)) {
            if (!PlayerActionAnimIsPassReady(p)) {
                result = 1;
            }
        } else {
            result = flag;
        }
    }
    if (result && p && !PlayerMoveGetKind(p)) {
        TurboFindPlayer(p, &shown, 0);
        if (shown) {
            TutorialSetMoveDone(21, 1);
        }
    }
    return result;
}

extern "C" int PlayerActionAnimFacingCallback(AnimFacingList_t *pList, unsigned short key, void *pA,
                           AnimChannel_t *pRecords, PlyrInfo_t *p, unsigned int phase)
{
    AnimStStateData_t *pBlock = AnimStGetStateData(p->mpUnknown792, key);
    int side;
    int i;

    switch (phase) {
    case 0:
        if (p->mUnknown2913 == 0) {
            side = 1;
            PlyrHandSetPoseFor(p, 5, 8, 1);
        } else {
            side = 0;
            PlyrHandSetPoseFor(p, 5, 8, 0);
        }
        for (i = 0; i < pList->mCount; i++) {
            AnimFacingInfo_t *pObject = pList->mEntries[i].mpUnknown4;
            if (pObject->mUnknown36 == side
                && MathAngleDiff(pObject->mUnknown40, p->mUnknown512.mUnknown4) <= 0x400000) {
                break;
            }
        }
        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        pBlock->mUnknown0Word = AnimChanStartAnim(pA, pRecords, pList->mEntries[i].mUnknown0,
                                        pList->mEntries[i].mUnknown2, key, p, 1.0f);
        pBlock->mUnknown4Word = p->mMotion.mFacing;
        break;
    case 1:
        break;
    case 2:
        if (pBlock->mUnknown4Word != p->mMotion.mFacing) {
            p->mpUnknown800[pBlock->mUnknown0Word].mUnknownC =
                (p->mpUnknown800[pBlock->mUnknown0Word].mUnknownC
                 + (p->mMotion.mFacing - pBlock->mUnknown4Word)) & 0xFFFFFF;
            pBlock->mUnknown4Word = p->mMotion.mFacing;
        }
        AnimSeqSetSpeed(&pRecords[pBlock->mUnknown0Word].mUnknown4C, MathInverse(PlyrSurfaceScaleSpeed(p, 1.0f)));
        if (GamebreakerGetSpeedFlag(p->mIdBytes[2]) == 2) {
            AnimSeqSetSpeed(&pRecords[pBlock->mUnknown0Word].mUnknown4C, MathInverse(2.0f));
        } else if (GamebreakerGetSpeedFlag(p->mIdBytes[2]) == 0) {
            AnimSeqSetSpeed(&pRecords[pBlock->mUnknown0Word].mUnknown4C, MathInverse(0.5f));
        }
        break;
    }
    return 0;
}

extern "C" void PlayerActionAnimResetSteerFrames(void)
{
    _PlayerActionAnim_iSteerFrames = 0;
}

extern "C" int PlayerActionAnimSetTurnAngle(PlyrInfo_t *p, AnimStTurnChannel_t *pRecord)
{
    PlyrMoveCmd_t *pBlock = &p->mUnknown512;
    int delta = MathAngleDiff(pBlock->mUnknown4, pBlock->mUnknown8);
    int angle;
    int result;
    if (((pBlock->mUnknown4 - pBlock->mUnknown8) & 0xFFFFFF) > 0x800000) {
        angle = pBlock->mUnknown8 + (0x400000 - delta);
        result = 1;
    } else {
        angle = pBlock->mUnknown8 - (0x400000 - delta);
        result = 2;
    }
    pBlock->mUnknown8 &= 0xFFFFFF;
    p->mpUnknown800[pRecord->mUnknown0].mUnknownC = angle;
    return result;
}

extern "C" float PlayerActionAnimGetSignedSpeed(AnimFileStateData_t *pObject, PlyrInfo_t *p)
{
    float value = p->mMotion.mUnknown28;
    if (MathAngleDiff((p->mMotion.mUnknown32 - p->mMotion.mFacing) & 0xFFFFFF, pObject->mUnknown20) > 0x400000) {
        value = -value;
    }
    return value;
}

extern "C" int PlayerActionAnimFindSpeedSample(AnimFileStateData_t *pObject, PlyrInfo_t *p)
{
    return PlayerLocoFindSampleIndex(pObject, PlayerActionAnimGetSignedSpeed(pObject, p));
}

extern "C" float PlayerActionAnimUpdateSpeedBlend(AnimFileStateData_t *pObject, PlyrInfo_t *p, int index, void *pA, int b)
{
    return PlayerLocoUpdateBlendWeights(index, pA, pObject, b, PlayerActionAnimGetSignedSpeed(pObject, p));
}

extern "C" int PlayerActionAnimTurnPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int mode)
{
    AnimStTurnData_t *pRecord = (AnimStTurnData_t *)AnimStGetStateData(p->mpUnknown792, key);
    switch (mode) {
    case 0: {
        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        PlyrResetAnimKeys(p);
        pRecord->mUnknown8 = PlayerActionAnimSetTurnAngle(p, (AnimStTurnChannel_t *)pRecord);
        if (p->mIdBytes[3] != 1) {
            pRecord->mUnknown10 = 2;
            pRecord->mUnknown9 = 2;
        } else if (!p->mUnknown1052) {
            if (GamePlayGetMode() == 3) {
                pRecord->mUnknown10 = 4;
                pRecord->mUnknown9 = 2;
            } else {
                pRecord->mUnknown10 = 2;
                if (!(p->mUnknown528.mUnknown0 <= 0.65f)) {
                    pRecord->mUnknown9 = 2;
                } else {
                    pRecord->mUnknown9 = 1;
                }
            }
        } else {
            pRecord->mUnknown10 = 3;
            pRecord->mUnknown9 = 2;
        }
        p->mUnknown1008.mUnknown0 = pRecord->mUnknown8;
        p->mUnknown1008.mUnknown1 = pRecord->mUnknown9;
        p->mUnknown1008.mUnknown2 = pRecord->mUnknown10;
        int index = PlayerAnimTablePickBest(pTable, (unsigned char *)&p->mUnknown1008);
        unsigned char entry = AnimChanStartAnim(pA, pEntries, pTable->mEntries[index].mUnknown0, pTable->mEntries[index].mUnknown2, key, p, 1.0f);
        pRecord->mUnknown0 = entry;
        pRecord->mUnknown4 = -1;
        AnimSeqSetSpeed(&pEntries[entry].mUnknown4C, MathInverse(p->mUnknown528.mUnknown0 + 0.2799999713897705f));
        break;
    }
    case 1:
        break;
    case 2: {
        int next;
        int direction = PlayerActionAnimSetTurnAngle(p, (AnimStTurnChannel_t *)pRecord);
        if (direction != pRecord->mUnknown8) {
            if (pRecord->mUnknown4 != -1 && p->mpUnknown800[pRecord->mUnknown4].mUnknown8 == key) {
                AnimChanStopAnim((AnimHeader_t *)pA, pEntries, pRecord->mUnknown4);
            }
            next = AnimChanStartCopy(pA, pEntries, &pEntries[pRecord->mUnknown0]);
            pRecord->mUnknown4 = pRecord->mUnknown0;
            AnimWgtSetLinear(&pEntries[pRecord->mUnknown0].mUnknown30, -1.0f, 0.0f, 12);
            pRecord->mUnknown0 = next;
            unsigned char value = pEntries[next].mUnknown4C.mUnknown1E;
            pRecord->mUnknown8 = direction;
            p->mUnknown1008.mUnknown0 = direction;
            p->mUnknown1008.mUnknown1 = pRecord->mUnknown9;
            p->mUnknown1008.mUnknown2 = pRecord->mUnknown10;
            int index = PlayerAnimTablePickBest(pTable, (unsigned char *)&p->mUnknown1008);
            AnimChanSwitchAnim(pA, pEntries, pRecord->mUnknown0, pTable->mEntries[index].mUnknown0, pTable->mEntries[index].mUnknown2, key, p);
            AnimWgtSet(&pEntries[pRecord->mUnknown0].mUnknown30, 0.0f, 0.0f, 0, 0);
            AnimWgtSetLinear(&pEntries[pRecord->mUnknown0].mUnknown30, -1.0f, 1.0f, 12);
            pEntries[pRecord->mUnknown0].mUnknown24.mY = -pEntries[pRecord->mUnknown0].mUnknown24.mY;
            pEntries[pRecord->mUnknown0].mUnknown4C.mUnknown1E = value;
            p->mUnknown528.mUnknown0 -= p->mUnknown528.mUnknown0 * 0.2f;
            float speed = p->mUnknown528.mUnknown0;
            if (!(speed >= 0.01f)) {
                speed = 0.01f;
            }
            p->mUnknown528.mUnknown0 = speed;
        }
        int category = pRecord->mUnknown9;
        if (pRecord->mUnknown10 != 3) {
            category = !(p->mUnknown528.mUnknown0 <= 0.65f) ? 2 : 1;
        }
        if (category != pRecord->mUnknown9) {
            if (pRecord->mUnknown4 == -1 || !p->mpUnknown800[pRecord->mUnknown4].mUnknown1) {
                if (pRecord->mUnknown4 != -1 && p->mpUnknown800[pRecord->mUnknown4].mUnknown8 == key) {
                    AnimChanStopAnim((AnimHeader_t *)pA, pEntries, pRecord->mUnknown4);
                }
                next = AnimChanStartCopy(pA, pEntries, &pEntries[pRecord->mUnknown0]);
                pRecord->mUnknown4 = pRecord->mUnknown0;
                AnimWgtSetLinear(&pEntries[pRecord->mUnknown0].mUnknown30, -1.0f, 0.0f, 16);
                pRecord->mUnknown9 = category;
                pRecord->mUnknown0 = next;
                p->mUnknown1008.mUnknown0 = pRecord->mUnknown8;
                p->mUnknown1008.mUnknown1 = pRecord->mUnknown9;
                p->mUnknown1008.mUnknown2 = pRecord->mUnknown10;
                int index = PlayerAnimTablePickBest(pTable, (unsigned char *)&p->mUnknown1008);
                AnimChanSwitchAnim(pA, pEntries, pRecord->mUnknown0, pTable->mEntries[index].mUnknown0, pTable->mEntries[index].mUnknown2, key, p);
                AnimWgtSet(&pEntries[pRecord->mUnknown0].mUnknown30, 0.0f, 0.0f, 0, 0);
                AnimWgtSetLinear(&pEntries[pRecord->mUnknown0].mUnknown30, -1.0f, 1.0f, 16);
            }
        }
        float rate = p->mUnknown528.mUnknown0;
        if (!(rate >= 0.01f)) {
            rate = 0.01f;
        }
        if (pRecord->mUnknown10 != 3) {
            if (pRecord->mUnknown9 == 1) {
                rate *= 1.5384615659713745f;
            } else if (!(rate >= 0.65f)) {
                rate = 0.65f;
            }
        }
        AnimSeqSetSpeed(&pEntries[pRecord->mUnknown0].mUnknown4C, MathInverse(rate));
        p->mpUnknown800[pRecord->mUnknown0].mUnknown2C = 1.5f;
        break;
    }
    }
    return 0;
}

extern "C" int PlayerActionAnimSpeedBlendPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int mode)
{
    AnimStSpeedBlendData_t *pRecord = (AnimStSpeedBlendData_t *)AnimStGetStateData(p->mpUnknown792, key);
    AnimFileStateData_t *pObject;
    int index;
    switch (mode) {
    case 0: {
        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        pObject = AnimFileGetStateData(key, p->mpUnknown796->mUnknown2);
        index = PlayerActionAnimFindSpeedSample(pObject, p);
        unsigned char anim = pTable->mEntries[index].mUnknown0;
        pRecord->mUnknown4 = 1.0f;
        PlayerLocoStartBlendPair((LocoBlendSet_t *)pObject, (AnimStStateData_t *)pRecord, p, anim, (signed char)index, key, (FEPlyrModel_t *)pA, pEntries);
        pRecord->mUnknown12 = index;
        PlayerActionAnimUpdateSpeedBlend(pObject, p, index, pRecord, (int)pEntries);
        pRecord->mUnknown16 = 0;
        break;
    }
    case 1:
        break;
    case 2:
        if (AnimStGetCurrentState(p->mpUnknown792) != key) {
            break;
        }
        pObject = AnimFileGetStateData(key, p->mpUnknown796->mUnknown2);
        if (pRecord->mUnknown16 <= 0) {
            index = PlayerActionAnimFindSpeedSample(pObject, p);
            unsigned char anim = pTable->mEntries[index].mUnknown0;
            if (index != pRecord->mUnknown12) {
                pRecord->mUnknown12 = index;
                // FAKEMATCH: the entry byte is read again after the mUnknown12 store; the
                // first read only leaves the entry address formed before the compare
                anim = pTable->mEntries[index].mUnknown0;
                pRecord->mUnknown16 = 8;
                PlayerLocoSwitchBlendPair((LocoBlendSet_t *)pObject, (AnimStStateData_t *)pRecord, p, anim, (signed char)index, key, pA, pEntries, 8);
            }
        }
        if (pRecord->mUnknown16 > 0) {
            --pRecord->mUnknown16;
            PlayerLocoSetFadeFraction((AnimStStateData_t *)pRecord, 8.0f, pRecord->mUnknown16);
            PlayerLocoFadeOldPair((AnimStStateData_t *)pRecord, pA, pEntries);
        } else {
            pRecord->mUnknown16 = 0;
            pRecord->mUnknown4 = 1.0f;
        }
        PlayerActionAnimUpdateSpeedBlend(pObject, p, pRecord->mUnknown12, pRecord, (int)pEntries);
        break;
    }
    return 0;
}

extern "C" int PlayerActionAnimScoreReaction(PlyrInfo_t *p, unsigned char *pInfo)
{
    FieldPoint_t point;
    point = ScrmGetBallSpot();
    int result = 0;
    unsigned int chance;
    switch (pInfo[3]) {
    case 1: chance = 100; break;
    case 2: chance = 70; break;
    case 3: chance = 50; break;
    case 4: chance = 25; break;
    case 5: chance = 5; break;
    default: chance = 0; break;
    }
    if ((unsigned int)SyncRandGetRange(0, 100) < chance) {
        unsigned char role = p->mUnknown2914;
        int check = 0;
        if (ScrmGetDown()) {
            switch (pInfo[0]) {
            case 1: result = 1; check = 1; break;
            case 12:
                if ((unsigned int)(role - 1) <= 1) {
                    result = !(fabsf(point.mX - p->mMotion.mPos.mX) >= 6.0f) ? 2 : 1;
                    check = 1;
                }
                if ((unsigned int)(role - 13) <= 2) {
                    if (ScrmGetOffenseTeam() == p->mIdBytes[2]) {
                        result = 0; check = 0;
                    } else {
                        result = 2; check = 1;
                    }
                }
                if (role == 16 || role == 18 || role == 17) {
                    result = 2; check = 1;
                }
                break;
            case 7:
                if (p->mIdBytes[2] == ScrmGetDefenseTeam()) { result = 2; check = 1; }
                break;
            case 4:
                if (role == 5 || role == 9 || role == 6 || role == 8 || role == 7 || role == 4 || role == 24) {
                    result = !(fabsf(point.mX - p->mMotion.mPos.mX) >= 6.0f) ? 2 : 1;
                    check = 1;
                }
                break;
            case 5:
                if (role == 3) {
                    if (!(fabsf(point.mY - p->mMotion.mPos.mY) >= 3.0f)) { result = 2; check = 1; }
                } else if ((unsigned int)(role - 1) <= 1 || role == 4 || role == 25) {
                    if (!(fabsf(point.mX - p->mMotion.mPos.mX) <= 6.0f)) { result = 2; check = 1; }
                }
                break;
            case 6:
                if (role == 7 || role == 24) { result = 3; check = 1; }
                break;
            }
        } else if (p->mIdBytes[2] == ScrmGetOffenseTeam() && ScrmIsNotReplay()) {
            if (pInfo[0] == 8) {
                result = 3;
                switch (pInfo[2]) {
                case 1:
                    break;
                case 2:
                    if (!(p->mMotion.mPos.mX <= point.mX + 0.25f)) result = 0;
                    break;
                case 3:
                    if (!(p->mMotion.mPos.mX >= point.mX + 0.25f)) result = 0;
                    break;
                case 4:
                    if (p->mIdBytes[2] == 1) result = 0;
                    break;
                case 7:
                    result = 0;
                    break;
                }
                check = 0;
            }
        } else if (pInfo[0] == 2) {
            result = 3; check = 1;
        }
        if (check == 1) {
            int valid;

            ScrmGetOffenseTeam();
            /* Position check of the reaction against the ball spot, by the reaction's kind byte. */
            switch (pInfo[2]) {
            // FAKEMATCH: the empty case 1 leaves no compare in this switch of the target (it tests 2, 3 and 7);
            // it only shapes the compare tree (ble after the 2 test) and changes no result
            case 1:
                break;
            case 2:
                if (role == 7 || role == 24 || p->mMotion.mPos.mX < point.mX + 0.25f ||
                    p->mMotion.mPos.mY < point.mY - 3.0f) goto accept;
                goto reject;
            case 3:
                if (role == 7 || role == 24 || p->mMotion.mPos.mX < point.mX + 0.25f ||
                    !(p->mMotion.mPos.mY >= point.mY - 3.0f)) {
                // FAKEMATCH: case 2 jumps into this shared reject block (label inside case 3) for the target's
                // block order; the result is the same as a separate valid = 0 in case 2
                reject:
                    valid = 0;
                    goto decide;
                }
                break;
            case 7:
                valid = 0;
                if (!(p->mMotion.mPos.mY - point.mY >= 2.5f)) {
                    valid = fabsf(p->mMotion.mPos.mX - point.mX) > 9.0f;
                }
                goto decide;
            }
        accept:
            valid = 1;
        decide:
            if (!valid) result = 0;
        }
    }
    return result;
}

extern "C" int PlayerActionAnimReactionPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int mode)
{
    AnimStReactionData_t *pRecord = (AnimStReactionData_t *)AnimStGetStateData(p->mpUnknown792, key);
    int found = 0;
    int chosen = -1;
    int score = 0;
    int update = 0;
    switch (mode) {
    case 0:
        pRecord->mUnknown0 = 5;
        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        pRecord->mUnknown2 = 0xFFFF;
        update = 1;
    case 2:
        if (p->mFlags & 4) {
            if (ScrmGetDown()) p->mFlags |= 0x40000;
            p->mFlags &= ~0x10;
            update = 1;
        }
        break;
    case 1:
        update = 1;
        break;
    }
    if (update == 1) {
        unsigned char category = 1;
        unsigned char *pInfo;
        if (p->mUnknown16 != 2 && p->mUnknown108 != 2 && p->mUnknown200 != 2 && ScrmIsNotReplay() == 1) {
            --pRecord->mUnknown0;
            if (pRecord->mUnknown0 & 0x8000) {
                pRecord->mUnknown0 = 5;
                category = 0;
            }
        }
        while (!found) {
            int type = category == 0 ? 2 : 1;
            for (int i = 0; i < pTable->mCount; ++i) {
                pInfo = (unsigned char *)pTable->mEntries[i].mpInfo;
                if (pInfo[5] == type) {
                    int value = PlayerActionAnimScoreReaction(p, pInfo + 4);
                    if (value >= score && value > 0) {
                        if (score == value) {
                            if ((unsigned int)SyncRandGetRange(0, 100) <= 49) chosen = i;
                        } else {
                            score = value;
                            chosen = i;
                        }
                    }
                }
            }
            if (chosen != -1) {
                found = 1;
            } else {
                ++category;
                if (category == 2) { chosen = 0; break; }
            }
        }
        unsigned short old = pRecord->mUnknown2;
        int blend = pRecord->mUnknown6 ? 20 : 10;
        if (old != 0xFFFF && pEntries[old].mUnknown1 == 2 && pEntries[old].mUnknown8 == key) {
            AnimWgtSetLinear(&pEntries[old].mUnknown30, -1.0f, 0.0f, blend);
        }
        pInfo = (unsigned char *)pTable->mEntries[chosen].mpInfo;
        if (pInfo[5] == 2) pRecord->mUnknown6 = 1; else pRecord->mUnknown6 = 0;
        pRecord->mUnknown4 = pInfo[4];
        p->mFlags &= ~4;
        pRecord->mUnknown2 = AnimChanStartAnim(pA, pEntries, pTable->mEntries[chosen].mUnknown0, pTable->mEntries[chosen].mUnknown2, key, p, 1.0f);
        if (old != 0xFFFF) {
            AnimWgtSetLinear(&pEntries[pRecord->mUnknown2].mUnknown30, 0.0f, 1.0f, blend);
        }
    }
    return 0;
}

extern "C" int PlayerActionAnimIsReactionAlt(PlyrInfo_t *p)
{
    int result = 0;
    unsigned short key = AnimStGetCurrentState(p->mpUnknown792);
    if (key >= 85 && key <= 86) {
        result = ((AnimStReactionData_t *)AnimStGetStateData(p->mpUnknown792, key))->mUnknown6 == 1;
    }
    return result;
}

extern "C" int PlayerActionAnimGetReactionKind(PlyrInfo_t *p)
{
    unsigned short key = AnimStGetCurrentState(p->mpUnknown792);
    if (key >= 85 && key <= 86) {
        return ((AnimStReactionData_t *)AnimStGetStateData(p->mpUnknown792, key))->mUnknown4;
    }
    return 0;
}

extern "C" int PlayerActionAnimDepthPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, void *pB, PlyrInfo_t *p, unsigned int mode)
{
    if (mode == 0) {
        PlyrResetAnimKeys(p);
        FieldPoint_t point;
        point = ScrmGetBallSpot();
        if (point.mY - p->mMotion.mPos.mY > 2.5f || MiniGameGetType() == 3 || MiniGameGetType() == 2) {
            p->mUnknown1008.mUnknown0 = 2;
        } else {
            p->mUnknown1008.mUnknown0 = 1;
        }
        int index = PlayerAnimTablePickBest(pTable, (unsigned char *)&p->mUnknown1008);
        AnimChanStartAnim(pA, pB, pTable->mEntries[index].mUnknown0, pTable->mEntries[index].mUnknown2, key, p, 1.0f);
    }
    return 0;
}

extern "C" int PlayerActionAnimIsVariantFree(PlyrInfo_t *p, int value, unsigned short key)
{
    int result = 1;
    if (InGameIsPlaying()) {
        unsigned char i;
        unsigned int count = ScrmGetTeamPlayerCount(p->mIdBytes[2]);
        for (i = 0; i < count; i++) {
            PlyrInfo_t *pOther = PlyrGet(p->mIdBytes[2], i);
            if (pOther != p) {
                AnimStVariantClaim_t *pRecord = (AnimStVariantClaim_t *)AnimStGetStateData(pOther->mpUnknown792, key);
                if (pRecord && pRecord->mUnknown16 == value && pRecord->mUnknown0 <= 59) {
                    result = 0;
                }
            }
        }
    }
    return result;
}

extern "C" int PlayerActionAnimVariantAllowed(void *p, int value) {
    return 1;
}

extern "C" int PlayerActionAnimGetIdleMask(PlyrInfo_t *p)
{
    int result = p->mUnknown1008Word;
    if (result == -1) {
        result = 2;
        switch (GamePlayGetMode()) {
        case 5:
            result = 30;
            if (p->mIdBytes[2] == ScrmGetOffenseTeam() && p->mUnknown2914 == 0 && p->mIdBytes[1] == 0) {
                result = 94;
            } else {
                result |= 32;
            }
            if (BallFindHeldBy(p)) {
                result &= ~8;
            }
            break;
        case 1:
        case 10:
            result |= 12;
            break;
        case 2:
            result = 2;
            break;
        // FAKEMATCH: the empty case labels 6, 7 and 8 leave no compare in the target (it tests 5, 2, 1, 4, 9
        // and 10); they keep result unchanged like the missing default and only shape the compare tree
        case 6:
        case 7:
        case 8:
            break;
        case 4:
        case 9:
            result |= 28;
            if (p->mUnknown2914 == 19 || p->mUnknown2914 == 20 || BallFindHeldBy(p)) {
                result &= ~8;
            }
            break;
        }
    }
    return result;
}

extern "C" void PlayerActionAnimLoadVariantList(AnimFileStateAnimList_t *pTable, unsigned short a, unsigned char value)
{
    unsigned char values[4];
    values[0] = value;
    values[1] = 255;
    values[2] = 255;
    values[3] = 255;
    AnimFileGetStateAnimList(a, pTable->mEntries[PlayerAnimTablePickBest(pTable, values)].mUnknown2 & 0x7FFF, pTable);
}

extern "C" void PlayerActionAnimStartVariant(AnimFileStateAnimList_t *pTable, PlyrInfo_t *p, unsigned short key, void *pA, void *pB,
                            PlyrInfo_t *pOther, AnimStVariantData_t *pRecord, int mask)
{
    unsigned short weights[32];
    int total = 0;
    unsigned char *pInfo;
    PlayerActionAnimLoadVariantList(pTable, p->mpUnknown796->mUnknown2, pRecord->mUnknown12);
    int i;
    for (i = 0; i < pTable->mCount; ++i) {
        pInfo = (unsigned char *)pTable->mEntries[i].mpInfo;
        // FAKEMATCH: redundant zero initializer (every switch arm sets weight); its dead store keeps the
        // loop at 69 insns in the first loop pass so the constant 1 of bit is hoisted in the second pass
        int weight = 0;
        switch (pInfo[4]) {
        case 1: weight = 100; break;
        case 2: weight = 50; break;
        case 3: weight = 20; break;
        case 4: weight = 10; break;
        case 5: weight = 5; break;
        default: weight = 0; break;
        }
        int bit = 1 << pInfo[5];
        if (!(mask & bit)) {
            weight = 0;
        } else {
            switch (pInfo[5]) {
            // FAKEMATCH: the empty case labels 4 and 7 (bit numbers of the same mask) leave no compare in
            // the target; they only put the compare tree root at 5 with the 6 test right of it, and change no result
            case 4: break;
            case 5: weight <<= 2; break;
            case 6: weight <<= 3; break;
            case 7: break;
            }
        }
        if (pInfo[6] != 1 && !PlayerActionAnimVariantAllowed(p, pInfo[6])) weight = 0;
        weights[i] = weight;
        total += weight;
    }
    unsigned short chosen = SyncRandGetRange(0, pTable->mCount);
    if (chosen >= pTable->mCount) chosen = pTable->mCount - 1;
    i = 0;
    while (i < pTable->mCount) {
        if (PlayerActionAnimIsVariantFree(p, (unsigned char)chosen, key)) {
            pInfo = (unsigned char *)pTable->mEntries[i].mpInfo;
            pRecord->mUnknown8 = pInfo[5];
            pRecord->mUnknown9 = pInfo[7] == 2;
            *((unsigned char *)pRecord + 16) = chosen;
            break;
        }
        chosen = chosen == pTable->mCount - 1 ? 0 : (unsigned short)(chosen + 1);
        ++i;
    }
    if (i == pTable->mCount) {
        chosen = SyncRandGetRange(0, i);
        if (chosen >= pTable->mCount) {
            pInfo = (unsigned char *)pTable->mEntries[i].mpInfo;
            chosen = pTable->mCount - 1;
            pRecord->mUnknown8 = pInfo[5];
            pRecord->mUnknown9 = pInfo[7] == 2;
            *((unsigned char *)pRecord + 16) = chosen;
        }
    }
    SyncRandGetRange(0, total);
    unsigned short old = pRecord->mUnknown14;
    AnimChannel_t *pEntries = (AnimChannel_t *)pB;
    if (old != 0xFFFF && !FELoopIsMainFEActive()) {
        AnimWgtSetLinear(&pEntries[old].mUnknown30, -1.0f, 0.0f, 10);
    }
    p->mFlags &= ~4;
    pRecord->mUnknown14 = AnimChanStartAnim(pA, pB, pTable->mEntries[chosen].mUnknown0, pTable->mEntries[chosen].mUnknown2, key, pOther, 1.0f);
    if (FELoopIsMainFEActive()) {
        AnimStCutToCurrentState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, p);
    }
    pInfo = (unsigned char *)pTable->mEntries[chosen].mpInfo;
    pRecord->mUnknown10 = pInfo[6];
    if (old != 0xFFFF && !FELoopIsMainFEActive()) {
        AnimWgtSetLinear(&pEntries[(unsigned short)pRecord->mUnknown14].mUnknown30, 0.0f, 1.0f, 16);
    }
}

extern "C" void PlayerActionAnimApplyVariantFlag(PlyrInfo_t *p, AnimStVariantData_t *pRecord)
{
    if (p->mIdBytes[3] == 1) {
        if (pRecord->mUnknown9) {
            PlyrTrackUpdateLook(p);
        } else {
            PlyrTrackStopLook(p);
        }
    }
}

extern "C" int PlayerActionAnimIdlePhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, void *pB, PlyrInfo_t *p, unsigned int mode)
{
    AnimStVariantData_t *pRecord = (AnimStVariantData_t *)AnimStGetStateData(p->mpUnknown792, key);
    int mask;
    pRecord->mUnknown13 = 0;
    mask = pRecord->mUnknown4;
    switch (mode) {
    case 0:
        pRecord->mUnknown0 = 0;
        pRecord->mUnknown14 = -1;
        pRecord->mUnknown8 = 0;
        pRecord->mUnknown10 = 0;
        pRecord->mUnknown12 = 1;
        mask = pRecord->mUnknown4 = PlayerActionAnimGetIdleMask(p);
        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        pRecord->mUnknown13 = 1;
        break;
    case 1:
        break;
    case 2:
        pRecord->mUnknown0++;
        if (key == AnimStGetCurrentState(p->mpUnknown792) && (p->mFlags & 4)) {
            pRecord->mUnknown13 = 1;
        }
        PlayerActionAnimApplyVariantFlag(p, pRecord);
        break;
    case 3:
        if (p->mIdBytes[3] == 1) {
            PlyrTrackStopLook(p);
        }
        break;
    }
    if (pRecord->mUnknown13) {
        PlayerActionAnimStartVariant(pTable, p, key, pA, pB, p, pRecord, mask);
    }
    return 0;
}

extern "C" void PlayerActionAnimSetTurnKeys(PlyrInfo_t *p)
{
    PlyrResetAnimKeys(p);
    if (p->mIdBytes[3] != 1 && BallFindHeldBy(p)) {
        p->mUnknown1008.mUnknown0 = 1;
    } else {
        p->mUnknown1008.mUnknown0 = 2;
    }
    if (p->mIdBytes[3] == 1) {
        if (p->mUnknown512.mUnknown14 == 7) {
            p->mUnknown1008.mUnknown1 = 3;
        } else {
            p->mUnknown1008.mUnknown1 = 2;
        }
    }
}

extern "C" int PlayerActionAnimKeysMatch(unsigned char *pA, unsigned char *pB)
{
    unsigned char i;
    int result = 1;
    for (i = 0; i < 2; i++) {
        if (pB[i] != 255 && pA[i] != pB[i]) {
            result = 0;
            break;
        }
    }
    return result;
}

template <class T> static inline T _Max(T a, T b)
{
    return a < b ? b : a;
}

extern "C" unsigned short PlayerActionAnimFindTurnEntry(AnimFileStateAnimList_t *pTable, PlyrInfo_t *p, unsigned short key, int *pAngle, float *pTime, float *pRate)
{
    int facing = p->mMotion.mFacing & 0xFFFFFF;
    int desired = p->mUnknown512.mUnknown8 & 0xFFFFFF;
    *pAngle = 0;
    *pTime = 1.0f;
    *pRate = 1.0f;
    int difference = MathAngleDiff(facing, desired);
    AnimTurnInfo_t *pChosen = 0;
    unsigned int chosen = 0;
    int direction = ((desired - facing) & 0xFFFFFF) > 0x800000 ? -1 : 1;
    for (unsigned int i = 0; i < pTable->mCount; i++) {
        AnimTurnInfo_t *pInfo = (AnimTurnInfo_t *)pTable->mEntries[i].mpInfo;
        if (PlayerActionAnimKeysMatch(pInfo->mUnknown4, (unsigned char *)&p->mUnknown1008) &&
            difference >= pInfo->mUnknown16 && difference <= pInfo->mUnknown20) {
            if (direction > 0 && pInfo->mUnknown12 > 0) {
                if (!pChosen || (unsigned int)SyncRandGetRange(0, 100) <= 49) {
                    pChosen = pInfo;
                    chosen = i;
                }
            } else if (direction < 0 && pInfo->mUnknown12 < 0) {
                if (!pChosen || (unsigned int)SyncRandGetRange(0, 100) <= 49) {
                    pChosen = pInfo;
                    chosen = i;
                }
            }
        }
    }
    if (pChosen && chosen < pTable->mCount) {
        if (key == 100 || p->mIdBytes[3] != 1) {
            *pRate = (float)(pChosen->mUnknown12 < 0 ? -pChosen->mUnknown12 : pChosen->mUnknown12) / (float)difference;
            *pRate = _Max(*pRate, 1.0f);
        }
        *pRate *= p->mUnknown512.mUnknown0;
        int magnitude = pChosen->mUnknown12 < 0 ? -pChosen->mUnknown12 : pChosen->mUnknown12;
        *pAngle = MathAngleDiff(magnitude, difference);
        if ((((facing + pChosen->mUnknown12) & 0xFFFFFF) - desired & 0xFFFFFF) <= 0x7FFFFF) {
            *pAngle = -*pAngle;
        }
        *pTime = pChosen->mUnknown24;
        *pTime /= *pRate;
    } else {
        chosen = 0;
    }
    return chosen;
}

extern "C" int PlayerActionAnimTurnInPlacePhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int mode)
{
    AnimStTurnInPlaceData_t *pRecord = (AnimStTurnInPlaceData_t *)AnimStGetStateData(p->mpUnknown792, key);
    switch (mode) {
    case 0: {
        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        if (p->mIdBytes[3] == 1) {
            if (key == 100) {
                PlayerActionAnimSetTurnKeys(p);
            }
        } else {
            PlayerActionAnimSetTurnKeys(p);
        }
        int angle;
        float time, rate;
        int index = PlayerActionAnimFindTurnEntry(pTable, p, key, &angle, &time, &rate);
        int entry = AnimChanStartAnim(pA, pEntries, pTable->mEntries[index].mUnknown0, pTable->mEntries[index].mUnknown2, key, p, 1.0f);
        pRecord->mUnknown0 = entry;
        AnimSeqSetSpeed(&pEntries[entry].mUnknown4C, MathInverse(rate));
        pRecord->mUnknown4 = (int)((float)angle / time);
        p->mFlags &= ~4;
        break;
    }
    case 1:
        break;
    case 2:
        if (AnimStGetCurrentState(p->mpUnknown792) == key) {
            p->mMotion.mFacing = (p->mMotion.mFacing + pRecord->mUnknown4) & 0xFFFFFF;
            p->mpUnknown800[pRecord->mUnknown0].mUnknownC = (p->mpUnknown800[pRecord->mUnknown0].mUnknownC + pRecord->mUnknown4) & 0xFFFFFF;
            if (p->mFlags & 4) {
                p->mMotion.mFacing &= 0xFFFFFF;
                pRecord->mUnknown4 = 0;
            }
        }
        break;
    }
    return 0;
}

extern "C" int PlayerActionAnimIsFlaggedKey(unsigned int id)
{
    int result = 1;
    switch (id) {
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
    case 54:
    case 55:
    case 59:
    case 60:
    case 106:
    case 107:
    case 173:
        result = 0;
    }
    return result;
}

extern "C" void PlayerActionAnimSetupAlign(AnimAlignState_t *pBlock, PlyrInfo_t *p, AnimAlignCommand_t *pCommand)
{
    int desired = MathArcTan2(pCommand->mUnknown0.mY, pCommand->mUnknown0.mX) & 0xFFFFFF;
    PlyrAlignAnchor_t *pState = (PlyrAlignAnchor_t *)p->mUnknown1160.mUnknown12;
    int original = pState->mUnknown0 & 0xFFFFFF;
    Vec2_t old = pState->mUnknown4;
    pBlock->mUnknown3E = _Max<signed char>((int)(_PlayerActionAnim_fAlignStepScale * pCommand->mUnknown18), 1);
    pBlock->mUnknown38 = (original - desired) & 0xFFFFFF;
    if (pBlock->mUnknown38 > 0x800000) {
        pBlock->mUnknown38 -= 0x1000000;
    }
    pState->mUnknown1C = (pBlock->mUnknown38 + p->mMotion.mFacing) & 0xFFFFFF;
    pState->mUnknown14.mX = p->mMotion.mPos.mX;
    pState->mUnknown14.mY = p->mMotion.mPos.mY;
    pBlock->mUnknown38 /= pBlock->mUnknown3E;
    pBlock->mUnknown3F = (int)(pCommand->mUnknown18 - (float)pBlock->mUnknown3E);
    pBlock->mUnknown4.mX = pCommand->mUnknownC.mX;
    pBlock->mUnknown4.mY = pCommand->mUnknownC.mY;
    if (pState->mUnknown12 == 1) {
        Vec2Sub(&pBlock->mUnknownC, &pBlock->mUnknown4, &p->mMotion);
        pBlock->mUnknown14 = desired;
    } else {
        Vec2Sub(&pBlock->mUnknownC, &p->mMotion, &old);
        pBlock->mUnknown14 = original;
    }
}

extern "C" void PlayerActionAnimFindAlignTarget(PlyrInfo_t *p, AnimAlignState_t *pBlock, int id)
{
    AnimFileStateAnimList_t *pTable = AnimStGetStateAnimList(p->mpUnknown796->mUnknown2, AnimStGetCurrentState(p->mpUnknown792));
    AnimAlignNode_t *pFallback = 0;
    int fallbackKey = 0;
    AnimAlignNode_t *pChosen = 0;
    pBlock->mUnknown3F = pBlock->mUnknown3E = -1;
    for (unsigned int i = 0; i < pTable->mCount; i++) {
        int key = pTable->mEntries[i].mUnknown2 & 0x7FFF;
        AnimAlignNodeTable_t *pRecords = (AnimAlignNodeTable_t *)AnimFileGetStateData(key, p->mpUnknown796->mUnknown2);
        for (unsigned int j = 0; j < pRecords->mCount; j++) {
            if (!pRecords->mEntries[j].mUnknown2) {
                pChosen = &pRecords->mEntries[j];
                if (pChosen->mUnknown0 == id) break;
            } else if (pRecords->mEntries[j].mUnknown2 == 1) {
                AnimAlignNode_t *pEntry = &pRecords->mEntries[j];
                if (pEntry->mUnknown0 != id) continue;
                fallbackKey = key;
                for (signed char k = 0; k < pRecords->mCount; k++) {
                    if (!pRecords->mEntries[k].mUnknown2) pFallback = &pRecords->mEntries[k];
                }
            }
        }
        if (pChosen->mUnknown0 == id) break;
        pChosen = 0;
    }
    if (pChosen && pChosen->mUnknown0 == id) {
        pBlock->mUnknown1C = 1;
        PlyrInfo_t *pOther = 0;
        switch (p->mpState->mId) {
        case 16: {
            unsigned char *pFlags = (unsigned char *)&p->mUnknown1160;
            if (pFlags[56]) pBlock->mUnknown1F = pFlags[55];
            else if (p->mUnknown776 == 1) pBlock->mUnknown1F = 1;
            break;
        }
        case 17:
            {
                unsigned char *pFlags = (unsigned char *)&p->mUnknown1160;
                pOther = PlyrGet((unsigned char)(1-p->mIdBytes[2]), p->mpState->mUnknown3[0]);
                if (pFlags[56]) pBlock->mUnknown1F = pFlags[55];
                else if (pOther->mUnknown776 == 1) pBlock->mUnknown1F = 1;
            }
            break;
        case 32:
            if (p->mUnknown1036) pOther = PlyrGet((p->mUnknown1036 >> 8) & 255, p->mpState->mUnknown3[0]);
            else if (MiniGameGetType() == 0 || MiniGameGetType() == 1) pOther = PlyrGet(p->mIdBytes[2], p->mpState->mUnknown3[0]);
            else pOther = PlyrGet(p->mIdBytes[2] ^ 1, p->mpState->mUnknown3[0]);
            if (pOther->mUnknown1128[4] & 2) pBlock->mUnknown1F = 1;
            break;
        case 27: case 52: pOther = BallGetCurrentHolder(); break;
        default:
            if (p->mIdBytes[3] == 1) {
                int state = p->mUnknown1032;
                if (state == 4 || state == 5 || state == 2 || state == 8) {
                    pOther = PlyrRefGetPlayer(&p->mUnknown1036);
                    if (pOther->mUnknown1128[4] & 2) pBlock->mUnknown1F = 1;
                } else if (state == 7) {
                    pOther = p;
                    if (pOther->mUnknown1128[4] & 2) pBlock->mUnknown1F = 1;
                }
            }
        }
        pBlock->mUnknownC.mY = pBlock->mUnknownC.mX = 0.0f;
        PlyrContactNodeToWorld(pChosen, &pBlock->mUnknown4, &pBlock->mUnknown14, pOther, pBlock->mUnknown1F);
        pBlock->mUnknown0 = 0.0f;
    } else {
        switch (p->mpState->mId) {
        case 16: {
            unsigned char *pFlags = (unsigned char *)&p->mUnknown1160;
            if (pFlags[56]) pBlock->mUnknown1F = pFlags[55];
            else if (p->mUnknown776 == 1) pBlock->mUnknown1F = 1;
            break;
        }
        case 32:
            if (p->mUnknown1128[4] & 2) pBlock->mUnknown1F = 1;
            break;
        }
        Vec2_t point;
        int angle;
        pBlock->mUnknown1C = 0;
        PlyrContactNodeToWorld(pFallback, &point, &angle, p, pBlock->mUnknown1F);
        PlayerActionAnimBuildAlignCommand(p, pBlock, fallbackKey, &point, angle, pFallback);
    }
}

extern "C" void PlayerActionAnimBlendAlign(PlyrInfo_t *p, AnimAlignState_t *pBlock)
{
    AnimChannel_t *pEntry = &p->mpUnknown800[pBlock->mUnknown1D];
    Motion_t *pMotion = &p->mMotion;
    pBlock->mUnknown0 += 0.03333333507180214f;
    if (!(pBlock->mUnknown0 < 1.0f)) {
        pBlock->mUnknown1C = 0;
        pBlock->mUnknown0 = 1.0f;
        pEntry->mUnknownC = pBlock->mUnknown14;
    }
    Vec2_t delta;
    Vec2Rotate(&delta, p->mUnknown552, -pEntry->mUnknownC);
    Vec2Add(&pBlock->mUnknownC, &delta, &pBlock->mUnknownC);
    Vec2Rotate(&delta, &pBlock->mUnknownC, pBlock->mUnknown14);
    Vec2Add(&delta, &delta, &pBlock->mUnknown4);
    pMotion->mPos.mX = (delta.mX - pMotion->mPos.mX) * pBlock->mUnknown0 + pMotion->mPos.mX;
    pMotion->mPos.mY = (delta.mY - pMotion->mPos.mY) * pBlock->mUnknown0 + pMotion->mPos.mY;
    int desired = (pBlock->mUnknown14 + pEntry->mUnknown1C) & 0xFFFFFF;
    int angle = (int)((float)MathAngleDiff(desired, pMotion->mFacing) * pBlock->mUnknown0);
    if (((pMotion->mFacing - desired) & 0xFFFFFF) <= 0x7FFFFF) {
        pMotion->mFacing = (pMotion->mFacing - angle) & 0xFFFFFF;
        pEntry->mUnknownC = (pEntry->mUnknownC - angle) & 0xFFFFFF;
    } else {
        pMotion->mFacing = (pMotion->mFacing + angle) & 0xFFFFFF;
        pEntry->mUnknownC = (pEntry->mUnknownC + angle) & 0xFFFFFF;
    }
}

extern "C" void PlayerActionAnimBuildAlignCommand(PlyrInfo_t *p, AnimAlignState_t *pBlock, int key, void *pData, int angle, AnimAlignNode_t *pRecord)
{
    int active = AnimStGetCurrentState(p->mpUnknown792);
    unsigned char table[3048];
    union { PlyrContactCommand_t command; AnimAlignCommand_t view; } command;
    switch (active) {
    case 181: case 186:
        AnimFileGetStateAnimList(1, key, (AnimFileStateAnimList_t *)table);
        PlyrContactCommandInit(&command.command, p, PlyrRefGetPlayer(&p->mUnknown336), pData, angle, (unsigned short)key, pBlock->mUnknown1F);
        PlyrContactCommandSetAnchor(&command.command, (AnimFileStateAnimList_t *)table, 0);
        PlayerActionAnimSetupAlign(pBlock, p, &command.view);
        break;
    case 195: case 196: case 197: case 210: case 224: case 228: case 229: case 230: case 235: case 237:
        AnimFileGetStateAnimList(1, key, (AnimFileStateAnimList_t *)table);
        PlyrContactCommandInit(&command.command, p, 0, 0, 0, (unsigned short)key, pBlock->mUnknown1F);
        PlyrContactCommandSetAnchor(&command.command, (AnimFileStateAnimList_t *)table, pRecord->mUnknown0);
        PlayerActionAnimSetupAlign(pBlock, p, &command.view);
        break;
    }
}

extern "C" void PlayerActionAnimUpdatePairAlign(PlyrInfo_t *p, AnimAlignState_t *pBlock)
{
    PlyrAlignAnchor_t *pState = (PlyrAlignAnchor_t *)p->mUnknown1160.mUnknown12;
    AnimChannel_t *pEntry = &p->mpUnknown800[pBlock->mUnknown1D];
    AnimChannel_t *pOtherEntry = 0;
    PlyrInfo_t *pOther = 0;
    AnimStStateData_t *pOtherBlock = 0;
    int index;
    if (AnimStGetCurrentState(p->mpUnknown792) == 181 || AnimStGetCurrentState(p->mpUnknown792) == 186) {
        pOther = PlyrGet(p->mIdBytes[2] ^ 1, p->mpState->mUnknown3[0]);
        index = AnimChanGetStateChannelByIndex(pOther->mpUnknown796, pOther->mpUnknown800, pBlock->mUnknown18, 0);
    } else {
        index = 0xFFFF;
    }
    Vec2_t point = ((PlyrAlignAnchor_t *)p->mUnknown1160.mUnknown12)->mUnknown4;
    if (index != 0xFFFF) {
        pOtherEntry = &pOther->mpUnknown800[index];
        pOtherBlock = AnimStGetStateData(pOther->mpUnknown792, pBlock->mUnknown18);
    }
    if (pBlock->mUnknown3E > 0) {
        Vec2_t rotated;
        FieldPoint_t delta;
        --pBlock->mUnknown3E;
        if (pState->mUnknown12 == 1) {
            Vec2Rotate(&rotated, &pBlock->mUnknownC, pBlock->mUnknown38);
            Vec2Sub(&delta, &rotated, &pBlock->mUnknownC);
            Vec2Add(&pBlock->mUnknown4, &pBlock->mUnknown4, &delta);
            pBlock->mUnknownC = rotated;
            pBlock->mUnknown14 += pBlock->mUnknown38;
        } else {
            Vec2Sub(&delta, &pBlock->mUnknown4, &point);
            Vec2Rotate(&rotated, &delta, pBlock->mUnknown38);
            Vec2Sub(&delta, &rotated, &delta);
            Vec2Add(&pBlock->mUnknown4, &pBlock->mUnknown4, &delta);
            Vec2Rotate(&rotated, &pBlock->mUnknownC, pBlock->mUnknown38);
            Vec2Sub(&delta, &rotated, &pBlock->mUnknownC);
            pBlock->mUnknownC = rotated;
            Vec2Add(&p->mMotion, &p->mMotion, &delta);
            if (index != 0xFFFF) {
                Vec2Add(&pOther->mMotion, &pOther->mMotion, &delta);
                PlayerActionAnimShiftPartner(pOther, delta, 0, pBlock->mUnknown18);
            }
        }
        p->mMotion.mFacing = (p->mMotion.mFacing + pBlock->mUnknown38) & 0xFFFFFF;
        p->mpUnknown800[pBlock->mUnknown1D].mUnknownC = (pEntry->mUnknownC + pBlock->mUnknown38) & 0xFFFFFF;
        if (index != 0xFFFF) {
            FieldPoint_t delta;
            Vec2_t rotated;
            FieldPoint_t offset;
            Vec2Sub(&delta, &pOther->mMotion, &p->mMotion);
            Vec2Rotate(&rotated, &delta, pBlock->mUnknown38);
            Vec2Add(&pOther->mMotion, &rotated, &p->mMotion);
            pOther->mMotion.mFacing = (pOther->mMotion.mFacing + pBlock->mUnknown38) & 0xFFFFFF;
            pOtherEntry->mUnknownC = (pOtherEntry->mUnknownC + pBlock->mUnknown38) & 0xFFFFFF;
            Vec2Sub(&delta, &pOtherBlock->mUnknown4, &p->mMotion);
            Vec2Rotate(&rotated, &delta, pBlock->mUnknown38);
            Vec2Sub(&offset, &rotated, &delta);
            PlayerActionAnimShiftPartner(pOther, offset, pBlock->mUnknown38, pBlock->mUnknown18);
        }
    } else if (pBlock->mUnknown3E == 0) {
        --pBlock->mUnknown3E;
        if (pState->mUnknown12 == 1) {
            Vec2_t rotated;
            FieldPoint_t delta;
            Vec2Rotate(&rotated, (char *)pEntry + 36, pState->mUnknown1C);
            Vec2Sub(&delta, &p->mMotion, &pState->mUnknown14);
            Vec2Sub(&delta, &delta, &rotated);
            Vec2Add(&pBlock->mUnknown4, &pBlock->mUnknown4, &delta);
            Vec2Sub(&pBlock->mUnknownC, &point, &pBlock->mUnknown4);
        } else {
            Vec2Sub(&pBlock->mUnknownC, &point, &pBlock->mUnknown4);
        }
        pBlock->mUnknownC.mX /= (float)pBlock->mUnknown3F;
        pBlock->mUnknownC.mY /= (float)pBlock->mUnknown3F;
    }
    if (pBlock->mUnknown3E < 0 && pBlock->mUnknown3F > 0) {
        --pBlock->mUnknown3F;
        Vec2Add(&pBlock->mUnknown4, &pBlock->mUnknown4, &pBlock->mUnknownC);
        Vec2Add(&p->mMotion, &p->mMotion, &pBlock->mUnknownC);
        if (index != 0xFFFF) {
            Vec2Add(&pOther->mMotion, &pOther->mMotion, &pBlock->mUnknownC);
            PlayerActionAnimShiftPartner(pOther, *(FieldPoint_t *)&pBlock->mUnknownC, 0, pBlock->mUnknown18);
        }
    }
    if (pBlock->mUnknown3F == 0) {
        --pBlock->mUnknown3F;
        Vec3_t position;
        position.mX = pBlock->mUnknown4.mX;
        position.mY = pBlock->mUnknown4.mY;
        position.mZ = pBlock->mUnknownC.mX;
        if (ScrmIsFieldFlipped()) {
            position.mX = -position.mX;
            position.mY = -position.mY;
        }
        float distance;
        void *pSurface = BigObjFindNearestOfType(&position, 7, &distance);
        if (pSurface && !(distance >= 1.6f)) HotspotFrameTouch(pSurface, p);
    }
}

extern "C" void PlayerActionAnimShiftPartner(PlyrInfo_t *p, FieldPoint_t offset, int angle, int key)
{
    if (key == AnimStGetCurrentState(p->mpUnknown792)) {
        AnimStStateData_t *pRecord = AnimStGetStateData(p->mpUnknown792, key);
        if (pRecord) {
            if (pRecord->mUnknown1C) {
                pRecord->mUnknown4 += offset.mX;
                pRecord->mUnknown14 = (pRecord->mUnknown14 + angle) & 0xFFFFFF;
                pRecord->mUnknown8 += offset.mY;
            }
            p->mpUnknown800[pRecord->mUnknown1D].mUnknownC =
                (p->mpUnknown800[pRecord->mUnknown1D].mUnknownC + angle) & 0xFFFFFF;
        }
    }
}

extern "C" int PlayerActionAnimGenericPhase(AnimFileStateAnimList_t *pTable, unsigned short key, void *pData, AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int mode)
{
    AnimAlignState_t *pBlock = (AnimAlignState_t *)AnimStGetStateData(p->mpUnknown792, key);
    switch (mode) {
    case 0: {
        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        int first = p->mUnknown1008.mUnknown0;
        first |= p->mUnknown1008.mUnknown1 << 8;
        int second = p->mUnknown1008.mUnknown2;
        second |= p->mUnknown1011 << 8;
        pBlock->mUnknown1D = AnimChanStartAnim(pData, pEntries, second, first, key, p, 1.0f);
        pBlock->mUnknown18 = key;
        if (PlayerActionAnimIsFlaggedKey(key)) p->mFlags |= 512;
        switch (key) {
        case 49: case 50: case 51: case 52: case 53: case 54: case 55:
        case 59: case 60:
        case 106: case 107:
            if (p->mUnknown512.mUnknown14 == 5) {
                float rate = p->mUnknown512.mUnknown0 + 0.8f;
                AnimSeqSetSpeed(&pEntries[pBlock->mUnknown1D].mUnknown4C, MathInverse(rate <= 1.2f ? rate : 1.2f));
            }
            break;
        case 172: case 173: {
            for (unsigned short i = 0; i < pTable->mCount; i++) {
                if (second == pTable->mEntries[i].mUnknown0) {
                    AnimAlignNodeTable_t *pRecords = (AnimAlignNodeTable_t *)AnimFileGetStateData(pTable->mEntries[i].mUnknown2 & 0x7FFF, p->mpUnknown796->mUnknown2);
                    if (pRecords->mEntries[0].mUnknown0 == first || pRecords->mEntries[1].mUnknown0 == first) {
                        pBlock->mUnknown3C = ((unsigned char *)pTable->mEntries[i].mpInfo)[4];
                        break;
                    }
                }
            }
            PlyrInfo_t *pA, *pB;
            if (p->mpState->mId == 16) {
                pA = p;
                pB = PlyrRefGetPlayer(&p->mUnknown336);
            } else {
                pA = PlyrRefGetPlayer(&p->mUnknown336);
                pB = p;
            }
            float rate = PlyrHitGetPowerRatio(pA, pB);
            AnimSeqSetSpeed(&pEntries[pBlock->mUnknown1D].mUnknown4C, MathInverse(rate));
            break;
        }
        }
        PlayerActionAnimFindAlignTarget(p, pBlock, first);
        if (pBlock->mUnknown1F) {
            AnimChannel_t *pEntry = &pEntries[pBlock->mUnknown1D];
            AnimChanSetMirrored(pEntry, !AnimChanIsMirrored(pEntry));
            pBlock->mUnknown1F = AnimChanIsMirrored(&pEntries[pBlock->mUnknown1D]);
        }
        AnimMomentumInit(&pBlock->mUnknown20, p, pBlock->mUnknown1D);
        pBlock->mUnknown1E = ScrmIsFieldFlipped();
        break;
    }
    case 2:
        if (AnimStGetCurrentState(p->mpUnknown792) == key) {
            int orientation = ScrmIsFieldFlipped();
            if (orientation != pBlock->mUnknown1E) {
                pBlock->mUnknown1E = orientation;
                if (pBlock->mUnknown1C) {
                    pBlock->mUnknown4.mX = -pBlock->mUnknown4.mX;
                    pBlock->mUnknown4.mY = -pBlock->mUnknown4.mY;
                    pBlock->mUnknown14 = (pBlock->mUnknown14 + 0x800000) & 0xFFFFFF;
                } else if (key == 181 || key == 186) PlayerActionAnimMirrorAlign(p, (AnimStStateData_t *)pBlock);
            }
            if (key == 181 || key == 186) PlayerActionAnimUpdatePairAlign(p, pBlock);
            if (pBlock->mUnknown1C) PlayerActionAnimBlendAlign(p, pBlock);
            if (AnimStGetCurrentState(p->mpUnknown792) == 94 || AnimStGetCurrentState(p->mpUnknown792) == 95 || AnimStGetCurrentState(p->mpUnknown792) == 234) AnimMomentumUpdateLinked(&pBlock->mUnknown20, p);
            else AnimMomentumUpdate(&pBlock->mUnknown20, p);
        } else if (!PlayerActionAnimIsFlaggedKey(AnimStGetCurrentState(p->mpUnknown792))) p->mFlags &= ~512;
        switch (key) {
        case 172: case 173:
            if (p->mFlags & 4) PlyrContactStartEngage(p, key, pBlock->mUnknown3C);
            break;
        }
        break;
    case 1: case 3:
        pBlock->mUnknown1C = 0;
        if (key == AnimStGetCurrentState(p->mpUnknown792) || !PlayerActionAnimIsFlaggedKey(AnimStGetCurrentState(p->mpUnknown792))) p->mFlags &= ~512;
        break;
    }
    return 0;
}

extern "C" void PlayerActionAnimMirrorAlign(PlyrInfo_t *p, AnimStStateData_t *pRecord)
{
    PlyrAlignAnchor_t *pBlock = (PlyrAlignAnchor_t *)p->mUnknown1160.mUnknown12;
    pRecord->mUnknown4 = -pRecord->mUnknown4;
    pRecord->mUnknown8 = -pRecord->mUnknown8;
    pRecord->mUnknownC = -pRecord->mUnknownC;
    pRecord->mUnknown10 = -pRecord->mUnknown10;
    pRecord->mUnknown14 = (pRecord->mUnknown14 + 0x800000) & 0xFFFFFF;
    pBlock->mUnknown0 = (pBlock->mUnknown0 + 0x800000) & 0xFFFFFF;
    pBlock->mUnknown4.mX = -pBlock->mUnknown4.mX;
    pBlock->mUnknown4.mY = -pBlock->mUnknown4.mY;
    pBlock->mUnknown14.mX = -pBlock->mUnknown14.mX;
    pBlock->mUnknown14.mY = -pBlock->mUnknown14.mY;
    pBlock->mUnknown1C = (pBlock->mUnknown1C + 0x800000) & 0xFFFFFF;
}
