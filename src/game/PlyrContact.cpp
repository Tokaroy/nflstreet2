// PlyrContact.cpp: player contact: hits, tackles, reactions, wall hits and breaking
// tackles, plus the game-info team getters.


extern "C" int PlyrContactCanSpecialHit(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    int result = 0;

    if (GamebreakerIsPlayer(ScrmGetDefenseTeam(), p) && GamebreakerGetPursueFlag(ScrmGetOffenseTeam()) == 0) {
        result = SyncRandGetRange(0, 100) < 100;
    }
    if (PossTestCarrierBall(pOther)) {
        result = 0;
    }
    if (result) {
        if (BallGetCurrentHolder() != pOther) {
            result = 0;
        }
        if (p->mpState->mId == 12 || p->mpState->mId == 94) {
            result = 0;
        }
    }
    return result;
}

extern "C" int PlyrContactTestEvenHit(PlyrInfo_t *p, PlyrInfo_t *pOther, int roll, int chance)
{
    int result = 1;
    FieldPoint_t point;
    int high;
    int low;
    float ratio;

    if (MiniGameGetType() == 0 && (p == 0 || PlyrStateQueueFind(0, p->mpState, 51, 0xFFFF) != 0xFFFF)) {
        result = 0;
    }
    point = ScrmGetBallSpot();
    high = chance < roll ? roll : chance;
    low = chance > roll ? roll : chance;
    if (high != 0) {
        ratio = (float)low / (float)high;
    } else {
        ratio = 0.0f;
    }
    if (!(ratio > 0.65f)) {
        result = 0;
    }
    if (PlyrContactIsGamebreakerOffense(pOther) || (!GamebreakerGetPursueFlag(pOther->mIdBytes[2]) && GamebreakerIsPlayer(p->mIdBytes[2], p))) {
        result = 0;
    }
    if (PlayerMoveGetKind(pOther)) {
        result = 0;
    }
    if (BallGetCurrentHolder() != pOther) {
        result = 0;
    }
    if (MathAngleDiff(pOther->mMotion.mFacing, 0x400000) > (int)(_PlyrContact_fEvenHitMaxAngle * 46603.37890625f)) {
        result = 0;
    }
    if (MathAngleDiff(pOther->mMotion.mFacing, 0x400000) > (int)(_PlyrContact_fEvenHitSideMinAngle * 46603.37890625f) &&
        MathAngleDiff(pOther->mMotion.mFacing, 0x400000) < (int)(_PlyrContact_fEvenHitSideMaxAngle * 46603.37890625f) &&
        fabsf(pOther->mMotion.mPos.mX) > ScrmGetSidelineX() - _PlyrContact_fEvenHitSidelineMargin) {
        result = 0;
    }
    if (PlyrHitGetOpponent(pOther)) {
        result = 0;
    }
    if (pOther->mpState->mId == 15 || pOther->mpState->mId == 18) {
        result = 0;
    }
    if ((pOther->mpState[1].mId == 15 || pOther->mpState[1].mId == 18) && pOther->mMotion.mPos.mY < point.mY) {
        result = 0;
    }
    if (p->mUnknown1160.mUnknown52) {
        result = 0;
    }
    if (MathAngleDiff(pOther->mMotion.mFacing, p->mMotion.mFacing) > 0x400000) {
        if (AnimStGetCurrentState(pOther->mpUnknown792) == 225) {
            result = 0;
        }
        if (AnimStGetCurrentState(pOther->mpUnknown792) == 67 && CatchAnimGetRecord(pOther->mpState->mUnknown2)->mUnknown4 == 4) {
            result = 0;
        }
    }
    return result;
}

extern "C" void PlyrContactSetEngaged(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    if (p->mUnknown528.mUnknown15 != 7 && p->mUnknown528.mUnknown15 != 9) {
        TurboTrySpend(p, 10, 1);
    }
    TurboTrySpend(pOther, 9, 1);
}

extern "C" void PlyrContactQueryPutFirst(PlyrContactQuery_t *pQuery, PlyrInfo_t *pTarget)
{
    unsigned char i;
    PlyrInfo_t *pTemp;

    memcpy(pQuery->mpUnknown4Entries, _PlyrContact_apTacklers, sizeof(_PlyrContact_apTacklers));
    for (i = 0; i < 7; i++) {
        if (pTarget == pQuery->mpUnknown4Entries[i]) {
            pTemp = pQuery->mpUnknown4Entries[0];
            pQuery->mpUnknown4Entries[0] = pTarget;
            pQuery->mpUnknown4Entries[i] = pTemp;
            break;
        }
    }
    if (i == 7) {
        pQuery->mpUnknown4Entries[0] = pTarget;
    }
}

extern "C" int PlyrContactScaleByRating(PlyrInfo_t *p, PlyrInfo_t *pOther, int value, int useModifier)
{
    int rating;
    float scale;

    rating = p->mRatings[2] < 0 ? 0 : (p->mRatings[2] > 255 ? 255 : p->mRatings[2]);
    scale = rating * 0.00078431377f + 0.05f;
    scale = scale < 0.05f ? 0.05f : (scale > 0.25f ? 0.25f : scale);
    if (useModifier) {
        scale *= PlayerGetActionScale(5, p);
    }
    return value * scale;
}

extern "C" int PlyrContactIsGamebreakerOffense(PlyrInfo_t *p)
{
    int result = 0;

    if (p != 0) {
        result = GamebreakerGetPursueFlag(p->mIdBytes[2]) == 2;
    }
    return result;
}

extern "C" int PlyrContactAdjustHitPower(PlyrInfo_t *p, PlyrInfo_t *pOther, int value)
{
    PlyrEngageBlock_t *pBlock;
    FieldPoint_t delta;
    int angle;
    int reduction;

    switch (pOther->mpState->mId) {
    case 28:
        if (AnimStGetCurrentState(p->mpUnknown792) == 225) {
            value = value * 0.5f;
        }
        break;
    case 12:
        value += value >> 5;
        break;
    case 10:
        value >>= 1;
        break;
    }
    if (pOther->mMotion.mPos.mZ > 0.0f) {
        value -= value >> 2;
    }
    pBlock = &pOther->mBlock1032;
    if (pBlock->mUnknown0 == 4) {
        value -= value >> 2;
        PlyrRefGetPlayer(&pBlock->mUnknown4);
        if (pBlock->mUnknown95[1] == 0 || pBlock->mUnknown95[0] == 0) {
            value >>= 1;
        }
    }
    if (PlayerActionDiveIsActive(pOther)) {
        value = 100;
    }
    reduction = 0;
    if (value > 0) {
        Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        angle = MathArcTan2(delta.mY, delta.mX);
        switch (p->mUnknown528.mUnknown15) {
        case 6:
        case 7:
            if (((angle - p->mMotion.mFacing) & 0xFFFFFF) > 0x800000) {
                reduction = PlyrContactScaleByRating(p, pOther, value, 0);
            }
            break;
        case 8:
        case 9:
            if (((angle - p->mMotion.mFacing) & 0xFFFFFF) < 0x800000) {
                reduction = PlyrContactScaleByRating(p, pOther, value, 0);
            }
            break;
        default:
            switch (p->mpState->mId) {
            case 35:
                reduction = value >> 2;
                break;
            case 34:
                reduction = value >> 3;
                break;
            }
            break;
        }
        reduction = GameSkillScaleHitReduction(p->mIdBytes[2], reduction);
    }
    return value - reduction;
}

