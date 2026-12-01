// Practice.cpp: practice mode hooks, lessons and their voice-over.


extern "C" void PracticeRemoveDefense(void)
{
    int team = ScrmGetDefenseTeam();
    unsigned short i;

    for (i = 0; i < 7; i++) {
        Object_80039F5C *p = PlyrGet(team, i);
        Ball_t *pBall = BallFindHeldBy(p);

        if (pBall != 0) {
            Vector_80039F5C velocity;

            velocity.mX = velocity.mY = velocity.mZ = 0.0f;
            BallSetVelocity(pBall, &velocity);
            BallReleaseStill(pBall, 5, 0);
        }
        p->mMotion.mPos.mX = -100.0f;
        p->mMotion.mPos.mY = -100.0f - i * 3.0f;
        p->mpUnknown4->mUnknown20 &= ~1;
        PlyrStateQueueClear(0, p->mpState);
        p->mUnknown512.mUnknown14 = 0;
        p->mFlags |= 0x40000;
    }
}

extern "C" void PracticeRestoreDefense(void)
{
    int team = ScrmGetDefenseTeam();
    unsigned short i;
    unsigned int count = ScrmGetTeamPlayerCount(team);

    for (i = 0; i < count; i++) {
        Object_80039F5C *p = PlyrGet(team, i);

        p->mMotion.mPos.mX = ScrmGetSidelineX() + 2.0f;
        p->mMotion.mPos.mY = 12.0f - i * 2.0f;
        p->mpUnknown4->mUnknown20 |= 1;
        p->mUnknown512.mUnknown14 = 1;
        p->mUnknown512.mUnknown8 = 0x800000;
        p->mUnknown512.mUnknown4 = 0x800000;
        p->mUnknown512.mUnknown0 = 0.14f;
        p->mFlags &= ~0x40000;
    }
}

extern "C" void PracticeStartHook(void)
{
}

extern "C" int PracticeUpdateVoiceEvents(void)
{
    Status_801F4834 status;
    Position_801F4934 position;
    int done = 0;

    SndStreamGetStatus(SndgChannelGetStream(4), &status);
    if (status.mUnknown0 == 0) {
        position.mUnknown4 = 0xFFFF;
    } else {
        SndStreamGetPosition(status.mUnknown4, &position);
    }
    while (!done && position.mUnknown4 >= _Practice_pState->mpUnknown178->mTime) {
        PracticeVoiceEvent_t *pEvent = _Practice_pState->mpUnknown178++;
        int team = (pEvent->mType & 0x80) ? ScrmGetOffenseTeam() : ScrmGetDefenseTeam();
        int mode = 1;
        Object_80039F5C *p;
        Object_801618D8 *pItem;
        int i;
        int j;

        switch (pEvent->mType & 0x7F) {
        case 0:
            mode = 0;
            if (pEvent->mType & 0x80) {
                mode = 8;
            }
        case 1:
            p = PlyrGet((unsigned char)team, pEvent->mIndex);
            if (p != 0) {
                for (i = 0; i <= 4; i++) {
                    pItem = PlyrStarGetPulse(i);
                    if (pItem->mUnknown100 == 0) {
                        pItem->mUnknown20 |= 6;
                        pItem->mUnknown100 = p;
                        pItem->mUnknown18 = 5.0f;
                        pItem->mUnknown30 = mode;
                        PlyrStarPlace(pItem, &p->mMotion.mPos);
                        break;
                    }
                }
            }
            break;
        case 3:
            team = ScrmGetDefenseTeam();
            mode = 0;
            for (j = 0; j <= 10; j++) {
                p = PlyrGet((unsigned char)team, j);
                if (p != 0 && (unsigned int)(p->mUnknown2914 - 10) <= 2) {
                    for (i = 0; i <= 4; i++) {
                        pItem = PlyrStarGetPulse(i);
                        if (pItem->mUnknown100 == 0) {
                            pItem->mUnknown20 |= 6;
                            pItem->mUnknown100 = p;
                            pItem->mUnknown18 = 5.0f;
                            pItem->mUnknown30 = mode;
                            PlyrStarPlace(pItem, &p->mMotion.mPos);
                            break;
                        }
                    }
                }
            }
            break;
        case 5:
            team = ScrmGetDefenseTeam();
            mode = 0;
            for (j = 0; j <= 10; j++) {
                p = PlyrGet((unsigned char)team, j);
                if (p != 0 && (unsigned int)(p->mUnknown2914 - 13) <= 2) {
                    for (i = 0; i <= 4; i++) {
                        pItem = PlyrStarGetPulse(i);
                        if (pItem->mUnknown100 == 0) {
                            pItem->mUnknown20 |= 6;
                            pItem->mUnknown100 = p;
                            pItem->mUnknown18 = 5.0f;
                            pItem->mUnknown30 = mode;
                            PlyrStarPlace(pItem, &p->mMotion.mPos);
                            break;
                        }
                    }
                }
            }
            break;
        case 2:
            p = PlyrGet((unsigned char)team, pEvent->mIndex);
            if (p != 0) {
                for (i = 0; i <= 4; i++) {
                    pItem = PlyrStarGetPulse(i);
                    if (pItem->mUnknown100 == p) {
                        pItem->mUnknown30 = 8;
                        pItem->mUnknown100 = 0;
                        pItem->mUnknown20 &= ~2;
                    }
                }
            }
            break;
        case 4:
            team = ScrmGetDefenseTeam();
            for (j = 0; j <= 10; j++) {
                p = PlyrGet((unsigned char)team, j);
                if (p != 0 && (unsigned int)(p->mUnknown2914 - 10) <= 2) {
                    for (i = 0; i <= 4; i++) {
                        pItem = PlyrStarGetPulse(i);
                        if (pItem->mUnknown100 == p) {
                            pItem->mUnknown30 = 8;
                            pItem->mUnknown100 = 0;
                            pItem->mUnknown20 &= ~2;
                        }
                    }
                }
            }
            break;
        case 6:
            team = ScrmGetDefenseTeam();
            for (j = 0; j <= 10; j++) {
                p = PlyrGet((unsigned char)team, j);
                if (p != 0 && (unsigned int)(p->mUnknown2914 - 13) <= 2) {
                    for (i = 0; i <= 4; i++) {
                        pItem = PlyrStarGetPulse(i);
                        if (pItem->mUnknown100 == p) {
                            pItem->mUnknown30 = 8;
                            pItem->mUnknown100 = 0;
                            pItem->mUnknown20 &= ~2;
                        }
                    }
                }
            }
            break;
        case 7:
            PlyrRouteShowHighlighted(1, team, pEvent->mIndex);
            break;
        case 8:
            PlyrRouteShow(0, team, pEvent->mIndex);
            break;
        case 9:
            PlyrRouteShowTeam(pEvent->mIndex, team);
            break;
        case 10:
            done = 1;
            break;
        }
    }
    return done;
}

