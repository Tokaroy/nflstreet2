// Turbo.cpp: the turbo ('turb') slots and meters: picking receivers, filling
// teams and spending turbo.


extern "C" int TurboTestPlayFlag(PlyrInfo_t *p)
{
    int result = 0;

    ScrmGetBallSpot();
    if (AssignPlayHasSlots() && p != 0) {
        result = ScrmTestPlayFlag(0) == 0;
    }
    return result;
}

extern "C" int TurboIsNearSlotted(PlyrInfo_t *p)
{
    int result = 0;
    unsigned char team = p->mIdBytes[2];
    unsigned char i;

    for (i = 0; i < _Turbo_pState->mCounts[team]; i++) {
        if (_Turbo_pState->mEntries[team][i].mUnknown8 != -1) {
            PlyrInfo_t *pOther = PlyrRefGetPlayer(&_Turbo_pState->mEntries[team][i].mRef);

            if (Vec2DistanceSqr(&p->mMotion.mPos, &pOther->mMotion.mPos) < 16.0f) {
                result = 1;
                break;
            }
        }
    }
    return result;
}

extern "C" PlyrInfo_t *TurboFindReceiverTarget(void)
{
    State_8011F4EC *pRecord = AssignPlayInfoGetDefCoverData();
    PlyrInfo_t *pResult = 0;
    int team = ScrmGetOffenseTeam();
    unsigned char i;
    int other = ScrmGetDefenseTeam();
    PlyrInfo_t *p;
    PlyrInfo_t *pTarget;
    int found;
    unsigned char flag;

    for (i = 0; i <= 2; i++) {
        p = PlyrGet(team, pRecord->mUnknown199[i]);
        found = TurboFind(p, &flag, 1);
        if (pRecord->mUnknown19C[i] != 0 && found && flag && !TurboIsNearSlotted(p)) {
            pTarget = AssignFindNearestCoverDefender(p);
            if (pTarget == 0) {
                pTarget = TurboFindClosestToPlayer(other, p, p, 0);
            }
            pResult = pTarget;
            break;
        }
    }
    return pResult;
}

extern "C" PlyrInfo_t *TurboFindClosest(int team, Vec3_t *pPos, PlyrInfo_t *pExclude, int mode)
{
    float best = 10000.0f;
    PlyrInfo_t *pBest = 0;
    unsigned int count = ScrmGetActivePlayerCount(team);
    int favourHigher = 1;
    int penaliseState1032 = 1;
    unsigned char i;

    for (i = 0; i < count; i++) {
        PlyrInfo_t *p = PlyrGet(team, i);
        int valid = 1;
        int ref;
        unsigned char j;

        if (p == pExclude) {
            valid = 0;
        }
        switch (mode) {
        case 1:
            if (p->mUnknown1052 == 0) {
                valid = 0;
            }
            break;
        case 2:
            if (valid) {
                valid = p->mpState->mId == 85;
                if (p->mpState->mId == 2 && p->mUnknown361[17] != 0 && p->mMotion.mPos.mY > pPos->mY) {
                    valid = 1;
                }
            }
            break;
        }
        if (AnimStGetCurrentState(p->mpUnknown792) == 173 && count > _Turbo_pState->mCounts[team]) {
            valid = 0;
        }
        PlyrRefSetPlayer(p, &ref);
        for (j = 0; j < _Turbo_pState->mCounts[team]; j++) {
            if (_Turbo_pState->mEntries[team][j].mRef == ref) {
                valid = 0;
                break;
            }
        }
        if (valid) {
            float dist = Vec2DistanceSqr(pPos, &p->mMotion.mPos);

            if (TurboFind(p, 0, 1)) {
                dist -= _Turbo_fSlottedBonus;
                if (dist < 0.0f) {
                    dist = 0.0f;
                }
            }
            if (favourHigher && p->mMotion.mPos.mY > pPos->mY) {
                dist -= _Turbo_fAheadBonus;
                if (dist < 0.0f) {
                    dist = 0.0f;
                }
            }
            if (penaliseState1032 && (unsigned int)(p->mUnknown1032 - 4) <= 2) {
                dist += _Turbo_fStatePenalty;
                if (dist > 9999.0f) {
                    dist = 9999.0f;
                }
            }
            if (p->mFlags & 0x800) {
                dist += _Turbo_fFlaggedPenalty;
                if (dist > 9999.0f) {
                    dist = 9999.0f;
                }
            }
            if (dist < best) {
                pBest = p;
                best = dist;
            }
        }
    }
    return pBest;
}

