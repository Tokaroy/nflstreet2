// PreSnapPhase.cpp: the pre-snap phase: lining up, look mode, audibles and the
// cadence before the snap.


extern "C" void PlyrTeamClearFlag10(int team)
{
    unsigned char i;
    unsigned int count = ScrmGetTeamPlayerCount(team);

    for (i = 0; i < count; i++) {
        PlyrGet(team, i)->mFlags &= ~0x10;
    }
}

extern "C" void PreSnapResetHumanControls(void)
{
    unsigned char team;

    for (team = 0; team <= 1; team++) {
        if (PlyrCtrlGetTeamPad(team) != 255) {
            PreSnapExitLookMode(PlyrCtrlGetTeamPad(team), team);
            PlyrRouteShowTeam(0, team);
        }
    }
}

extern "C" int PreSnapStartPassIconView(int team)
{
    GameCamera_t *pCamera = CamGameGetCamera(5);

    if (_PreSnap_pState->mUnknown44 != -1) {
        return 0;
    }
    if (CamMainGetMode(pCamera) == 5) {
        return 0;
    }
    _PreSnap_pState->mUnknown44 = CamMainGetMode(pCamera);
    CamMainStop(pCamera);
    CamGameSetModeAll(5);
    if (team == ScrmGetOffenseTeam()) {
        PassIconsShow(0);
    } else {
        PassIconsShow(1);
    }
    return 1;
}

extern "C" void PreSnapBeginStickView(int team, int force)
{
    int other = team ^ 1;

    _PreSnap_pState->mSlots[team].mStick.mUnknownA = 1;
    _PreSnap_pState->mSlots[team].mStick.mUnknownB = 0;
    _PreSnap_pState->mSlots[team].mUnknown18 = 0;
    _PreSnap_pState->mSlots[team].mUnknown19 = 0;
    if (_PreSnap_pState->mSlots[other].mStick.mUnknown9 == 1) {
        if (force != 0) {
            _PreSnap_pState->mSlots[team].mStick.mUnknown9 = 1;
            _PreSnap_pState->mSlots[other].mStick.mUnknown9 = 0;
        }
    } else if (_PreSnap_pState->mSlots[team].mStick.mUnknown9 == 0) {
        _PreSnap_pState->mSlots[team].mStick.mUnknown9 = PreSnapStartPassIconView(team);
    }
}

extern "C" void PreSnapEndPassIconView(void)
{
    if (_PreSnap_pState->mUnknown44 != -1) {
        CamGameSetModeAll(_PreSnap_pState->mUnknown44);
        _PreSnap_pState->mUnknown44 = -1;
    }
    PassIconsHide();
    _PreSnap_pState->mUnknownC0 = 20;
}

extern "C" void PreSnapEndStickView(int team)
{
    if (_PreSnap_pState->mSlots[team].mStick.mUnknownA != 0) {
        int other = team ^ 1;

        _PreSnap_pState->mSlots[team].mStick.mUnknown9 = 0;
        _PreSnap_pState->mSlots[team].mStick.mUnknownA = 0;
        if (_PreSnap_pState->mSlots[other].mStick.mUnknownA != 0) {
            _PreSnap_pState->mSlots[other].mStick.mUnknown9 = 1;
            PassIconsHide();
            if (other == ScrmGetOffenseTeam()) {
                PassIconsShow(0);
            } else {
                PassIconsShow(1);
            }
        } else {
            PreSnapEndPassIconView();
        }
    }
}

extern "C" int PreSnapHandleStick(PreSnapStick_t *pStick, int team)
{
    GameCamera_t *pCamera = CamGameGetCamera(5);
    int result = 0;
    float value;

    if (Vec2Magnitude(pStick) == 0.0f) {
        if (pStick->mUnknown9 == 1) {
            CamMainMsg(pCamera, 10, 0);
        }
    } else {
        result = 1;
        if (pStick->mUnknown9 == 1) {
            CamMainMsg(pCamera, 10, 0);
            value = pStick->mX;
            if (value != 0.0f) {
                if (value < 0.0f) {
                    value = -value;
                    CamMainMsg(pCamera, 9, (int)&value);
                } else {
                    CamMainMsg(pCamera, 8, (int)&value);
                }
            }
            value = pStick->mY;
            if (value != 0.0f) {
                CamMainMsg(pCamera, 7, (int)&value);
            } else {
                result = 0;
            }
        } else if (GameModeTypeIsSpecial() != 0 && _PreSnap_pState->mSlots[team].mUnknown0 == 4 &&
                   pStick->mY == 0.0f) {
            result = 0;
        }
    }
    if (pStick->mUnknown8 == 0) {
        PlyrRouteShowTeam(0, team);
    } else {
        PlyrRouteShowTeam(1, team);
        result = 1;
    }
    return result;
}

extern "C" void PreSnapUpdateSlot(int index, int kind)
{
    CamGameGetCamera(5);
    if (kind == 5) {
        if (_PreSnap_pState->mSlots[index].mUnknown8 < 0) {
            _PreSnap_pState->mSlots[index].mUnknown0 = _PreSnap_pState->mSlots[index].mUnknown4;
        }
        _PreSnap_pState->mSlots[index].mUnknown8--;
    } else if (_PreSnap_pState->mSlots[index].mStick.mUnknownA != 0 &&
               PreSnapHandleStick(&_PreSnap_pState->mSlots[index].mStick, index) == 0 && kind == 4) {
        PreSnapExitLookMode(PlyrCtrlGetTeamPad(index), index);
    }
}

extern "C" void PreSnapUpdateCpuCamera(void)
{
    if (PlyrCtrlGetTeamPad(0) == 255 && PlyrCtrlGetTeamPad(1) == 255) {
        if (ScrmGetDown() == 0 && _PreSnap_pState->mUnknown9C != -1) {
            if (AnimPlaybackUpdate(_PreSnap_pState->mUnknown9C) == 0) {
                AnimPlaybackStop(_PreSnap_pState->mUnknown9C);
                _PreSnap_pState->mUnknown9C = -1;
            }
        } else if (CamGameGetCurrentSlot() != 0) {
            GameCamera_t *pCamera = CamGameGetCamera(5);
            int current = pCamera->mUnknownA0;
            int id = PreSnapGetCameraMode();

            if (current != id) {
                CamGameSetModeAll(id);
            }
            CamGameSelectCamera(0);
            CamMainWarpToDest(pCamera);
        }
    }
}

extern "C" void PreSnapLineUpDefense(void)
{
    int team = ScrmGetDefenseTeam();

    CamShotRequestStop();
    PlyrCtrlClearActionFlags();
    PlayAlignTeam(PlayBookGetFormation(team), team, gPlayAlignNormSet);
    ScrmTeamSendLineUp(team);
    PlayAlignPostStartDelays(ScrmGetOffenseTeam());
    PlayAlignPostStartDelays(team);
}

