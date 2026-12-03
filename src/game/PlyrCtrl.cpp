// PlyrCtrl.cpp: human control of players: switching, controller input and the
// saved controlled players.


extern "C" int PlyrCtrlAllowsBallAction(PlyrInfo_t *p)
{
    return 1;
}

extern "C" short PlyrCtrlStepOrder(PlayBookFormation_t *p, int index, int mode)
{
    if (mode == 0) {
        index = PlaySetGetNextOrder(p, index);
    } else {
        index = PlaySetGetPrevOrder(p, index);
    }
    return index;
}

extern "C" int _PlyrCtrlCreate(void *p, int value)
{
    PlyrCtrlState_t *pBlock = (PlyrCtrlState_t *)p;
    int i;

    pBlock->mpEntries = (PlyrCtrlEntry_t *)MemAllocMem(pBlock->mCount * sizeof(PlyrCtrlEntry_t), 0, 0);
    for (i = 0; i < pBlock->mCount; i++) {
        pBlock->mpEntries[i].mUnknown0 = 0xFF;
        pBlock->mpEntries[i].mUnknown1 = 0xFF;
        pBlock->mpEntries[i].mUnknown4 = 0;
        pBlock->mpEntries[i].mUnknown8 = 0;
    }
    pBlock->mUnknown6[0] = 0xFF;
    pBlock->mUnknown6[1] = 0xFF;
    return 0;
}

extern "C" int _PlyrCtrlDestroy(void *p, int value)
{
    PlyrCtrlState_t *pBlock = (PlyrCtrlState_t *)p;

    MemFree(pBlock->mpEntries);
    pBlock->mpEntries = 0;
    return 0;
}

extern "C" int _PlyrCtrlCompare(void *p, void *q)
{
    PlyrCtrlState_t *pBlock = (PlyrCtrlState_t *)p;
    PlyrCtrlState_t *pOther = (PlyrCtrlState_t *)q;
    int result = 0;

    if (pOther != 0) {
        result |= pBlock->mCount != pOther->mCount;
        result |= SyncStateCompareBytes(pBlock->mpEntries, pOther->mpEntries, pBlock->mCount * sizeof(PlyrCtrlEntry_t));
        result |= pBlock->mUnknown5 != pOther->mUnknown5;
        result |= pBlock->mUnknown6[0] != pOther->mUnknown6[0];
        result |= pBlock->mUnknown6[1] != pOther->mUnknown6[1];
    } else {
        result = Crc32Update(pBlock, sizeof(PlyrCtrlState_t), 0);
        result = Crc32Update(pBlock->mpEntries, pBlock->mCount * sizeof(PlyrCtrlEntry_t), result);
    }
    return result;
}

extern "C" int _PlyrCtrlSave(void *p, void *pBuffer)
{
    PlyrCtrlState_t *pBlock = (PlyrCtrlState_t *)p;

    memcpy(pBuffer, pBlock, sizeof(PlyrCtrlState_t));
    memcpy((char *)pBuffer + sizeof(PlyrCtrlState_t), pBlock->mpEntries, pBlock->mCount * sizeof(PlyrCtrlEntry_t));
    return 1;
}

extern "C" int _PlyrCtrlLoad(void *p, void *pBuffer)
{
    PlyrCtrlState_t *pBlock = (PlyrCtrlState_t *)p;
    PlyrCtrlState_t *pSaved = (PlyrCtrlState_t *)pBuffer;

    *pBlock = *pSaved;
    memcpy(pBlock->mpEntries, pSaved + 1, pBlock->mCount * sizeof(PlyrCtrlEntry_t));
    return 1;
}

extern "C" int _PlyrCtrlGetSize(void *p)
{
    return _PlyrCtrl_pState->mCount * sizeof(PlyrCtrlEntry_t) + sizeof(PlyrCtrlState_t);
}

extern "C" int CarrierTryMoveOrDive(PlyrInfo_t *p, int mode)
{
    Motion_t *pMotion = &p->mMotion;
    PlyrInfo_t *pNearest;
    PlyrInfo_t *pOther;
    float distance;
    float otherDistance;
    float limit;

    pNearest = AssignFindNearestInCone(p, ScrmGetDefenseTeam(), 0, ScrmGetTeamPlayerCount(ScrmGetDefenseTeam()), 0x200000, &distance, 0);
    pOther = AssignFindNearestInCone(p, ScrmGetOffenseTeam(), 0, ScrmGetTeamPlayerCount(ScrmGetOffenseTeam()), 0x200000, &otherDistance, 0);
    if (pNearest == 0 || (pOther != 0 && otherDistance < distance)) {
        pNearest = pOther;
        distance = otherDistance;
    }
    if (pNearest != 0) {
        FieldPoint_t delta;
        int angle;
        int turn;

        Vec2Sub(&delta, &pNearest->mMotion, pMotion);
        angle = MathArcTan2(delta.mY, delta.mX);
        turn = MathAngleDiff(angle, pMotion->mFacing);
        // FAKEMATCH: unused comparison on the kept second MathAngleDiff call; it makes cse build 0x1FFFFF early as the target does
        int facingCarrier = MathAngleDiff((angle + 0x800000) & 0xFFFFFF, pNearest->mMotion.mFacing) <= 0x1FFFFF;
        if (!(distance > 3.0f) && turn <= 0x1FFFFF && !(pNearest->mFlags & 0x800) && CarrierMoveStart(p, mode) != 0) {
            return 1;
        }
    }
    if (pMotion->mUnknown44 > 0.0f) {
        otherDistance = ScrmGetGoalLineY() - pMotion->mPos.mY;
        limit = 7.0f;
        limit *= MathSin(p->mMotion.mFacing);
        if (otherDistance > 0.0f && otherDistance < limit && PlyrTackleStart(p, 2, mode) != 0) {
            StyleTrackerOnStyleFirstDown();
            return 1;
        }
    }
    return CarrierMoveStart(p, mode);
}

extern "C" int PlyrCtrlTryCarrierAction(PlyrInfo_t *p, PlyrCtrlInput_t *pInput, int a)
{
    int result = 1;
    PlyrInfo_t *pControlled = BallGetCurrentHolder();

    if (pControlled == p && PlyrStateQueueFind(0, pControlled->mpState, 25, 0xFFFF) == 0xFFFF
        && (pInput->mUnknown95 & 0x40) && PitchStart(pControlled, a) != 0) {
        pControlled->mFlags |= 0x4000;
        result = 0;
    }
    return result;
}

extern "C" void PlyrCtrlGetBallCatchPoint(Vec3_t *pOut)
{
    pOut->mX = pOut->mY = 0.0f;
    PlyrInfo_t *pOwner = BallGetCurrentTarget();
    float height;
    if (pOwner) {
        height = (pOwner->mUnknown2900 * 0.027777778f + 1.159353f) * 0.5f;
    } else {
        height = 1.65f;
    }
    BallSolveFallToHeight(BallGetCurrent(), height, 0, pOut);
}