extern "C" PlyrInfo_t *TurboFindClosestToPlayer(int team, PlyrInfo_t *p, PlyrInfo_t *pOther, int mode)
{
    return TurboFindClosest(team, &p->mMotion.mPos, pOther, mode);
}

extern "C" PlyrInfo_t *TurboFindClosestFlagged(int team, PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    return TurboFindClosest(team, &p->mMotion.mPos, pOther, 1);
}

extern "C" PlyrInfo_t *TurboFindClosestToBall(int team, PlyrInfo_t *pOther)
{
    Vec3_t pos;

    BallGetPosition(BallGetCurrent(), &pos);
    return TurboFindClosest(team, &pos, pOther, 0);
}

extern "C" int TurboFindIndex(PlyrInfo_t *p, unsigned char *pTeam)
{
    int result = -1;
    int ref;
    unsigned char i;

    PlyrRefSetPlayer(p, &ref);
    *pTeam = (ref & 0xFF00) >> 8;
    for (i = 0; i < _Turbo_pState->mCounts[(ref & 0xFF00) >> 8]; i++) {
        if (_Turbo_pState->mEntries[(ref & 0xFF00) >> 8][i].mRef == ref) {
            result = i;
            break;
        }
    }
    return result;
}

extern "C" int TurboGetFlag(PlyrInfo_t *p)
{
    unsigned char team;
    int index = TurboFindIndex(p, &team);

    return _Turbo_pState->mEntries[team][index].mUnknown10;
}

extern "C" int TurboFind(PlyrInfo_t *p, unsigned char *pOut, int second)
{
    int found = 0;
    int ref;
    unsigned char team;
    unsigned char i;

    PlyrRefSetPlayer(p, &ref);
    team = ref >> 8 & 0xFF;
    for (i = 0; i < _Turbo_pState->mCounts[team]; i++) {
        if (_Turbo_pState->mEntries[team][i].mRef == ref) {
            found = 1;
            if (pOut != 0) {
                if (second) {
                    *pOut = _Turbo_pState->mEntries[team][i].mUnknown11 == 1;
                } else {
                    *pOut = _Turbo_pState->mEntries[team][i].mUnknown10 == 1;
                }
            }
            break;
        }
    }
    return found;
}

extern "C" int _TurboCompare(void *p, void *q)
{
    Block_800C9D6C *pBlock = (Block_800C9D6C *)p;
    Block_800C9D6C *pOther = (Block_800C9D6C *)q;
    int result = 0;
    unsigned char i;
    unsigned char team;

    if (pOther != 0) {
        for (i = 0; i <= 2; i++) {
            result |= pBlock->mRefs[i] != pOther->mRefs[i];
        }
        for (team = 0; team <= 1; team++) {
            for (i = 0; i < _Turbo_pState->mCounts[team]; i++) {
                result |= pBlock->mEntries[team][i].mUnknown4 != pOther->mEntries[team][i].mUnknown4;
                result |= pBlock->mEntries[team][i].mUnknown14 != pOther->mEntries[team][i].mUnknown14;
                result |= pBlock->mEntries[team][i].mRef != pOther->mEntries[team][i].mRef;
                result |= pBlock->mEntries[team][i].mUnknownC != pOther->mEntries[team][i].mUnknownC;
                result |= pBlock->mEntries[team][i].mUnknown8 != pOther->mEntries[team][i].mUnknown8;
                result |= pBlock->mEntries[team][i].mUnknown10 != pOther->mEntries[team][i].mUnknown10;
                result |= pBlock->mEntries[team][i].mUnknown12 != pOther->mEntries[team][i].mUnknown12;
                result |= pBlock->mEntries[team][i].mUnknown11 != pOther->mEntries[team][i].mUnknown11;
                result |= pBlock->mEntries[team][i].mUnknown14 != pOther->mEntries[team][i].mUnknown14;
            }
        }
    } else {
        result = Crc32Update(pBlock, sizeof(Block_800C9D6C), 0);
    }
    return result;
}