extern "C" void PreSnapLineUpOnce(void)
{
    if (_PreSnap_pState->mUnknownC5 == 0) {
        if (_PreSnap_pState->mUnknownC4 == 0) {
            _PreSnap_pState->mUnknownC4 = 1;
            PreSnapLineUpDefense();
        }
    }
}

extern "C" void PreSnapRunCpuScript(int team)
{
    if (PracticeIsActive() == 0 && PlyrCtrlGetTeamPad(team) == 255) {
        if (team == ScrmGetDefenseTeam()) {
            PlayCallScriptRunDefense(2);
        } else {
            PlayCallScriptRunOffense(2);
        }
    }
}

extern "C" void PreSnapCheckAutoMotion(void)
{
    short count = gPreSnapPhase->GetPickTime();
    if (count != 0 && _PreSnap_pState->mUnknownC5 != 0) {
        if ((short)GameClockGetTimerValue(0) <= (short)gPreSnapPhase->GetPickTime()) {
            gPreSnapPhase->SetPickTime(0);
            PlayPickWeightedPlayer();
        }
    }
}

extern "C" void PreSnapUpdateCadence(void)
{
    if (_PreSnap_pState->mUnknownC5 != 0 && ScrmOffenseIsSet() != 0) {
        if (--_PreSnap_pState->mUnknownA0 <= 0) {
            AudmonEventPost(0x76, 0);
            _PreSnap_pState->mUnknownA0 = SyncRandGetRange(0, 120) + 60;
            if (SyncRandGetRange(0, 100) <= 24) {
                _PreSnap_pState->mUnknown98++;
            }
        }
    }
}

extern "C" void PreSnapHandleButton(int index, unsigned int msg, float value)
{
    int twoPlayer = MiniGameGetType() == 2;
    PlyrInfo_t *pObject = PlyrCtrlGetPadPlayer(index);
    int valid = pObject != 0 ? pObject->mUnknown8 != 255 : 0;
    int team;
    int other;
    int side;
    int involved;
    PreSnapState_t *pBlock;
    PlyrInfo_t *p;

    team = ScrmGetOffenseTeam();
    other = ScrmGetDefenseTeam();
    if (index == 255) {
        side = other;
        if (PlyrCtrlGetTeamPad(team) == 255) {
            side = team;
        }
        involved = 1;
    } else {
        involved = 0;
        side = PlyrCtrlGetPadTeam(index);
        if (PlyrCtrlGetTeamPad(team) == index || PlyrCtrlGetTeamPad(other) == index) {
            involved = 1;
        }
    }
    pBlock = _PreSnap_pState;
    switch (msg) {
    case 0x59: {
        int ok = 0;

        if (involved && side == team && pBlock->mUnknownC5 != 0) {
            if (PreSnapIsAudibleCalled() != 0) {
                ok = 1;
            } else {
                ok = ScrmCanSnap();
            }
        }
        if (ok && PlayMotionIsActive() != 0) {
            int ref = PlayMotionGetSelectedRef();
            PlyrInfo_t *pCarrier = PlyrRefGetPlayer(&ref);

            if (!(__builtin_fabsf(pCarrier->mMotion.mPos.mX + ScrmGetBallSpot().mX) >= 4.0f)) {
                ok = 0;
            }
        }
        if (ok == 1) {
            ScrmStartPlay();
        } else {
            PreSnapLineUpOnce();
        }
        break;
    }
    case 0x5A:
        if (ScrmAllowsAudibles() != 0 && ReplayIsShowing(gpReplay) == 0 && PracticeIsActive() == 0 &&
            GamebreakerSceneIsQueued() == 0 && involved && (side != other || !twoPlayer)) {
            _PreSnap_pState->mSlots[side].mUnknown0 = 1;
            ConSetChannelInfo(index, 3, gPreSnapAudibleConEntries);
            HudShowEvent31(side);
        }
        break;
    case 0x5B:
        if (involved && GamebreakerIsActive(side) == 0 && GamebreakerIsEarned(side) != 0) {
            int blocked = 0;

            if (TutorialIsActive() != 0) {
                blocked = SpchIGIsNarratorIdle() == 0;
            }
            if (!blocked) {
                GamebreakerActivate(side);
                _PreSnap_pState->mUnknownB0 = side;
                PreSnapResetHumanControls();
                _PreSnap_bPlayButtonPressed = 0;
            }
        }
        break;
    case 6:
        if (other == PlyrCtrlGetPadTeam(index)) {
            p = PlyrCtrlGetPadPlayer(index);
            PlyrCtrlCycle((unsigned char)(p->mId >> 8), (unsigned char)(p->mId >> 16), p->mUnknown8, 0);
        } else if (!involved) {
            p = PlyrCtrlGetPadPlayer(index);
            PlyrCtrlCycle((unsigned char)(p->mId >> 8), (unsigned char)(p->mId >> 16), p->mUnknown8, 0);
        }
        break;
    case 9:
        if (other == PlyrCtrlGetPadTeam(index) || !involved) {
            p = PlyrCtrlGetPadPlayer(index);
            PlyrCtrlCycle((unsigned char)(p->mId >> 8), (unsigned char)(p->mId >> 16), p->mUnknown8, 1);
        }
        break;
    case 0x64:
        if (team == side && involved && pBlock->mUnknownC5 != 0) {
            if (PlayMotionGetSelectedRef() == 0) {
                PlayMotionBegin();
            }
            if (value < 0.0f) {
                PlayMotionSendLeft();
            } else {
                PlayMotionSendRight();
            }
        }
        break;
    case 0x61:
        if (team == side && (involved || (twoPlayer && valid)) && pBlock->mUnknownC5 != 0) {
            if (PlayMotionGetSelectedRef() == 0) {
                PlayMotionBegin();
            }
            PlayMotionSendLeft();
        }
        break;
    case 0x62:
        if (team == side && (involved || (twoPlayer && valid)) && pBlock->mUnknownC5 != 0) {
            if (PlayMotionGetSelectedRef() == 0) {
                PlayMotionBegin();
            }
            PlayMotionSendRight();
        }
        break;
    // FAKEMATCH: the ignored message 0x5C joins the ignored 0x60/0x63; its tree node gives the target's 0x5A/0x5B compares
    case 0x5C:
    case 0x60:
    case 0x63:
        break;
    case 0x84:
    case 0x85:
        if (ReplayIsShowing(gpReplay) == 0 && involved == 1 && !twoPlayer && value != 0.0f &&
            _PreSnap_pState->mUnknownC0 <= 0) {
            PreSnapEnterLookMode(index, side);
            PreSnapHandleLookButton(side, index, msg, value);
        }
        break;
    }
}

