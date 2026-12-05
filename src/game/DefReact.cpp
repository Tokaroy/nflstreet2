// DefReact.cpp: defenders reacting to the offense's moves (jukes, spins, cuts),
// with their reaction turns and steering.


extern "C" int DefReactIsTurnKind(int value)
{
    switch (value) {
    case 1:
    case 2:
    case 4:
    case 5:
    case 9:
        return 1;
    }
    return 0;
}

extern "C" int DefReactIsStateAllowed(PlyrInfo_t *p)
{
    int result = 0;

    switch ((unsigned int)p->mpState->mId) {
    case 2:
    case 22:
    case 30:
    case 40:
    case 62:
    case 85:
    case 92:
        if (p->mUnknown1032 < 4 || p->mUnknown1032 > 6) {
            result = 1;
        }
        break;
    }
    return result;
}

// FAKEMATCH: the record is a parameter; the Xbox counterpart fills a static record that has no GameCube counterpart
extern "C" {
static StrippedKeyRecord_t *_StrippedInitKeyRecord(StrippedKeyRecord_t *pRecord, const unsigned char *pData)
{
    pRecord->mpKeys2C = _PlyrOverlayAnim_pKeys;
    pRecord->mUnknownC = 0;
    pRecord->mUnknown38 = 0;
    pRecord->mUnknown0 = 2;
    pRecord->mUnknown8 = 1.0f;
    pRecord->mpUnknown58 = _PlyrOverlayAnim_pFile;
    pRecord->mUnknown34 = (8 - pData[3]) * 0.125f;
    return pRecord;
}
}

extern "C" int DefReactTryTurn(PlyrInfo_t *p, int angle, int unused)
{
    float distance = 0.0f;
    int result = 0;

    DefReactState_t *pTarget = &p->mTarget;
    if (!(p->mFlags & 0x4000)) {
        PlyrInfo_t *pOther = PlyrRefGetPlayer(&pTarget->mRef);
        if (pOther)
            distance = Vec2Distance(&p->mMotion, &pOther->mMotion);
        if (pTarget->mMode == 2 && (p->mpState->mId == 30 || p->mpState->mId == 2))
            angle = 0x400000;
        int turn = MathAngleDiff(p->mMotion.mFacing, angle);
        if (distance > 0.5f && (float)pTarget->mValue > _DefReact_afTurnThreshold[pTarget->mMode]
            && turn > 0x1C71C7) {
            PlyrResetAnimKeys(p);
            unsigned char style = 6;
            if (((p->mMotion.mFacing + turn) & 0xFFFFFF) == (angle & 0xFFFFFF))
                style = 3;
            unsigned char speed = 3;
            if (!((float)pTarget->mValue >= _DefReact_afFastTurnThreshold[pTarget->mMode]))
                speed = 1;
            p->mUnknown1008.mUnknown0 = style;
            p->mUnknown1008.mUnknown1 = speed;
            p->mUnknown1008.mUnknown2 = angle >> 17;
            if (MathAngleDiff(p->mMotion.mFacing, (p->mUnknown1008.mUnknown2 << 17) & 0xFFFFFF) > 0x1C71C7) {
                p->mTarget.mUnknown10 = 1;
                if (distance > _DefReact_fTurnMinDist && distance < _DefReact_fTurnMaxDist
                    && turn < (int)(_DefReact_fTurnMaxAngle * 46603.38f)
                    && (pTarget->mMode == 4 || pTarget->mMode == 5))
                    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 185, 1.0f, p);
                else if (pTarget->mMode == 2 && BallGetCurrentHolder() != 0
                         && Vec2Distance(&p->mMotion, &BallGetCurrentHolder()->mMotion) < 6.0f
                         && (p->mpState->mId == 2 || p->mpState->mId == 30))
                    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 185, 1.0f, p);
                else
                    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 155, 1.0f, p);
                result = 1;
                PlyrOverlayAnimNotify(p, 10, 0);
                p->mUnknown512.mUnknown14 = 0;
            } else {
                result = 0;
            }
        }
    }
    return result;
}