extern "C" PlyrInfo_t *PlyrCtrlFindSwitchTarget(unsigned char team, Vec3_t *pPos, Vec3_t *pVel, int carried)
{
    FieldPoint_t line = ScrmGetBallSpot();
    PlyrInfo_t *pBest = 0;
    PlyrInfo_t *pCarrier = 0;
    PlyrInfo_t *pTarget = 0;
    float best = 3.4028235e38f;
    FieldPoint_t pos;
    FieldPoint_t vel;
    int angle;
    unsigned int count;
    unsigned short i;

    if (carried) {
        pCarrier = BallGetHolder(BallGetCurrent());
    }
    pos.mX = pPos->mX;
    pos.mY = pPos->mY;
    vel.mX = pVel->mX;
    vel.mY = pVel->mY;
    if (carried) {
        Vec2ScaleAcc(&pos, &vel, _PlyrCtrl_uLeadFrames);
    } else {
        PlyrCtrlGetBallCatchPoint((Vec3_t *)&pos);
        PlyrInfo_t *pReceiver = BallGetTarget(BallGetCurrent());

        if (pReceiver != 0) {
            pTarget = AssignFindNearestCoverDefender(pReceiver);
        }
    }
    if (pos.mY <= ScrmGetGoalLineY()) {
        angle = vel.Heading();
        if (carried || angle > 0x800000) {
            angle = (0x1000000 - angle) & 0xFFFFFF;
            if (angle > 0x800000) {
                angle = MathRLerp(0xC00000, angle, _PlyrCtrl_fSwitchDirBlend);
            } else if (angle > 0x400000) {
                angle = (int)((270.0f - _PlyrCtrl_fSwitchDirBlend * 90.0f) * 46603.378f);
            } else {
                angle = (int)((_PlyrCtrl_fSwitchDirBlend * 90.0f + 270.0f) * 46603.378f);
            }
        } else {
            angle = (0x800000 - angle) & 0xFFFFFF;
        }
    } else {
        angle = 0x400000;
    }
    count = ScrmGetTeamPlayerCount(team);
    for (i = 0; i < count; i++) {
        PlyrInfo_t *p = PlyrGet(team, i);
        float score = 3.4028235e38f;

        if (p->mUnknown8 == 0xFF && !(p->mFlags & 0x800) && p->mUnknown9[2] != 0) {
            FieldPoint_t offset;
            FieldPoint_t drift;
            int ahead = 0;

            offset.mX = p->mMotion.mPos.mX;
            offset.mY = p->mMotion.mPos.mY;
            Vec2Sub(&offset, &offset, &pos);
            Vec2Rotate(&offset, &offset, angle);
            if (carried) {
                ahead = offset.mX > -(Vec2Magnitude(&vel) * (int)_PlyrCtrl_uLeadFrames);
            }
            drift.mX = p->mMotion.mUnknown40;
            drift.mY = p->mMotion.mUnknown44;
            Vec2Rotate(&drift, &drift, angle);
            Vec2ScaleAcc(&offset, &drift, _PlyrCtrl_uLeadFrames);
            if (ahead && offset.mX < 0.0f) {
                Vec2ScaleAcc(&offset, &drift, -_PlyrCtrl_uLeadFrames);
                offset.mX = 0.0f;
            }
            if (AssignEngageIsEngaged(p) == 0) {
                if (pCarrier != 0) {
                    if (pos.mY < line.mY && (pCarrier->mFlags & 0x10000000)) {
                        switch (p->mpState->mId) {
                        case 0x55:
                            Vec2Scale(&offset, &offset, _PlyrCtrl_fSwitchNearScale);
                            break;
                        case 0x16:
                            Vec2Scale(&offset, &offset, _PlyrCtrl_fSwitchFarScale);
                            break;
                        }
                    }
                } else if (pTarget == p) {
                    Vec2Scale(&offset, &offset, _PlyrCtrl_fSwitchNearScale);
                }
            } else {
                Vec2Scale(&offset, &offset, _PlyrCtrl_fSwitchFarScale);
            }
            if (p->mpUnknown4->mUnknown20 & 0x200) {
                Vec2Scale(&offset, &offset, _PlyrCtrl_fSwitchFarScale);
            }
            score = sqrtf(offset.mX * offset.mX + offset.mY * offset.mY) - _PlyrCtrl_fSwitchAheadWeight * offset.mX;
        }
        if (score < best) {
            pBest = p;
            best = score;
        }
    }
    return pBest;
}

extern "C" void PlyrCtrlGetSideMoves(PlyrInfo_t *p, PlyrCtrlInput_t *pInput, int *pA, int *pB)
{
    *pA = *pB = 0;
    if (_PlyrCtrl_bFirstSideMove || _PlyrCtrl_bSecondSideMove) {
        int facing = p->mMotion.mUnknown32;

        if (pInput->mUnknown4 != 0.0f || pInput->mUnknown8 != 0.0f) {
            FieldPoint_t stick;
            int diff;

            stick.mX = pInput->mUnknown4;
            stick.mY = pInput->mUnknown8;
            diff = (facing - stick.Heading()) & 0xFFFFFF;
            if (diff < (((int)(_PlyrCtrl_fSideMoveAngle * 46603.378f) + 0x400000) & 0xFFFFFF)
                && diff > ((0x400000 - (int)(_PlyrCtrl_fSideMoveAngle * 46603.378f)) & 0xFFFFFF)) {
                *pA = 1;
                *pB = 2;
            } else if (diff < (((int)(_PlyrCtrl_fSideMoveAngle * 46603.378f) + 0xC00000) & 0xFFFFFF)
                       && diff > ((0xC00000 - (int)(_PlyrCtrl_fSideMoveAngle * 46603.378f)) & 0xFFFFFF)) {
                *pA = 2;
                *pB = 1;
            }
        } else if (MathAngleDiff(facing, 0x400000) <= 0x100000) {
            if (pInput->mUnknown0 & 8) {
                *pA = 1;
                *pB = 2;
            } else if (pInput->mUnknown0 & 4) {
                *pA = 2;
                *pB = 1;
            }
        } else if (MathAngleDiff(facing, 0xC00000) <= 0x100000) {
            if (pInput->mUnknown0 & 4) {
                *pA = 1;
                *pB = 2;
            } else if (pInput->mUnknown0 & 8) {
                *pA = 2;
                *pB = 1;
            }
        } else if (MathAngleDiff(facing, 0) <= 0x100000) {
            if (pInput->mUnknown0 & 2) {
                *pA = 1;
                *pB = 2;
            } else if (pInput->mUnknown0 & 1) {
                *pA = 2;
                *pB = 1;
            }
        } else if (MathAngleDiff(facing, 0x800000) <= 0x100000) {
            if (pInput->mUnknown0 & 1) {
                *pA = 1;
                *pB = 2;
            } else if (pInput->mUnknown0 & 2) {
                *pA = 2;
                *pB = 1;
            }
        } else if (MathAngleDiff(facing, 0x200000) <= 0x100000) {
            if ((pInput->mUnknown0 & 0xA) == 0xA) {
                *pA = 1;
                *pB = 2;
            } else if ((pInput->mUnknown0 & 5) == 5) {
                *pA = 2;
                *pB = 1;
            }
        } else if (MathAngleDiff(facing, 0xA00000) <= 0x100000) {
            if ((pInput->mUnknown0 & 5) == 5) {
                *pA = 1;
                *pB = 2;
            } else if ((pInput->mUnknown0 & 0xA) == 0xA) {
                *pA = 2;
                *pB = 1;
            }
        } else if (MathAngleDiff(facing, 0x600000) <= 0x100000) {
            if ((pInput->mUnknown0 & 9) == 9) {
                *pA = 1;
                *pB = 2;
            } else if ((pInput->mUnknown0 & 6) == 6) {
                *pA = 2;
                *pB = 1;
            }
        } else if (MathAngleDiff(facing, 0xE00000) <= 0x100000) {
            if ((pInput->mUnknown0 & 6) == 6) {
                *pA = 1;
                *pB = 2;
            } else if ((pInput->mUnknown0 & 9) == 9) {
                *pA = 2;
                *pB = 1;
            }
        }
        if (!_PlyrCtrl_bSecondSideMove) {
            *pB = 0;
        }
        if (!_PlyrCtrl_bFirstSideMove) {
            *pA = 0;
        }
    }
}

