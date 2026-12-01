// GameRestart.cpp: restarting a game and practice spot editing.


#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

extern "C" void GameRestart(void)
{
    unsigned char team;

    _GameRestart_bInProgress = 1;
    team = ScrmGetWinner();
    _GameRestart_bRestarted = 1;
    ClockRuleResetFlags();
    DriveLogInit();
    ScoringLogInit();
    DriveLogEndDrive();
    ScoringLogReset();
    BigObjNotifyTypes(0x100);
    DbFnigSetCshg(0);
    DbFnigSetCsag(0);
    if (GameModeTypeGet() == 6) {
        GameSetupInit();
    } else {
        ScrmResetGame(team);
    }
    ReplayStopAndClear(gpReplay);
    PlayTrackReset();
    DbMttsClearGameTables();
    StyleTrackerEndPlay();
    StyleTrackerReset();
    SndgEventSetMusicHold(0);
    if (SpchIGIsSceneLineActive()) {
        SpchIGEndSceneLine();
    }
    SpchIGResumeChannel(0);
    SpchIGResumeChannel(1);
    SpchIGResumeChannel(2);
    PlyrStarSetShown(0, 0);
    CamShotRequestStop();
    if (GamebreakerIsDisabled() == 0) {
        GamebreakerDeactivate(0);
        GamebreakerDeactivate(1);
    }
    GamebreakerResetCounts();
    if (GamePlayGetMode() == 7 || GamePlayGetMode() == 0) {
        GameClockSetPeriod(0);
    } else {
        PlayCallRequestClose(1);
        InGamePlayCallClearSaved();
        PlyrMgrResetAll();
        PlyrCtrlReleaseAll();
        GameClockSetPeriod(0);
        GamePlaySetMode(1, 0.0f);
    }
    if (GameModeTypeGet() == 8) {
        ScrmSetOffenseTeam(1);
        ScrmSetSnapOffense(1);
    }
    ClockRuleClearFlags(0x800);
    GameClockStopTimer(1);
    GameClockStopTimer(5);
    GameClockStopTimer(0);
    HudReset();
    PassIconsHide();
    PassIconsClearReplayFlag();
    SndgMusicExitMode(0);
    _GameRestart_bInProgress = 0;
}

extern "C" int GameRestartGetFlag(void)
{
    return _GameRestart_bRestarted;
}

extern "C" unsigned char GameRestartIsInProgress(void)
{
    return _GameRestart_bInProgress;
}

extern "C" void GameRestartClearFlag(void)
{
    _GameRestart_bRestarted = 0;
}

extern "C" void PracticeSpotHandleButton(int a, unsigned int b, float c)
{
    Ball_t *pBall = BallGetCurrent();
    Vector_80039F5C pos;
    FieldPoint_t delta;

    BallGetPosition(pBall, &pos);
    delta.mX = 0.0f;
    delta.mY = 0.0f;
    const float step = 0.16f;
    switch (b) {
    case 0:
    case 7:
        if (c > 0.0f) {
            PracticeSetSpot(pos.mX, pos.mY);
            ScrmEndPlay();
        }
        break;
    case 52:
        delta.mY = c * -step;
        break;
    case 53:
        delta.mX = c * -step;
        break;
    case 16:
    case 54:
        delta.mX = c * step;
        break;
    case 17:
    case 51:
        delta.mY = c * step;
        break;
    }
    if (ScrmIsFieldFlipped()) {
        delta.mX = -delta.mX;
        delta.mY = -delta.mY;
    }
    Vec2Rotate(&delta, &delta, (0x1000000 - CamGameGetCamera(0)->mHeader.mUnknown14[2]) & 0xFFFFFF);
    pos.mX += delta.mX;
    pos.mY += delta.mY;
    pos.mX = CLAMP(pos.mX, -ScrmGetSpotLimitX(), ScrmGetSpotLimitX());
    pos.mY = CLAMP(pos.mY, 0.33f - ScrmGetGoalLineY(), ScrmGetGoalLineY() - 0.33f);
    BallSetPosition(pBall, &pos);
}

extern "C" void PracticeSpotEditEnter(void)
{
    CamGameSetModeAll(1);
    CamGameSelectCamera(0);
    CamGameSetFocusAll(1, BallGetCurrentIndex());
    CallbackListAdd(PracticeSpotHandleButton);
}

extern "C" void PracticeSpotEditUpdate(void)
{
}

extern "C" void PracticeSpotEditExit(void)
{
    CallbackListRemove(PracticeSpotHandleButton);
    PracticeSetMenuRequest(0);
}

extern "C" int MathClampOffsetRange(int *p, int offset, int *pValue)
{
    int changed = 0;
    int value = *pValue - offset;

    if (value > p[1]) {
        value = p[1];
        changed = 1;
    } else if (value < p[0]) {
        value = p[0];
        changed = 1;
    }
    *pValue = value + offset;
    return changed;
}