extern "C" void PlyrContactApplyTackle(PlyrInfo_t *p, int value)
{
    PlyrInfo_t *pOther = PlyrRefGetPlayer(&p->mUnknown560.mUnknown40);

    PlyrContactSendCarrierHit(p);
    if (p->mpState->mId == 10) {
        ScrmSetTackler(PlyrRefGetPlayer(&p->mUnknown560.mUnknown48));
        p->mFlags |= 0x10000;
        p->mFlags &= ~0x80000;
        PlyrContactFinish(p, pOther, 0, 0);
    }
    if (pOther != 0 && PlyrContactIsKnockable(pOther, value)) {
        PlyrContactSendCarrierHit(pOther);
    }
}

extern "C" void PlyrContactApplyHit(PlyrInfo_t *p, int value, int chance)
{
    PlyrInfo_t *pOther = PlyrRefGetPlayer(&p->mUnknown560.mUnknown40);
    int contactApplied = 0;
    int mode = 12;
    int fromBehind = 0;
    int stripped = 0;
    int canStrip;
    int canKnock;
    FieldPoint_t delta;
    int angle;
    int stripChance;
    int knockChance;
    int roll;
    GameEventRecord_t *pRecord;
    int ok;

    if (pOther != 0 && PlyrContactIsKnockable(pOther, value)) {
        Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
        canStrip = 0;
        canKnock = 0;
        angle = MathArcTan2(delta.mY, delta.mX);
        switch (p->mUnknown528.mUnknown15) {
        case 6:
            if (((angle - p->mMotion.mFacing) & 0xFFFFFF) > 0x800000) {
                fromBehind = 1;
                canStrip = 1;
                canKnock = 1;
            }
            break;
        case 8:
            if (((angle - p->mMotion.mFacing) & 0xFFFFFF) < 0x800000) {
                fromBehind = 1;
                canStrip = 1;
                canKnock = 1;
            }
            break;
        }
        if (TurboIsStateSevenOrNine(p->mUnknown528.mUnknown15)) {
            mode = 2;
        }
        if (canStrip || canKnock) {
            stripChance = p->mRatings[2] / 4 + p->mUnknown2904Float * 0.25f;
            stripChance -= (int)(pOther->mRatings[5] / 4 + pOther->mUnknown2904Float * 0.25f);
            stripChance += SyncRandGetRange(0, 100 - chance);
            if (stripChance > 50) {
                stripChance = 50;
            }
            if (mode == 2 && fromBehind) {
                stripChance = stripChance * PlayerGetActionScale(5, p);
            }
            if (TurboTrySpend(pOther, 9, 0)) {
                stripChance = stripChance * PlayerGetActionScale(7, pOther);
            }
            if (PlyrContactIsGamebreakerOffense(p)) {
                stripChance = _PlyrContact_fStripChance * 100.0f;
            }
            knockChance = stripChance * 2 / 3;
            roll = SyncRandGetRange(0, 100);
            if (stripChance > 0 && stripChance > roll && canStrip && PlyrContactSendPush(pOther, p)) {
                PlyrContactSetEngaged(p, pOther);
                contactApplied = 1;
                stripped = 1;
                if (PlyrContactIsGamebreakerOffense(p) == 0) {
                    pRecord = GameEventNewRecord();
                    PlyrRefSetPlayer(p, &pRecord->mUnknown0);
                    pRecord->mUnknownC = p->mMotion.mPos.mX;
                    pRecord->mUnknown10 = p->mMotion.mPos.mY;
                    pRecord->mUnknown14 = 38;
                    pRecord->mUnknown16 = 0;
                    GameEventCommit();
                }
                p->mUnknown1160.mUnknown44++;
                StyleTrackerOnBrokenTackle(p);
                GamebreakerOnEvent(13, p->mIdBytes[2], p);
            }
            if (knockChance > 0 && knockChance > roll && canKnock && !stripped && PlyrContactIsKnockable(pOther, value)) {
                if (!contactApplied) {
                    PlyrContactSetEngaged(p, pOther);
                    contactApplied = 1;
                }
                AssignTrySendKnock(pOther);
            }
        }
    }
    if (!stripped) {
        ok = 1;
        if (!MiniGameGetType() && (pOther == 0 || PlyrStateQueueFind(0, pOther->mpState, 51, 0xFFFF) != 0xFFFF)) {
            ok = 0;
        }
        if (ok) {
            PlyrContactApplyKnockdown(p, value);
            if (!contactApplied) {
                PlyrContactSetEngaged(p, pOther);
            }
        }
    }
    PlyrContactFinish(p, pOther, 0, 0);
}

extern "C" void PlyrContactApplyKnockdown(PlyrInfo_t *p, int value)
{
    PlyrInfo_t *pOther = PlyrRefGetPlayer(&p->mUnknown560.mUnknown40);
    GameEventRecord_t *pRecord;

    AssignTrySendKnock(p);
    if (p->mpState->mId == 58 && PlyrContactIsGamebreakerOffense(p) == 0) {
        pRecord = GameEventNewRecord();
        PlyrRefSetPlayer(p, &pRecord->mUnknown0);
        pRecord->mUnknownC = p->mMotion.mPos.mX;
        pRecord->mUnknown10 = p->mMotion.mPos.mY;
        pRecord->mUnknown14 = 38;
        pRecord->mUnknown16 = 0;
        GameEventCommit();
    }
    if (pOther != 0 && SyncRandGetRange(0, 255) > pOther->mRatings[0] && PlyrContactIsKnockable(pOther, value)) {
        AssignTrySendKnock(pOther);
    }
}

static inline int _ContactNotFlag800(PlyrInfo_t *p)
{
    return !(p->mFlags & 0x800);
}

static inline int _ContactStateNot14(PlyrInfo_t *p)
{
    return p->mUnknown344Word != 14;
}

static inline int _ContactPlayKindNot8(void)
{
    return AssignPlayInfoGetPassRecord()->mUnknown4 != 8;
}

extern "C" int PlyrContactIsKnockable(PlyrInfo_t *p, int value)
{
    PlyrStateQueueEntry_t *pState = p->mpState;
    int result = 1;
    Vec3_t pos;
    void *pKind;
    int handle;

    if (AssignEngageIsEngaged(p) != 0) {
        result = 0;
    } else {
        switch (pState->mId) {
        case 28:
            CatchAnimUnpackHandle(pState->mUnknown1, pState->mUnknown2, &pKind, &handle);
            if (CatchAnimGetType(handle) == 5) {
                result = 0;
            }
            PlyrGetJointWorldPos(p, 0, &pos, 0);
            if (pos.mZ > 2.25f) {
                result = 0;
            }
            break;
        case 36:
            if (AnimStGetCurrentState(p->mpUnknown792) == 228) {
                PlyrGetJointWorldPos(p, 0, &pos, 0);
                if (pos.mZ > 1.75f) {
                    result = 0;
                }
            }
            break;
        case 12:
            if (AnimStGetCurrentState(p->mpUnknown792) == 237) {
                PlyrGetJointWorldPos(p, 0, &pos, 0);
                if (pos.mZ > 1.75f) {
                    result = 0;
                }
            } else {
                result = 0;
            }
            break;
        case 15:
            PlyrGetJointWorldPos(p, 0, &pos, 0);
            if (pos.mZ > 1.75f) {
                result = 0;
            }
            break;
        case 50:
            result = 0;
            break;
        case 16:
            if (PlyrHitImpactIsContested(p) != 0) {
                break;
            }
            /* fall through */
        case 10:
        case 11:
        case 32:
            result = (p->mFlags & 0x80000) != 0;
            break;
        case 57:
            result = LooseBallIsIdleOrKind2(p);
            break;
        case 26:
            if (value == 7 || value == 24) {
                result = 0;
            } else {
                result = _ContactStateNot14(p);
            }
            break;
        case 25:
            if (value == 7 || value == 24) {
                result = 0;
            } else {
                result = _ContactPlayKindNot8();
            }
            break;
        default:
            result = _ContactNotFlag800(p);
            break;
        }
    }
    return result;
}