extern "C" int PlyrCtrlGetSideMoveFirst(PlyrInfo_t *p, PlyrCtrlInput_t *pInput)
{
    int a;
    int b;

    PlyrCtrlGetSideMoves(p, pInput, &a, &b);
    return a;
}

extern "C" int PlyrCtrlGetSideMoveSecond(PlyrInfo_t *p, PlyrCtrlInput_t *pInput)
{
    int a;
    int b;

    PlyrCtrlGetSideMoves(p, pInput, &a, &b);
    return b;
}

extern "C" int PlyrCtrlIsStateFree(PlyrInfo_t *p)
{
    unsigned char i = 1;
    int result = 1;

    if (p->mpState[0].mId != 1) {
        for (; result != 0 && p->mpState[i].mId != 0; i++) {
            switch (p->mpState[i].mId) {
            case 25:
                if (p->mpState[i].mUnknown2 != 11 && p->mpState[i].mUnknown2 != 9 && p->mpState[i].mUnknown2 != 10) {
                    result = 0;
                }
                break;
            case 26:
            case 27:
            case 56:
            case 68:
                result = 0;
                break;
            }
        }
    }
    return result;
}

extern "C" int PlyrCtrlHandleHoldButton(PlyrInfo_t *p, PlyrCtrlInput_t *pInput, int mode)
{
    int result = 0;

    if (pInput->mUnknown95 & 0x20) {
        if (_PlyrCtrl_pState->mpEntries[p->mUnknown8].mUnknown4 != 0) {
            if (_PlyrCtrl_pState->mpEntries[p->mUnknown8].mUnknown8 == 0) {
                unsigned int elapsed = InGameGetFrameCount() - _PlyrCtrl_pState->mpEntries[p->mUnknown8].mUnknown4;

                if (mode == 4 && ScrmGetDistanceToBounds(&p->mMotion.mPos) < 5.0f) {
                    if (CarrierJukeStart(p, 4, PlyrCtrlGetSideMoveFirst(p, pInput), 4)) {
                        result = 1;
                        p->mFlags |= 0x4000;
                    }
                    _PlyrCtrl_pState->mpEntries[p->mUnknown8].mUnknown8 = 1;
                } else if (elapsed >= _PlyrCtrl_uHoldFrames
                           || (MiniGameGetType() != 0 && (float)MathAngleDiff(p->mMotion.mFacing, 0xC00000) < 45.0f)) {
                    if (CarrierSpinStart(p, 1, PlyrCtrlGetSideMoveSecond(p, pInput), mode)) {
                        result = 1;
                        p->mFlags |= 0x4000;
                    }
                    _PlyrCtrl_pState->mpEntries[p->mUnknown8].mUnknown8 = 1;
                }
            }
        } else {
            _PlyrCtrl_pState->mpEntries[p->mUnknown8].mUnknown4 = InGameGetFrameCount();
        }
    } else if (_PlyrCtrl_pState->mpEntries[p->mUnknown8].mUnknown4 != 0) {
        if (_PlyrCtrl_pState->mpEntries[p->mUnknown8].mUnknown8 == 0 && CarrierJukeStart(p, 4, PlyrCtrlGetSideMoveFirst(p, pInput), mode)) {
            result = 1;
            p->mFlags |= 0x4000;
        }
        _PlyrCtrl_pState->mpEntries[p->mUnknown8].mUnknown4 = 0;
        _PlyrCtrl_pState->mpEntries[p->mUnknown8].mUnknown8 = 0;
    }
    return result;
}

extern "C" void PlyrCtrlInit(int count)
{
    void *pHandle = SyncStateRegister(0, (void **)&_PlyrCtrl_pState, sizeof(PlyrCtrlState_t), 0, 0x7063746C);
    PlyrCtrlState_t *pBlock;
    int i;

    SyncStateSetCallbacks(pHandle, _PlyrCtrlCreate, _PlyrCtrlDestroy, 0, _PlyrCtrlCompare);
    SyncStateSetSaveCallbacks(pHandle, _PlyrCtrlSave, _PlyrCtrlGetSize, _PlyrCtrlLoad);
    pBlock = (PlyrCtrlState_t *)SyncStateGetData(pHandle);
    pBlock->mUnknown5 = 1;
    pBlock->mCount = count;
    for (i = 0; i < count; i++) {
        pBlock->mUnknown8[i] = 0xFF;
    }
    PlayerActionAnimResetSteerFrames();
    SyncStateCommit(pHandle);
}

extern "C" void PlyrCtrlShutdown(void)
{
    _PlyrCtrl_pState = 0;
}

extern "C" void PlyrCtrlReleaseAll(void)
{
    unsigned int count = 7;
    unsigned short i;

    for (i = 0; i < count; i++) {
        PlyrCtrlReleasePlayer(PlyrGet(0, i));
        PlyrCtrlReleasePlayer(PlyrGet(1, i));
    }
}

extern "C" void PlyrCtrlClearActionFlags(void)
{
    unsigned int count = 7;
    unsigned short i;

    for (i = 0; i < count; i++) {
        PlyrGet(0, i)->mFlags &= ~0x4000;
        PlyrGet(1, i)->mFlags &= ~0x4000;
    }
}

extern "C" void PlyrCtrlSetPadTeam(int index, unsigned char value)
{
    PlyrInfo_t *p = PlyrCtrlGetPadPlayer(index);

    if (p != 0) {
        PlyrCtrlReleasePlayer(p);
    }
    _PlyrCtrl_pState->mpEntries[index].mUnknown0 = value;
    PlyrCtrlFindTeamControllers();
}