extern "C" unsigned short PlyrTurnAnimSelectReact(AnimFileStateAnimList_t *table, PlyrInfo_t *p, AnimStStateData_t *block)
{
    DefReactState_t *pTarget = &p->mTarget;
    PlyrInfo_t *pOther = PlyrRefGetPlayer(&pTarget->mRef);
    if (pTarget->mMode == 2)
        p->mUnknown1008.mUnknown0 = 2;
    else
        p->mUnknown1008.mUnknown0 = 1;
    Vec2_t delta;
    Vec2Sub(&delta, &pOther->mMotion, &p->mMotion);
    int heading = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
    int facing = p->mMotion.mUnknown32 & 0xFFFFFF;
    if (MathAngleDiff(heading, facing) <= (int)(_DefReact_fFacingTargetAngle * 46603.38f)) {
        p->mUnknown1008.mUnknown1 = 1;
        switch (pTarget->mMode) {
        case 5:
            if (MathCos(CarrierSpinGetFacing(pOther)) < 0.0f)
                p->mUnknown1008.mUnknown2 = 3;
            else
                p->mUnknown1008.mUnknown2 = 6;
            break;
        case 4:
            p->mUnknown1008.mUnknown2 = pOther->mUnknown1008.mUnknown1;
            break;
        }
    } else {
        p->mUnknown1008.mUnknown1 = ((facing - heading) & 0xFFFFFF) <= 0x7FFFFF ? 7 : 2;
    }
    p->mUnknown1011 = pTarget->mValue;
    return PlayerAnimTablePickRandomBest(table, (const unsigned char *)&p->mUnknown1008);
}

extern "C" void PlyrTurnAnimResetBlock(PlyrInfo_t *p, AnimStStateData_t *pBlock)
{
    pBlock->mUnknown0Word = -1;
    pBlock->mUnknown4 = 1.0f;
    pBlock->mUnknown8 = 1.0f;
    pBlock->mUnknownCWord = 0;
    pBlock->mUnknown10Word = 0;
}

extern "C" void PlyrTurnAnimSetRateFromSpeed(PlyrInfo_t *p, AnimStStateData_t *pBlock)
{
    float scale = 0.4f;

    pBlock->mUnknown8 = 1.0f;
    if (p->mRatings[0] > 127) {
        pBlock->mUnknown8 = (float)(short)(p->mRatings[0] - 127) / 128.0f * scale + 1.0f;
    }
}

extern "C" int PlyrTurnAnimKeyMatches(PlyrAnimKey_t *pA, PlyrAnimKey_t *pB)
{
    int result = pA->mUnknown0 == pB->mUnknown0;

    if (pA->mUnknown1 != pB->mUnknown1) {
        result = 0;
    }
    return result;
}

extern "C" unsigned short PlyrTurnAnimSelectByAngle(AnimFileStateAnimList_t *pTable, PlyrInfo_t *p, AnimStStateData_t *pBlock)
{
    unsigned int index = 0;
    AnimFileStateAnimInfo_t *pBest = 0;
    unsigned int i;
    int angle = MathAngleDiff(p->mMotion.mFacing, (p->mUnknown1008.mUnknown2 << 17) & 0xFFFFFF);

    for (i = 0; i < pTable->mCount; i++) {
        AnimFileStateAnimInfo_t *pEntry = pTable->mEntries[i].mpInfo;

        if (PlyrTurnAnimKeyMatches(&pEntry->mKey, &p->mUnknown1008) && angle >= pEntry->mUnknown16
            && angle <= pEntry->mUnknown20) {
            if (pBest == 0 || SyncRandGetRange(0, 100) <= 49) {
                pBest = pEntry;
                index = i;
            }
        }
    }
    if (pBest != 0 && index < pTable->mCount) {
        int target = pBest->mUnknown12 & 0xFFFFFF;

        if (p->mUnknown1008.mUnknown0 == 6) {
            target = 0x1000000 - target;
        }
        pBlock->mUnknownCWord = MathAngleDiff(target, angle);
        if (p->mUnknown1008.mUnknown0 == 6) {
            if (((target - angle) & 0xFFFFFF) > 0x800000) {
                pBlock->mUnknownCWord = -pBlock->mUnknownCWord;
            }
        } else if (((target - angle) & 0xFFFFFF) <= 0x7FFFFF) {
            pBlock->mUnknownCWord = -pBlock->mUnknownCWord;
        }
        pBlock->mUnknown4 = pBest->mUnknown24 / pBlock->mUnknown8;
    } else {
        index = 0;
    }
    return index;
}