extern "C" void PracticeStateInit(void)
{
    void *pHandle = SyncStateRegister(0, (void **)&_Practice_pState, sizeof(PracticeState_t), 0, 0x70726163);
    PracticeState_t *p = (PracticeState_t *)SyncStateGetData(pHandle);

    p->mUnknown17C = GameInfoGetModeType();
    if (p->mUnknown17C == 1) {
        p->mUnknown182 = 1;
    } else {
        p->mUnknown182 = 0;
    }
    if (p->mUnknown182) {
        Ball_t *pBall;
        Vector_80039F5C pos;
        int angles[3];

        p->mUnknown180 = GameInfoGet(2);
        p->mUnknown181[0] = p->mUnknown180 == 0;
        GameInfoClearFlagBSPG();
        GameInfoClearFlagPNPG();
        p->mUnknown183 = 0;
        p->mUnknown184 = 1;
        switch (GameInfoGetFlagYTPG()) {
        case 0:
            p->mUnknown20 = 1;
            p->mUnknown185 = 0;
            break;
        case 1:
            p->mUnknown20 = 1;
            p->mUnknown185 = 1;
            break;
        case 2:
            p->mUnknown20 = 0;
            p->mUnknown185 = 0;
            break;
        }
        p->mUnknown18.mX = 0.0f;
        p->mUnknown18.mY = 15.0f;
        p->mUnknown14 = 0;
        p->mpUnknown0 = 0;
        p->mpUnknown4 = 0;
        p->mpUnknown8 = 0;
        p->mpUnknownC = 0;
        pBall = BallGetCurrent();
        BallReleaseStill(pBall, 6, 0);
        pos.mX = p->mUnknown18.mX;
        pos.mY = p->mUnknown18.mY;
        pos.mZ = 0.3f;
        angles[0] = 0;
        angles[1] = 0xFFC00000;
        angles[2] = 0xFFC00000;
        BallRestAtAngles(pBall, angles);
    }
    SyncStateCommit(pHandle);
}

extern "C" void PracticeStateShutdown(void)
{
}

extern "C" void PracticeApplyDefenseOff(void)
{
    if (_Practice_pState->mUnknown182 && _Practice_pState->mUnknown185) {
        PracticeRemoveDefense();
    }
}

