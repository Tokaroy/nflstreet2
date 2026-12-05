// PenaltyCall.cpp: penalty odds, flags, prompts and enforcement.


extern "C" void PenaltyCallLoadOdds(PenaltyState_t *p)
{
    int codes[11] = {
        'SFPO', 'OHPO', 'MFPO', 'POPO', 'PDPO', 'IPPO',
        'FPPO', 'LCPO', 'GIPO', 'PRPO', 'KRPO',
    };
    int value;

    for (unsigned char i = 0; i <= 10; i++) {
        TDbCompilePerformOp(0, "select \x8c into \x82 from 'TPOG'\n", codes[i], &value);
        p->mUnknown4.mUnknown4E[i] = value;
    }
}

extern "C" int _PenaltyCallCompare(void *p, void *q)
{
    PenaltyState_t *pBlock = (PenaltyState_t *)p;
    PenaltyState_t *pOther = (PenaltyState_t *)q;
    int result;

    if (pOther != 0) {
        result = SyncStateCompareBytes(&pBlock->mUnknown4, &pOther->mUnknown4, sizeof(PenaltySyncData_t));
    } else {
        result = Crc32Update(&pBlock->mUnknown4, sizeof(PenaltySyncData_t), 0);
    }
    return result;
}

extern "C" int _PenaltyCallPromptStart(void *p)
{
    PlayResultStepArgs_t *pPair = (PlayResultStepArgs_t *)p;
    int result = PenaltyCallEnforce(&_PenaltyCall_pState->mUnknown4, 1, pPair->mpSecond);

    if ((PenaltyGetKindFlags(PenaltyCallGetKind(0)) & 4) || result != 0) {
        TeamPromptSetResult(0);
    } else {
        TeamPromptStart(0, (int)pPair->mpFirst, (int)pPair->mpSecond);
    }
    return 1;
}

#define ABS(x) ((x) < 0 ? -(x) : (x))

extern "C" int _PenaltyCallPromptUpdate(void *p)
{
    PlayResultStepArgs_t *pPair = (PlayResultStepArgs_t *)p;
    int result = 1;

    if (TeamPromptGetResult() != -1) {
        if (TeamPromptIsActive() != 0) {
            TeamPromptEnd();
        }
        if (TeamPromptGetResult() == 0) {
            _PenaltyCall_pState->mUnknown4.mUnknown5C |= 2;
        } else {
            _PenaltyCall_pState->mUnknown4.mUnknown48 = 0.0f;
            PenaltyCallClearDefenseFoul();
        }
        if (_PenaltyCall_pState->mUnknown4.mUnknown5C & 2) {
            unsigned char team = _PenaltyCall_pState->mUnknown4.mUnknown0[0].mUnknown4Bytes[2];
            float line = pPair->mpSecond->mUnknown08.mY;
            int handle;

            if ((pPair->mpSecond->mUnknown18 & 0x10) && ScrmHasFieldFlippedInPlay() != 0) {
                line = -line;
            }
            ScrmPlayResult_t *pSecond = pPair->mpSecond;
            float yards = line - pSecond->mUnknown10;
            ScrmPlayResult_t *pSpot = pSecond;

            // FAKEMATCH: dead store; it ends cse's equivalence of pSpot with pSecond, so the arms re-read the spot
            // through the copy (mr r9,r11; lfs f0,0x10(r9)) as in the target
            pSecond = 0;
            // FAKEMATCH: both arms are the same statements (the target's compare is left dead after jump2 merges them);
            // the arms carry the two calls so sched2 sees the call set-up in the arm block, as in the target
            if (yards < 0.0f) {
                yards = fabsf(line - pSpot->mUnknown10);
                yards += 0.5f;
                PlyrRefSetPlayer(0, &handle);
                ScrmStatAddPenalty(team, (short)yards, handle);
            } else {
                yards = fabsf(line - pSpot->mUnknown10);
                yards += 0.5f;
                PlyrRefSetPlayer(0, &handle);
                ScrmStatAddPenalty(team, (short)yards, handle);
            }
        } else {
            _PenaltyCall_pState->mUnknown4.mUnknown48 = 0.0f;
        }
        result = 0;
        _PenaltyCall_pState->mUnknown4.mUnknown5A = 0;
        _PenaltyCall_pState->mUnknown4.mUnknown5B = 0;
    }
    return result;
}

extern "C" void _PenaltyCallPromptEnd(void *p)
{
    _PenaltyCall_pState->mpUnknown0 = 0;
    GameEventFlagsSetFlag1(0);
}