extern "C" int PlyrContactCanHit(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    PlyrStateQueueEntry_t *pState = p->mpState;
    int result = 1;
    PlyrInfo_t *pBlocker = 0;

    switch (AnimStGetCurrentState(p->mpUnknown792)) {
    case 67:
    case 224:
    case 225:
    case 227:
        if (BallGetCurrentHolder() == 0) {
            result = 0;
        }
        break;
    }
    switch (pState->mId) {
    case 17:
        if (PlyrHitGetOpponent(pOther) != p) {
            result = 0;
        }
        break;
    case 10:
        if (PlyrRefGetPlayer(&p->mUnknown560.mUnknown40) != pOther) {
            result = 0;
        }
        break;
    case 12:
    case 94:
        switch (AnimStGetCurrentState(pOther->mpUnknown792)) {
        case 228:
        case 229:
        case 237:
            result = 0;
            break;
        }
        if (!AssignIsLaneClear(p, pOther, &pBlocker) && pBlocker != 0 && !(pBlocker->mFlags & 0x800)) {
            result = 0;
        }
        break;
    default:
        if (Vec2Distance(&pOther->mMotion.mPos, &p->mMotion.mPos) > 3.0f
            || (!AssignIsLaneClear(p, pOther, &pBlocker) ? (pBlocker != 0 && !(pBlocker->mFlags & 0x800)) : (p->mFlags & 0x20000) != 0)) {
            result = 0;
        }
        break;
    case 51:
    case 89:
        result = 0;
        break;
    }
    return result;
}

extern "C" void PlyrContactGetAnimIds(PlyrInfo_t *p, int value, int *pA, int *pB, int *pC)
{
    if (value == 0 && MiniGameGetType() && !ScrmTestPlayFlag(0) && AssignPlayHasSlots() && BallGetCurrentHolder() == p) {
        *pA = 94;
        *pB = 93;
        *pC = 164;
    } else {
        *pA = 95;
        *pB = 96;
        if (p->mpState->mId == 16 && PlyrHitGetOpponent(p)) {
            *pC = 247;
        } else {
            *pC = 164;
        }
    }
}

extern "C" int PlyrContactGetTackleChance(PlyrInfo_t *p, PlyrContactDodgeInfo_t *pSource, PlyrInfo_t *pOther, int value)
{
    PlyrInfo_t *pTarget;
    float *pStats;
    float *pTargetStats;
    int diff;
    int ratingScore;
    int speedScore;
    float speedDiff;
    int total;
    int chance;
    float bonus;
    float partnerRating;
    float scale;
    PlyrInfo_t *pPartner;
    unsigned char shift;

    if (ScrmIsNotReplay() == 0) {
        if (pSource != 0 && pOther == 0) {
            pTarget = PlyrRefGetPlayer(&pSource->mUnknown40);
        } else {
            pTarget = pOther;
        }
        if ((MiniGameGetType() || (pTarget != 0 && PlyrStateQueueFind(0, pTarget->mpState, 51, 0xFFFF) == 0xFFFF))
            && pTarget != 0 && PlyrContactIsKnockable(p, value) && PlyrContactCanHit(pTarget, p)) {
            if (PlyrContactHasPending(pTarget, p)) {
                return pTarget->mUnknown1221;
            }
            pStats = &p->mUnknown2900;
            pTargetStats = &pTarget->mUnknown2900;
            diff = pTarget->mRatings[5] - p->mRatings[2];
            if (diff > 0) {
                ratingScore = diff * 30 / 255.0f + 70.0f;
            } else {
                ratingScore = diff * 70 / 255.0f + 70.0f;
            }
            ratingScore *= 0.5f;
            speedDiff = pTargetStats[1] * pTarget->mMotion.mUnknown28 - pStats[1] * p->mMotion.mUnknown28;
            if (speedDiff > 0.0f) {
                speedScore = speedDiff * 30.0f / (gPlyrMoveFwdSpeed * 415.0f) + 70.0f;
            } else {
                speedScore = speedDiff * 70.0f / (gPlyrMoveFwdSpeed * 415.0f) + 70.0f;
            }
            speedScore *= 0.5f;
            total = ratingScore + speedScore;
            chance = total < 0 ? 0 : (total > 100 ? 100 : total);
            if (pSource == 0 || pSource->mUnknown0 == 0
                || (ScrmSpotRecordHit(p, &pTarget->mId), !PlyrContactIsCompatible(pSource, pTarget->mpState->mId))
                || PlyrContactRaisePower(pTarget, pSource->mUnknown32)) {
                if (chance != 0) {
                    chance = GameSkillScaleContactChance(pTarget->mIdBytes[2], chance);
                    chance = PlyrContactAdjustHitPower(p, pTarget, chance);
                    if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) != 255 && PlyrCtrlGetTeamPad(pTarget->mIdBytes[2]) == 255) {
                        bonus = PlayTrackGetPlayIdRate() * 0.25f;
                        chance += (int)(chance * bonus);
                        if (!ScrmGetPlayTurnovers() && AssignPlayHasSlots() && (p->mFlags & 0x8000)) {
                            bonus = PlayTrackGetResult5Rate() * 0.25f;
                            chance += (int)(chance * bonus);
                        }
                    }
                    if (pSource != 0) {
                        chance += (pSource->mUnknown53 - 1) * 5;
                    }
                    pPartner = PlyrHitGetOpponent(p);
                    if (pPartner != 0) {
                        partnerRating = pPartner->mRatings[5] / 255.0f;
                        chance += (int)(partnerRating * 40.0f);
                    }
                    chance = CatchUpAdjustContactChance(p->mIdBytes[2], chance);
                    if (p->mpState->mId == 28 && (ScrmTestPlayFlag(11) == 1 || ScrmTestPlayFlag(12) == 1)) {
                        chance += chance / 2;
                    }
                }
                scale = 0.0f;
                if (TurboTrySpend(pTarget, 9, 0)) {
                    scale = PlayerGetActionScale(7, pTarget) - 1.0f;
                }
                if (TurboTrySpend(p, 10, 0)) {
                    scale -= PlayerGetActionScale(8, p) - 1.0f;
                }
                chance = chance + chance * scale;
                if (!PlyrContactIsGamebreakerOffense(p)) {
                    shift = p->mUnknown1160.mUnknown48 / _PlyrContact_uTackleChanceDivisor;
                    if (shift != 0) {
                        chance = chance < 0 ? 0 : (chance > 95 ? 95 : chance);
                        chance += (100 - chance) >> shift;
                    }
                }
            } else {
                return 0;
            }
        } else {
            return 0;
        }
    } else {
        return 0;
    }
    return chance < 20 ? 20 : (chance > 95 ? 95 : chance);
}