extern "C" int PlyrTurnAnimCallback(AnimFileStateAnimList_t *table, unsigned short key, void *record,
                           AnimChannel_t *entries, PlyrInfo_t *p, unsigned int phase)
{
    AnimStStateData_t *block = AnimStGetStateData(p->mpUnknown792, key);
    switch (phase) {
    case 0: {
        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        PlyrTurnAnimResetBlock(p, block);
        PlyrTurnAnimSetRateFromSpeed(p, block);
        unsigned short index;
        if (AnimStGetCurrentState(p->mpUnknown792) == 185)
            index = PlyrTurnAnimSelectReact(table, p, block);
        else
            index = PlyrTurnAnimSelectByAngle(table, p, block);
        int entry = AnimChanStartAnim(record, entries, table->mEntries[index].mUnknown0,
                                table->mEntries[index].mUnknown2, key, p, 1.0f);
        block->mUnknown0Word = entry;
        AnimSeqSetSpeed(&entries[entry].mUnknown4C, MathInverse(block->mUnknown8));
        block->mUnknown10Word = (int)((float)block->mUnknownCWord / block->mUnknown4);
        p->mFlags &= ~4;
        break;
    }
    case 2:
        if (AnimStGetCurrentState(p->mpUnknown792) == key) {
            p->mMotion.mFacing = (p->mMotion.mFacing + block->mUnknown10Word) & 0xFFFFFF;
            entries[block->mUnknown0Word].mUnknownC =
                (entries[block->mUnknown0Word].mUnknownC + block->mUnknown10Word) & 0xFFFFFF;
            if (p->mUnknown9[0] != 1 && (p->mFlags & 0x800)) {
                PlyrStateMsg_t message;
                memset(&message, 0, sizeof(message));
                message.mId = 11;
                message.mUnknown1[0] = p->mUnknown9[0];
                PlyrStateQueuePush(0, p->mpState, &message, p);
                return 1;
            }
            if (p->mFlags & 4) {
                p->mFlags &= ~4;
                p->mFlags &= ~0x800;
                block->mUnknown10Word = 0;
            }
        }
        break;
    }
    return 0;
}

extern "C" int DefReactGetInterceptAngle(PlyrInfo_t *p, PlyrInfo_t *pTarget, int reverse)
{
    float velocity[3];

    velocity[0] = pTarget->mMotion.mUnknown40;
    velocity[1] = pTarget->mMotion.mUnknown44;
    velocity[2] = pTarget->mMotion.mUnknown48;
    if (reverse) {
        Vec2Rotate(velocity, velocity, 0x800000);
    }
    int heading = AssignGetPursuitHeading(&p->mMotion, &pTarget->mMotion, velocity, p->mMotion.mUnknown28, pTarget->mMotion.mUnknown28,
                       MathArcTan2(velocity[1], velocity[0]), Vec2Distance(&p->mMotion, &pTarget->mMotion));
    // FAKEMATCH: never-read test of the first player's motion address (holdout draft): it keeps that address
    // live past the call so greg gives it r30 and the target r29 as in the target (evidence.tsv HOLDOUT row).
    if ((int)&p->mMotion > 1)
        reverse = 0;
    return heading;
}

extern "C" int DefReactGetFlankAngle(PlyrInfo_t *p, PlyrInfo_t *pTarget)
{
    Vec2_t offset;
    int angle = (pTarget->mMotion.mFacing + 0x400000) & 0xFFFFFF;

    if (pTarget->mUnknown344 == 3) {
        angle = (angle + 0x800000) & 0xFFFFFF;
    }
    Vec2FromAngle(&offset, angle, 2.5f);
    Vec2Add(&offset, &offset, &pTarget->mMotion.mPos);
    Vec2Sub(&offset, &offset, &p->mMotion.mPos);
    return MathArcTan2(offset.mY, offset.mX);
}

