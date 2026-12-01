// PlayCallPhase.cpp: the huddle play-calling phase.


extern "C" void PlayCallPlaceHuddle(void)
{
    if (_PlayCall_pState->mUnknown1F == 0) {
        if (ScrmGetDown() != 0) {
            ScrmTeamPlaceInHuddle(ScrmGetOffenseTeam());
            ScrmTeamPlaceInHuddle(ScrmGetDefenseTeam());
            CamMainWarpToDest(CamGameGetCamera(5));
        }
        _PlayCall_pState->mUnknown1F = 1;
    }
}

extern "C" void PlayCallPickCpuPlays(void)
{
    int team;

    PlayBookSetLoadFlags(3);
    team = ScrmGetOffenseTeam();
    if (PracticeIsActive() == 0 && !(_PlayCall_pState->mUnknown8 & 2)) {
        PlayCallScriptRunOffense(0);
    }
    PlayBookLoadCurrentPlay((unsigned char)team);
    if (PlayBookGetFormation((unsigned char)team)->mUnknown8.mUnknownF != 0) {
        PlayAlignSwapOuterSlots(PlayBookGetPlay((unsigned char)team), 0);
    }
    team = ScrmGetDefenseTeam();
    if (PracticeIsActive() != 0) {
        if (PracticeIsDefenseOff() != 0) {
            PlayCallScriptRunDefense(0);
        }
    } else if (PlyrCtrlGetTeamPad(team) == 255 || !(_PlayCall_pState->mUnknown8 & 4)) {
        PlayCallScriptRunDefense(0);
    }
    PlayBookLoadCurrentPlay((unsigned char)team);
    PlayBookClearLoadFlags(3);
}

extern "C" int PlayCallIsDone(void)
{
    int result = 0;
    int team = ScrmGetOffenseTeam();
    int other = ScrmGetDefenseTeam();

    if (PlyrCtrlGetTeamPad(team) == 0xFF) {
        result = PlyrCtrlGetTeamPad(other) == 0xFF;
    }
    if (PracticeIsActive() != 0) {
        int idle = PracticeIsDefenseOff() == 0;
        if (PlyrCtrlGetTeamPad(team) != 0xFF && PlyrCtrlGetTeamPad(other) == 0xFF && !idle) {
            result = (_PlayCall_pState->mUnknown8 >> 1) & 1;
        } else {
            unsigned int flags = _PlayCall_pState->mUnknown8 & 6;
            result = flags == 6;
        }
    } else if (_PlayCall_pState->mUnknown8 & 2) {
        if ((_PlayCall_pState->mUnknown8 & 4) || PlyrCtrlGetTeamPad(other) == 0xFF) {
            result = 1;
        } else if (_PlayCall_pState->mUnknownC == 0 && ScrmGetDown() != 0) {
            result = 1;
        }
    } else if (PlyrCtrlGetTeamPad(team) == 0xFF && (_PlayCall_pState->mUnknown8 & 4)) {
        result = 1;
    }
    return result;
}

extern "C" void PlayCallEnterHook(void)
{
}

extern "C" void PlayCallBegin(void)
{
    PlayArtStart(1);
    ScrmGetDefenseTeam();
    ScrmGetOffenseTeam();
    ReplayHandleCommand(gpReplay, 3, 0);
    PlayCallOpenMenu();
}

extern "C" unsigned short _PlayCallGetMenuScreen(void)
{
    return 3;
}

extern "C" unsigned short _PlayCallGetMenuGroup(void)
{
    return 2;
}

extern "C" void PlayCallOpenMenu(void)
{
    if (PracticeIsActive() != 0) {
        PlayCallSetMenuByte(1);
        UISLoadScreen(gUISMainInfo, _PlayCallGetMenuScreen(), _PlayCallGetMenuGroup(), 0, 0);
        UISActivateScreen(gUISMainInfo, _PlayCallGetMenuScreen(), _PlayCallGetMenuGroup());
    } else if (PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) != 255 || PlyrCtrlGetTeamPad(ScrmGetDefenseTeam()) != 255) {
        PlayCallSetMenuByte(1);
        UISLoadScreen(gUISMainInfo, 3, 2, 0, 0);
        UISActivateScreen(gUISMainInfo, 3, 2);
    }
    _PlayCall_pState->mUnknown8 |= 1;
    PauseUnblock();
}