extern "C" int PlyrContactGetDodgeChance(PlyrInfo_t *p, PlyrContactDodgeInfo_t *pSource, PlyrInfo_t *pOther, int value,
                           int chance)
{
    int result = 0;

    if (p->mFlags & 0x2000) {
        return 0;
    }
    if (pSource != 0 && pOther == 0) {
        pOther = PlyrRefGetPlayer(&pSource->mUnknown40);
    }
    if (pOther != 0 && PlyrContactIsKnockable(p, value) && PlyrContactCanHit(pOther, p)) {
        if (PlayerMoveGetKind(p) || (pOther != 0 && PlayerActionDiveIsActive(pOther))) {
            return 0;
        }
        if (GamebreakerGetPursueFlag(p->mIdBytes[2]) == 0 && GamebreakerIsPlayer(pOther->mIdBytes[2], pOther)) {
            return 0;
        }
        result = 100 - chance;
    }
    return result;
}

extern "C" int PlyrContactCanTackle(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    void *pA;
    int b;

    if (pOther == 0 || GamePlayGetMode() != 3 || (p->mFlags & 0x800) || (pOther->mFlags & 0x800)
        || p->mIdBytes[2] != ScrmGetDefenseTeam() || pOther == p || (pOther->mId & 0xFF) != 1
        || (pOther->mId >> 8 & 0xFF) == p->mIdBytes[2]) {
        return 0;
    }
    switch (p->mpState->mId) {
    case 17:
        if (PlyrHitGetOpponent(pOther) == p) {
            break;
        }
        return 0;
    case 10:
    case 11:
        return 0;
    case 28:
        CatchAnimUnpackHandle(p->mpState->mUnknown1, p->mpState->mUnknown2, &pA, &b);
        if (CatchAnimGetType(b) == 5) {
            return 0;
        }
        break;
    }
    switch (pOther->mpState->mId) {
    case 28:
        CatchAnimUnpackHandle(pOther->mpState->mUnknown1, pOther->mpState->mUnknown2, &pA, &b);
        if (CatchAnimGetType(b) == 5) {
            return 0;
        }
        break;
    case 26:
        if (HandoffIsStarting(pOther)) {
            return 0;
        }
        break;
    }
    if (!PlyrContactCanHit(p, pOther) || !PlyrContactIsKnockable(pOther, pOther->mUnknown2914)) {
        return 0;
    }
    AssignEngageSysGetFrames();
    return 1;
}

extern "C" void PlyrContactNothing(PlyrInfo_t *p, PlyrInfo_t *pOther, int value)
{
}

extern "C" int PlyrContactIsCompatible(PlyrContactDodgeInfo_t *pSource, int value)
{
    PlyrInfo_t *pOwner = PlyrRefGetPlayer(&pSource->mUnknown40);
    int result;

    switch (pSource->mUnknown55) {
    case 9:
    case 10:
        return value == 12;
    case 6:
    case 8:
        switch (pSource->mUnknown54) {
        case 6:
        case 8:
            return 1;
        }
        return 0;
    case 1:
    case 3:
    case 5:
    case 7:
        switch (pSource->mUnknown54) {
        case 2:
        case 4:
        case 9:
        case 10:
            return 0;
        default:
            return 1;
        }
    case 2:
    case 4:
        switch (pSource->mUnknown54) {
        case 1:
        case 2:
        case 3:
        case 4:
        case 9:
        case 10:
            return 0;
        case 6:
        case 8:
            if (pOwner != 0 && (pOwner->mFlags & 0x800)) {
                result = 0;
            } else {
                result = 1;
            }
            return result;
        }
        break;
    case 0:
        result = 1;
        switch (pSource->mUnknown54) {
        case 9:
        case 10:
            result = 0;
            break;
        }
        return result;
    }
    return 1;
}

extern "C" int PlyrContactTryReaction(PlyrInfo_t *p, PlyrInfo_t *pOther, int type)
{
    PlyrContactQuery_t query;
    int result = 0;
    int kind = AnimStGetCurrentState(p->mpUnknown792);

    if (kind != 196 && type != -1) {
        PlyrContactQueryInit(&query);
        query.mUnknown56 = 0;
        query.mpUnknown0 = p;
        if (kind == 173) {
            if (PlyrHitGetOpponent(p) == pOther) {
                query.mUnknown36 = 0x18E38E;
                query.mUnknown44 = 2.0f;
            } else {
                return 0;
            }
        } else {
            query.mUnknown60 = 1;
            query.mUnknown36 = (int)(gPlyrContactTackleAngle * 46603.378f) * 4.0f;
            query.mUnknown44 = gPlyrContactTackleDist * 4.0f;
        }
        query.mUnknown52 = type;
        if (type == 247) {
            query.mUnknown54 = AnimStGetStateData(p->mpUnknown792, kind)->mUnknown3C;
        } else {
            query.mUnknown54 = 1;
        }
        if (!AssignEngageIsEngaged(pOther) && MathAngleDiff(p->mMotion.mUnknown32, pOther->mMotion.mFacing) <= 0x2AAAA9) {
            query.mUnknown32 = 0x800000;
        }
        PlyrContactQueryPutFirst(&query, pOther);
        result = PlyrContactRunQuery(&query);
    }
    if (result != 0) {
        p->mUnknown1219 = 0;
    }
    return result;
}

extern "C" int PlyrContactTryWallHit(PlyrInfo_t *p, PlyrInfo_t *pOther, int)
{
    PlyrContactQuery_t query;
    int result = 0;

    if (AnimStGetCurrentState(p->mpUnknown792) != 196 && LevelGetData()->mUnknown136 != 0
        && fabsf(p->mMotion.mPos.mX) > ScrmGetSidelineX() - _PlyrContact_fWallSidelineMargin) {
        PlyrContactQueryInit(&query);
        query.mpUnknown0 = p;
        query.mpUnknown4 = pOther;
        query.mUnknown36 = _PlyrContact_fWallQueryAngle * 46603.378f;
        query.mUnknown44 = _PlyrContact_fWallQueryValue;
        query.mUnknown52 = 181;
        query.mUnknown59 = 1;
        query.mUnknown60 = 1;
        result = PlyrContactRunQuery(&query);
    }
    if (result != 0) {
        AudmonEventPostArgs(44, &p->mMotion.mPos, 0, 0, 0);
        SndgSpchSetPlayFlags(8);
        p->mUnknown1219 = 0;
    }
    return result;
}

extern "C" int PlyrContactTryWallBreak(PlyrInfo_t *p, PlyrInfo_t *pOther, int)
{
    PlyrContactQuery_t query;
    int result = 0;

    if (AnimStGetCurrentState(p->mpUnknown792) != 196 && LevelGetData()->mUnknown136 != 0
        && fabsf(p->mMotion.mPos.mX) > ScrmGetSidelineX() - _PlyrContact_fWallSidelineMargin) {
        PlyrContactQueryInit(&query);
        query.mpUnknown0 = p;
        query.mpUnknown4 = pOther;
        query.mUnknown36 = _PlyrContact_fWallQueryAngle * 46603.378f;
        query.mUnknown44 = _PlyrContact_fWallQueryValue;
        query.mUnknown52 = 186;
        query.mUnknown59 = 1;
        query.mUnknown60 = 1;
        result = PlyrContactRunQuery(&query);
    }
    if (result != 0) {
        StyleTrackerOnBrokenTackle(p);
        GamebreakerOnEvent(13, p->mIdBytes[2], p);
        AudmonEventPostArgs(44, &p->mMotion.mPos, 0, 0, 0);
        SndgSpchSetPlayFlags(8);
        p->mUnknown1219 = 1;
    }
    return result;
}