extern "C" void PreSnapHandlePlayButton(int index, unsigned int msg, float value)
{
    int team = PlyrCtrlGetPadTeam(index);
    int home = ScrmGetOffenseTeam();
    int away = ScrmGetDefenseTeam();
    int owner = PlyrCtrlGetTeamPad(team);
    int practice = MiniGameGetType() == 2;
    unsigned int action;
    int done;

    if (owner != index) {
        return;
    }
    action = 0xFF;
    done = 0;
    switch (msg) {
    case 0x65:
        action = 0;
        break;
    case 0x66:
        action = 1;
        break;
    case 0x67:
        if (!practice) {
            action = 2;
        }
        break;
    case 0x68:
        if (!practice) {
            action = 3;
        }
        break;
    case 0x6A:
        if (!practice) {
            action = 0xFE;
        }
        break;
    case 0x69:
        if (team == home && HotRtFindReceiver() != 0) {
            action = 0xFD;
        } else if (team == away) {
            action = 0xFC;
        }
        break;
    case 0x5B:
        if (GamebreakerIsEarned(team) != 0) {
            int blocked = 0;

            if (TutorialIsActive() != 0) {
                blocked = SpchIGIsNarratorIdle() == 0;
            }
            if (!blocked) {
                done = 1;
                GamebreakerActivate(team);
                _PreSnap_pState->mUnknownB0 = team;
                PreSnapResetHumanControls();
            }
        }
        break;
    }
    if (action != 0xFF) {
        unsigned char t;

        _PreSnap_bPlayButtonPressed = 1;
        PlyrSnapperSetStore(PlyrCtrlGetPadPlayer(index), 0, 0);
        if (action == 0xFE) {
            PlayBookRestoreSelection(team);
            if (_PreSnap_pState->mUnknownC7 != 0) {
                _PreSnap_pState->mUnknownC7 = 0;
                HotRouteClearOffenseCmd31();
            }
        } else if (action == 0xFD) {
            if (_PreSnap_pState->mUnknownC7 != 0) {
                _PreSnap_pState->mUnknownC7 = 0;
                HotRouteClearOffenseCmd31();
            } else {
                _PreSnap_pState->mUnknownC7 = 1;
                HotRtAssignReceiver(1);
            }
        } else if (action == 0xFC) {
            if (ScrmAllowsPrediction() != 0) {
                _PreSnap_pState->mSlots[team].mUnknown0 = 3;
                ConSetChannelInfo(index, 3, gPreSnapPredictConEntries);
                HudHideEvent31(team);
                HudShowEvent3D(team);
                _PreSnap_bPlayButtonPressed = 0;
            }
            return;
        } else {
            PlyrInfo_t *p;

            if (team != away) {
                p = PlyrFindByRole(team, 0, 0);
                if (p != 0) {
                    AudmonEventPostArgs(0x74, &p->mMotion.mPos, home, 0, 0);
                }
            } else {
                p = PlyrGet(team, SyncRandGetRange(1, PlyrMgrGetPerTeam()));
                if (p != 0) {
                    AudmonEventPostArgs(0x74, &p->mMotion.mPos, home, 0, 0);
                }
            }
            PlayBookSelectAudible(team, action);
        }
        if (team == away) {
            AssignCoverReset();
        }
        PlayRealignTeam(team);
        if (team == home) {
            PlayMotionReset();
            if (action != 0xFD) {
                HotRtClearTeam(team);
            }
            AssignPlayInfoInitSpot();
        }
        PlyrRouteShowTeam(0, team);
        DefPredScoreGuess();
        AudmonEventPost(0x18, 0);
        for (t = 0; t <= 1; t++) {
            PlayBookFormation_t *pTeam = PlayBookGetFormation(t);
            unsigned int count = ScrmGetTeamPlayerCount(t);
            unsigned char i;

            for (i = 0; i < count; i++) {
                PlyrInfo_t *pPlayer = PlyrGet(t, i);
                unsigned char a;
                unsigned char b;

                PlaySetGetEntryRoles(pTeam, i, &a, &b);
                pPlayer->mUnknown2914 = a;
                PlyrRestoreRatings((PlyrRatings_t *)pPlayer->mRatings, (PlyrRatings_t *)pPlayer->mUnknown3020);
                PlyrAdjustRatings(pPlayer->mRatings, t, i, &pPlayer->mUnknown2900);
            }
            GamebreakerBoostRatings(t);
        }
        done = 1;
    }
    if (done) {
        _PreSnap_pState->mSlots[team].mUnknown0 = 2;
        ConSetChannelInfo(index, 3, gPreSnapConEntries);
        HudHideEvent31(team);
        if (team == away) {
            _PreSnap_pState->mUnknownAC = InGameGetFrameCount();
            _PreSnap_pState->mUnknownAB = 1;
        }
    }
}

extern "C" void PreSnapHandleSwitchButton(int a, int kind, float value)
{
    int team = ScrmGetOffenseTeam();
    int other = ScrmGetDefenseTeam();
    int skip;

    if (a == 255) {
        skip = 1;
    } else {
        int found = 0;

        if (PlyrCtrlGetTeamPad(team) == a || PlyrCtrlGetTeamPad(other) == a) {
            found = 1;
        }
        skip = found;
    }
    if (skip == 0) {
        PlyrInfo_t *p;

        switch (kind) {
        case 6:
            p = PlyrCtrlGetPadPlayer(a);
            PlyrCtrlCycle((unsigned char)(p->mId >> 8), (unsigned char)(p->mId >> 16), p->mUnknown8, 0);
            break;
        case 9:
            p = PlyrCtrlGetPadPlayer(a);
            PlyrCtrlCycle((unsigned char)(p->mId >> 8), (unsigned char)(p->mId >> 16), p->mUnknown8, 1);
            break;
        }
    }
}

extern "C" void PreSnapHandleInput(int a, unsigned int msg, float value)
{
    int team;

    if (MiniGameGetType() == 0) {
        return;
    }
    team = PlyrCtrlGetPadTeam(a);
    if (VptManagerIsMarketCamOn() && msg == 14 && value == 1.0f) {
        VptManagerSetPassIcons(VptManagerGetPassIcons() == 0);
        PassIconObjSetEnabled(VptManagerGetPassIcons() == 0);
        if (VptManagerGetPassIcons()) {
            HudShowAlert("MarketCam-Pass Icons On");
        } else {
            HudShowAlert("MarketCam-Pass Icons Off");
        }
    }
    if (GamebreakerIsCutscenePlaying()) {
        if (a != 255) {
            PreSnapHandleSkipButton(a, msg);
        }
        return;
    }
    if (GamebreakerSceneIsQueued()) {
        return;
    }
    if (__builtin_fabsf(value) > 0.9999999f) {
        if (team != 255) {
            if (PracticeIsActive()) {
                switch (msg) {
                case 94:
                    if (!ReplayIsShowing(gpReplay)) {
                        PracticeRequestReset(1);
                    }
                    break;
                case 93:
                    if (!ReplayIsShowing(gpReplay) && PracticeGetDown()) {
                        PracticeSetMenuRequest(1);
                    }
                    break;
                }
            }
            switch (_PreSnap_pState->mSlots[team].mUnknown0) {
            case 4:
                PreSnapHandleLookButton(team, a, msg, value);
                break;
            case 0:
                PreSnapHandleButton(a, msg, value);
                break;
            case 1:
                PreSnapHandlePlayButton(a, msg, value);
                _PreSnap_afMenuTimer[team] = 15.0f;
                break;
            case 3:
                PreSnapHandlePredictButton(a, msg, value);
                break;
            case 2:
                PreSnapHandleSwitchButton(a, msg, value);
                break;
            }
        } else if (PracticeGetModeType() == 1 && msg == 89) {
            PreSnapLineUpOnce();
        }
    } else if (_PreSnap_pState->mSlots[team].mUnknown0 == 4) {
        PreSnapHandleLookButton(team, a, msg, value);
    }
}