extern "C" void PlyrCtrlFindTeamControllers(void)
{
    unsigned char team;
    unsigned char i;

    _PlyrCtrl_pState->mUnknown6[0] = 0xFF;
    _PlyrCtrl_pState->mUnknown6[1] = 0xFF;
    for (team = 0; team <= 1; team++) {
        for (i = 0; i < _PlyrCtrl_pState->mCount; i++) {
            if (_PlyrCtrl_pState->mpEntries[i].mUnknown0 == team) {
                _PlyrCtrl_pState->mUnknown6[team] = i;
                break;
            }
        }
    }
}

extern "C" PlyrInfo_t *PlyrCtrlGetPadPlayer(int index)
{
    PlyrCtrlEntry_t *pEntry = &_PlyrCtrl_pState->mpEntries[index];
    PlyrInfo_t *p = 0;

    if (pEntry->mUnknown0 != 0xFF && pEntry->mUnknown1 != 0xFF) {
        p = PlyrGet(pEntry->mUnknown0, pEntry->mUnknown1);
    }
    return p;
}

extern "C" unsigned char PlyrCtrlGetTeamPad(int team)
{
    if ((unsigned int)team <= 1) {
        return _PlyrCtrl_pState->mUnknown6[team];
    }
    return 0xFF;
}

extern "C" void PlyrCtrlSetTeamPad(int team, unsigned char index)
{
    _PlyrCtrl_pState->mUnknown6[team] = index;
}

extern "C" unsigned char PlyrCtrlFindOtherTeamPad(int team)
{
    unsigned char result = 0xFF;
    int i;

    for (i = 0; i < _PlyrCtrl_pState->mCount; i++) {
        if (team == PlyrCtrlGetPadTeam(i) && i != _PlyrCtrl_pState->mUnknown6[team]) {
            result = i;
            break;
        }
    }
    return result;
}

extern "C" int PlyrCtrlGetPadTeam(int index)
{
    return _PlyrCtrl_pState->mpEntries[index].mUnknown0;
}

extern "C" void PlyrCtrlReleasePlayer(PlyrInfo_t *p)
{
    if (p->mUnknown8 != 0xFF) {
        _PlyrCtrl_pState->mpEntries[p->mUnknown8].mUnknown1 = 0xFF;
        _PlyrCtrl_pState->mpEntries[p->mUnknown8].mUnknown4 = 0;
        _PlyrCtrl_pState->mpEntries[p->mUnknown8].mUnknown8 = 0;
        PlyrStateQueueCallHandler(0, p->mQueue, 4, 0, p);
        AssignInputDisable(p->mUnknown8);
    }
    p->mUnknown8 = 0xFF;
    p->mUnknown9[1] = 0;
    p->mFlags &= ~0x400;
    p->mFlags &= ~0x4000;
}

extern "C" void PlyrCtrlAssignPad(PlyrInfo_t *p, int index)
{
    PlyrInfo_t *pOther;

    if (p->mUnknown8 != (unsigned char)index) {
        PlyrCtrlReleasePlayer(p);
        pOther = PlyrCtrlGetPadPlayer(index);
        if (pOther != 0) {
            PlyrCtrlReleasePlayer(pOther);
        }
        if (index != 0xFF) {
            AssignInputDisable((unsigned char)index);
        }
        p->mUnknown8 = index;
        p->mFlags |= 0x400;
        if (p->mIdBytes[2] == ScrmGetDefenseTeam() && MiniGameGetType() != 0) {
            p->mUnknown9[1] = _PlyrCtrl_uLeadFrames;
        } else {
            p->mUnknown9[1] = 0;
        }
        p->mFlags &= ~0x4000;
        p->mFlags |= 0x2000000;
        _PlyrCtrl_pState->mpEntries[index].mUnknown1 = p->mIdBytes[1];
        _PlyrCtrl_pState->mpEntries[index].mUnknown4 = 0;
        _PlyrCtrl_pState->mpEntries[index].mUnknown8 = 0;
    }
}

extern "C" void PlyrCtrlSwapTo(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    unsigned char index;

    if ((p->mFlags & 0x400) && !(pOther->mFlags & 0x400)) {
        index = p->mUnknown8;
        if (index != 0xFF) {
            AssignInputDisable(index);
        }
        PlyrCtrlReleasePlayer(p);
        PlyrCtrlAssignPad(pOther, index);
    }
}

extern "C" void PlyrCtrlCycle(int team, int index, int slot, int mode)
{
    PlayBookFormation_t *pTeam;
    PlyrInfo_t *p;
    PlyrInfo_t *pOther;
    short tries;

    if (MiniGameGetType() != 0 && MiniGameGetType() != 1) {
        tries = 7;
        pTeam = PlayBookGetFormation(team);
        if (index != 0xFF) {
            if (mode == 2 || mode == 3) {
                // FAKEMATCH: dead store (pOther is set again before any use); its arm keeps a used label before the step call until the last jump pass, which keeps the mr r3,r28 argument copy
                pOther = 0;
            } else {
                index = PlyrCtrlStepOrder(pTeam, index, mode);
            }
            AudmonEventPostArgs(16, 0, team, 0, 0);
        } else {
            index = 0;
        }
        if (mode == 2 || mode == 3) {
            mode -= 2;
        }
        do {
            unsigned short id = index;
            p = PlyrGet(team, id);
            if (p->mUnknown8 == 0xFF) {
                pOther = PlyrCtrlGetPadPlayer(slot);
                if (pOther != 0) {
                    PlyrCtrlReleasePlayer(pOther);
                }
                PlyrCtrlAssignPad(p, (unsigned char)slot);
                return;
            }
            index = PlyrCtrlStepOrder(pTeam, id, mode);
            tries--;
        } while (tries > 0);
    }
}

extern "C" void PlyrCtrlSwitchToBall(int index)
{
    PlyrInfo_t *pNew = 0;

    if (MiniGameGetType() != 0 && MiniGameGetType() != 1 && GamePlayGetMode() == 3) {
        Vec3_t vel;
        Vec3_t target;
        Vec3_t pos;
        PlyrInfo_t *p;
        Ball_t *pBall;
        PlyrInfo_t *pCarrier;
        int ballState;

        TutorialSetMoveDone(0x24, 1);
        p = PlyrCtrlGetPadPlayer(index);
        pBall = BallGetCurrent();
        BallStateGet(pBall, &ballState);
        pCarrier = BallGetHolder(pBall);
        if (pCarrier != 0) {
            pos.mX = pCarrier->mMotion.mPos.mX;
            pos.mY = pCarrier->mMotion.mPos.mY;
            vel.mX = pCarrier->mMotion.mUnknown40;
            vel.mY = pCarrier->mMotion.mUnknown44;
            vel.mZ = pCarrier->mMotion.mUnknown48;
        } else {
            BallGetPosition(pBall, &pos);
            BallGetVelocity(pBall, &vel);
            if (BallGetLandingPoint(pBall, &target) != 0) {
                PlyrInfo_t *pReceiver;

                Vec3Scale(&pos, &pos, 1.0f - 0.8f);
                Vec3ScaleAcc(&pos, &target, 0.8f);
                pReceiver = BallGetTarget(pBall);
                if (p->mIdBytes[2] == ScrmGetOffenseTeam() && pReceiver != 0 && pReceiver->mUnknown8 == 0xFF
                    && !ScrmTestPlayFlag(11) && !ScrmTestPlayFlag(12) && !ScrmTestPlayFlag(24)) {
                    pNew = pReceiver;
                }
            }
        }
        if (pNew == 0) {
            pNew = PlyrCtrlFindSwitchTarget(p->mIdBytes[2], &pos, &vel, pCarrier != 0);
        }
        if (pNew != 0) {
            int state;

            PlyrCtrlReleasePlayer(p);
            PlyrCtrlAssignPad(pNew, index);
            if (BallStateGet(BallGetCurrent(), &state) == 5 && state == 1) {
                PlyrStateMsg_t message;

                memset(&message, 0, sizeof(message));
                message.mId = 0x39;
                message.mUnknown1[0] = BallGetIndex(BallGetCurrent());
                PlyrSetPendingMsg(pNew, &message, 0);
            }
        }
    }
}