extern "C" void PlayCallCloseMenu(int a)
{
    _PlayCall_pState->mUnknown8 &= ~16;
    if (PracticeIsActive() != 0) {
        PlayCallCloseHook();
        PlayCallSetMenuByte(0);
        if (a != 0) {
            UISUnloadScreen(gUISMainInfo, _PlayCallGetMenuScreen(), _PlayCallGetMenuGroup(), 1);
        }
    } else {
        PlayCallLoadPlay(0, 1);
        PlayCallLoadPlay(0, 0);
        if (PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) != 255 || PlyrCtrlGetTeamPad(ScrmGetDefenseTeam()) != 255) {
            PlayCallSetMenuByte(0);
            if (a != 0) {
                UISUnloadScreen(gUISMainInfo, 3, 2, 1);
            }
        }
    }
    _PlayCall_pState->mUnknown8 = (_PlayCall_pState->mUnknown8 & ~1) | 8;
    PlayArtStop();
    PlayArtResetAll();
}

extern "C" void PlayCallUpdateHuddle(float dt)
{
    int other = ScrmGetDefenseTeam();
    int team = ScrmGetOffenseTeam();

    if (PracticeIsActive() == 0
        && (PlyrCtrlGetTeamPad(0) != 0xFF || PlyrCtrlGetTeamPad(1) != 0xFF || PracticeIsActive() != 0)) {
        if (PlyrCtrlGetTeamPad(other) == 0xFF) {
            PlayBookSetIndices(other, _PlayCall_pState->mUnknown34[0], _PlayCall_pState->mUnknown34[1],
                        _PlayCall_pState->mUnknown34[2]);
        }
        if (PlyrCtrlGetTeamPad(team) == 0xFF) {
            PlayBookSetIndices(team, _PlayCall_pState->mUnknown34[0], _PlayCall_pState->mUnknown34[1],
                        _PlayCall_pState->mUnknown34[2]);
        }
    }
    if (_PlayCall_pState->mUnknown41 == 0) {
        PlayCallPickCpuPlays();
        PlayBookLoadAudibles(0);
        PlayBookLoadAudibles(1);
        _PlayCall_pState->mUnknown41 = 1;
        PlayCallSetupOffense();
        PlayCallSetupDefense();
    }
    if (PlyrCtrlGetTeamPad(other) != 0xFF || PlyrCtrlGetTeamPad(team) != 0xFF) {
        CamGameSelectCamera(0);
        CamGameSetFocusAll(1, BallGetCurrentIndex());
        CamMainWarpToDest(CamGameGetCamera(5));
    }
    if (ScrmIsHuddleFormed() != 0) {
        GamePlaySetMode(2, dt);
    }
    GameClockStartTimer(0, 10);
    if (ScrmGetDown() == 6) {
        HudSetDown();
    }
}

extern "C" void PlayCallPickDefense(void)
{
    int team = ScrmGetDefenseTeam();

    PlayCallScriptRunDefense(0);
    PlayBookLoadCurrentPlay(team);
    _PlayCall_pState->mUnknown24 = PlayBookGetPlay(team)->mUnknown4;
}

extern "C" void PlayCallCloseHook(void)
{
}

extern "C" void PlayCallSetupOffense(void)
{
    PlayCallSetupTeam(ScrmGetOffenseTeam());
}

extern "C" void PlayCallSetupDefense(void)
{
    PlayCallSetupTeam(ScrmGetDefenseTeam());
}

extern "C" void PlayCallStartHuddleScene(void)
{
    Params_80096A58 params;
    int pick = _PlayCall_iLastHuddleScene;

    _PlayCall_pState->mUnknown14 = -1;
    memset(&params, 0, sizeof(params));
    params.mUnknown40 = 0xFFFF;
    params.mUnknown42 = 0xFFFF;
    params.mUnknown20 = 2;
    params.mUnknown0 = 27;
    params.mUnknown24 = 0;
    while (_PlayCall_iLastHuddleScene == pick) {
        pick = SyncRandGetRange(1, 11);
        params.mUnknown28 = pick;
    }
    if (SyncRandGetRange(0, 2) != 0) {
        params.mUnknown12 |= 0x100;
    } else {
        params.mUnknown12 |= 0x200;
    }
    _PlayCall_iLastHuddleScene = pick;
    params.mUnknown32 = 60.0f;
    _PlayCall_pState->mUnknown14 = AnimPlaybackStart(&params);
    ResSync(0);
    if ((PlyrCtrlGetTeamPad(0) != 0xFF || PlyrCtrlGetTeamPad(1) != 0xFF || PracticeIsActive() != 0)
        && _PlayCall_pState->mUnknown14 != -1) {
        AnimPlaybackUpdate(_PlayCall_pState->mUnknown14);
    }
}