extern "C" void PreSnapUpdateCpuOffense(PreSnapPhase *p)
{
    if (PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) == 255) {
        if (p->CanSnap() != 0) {
            ScrmStartPlay();
        } else {
            PreSnapCheckAutoMotion();
            PreSnapUpdateCadence();
        }
    }
}

extern "C" void PreSnapUpdateHook(void)
{
}

extern "C" void PreSnapUpdateCpu(PreSnapPhase *p)
{
    PreSnapUpdateCpuOffense(p);
    PreSnapUpdateHook();
}

int PreSnapPhase::CanSnap()
{
    int result = 0;

    if (_PreSnap_pState->mUnknownC5 != 0 && ScrmCanSnap() != 0) {
        result = 1;
    }
    return result;
}

extern "C" void PreSnapEnterLookMode(int a, int index)
{
    int state = _PreSnap_pState->mSlots[index].mUnknown0;
    // FAKEMATCH: a flag that is always 1 (as a stripped debug switch would be); set before the calls, it is
    // rematerialised as li r0,1 for the target's compare before the second team's prompt
    int hide = 1;

    if (state == 4) {
        return;
    }
    if (state != 5) {
        _PreSnap_pState->mSlots[index].mUnknown4 = state;
    }
    _PreSnap_pState->mSlots[index].mUnknown0 = 4;
    _PreSnap_pState->mSlots[index].mUnknown8 = 30;
    ConSetChannelInfo(a, 3, gPreSnapLookConEntries);
    if (GamebreakerIsEarned(0) && !GamebreakerIsActive(0)) {
        HudHidePressPrompt(0);
    }
    if (GamebreakerIsEarned(1) && !GamebreakerIsActive(1) && hide == 1) {
        HudHidePressPrompt(1);
    }
    PreSnapBeginStickView(index, 0);
}

extern "C" void PreSnapShowTeamPassIcons(int team)
{
    if (team == ScrmGetOffenseTeam()) {
        PassIconsHide();
        PassIconsShow(0);
    }
    if (team == ScrmGetDefenseTeam() && PassIconsAreShown() == 0) {
        PassIconsShow(1);
    }
}

extern "C" void PreSnapHandleLookButton(int index, int a, unsigned int msg, float value)
{
    if (PlyrCtrlGetTeamPad(index) == a) {
        switch (msg) {
        case 134:
            break;
        case 132:
            PreSnapShowTeamPassIcons(index);
            _PreSnap_pState->mSlots[index].mUnknown10 = value;
            break;
        case 133:
            PreSnapShowTeamPassIcons(index);
            _PreSnap_pState->mSlots[index].mUnknown10 = value;
            _PreSnap_pState->mSlots[index].mUnknown14 = value == 1.0f && _PreSnap_pState->mSlots[index].mUnknown0 == 4;
            break;
        case 53:
            if (_PreSnap_pState->mSlots[index].mUnknown18 == 0 && _PreSnap_pState->mSlots[index].mUnknown19 == 0
                && index == ScrmGetOffenseTeam()) {
                _PreSnap_pState->mSlots[index].mUnknownC = -value;
                _PreSnap_pState->mSlots[index].mUnknown15[2] = value != 0.0f;
            }
            break;
        case 54:
            if (_PreSnap_pState->mSlots[index].mUnknown15[2] == 0 && _PreSnap_pState->mSlots[index].mUnknown19 == 0
                && index == ScrmGetOffenseTeam()) {
                _PreSnap_pState->mSlots[index].mUnknownC = value;
                _PreSnap_pState->mSlots[index].mUnknown18 = value != 0.0f;
            }
            break;
        case 16:
            if (_PreSnap_pState->mSlots[index].mUnknown15[2] == 0 && _PreSnap_pState->mSlots[index].mUnknown18 == 0
                && index == ScrmGetOffenseTeam()) {
                _PreSnap_pState->mSlots[index].mUnknownC = value;
                _PreSnap_pState->mSlots[index].mUnknown19 = value != 0.0f;
            }
            break;
        default:
            if (_PreSnap_pState->mSlots[index].mUnknown0 == 4 && index == ScrmGetDefenseTeam() && PassIconsAreShown() == 0) {
                PassIconsShow(1);
            }
            break;
        }
    } else {
        PlyrInfo_t *p;

        switch (msg) {
        case 6:
            if (value == 1.0f) {
                p = PlyrCtrlGetPadPlayer(a);
                PlyrCtrlCycle((unsigned char)(p->mId >> 8), (unsigned char)(p->mId >> 16), p->mUnknown8, 0);
            }
            break;
        case 9:
            if (value == 1.0f) {
                p = PlyrCtrlGetPadPlayer(a);
                PlyrCtrlCycle((unsigned char)(p->mId >> 8), (unsigned char)(p->mId >> 16), p->mUnknown8, 1);
            }
            break;
        }
    }
}

extern "C" void PreSnapExitLookMode(int a, int index)
{
    _PreSnap_pState->mSlots[index].mUnknown0 = 5;
    _PreSnap_pState->mSlots[index].mUnknown8 = 0;
    if (TutorialIsActive() == 0) {
        if (GamebreakerIsEarned(0) && !GamebreakerIsActive(0)) {
            HudShowPressPrompt(0);
        }
        if (GamebreakerIsEarned(1) && !GamebreakerIsActive(1)) {
            HudShowPressPrompt(1);
        }
    } else if (gPreSnapPhase->AllowsPressPrompts()) {
        if (GamebreakerIsEarned(0) && !GamebreakerIsActive(0)) {
            HudShowPressPrompt(0);
        }
        if (GamebreakerIsEarned(1) && !GamebreakerIsActive(1)) {
            HudShowPressPrompt(1);
        }
    }
    ConSetChannelInfo(a, 3, gPreSnapConEntries);
    PreSnapEndStickView(index);
}