extern "C" void PlyrCtrlRestoreForPlay(void)
{
    int team = ScrmGetDefenseTeam();
    int other = ScrmGetOffenseTeam();
    int restore = 1;
    int i;

    for (i = 0; i < _PlyrCtrl_pState->mCount; i++) {
        if (_PlyrCtrl_pState->mpEntries[i].mUnknown0 != 0xFF) {
            int index = 0xFF;

            if (restore == 1 && _PlyrCtrl_pState->mpEntries[i].mUnknown0 == team && _PlyrCtrl_pState->mUnknown8[i] != 0xFF) {
                index = _PlyrCtrl_pState->mUnknown8[i];
            } else if (restore == 1 && _PlyrCtrl_pState->mpEntries[i].mUnknown0 == other && _PlyrCtrl_pState->mUnknown12[i] != 0xFF) {
                index = _PlyrCtrl_pState->mUnknown12[i];
            }
            PlyrCtrlCycle(_PlyrCtrl_pState->mpEntries[i].mUnknown0, index, i, 2);
        }
    }
    _PlyrCtrl_pState->mUnknown5 = 1;
}

extern "C" void PlyrCtrlSaveForPlay(void)
{
    int team = ScrmGetDefenseTeam();
    int other = ScrmGetOffenseTeam();
    int i;

    for (i = 0; i < _PlyrCtrl_pState->mCount; i++) {
        if (_PlyrCtrl_pState->mpEntries[i].mUnknown0 != 0xFF) {
            if (_PlyrCtrl_pState->mpEntries[i].mUnknown0 == team) {
                _PlyrCtrl_pState->mUnknown8[i] = _PlyrCtrl_pState->mpEntries[i].mUnknown1;
            } else if (_PlyrCtrl_pState->mpEntries[i].mUnknown0 == other) {
                _PlyrCtrl_pState->mUnknown12[i] = _PlyrCtrl_pState->mpEntries[i].mUnknown1;
            }
        }
    }
}

extern "C" void PlyrCtrlReadInput(PlyrInfo_t *p, PlyrCtrlInput_t *pInput)
{
    PlyrCtrlInput_t empty;
    unsigned int mask;

    if (p->mUnknown8 != 0xFF) {
        AssignInputGet(p->mUnknown8, pInput);
        memset(&empty, 0, sizeof(empty));
        if (memcmp(pInput, &empty, sizeof(empty)) != 0) {
            if (GamePlayGetMode() == 3) {
                mask = 0x7FFF0;
                if (p->mIdBytes[2] == ScrmGetOffenseTeam() || BallStateGet(BallGetCurrent(), 0) != 4) {
                    mask = 0x7FFFF;
                }
                if (pInput->mUnknown4 == 0.0f && pInput->mUnknown8 == 0.0f && (pInput->mUnknown0 & mask) == 0) {
                    return;
                }
            } else if (pInput->mUnknown4 == 0.0f && pInput->mUnknown8 == 0.0f && (pInput->mUnknown0 & 0xF) == 0) {
                return;
            }
            PlyrMoveStartHold(p);
            if (PlyrCtrlIsStateFree(p) != 0) {
                p->mFlags |= 0x4000;
            }
        }
    } else {
        memset(pInput, 0, sizeof(*pInput));
    }
}

extern "C" void PlyrCtrlSteer(PlyrInfo_t *p, PlyrCtrlInput_t *pInput)
{
    Vec3_t stick;
    Vec3_t delta;
    float speed;
    int angle;
    int ballAngle;
    int state;
    int turn;
    Ball_t *pBall;

    if (p->mUnknown9[1] != 0) {
        p->mUnknown9[1]--;
        return;
    }
    stick.mY = 0.0f;
    stick.mX = 0.0f;
    if (pInput->mUnknown4 != 0.0f || pInput->mUnknown8 != 0.0f) {
        stick.mX = pInput->mUnknown4;
        stick.mY = pInput->mUnknown8;
    } else {
        if (pInput->mUnknown0 & 1) {
            stick.mY = 1.0f;
        }
        if (pInput->mUnknown0 & 2) {
            stick.mY = -1.0f;
        }
        if (pInput->mUnknown0 & 4) {
            stick.mX = -1.0f;
        }
        if (pInput->mUnknown0 & 8) {
            stick.mX = 1.0f;
        }
    }
    speed = Vec2Magnitude(&stick) > 1.0f ? 1.0f : Vec2Magnitude(&stick);
    if (stick.mY != 0.0f || stick.mX != 0.0f) {
        ballAngle = 0;
        p->mFlags |= 0x400;
        angle = MathArcTan2(stick.mY, stick.mX) - pInput->mUnknown20;
        if (ScrmIsFieldFlipped() != 0) {
            angle -= 0x800000;
        }
        angle &= 0xFFFFFF;
        if (PlayerActionAnimIsPassReady(p) == 0) {
            if (PlayerActionAnimIsPassPending(p) == 1 && p->mUnknown512.mUnknown15 != 1) {
                speed *= 0.75f;
            }
            pBall = BallGetCurrent();
            state = BallStateGet(pBall, 0);
            if (BallGetLandingPoint(pBall, &delta) != 0) {
                Vec2Sub(&delta, &delta, &p->mMotion);
                ballAngle = MathAngleDiff(MathArcTan2(delta.mY, delta.mX), p->mMotion.mUnknown32);
            } else {
                state = 0;
            }
            turn = MathAngleDiff(angle, p->mMotion.mUnknown32);
            if (state == 4 && BallGetCurrentHolder() == 0 && turn > 0x671C72 && ballAngle <= 0x18E38D) {
                float top = PlyrMoveGetRatedSpeed(p, 1.0f, 1.0f);
                float ratio = top != 0.0f ? p->mMotion.mUnknown28 / top : 0.0f;

                if (ratio < 0.15f) {
                    p->mUnknown512.mUnknown14 = 3;
                    p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                    p->mUnknown512.mUnknown0 = speed;
                    p->mUnknown512.mUnknown4 = angle;
                }
            } else if (p != BallGetCurrentHolder() && speed < 0.72f) {
                p->mUnknown512.mUnknown14 = 3;
                p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                p->mUnknown512.mUnknown0 = speed;
                p->mUnknown512.mUnknown4 = angle;
            } else {
                p->mUnknown512.mUnknown0 = speed;
                p->mUnknown512.mUnknown14 = 1;
                p->mUnknown512.mUnknown8 = angle;
                p->mUnknown512.mUnknown4 = angle;
            }
            PlyrTurnSetTarget(p, angle, 0, 0, 0.5f);
        } else if (PassIconsAreShown() != 0) {
            PlayerActionAnimSteerPassReady(p, angle, speed);
        }
    } else {
        int mode = PlayerActionAnimIsPassReady(p);

        if (mode == 1) {
            if (AnimStGetCurrentState(p->mpUnknown792) != 0x4A && AnimStGetCurrentState(p->mpUnknown792) != 0x54
                && AnimStGetCurrentState(p->mpUnknown792) != 0xD9 && AnimStGetCurrentState(p->mpUnknown792) != 0xDE) {
                p->mUnknown512.mUnknown14 = mode;
                p->mUnknown512.mUnknown8 = p->mMotion.mFacing;
                p->mUnknown512.mUnknown4 = p->mMotion.mFacing;
                p->mUnknown512.mUnknown0 = 0.0f;
            } else {
                PlayerActionAnimSteerPassReady(p, p->mMotion.mFacing, 0.0f);
            }
        } else if (PlayerActionAnimIsPassPending(p) == 1 && PassIconsAreShown() != 0) {
            PlayerActionAnimSteerPassReady(p, p->mMotion.mFacing, 0.0f);
        }
    }
}