// FAKEMATCH: never-called inline helper; only the strings are evidenced
static inline const char *_StrippedPrompts_80296BAC(int defense, int count)
{
    if (!defense)
        return "Offense pick a play!";
    if (count == 0)
        return "Defense pick a play!";
    return "Defense pick a play %d.";
}

extern "C" int PlayCallUpdateHuddleScene(void)
{
    int result = 0;

    if (_PlayCall_pState->mUnknown14 != -1) {
        result = AnimPlaybackUpdate(_PlayCall_pState->mUnknown14);
        if (result == 0) {
            AnimPlaybackStop(_PlayCall_pState->mUnknown14);
            _PlayCall_pState->mUnknown14 = -1;
        }
    }
    return result;
}

extern "C" void PlayCallSetPhase(PlayCallPhase *p)
{
    if (p == 0) {
        _PlayCall_pPhase = &_PlayCall_sPhase;
    } else {
        _PlayCall_pPhase = p;
    }
}

void PlayCallPhase::InitState()
{
    void *pHandle = SyncStateRegister(0, (void **)&_PlayCall_pState, sizeof(PlayCallState_t), 0, 0x7063616C);
    PlayCallState_t *p = (PlayCallState_t *)SyncStateGetData(pHandle);

    p->mUnknown18 = 0;
    p->mUnknown1C = 0;
    p->mUnknown1D = 0;
    p->mUnknown1E = 0xFF;
    p->mUnknown20 = 0;
    p->mUnknown24 = 0;
    p->mUnknown28 = -1;
    p->mUnknown2C = -1;
    p->mUnknown30 = 0;
    p->mUnknown40 = 1;
    p->mUnknown44 = 0;
    p->mUnknown43 = 0;
    SyncStateCommit(pHandle);
}

void PlayCallPhase::Shutdown()
{
    PlayCallSetPhase(0);
}