extern "C" int PenaltyCallEnforce(PenaltySyncData_t *pState, unsigned int count, ScrmPlayResult_t *pPlay)
{
    int result = 0;
    unsigned char i = 0;

    _PenaltyCall_pState->mUnknown4.mUnknown5C &= ~6;
    _PenaltyCall_pState->mUnknown4.mUnknown48 = 0.0f;
    pPlay->mUnknown18 = 0;
    signed char previous = pPlay->mUnknown1D;
    pPlay->mUnknown1D = 0;

    for (; i < count; i++) {
        PenaltySituation_t in;
        PenaltyOutcome_t out;

        in.mUnknown22 = pState->mUnknown0[0].mUnknown20;
        in.mUnknown23 = pState->mUnknown0[0].mUnknown21;
        in.mUnknown8 = pState->mUnknown0[0].mUnknown10;
        in.mUnknown1C = pState->mUnknown0[0].mUnknown14;
        in.mUnknown10 = pState->mUnknown0[0].mUnknown18;
        in.mUnknown18 = pState->mUnknown0[0].mUnknown1C;
        in.mUnknown14 = ScrmGetDown();
        in.mUnknown20 = pState->mUnknown0[0].mUnknown4Bytes[2];
        in.mUnknown21 = pState->mUnknown0[0].mUnknown22;
        in.mUnknown24 = previous;
        in.mUnknownC = ScrmGetLineToGain();
        in.mUnknown0 = ScrmGetBallSpot().mY;
        in.mUnknown4 = ScrmGetMarkerSpot().mY;
        if (ScrmHasFieldFlippedInPlay() != 0) {
            in.mUnknownC = -in.mUnknownC;
            in.mUnknown0 = -in.mUnknown0;
        }
        out.mUnknownC = 0.0f;
        PenaltyEnforce(pState->mUnknown0[0].mUnknown0, &in, &out);
        _PenaltyCall_pState->mUnknown4.mUnknown48 = out.mUnknownC;
        pPlay->mUnknown10 = out.mUnknown8;
        pPlay->mUnknown08.mX = ScrmGetMarkerSpot().mX;
        pPlay->mUnknown08.mY = out.mUnknown0;
        out.mUnknown4 = in.mUnknownC;
        int team = ScrmGetOffenseTeam();
        if (out.mUnknown15 != team) {
            pPlay->mUnknown18 |= 0x10;
            if (ScrmHasFieldFlippedInPlay() != 0) {
                pPlay->mUnknown08.mX = -pPlay->mUnknown08.mX;
                pPlay->mUnknown08.mY = -pPlay->mUnknown08.mY;
            }
        }
        if (in.mUnknown18 > 0) {
            pPlay->mUnknown18 |= 0x20;
        }
        switch (out.mUnknown10) {
        case 3:
            pPlay->mUnknown04 = 0;
            pPlay->mUnknown08.mX = 0.0f;
            if (in.mUnknown14 != 0) {
                pPlay->mUnknown18 |= 0x80;
            }
            break;
        case 0:
            pPlay->mUnknown04 = PenaltyNextDown(in.mUnknown14);
            if (pPlay->mUnknown04 == 5 || pPlay->mUnknown04 == 7) {
                pPlay->mUnknown04 = 1;
                result = 1;
                pPlay->mUnknown18 |= 4;
            }
            if (pPlay->mUnknown04 == 1) {
                out.mUnknown4 = PenaltyCalcLineToGain(out.mUnknown0);
                pPlay->mUnknown18 |= 0x40;
            }
            break;
        case 1:
            if (out.mUnknown0 < in.mUnknownC) {
                pPlay->mUnknown04 = in.mUnknown14;
                pPlay->mUnknown08.mX = ScrmGetBallSpot().mX;
                break;
            }
            /* fall through */
        case 2:
            out.mUnknown4 = PenaltyCalcLineToGain(out.mUnknown0);
            pPlay->mUnknown18 |= 0x40;
            pPlay->mUnknown04 = 1;
            break;
        }
        pPlay->mUnknown1D = out.mUnknown14;
        switch (out.mUnknown14) {
        case 6:
        case 9:
            pPlay->mUnknown04 = 6;
            pPlay->mUnknown18 &= ~0x40;
            break;
        case 3:
            pPlay->mUnknown04 = 0;
            pPlay->mUnknown18 |= 0x80;
            break;
        case -2:
            pPlay->mUnknown18 |= 0x80;
            break;
        }
    }
    return result;
}