extern "C" void PreSnapUpdateLesson(unsigned char index)
{
    switch (_PreSnap_pState->mUnknownBC) {
    case 0:
        if (_PreSnap_pState->mSlots[index].mUnknown8-- <= 0) {
            _PreSnap_pState->mUnknownBC = 1;
        }
        break;
    case 1:
        if (SpchIGAreChannelsIdle() != 0) {
            PracticeShutdownHook();
            _PreSnap_pState->mUnknownBC = 2;
        }
        break;
    case 2:
        if (PracticeIsVoiceBusy() == 0) {
            _PreSnap_pState->mUnknownBC = 3;
        }
        break;
    case 3:
        if (SpchIGAreChannelsIdle() != 0) {
            PracticeStartVoiceEvents();
            _PreSnap_pState->mUnknownBC = 4;
        }
        break;
    case 4:
        PracticeUpdateVoice();
        if (PracticeIsLessonVoiceBusy() == 0) {
            _PreSnap_pState->mUnknownBC = 5;
        }
        break;
    case 5: {
        unsigned int i;

        for (i = 0; i <= 2; i++) {
            SpchIGPurgeChannel(i);
        }
        PracticeEndVoiceEvents();
        CamMainMsg(CamGameGetCamera(5), 10, 0);
        CamGameSetModeAll(_PreSnap_pState->mUnknown44);
        _PreSnap_pState->mUnknownBC = 6;
        _PreSnap_pState->mSlots[index].mUnknown8 = 30;
        if (ScrmOffenseAllPlaced() == 0) {
            int team = ScrmGetOffenseTeam();

            PlayAlignTeam(PlayBookGetFormation(team), team, gPlayAlignNormSet);
            ScrmTeamSendLineUp(team);
            PreSnapLineUpOnce();
        }
        break;
    }
    case 6:
        if (_PreSnap_pState->mSlots[index].mUnknown8-- <= 0) {
            ConSetChannelInfo(PlyrCtrlGetTeamPad(index), 3, gPreSnapConEntries);
            _PreSnap_pState->mSlots[index].mUnknown0 = _PreSnap_pState->mSlots[index].mUnknown4;
            _PreSnap_pState->mUnknownC6 = 1;
            PlyrStarSetShown(1, 1);
            if (PracticeGetLessonValue() == 0) {
                short value;

                PlyrCtrlSetPadTeam(PlyrCtrlGetTeamPad(index), 255);
                GameClockStartTimer(0, 10);
                value = GameClockGetTimerValue(0) - 2;
                gPreSnapPhase->SetPickTime(value);
                value = GameClockGetTimerValue(0) - 4;
                gPreSnapPhase->SetSnapTime(value);
            }
        }
        break;
    }
}

extern "C" void PreSnapUpdateLessonWait(int index)
{
    int state = _PreSnap_pState->mUnknownBC;

    switch (state) {
    case 0:
        if (_PreSnap_pState->mSlots[index].mUnknown8 > 0) {
            _PreSnap_pState->mSlots[index].mUnknown8--;
        } else if (SpchIGAreChannelsIdle() != 0) {
            _PreSnap_pState->mUnknownBC = 1;
            _PreSnap_pState->mSlots[index].mUnknown8 = 30;
        }
        break;
    case 1:
        if (_PreSnap_pState->mSlots[index].mUnknown8 > 0) {
            _PreSnap_pState->mSlots[index].mUnknown8--;
        } else if (SpchIGAreChannelsIdle() != 0) {
            PlyrStarSetShown(1, 1);
            _PreSnap_pState->mUnknownC6 = state;
            _PreSnap_pState->mSlots[index].mUnknown0 = _PreSnap_pState->mSlots[index].mUnknown4;
        }
        break;
    }
}

extern "C" void PreSnapInitPickTime(void)
{
    short value = 0;
    int mode = _PreSnap_pState->mUnknown40;

    if (GameClockIsTimerRunning(1) == 0) {
        mode = 0;
    }
    if (AssignIsPlayType21() != 0 || AssignIsPlayType16() != 0 || PlayMotionPlayHasCounts() == 0) {
        // FAKEMATCH: redundant zero store (value is already 0); it lengthens the life of value so mode takes r31 as in the target
        value = 0;
    } else {
        switch (mode) {
        case 0:
            if (PracticeIsActive() != 0) {
                value = GameClockGetTimerValue(0) - 3;
            } else {
                value = GameClockGetTimerValue(0) - 4;
                value -= SyncRandGetRange(0, 4);
            }
            break;
        case 1:
            value = GameClockGetTimerValue(0) - 6;
            value -= SyncRandGetRange(0, 8);
            break;
        // FAKEMATCH: empty case label; it makes the dispatch tree pivot on 1 as the target does
        case 2:
            break;
        }
        if (value <= 4) {
            value = 0;
        } else if (value > 39) {
            value = 39;
        }
    }
    gPreSnapPhase->SetPickTime(value);
}

extern "C" void PreSnapPickSnapCount(void)
{
    short value = 0;
    short base = gPreSnapPhase->GetPickTime();

    if (base != 0) {
        value = base - 2;
        if (PracticeIsActive() == 0) {
            value -= SyncRandGetRange(0, 8);
        }
        if (value <= 2) {
            value = SyncRandGetRange(0, 2) + 3;
        }
    } else {
        int mode = _PreSnap_pState->mUnknown40;

        if (GameClockIsTimerRunning(1) == 0) {
            mode = 0;
        }
        if (ScrmGetDown() == 0) {
            value = 39;
        } else {
            switch (mode) {
            case 0:
                if (PracticeIsActive() != 0) {
                    value = GameClockGetTimerValue(0) - 1;
                    value -= SyncRandGetRange(0, 4);
                } else {
                    value = GameClockGetTimerValue(0) - 6;
                    value -= SyncRandGetRange(0, 8);
                }
                break;
            case 2:
                value = GameClockGetTimerValue(0);
                break;
            case 1:
                value = SyncRandGetRange(0, 3) + 3;
                break;
            }
        }
    }
    if (value <= 2) {
        value = SyncRandGetRange(0, 3) + 3;
    } else if (value > 39) {
        value = 39;
    }
    gPreSnapPhase->SetSnapTime(value);
}

void PreSnapPhase::ReleaseHeldBalls()
{
    int count = BallsGetCount();
    int i;

    for (i = 0; i < count; i++) {
        Ball_t *pBall = BallGet(i);
        PlyrInfo_t *p = BallGetHolder(pBall);

        if (p != 0 && p->mIdBytes[3] == 1) {
            BallReleaseStill(pBall, 5, 0);
        }
    }
}

void PreSnapPhase::SetupCamera()
{
    CamGameSetModeAll(1);
    if (PlyrCtrlGetTeamPad(0) == 255 && PlyrCtrlGetTeamPad(1) == 255 && ScreenTransCanCapture(0x23000) != 0) {
        ScreenTransStart(1, 20, 0x808080, 0);
    }
    if (CamGameGetCurrentSlot() != 3) {
        CamGameSelectCamera(0);
        CamMainWarpToDest(CamGameGetCamera(5));
    }
}

extern "C" void PlyrTeamClearBodyFlag400(int team)
{
    int i;
    int count = ScrmGetTeamPlayerCount((unsigned char)team);

    for (i = 0; i < count; i++) {
        PlyrGet((unsigned char)team, i)->mpUnknown4->mUnknown20 &= ~0x400;
    }
}

extern "C" int _PreSnapCompare(void *p, void *q)
{
    PreSnapState_t *pBlock = (PreSnapState_t *)p;
    PreSnapState_t *pOther = (PreSnapState_t *)q;
    if (pOther == 0) {
        return 0;
    }
    return SyncStateCompareBytes(pBlock, pOther, 72) | SyncStateCompareBytes(&pBlock->mUnknown98, &pOther->mUnknown98, 48);
}