extern "C" int PlyrContactTryTackleAnim(PlyrInfo_t *p, PlyrInfo_t *pOther, int type, float distance, int angle,
                           unsigned int chance)
{
    int result = 0;
    int count = 0;
    int otherBlocking = 0;
    int special = 0;
    PlyrContactQuery_t query;
    int kinds[5];
    unsigned int i;

    if (p->mpState->mId == 36 || AnimStGetCurrentState(p->mpUnknown792) == 229 || AnimStGetCurrentState(p->mpUnknown792) == 237) {
        special = 1;
    }
    if (pOther->mpState->mId == 12 || pOther->mpState->mId == 94) {
        otherBlocking = 1;
    }
    PlyrContactQueryInit(&query);
    query.mpUnknown0 = p;
    query.mpUnknown4 = pOther;
    query.mUnknown52 = type;
    if (special == 1) {
        query.mUnknown36 = 0xE38E3;
        query.mUnknown44 = 1.0f;
    } else if (otherBlocking == 1 && PlyrContactIsShallowPath(1, pOther)) {
        query.mUnknown36 = 0xAAAAA;
        query.mUnknown44 = 0.45f;
    } else {
        query.mUnknown44 = distance;
        query.mUnknown36 = angle * 46603.378f;
    }
    if (!AssignEngageIsEngaged(pOther) && MathAngleDiff(p->mMotion.mUnknown32, pOther->mMotion.mFacing) <= 0x2AAAA9) {
        query.mUnknown32 = 0x800000;
    }
    if (type != 94 && type != 234 && !(otherBlocking && PlyrContactIsShallowPath(1, pOther)) && !special) {
        if (SyncRandGetRange(0, 100) < chance) {
            kinds[count] = 3;
        } else {
            kinds[count] = 2;
        }
        if (PlyrContactIsFacingBack(pOther, p)) {
            kinds[count] = 3;
        }
    } else {
        kinds[count] = 1;
    }
    count++;
    for (i = 0; i < count; i++) {
        query.mUnknown54 = kinds[i];
        result = PlyrContactRunQuery(&query);
        if (result != 0) {
            break;
        }
    }
    if (result != 0) {
        PlyrContactStateExt_t *pBlock = &p->mUnknown1160Wide;

        pBlock->mUnknown59 = 0;
        pBlock->mUnknown56[1] = query.mUnknown54;
        unsigned char kind = pBlock->mUnknown56[1];
        pOther->mUnknown1160Wide.mUnknown56[1] = kind;
        // FAKEMATCH: dead increment of the finished loop index; its compare keeps kind a second use, so combine leaves the target's register copy
        if (kind != 0) i++;
    }
    return result;
}

extern "C" int PlyrContactTryAnim(PlyrInfo_t *p, PlyrInfo_t *pOther, int a, float value, int b)
{
    PlyrContactQuery_t query;
    int result = 0;

    PlyrContactQueryInit(&query);
    query.mUnknown56 = result;
    query.mUnknown36 = b;
    query.mUnknown44 = value;
    query.mUnknown52 = a;
    query.mUnknown54 = 255;
    query.mpUnknown0 = p;
    query.mpUnknown4 = pOther;
    result = PlyrContactRunQuery(&query);
    if (result != 0) {
        p->mUnknown1219 = 1;
        PlyrHitImpactStartMash(p, pOther);
    }
    return result;
}

extern "C" int PlyrContactTryBreakTackle(PlyrInfo_t *p, PlyrInfo_t *pOther, int a, float value, int b, unsigned int c)
{
    PlyrContactQuery_t query;
    int types[5];
    int count = 0;
    int result = 0;
    int special = 0;
    int isTwo;
    unsigned int i;

    if (pOther->mpState->mId == 12 || pOther->mpState->mId == 94) {
        special = 1;
    }
    PlyrContactQueryInit(&query);
    query.mpUnknown0 = p;
    query.mpUnknown4 = pOther;
    if (special == 1 && PlyrContactIsShallowPath(1, pOther)) {
        query.mUnknown36 = 0xAAAAA;
        query.mUnknown44 = 0.45f;
    } else {
        query.mUnknown36 = b;
        query.mUnknown44 = value;
    }
    query.mUnknown52 = a;
    if (!AssignEngageIsEngaged(pOther) && MathAngleDiff(p->mMotion.mUnknown32, pOther->mMotion.mFacing) < 0x2AAAAA) {
        query.mUnknown32 = 0x800000;
    }
    if (p->mpState->mId == 43) {
        if (c <= 32) {
            types[count] = 6;
            types[count + 1] = 5;
        } else if (c > 67) {
            types[count] = 5;
            types[count + 1] = 6;
        } else if (SyncRandGetRange(0, 100) < 50) {
            types[count] = 5;
            types[count + 1] = 6;
        } else {
            types[count] = 6;
            types[count + 1] = 5;
        }
        count += 2;
    }
    if (GamebreakerIsActive(ScrmGetOffenseTeam())) {
        types[count] = 10;
        count++;
    }
    types[count] = 1;
    isTwo = PlyrContactGetWallKind(p) == 2;
    count++;
    for (i = 0; i < count; i++) {
        // FAKEMATCH: the dead stores to result and special here and on the success path are deleted by flow
        // after loop optimisation; they only keep the loop large enough that the constant 1 of mUnknown1219
        // stays on the success path, as in the target, and change no result
        result = 0;
        special = 0;
        query.mUnknown54 = types[i];
        result = PlyrContactRunQuery(&query);
        if (result != 0) {
            if (types[i] == 5 || types[i] == 6) {
                StyleTrackerResolveStiffArm(p, 1);
                GamebreakerOnEvent(2, p->mIdBytes[2], p);
                AudmonEventPostId(97, &p->mMotion.mPos, p->mId, p->mpState->mId, 0, 0);
                ReplayEventAdd(gpReplay, 59, p, &p->mMotion.mPos, &p->mMotion.mFacing);
            } else if (isTwo) {
                StyleTrackerBeginHurdle(p, PlayerMoveGetKind(p), 255);
            } else {
                StyleTrackerOnBrokenTackle(p);
                GamebreakerOnEvent(13, p->mIdBytes[2], p);
            }
            p->mUnknown1219 = 1;
            special = 1;
            break;
        }
    }
    return result;
}