extern "C" void PracticeApplyOptions(void)
{
    if (_Practice_pState->mUnknown182) {
        CamGameGetCamera(0);
        PracticeStartHook();
        if (GameInfoGetFlagBSPG() == 1) {
            PracticeSetMenuRequest(1);
            GameInfoClearFlagBSPG();
        }
        if (GameInfoGetFlagPNPG() == 1) {
            PracticeRequestReset(1);
            GameInfoClearFlagPNPG();
        }
        switch (GameInfoGetFlagYTPG()) {
        case 0:
            PracticeSetDown(1);
            PracticeSetDefenseOff(0);
            break;
        case 1:
            PracticeSetDown(1);
            PracticeSetDefenseOff(1);
            break;
        case 2:
            PracticeSetDown(0);
            break;
        }
        PracticeRefreshHook();
    }
}

extern "C" void PracticeResetPlay(void)
{
    if (_Practice_pState->mUnknown182) {
        ScrmSetBallSpot(PracticeGetSpot());
        ScrmSetOffenseTeam(_Practice_pState->mUnknown180);
        ScrmSetDown(_Practice_pState->mUnknown20);
        PenaltyCallSetAllowFlag(0);
        PracticeRefreshHook();
        if (_Practice_pState->mUnknown185) {
            PracticeRemoveDefense();
            PracticeSetDown(1);
        }
    }
}

extern "C" void PracticeRefreshHook(void)
{
}

extern "C" int PracticeIsActive(void)
{
    PracticeState_t *p = _Practice_pState;
    int result = 0;

    if (p != 0 && p->mUnknown182) {
        result = 1;
    }
    return result;
}

extern "C" int PracticeGetModeType(void)
{
    return _Practice_pState->mUnknown17C;
}

extern "C" void PracticeEndHook(void)
{
}

extern "C" void PracticeSavePlays(void)
{
    _Practice_pState->mpUnknown0 = PlayBookGetFormation(ScrmGetOffenseTeam());
    _Practice_pState->mpUnknown4 = PlayBookGetFormation(ScrmGetDefenseTeam());
    _Practice_pState->mpUnknown8 = PlayBookGetPlay(ScrmGetOffenseTeam());
    _Practice_pState->mpUnknownC = PlayBookGetPlay(ScrmGetDefenseTeam());
    _Practice_pState->mUnknown14 = 1;
    _Practice_pState->mUnknown10 = 0;
    _Practice_pState->mUnknown184 = 0;
}

extern "C" FieldPoint_t PracticeGetSpot(void)
{
    if (_Practice_pState->mUnknown20 == 0) {
        _Practice_pState->mUnknown18.mX = 0.0f;
        _Practice_pState->mUnknown18.mY = -20.0f;
    }
    return _Practice_pState->mUnknown18;
}

extern "C" void PracticeSetSpot(float x, float y)
{
    if (_Practice_pState->mUnknown20 != 0) {
        _Practice_pState->mUnknown18.mX = x;
        _Practice_pState->mUnknown18.mY = y;
    }
}

extern "C" void PracticeSetMenuRequest(int value)
{
    if (PracticeCanOpenMenu() != 0) {
        _Practice_pState->mUnknown183 = value;
        if (value != 0) {
            GamePlaySetMode(8, 0.0f);
        }
    } else {
        _Practice_pState->mUnknown183 = 0;
    }
}

extern "C" int PracticeGetMenuRequest(void)
{
    return _Practice_pState->mUnknown183;
}

extern "C" int PracticeCanOpenMenu(void)
{
    int result;

    switch (GamePlayGetMode()) {
    case 3:
    case 5:
    case 8:
        result = 0;
        break;
    default:
        if (PracticeGetDown() != 0) {
            result = 1;
        } else {
            result = 0;
        }
        break;
    }
    return result;
}

extern "C" void PracticeRequestReset(int value)
{
    if (PracticeCanReset() != 0 && value != 0) {
        _Practice_pState->mUnknown184 = value;
        PlyrCtrlReleaseAll();
        GameEventClear();
        ScrmEndPlay();
        _Practice_pState->mUnknown184 = value;
        _Practice_pState->mUnknown14 = 0;
    } else {
        _Practice_pState->mUnknown184 = 0;
    }
}

extern "C" int PracticeIsResetPending(void)
{
    return _Practice_pState->mUnknown184;
}

extern "C" int PracticeCanReset(void)
{
    int result;

    switch (GamePlayGetMode()) {
    case 5:
    case 8:
        result = 0;
        break;
    default:
        result = 1;
        break;
    }
    return result;
}

extern "C" void PracticeCountPlay(void)
{
    if (PracticeIsActive()) {
        _Practice_pState->mUnknown10++;
    }
}

extern "C" void PracticeSetDefenseOff(int value)
{
    if (_Practice_pState->mUnknown185 != value) {
        if (value != 0) {
            PracticeRemoveDefense();
        } else {
            PracticeRestoreDefense();
        }
        _Practice_pState->mUnknown185 = value;
        PracticeSetDown(1);
        PracticeRequestReset(1);
    }
}

extern "C" int PracticeIsDefenseOff(void)
{
    return _Practice_pState->mUnknown185;
}