extern "C" void DefReactParamsBoost(PlyrInfo_t *p, PlyrInfo_t *pOther, int index,
                            DefReactParams_t *pParams)
{
    pParams->mUnknown4 += pParams->mUnknown4 / 2;
    pParams->mUnknown0 += pParams->mUnknown0 / 2;
    if (p->mUnknown2914 == 16)
        pParams->mUnknown8 = 255;
    switch (pParams->mUnknown10) {
    case 0:
        break;
    case 1:
        pParams->mUnknown8 += pParams->mUnknown8 / 6;
        break;
    case 2:
        pParams->mUnknown8 = 255;
        break;
    }
    pParams->mUnknown8 = (unsigned int)((float)pParams->mUnknown8 * (1.0f - PlayTrackGetFlag10Rate()));
}

extern "C" void DefReactParamsByState(PlyrInfo_t *p, PlyrInfo_t *pOther, int index,
                            DefReactParams_t *pParams)
{
    if (p->mpState->mId == 2 || p->mpState->mId == 30) {
        pParams->mUnknown8 = 400;
    } else {
        pParams->mUnknown8 = 300;
    }
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))

extern "C" void DefReactParamsByDistance(PlyrInfo_t *p, PlyrInfo_t *pOther, int index, DefReactParams_t *pParams)
{
    FieldPoint_t delta;
    float distance;

    Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
    MathArcTan2(delta.mY, delta.mX);
    distance = Vec2Magnitude(&delta);
    if (distance < 3.0f) {
        pParams->mUnknown4 = (int)(pParams->mUnknown4 * distance / 3.0f);
        pParams->mUnknown0 = (int)(pParams->mUnknown0 * distance / 3.0f);
    }
    if (index == 5) {
        pParams->mUnknown8 = 400;
        pParams->mUnknown0 = 30;
        pParams->mUnknown4 = 15;
        pParams->mUnknownC = index;
    } else if (index == 4 && pOther != 0 && AnimStGetCurrentState(pOther->mpUnknown792) == 229) {
        pParams->mUnknown8 = 500;
        pParams->mUnknown0 = 30;
        pParams->mUnknown4 = 15;
        pParams->mUnknownC = 5;
    }
    if (pOther != 0 && PlyrCtrlGetTeamPad(p->mIdBytes[2]) != 0xFF && PlyrCtrlGetTeamPad(pOther->mIdBytes[2]) == 0xFF
        && ScrmGetPlayTurnovers() == 0) {
        pParams->mUnknown8 = pParams->mUnknown8 - (int)MIN(pParams->mUnknown8 - 1, pParams->mUnknown8 * PlayTrackGetPlayIdRate());
        pParams->mUnknown0 = pParams->mUnknown0
                             - (int)MIN(pParams->mUnknown0 - pParams->mUnknown4 - 1,
                                        (pParams->mUnknown0 - pParams->mUnknown4) * PlayTrackGetPlayIdRate());
        if (AssignPlayHasSlots() && (pOther->mFlags & 0x8000)) {
            pParams->mUnknown8 = pParams->mUnknown8 - (int)MIN(pParams->mUnknown8 - 1, pParams->mUnknown8 * PlayTrackGetResult5Rate());
            pParams->mUnknown0 = pParams->mUnknown0
                                 - (int)MIN(pParams->mUnknown0 - pParams->mUnknown4,
                                            (pParams->mUnknown0 - pParams->mUnknown4) * PlayTrackGetResult5Rate());
        }
    }
}

extern "C" void DefReactParamsAlways(PlyrInfo_t *p, PlyrInfo_t *pOther, int index,
                            DefReactParams_t *pParams)
{
    pParams->mUnknown8 = 100000;
    pParams->mUnknown0 = 30;
    pParams->mUnknown4 = 0;
    pParams->mUnknownC = 5;
}