extern "C" int PlyrContactIsTargetEngaged(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    Vec3_t ballPos;
    Vec3_t ballDir;
    FieldPoint_t delta;
    Ball_t *pBall;

    if (pOther->mpUnknown4->mUnknown20 & 1) {
        if (pOther == BallGetCurrentHolder() || pOther->mpState->mId == 91 || pOther->mpState->mId == 25
            || (pOther->mpState->mId == 15 && PlyrBallReleaseGetFramesSince(pOther) < PlyrBallReleaseGetRoughingFrames(pOther))
            || (pOther->mpState->mId == 27 && PlyrTakeHandoffIsDone(pOther))
            || ((p->mFlags & 0x20000) && (unsigned short)p->mTarget.mMode <= 1 && p->mTarget.mRef == pOther->mId)) {
            return 1;
        }
        if (pOther->mpState->mId == 28 || pOther->mpState->mId == 23) {
            pBall = BallGetCurrent();
            BallGetPosition(pBall, &ballPos);
            if (ScrmTestPlayFlag(11) == 1 || ScrmTestPlayFlag(12) == 1) {
                if (ballPos.mZ > 0.75f && Vec2Distance(&ballPos, &pOther->mMotion.mPos) < _PlyrContact_fBallNearRange) {
                    return 1;
                }
            } else {
                BallGetVelocity(pBall, &ballDir);
                Vec2Sub(&delta, &ballPos, &pOther->mMotion.mPos);
                if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), MathArcTan2(ballDir.mY, ballDir.mX))
                        < (int)(_PlyrContact_fBallApproachAngle * (16777216.0f / 360.0f))
                    && Vec2Distance(&ballPos, &pOther->mMotion.mPos) < _PlyrContact_fBallNearRange) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

extern "C" PlyrInfo_t *PlyrContactFindNearestTarget(PlyrInfo_t *p)
{
    PlyrInfo_t *pBest = 0;
    float bestDistance = 500000.0f;
    unsigned short i = 0;
    unsigned int count = ScrmGetTeamPlayerCount(p->mIdBytes[2] ^ 1);

    for (; i < count; i++) {
        PlyrInfo_t *pOther = PlyrGet(p->mIdBytes[2] ^ 1, i);
        float distance = Vec2DistanceSqr(&pOther->mMotion.mPos, &p->mMotion.mPos);

        if (distance < 16.0f && distance < bestDistance && PlyrContactIsTargetEngaged(p, pOther)) {
            pBest = pOther;
            bestDistance = distance;
        }
    }
    return pBest;
}

extern "C" int PlyrContactHasPending(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    if (p->mUnknown1220 != 0 && p->mpUnknown1224 == pOther) {
        return 1;
    }
    return 0;
}

extern "C" int PlyrContactIsPending(PlyrInfo_t *p)
{
    if (p->mUnknown1220 != 0) {
        return 1;
    }
    return 0;
}

extern "C" void PlyrContactSetPending(PlyrInfo_t *p, PlyrInfo_t *pOther, int a, int b)
{
    if (p->mUnknown1220 != 0 && p->mpUnknown1224 == pOther) {
        return;
    }
    p->mUnknown1220 = 15;
    p->mUnknown1221 = a;
    p->mUnknown1222 = b;
    p->mpUnknown1224 = pOther;
}

extern "C" void PlyrContactClearPending(PlyrInfo_t *p)
{
    p->mpUnknown1224 = 0;
    p->mUnknown1221 = 0;
    p->mUnknown1222 = 0;
    p->mUnknown1220 = 0;
}

extern "C" int PlyrContactIsFacingBack(PlyrInfo_t *pOther, PlyrInfo_t *p)
{
    int result = 0;

    if (MiniGameGetType()) {
        result = MathAngleDiff(0xC00000, p->mMotion.mFacing) <= 0x1FFFFF;
        if (PlyrHitGetOpponent(p)) {
            result = 1;
        }
    }
    return result;
}

extern "C" void PlyrContactUpdateDefender(PlyrInfo_t *p)
{
    int kindA;
    int kindB;
    int kindC;
    unsigned int chance;
    int result = 0;
    PlyrInfo_t *pOther = PlyrContactFindNearestTarget(p);
    unsigned char key;
    unsigned char blocked;
    unsigned int roll;
    int tackle;

    if (!PlyrContactCanTackle(p, pOther)) {
        return;
    }
    key = pOther->mUnknown2914;
    chance = PlyrContactGetTackleChance(pOther, 0, p, key);
    if (chance != 0 && !GamebreakerGetPursueFlag(pOther->mIdBytes[2]) && GamebreakerIsPlayer(p->mIdBytes[2], p)) {
        chance = 100;
    }
    blocked = PlayerMoveGetKind(pOther);
    if (PlyrContactHasPending(p, pOther)) {
        roll = p->mUnknown1222;
    } else {
        roll = SyncRandGetRange(0, 100);
    }
    if (blocked) {
        roll = 0;
    }
    PlyrContactGetAnimIds(pOther, key, &kindA, &kindB, &kindC);
    if (roll >= chance && !PlyrContactIsFacingBack(p, pOther)) {
        unsigned int chance2 = PlyrContactGetDodgeChance(pOther, 0, p, key, chance);

        if (chance2 != 0) {
            if (PlyrContactTestEvenHit(p, pOther, SyncRandGetRange(0, 100), chance2)) {
                result = PlyrContactTryAnim(pOther, p, 172, 0.9f, 0x88888);
                if (result) {
                    pOther->mFlags &= ~0x80000;
                }
            }
            if (!result) {
                result = PlyrContactTryWallBreak(pOther, p, 0);
                if (!result) {
                    result = PlyrContactTryBreakTackle(pOther, p, kindB, 0.45f, 0x66666, chance);
                    if (!result && kindB == 93 && (p->mpState->mId == 12 || p->mpState->mId == 94)
                        && PlyrContactIsShallowPath(1, p)) {
                        PlyrContactGetAnimIds(pOther, 31, &kindA, &kindB, &kindC);
                        result = PlyrContactTryBreakTackle(pOther, p, kindB, 0.45f, 0x66666, chance);
                        PlyrContactGetAnimIds(pOther, key, &kindA, &kindB, &kindC);
                    }
                }
            }
            if (result) {
                int bonus;

                pOther->mFlags &= ~0x80000;
                pOther->mUnknown1160.mUnknown44++;
                bonus = p->mRatings[5] - pOther->mRatings[2];
                bonus = bonus / 2 + 127;
                if (bonus >= 0) {
                    if (bonus > 255) {
                        bonus = 255;
                    }
                } else {
                    bonus = 0;
                }
                pOther->mUnknown1160.mUnknown48 += bonus;
                if (!PlyrContactIsGamebreakerOffense(pOther)) {
                    GameEventRecord_t *pRecord;

                    PlyrContactSetEngaged(pOther, p);
                    PlyrContactNothing(p, pOther, kindB);
                    pRecord = GameEventNewRecord();
                    PlyrRefSetPlayer(pOther, &pRecord->mUnknown0);
                    pRecord->mUnknownC = pOther->mMotion.mPos.mX;
                    pRecord->mUnknown10 = pOther->mMotion.mPos.mY;
                    pRecord->mUnknown14 = 38;
                    pRecord->mUnknown16 = 1;
                    GameEventCommit();
                }
                PlyrContactClearPending(p);
            } else {
                PlyrContactSetPending(p, pOther, chance, roll);
            }
        }
        tackle = 0;
    } else {
        tackle = 1;
    }
    if (tackle) {
        if (PlyrContactTestEvenHit(p, pOther, roll, chance)) {
            result = PlyrContactTryAnim(pOther, p, 172, 0.9f, 0x88888);
            if (result) {
                pOther->mFlags &= ~0x80000;
            }
        }
        if (!result && !PlyrContactIsGamebreakerOffense(pOther)) {
            if (!result) {
                if (PlyrContactCanSpecialHit(p, pOther)) {
                    result = PlyrContactTryTackleAnim(pOther, p, 234, gPlyrContactTackleDist * 2.0f, (int)(gPlyrContactTackleAngle * 2.0f), chance);
                } else {
                    result = PlyrContactTryWallHit(pOther, p, 0);
                    if (!result) {
                        result = PlyrContactTryReaction(pOther, p, kindC);
                    }
                    if (!result) {
                        int reach = (int)(gPlyrContactTackleAngle * 1.5f);
                        float speed = gPlyrContactTackleDist * 1.5f;

                        result = PlyrContactTryTackleAnim(pOther, p, kindA, speed, reach, chance);
                        if (!result && kindA == 94 && (p->mpState->mId == 12 || p->mpState->mId == 94)
                            && PlyrContactIsShallowPath(1, p)) {
                            PlyrContactGetAnimIds(pOther, 31, &kindA, &kindB, &kindC);
                            result = PlyrContactTryTackleAnim(pOther, p, kindA, speed, reach, chance);
                            PlyrContactGetAnimIds(pOther, key, &kindA, &kindB, &kindC);
                        }
                    }
                }
            }
            if (result) {
                PlyrContactSetEngaged(pOther, p);
                pOther->mFlags &= ~0x80000;
                ScrmSetTackler(p);
                PlyrContactNothing(p, pOther, kindA);
                PlyrContactClearPending(p);
            } else {
                PlyrContactSetPending(p, pOther, chance, roll);
            }
        }
    }
    if (result && p->mUnknown8 != 255 && PlyrContactRatePath(1, p)) {
        TutorialSetMoveDone(23, 1);
    }
}

extern "C" void PlyrContactUpdateCarrier(PlyrInfo_t *p)
{
    int kindA;
    int kindB;
    int kindC;
    int result = 0;
    int stolen = 0;
    PlyrInfo_t *pOther;
    unsigned char key;
    unsigned int chance;
    unsigned char blocked;
    unsigned int roll;

    if (GamePlayGetMode() != 3 || p == 0 || p->mIdBytes[3] != 1 || p != BallGetCurrentHolder()) {
        return;
    }
    pOther = PlyrRefGetPlayer(&p->mUnknown560.mUnknown40);
    key = p->mUnknown2914;
    chance = PlyrContactGetTackleChance(p, (PlyrContactDodgeInfo_t *)&p->mUnknown560, 0, key);
    if (chance != 0) {
        if (!GamebreakerGetPursueFlag(p->mIdBytes[2]) && pOther != 0 && GamebreakerIsPlayer(pOther->mIdBytes[2], pOther)) {
            chance = 100;
        }
        if (chance != 0 && p->mpState->mId == 58
            && p->mpUnknown352 == PlyrRefGetPlayer(&p->mUnknown560.mUnknown40)) {
            chance = 0;
        }
    }
    blocked = PlayerMoveGetKind(p);
    if (chance == 0) {
        return;
    }
    if (PlyrContactHasPending(pOther, p)) {
        roll = pOther->mUnknown1222;
    } else {
        roll = SyncRandGetRange(0, 100);
    }
    if (blocked) {
        roll = 0;
    }
    if (roll < chance && !PlyrContactIsGamebreakerOffense(p)) {
        PlyrContactGetAnimIds(p, p->mUnknown2914, &kindA, &kindB, &kindC);
        if (pOther != 0 && PlyrContactCanTackle(pOther, p)) {
            if (!result && PlyrContactCanSpecialHit(pOther, p)) {
                result = PlyrContactTryTackleAnim(p, pOther, 234, gPlyrContactTackleDist * 2.0f * _PlyrContact_fTackleRangeScale,
                                     (int)(gPlyrContactTackleAngle * 2.0f * _PlyrContact_fTackleRangeScale), chance);
            }
            if (!result) {
                if (PlyrContactTestEvenHit(pOther, p, roll, chance)) {
                    stolen = PlyrContactTryAnim(p, pOther, 172, 0.9f, 0x88888);
                }
                if (!stolen) {
                    result = PlyrContactTryWallHit(p, pOther, 1);
                }
                if (!result) {
                    if (!stolen) {
                        result = PlyrContactTryReaction(p, pOther, kindC);
                    }
                    if (!result && !stolen) {
                        unsigned char scale;
                        unsigned char count;

                        if (kindA == 94) {
                            scale = (unsigned char)_PlyrContact_fDiveSpeedScale;
                            count = (unsigned char)_PlyrContact_fDiveReachScale;
                        } else if (AssignEngageIsEngaged(pOther) == 1) {
                            scale = 1;
                            count = 2;
                        } else {
                            scale = count = (unsigned char)_PlyrContact_fTackleRangeScale;
                        }
                        float speed = scale * 1.5f;
                        int reach = (int)(gPlyrContactTackleAngle * 1.5f);

                        result = PlyrContactTryTackleAnim(p, pOther, kindA, gPlyrContactTackleDist * speed, reach * count, chance);
                    }
                }
            }
            if (result) {
                p->mFlags &= ~0x80000;
                PlyrContactSetEngaged(p, pOther);
                ScrmSetTackler(pOther);
                PlyrContactNothing(pOther, p, kindA);
            } else if (stolen) {
                p->mFlags &= ~0x80000;
            }
        }
        if (!result && !stolen) {
            if (AssignEngageIsEngaged(pOther)) {
                PlyrContactApplyHit(p, key, chance);
            } else {
                PlyrContactApplyTackle(p, key);
                PlyrContactSetEngaged(p, pOther);
                PossTryFumble(p, pOther);
                AudmonEventPostId(37, &p->mMotion.mPos, p->mId, (unsigned int)p->mUnknown560.mUnknown28,
                            p->mUnknown560.mUnknown54, p->mUnknown560.mUnknown55);
                PlyrOverlayAnimNotify(p, 1, 0);
            }
            if (pOther->mUnknown8 != 255 && PlyrStateQueueFind(0, pOther->mpState, 12, 0xFFFF) != 0xFFFF) {
                TutorialSetMoveDone(23, 1);
            }
        }
    } else {
        int bonus = 0;

        if (pOther != 0) {
            bonus = pOther->mRatings[5] - p->mRatings[2];
            bonus = bonus / 2 + 127;
            bonus = bonus < 0 ? 0 : (bonus > 255 ? 255 : bonus);
        }
        p->mUnknown1160.mUnknown48 += bonus;
        PlyrContactApplyHit(p, key, chance);
    }
    PlyrContactClearPending(pOther);
}

extern "C" void PlyrContactReset(PlyrInfo_t *p)
{
    p->mUnknown1160.mUnknown4 = p->mUnknown1160.mUnknown0 = 0.0f;
    p->mUnknown1160.mUnknown8 = 0;
    p->mUnknown1160.mUnknown44 = 0;
    p->mUnknown1160.mUnknown48 = 0;
    p->mUnknown1160.mUnknown52 = 0;
    p->mUnknown1160.mUnknown53 = 0;
    p->mUnknown1160.mUnknown54 = 0;
    p->mUnknown1160.mUnknown55[0] = 0;
    p->mUnknown1216[0] = 0;
    p->mUnknown1218 = 0;
    p->mUnknown1219 = 0;
    p->mpUnknown1224 = 0;
    p->mUnknown1220 = 0;
    p->mUnknown1221 = 0;
    p->mUnknown1222 = 0;
}

extern "C" void PlyrContactResetTarget(PlyrInfo_t *p)
{
    p->mUnknown1160.mUnknown12Word = 0x400000;
    p->mUnknown1160.mUnknown16 = 0.0f;
    p->mUnknown1160.mUnknown20 = ScrmGetGoalLineY();
    p->mUnknown1160.mUnknown24 = 0.0f;
    p->mUnknown1160.mUnknown30 = 1;
    p->mUnknown1160.mUnknown28 = -1;
    p->mUnknown1160.mUnknown36 = 0.0f;
    p->mUnknown1160.mUnknown32 = 0.0f;
    p->mUnknown1160.mUnknown40 = 0;
}

extern "C" void PlyrContactUpdate(PlyrInfo_t *p)
{
    PlyrContactStateExt_t *pBlock = &p->mUnknown1160Wide;

    if (pBlock->mUnknown60 != 0) {
        pBlock->mUnknown60--;
    }
    if (pBlock->mBlock.mUnknown0 != 0.0f) {
        pBlock->mBlock.mUnknown0 -= pBlock->mBlock.mUnknown4;
        if (--pBlock->mBlock.mUnknown8 < 0) {
            PlyrContactReset(p);
        }
    }
    if (pBlock->mBlock.mUnknown53) {
        if (BallGetCurrentHolder() != p) {
            pBlock->mBlock.mUnknown53 = 0;
            pBlock->mBlock.mUnknown54 = 0;
        }
        if (!BallGetTransferKind(BallGetCurrent())) {
            pBlock->mBlock.mUnknown53 = 0;
            pBlock->mBlock.mUnknown54 = 0;
        }
    }
    switch (p->mpState->mId) {
    case 10:
    case 16:
    case 17:
    case 28:
    case 58:
        break;
    default:
        PlyrContactResetTarget(p);
        break;
    }
}

extern "C" int PlyrContactRaisePower(PlyrInfo_t *p, float value)
{
    PlyrContactState_t *pBlock = &p->mUnknown1160;

    if (value > pBlock->mUnknown0) {
        pBlock->mUnknown0 = value;
        pBlock->mUnknown8 = 12;
        pBlock->mUnknown4 = value * (1.0f / 12.0f);
        return 1;
    }
    return 0;
}

extern "C" void PlyrContactCollectTacklers(void)
{
    PlyrInfo_t *pCarrier;

    memset(_PlyrContact_apTacklers, 0, sizeof(_PlyrContact_apTacklers));
    pCarrier = BallGetCurrentHolder();
    if (pCarrier != 0) {
        unsigned short i = 0;
        int team = ScrmGetDefenseTeam();
        unsigned short found = 0;
        unsigned int count = ScrmGetTeamPlayerCount(team);

        for (; i < count; i++) {
            PlyrInfo_t *p = PlyrGet(team, i);

            if (Vec2DistanceSqr(&p->mMotion.mPos, &pCarrier->mMotion.mPos) < 16.0f && PlyrContactCanTackle(p, pCarrier)
                && PlyrContactCanHit(p, pCarrier) && found < 7) {
                _PlyrContact_apTacklers[found] = p;
                found++;
            }
        }
    }
}

extern "C" int PlyrContactStartEngage(PlyrInfo_t *p, unsigned short key, unsigned char a)
{
    PlyrContactQuery_t query;
    PlyrInfo_t *pOther;
    short kind;
    int result = 0;

    if (p->mpState->mId == 16) {
        switch (PlyrHitImpactResolveMash(p, a)) {
        case 1:
            kind = 173;
            break;
        case 2:
            kind = 174;
            break;
        case 5:
            kind = 238;
            break;
        case 3:
        default:
            kind = 175;
            break;
        }
        pOther = PlyrGet((unsigned char)(1 - p->mIdBytes[2]), p->mpState->mUnknown3[0]);
        if (pOther->mpState->mId == 17) {
            PlyrContactQueryInit(&query);
            query.mpUnknown0 = p;
            query.mpUnknown4 = pOther;
            query.mUnknown36 = 0x800000;
            query.mUnknown44 = 20.0f;
            query.mUnknown52 = kind;
            query.mUnknown32 = 0x800000;
            query.mUnknown54 = a;
            query.mUnknown56 = 0;
            query.mUnknown58 = 0;
            result = PlyrContactRunPairQuery(&query);
            InGameIsDemo();
            AnimStCutToCurrentState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, p);
            AnimStCutToCurrentState(pOther->mpUnknown792, pOther->mpUnknown796, pOther->mpUnknown800, pOther);
        } else {
            result = 0;
        }
    }
    return result;
}