extern "C" void PracticeSetDown(int value)
{
    if (_Practice_pState->mUnknown20 != value) {
        if (value == 0) {
            PracticeRestoreDefense();
            _Practice_pState->mUnknown185 = value;
        }
        _Practice_pState->mUnknown20 = value;
        ScrmSetDown(value);
        _Practice_pState->mUnknown184 = 1;
        _Practice_pState->mUnknown14 = 0;
        PlyrCtrlReleaseAll();
        GameEventClear();
        ScrmEndPlay();
        _Practice_pState->mUnknown184 = 1;
    }
}

extern "C" int PracticeGetDown(void)
{
    return _Practice_pState->mUnknown20;
}

extern "C" void PracticeOnPlayEnd(void)
{
    PracticeCountPlay();
}

extern "C" void PracticeResetField(void)
{
    Vector_80039F5C pos;
    int angles[3];
    FieldPoint_t point;
    Ball_t *pBall;

    if (ScrmGetPlayTurnovers() == 1 || ScrmGetPlayTurnovers() == 3) {
        ScrmChangePossession(1);
        ScrmSetPlayTurnovers(0);
    }
    ReplayHandleCommand(gpReplay, 3, 0);
    if (BallGetCurrentHolder() != 0) {
        BallReleaseStill(BallGetCurrent(), 5, 0);
    }
    ScrmSetBallSpot(PracticeGetSpot());
    if (PracticeGetDown() != 0) {
        pBall = BallGetCurrent();
        BallReleaseStill(pBall, 6, 0);
        point = ScrmGetBallSpot();
        pos.mX = point.mX;
        pos.mY = point.mY;
        pos.mZ = 0.3f;
        BallSetPosition(pBall, &pos);
        angles[0] = 0;
        angles[1] = 0xFFC00000;
        angles[2] = 0xFFC00000;
        BallRestAtAngles(pBall, angles);
        BallSetSpinMode(pBall, 0);
        BallPrimeKickUp(pBall);
        CamGameSetModeAll(1);
    }
    CamGameSelectCamera(0);
    CamGameSetFocusAll(1, BallGetCurrentIndex());
    AssignEngageSysReset();
    ScoringLogReset();
    DriveLogEndDrive();
    PlayBookRestoreSelection(0);
    PlayBookRestoreSelection(1);
    for (int team = 0; team <= 1; team++) {
        PlayBookFormation_t *pTeam = PlayBookGetFormation((unsigned char)team);
        int count = ScrmGetTeamPlayerCount((unsigned char)team);

        for (int i = 0; i < count; i++) {
            Object_80039F5C *p = PlyrGet((unsigned char)team, (unsigned short)i);
            unsigned char a;
            unsigned char b;

            PlaySetGetEntryRoles(pTeam, (unsigned char)i, &a, &b);
            p->mUnknown2914 = a;
            PlyrRestoreRatings((PlyrRatings_t *)p->mRatings, (const PlyrRatings_t *)p->mUnknown3020);
            PlyrAdjustRatings(p->mRatings, (unsigned char)team, (unsigned char)i, &p->mUnknown2900);
        }
        GamebreakerBoostRatings((unsigned char)team);
    }
}

extern "C" void PracticeShutdownHook(void)
{
}

extern "C" int PracticeIsVoiceBusy(void)
{
    return SndgChannelIsStreamBusy(4);
}

extern "C" void PracticeStartVoiceEvents(void)
{
    int i;

    for (i = 0; i <= 4; i++) {
        Object_801618D8 *p = PlyrStarGetPulse(i);

        p->mUnknown100 = 0;
        p->mUnknown20 &= ~2;
    }
    PlyrStarSetShown(0, 1);
    _Practice_pState->mpUnknown178 = _Practice_apVoiceEvents[_Practice_pState->mUnknownC0];
    _Practice_pState->mUnknownE0 = 0;
}

extern "C" void PracticeUpdateVoice(void)
{
    if (_Practice_pState->mUnknownE0 == 0) {
        _Practice_pState->mUnknownE0 = PracticeUpdateVoiceEvents();
    }
}

extern "C" void PracticeEndVoiceEvents(void)
{
    int i;

    for (i = 0; i <= 4; i++) {
        Object_801618D8 *p = PlyrStarGetPulse(i);

        p->mUnknown100 = 0;
        p->mUnknown20 &= ~2;
    }
    PlyrStarSetShown(0, 0);
    PlyrRouteShowTeam(0, ScrmGetOffenseTeam());
}

extern "C" int PracticeIsLessonVoiceBusy(void)
{
    return SndgChannelIsStreamBusy(4);
}

extern "C" int PracticeGetLessonValue(void)
{
    return _Practice_pState->mUnknownE4[_Practice_pState->mUnknownC0];
}