extern "C" void PreSnapStartKickoffScene(void)
{
    AnimPlaybackParams_t params;

    _PreSnap_pState->mUnknown9C = -1;
    if (PlyrCtrlGetTeamPad(0) == 255 && PlyrCtrlGetTeamPad(1) == 255) {
        int mode = ScrmGetDown();

        if (mode == 0) {
            memset(&params, 0, sizeof(params));
            params.mUnknown40 = 0xFFFF;
            params.mUnknown42 = 0xFFFF;
            params.mUnknown0 = 27;
            params.mUnknown20 = 2;
            params.mUnknown24 = mode;
            params.mUnknown28 = SyncRandGetRange(1, 11);
            _PreSnap_pState->mUnknown9C = AnimPlaybackStart(&params);
            ResSync(0);
        }
    }
}

extern "C" int PreSnapGetCameraMode(void)
{
    return 1;
}

extern "C" int PreSnapHandleSkipButton(int a, unsigned int kind)
{
    int result = 0;

    if (kind >= 51 && kind <= 54) {
        return 0;
    }
    switch (kind) {
    case 0:
    case 6:
    case 7:
    case 8:
    case 9:
    case 14:
    case 15:
    case 89:
    case 90:
    case 101:
    case 102:
    case 103:
    case 104:
    case 105:
    case 106:
    case 119:
    case 120: {
        PreSnapState_t *p = _PreSnap_pState;

        if (p->mUnknownB0 == 2 || p->mUnknownB0 == PlyrCtrlGetPadTeam(a)) {
            if (GamebreakerSceneIsQueued() == 0 || GamebreakerSceneIsStepReady() != 0) {
                _PreSnap_pState->mUnknownA8 = 1;
                result = 1;
            }
        }
        break;
    }
    }
    return result;
}

extern "C" void PreSnapResumeLookMode(int index)
{
    int team = PlyrCtrlGetTeamPad(index);

    _PreSnap_pState->mSlots[index].mUnknown1C = 1;
    PreSnapEnterLookMode(team, (unsigned char)index);
    PreSnapHandleLookButton((unsigned char)index, team, 132, 1.0f);
    PlyrRouteShowTeam(1, index);
}

extern "C" void PreSnapCancelLookMode(int index)
{
    _PreSnap_pState->mSlots[index].mUnknown1C = 0;
    PreSnapResetHumanControls();
    PlyrRouteShowTeam(0, index);
}

extern "C" int PreSnapIsSlotLooking(int index)
{
    return _PreSnap_pState->mSlots[index].mUnknown1C;
}

extern "C" void PreSnapUpdateSlots(PreSnapPhase *p, float dt)
{
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        PreSnapSlot_t *pSlot = &_PreSnap_pState->mSlots[i];

        switch (pSlot->mUnknown0) {
        case 4:
        case 5:
            PreSnapUpdateSlot((unsigned char)i, pSlot->mUnknown0);
            break;
        case 8:
            _PreSnap_afMenuTimer[i] -= dt;
            if (_PreSnap_afMenuTimer[i] <= 0.0f) {
                pSlot->mUnknown0 = 0;
            }
            break;
        case 2:
            pSlot->mUnknown0 = 0;
            break;
        case 6:
            PreSnapUpdateLesson(i);
            break;
        case 7:
            PreSnapUpdateLessonWait((unsigned char)i);
            break;
        }
    }
    if (_PreSnap_pState->mUnknownC0 > 0) {
        _PreSnap_pState->mUnknownC0--;
    }
    PreSnapUpdateCpuCamera();
}

extern "C" int PreSnapUpdateRecordTimer(void)
{
    int result = 0;

    if (_PreSnap_pState->mUnknownB8 > 30) {
        if (TutorialIsActive() == 0 && MiniGameIsEnabled() == 0 && ChallengeHasRecordFlag() != 0) {
            GameTipForceShow(3);
        }
        _PreSnap_pState->mUnknownB8 = -1;
    }
    if (GameTipIsOpen() != 0) {
        result = 1;
    }
    return result;
}

extern "C" int PreSnapUpdateSpecialPlay(PreSnapPhase *p)
{
    int result = GamebreakerIsCutscenePlaying();

    if (result != 0 && GamebreakerUpdateCutscene() == 0) {
        result = 0;
        if (GamebreakerSceneIsQueued() == 0) {
            HudPost3AOn();
        }
        ScrmAlignTeam(ScrmGetOffenseTeam());
        ScrmAlignTeam(ScrmGetDefenseTeam());
        PreSnapCloseMenus(gPreSnapPhase);
        if (PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) == 255 && GamebreakerUpdateAiTrigger(ScrmGetOffenseTeam())) {
            GamebreakerActivate(ScrmGetOffenseTeam());
        }
        if (PlyrCtrlGetTeamPad(ScrmGetDefenseTeam()) == 255 && GamebreakerUpdateAiTrigger(ScrmGetDefenseTeam())) {
            GamebreakerActivate(ScrmGetDefenseTeam());
        }
        if (GamebreakerIsEarned(0) && !GamebreakerIsActive(0)) {
            HudShowPressPrompt(0);
        }
        if (GamebreakerIsEarned(1) && !GamebreakerIsActive(1)) {
            HudShowPressPrompt(1);
        }
    }
    if (GamebreakerSceneIsQueued() != 0 && result == 0) {
        result = 1;
        if (GamebreakerSceneIsStepReady() != 0) {
            ScrmStartPlay();
        }
    }
    return result;
}

extern "C" void PreSnapTriggerCpuSpecials(PreSnapPhase *p)
{
    if (_PreSnap_pState->mUnknownB4 > 60) {
        unsigned int i;

        for (i = 0; i <= 1; i++) {
            if (PlyrCtrlGetTeamPad(i) == 255 && GamebreakerGetAiTrigger((unsigned char)i) != 0) {
                GamebreakerActivate((unsigned char)i);
            }
        }
        _PreSnap_pState->mUnknownB4 = -1;
    }
    if (ChallengeIsActive() != 0) {
        if (ChalGetCurrent()->mUnknown1C3 != 0 && GamebreakerIsActive(0) == 0) {
            GamebreakerActivate(0);
        }
        if (ChalGetCurrent()->mUnknown1C2 != 0 && GamebreakerIsActive(1) == 0) {
            GamebreakerActivate(1);
        }
    }
}

extern "C" void PreSnapSetPhase(PreSnapPhase *p)
{
    if (p == 0) {
        gPreSnapPhase = &_PreSnap_sPhase;
    } else {
        gPreSnapPhase = p;
    }
}

void PreSnapPhase::InitState()
{
    void *pHandle = SyncStateRegister(0, (void **)&_PreSnap_pState, sizeof(PreSnapState_t), 0, 0x70726570);

    SyncStateSetCallbacks(pHandle, 0, 0, 0, _PreSnapCompare);
    ((PreSnapState_t *)SyncStateGetData(pHandle))->mUnknown40 = 0;
    SyncStateCommit(pHandle);
}