extern "C" int _TurboSave(void *p, void *pBuffer)
{
    *(Block_800C9D6C *)pBuffer = *(Block_800C9D6C *)p;
    return 1;
}

extern "C" int _TurboLoad(void *p, void *pBuffer)
{
    *(Block_800C9D6C *)p = *(Block_800C9D6C *)pBuffer;
    return 1;
}

extern "C" int _TurboGetSize(void *p)
{
    return sizeof(Block_800C9D6C);
}

extern "C" unsigned int TurboGetKindValue(PlyrInfo_t *p, int kind)
{
    return _Turbo_auMoveCost[kind];
}

extern "C" PlyrInfo_t *TurboFindStatePlayer(int team)
{
    unsigned char i;
    unsigned int count = ScrmGetTeamPlayerCount(team);
    PlyrInfo_t *p;

    for (i = 0; i < count; i++) {
        p = PlyrGet(team, i);
        if (p->mpState->mId == 90) {
            return p;
        }
    }
    return 0;
}

extern "C" int TurboPickPlayer(int team, unsigned char index, int *pRef)
{
    int result = 0;
    PlyrInfo_t *p = 0;

    if (MiniGameGetType() != 1) {
        PlyrInfo_t *pCarrier = BallGetCurrentHolder();
        Ball_t *pBall = BallGetCurrent();
        int state = BallStateGet(pBall, 0);
        PlyrInfo_t *pPrev;
        PlyrInfo_t *pHolder;
        unsigned char i;

        if (team == ScrmGetOffenseTeam()) {
            int taken;

            switch (state) {
            case 3:
            case 4:
                p = BallGetTarget(pBall);
                if (p == 0) {
                    p = TurboFindClosestToBall(team, 0);
                }
                break;
            case 1:
                p = pCarrier;
                if (p == 0) {
                    p = TurboFindClosestToBall(team, 0);
                }
                break;
            default:
                p = TurboFindClosestToBall(team, 0);
                break;
            }
            PlyrRefSetPlayer(p, pRef);
            pPrev = p;
            taken = 0;
            for (i = 0; i < _Turbo_pState->mCounts[team]; i++) {
                if (i != index && _Turbo_pState->mEntries[team][i].mRef == *pRef) {
                    taken = 1;
                    break;
                }
            }
            if (taken) {
                result = 1;
                switch (state) {
                case 4:
                    p = TurboFindClosestToPlayer(team, pPrev, pPrev, 0);
                    break;
                case 1:
                case 3:
                    p = 0;
                    if (pCarrier != 0) {
                        if (TurboTestPlayFlag(pCarrier)) {
                            p = TurboNextReceiver();
                        }
                        if (p == 0 || p == pPrev) {
                            if (!_Turbo_pState->mUnknown104) {
                                p = TurboFindStatePlayer(team);
                                _Turbo_pState->mUnknown104 = 1;
                            } else {
                                p = TurboFindClosestFlagged(team, pPrev, pPrev);
                            }
                        }
                        if (p == 0 || p == pPrev) {
                            p = TurboFindClosestFlagged(team, pPrev, pPrev);
                        }
                    }
                    if (p == 0) {
                        p = TurboFindClosestToBall(team, pPrev);
                    }
                    break;
                default:
                    p = TurboFindClosestToBall(team, pPrev);
                    break;
                }
                PlyrRefSetPlayer(p, pRef);
            }
        } else {
            int taken;

            switch (state) {
            case 3:
            case 4:
                pHolder = BallGetTarget(pBall);
                if (pHolder != 0) {
                    p = TurboFindClosestToPlayer(team, pHolder, pHolder, 0);
                } else {
                    p = TurboFindClosestToBall(team, 0);
                }
                break;
            case 1:
                if (pCarrier != 0) {
                    if (TurboTestPlayFlag(pCarrier)) {
                        p = TurboFindReceiverTarget();
                    }
                    if (p == 0) {
                        p = TurboFindClosestToPlayer(team, pCarrier, pCarrier, 0);
                    }
                } else {
                    p = TurboFindClosestToBall(team, 0);
                }
                break;
            default:
                p = TurboFindClosestToBall(team, 0);
                break;
            }
            PlyrRefSetPlayer(p, pRef);
            pPrev = p;
            taken = 0;
            for (i = 0; i < _Turbo_pState->mCounts[team]; i++) {
                if (i != index && _Turbo_pState->mEntries[team][i].mRef == *pRef) {
                    taken = 1;
                    break;
                }
            }
            if (taken) {
                p = 0;
                result = 1;
                switch (state) {
                case 3:
                case 4:
                    pHolder = BallGetTarget(pBall);
                    if (pHolder != 0) {
                        p = TurboFindClosestToPlayer(team, pHolder, pPrev, 0);
                    } else {
                        p = TurboFindClosestToBall(team, pPrev);
                    }
                    break;
                case 1:
                    if (TurboTestPlayFlag(pCarrier)) {
                        p = TurboFindClosestToPlayer(team, pCarrier, pPrev, 2);
                    }
                    if (p == 0) {
                        if (pCarrier != 0) {
                            p = TurboFindClosestToPlayer(team, pCarrier, pPrev, 0);
                        } else {
                            p = TurboFindClosestToBall(team, pPrev);
                        }
                    }
                    break;
                default:
                    p = TurboFindClosestToBall(team, pPrev);
                    break;
                }
                PlyrRefSetPlayer(p, pRef);
            }
        }
    } else {
        result = 1;
        if (team == 1) {
            int count = 0;
            unsigned int i;

            for (i = 0; i <= 3; i++) {
                p = MiniGameJumpBallGetPlayer(gMiniGameJumpBall, i);
                if (p->mUnknown8 == 255) {
                    if (index == count) {
                        PlyrRefSetPlayer(p, pRef);
                    }
                    count++;
                }
            }
        } else {
            PlyrRefSetPlayer(PlyrGet(team, index), pRef);
        }
    }
    return result;
}