void PlayCallPhase::OnEnter(float dt)
{
    _PlayCall_iShownClock = -1;
    GameClockStartTimer(3, GetPlayCallTime());
    GameClockPauseTimer(3);
    if (ChallengeIsActive() != 0) {
        GameClockPauseTimer(4);
    }
    if (PlyrCtrlGetTeamPad(0) == 0xFF && PlyrCtrlGetTeamPad(1) == 0xFF && PracticeIsActive() == 0 && ScreenTransCanCapture(0x23000) != 0) {
        ScreenTransStart(1, 20, 0x808080, 0);
    }
    PauseBlock();
    if (PracticeIsActive() != 0 && PracticeGetModeType() == 1) {
        PlyrCtrlLoadPadTeams();
    }
    ScrmSetPlayFlag(21, 0);
    PassIconsHide();
    int team = ScrmGetOffenseTeam();
    int other = ScrmGetDefenseTeam();
    _PlayCall_pState->mUnknownC = 0;
    _PlayCall_pState->mUnknown8 = 0;
    _PlayCall_pState->mUnknown4 = 0;
    _PlayCall_pState->mUnknown10 = 0;
    _PlayCall_pState->mUnknown1F = 0;
    if (PracticeIsActive() == 0) {
        PlayCallSetTimer(2);
        PlayBookSetLoadFlags(3);
        PlayCallSetFormationTypes(team, other);
        PlayCallSetSelectMode(0);
        PlayCallScriptRunOffense(0);
        _PlayCall_pState->mUnknown8 |= 0x20;
        if (PlyrCtrlGetTeamPad(team) == 0xFF) {
            _PlayCall_pState->mUnknown1C = 1;
        }
        PlayBookClearLoadFlags(3);
        _PlayCall_pState->mUnknown10 = _PlayCall_pState->mUnknown30;
        if (PlyrCtrlGetTeamPad(team) == 0xFF && ScrmGetDown() != 0) {
            _PlayCall_pState->mUnknownC = 600;
        }
        if (PlyrCtrlGetTeamPad(team) == 0xFF) {
            _PlayCall_pState->mUnknown8 |= 2;
        }
        if (PlyrCtrlGetTeamPad(other) == 0xFF) {
            _PlayCall_pState->mUnknown8 |= 4;
        }
        PlayBookLoadCurrentPlay(team);
        PlayBookPlay_t *pRecord = PlayBookGetPlay(team);
        PlayBookGetFormation(team);
        _PlayCall_pState->mUnknown20 = pRecord->mUnknown4;
        _PlayCall_pState->mUnknown34[0] = PlayBookGetFormationIndex(team);
        _PlayCall_pState->mUnknown34[1] = PlayBookGetSetIndex(team);
        _PlayCall_pState->mUnknown34[2] = PlayBookGetPlayIndex(team);
        PlayCallPickDefense();
    }
    PlayCallStartHuddleScene();
    ScrmResetPlay();
    if (PracticeIsActive() == 1) {
        PlayCallSetFormationTypes(team, other);
    }
    if (ScrmGetDown() != 0) {
        _PlayCall_pState->mUnknown1D = 1;
    }
    AssignClearAllMsg62();
    ScrmTeamToHuddle(team);
    ScrmTeamToHuddle(other);
    AudmonEventPostArgs(111, 0, team, 0, 0);
    _PlayCall_pState->mUnknown40 = GameClockIsTimerRunning(1);
    _PlayCall_pState->mUnknown42 = 1;
    _PlayCall_pState->mUnknown41 = 0;
    _PlayCall_pState->mUnknown44 = 0;
    _PlayCall_pState->mUnknown8 &= ~8;
    if (ScrmGetDown() != 0) {
        _PlayCall_pState->mUnknown1D = 1;
    }
    if (PlyrCtrlGetTeamPad(team) == 0xFF) {
        PlayBookPickPage(team, (signed char)_PlayCall_pState->mUnknown34[0], (signed char)_PlayCall_pState->mUnknown34[1],
                    (signed char)_PlayCall_pState->mUnknown34[2]);
    }
    if (PlyrCtrlGetTeamPad(other) == 0xFF) {
        PlayBookPickPage(other, -1, -1, -1);
    }
    if (PlyrCtrlGetTeamPad(team) != 0xFF) {
        PlayBookPickPage(team, -1, -1, -1);
    }
    if (PlyrCtrlGetTeamPad(other) != 0xFF) {
        PlayBookPickPage(other, -1, -1, -1);
    }
    PlayCallBegin();
    PlayCallEnterHook();
    if (PracticeIsActive() == 0) {
        BallResetToSpot();
    }
    BallsSetVisible(1);
    CatchUpRefresh();
    CamGameResumeAll();
}

extern "C" void PlayCallResume(void)
{
    PauseBlock();
    ScrmSetPlayFlag(21, 0);
    PassIconsHide();
    int team = ScrmGetOffenseTeam();
    int other = ScrmGetDefenseTeam();
    if (PracticeIsActive() != 0
        || (PlyrCtrlGetTeamPad(0) == 0xFF && PlyrCtrlGetTeamPad(1) == 0xFF && PracticeIsActive() == 0)) {
        _PlayCall_pState->mUnknownC = 0;
        _PlayCall_pState->mUnknown8 = 0;
        _PlayCall_pState->mUnknown4 = 0;
        _PlayCall_pState->mUnknown10 = 0;
    }
    if (PlyrCtrlGetTeamPad(team) == 0xFF && PlyrCtrlGetTeamPad(other) == 0xFF) {
        PauseUnblock();
    } else {
        if (PlyrCtrlGetTeamPad(team) == 0xFF) {
            PlayBookPickPage(team, (signed char)_PlayCall_pState->mUnknown34[0], (signed char)_PlayCall_pState->mUnknown34[1],
                        (signed char)_PlayCall_pState->mUnknown34[2]);
        }
        if (MiniGameGetType() != 2) {
            PlayCallBegin();
        } else {
            PauseUnblock();
        }
    }
    PlayCallEnterHook();
    AudmonEventPostArgs(111, 0, team, 0, 0);
    _PlayCall_pState->mUnknown40 = GameClockIsTimerRunning(1);
    _PlayCall_pState->mUnknown42 = 1;
    _PlayCall_pState->mUnknown41 = 0;
    _PlayCall_pState->mUnknown8 &= ~8;
}

extern "C" void PlayCallRequestClockStart(void)
{
    _PlayCall_bResumeClockPending = 1;
    _PlayCall_bClockHeld = 0;
}