extern "C" int PenaltyCallTryFlag(PenaltyState_t *p, float value)
{
    unsigned char count = p->mUnknown4.mUnknown5A;
    PenaltySyncData_t *pState = &p->mUnknown4;
    int result = 0;
    unsigned char order;

    if (PenaltyResolveEvents(pState->mUnknown0, count, &order) != -1 && order <= 1) {
        PenaltyEvent_t *pEntry = &pState->mUnknown0[count - 1];
        PlyrInfo_t *pPlayer = PlyrRefGetPlayer(&pEntry->mUnknown4);
        int kind = pEntry->mUnknown0;
        unsigned int flags = PenaltyGetKindFlags(kind);

        if (SyncRandGetFloat(0) < value) {
            result = 1;
            p->mUnknown4.mUnknown5C |= 1;
            GameEventRecord_t *pRecord = GameEventNewRecord();
            PlyrRefSetPlayer(pPlayer, &pRecord->mUnknown0);
            pRecord->mUnknownC = pPlayer->mMotion.mPos.mX;
            pRecord->mUnknown10 = pPlayer->mMotion.mPos.mY;
            pRecord->mUnknown4 = kind;
            pRecord->mUnknown14 = 25;
            pRecord->mUnknown18 = GameClockGetTimerValue(1);
            GameEventCommit();
            if (flags & 2) {
                if (GamePlayGetMode() == 5) {
                    PlayCallRequestClose(0);
                }
                ScrmEndPlay();
            }
        }
    }
    return result;
}

extern "C" void _PenaltyCallFillFoul(PenaltyEvent_t *p, PlyrInfo_t *pA, int kind, PlyrInfo_t *pB)
{
    p->mUnknown0 = kind;
    PlyrRefSetPlayer(pA, &p->mUnknown4);
    PlyrRefSetPlayer(pB, &p->mUnknown8);
    p->mUnknownC = pA->mMotion.mPos.mX;
    p->mUnknown10 = pA->mMotion.mPos.mY;
    p->mUnknown14 = _PenaltyCall_iFoulSerial++;
    p->mUnknown18 = GamePlayGetMode();
    p->mUnknown1C = ScrmGetPlayTurnovers();
    p->mUnknown22 = pA->mIdBytes[2] == ScrmGetOffenseTeam();
    p->mUnknown20 = ScrmTestPlayFlag(14);
    p->mUnknown21 = ScrmTestPlayFlag(15);
}

extern "C" void PenaltyCallAddFoul(PenaltyState_t *p, PlyrInfo_t *pA, int kind, PlyrInfo_t *pB)
{
    _PenaltyCallFillFoul(&p->mUnknown4.mUnknown0[p->mUnknown4.mUnknown5A], pA, kind, pB);
    if (p->mUnknown4.mUnknown0[p->mUnknown4.mUnknown5A].mUnknown22 == 0) {
        p->mUnknown4.mUnknown5D = 1;
    }
    p->mUnknown4.mUnknown5A++;
}

extern "C" void PenaltyCallAddPending(PenaltyState_t *p, PlyrInfo_t *pA, int kind, PlyrInfo_t *pB)
{
    _PenaltyCallFillFoul(&p->mUnknown4.mUnknown24[p->mUnknown4.mUnknown5B], pA, kind, pB);
    p->mUnknown4.mUnknown5B++;
}

extern "C" void PenaltyCallNothing(PenaltyState_t *p, int index)
{
}

extern "C" void PenaltyCallInit(void)
{
    void *pHandle = SyncStateRegister(0, (void **)&_PenaltyCall_pState, sizeof(PenaltyState_t), 0, 0x70656E6C);
    PenaltyState_t *p;
    unsigned char i;

    SyncStateSetCallbacks(pHandle, 0, 0, 0, _PenaltyCallCompare);
    p = (PenaltyState_t *)SyncStateGetData(pHandle);
    p->mUnknown4.mUnknown5A = 0;
    p->mUnknown4.mUnknown5B = 0;
    p->mUnknown4.mUnknown5D = 0;
    p->mUnknown4.mUnknown5E = 1;
    for (i = 0; i < 1; i++) {
        p->mUnknown4.mUnknown0[i].mUnknown0 = 18;
        PlyrRefSetPlayer(0, &p->mUnknown4.mUnknown0[i].mUnknown4);
    }
    for (i = 0; i < 1; i++) {
        p->mUnknown4.mUnknown24[i].mUnknown0 = 18;
        PlyrRefSetPlayer(0, &p->mUnknown4.mUnknown24[i].mUnknown4);
    }
    p->mpUnknown0 = 0;
    _PenaltyCall_iFoulSerial = 0;
    PenaltyCallLoadOdds(p);
    SyncStateCommit(pHandle);
}

extern "C" void PenaltyCallShutdown(void)
{
    _PenaltyCall_pState = 0;
}

extern "C" void PenaltyCallInitOdds(void)
{
    PenaltyCallLoadOdds(_PenaltyCall_pState);
}