void PreSnapPhase::Shutdown()
{
    PreSnapSetPhase(0);
}

void PreSnapPhase::AssignControlledPlayers()
{
    PlyrCtrlRestoreForPlay();
}

void PreSnapPhase::OnEnter(float dt)
{
    unsigned char i;

    _PreSnap_bPlayButtonPressed = 0;
    SpchIGPickTeamPlayer(0);
    SpchIGPickTeamPlayer(1);
    SpchIGResetPreSnap();
    GameSkillResetUserLevel();
    ReleaseHeldBalls();
    InGameStateSetActive(1);
    if ((GameClockGetPeriod() == 2 || GameClockGetPeriod() > 3) && GameClockGetTimerValue(1) <= 120 && GameClockGetTimerValue(1) != 0
        && InGameIsDemo() == 0) {
        GameEventFlagsSetFlag3(0);
        GameEventFlagsSetFlag4(0);
        GameEventFlagsSetFlag5(1);
    } else {
        GameEventFlagsSetFlag4(1);
    }
    if (GameEventFlagsSetFlag0(1) == 1) {
        GameEventFlagsSetFlag5(1);
    }
    PassIconsHide();
    RouteArrowSetEnabled(1);
    PassIconObjSetEnabled(1);
    ParticlesResetEvents();
    AssignClearAllMsg62();
    DefCoverPreSnapInit();
    if (MiniGameGetType() != 0 && MiniGameGetType() != 1) {
        ScrmAlignTeam(ScrmGetOffenseTeam());
        ScrmAlignTeam(ScrmGetDefenseTeam());
    }
    DefCoverSetupFormation(1);
    if (MiniGameGetType() != 0) {
        SetupCamera();
    }
    AssignEngageSysReset();
    ScrmResetPlay();
    PlayMotionReset();
    HotRtClearTeam(0);
    HotRtClearTeam(1);
    ScrmSpotReset();
    AssignControlledPlayers();
    AssignPlayInfoInitSpot();
    CallbackListAdd(PreSnapHandleInput);
    PadInputSaveHandlers(_PreSnap_pState->mUnknown48);
    ConSetChannelInfo(-1, 3, gPreSnapConEntries);
    for (i = 0; i <= 1; i++) {
        PreSnapSlot_t *pSlot = &_PreSnap_pState->mSlots[i];

        // FAKEMATCH: order of the independent slot-clear stores chosen to reproduce the target's sched2 order (+0x1C third, floats last)
        pSlot->mUnknown0 = 0;
        pSlot->mUnknown4 = 0;
        pSlot->mUnknown1C = 0;
        pSlot->mUnknown8 = 0;
        pSlot->mUnknown15[0] = 0;
        pSlot->mUnknown14 = 0;
        pSlot->mUnknown15[1] = 0;
        pSlot->mUnknown15[2] = 0;
        pSlot->mUnknown18 = 0;
        pSlot->mUnknown19 = 0;
        pSlot->mUnknownC = 0.0f;
        pSlot->mUnknown10 = 0.0f;
    }
    _PreSnap_pState->mUnknownC7 = 0;
    _PreSnap_pState->mUnknown98 = 0;
    _PreSnap_pState->mUnknownC4 = 0;
    _PreSnap_pState->mUnknownC5 = 0;
    _PreSnap_pState->mUnknownC6 = 1;
    PreSnapInitPickTime();
    _PreSnap_pState->mUnknownA0 = 120;
    _PreSnap_pState->mUnknown44 = -1;
    _PreSnap_pState->mUnknownA8 = 0;
    _PreSnap_pState->mUnknownB0 = 2;
    _PreSnap_pState->mUnknownB4 = 0;
    _PreSnap_pState->mUnknownB8 = 0;
    _PreSnap_pState->mUnknownA9 = 0;
    _PreSnap_pState->mUnknownAA = 0;
    PreSnapPickSnapCount();
    PlyrRouteShowTeam(0, 0);
    PlyrRouteShowTeam(0, 1);
    PassIconsClearReplayFlag();
    PlyrTeamClearBodyFlag400(ScrmGetOffenseTeam());
    PlyrTeamClearBodyFlag400(ScrmGetDefenseTeam());
    PreSnapRunCpuScript(ScrmGetOffenseTeam());
    PreSnapRunCpuScript(ScrmGetDefenseTeam());
    switch (MiniGameGetType()) {
    case 0:
    case 1:
        break;
    default:
        PreSnapLineUpOnce();
        break;
    }
    if (PracticeIsActive() != 0) {
        GameClockStartTimer(0, 10);
    }
    ScrmQuarterEnd();
    PreSnapStartKickoffScene();
    BallsSetVisible(1);
    EngineParamWords desc = { 0, 14 };
    ModelLodSetBudgets(&desc, 2);
    AudmonEventPost(115, 0);
    TurboAssignControllers();
    for (i = 0; i <= 1; i++) {
        if (GamebreakerIsEarned(i) && !GamebreakerIsActive(i)) {
            unsigned int j;

            for (j = 0; j <= 9; j++) {
                if (PerGetDeviceStatus(ConGetChannelInfo(j, 0)) == 2 && PlyrCtrlGetPadTeam(j) == i) {
                    RumbleStartPulse(j, _PreSnap_uRumbleOnTime, _PreSnap_uRumbleOffTime, _PreSnap_uRumbleDuration, 1);
                }
            }
            HudShowPressPrompt(i);
        }
    }
    ChallengeSendGoalList(1);
    _PreSnap_pState->mUnknownAC = 0;
    _PreSnap_pState->mUnknownAB = 0;
    ScrmClearDriveBallPlaced();
    if (MiniGameGetType() == 1) {
        for (i = 0; i <= 1; i++) {
            unsigned short k;

            for (k = 0; k <= 6; k++) {
                if (PlyrGet(i, k)->mUnknown8 != 0xFF) {
                    PlyrGet(i, k)->mMotion.mFacing = 0xC00000;
                }
            }
        }
    }
}