extern "C" void TurboFillTeam(int team)
{
    unsigned char i;

    for (i = 0; i < _Turbo_pState->mCounts[team]; i++) {
        if (i < (unsigned int)ScrmGetActivePlayerCount(team)) {
            if (_Turbo_pState->mEntries[team][i].mUnknown8 == -1
                && (!PracticeIsActive() || team == ScrmGetOffenseTeam() || !PracticeIsDefenseOff())) {
                TurboPickPlayer(team, i, &_Turbo_pState->mEntries[team][i].mRef);
            }
        } else {
            _Turbo_pState->mEntries[team][i].mRef = 0;
        }
    }
}

extern "C" void TurboFill(void)
{
    TurboFillTeam(ScrmGetOffenseTeam());
    if (ScrmUsesBothTeams()) {
        TurboFillTeam(ScrmGetDefenseTeam());
    }
}

extern "C" void TurboAssignControllers(void)
{
    unsigned char team;
    unsigned char count;
    int i;
    PlyrInfo_t *p;
    int ref;

    for (team = 0; team <= 1; team++) {
        if (PlyrCtrlGetTeamPad(team) != 255) {
            count = 0;
            if (!PracticeIsActive() || team == ScrmGetOffenseTeam() || !PracticeIsDefenseOff()) {
                for (i = 0; i <= 9; i++) {
                    if (team == PlyrCtrlGetPadTeam(i)) {
                        p = PlyrCtrlGetPadPlayer(i);
                        if (p != 0) {
                            PlyrRefSetPlayer(p, &ref);
                            if (count < _Turbo_pState->mCounts[team]) {
                                _Turbo_pState->mEntries[team][count].mRef = ref;
                                _Turbo_pState->mEntries[team][count].mUnknown8 = i;
                                count++;
                            }
                        }
                    }
                }
            }
        } else {
            for (count = 0; count < _Turbo_pState->mCounts[team]; count++) {
                _Turbo_pState->mEntries[team][count].mUnknown8 = -1;
            }
        }
    }
}