extern "C" void PlyrContactFinish(PlyrInfo_t *p, PlyrInfo_t *pOther, int a, int b)
{
    
    float local[12];
}

extern "C" int PlyrIsTackleAnim(PlyrInfo_t *p)
{
    switch (AnimStGetCurrentState(p->mpUnknown792)) {
    case 94:
    case 95:
    case 164:
    case 175:
    case 181:
    case 247:
        return 1;
    }
    return 0;
}

extern "C" int GameInfoGetTeamIds(int *pA, int *pB)
{
    *pA = DbFnigGetHomeTeam();
    *pB = DbFnigGetAwayTeam();
    return 0;
}

extern "C" int GameInfoGetTeamId(int team)
{
    if (team == 0) {
        return DbFnigGetHomeTeam();
    }
    return DbFnigGetAwayTeam();
}

// FAKEMATCH: never-called inline helper; only the strings are evidenced
static inline const char *_PlyrContactGetScoreQuery(int which)
{
    switch (which) {
    case 0: return "up_torso";
    case 1: return "select 'CSHG' into \x82 and 'CSAG' into \x82 from 'FNIG'\n";
    case 2: return "select 'CSHG' into \x82 from 'FNIG'\n";
    }
    return "select 'CSAG' into \x82 from 'FNIG'\n";
}