extern "C" int DefReactTryStart(PlyrInfo_t *p, PlyrInfo_t *pOther, int kind, int level)
{
    DefReactParams_t params;
    int result = 0;

    if ((p->mFlags & 0x20000) == 0) {
        params.mUnknown10 = level;
        params.mUnknown8 = 300;
        params.mUnknown0 = 20;
        params.mUnknown4 = 10;
        params.mUnknownC = 6;
        if (_DefReact_apParamFuncs[kind] != 0) {
            _DefReact_apParamFuncs[kind](p, pOther, kind, &params);
        }
        params.mUnknown8 = GameSkillScaleHitValue(p, params.mUnknown8);
        params.mUnknown8 = CatchUpAdjustTargetRoll(p->mIdBytes[2], params.mUnknown8);
        if (GamebreakerGetReactFlag(p->mIdBytes[2]) != 2) {
            int skill;
            int rating8 = p->mRatings[8];
            int rating5 = p->mRatings[5];

            if (rating5 > rating8) {
                skill = rating5;
            } else {
                skill = rating8;
            }
            if (SyncRandGetRange(0, params.mUnknown8) >= skill || GamebreakerGetReactFlag(p->mIdBytes[2]) == 0) {
                p->mTarget.mRef = pOther->mId;
                p->mTarget.mMode = kind;
                if (GamebreakerGetReactFlag(p->mIdBytes[2]) == 0 && (kind == 4 || kind == 5)) {
                    p->mTarget.mUnknownC = params.mUnknown0;
                } else {
                    int spread;

                    p->mTarget.mUnknownC = SyncRandGetRange(0, params.mUnknown0 - params.mUnknown4);
                    spread = 255 - p->mRatings[5];
                    if (spread < 0) {
                        spread = 0;
                    }
                    p->mTarget.mUnknownC += SyncRandGetRange(0, spread / params.mUnknownC);
                    p->mTarget.mUnknownC += params.mUnknown4;
                    p->mTarget.mUnknownC = p->mTarget.mUnknownC < params.mUnknown4 ? params.mUnknown4
                                      : (p->mTarget.mUnknownC > params.mUnknown0 ? params.mUnknown0 : p->mTarget.mUnknownC);
                }
                p->mFlags |= 0x20000;
                result = 1;
                p->mTarget.mUnknown10 = 0;
                p->mTarget.mUnknown4 = -1;
                p->mTarget.mUnknown8 = 1.0f;
                p->mTarget.mValue = p->mTarget.mUnknownC;
            }
        }
    }
    return result;
}

extern "C" int DefReactTestFirstInView(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther,
                           DefReactCounts_t *pPair)
{
    int result = 0;

    if (pPair->mUnknown0 == 0 && DefCoverIsFacingPlayer(p, pTarget, 0x400000) != 0) {
        result = 1;
    }
    return result;
}

extern "C" int DefReactTestDecayChance(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther,
                           DefReactCounts_t *pPair)
{
    int limit = 256 / (pPair->mUnknown0 + 1);

    return SyncRandGetRange(0, 256) < limit;
}

extern "C" int DefReactTestBothInView(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther,
                           DefReactCounts_t *pPair)
{
    int result = 0;

    if (DefCoverIsFacingPlayer(p, pTarget, 0x400000) != 0 && DefCoverIsFacingPlayer(p, pOther, 0x400000) != 0) {
        result = SyncRandGetFloat(0) < 0.33f;
    }
    return result;
}

extern "C" int DefReactTestByRole(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther,
                           DefReactCounts_t *pPair)
{
    FieldPoint_t delta;
    int angle;
    float distance;
    float chance;
    int result = 0;

    if (pPair->mUnknown0 <= 2) {
        if (DefCoverIsFacingPlayer(p, pTarget, 0x400000) != 0) {
            switch (p->mUnknown2914) {
            case 13:
            case 14:
            case 15:
            case 16:
            case 17:
            case 18:
                switch (p->mpState->mId) {
                case 22:
                    if (p->mUnknown336 == pOther->mId) {
                        result = 1;
                    }
                    break;
                case 40:
                case 92:
                    if (fabsf(p->mMotion.mPos.mX - pOther->mMotion.mPos.mX) < 15.0f) {
                        result = 1;
                    }
                    break;
                case 2:
                case 30:
                    Vec2Sub(&delta, &pTarget->mMotion.mPos, &p->mMotion.mPos);
                    angle = MathArcTan2(delta.mY, delta.mX);
                    distance = Vec2Magnitude(&delta);
                    if (MathAngleDiff(p->mMotion.mFacing, angle) <= 0x1FFFFF) {
                        Vec2Sub(&delta, &p->mMotion.mPos, &pTarget->mMotion.mPos);
                        angle = MathArcTan2(delta.mY, delta.mX);
                        if (distance < 6.0f) {
                            result = 1;
                        }
                    }
                    break;
                }
                break;
            case 10:
            case 11:
            case 12:
                if (p->mpState->mId == 2 || p->mpState->mId == 30) {
                    Vec2Sub(&delta, &pTarget->mMotion.mPos, &p->mMotion.mPos);
                    angle = MathArcTan2(delta.mY, delta.mX);
                    distance = Vec2Magnitude(&delta);
                    if (MathAngleDiff(p->mMotion.mFacing, angle) <= 0x1FFFFF) {
                        Vec2Sub(&delta, &p->mMotion.mPos, &pTarget->mMotion.mPos);
                        angle = MathArcTan2(delta.mY, delta.mX);
                        if (distance < 6.0f) {
                            result = 1;
                        }
                    }
                }
                break;
            }
        }
        chance = pPair->mUnknown0 * 0.33333334f;
        chance += PlayTrackGetFlag11Rate();
        if (SyncRandGetFloat(0) < chance) {
            result = 0;
        }
    }
    return result;
}