extern "C" int PlyrCtrlTryShedBlock(PlyrCtrlInput_t *pInput, Ball_t *pBall, PlyrInfo_t *p, PlyrInfo_t *pTarget)
{
    int result = 0;

    if (p->mUnknown1032 == 4 || p->mUnknown1032 == 6) {
        if (pInput->mUnknown96 & 4) {
            if (PlyrRefGetPlayer(&p->mUnknown1036) != 0) {
                result = PlyrEngageTryShed(pTarget, 5);
                if (result != 0) {
                    p->mFlags |= 0x4000;
                    return 1;
                }
            }
        } else if (pInput->mUnknown96 & 2) {
            if ((BallGetCurrentHolder() == 0 || BallGetCurrentHolder()->mUnknown2914 != 0) && BallGetCurrentHolder() != 0) {
                if (BallGetCurrentHolder()->mUnknown2914 != 0 || BallGetCurrentHolder()->mpState->mId == 26) {
                    if (PlyrRefGetPlayer(&p->mUnknown1036) != 0) {
                        result = PlyrEngageTryShed(pTarget, 4);
                        if (result != 0) {
                            p->mFlags |= 0x4000;
                            return 1;
                        }
                    }
                }
            } else if (PlyrRefGetPlayer(&p->mUnknown1036) != 0) {
                result = PlyrEngageTryShed(pTarget, 8);
                if (result != 0) {
                    p->mFlags |= 0x4000;
                    return 1;
                }
            }
        } else {
            return 0;
        }
    }
    return result;
}

extern "C" int PlyrCtrlOffenseExtraMove(PlyrInfo_t *p, PlyrCtrlInput_t *pInput)
{
    return 0;
}

extern "C" int PlyrCtrlDefenseExtraMove(PlyrInfo_t *p, PlyrCtrlInput_t *pInput)
{
    return 0;
}

static inline int _AngleBetween(Vec2_t *pDelta, Motion_t *pTo, Motion_t *pFrom)
{
    Vec2Sub(pDelta, pTo, pFrom);
    return MathArcTan2(pDelta->mY, pDelta->mX);
}

extern "C" int PlyrCtrlIsInPursuitWindow(PlyrInfo_t *p)
{
    int result = 0;
    int minAngle = (int)(_PlyrCtrl_uPursuitMinAngle * 46603.379f);
    int maxAngle = (int)(_PlyrCtrl_uPursuitMaxAngle * 46603.379f);
    PlyrInfo_t *pCarrier = BallGetCurrentHolder();
    int angleSlack;
    int rangeSlack;
    Vec2_t delta;
    int angle;
    float distance;

    if (p != 0 && pCarrier != 0 && pCarrier->mMotion.mUnknown28 / gPlyrMoveFwdSpeed > 0.14f) {
        if ((unsigned int)(p->mUnknown528.mUnknown15 - 4) <= 1) {
            angleSlack = (int)(_PlyrCtrl_iPursuitAngleSlack * 46603.379f);
        } else {
            angleSlack = 0;
        }
        rangeSlack = (unsigned int)(p->mUnknown528.mUnknown15 - 4) <= 1 ? _PlyrCtrl_iPursuitRangeSlack : 0;
        if (pCarrier != 0 && AnimStGetCurrentState(pCarrier->mpUnknown792) != 0x54
            && AnimStGetCurrentState(pCarrier->mpUnknown792) != 0x45 && AnimStGetCurrentState(pCarrier->mpUnknown792) != 0xB2
            && AnimStGetCurrentState(pCarrier->mpUnknown792) != 0x4D && (unsigned int)pCarrier->mMotion.mFacing <= 0x800000) {
            angle = _AngleBetween(&delta, &p->mMotion, &pCarrier->mMotion);
            if (MathAngleDiff(pCarrier->mMotion.mFacing, 0) <= 0x3FFFFF) {
                minAngle = (int)(minAngle - MathCos(pCarrier->mMotion.mFacing) * 699050.0f);
                maxAngle = (int)(maxAngle - MathCos(pCarrier->mMotion.mFacing) * 1398101.0f);
            } else {
                minAngle = (int)(minAngle - MathCos(pCarrier->mMotion.mFacing) * 1398101.0f);
                maxAngle = (int)(maxAngle - MathCos(pCarrier->mMotion.mFacing) * 699050.0f);
            }
            distance = Vec2MagnitudeSqr(&delta);
            if (angle >= minAngle - angleSlack && angle <= maxAngle + angleSlack
                && distance >= _PlyrCtrl_iPursuitMinDist - rangeSlack && distance <= _PlyrCtrl_iPursuitMaxDist + rangeSlack) {
                result = 1;
            }
        }
    }
    return result;
}

