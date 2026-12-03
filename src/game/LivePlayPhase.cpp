// LivePlayPhase.cpp: the live-play game phase (the play in progress).


extern "C" void LivePlayPhaseSetActive(LivePlayPhase *pObject)
{
    if (pObject == 0) {
        _LivePlay_pPhase = &_LivePlay_sPhase;
    } else {
        _LivePlay_pPhase = pObject;
    }
}

void LivePlayPhase::InitState()
{
    void *handle = SyncStateRegister(0, (void **)&_LivePlay_pPadHandlers, 80, 0, 0x64706C79);

    SyncStateGetData(handle);
    SyncStateCommit(handle);
}

void LivePlayPhase::Shutdown()
{
    LivePlayPhaseSetActive(0);
}

void LivePlayPhase::OnEnter(float dt)
{
    if (!ScrmGetDown()) {
        DriveLogEndDrive();
    }
    PlyrCtrlClearActionFlags();
    TimedSlotsUpdate();
    RumbleEnable(1);
    PlyrLineUpClearFlag();
    CatchLoadAnimsForPlayType(PlayBookGetPlay(ScrmGetOffenseTeam())->mUnknown14);
    PadInputSaveHandlers(_LivePlay_pPadHandlers);
    ConSetChannelInfo(-1, 3, gLivePlayConEntries);
    SndgSpchClearPlayFlags(127);
    SpchIGSetWallTacklePlayer(0);
    SpchIGSetReceiverOpenPlayer(0);
    SpchIGSetStylingPlayer(0);
    SpchIGSetTackler(0);
    SpchIGSetPassTarget(0);
    SpchIGSetPassCatcher(0);
    SpchIGSetBallCarrier(0);
    SpchIGSetTurnoverPlayer(0);
    SpchIGSetScorer(0);
    SpchIGSetMissedCatchPlayer(0);
    SpchIGSetStruggleCarrier(0);
    SpchIGSetStruggleTackler(0);
    SpchIGSetDownedCarrier(0);
    PlayResultClearEventBits();
}

void LivePlayPhase::OnUpdate(float dt)
{
    if(GamebreakerSceneIsQueued()) {
        if(!GamebreakerSceneIsRunning())GamebreakerSceneStart();
        else if(!GamebreakerSceneUpdate())GamebreakerSceneEnd(0);
    } else {
        HudCycleMashPrompt();
        CatchToggleParity();
        AssignPursueTick((unsigned int)dt);
        AssignCoverTickReassign();
        AssignCoverTickSortSlots();
        DefCoverUpdate();
        HandoffCamUpdate();
        SndgEventUpdateDelayed();
        BallGetCurrentHolder();
        ScrmUpdateBallCarrier();
    }
    PlyrRouteShowTeam(0,0);
    PlyrRouteShowTeam(0,1);
}

void LivePlayPhase::OnExit()
{
    PassIconsHide();
    PadInputRestoreHandlers(_LivePlay_pPadHandlers);
    PadInputResetSlot(-1);
    HandoffCamReset();
}