extern "C" int DefReactTestNearFacing(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther,
                           DefReactCounts_t *pPair)
{
    int result = 0;

    if (GamebreakerGetReactFlag(p->mIdBytes[2]) == 0) {
        result = DefReactTestInRange(p, pTarget, pOther, pPair);
    } else if (DefCoverIsFacingPlayer(p, pTarget, 0x400000) != 0 && DefCoverIsFacingPlayer(pTarget, p, 0x400000) != 0
               && Vec2Distance(&p->mMotion.mPos, &pTarget->mMotion.mPos) < 7.0f) {
        int limit = 256 / (pPair->mUnknown0 + 1);

        if (SyncRandGetRange(0, 256) < limit) {
            result = 1;
        }
    }
    return result;
}

extern "C" int DefReactTestEngaged(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther,
                           DefReactCounts_t *pPair)
{
    int result = 0;

    if (GamebreakerGetReactFlag(p->mIdBytes[2]) == 0) {
        result = DefReactTestInRange(p, pTarget, pOther, pPair);
    } else if (p->mpState->mId == 22 && p->mUnknown336 == pTarget->mId) {
        unsigned char chance = Interpolate(p->mRatings[8], 10, 90, 10);

        if (SyncRandGetRange(0, 100) < chance) {
            result = 1;
        }
    }
    return result;
}

extern "C" int DefReactTestInRange(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther,
                           DefReactCounts_t *pPair)
{
    return Vec2DistanceSqr(&p->mMotion.mPos, &pTarget->mMotion.mPos) < (float)_DefReact_uInRangeDistSqr;
}

extern "C" int DefReactCanReact(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther,
                           int index)
{
    int result = 1;
    DefReactCounts_t *pPairs = AssignPlayInfoGetDefReactCounts();

    if (_DefReact_apTestFuncs[index] != 0) {
        result = _DefReact_apTestFuncs[index](p, pTarget, pOther, &pPairs[index]);
    }
    return result;
}

extern "C" int DefReactSteerStop(PlyrInfo_t *p, PlyrInfo_t *pTarget, PlyrInfo_t *pOther,
                           DefReactCounts_t *pPair)
{
    p->mUnknown512.mUnknown14 = 0;
    return 1;
}

extern "C" int DefReactSteerToTarget(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState)
{
    FieldPoint_t delta;
    int angle;

    Vec2Sub(&delta, &pTarget->mMotion.mPos, &p->mMotion.mPos);
    angle = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = angle;
    p->mUnknown512.mUnknown4 = angle;
    p->mUnknown512.mUnknown0 = 1.0f;
    return 1;
}

extern "C" int DefReactSteerIntercept(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState)
{
    int angle = DefReactGetInterceptAngle(p, pTarget, 0);

    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = angle;
    p->mUnknown512.mUnknown4 = angle;
    p->mUnknown512.mUnknown0 = 1.0f;
    return 1;
}

extern "C" int DefReactSteerFlank(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState)
{
    int result = 1;

    if (*pState == -1) {
        if (pTarget->mpState->mId != 34) {
            result = 0;
        } else {
            *pState = DefReactGetFlankAngle(p, pTarget);
        }
    }
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = *pState;
    p->mUnknown512.mUnknown4 = *pState;
    p->mUnknown512.mUnknown0 = 1.0f;
    return result;
}