extern "C" float TurboGetMeterFraction(int team, int index)
{
    float result;

    if (_Turbo_pState->mEntries[team][index].mUnknown4 == 0) {
        result = 0.0f;
    } else {
        result = (float)_Turbo_pState->mEntries[team][index].mUnknown4
                 / (float)_Turbo_pState->mEntries[team][index].mUnknown14;
    }
    return result;
}

extern "C" void TurboInit(unsigned char a, unsigned char b)
{
    void *pHandle = SyncStateRegister(0, (void **)&_Turbo_pState, sizeof(Block_800C9D6C), 0, 0x74757262);
    Block_800C9D6C *pBlock;
    unsigned char i;

    SyncStateSetCallbacks(pHandle, 0, 0, 0, _TurboCompare);
    SyncStateSetSaveCallbacks(pHandle, _TurboSave, _TurboGetSize, _TurboLoad);
    pBlock = (Block_800C9D6C *)SyncStateGetData(pHandle);
    pBlock->mCounts[0] = a;
    pBlock->mCounts[1] = b;
    pBlock->mUnknown104 = 0;
    pBlock->mUnknown105 = 0;
    for (i = 0; i <= 2; i++) {
        pBlock->mRefs[i] = 0;
    }
    SyncStateCommit(pHandle);
    TurboResetMeters(a, b);
}

extern "C" void TurboShutdown(void)
{
    _Turbo_pState = 0;
}

extern "C" void TurboResetMeters(unsigned char count0, unsigned char count1)
{
    int *pRefs;
    int i;

    _Turbo_pState->mCounts[0] = count0;
    _Turbo_pState->mCounts[1] = count1;
    pRefs = _Turbo_pState->mRefs;
    for (i = 0; i < 3; i++) {
        *pRefs++ = 0;
    }
    for (i = 0; i < 5; i++) {
        _Turbo_pState->mEntries[0][i].mUnknown4 = 1000000000;
        _Turbo_pState->mEntries[0][i].mUnknown14 = 1000000000;
        _Turbo_pState->mEntries[0][i].mRef = 0;
        _Turbo_pState->mEntries[0][i].mUnknownC = (unsigned int)(gFrameTimeScale * 8333333.0f);
        _Turbo_pState->mEntries[0][i].mUnknown8 = -1;
        _Turbo_pState->mEntries[0][i].mUnknown10 = 0;
        _Turbo_pState->mEntries[0][i].mUnknown11 = _Turbo_pState->mEntries[0][i].mUnknown12 = 0;
        _Turbo_pState->mEntries[1][i].mUnknown4 = 1000000000;
        _Turbo_pState->mEntries[1][i].mUnknown14 = 1000000000;
        _Turbo_pState->mEntries[1][i].mRef = 0;
        _Turbo_pState->mEntries[1][i].mUnknownC = (unsigned int)(gFrameTimeScale * 8333333.0f);
        _Turbo_pState->mEntries[1][i].mUnknown8 = -1;
        _Turbo_pState->mEntries[1][i].mUnknown10 = 0;
        _Turbo_pState->mEntries[1][i].mUnknown11 = _Turbo_pState->mEntries[1][i].mUnknown12 = 0;
    }
}