extern "C" int PlyrCtrlRunInput(PlyrInfo_t *p)
{
    PlyrCtrlInput_t input;
    int mode = 0;

    PlyrCtrlReadInput(p, &input);
    if (BallGetCurrentHolder() == p) {
        if ((input.mUnknown96 & 1) || (input.mUnknown96 & 0x10)) {
            mode = 4;
        }
        if (PlayerMoveGetKind(p) == 0 && (input.mUnknown95 & 8)) {
            p->mFlags |= 0x4000;
            if (TurboTrySpend(p, 0, 1) != 0) {
                if ((unsigned int)(p->mUnknown528.mUnknown15 - 10) <= 1) {
                    p->mUnknown512.mUnknown15 = 11;
                } else {
                    p->mUnknown512.mUnknown15 = 1;
                }
                PlyrMoveClearHold(p);
            }
        }
    } else if (input.mUnknown95 & 8) {
        p->mFlags |= 0x4000;
        if (TurboTrySpend(p, 0, 1) != 0) {
            p->mUnknown512.mUnknown15 = 1;
            PlyrMoveClearHold(p);
        }
    }
    if (BallGetCurrentHolder() == p) {
        if (PlyrCtrlTryCarrierAction(p, &input, mode) == 0) {
            return 0;
        }
        if ((input.mUnknown92 & 1) && CarrierTryMoveOrDive(p, mode) != 0) {
            p->mFlags |= 0x4000;
            return 0;
        }
        if (PlyrCtrlHandleHoldButton(p, &input, mode) != 0) {
            return 0;
        }
        if ((input.mUnknown95 & 0x10) && CarrierStiffArmStart(p, 0) != 0) {
            p->mFlags |= 0x4000;
            return 0;
        }
    } else {
        if ((input.mUnknown92 & 1) && PlyrTackleStart(p, 0, 0) != 0) {
            p->mFlags |= 0x4000;
            return 0;
        }
        if ((input.mUnknown92 & 4) && (PlyrTackleAiTry(p, 3) != 0 || PlyrSwatStart(p, 0) != 0)) {
            p->mFlags |= 0x4000;
            return 0;
        }
    }
    PlyrCtrlSteer(p, &input);
    return 0;
}

extern "C" int PlyrCtrlDefenseInput(PlyrInfo_t *p)
{
    unsigned char index = 0;
    Ball_t *pBall;
    PlyrInfo_t *pCarrier;
    PlyrCtrlInput_t input;
    int state;

    if (MiniGameGetType() == 1 && MiniGameJumpBallPickBall(p, &index) != 0) {
        pBall = BallGet(index);
    } else {
        index = BallGetCurrentIndex();
        pBall = BallGetCurrent();
    }
    PlyrCtrlReadInput(p, &input);
    if (PlyrCtrlIsInPursuitWindow(p) != 0) {
        p->mUnknown512.mUnknown15 = 4;
    }
    if (input.mUnknown95 & 8) {
        p->mFlags |= 0x4000;
        if (TurboTrySpend(p, 0, 1) != 0) {
            p->mUnknown512.mUnknown15 = 1;
            PlyrMoveClearHold(p);
        }
    }
    if (input.mUnknown92 & 1) {
        int loose = 0;
        int dive = 0;

        if ((ScrmTestPlayFlag(11) != 0 || ScrmTestPlayFlag(12) != 0) && BallStateGet(pBall, 0) == 4
            && BallGetHolder(pBall) == 0) {
            loose = 1;
        }
        if ((input.mUnknown96 & 1) && p->mUnknown1032 != 4 && p->mUnknown1032 != 6) {
            dive = 1;
        }
        if (loose || !dive) {
            if (BallStateGet(pBall, 0) == 4 && PlyrCtrlAllowsBallAction(p) != 0 && PlyrCatchReachStart(p, 1, 1) != 0) {
                p->mFlags |= 0x4000;
                return 0;
            }
            if (dive) {
                if (PlayerActionTryDive(p) != 0) {
                    p->mFlags |= 0x4000;
                    return 0;
                }
            } else if (PlyrTackleStart(p, 0, 0) != 0) {
                p->mFlags |= 0x4000;
                return 0;
            }
        } else if (PlayerActionTryDive(p) != 0) {
            p->mFlags |= 0x4000;
            return 0;
        }
    }
    if (input.mUnknown92 & 4) {
        int pass = 0;
        int minState = 3; // FAKEMATCH: a variable bound keeps the target's cmpwi 3 / cror ge (a literal folds to > 2)

        state = BallStateGet(pBall, 0);
        switch (state) {
        case 1:
            pCarrier = BallGetHolder(pBall);
            if (pCarrier->mpState->mId == 15) {
                pass = Vec2Distance(&pCarrier->mMotion, &p->mMotion) > 5.0f;
            }
            break;
        case 2:
        case 3:
        case 4:
        case 5:
            pass = state >= minState;
            break;
        }
        if (pass) {
            int mode = (input.mUnknown96 & 1) ? (CatchCanUseLeadIn(p) ? 3 : 1) : ((input.mUnknown96 & 0x10) ? 3 : 1);

            if (PlyrCatchReachStart(p, mode, 0) != 0) {
                p->mFlags |= 0x4000;
                return 0;
            }
        } else {
            if (AssignPlayHasSlots() != 0) {
                pCarrier = BallGetHolder(pBall);
                if (pCarrier != 0 && (pCarrier->mpState->mId == 18 || pCarrier->mpState->mId == 15)) {
                    Vec2Distance(&pCarrier->mMotion, &p->mMotion);
                }
            }
            if (PlyrSwatStart(p, 0) != 0) {
                p->mFlags |= 0x4000;
                return 0;
            }
        }
    }
    if (PlyrCtrlTryShedBlock(&input, pBall, p, p) != 0) {
        return 0;
    }
    if ((input.mUnknown93 & 0x20)
        && (BallStateGet(pBall, 0) == 5 || MiniGameGetType() == 0 || MiniGameGetType() == 1 || MiniGameGetType() == 2)
        && PlyrShoveStart(p, 0) != 0) {
        p->mFlags |= 0x4000;
        return 0;
    }
    if (!(input.mUnknown93 & 0x10)) {
        if (PlyrCtrlDefenseExtraMove(p, &input) != 0) {
            return 0;
        }
        PlyrCtrlSteer(p, &input);
    } else {
        PlyrCtrlSwitchToBall(p->mUnknown8);
    }
    return 0;
}

extern "C" int PlyrCtrlOffenseInput(PlyrInfo_t *p)
{
    Ball_t *pBall = BallGetCurrent();
    PlyrCtrlInput_t input;

    PlyrCtrlReadInput(p, &input);
    if (input.mUnknown95 & 8) {
        p->mFlags |= 0x4000;
        if (TurboTrySpend(p, 0, 1) != 0) {
            p->mUnknown512.mUnknown15 = 1;
        }
    }
    if ((input.mUnknown92 & 1)
        && ((BallStateGet(pBall, 0) == 4 && PlyrCtrlAllowsBallAction(p) != 0 && PlyrCatchReachStart(p, 1, 1) != 0)
            || PlyrTackleStart(p, 0, 0) != 0)) {
        goto handled;
    }
    if (input.mUnknown92 & 4) {
        if (BallStateGet(pBall, 0) != 4) {
            if (PlyrSwatStart(p, 0) != 0) {
                p->mFlags |= 0x4000;
                return 0;
            }
        } else {
            int mode = (input.mUnknown96 & 1) ? (CatchCanUseLeadIn(p) ? 3 : 1) : ((input.mUnknown96 & 0x10) ? 3 : 1);

            if (PlyrCatchReachStart(p, mode, 0) != 0) {
                goto handled;
            }
        }
    }
    if (input.mUnknown93 & 0x10) {
        PlyrCtrlSwitchToBall(p->mUnknown8);
        return 0;
    }
    if (PlyrCtrlOffenseExtraMove(p, &input) != 0 || ((input.mUnknown93 & 0x20) && PlyrShoveStart(p, 0) != 0)) {
    handled:
        p->mFlags |= 0x4000;
        return 0;
    }
    PlyrCtrlSteer(p, &input);
    return 0;
}