extern "C" int DefReactSteerInterceptOnce(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState)
{
    int result = 1;

    if (*pState == -1) {
        if (pTarget->mpState->mId != 35) {
            result = 0;
        } else {
            *pState = DefReactGetInterceptAngle(p, pTarget, 0);
        }
    }
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = *pState;
    p->mUnknown512.mUnknown4 = *pState;
    p->mUnknown512.mUnknown0 = 1.0f;
    return result;
}

extern "C" int DefReactSteerFixedHeading(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState)
{
    int result = 1;

    if (*pState == -1) {
        if (pTarget->mpState->mId != 52) {
            result = 0;
        } else {
            if (AssignIsPlayType11To18() != 0 && (AssignPlayInfoGetSpotIndex() & 1)) {
                *pState = 0;
            } else {
                *pState = 0x800000;
            }
        }
    }
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = *pState;
    p->mUnknown512.mUnknown4 = *pState;
    p->mUnknown512.mUnknown0 = 1.0f;
    return result;
}

extern "C" int DefReactSteerLead(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState)
{
    int angle;
    FieldPoint_t delta;

    if (p->mTarget.mUnknown4 == -1) {
        if (p->mpState->mId == 2 || p->mpState->mId == 30) {
            PlyrInfo_t *pCarrier = BallGetCurrentHolder();

            if (pCarrier != 0) {
                Vec2Sub(&delta, &pCarrier->mMotion.mPos, &p->mMotion.mPos);
                angle = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
            } else {
                angle = 0xC00000;
            }
            p->mTarget.mUnknown4 = angle;
        } else {
            FieldPoint_t lead;
            float speed = PlyrMoveGetRatedSpeed(pTarget, 1.0f, 1.0f) * p->mTarget.mUnknownC;

            Vec2FromAngle(&lead, pTarget->mMotion.mUnknown32, speed);
            Vec2Add(&lead, &lead, &pTarget->mMotion.mPos);
            Vec2Sub(&delta, &lead, &p->mMotion.mPos);
            angle = MathArcTan2(delta.mY, delta.mX) & 0xFFFFFF;
            p->mTarget.mUnknown4 = angle;
            speed = PlyrMoveGetRatedSpeed(p, 1.0f, 1.0f) * p->mTarget.mUnknownC;
            p->mTarget.mUnknown8 = Vec2Magnitude(&delta) / speed;
            p->mTarget.mUnknown8 = p->mTarget.mUnknown8 > 1.0f ? 1.0f : p->mTarget.mUnknown8;
            p->mTarget.mUnknown8 = p->mTarget.mUnknown8 < 1e-7f ? 1e-7f : p->mTarget.mUnknown8;
        }
    } else {
        angle = p->mTarget.mUnknown4;
    }
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = angle;
    p->mUnknown512.mUnknown4 = angle;
    p->mUnknown512.mUnknown0 = p->mTarget.mUnknown8;
    return 1;
}

extern "C" int DefReactSteerMatchHeading(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState)
{
    int result = 1;

    if (*pState == -1) {
        if (pTarget->mpState->mId != 20) {
            result = 0;
        } else {
            *pState = pTarget->mMotion.mUnknown32;
        }
    }
    p->mUnknown512.mUnknown14 = 1;
    p->mUnknown512.mUnknown8 = *pState;
    p->mUnknown512.mUnknown4 = *pState;
    p->mUnknown512.mUnknown0 = 1.0f;
    return result;
}

extern "C" int DefReactSteerNone(PlyrInfo_t *p, PlyrInfo_t *pTarget, int *pState)
{
    return 0;
}

extern "C" void DefReactInitCounts(DefReactCounts_t *pPairs)
{
    int i;

    for (i = 0; i < 11; i++) {
        pPairs[i].mUnknown0 = 0;
        pPairs[i].mUnknown2 = 0;
    }
}

extern "C" void DefReactFreeCounts(DefReactCounts_t *pPairs)
{
}

