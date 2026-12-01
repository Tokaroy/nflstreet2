// HotRoute.cpp: hot routes: changing a receiver's route at the line and the
// messages that carry it.


extern "C" int HotRtIsRouteEligible(unsigned char (*pEntries)[4])
{
    int result = 1;
    unsigned char i;

    for (i = 0; result && (pEntries[i][0] & 0x7F) != 0; i++) {
        switch (pEntries[i][0] & ~0x80) {
        case 18:
        case 25:
        case 26:
        case 27:
        case 56:
        case 68:
            result = 0;
            break;
        }
    }
    return result;
}

extern "C" void HotRtBuildMessages(Object_80039F5C *p, Message_800F01CC *pMessages)
{
    int count = 0;

    memset(&pMessages[count], 0, sizeof(Message_800F01CC));
    pMessages[count].mId = 31;
    pMessages[count].mUnknown1[0] = 48;
    count++;
    memset(&pMessages[count], 0, sizeof(Message_800F01CC));
    pMessages[count].mId = 19;
    pMessages[count].mUnknown1[0] = 40;
    pMessages[count].mUnknown1[1] = 32;
    pMessages[count].mUnknown1[2] = 255;
    count++;
    memset(&pMessages[count], 0, sizeof(Message_800F01CC));
    pMessages[count].mId = 21;
    count++;
    memset(&pMessages[count], 0, sizeof(Message_800F01CC));
    pMessages[count].mId = 0;
}

extern "C" void HotRtInit(void)
{
    void *pHandle = SyncStateRegister(0, (void **)&_HotRt_pState, sizeof(HotRouteState_t), 0, 0x68727465);
    HotRouteState_t *pBlock = (HotRouteState_t *)SyncStateGetData(pHandle);

    memset(pBlock->mpObjects, 0, sizeof(pBlock->mpObjects));
    memset(pBlock->mMessages, 0, sizeof(pBlock->mMessages));
    pBlock->mUnknown268[0] = 0;
    pBlock->mUnknown268[1] = 0;
    SyncStateCommit(pHandle);
}

extern "C" void HotRtShutdown(void)
{
}

// FAKEMATCH: invented bodies; only their constant pools are evidenced
extern "C" {
static void _StrippedFillHalfThree(float *p)
{
    p[0] = 0.5f;
    p[1] = 3.0f;
}

static void _StrippedFillZeroThree(float *p)
{
    p[0] = 0.0f;
    p[1] = 3.0f;
}
}

extern "C" Object_80039F5C *HotRtFindReceiver(void)
{
    Object_80039F5C *p = 0;

    if (AssignPlayHasSlots() != 0 && AssignGetPlayFlag16() == 0) {
        if (MiniGameGetType() == 4) {
            Vector_80039F5C pos;

            BallGetPosition(BallGetCurrent(), &pos);
            return PlyrFindNearest(&pos, 0, ScrmGetOffenseTeam());
        } else {
            int team = ScrmGetOffenseTeam();
            unsigned char count = 0;
            FieldPoint_t spot = ScrmGetBallSpot();
            Object_80039F5C *pCandidates[3] = { 0 };
            unsigned char i;
            unsigned int best;
            unsigned char lookup;

            for (i = 0; i <= 2; i++) {
                p = PlyrGet(team, PlayBookGetReceiver(team, i, 0));
                if (spot.mY - p->mMotion.mPos.mY > 1.5f && fabsf(p->mMotion.mPos.mX - spot.mX) < 4.0f) {
                    pCandidates[count] = p;
                    count++;
                }
            }
            lookup = PlayBookGetFormation(team)->mUnknown8.mUnknownF;
            best = 0;
            for (i = 0; i < count; i++) {
                unsigned char index;

                if (lookup != 0) {
                    index = PlaySetGetEntry(PlayBookGetFormation(team), pCandidates[i]->mIdBytes[1], 0)->mUnknownB;
                } else {
                    index = pCandidates[i]->mIdBytes[1];
                }
                if (HotRtIsRouteEligible((unsigned char (*)[4])PlayAlignGetRoute(PlayBookGetPlay(team), team, index))) {
                    if ((unsigned int)pCandidates[i]->mRatings[7] > best) {
                        best = pCandidates[i]->mRatings[7];
                        p = pCandidates[i];
                    }
                }
            }
        }
    }
    return p;
}

extern "C" int HotRtAssignReceiver(int unused)
{
    int result = 0;
    Object_80039F5C *p = HotRtFindReceiver();

    if (p != 0) {
        result = 1;
        HotRtBuildMessages(p, _HotRt_pState->mMessages[(p->mId >> 8) & 0xFF][(p->mId >> 16) & 0xFF]);
        _HotRt_pState->mpObjects[(p->mId >> 8) & 0xFF][(p->mId >> 16) & 0xFF] = p;
    }
    return result;
}

extern "C" Message_800F01CC *HotRtGetPlayerMessages(Object_80039F5C *p)
{
    Message_800F01CC *pFound = 0;
    unsigned char team = p->mIdBytes[2];
    unsigned int count = ScrmGetTeamPlayerCount(team);
    unsigned char i;

    for (i = 0; i < count; i++) {
        Object_80039F5C *pObject = _HotRt_pState->mpObjects[team][i];

        if (pObject != 0 && pObject == p) {
            pFound = _HotRt_pState->mMessages[team][i];
            break;
        }
    }
    return pFound;
}

extern "C" void HotRtClearTeam(int team)
{
    memset(_HotRt_pState->mpObjects[team], 0, sizeof(_HotRt_pState->mpObjects[team]));
    memset(_HotRt_pState->mMessages[team], 0, sizeof(_HotRt_pState->mMessages[team]));
}

extern "C" void HotRtCancel(int team)
{
    if (_HotRt_pState->mUnknown268[team] != 0) {
        _HotRt_pState->mUnknown268[team] = 0;
    }
    HudHideEvent31(team);
}

extern "C" void HotRtApplyMessages(Object_80039F5C *p, Message_800F01CC *pMessages)
{
    unsigned char i;
    int result = 0xFFFF;

    for (i = 0; i <= 1 && result == 0xFFFF; i++) {
        result = PlyrStateQueueFind(0, p->mpState, (unsigned char)_HotRt_aiRouteCmds[i], 0xFFFF);
    }
    if (result != 0xFFFF) {
        AssignEngageSetMode(p, 0);
        AssignEngageEnd(p);
    }
    PlyrStateQueueClear(0, p->mpState);
    for (i = 0; pMessages[i].mId != 0; i++) {
        if (i == 0) {
            PlyrStateQueueSet(0, p->mpState, &pMessages[i], p);
        } else {
            PlyrStateQueueAppend(0, p->mpState, &pMessages[i], p);
        }
    }
}

extern "C" int HotRtIsCalled(int team)
{
    return _HotRt_pState->mUnknown268[team];
}

extern "C" void HotRouteClearOffenseCmd31(void)
{
    int team = ScrmGetOffenseTeam();
    unsigned int count = ScrmGetTeamPlayerCount(team);
    unsigned char i;

    for (i = 0; i < count; i++) {
        if (_HotRt_pState->mpObjects[team][i] != 0
            && (_HotRt_pState->mMessages[team][i][0].mId == 31 || _HotRt_pState->mMessages[team][i][1].mId == 31)) {
            _HotRt_pState->mpObjects[team][i] = 0;
            memset(_HotRt_pState->mMessages[team][i], 0, sizeof(_HotRt_pState->mMessages[team][i]));
        }
    }
}