extern "C" int GameInfoGetTeamScore(int team)
{
    int value = 0;
    int field = team == 0 ? 0x43534847 /* 'CSHG' */ : 0x43534147 /* 'CSAG' */;

    TDbCompilePerformOp(0, "select \x8c into \x82 from 'FNIG'\n", field, &value);
    return value;
}

extern "C" void GameInfoSetTeamScore(int team, int value)
{
    int field = team == 0 ? 0x43534847 /* 'CSHG' */ : 0x43534147 /* 'CSAG' */;

    TDbCompilePerformOp(0, "update 'FNIG' set \x8c = \x82\n", field, value);
}

extern "C" int GameInfoGetTeamToid(int team)
{
    int id = GameInfoGetTeamId(team);
    int result = 0;

    TDbCompilePerformOp(0, "select 'DIOT' into \x82 from 'MAET' where 'DIGT' = \x82\n", &result, id);
    return result;
}

extern "C" void PlyrModelAddTwist(ObjModelRigPose_t *pModel, int angle, int which)
{
    angle = angle << 8 >> 8;
    switch (which) {
    case 0:
        pModel->mpRig->mJoints[0][0] += FixedMul(_PlyrModel_aiTwistWeights[0], angle) >> 8;
        pModel->mpRig->mJoints[1][0] += FixedMul(_PlyrModel_aiTwistWeights[1], angle) >> 8;
        pModel->mpRig->mJoints[2][0] += FixedMul(_PlyrModel_aiTwistWeights[2], angle) >> 8;
        break;
    case 1:
        pModel->mpRig->mJoints[3][0] += FixedMul(_PlyrModel_aiTwistWeights[3], angle) >> 8;
        break;
    }
}
