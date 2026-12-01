// GameBreak.cpp: game start setup (clock, huddles, ball spot), the break between
// periods and the sideline neighbour check.


extern "C" void PlyrCheckSidelineNeighbor(Object_80039F5C *p)
{
    float distance;

    if (PracticeIsActive() == 0) {
        switch (GamePlayGetMode()) {
        case 4:
            if (PlyrLineUpIsKickoff(0) != 0) {
                break;
            }
        case 3:
            if (fabsf(p->mMotion.mPos.mX) > ScrmGetSidelineX() - 1.0f) {
                SortListEntry_t *pFound = SortListFindClosest(p, &distance, 0x200000, 5.0f, 1.0f);
                // FAKEMATCH: dead increment of the unused result keeps the test (dead cmpwi) and 1.0f live across the call (f30), as in the target.
                if (pFound != 0 && distance < 1.0f) pFound++;
            }
            break;
        }
    }
}

extern "C" void GameStartSetupClock(void)
{
    int resume = 0;
    unsigned int pnig = 60;
    unsigned int mitg;
    unsigned int rtqg;

    // FAKEMATCH: a dead conditional store (its compare constant is arbitrary; any value matches) keeps the resume test alive
    // until RTL, so the never-taken queries still take &pnig; the ELQG query writing into &pnig is part of the same fake
    if (GameModeTypeGet() == 13) {
        resume = 0;
    }
    


    if (resume) {
        TDbCompilePerformOp(0, "select 'PNIG' into \x82 from 'FNIG'\n", &pnig);
        TDbCompilePerformOp(0, "select 'ELQG' into \x82 from 'FNIG'\n", &pnig);
    }
    TDbCompilePerformOp(0, "select 'MITG' into \x82 from 'FNIG'\n", &mitg);
    TDbCompilePerformOp(0, "select 'RTQG' into \x82 from 'FNIG'\n", &rtqg);
    GameClockSetTimer(1, mitg);
    GameClockSetPeriod(rtqg);
    if (pnig <= 120) {
        ClockRuleSetTwoMinuteFlags();
    }
    if (mitg <= 120 && (GameClockGetPeriod() == 4 || GameClockGetPeriod() == 2)) {
        ClockRuleSetTwoMinuteFlag();
    }
    PlyrLineUpClearFlag();
    ScrmTeamPlaceInHuddle(ScrmGetOffenseTeam());
    ScrmTeamPlaceInHuddle(ScrmGetDefenseTeam());
    BallPlaceAtSpot();
    PostPlaySetReplayAllowed(gPostPlayPhase);
    if (_GameBreak_bFullReset == 0) {
        GameClockStartTimer(2, 0);
    }
    if (_GameBreak_bFullReset != 0) {
        TDbCompilePerformOp(0, "delete from 'MAGI'\n");
        GameEventFlagsShutdown();
        GameEventFlagsInit();
        InGameStateClearActive();
        InGameStateReset();
        PauseClearSavedFlags();
        PlyrStarSetShown(0, 0);
    }
    if (ScreenTransCanCapture(0x23000) != 0) {
        ScreenTransStart(1, 20, 0x808080, 0);
    }
    CamGameSelectCamera(0);
    CamGameSetFocusAll(1, BallGetCurrentIndex());
}

extern "C" void GameBreakUpdate(float value)
{
    if (_GameBreak_bPauseRequested != 0) {
        _GameBreak_bPauseRequested = 0;
        InGamePause();
    } else {
        while (BannerIsActive(7) != 0) {
            BannerClear(7);
        }
        GamePlaySetMode(5, value);
    }
}

extern "C" void GameBreakExit(void)
{
    CamGamePushCurrentCamera();
    AssignClearAllMsg62();
    ScrmQuarterEnd();
    _GameBreak_bFullReset = 0;
}