void PlayCallPhase::OnUpdate(float dt)
{
    if (_PlayCall_bResumeClockPending != 0 && _PlayCall_bClockHeld == 0) {
        GameClockResumeTimer(3);
        _PlayCall_bResumeClockPending = 0;
    }

    int count = GameClockGetTimerValue(3);
    if (count != _PlayCall_iShownClock && count >= 0) {
        Arg_8021D7B8 arg;
        _PlayCall_iShownClock = count;
        arg.i = count;
        UISProcessHint(gUISMainInfo, 0x80000007, 1, &arg);
        if (count <= 5) {
            AudmonEventPost(20, 0);
        }
    }
    InGamePlayCallStreamSlots();

    unsigned int limit;
    if (PlyrCtrlGetTeamPad(0) == 0xFF && PlyrCtrlGetTeamPad(1) == 0xFF && PracticeIsActive() == 0) {
        limit = 290;
        if (ScrmGetDown() == 0) {
            limit = 0;
        }
    } else {
        limit = 20;
    }
    if (_PlayCall_pState->mUnknown10 != 0) {
        _PlayCall_pState->mUnknown10 -= (int)dt;
    }
    if (PlyrCtrlGetTeamPad(0) == 0xFF && PlyrCtrlGetTeamPad(1) == 0xFF && PracticeIsActive() == 0
        && _PlayCall_pState->mUnknown41 == 0) {
        PlayCallPickCpuPlays();
        PlayBookLoadAudibles(0);
        PlayBookLoadAudibles(1);
        if (ScrmGetDown() == 0) {
            PlayCallSetupOffense();
            PlayCallSetupDefense();
        } else {
            PlayCallPlaceHuddle();
            if (PlyrCtrlGetTeamPad(0) == 0xFF && PlyrCtrlGetTeamPad(1) == 0xFF && PracticeIsActive() == 0) {
                PlayCallSetupOffense();
                PlayCallSetupDefense();
            }
        }
        _PlayCall_pState->mUnknown41 = 1;
    }
    PlayCallUpdateHuddleScene();
    if (PracticeIsActive() != 0 && (_PlayCall_pState->mUnknown8 & 6) && PracticeIsDefenseOff() != 0) {
        PlayCallRequestClose(0);
    }
    if (PlayCallIsDone() != 0) {
        _PlayCall_pState->mUnknown4 += (int)dt;
        if (_PlayCall_pState->mUnknown4 > limit) {
            _PlayCall_pState->mUnknown1F = 0;
            PlayCallRequestClose(0);
        }
    }
    if (_PlayCall_pState->mUnknown8 & 8) {
        PlayCallUpdateHuddle(dt);
    }
}

extern "C" void PlayCallSetFormationTypes(int a, int b)
{
    PlayBookSetFormationType(a, 1);
    PlayBookSetFormationType(b, 11);
}

extern "C" void PlayCallSetupTeam(int team)
{
    unsigned short values[7];
    QueryCursor cursor;
    unsigned short ids[7];
    unsigned char a;
    unsigned char b;
    int i = 0;

    SndgNullHook();
    PlayBookFormation_t *pTeam = PlayBookGetFormation(team);
    int count = ScrmGetTeamPlayerCount(team);
    for (; i < count; i++) {
        Object_80039F5C *p = PlyrGet(team, i);
        ids[i] = p->mUnknown2908;
        PlaySetGetEntryRoles(pTeam, i, &a, &b);
        p->mUnknown2914 = a;
    }
    cursor = PlyrDbOpenDepthQuery(team, values);
    PlyrDbLoadTeamRecords(cursor, team, values);
    PlyrDbCloseQuery(cursor);
    PlyrAttachTeamModelsAndTags(team);
}

void PlayCallPhase::OnExit(float dt)
{
    GameClockResumeTimer(1);
    GameClockResumeTimer(0);
    if (ChallengeIsActive() != 0) {
        GameClockResumeTimer(4);
    }
    if (_PlayCall_pState->mUnknown42 == 1) {
        PlayCallRequestClose(1);
        AudmonEventPostArgs(0x70, 0, ScrmGetOffenseTeam(), 0, 0);
    }
    PracticeSavePlays();
    PlayBookSaveSelection(0);
    PlayBookSaveSelection(1);
    _PlayCall_pState->mUnknown1C = 0;
    PlayCallSetSelectMode(0);
    _PlayCall_pState->mUnknown42 = 0;
    BannerClear(0);
    PlayCallStopHuddleScene();
}