extern "C" void TurboResetForPlay(void)
{
    unsigned char i;
    unsigned char team;
    unsigned char j;

    for (i = 0; i <= 2; i++) {
        _Turbo_pState->mRefs[i] = 0;
    }
    for (team = 0; team <= 1; team++) {
        for (j = 0; j < _Turbo_pState->mCounts[team]; j++) {
            // FAKEMATCH: two dead branches (i is not used after its own loop); they live until after sched1 and
            // make the loop too large to be one interblock region, so the conversion's fctiwz stays in its arm
            if (j != 0) i++;
            if (!GamebreakerGetTimerFlag(team)) {
                _Turbo_pState->mEntries[team][j].mUnknown4 = 0;
                _Turbo_pState->mEntries[team][j].mUnknownC = 0;
            } else {
                _Turbo_pState->mEntries[team][j].mUnknown4 = GameSkillGetMoveBudget(team);
                _Turbo_pState->mEntries[team][j].mUnknownC = (unsigned int)(gFrameTimeScale * 8333333.0f);
            }
            if (team != 0) i++;
            _Turbo_pState->mEntries[team][j].mUnknown14 = _Turbo_pState->mEntries[team][j].mUnknown4;
            _Turbo_pState->mEntries[team][j].mRef = 0;
            _Turbo_pState->mEntries[team][j].mUnknown10 = 0;
            _Turbo_pState->mEntries[team][j].mUnknown11 = 0;
        }
    }
}

extern "C" void TurboReset(void)
{
    unsigned int i;

    for (i = 0; i < PlyrObjsGetCount(); i++) {
        PlyrObjsGet(i)->mUnknown20 &= ~0x10000;
    }
    if (GamePlayGetMode() == 3) {
        unsigned char team;

        for (team = 0; team < 2; team++) {
            unsigned char j;

            for (j = 0; j < _Turbo_pState->mCounts[team]; j++) {
                _Turbo_pState->mEntries[team][j].mRef = 0;
            }
        }
        _Turbo_pState->mUnknown104 = 0;
        _Turbo_pState->mUnknown105 = 0;
        TurboAssignControllers();
        TurboFill();
    }
}

extern "C" void TurboUpdateHook(void)
{
    TurboUpdateMeters();
}

extern "C" PlyrInfo_t *TurboNextReceiver(void)
{
    int ref = _Turbo_pState->mRefs[_Turbo_pState->mUnknown105++];

    return PlyrRefGetPlayer(&ref);
}

extern "C" int TurboIsPlayerCharging(PlyrInfo_t *p)
{
    int result = 0;
    int busy = 0;
    PlyrCtrlInput_t input;

    if (p != 0) {
        if (p->mUnknown8 != 255) {
            if (p->mFlags & 0x4000) {
                PlyrCtrlReadInput(p, &input);
                busy = input.mUnknown95 >> 3 & 1;
            }
        } else {
            busy = 0;
        }
        if (!busy) {
            switch (AnimStGetCurrentState(p->mpUnknown792)) {
            case 74:
                if (p->mUnknown528.mUnknown15 == 7 || p->mUnknown528.mUnknown15 == 9) {
                    result = 0;
                    break;
                }
            case 44:
            case 48:
            case 67:
            case 70:
            case 84:
            case 165:
            case 193:
            case 195:
            case 196:
            case 197:
            case 207:
            case 208:
            case 209:
            case 210:
            case 224:
            case 225:
            case 227:
                result = 1;
                break;
            }
        }
    }
    return result;
}

extern "C" void TurboPickReceivers(void)
{
    int ref = 0;
    unsigned char i;
    int team = ScrmGetOffenseTeam();
    unsigned char out;
    int index;
    unsigned char j;
    int tmp;

    for (i = 0; i <= 2; i++) {
        index = PlayBookGetReceiver(team, i, &out);
        if (index != 255) {
            PlyrRefSetPlayer(PlyrGet(team, index), &ref);
            _Turbo_pState->mRefs[i] = ref;
        } else {
            _Turbo_pState->mRefs[i] = 0;
        }
    }
    for (i = 0; i <= 2; i++) {
        j = SyncRandGetRange(0, 3);
        if (j != i) {
            tmp = _Turbo_pState->mRefs[i];
            _Turbo_pState->mRefs[i] = _Turbo_pState->mRefs[j];
            _Turbo_pState->mRefs[j] = tmp;
        }
    }
}