extern "C" void PenaltyCallClearFlags(void)
{
    _PenaltyCall_pState->mUnknown4.mUnknown5C = 0;
}

extern "C" int PenaltyCallGetFlags(void)
{
    return _PenaltyCall_pState->mUnknown4.mUnknown5C;
}

extern "C" int PenaltyCallGetCount(void)
{
    return _PenaltyCall_pState->mUnknown4.mUnknown5A;
}

extern "C" int PenaltyCallGetKind(int index)
{
    return _PenaltyCall_pState->mUnknown4.mUnknown0[index].mUnknown0;
}

extern "C" PlyrInfo_t *PenaltyCallGetPlayer(int index)
{
    return PlyrRefGetPlayer(&_PenaltyCall_pState->mUnknown4.mUnknown0[index].mUnknown4);
}

extern "C" void PenaltyCallReportFoul(PlyrInfo_t *pA, int kind, PlyrInfo_t *pB, float value)
{
    PenaltyState_t *p = _PenaltyCall_pState;

    if (p->mUnknown4.mUnknown5E != 0 && p->mUnknown4.mUnknown5A == 0) {
        _PenaltyCall_sSaved = *p;
        PenaltyCallAddFoul(_PenaltyCall_pState, pA, kind, pB);
        if (PenaltyCallTryFlag(_PenaltyCall_pState, value) == 0) {
            *_PenaltyCall_pState = _PenaltyCall_sSaved;
            if (_PenaltyCall_pState->mUnknown4.mUnknown5B == 0) {
                PenaltyCallAddPending(_PenaltyCall_pState, pA, kind, pB);
            }
        } else {
            GameEventFlagsSetFlag1(1);
        }
    }
}

extern "C" void PenaltyCallCheckPending(void)
{
    unsigned char i;

    for (i = 0; i < _PenaltyCall_pState->mUnknown4.mUnknown5B; i++) {
        PlyrInfo_t *pObject = PlyrRefGetPlayer(&_PenaltyCall_pState->mUnknown4.mUnknown24[i].mUnknown8);

        if (pObject != 0 && AssignQueuePenaltyReaction(pObject, _PenaltyCall_pState->mUnknown4.mUnknown24[i].mUnknown0) != 0) {
            PenaltyCallNothing(_PenaltyCall_pState, i);
        }
    }
    _PenaltyCall_pState->mUnknown4.mUnknown5B = 0;
}

extern "C" void PenaltyCallQueuePrompt(ScrmPlayResult_t *pFirst, ScrmPlayResult_t *pSecond)
{
    StepSeqStep_t *pDelay = (StepSeqStep_t *)PostPlayNewStep(gPostPlayPhase);
    StepSeqStep_t *pStep;

    pDelay->mUnknownC = 60.0f;
    PostPlayQueueStep(gPostPlayPhase, pDelay);
    pStep = (StepSeqStep_t *)PostPlayNewStep(gPostPlayPhase);
    pStep->mpCallback0 = _PenaltyCallPromptStart;
    pStep->mpCallback4 = _PenaltyCallPromptUpdate;
    pStep->mpCallback8 = _PenaltyCallPromptEnd;
    pStep->mContext.mpFirst = pFirst;
    pStep->mContext.mpSecond = pSecond;
    PostPlayQueueStep(gPostPlayPhase, pStep);
    _PenaltyCall_pState->mpUnknown0 = pStep;
}

extern "C" int PenaltyCallGetChance(void)
{
    return _PenaltyCall_pState->mUnknown4.mUnknown4C;
}

extern "C" void PenaltyCallSetChance(short value)
{
    _PenaltyCall_pState->mUnknown4.mUnknown4C = value;
}

extern "C" float PenaltyCallGetFrequency(int type)
{
    return 0.0f;
}

extern "C" int PenaltyCallHasDefenseFoul(void)
{
    return _PenaltyCall_pState->mUnknown4.mUnknown5D;
}

extern "C" void PenaltyCallClearDefenseFoul(void)
{
    _PenaltyCall_pState->mUnknown4.mUnknown5D = 0;
}

extern "C" void PenaltyCallSetFlags(int mask, int set)
{
    if (set != 0) {
        _PenaltyCall_pState->mUnknown4.mUnknown5C |= mask;
    } else {
        _PenaltyCall_pState->mUnknown4.mUnknown5C &= ~mask;
    }
}

extern "C" void PenaltyCallSetAllowFlag(unsigned char value)
{
    _PenaltyCall_pState->mUnknown4.mUnknown5E = value;
}

// FAKEMATCH: invented body; only its constant pool is evidenced
extern "C" {
static void _StrippedClearValue(float *p)
{
    p[0] = 0.0f;
}
}