extern "C" int PlyrCtrlStateInput(PlyrInfo_t *p)
{
    if ((unsigned int)(GamePlayGetMode() - 3) <= 1) {
        if (p->mIdBytes[2] == ScrmGetOffenseTeam()) {
            if (PlyrCtrlIsStateFree(p) != 0) {
                if (PlyrStateQueueFind(0, p->mpState, 18, 0xFFFF) != 0xFFFF && ScrmTestPlayFlag(0) == 0) {
                    return QbPassInput(p);
                }
                if (BallFindHeldBy(p) != 0) {
                    return PlyrCtrlRunInput(p);
                }
                return PlyrCtrlOffenseInput(p);
            }
        } else {
            return PlyrCtrlDefenseInput(p);
        }
    }
    return 0;
}

extern "C" int PlyrCtrlSwitchInput(PlyrInfo_t *p)
{
    PlyrCtrlInput_t input;

    BallGetCurrent();
    PlyrCtrlReadInput(p, &input);
    if (input.mUnknown93 & 0x10) {
        PlyrCtrlSwitchToBall(p->mUnknown8);
        return 0;
    }
    return 0;
}

extern "C" int PlyrCtrlDefenseSwitchInput(PlyrInfo_t *p)
{
    PlyrCtrlInput_t input;

    BallGetCurrent();
    PlyrCtrlReadInput(p, &input);
    if (p->mIdBytes[2] == ScrmGetDefenseTeam() && (input.mUnknown93 & 0x10)) {
        PlyrCtrlSwitchToBall(p->mUnknown8);
    }
    return 0;
}

extern "C" int PlyrCtrlNonCarrierSwitchInput(PlyrInfo_t *p)
{
    if (p == BallGetCurrentHolder()) {
        return 0;
    }
    return PlyrCtrlSwitchInput(p);
}

extern "C" void PlyrCtrlLoadPadTeams(void)
{
    QueryCursor cursor = { 0, 0, -1, 0 };
    int current;
    int i;

    for (i = 0; i < _PlyrCtrl_pState->mCount; i++) {
        _PlyrCtrl_pState->mpEntries[i].mUnknown0 = 0xFF;
        _PlyrCtrl_pState->mpEntries[i].mUnknown1 = 0xFF;
        _PlyrCtrl_pState->mpEntries[i].mUnknown4 = 0;
        _PlyrCtrl_pState->mpEntries[i].mUnknown8 = 0;
    }
    _PlyrCtrl_pState->mUnknown6[0] = 0xFF;
    _PlyrCtrl_pState->mUnknown6[1] = 0xFF;
    current = DbFnigGetHomeTeam();
    if (TDbCompilePerformOp(0, "declare \x8a cursor for select * from 'OCMT'\n", &cursor) == 0) {
        int id;
        int slot;
        int team;

        int status;

        do {
            status = TDbCompilePerformOp(0, "fetch from \x8a 'UNLS' into \x82 and 'digl' into \x82\n", &cursor, &id, &slot);
            if (status == 0) {
                status = TDbCompilePerformOp(0, "select 'DIGT' into \x82 from 'MTTS' where 'UNLS' = \x82\n", &team, id);
                if (status == 0) {
                    int other = team != current;

                    PlyrCtrlSetPadTeam((unsigned char)slot, other);
                    AssignInputSetMapping((unsigned char)slot, 0);
                }
            }
        } while (status == 0);
    }
    if (cursor.mUnknown0 != 0) {
        TDbSQLDestroyCursor(&cursor);
    }
    PlyrCtrlFindTeamControllers();
}

extern "C" int PlyrCtrlFindUnpluggedPad(void)
{
    int i;
    int value;

    for (i = 0; i < _PlyrCtrl_pState->mCount; i++) {
        if (PlyrCtrlGetPadTeam(i) != 0xFF) {
            value = ConGetChannelInfo(i, 0);
            if ((GameModeTypeIsSpecial() == 0 || value < PerGetNumDevices()) && PerGetDeviceStatus(value) != 2) {
                return (unsigned char)i;
            }
        }
    }
    return 0xFF;
}

extern "C" unsigned int PlyrCtrlCountTeamPads(int team)
{
    unsigned char count = 0;
    int i;

    for (i = 0; i < _PlyrCtrl_pState->mCount; i++) {
        if (PlyrCtrlGetPadTeam(i) == team) {
            count++;
        }
    }
    return count;
}

extern "C" void PlyrCtrlHoldTeamInput(int team)
{
    PlyrInfo_t *p;
    int i;

    for (i = 0; i < _PlyrCtrl_pState->mCount; i++) {
        if (PlyrCtrlGetPadTeam(i) == team) {
            p = PlyrCtrlGetPadPlayer(i);
            p->mUnknown512.mUnknown14 = 1;
            p->mFlags |= 0x4000;
            p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
            p->mUnknown512.mUnknown4 = p->mMotion.mUnknown32;
            p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
        }
    }
}

extern "C" void PlyrCtrlFlagCarrierInput(PlyrInfo_t *p)
{
    PlyrInfo_t *pCurrent = BallGetCurrentHolder();

    if (pCurrent == p && pCurrent->mUnknown8 != 0xFF && PlyrCtrlIsStateFree(pCurrent) != 0) {
        pCurrent->mFlags |= 0x4000;
    }
}

extern "C" int PlyrCtrlRollMovesRating(PlyrInfo_t *p)
{
    int rating = p->mRatings[0];

    if (rating > 99) {
        return 1;
    }
    return (unsigned short)SyncRandGetRange(0, 100) <= rating;
}

extern "C" int PlyrCtrlRollWeakMove(PlyrInfo_t *p)
{
    int rating;
    unsigned char roll;
    int result;

    if (GamebreakerIsActive(p->mIdBytes[2]) != 0) {
        return 0;
    }
    rating = p->mRatings[0];
    roll = SyncRandGetRange(0, 100);
    result = 0;
    if (rating <= 102) {
        result = roll < 90;
    } else if (rating <= 178 && roll <= 49) {
        result = 1;
    }
    return result;
}

extern "C" void PlyrCtrlSetSavedDefender(int index, unsigned char value)
{
    if (_PlyrCtrl_pState != 0) {
        _PlyrCtrl_pState->mUnknown8[index] = value;
    }
}