extern "C" void PlayCallSetMenuByte(unsigned char value)
{
    PlayCallPlaceHuddle();
    _PlayCall_pState->mUnknown43 = value;
}

extern "C" void PlayCallSuspend(void)
{
    if (_PlayCall_pState->mUnknown42 == 1) {
        PauseBlock();
        if (_PlayCall_pState->mUnknown8 & 1) {
            PlayCallCloseMenu(0);
        }
        PlayArtStop();
        _PlayCall_pState->mUnknown42 = 0;
        PauseUnblock();
        AudmonEventPostArgs(0x70, 0, ScrmGetOffenseTeam(), 0, 0);
    }
}

extern "C" void PlayCallRequestClose(int a)
{
    if (_PlayCall_pState->mUnknown8 & 1) {
        _PlayCall_pState->mUnknown8 |= 16;
        PlayCallCloseMenu(a);
    }
}

extern "C" void PlayCallSetTeamPicked(int team)
{
    int own;

    ScrmGetDefenseTeam();
    own = ScrmGetOffenseTeam();
    if (team == own) {
        _PlayCall_pState->mUnknown8 |= 2;
        _PlayCall_pState->mUnknown10 = 0;
        _PlayCall_pState->mUnknownC = 600;
        GameClockPauseTimer(0);
        GameClockPauseTimer(1);
    } else {
        _PlayCall_pState->mUnknown8 |= 4;
    }
    if (team == own) {
        _PlayCall_pState->mUnknown44 = 0;
    }
}

extern "C" void PlayCallLoadPlay(int enable, int own)
{
    if (own != 0) {
        if (enable != 0) {
            _PlayCall_pState->mUnknown28 = PlayBookLoadPlayById(ScrmGetOffenseTeam(), _PlayCall_pState->mUnknown20, 1);
        } else {
            _PlayCall_pState->mUnknown28 = -1;
        }
    } else if (enable != 0) {
        if (_PlayCall_pState->mUnknown44 == 0) {
            PlayCallPickDefense();
            _PlayCall_pState->mUnknown44 = 1;
        }
        _PlayCall_pState->mUnknown2C = PlayBookLoadPlayById(ScrmGetDefenseTeam(), _PlayCall_pState->mUnknown24, 1);
    } else {
        _PlayCall_pState->mUnknown2C = -1;
    }
}

extern "C" void PlayCallSetTimer(int mode)
{
    switch (mode) {
    case 0:
        _PlayCall_pState->mUnknown30 = 120;
        break;
    case 1:
        _PlayCall_pState->mUnknown30 = 600;
        break;
    case 2:
        _PlayCall_pState->mUnknown30 = 240;
        break;
    }
    _PlayCall_pState->mUnknown30 += (4 - GameOptionsGet(0)) * 60;
    _PlayCall_pState->mUnknown30 += SyncRandGetRange(0, 4) * 60;
}

extern "C" int PlayCallGetDefaultByte(void)
{
    return 0;
}

extern "C" void PlayCallSetSelectMode(int value)
{
    _PlayCall_pState->mUnknown18 = value;
}

extern "C" void PlayCallClearDownFlag(void)
{
    _PlayCall_pState->mUnknown1D = 0;
}

extern "C" void PlayCallStopHuddleScene(void)
{
    if (_PlayCall_pState->mUnknown14 != -1) {
        AnimPlaybackStop(_PlayCall_pState->mUnknown14);
        _PlayCall_pState->mUnknown14 = -1;
        AnimPlaybackStopAll();
    }
}

extern "C" void PlayCallRestartHuddleScene(void)
{
    PlayCallStopHuddleScene();
    PlayCallStartHuddleScene();
}

int PlayCallPhase::GetPlayCallTime()
{
    return 25;
}

extern "C" void PlayCallClearTeamPicked(void)
{
    _PlayCall_pState->mUnknown8 &= ~6;
}

// FAKEMATCH: never-called inline helper; it stands in for the .data table that this unit does not compile
static inline const char *_StrippedAbilityNames_80296BF4(int index)
{
    switch (index) {
    case 0: return "O-Moves";
    case 1: return "Jumping";
    case 2: return "Run Power";
    case 3: return "Catching";
    case 4: return "Speed";
    case 5: return "Tackling";
    case 6: return "Passing";
    case 7: return "Blocking";
    case 8: return "Coverage";
    }
    return "D-Moves";
}