extern "C" void TurboUpdateMeters(void)
{
    unsigned char team;
    unsigned char i;
    PlyrInfo_t *p;

    for (team = 0; team <= 1; team++) {
        for (i = 0; i < _Turbo_pState->mCounts[team]; i++) {
            if (_Turbo_pState->mEntries[team][i].mUnknown12 != 0) {
                _Turbo_pState->mEntries[team][i].mUnknown12--;
            }
            p = PlyrRefGetPlayer(&_Turbo_pState->mEntries[team][i].mRef);
            if (_Turbo_pState->mEntries[team][i].mUnknown10 == 0 && TurboIsPlayerCharging(p)) {
                _Turbo_pState->mEntries[team][i].mUnknown4 =
                    _Turbo_pState->mEntries[team][i].mUnknown4 + _Turbo_pState->mEntries[team][i].mUnknownC
                            > _Turbo_pState->mEntries[team][i].mUnknown14
                        ? _Turbo_pState->mEntries[team][i].mUnknown14
                        : _Turbo_pState->mEntries[team][i].mUnknown4 + _Turbo_pState->mEntries[team][i].mUnknownC;
            }
            _Turbo_pState->mEntries[team][i].mUnknown11 = _Turbo_pState->mEntries[team][i].mUnknown10;
            _Turbo_pState->mEntries[team][i].mUnknown10 = 0;
        }
    }
}

extern "C" int TurboTrySpend(PlyrInfo_t *p, int kind, int apply)
{
    PlyrCtrlInput_t input;
    int found = 0;
    int allowed;
    int pressed;
    int ref;
    unsigned char team;
    unsigned char i;

    PlyrCtrlReadInput(p, &input);
    allowed = 0;
    pressed = 0;
    if (p->mFlags & 0x4000) {
        if (BallGetCurrentHolder() == p) {
            if (input.mUnknown95 & 8) {
                allowed = 1;
                pressed = 1;
            }
            if (kind == 7) {
                allowed = 0;
                found = 1;
            }
        } else if (input.mUnknown95 & 8) {
            allowed = 1;
            pressed = 1;
        }
    } else {
        allowed = 1;
    }
    PlyrRefSetPlayer(p, &ref);
    team = ref >> 8;
    for (i = 0; i < _Turbo_pState->mCounts[team]; i++) {
        unsigned int cost;

        if (_Turbo_pState->mEntries[team][i].mRef != ref) {
            continue;
        }
        if (GamebreakerGetTimerFlag(team) == 2
            || (p == BallGetTarget(BallGetCurrent()) && GamebreakerGetPassFlag(team) == 2 && BallStateGet(BallGetCurrent(), 0) != 0)
            || (CheatFlagsIsSet(22) != 0 && GameModeTypeGet() == 0)) {
            cost = 0;
        } else {
            cost = TurboGetKindValue(p, kind);
        }
        if (allowed == 0) {
            continue;
        }
        if (_Turbo_pState->mEntries[team][i].mUnknown4 >= cost && _Turbo_pState->mEntries[team][i].mUnknown12 == 0) {
            if (apply != 0) {
                _Turbo_pState->mEntries[team][i].mUnknown4 -= cost;
                _Turbo_pState->mEntries[team][i].mUnknown10 = 1;
                if (pressed != 0) {
                    if (!(TurboGetMeterFraction(team, i) > GameTipGetMoveThreshold())) {
                        GameTipTrigger(4, team, 0);
                    }
                    if (PlayerMoveGetKind(p) == 0) {
                        TutorialSetMoveDone(0, 1);
                    }
                }
                if (p->mUnknown8 != 255) {
                    GamebreakerOnEvent(0, p->mIdBytes[2], p);
                }
                ParticleTrailStart(p->mpUnknown4, 16, _Turbo_pState->mEntries[team][i].mUnknown8, 0);
            }
            found = 1;
        } else if (apply != 0 && _Turbo_pState->mEntries[team][i].mUnknown12 == 0) {
            _Turbo_pState->mEntries[team][i].mUnknown10 = 2;
            if ((p->mFlags & 0x4000) == 0) {
                _Turbo_pState->mEntries[team][i].mUnknown12 = (int)_Turbo_fCooldownFrames;
                AudmonEventPostArgs(15, &p->mMotion.mPos, 0, 0, 0);
            } else {
                int duration = _Turbo_uRumbleOnTime + _Turbo_uRumbleOffTime;

                AudmonEventPostArgs(15, &p->mMotion.mPos, 1, 0, 0);
                RumbleStartPulse(p->mUnknown8, _Turbo_uRumbleOnTime, _Turbo_uRumbleOffTime, duration, 0);
            }
        }
    }
    return found;
}