void PreSnapPhase::OnUpdate(float dt)
{
    if (PreSnapUpdateRecordTimer() != 0) {
        return;
    }
    SpchIGUpdatePreSnap();
    HudCycleMashPrompt();
    if (PreSnapUpdateSpecialPlay(this) == 0 && _PreSnap_pState->mUnknownB8 == -1) {
        PreSnapTriggerCpuSpecials(this);
        if (_PreSnap_pState->mUnknownC5 == 0) {
            _PreSnap_pState->mUnknownC5 = ScrmOffenseAllPlaced() != 0 && _PreSnap_pState->mUnknownC6 != 0;
            if (_PreSnap_pState->mUnknownC5 != 0) {
                AudmonEventPost(117, 0);
            }
        }
        PlayMotionUpdate();
        DefCoverRefreshStrongSide();
        PreSnapUpdateCpu(this);
        PreSnapUpdateSlots(this, dt);
    }
    if (ScrmOffenseAllPlaced() != 0) {
        EngineParamWords desc = { 0, 14 };
        ModelLodSetBudgets(&desc, 2);
    }
    if (_PreSnap_pState->mUnknownB8 != -1) {
        _PreSnap_pState->mUnknownB8++;
    }
    if (_PreSnap_pState->mUnknownB4 != -1) {
        _PreSnap_pState->mUnknownB4++;
    }
    if (_PreSnap_pState->mUnknownA9 > 0 && --_PreSnap_pState->mUnknownA9 == 0) {
        PlyrTeamClearFlag10(ScrmGetOffenseTeam());
    }
    if (_PreSnap_pState->mUnknownAA > 0 && --_PreSnap_pState->mUnknownAA == 0) {
        PlyrTeamClearFlag10(ScrmGetDefenseTeam());
    }
}

void PreSnapPhase::OnExit(float dt)
{
    SpchIGEndPreSnap();
    _PreSnap_pState->mUnknown40 = 0;
    BallsResetScales();
    InGameStateSetActive(0);
    ChallengeSendGoalList(0);
    GamebreakerEndCutscene();
    AnmsQueueFlush();
    if ((GameClockGetPeriod() != 2 && GameClockGetPeriod() <= 3) || GameClockGetTimerValue(1) > 120 || GameClockGetTimerValue(1) == 0) {
        GameEventFlagsSetFlag0(0);
    }
    CallbackListRemove(PreSnapHandleInput);
    PadInputRestoreHandlers(_PreSnap_pState->mUnknown48);
    PadInputResetSlot(-1);
    PlayMotionReset();
    PreSnapEndStickView(0);
    PreSnapEndStickView(1);
    PlyrRouteShowTeam(0, 0);
    PlyrRouteShowTeam(0, 1);
    BannerClear(1);
    BannerClear(2);
    HotRtCancel(0);
    HotRtCancel(1);
    HudHideEvent3D(0);
    HudHideEvent3D(1);
    PassIconsHide();
    PassIconsClearReplayFlag();
    ParticleTrailSetEnabled(1);
    PlyrTeamClearFlag10(ScrmGetOffenseTeam());
    PlyrTeamClearFlag10(ScrmGetDefenseTeam());
    _PreSnap_pState->mUnknownC5 = 0;
    EngineParamWords desc = { 0, 14 };
    ModelLodSetBudgets(&desc, 2);
}

int PreSnapPhase::GetPickTime()
{
    return _PreSnap_pState->mUnknownA4;
}

void PreSnapPhase::SetPickTime(short value)
{
    _PreSnap_pState->mUnknownA4 = value;
}

int PreSnapPhase::GetSnapTime()
{
    return _PreSnap_pState->mUnknownA6;
}

void PreSnapPhase::SetSnapTime(short value)
{
    _PreSnap_pState->mUnknownA6 = value;
}

void PreSnapPhase::SetTempo(int value)
{
    _PreSnap_pState->mUnknown40 = value;
    if (GamePlayGetMode() == 2) {
        PreSnapPickSnapCount();
    }
}

void PreSnapPhase::UnusedHook()
{
}

extern "C" void PreSnapCloseMenus(void *p)
{
    if (GamePlayGetMode() == 2) {
        int i;

        for (i = 0; i <= 1; i++) {
            switch (_PreSnap_pState->mSlots[i].mUnknown0) {
            case 0:
                break;
            case 4:
                PreSnapHandleLookButton((unsigned char)i, PlyrCtrlGetTeamPad(i), 133, 0.0f);
                PreSnapExitLookMode(PlyrCtrlGetTeamPad(i), (unsigned char)i);
                PlyrRouteShowTeam(0, i);
                break;
            case 1:
                _PreSnap_pState->mSlots[i].mUnknown0 = 0;
                HudHideEvent31((unsigned char)i);
                break;
            case 3:
                _PreSnap_pState->mSlots[i].mUnknown0 = 0;
                HudHideEvent3D((unsigned char)i);
                break;
            }
        }
        ConSetChannelInfo(-1, 3, gPreSnapConEntries);
    }
}

int PreSnapPhase::GetTempo()
{
    return _PreSnap_pState->mUnknown40;
}

int PreSnapPhase::IsSlotInLookMode(int index)
{
    return _PreSnap_pState->mSlots[index].mUnknown0 == 4;
}

int PreSnapPhase::IsSlotLocked(int index)
{
    return _PreSnap_pState->mSlots[index].mUnknown0 == 8;
}

int PreSnapPhase::IsSkipRequested()
{
    return _PreSnap_pState->mUnknownA8;
}

extern "C" int PreSnapIsReady(void)
{
    int result = 0;

    if (_PreSnap_pState != 0 && _PreSnap_pState->mUnknownC5 != 0) {
        result = 1;
    }
    return result;
}

extern "C" void PreSnapHandlePredictButton(int a, unsigned int kind, float value)
{
    int handled = 0;
    int team = PlyrCtrlGetPadTeam(a);

    if (PlyrCtrlGetTeamPad(team) == a) {
        switch (kind) {
        case 107:
        case 108:
            DefPredSetGuess(0);
            handled = 1;
            break;
        case 109:
            DefPredSetGuess(1);
            handled = 1;
            break;
        case 110:
            DefPredSetGuess(2);
            handled = 1;
            break;
        case 111:
        case 112:
            DefPredSetGuess(3);
            handled = 1;
            break;
        case 91:
            if (GamebreakerIsEarned(team)) {
                handled = 1;
                GamebreakerActivate(team);
                _PreSnap_pState->mUnknownB0 = team;
                PreSnapResetHumanControls();
            }
            break;
        default:
            handled = 0;
            break;
        }
    }
    if (handled) {
        DefPredScoreGuess();
        DefPredRefreshRatings();
        AudmonEventPost(24, 0);
        HudHideEvent3D(team);
        if (kind == 108) {
            _PreSnap_pState->mSlots[team].mUnknown0 = 1;
            ConSetChannelInfo(a, 3, gPreSnapAudibleConEntries);
            HudShowEvent31(team);
        } else {
            _PreSnap_pState->mSlots[team].mUnknown0 = 2;
            ConSetChannelInfo(a, 3, gPreSnapConEntries);
            _PreSnap_pState->mUnknownAC = InGameGetFrameCount();
            _PreSnap_pState->mUnknownAB = 1;
        }
    }
}

extern "C" int PreSnapIsPredictCooling(void)
{
    if (_PreSnap_pState->mUnknownAB != 0) {
        if (InGameGetFrameCount() >= _PreSnap_pState->mUnknownAC + 15) {
            _PreSnap_pState->mUnknownAC = 0;
            _PreSnap_pState->mUnknownAB = 0;
            return 0;
        }
        return 1;
    }
    return 0;
}

extern "C" unsigned char PreSnapIsAudibleCalled(void)
{
    return _PreSnap_bPlayButtonPressed;
}