extern "C" void DefReactOnOffenseMove(int kind, PlyrInfo_t *pTarget, PlyrInfo_t *pOther)
{
    unsigned char i = 0;
    DefReactCounts_t *pPairs = AssignPlayInfoGetDefReactCounts();
    int team = ScrmGetDefenseTeam();
    unsigned char level;
    unsigned int count;

    PlayTrackGetOffenseTendency(&level);
    count = ScrmGetTeamPlayerCount(team);
    for (; i < count; i++) {
        PlyrInfo_t *p = PlyrGet(team, i);

        if ((p->mFlags & 0x4000) == 0 && DefReactCanReact(p, pTarget, pOther, kind)
            && DefReactTryStart(p, pOther, kind, level)) {
            AudmonEventPostId(41, &p->mMotion.mPos, p->mId, 0, 0, 0);
            if (kind == 4) {
                StyleTrackerOnMoveResult(4);
            } else if (kind == 5) {
                StyleTrackerOnMoveResult(5);
            } else if (kind == 1) {
                StyleTrackerOnMoveResult(1);
            } else if (kind == 2 && p->mMotion.mPos.mY < ScrmGetBallSpot().mY) {
                StyleTrackerOnMoveResult(2);
            }
        }
    }
    {
        // FAKEMATCH: the second counter is indexed from its own base (&pPairs->mUnknown2, stride two halfwords) for the target's addi base + 2 / lhzx
        unsigned short *pSecond = &pPairs->mUnknown2;

        pPairs[kind].mUnknown0++;
        pSecond[kind * 2]++;
    }
}

extern "C" int DefReactUpdate(PlyrInfo_t *p, int a, int b)
{
    int result = 0;

    if (p->mFlags & 0x20000) {
        PlyrInfo_t *pTarget;

        if (p->mFlags & 0x4000) {
            p->mTarget.mUnknownC = 0;
        }
        pTarget = PlyrRefGetPlayer(&p->mTarget.mRef);
        if (--p->mTarget.mUnknownC > 0) {
            if (_DefReact_apSteerFuncs[p->mTarget.mMode] != 0) {
                result = _DefReact_apSteerFuncs[p->mTarget.mMode](p, pTarget, &p->mTarget.mUnknown4);
            } else {
                result = DefReactSteerNone(p, pTarget, 0);
            }
            if (DefReactIsTurnKind((unsigned char)p->mTarget.mMode) && DefReactTryTurn(p, a, b)) {
                p->mUnknown512.mUnknown14 = 0;
                result = 1;
                p->mTarget.mUnknownC = 0;
            }
        } else {
            p->mTarget.mUnknownC = 0;
            if (p->mTarget.mUnknown10) {
                if (p->mFlags & 4) {
                    p->mUnknown512.mUnknown14 = 1;
                    p->mFlags &= ~4;
                    p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
                    p->mUnknown512.mUnknown4 = p->mMotion.mUnknown32;
                    p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
                } else {
                    p->mUnknown512.mUnknown14 = 0;
                    result = 1;
                }
            } else if (DefReactTryTurn(p, a, b)) {
                result = 1;
            }
        }
    }
    if (result == 0) {
        if (p->mFlags & 0x20000) {
            p->mFlags &= ~0x20000;
        }
        p->mTarget.mUnknown10 = result;
    }
    return result;
}

extern "C" void DefReactResetCounts(void)
{
    DefReactCounts_t *pPairs = AssignPlayInfoGetDefReactCounts();
    int i;

    for (i = 10; i >= 0; i--) {
        pPairs[i].mUnknown0 = 0;
    }
}

extern "C" int DefReactIsTurning(PlyrInfo_t *p)
{
    return p->mTarget.mUnknown10;
}

extern "C" void DefReactSelectInput(PlyrInfo_t *p)
{
    if (DefReactIsTurning(p)) {
        PlyrCtrlDefenseSwitchInput(p);
    } else {
        PlyrCtrlDefenseInput(p);
    }
}

extern "C" void DefReactSelectPursueInput(PlyrInfo_t *p)
{
    if (DefReactIsTurning(p)) {
        PlyrCtrlSwitchInput(p);
    } else {
        PlyrCtrlStateInput(p);
    }
}

extern "C" void DefReactValidate(PlyrInfo_t *p)
{
    if ((p->mFlags & 0x20000) && DefReactIsStateAllowed(p) == 0) {
        p->mTarget.mUnknown10 = 0;
        p->mFlags &= ~0x20000;
    }
}