extern "C" Block_800C9D6C *TurboGetBlock(void)
{
    return _Turbo_pState;
}

extern "C" void TurboUpdatePlayerState(PlyrInfo_t *p)
{
    if (TurboFind(p, 0, 0) != 0 && TurboGetFlag(p) != 2) {
        if ((p->mFlags & 0x4000) == 0 && p->mUnknown512.mUnknown15 == 1 && TurboTrySpend(p, 0, 1) == 0) {
            p->mUnknown512.mUnknown15 = 0;
        }
    } else {
        switch (p->mUnknown512.mUnknown15) {
        case 1:
        case 7:
        case 9:
        case 21:
            p->mUnknown512.mUnknown15--;
            break;
        }
    }
}

extern "C" float PlayerGetActionScale(int kind, PlyrInfo_t *p)
{
    float scale = _Player_afActionScale[kind];

    switch (kind) {
    case 6:
        if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) == 255 && GameSkillGetTeamLevel(p->mIdBytes[2]) == 0) {
            scale = 1.0f;
        }
        break;
    case 5:
        if (PlyrCtrlGetTeamPad(p->mIdBytes[2]) == 255 && GameSkillGetTeamLevel(p->mIdBytes[2]) == 0) {
            scale *= 0.33333334f;
        }
        break;
    // FAKEMATCH: the target's tree needs a 0-4 range and three more no-op nodes above 6 (pivot at 6); which kinds 7-12 they were cannot be read from the bytes
    case 0:case 1:case 2:case 3:case 4:break;
    case 7:break;
    case 9:break;
    case 11:break;
    }
    return scale;
}

extern "C" int TurboIsStateSevenOrNine(int value)
{
    if (value == 9 || value == 7) {
        return 1;
    }
    return 0;
}

extern "C" int TurboGetRef(int index, unsigned int item)
{
    int result = 0;

    if (item < _Turbo_pState->mCounts[index]) {
        result = _Turbo_pState->mEntries[index][item].mRef;
    }
    return result;
}

extern "C" int TurboGetSlotPad(int index, unsigned int item)
{
    if (item >= _Turbo_pState->mCounts[index]) {
        return -1;
    }
    return _Turbo_pState->mEntries[index][item].mUnknown8;
}

extern "C" float TurboGetMovesLeft(PlyrInfo_t *p)
{
    unsigned char team;
    signed char index = TurboFindIndex(p, &team);
    float result;

    if (index != -1) {
        result = (float)(unsigned int)(TurboGetMeterFraction(team, index) * 1000000000.0f) / _Turbo_auMoveCost[0];
    } else {
        result = 1000000000.0f / _Turbo_auMoveCost[0];
    }
    return result;
}

extern "C" int TurboFindPlayer(PlyrInfo_t *p, unsigned char *pOut, int which)
{
    return TurboFind(p, pOut, which);
}
