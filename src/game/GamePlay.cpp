// GamePlay.cpp: the per-frame game update, its mode table and the freeze timer.


extern "C" void GamePlayUpdateFreeze(float dt)
{
    GamePlayState_t *p = _GamePlay_pState;

    if (p != 0) {
        if (p->mUnknownC <= 0.0f) {
            ReplayHandleCommand(gpReplay, 5, 0);
            p->mUnknown8 = 0;
            PauseUnblock();
        } else {
            p->mUnknownC -= dt;
        }
        p->mUnknownC = p->mUnknownC < 0.0f ? 0.0f : p->mUnknownC;
    }
}

extern "C" void GamePlayUpdateControllers(float dt)
{
    unsigned int count = 10;
    unsigned int i;

    TimedSlotsUpdate();
    ConUpdateChannel(-1);
    for (i = 0; i < count; i++) {
        int handle = ConGetChannelInfo(i, 0);

        if (handle != -1 && PerGetDeviceStatus(handle) == 2) {
            ConProcessChannel(i);
        }
    }
    VptManagerRestoreCamera();
    PracticeApplyDefenseOff();
}

extern "C" void GamePlayUpdateSimulation(float dt)
{
    unsigned char active = 1;

    if (GamePlayGetMode() == 7) {
        active = GameEndAllowsSimulation(gGameEndPhase);
    }
    if (AnmsIsOverlayBusy() == 0 && active) {
        GamePlayTickObjects(dt);
        GamePlayRunBrains(dt);
        GamePlayUpdateMotion(dt);
        GamePlayUpdateCollision(dt);
        GamePlayUpdateModels(dt);
        FieldUpdateEffects(dt);
        ScrmUpdate(dt);
        CamGameProcess();
        PenaltyCheckAllPlayers();
    }
}

extern "C" void GamePlayTickObjects(float dt)
{
    SortListSortAll();
    BigObjInstTickAll();
    TurboReset();
    PlyrMgrUpdate();
    TurboUpdateHook();
    if (PracticeIsActive() == 0) {
        AnmsQueueUpdate();
    }
    BallsProcessMotion(dt);
}

extern "C" void GamePlayUpdateMotion(float dt)
{
    BigObjInstSyncAll();
    PlyrMgrUpdateMotion(dt);
    PlyrMgrUpdateSkeletons(dt);
    BallsProcessStates(dt);
}

extern "C" void GamePlayUpdateCollision(float dt)
{
    int mode = GamePlayGetMode();

    if (mode != 5 && mode != 1 && mode != 6 && mode != 7) {
        CollideSetUpdate(PlyrMgrGetCollideSet());
        CollideSetUpdate(StatcollGetSet());
        PlyrMgrTestCollisions();
    }
    PhysUpdate(dt);
    BallsProcessCollision(dt);
}

extern "C" void GamePlayRunBrains(float dt)
{
    BigObjInstSimulateAll(dt);
    PlyrMgrRunBrains(dt);
    PlyrMgrUpdatePoses(dt);
    AnimCacheUpdate();
}

extern "C" void GamePlayUpdateModels(float dt)
{
    PlyrMgrUpdateModels();
    BallsSyncModels(dt);
}

/* Enter, update and exit handlers of each game mode, indexed by mode (GamePlayInit). */
static const GamePlayMode_t _GamePlay_aModeHandlers[11] = {
    {0, 0, 0},
    {(void (*)(float))_PreGamePhaseEnter, (void (*)(float))_PreGamePhaseUpdate, (void (*)(float))_PreGamePhaseExit},
    {(void (*)(float))_PreSnapPhaseEnter, (void (*)(float))_PreSnapPhaseUpdate, (void (*)(float))_PreSnapPhaseExit},
    {(void (*)(float))_LivePlayPhaseEnter, (void (*)(float))_LivePlayPhaseUpdate, (void (*)(float))_LivePlayPhaseExit},
    {(void (*)(float))_PostPlayPhaseEnter, (void (*)(float))_PostPlayPhaseUpdate, (void (*)(float))_PostPlayPhaseExit},
    {(void (*)(float))_PlayCallPhaseEnter, (void (*)(float))_PlayCallPhaseUpdate, (void (*)(float))_PlayCallPhaseExit},
    {(void (*)(float))_QuarterEndPhaseEnter, (void (*)(float))_QuarterEndPhaseUpdate, (void (*)(float))_QuarterEndPhaseExit},
    {(void (*)(float))_GamePhase7Enter, (void (*)(float))_GamePhase7Update, (void (*)(float))_GamePhase7Exit},
    {(void (*)(float))PracticeSpotEditEnter, (void (*)(float))PracticeSpotEditUpdate, (void (*)(float))PracticeSpotEditExit},
    {(void (*)(float))OvertimeEnter, (void (*)(float))OvertimeUpdate, (void (*)(float))OvertimeExit},
    {(void (*)(float))GameStartSetupClock, (void (*)(float))GameBreakUpdate, (void (*)(float))GameBreakExit},
};

extern "C" void GamePlayInit(float dt)
{
    void *pHandle = SyncStateRegister(0, (void **)&_GamePlay_pState, sizeof(GamePlayState_t), 0, 0x67706C79);
    GamePlayState_t *pBlock = (GamePlayState_t *)SyncStateGetData(pHandle);
    void (*pEnter)(float);

    pBlock->mUnknown0 = 0;
    pBlock->mUnknown8 = 0;
    pEnter = _GamePlay_aModeHandlers[pBlock->mUnknown0].mpEnter;
    if (pEnter != 0) {
        pEnter(dt);
    }
    SyncStateCommit(pHandle);
    gPreGamePhase->InitState();
    gPreSnapPhase->InitState();
    _LivePlay_pPhase->InitState();
    gPostPlayPhase->InitState();
    _PlayCall_pPhase->InitState();
    gQuarterEndPhase->InitState();
    gGameEndPhase->InitState();
    OvertimeInit();
    PlyrTurnAnimInit();
}

extern "C" void GamePlayShutdown(void)
{
    if (_GamePlay_pState != 0) {
        void (*pExit)(float) = _GamePlay_aModeHandlers[_GamePlay_pState->mUnknown0].mpExit;

        if (pExit != 0) {
            pExit(1.0f);
        }
    }
    gPreGamePhase->Shutdown();
    gPreSnapPhase->Shutdown();
    _PlayCall_pPhase->Shutdown();
    _LivePlay_pPhase->Shutdown();
    gPostPlayPhase->Shutdown();
    gGameEndPhase->Shutdown();
    ConSetChannelInfo(-1, 2, (void *)PadInputRead);
}

extern "C" void GamePlayUpdate(float dt)
{
    if (_GamePlay_pState->mUnknown8 != 0) {
        CamGameProcess();
        GamePlayUpdateFreeze(dt);
    } else {
        void (*pUpdate)(float);

        GamePlayUpdateControllers(dt);
        pUpdate = _GamePlay_aModeHandlers[_GamePlay_pState->mUnknown0].mpUpdate;
        if (pUpdate != 0) {
            pUpdate(dt);
        }
        GamePlayUpdateSimulation(dt);
    }
}

extern "C" void GamePlaySetMode(int mode, float dt)
{
    unsigned char busy = gQuarterEndPhase->IsWaiting();

    if (!busy) {
        void (*pExit)(float) = _GamePlay_aModeHandlers[_GamePlay_pState->mUnknown0].mpExit;
        void (*pEnter)(float);

        if (pExit != 0) {
            pExit(dt);
        }
        pEnter = _GamePlay_aModeHandlers[mode].mpEnter;
        _GamePlay_pState->mUnknown4 = _GamePlay_pState->mUnknown0;
        _GamePlay_pState->mUnknown0 = mode;
        if (pEnter != 0) {
            pEnter(dt);
        }
    }
}

extern "C" int GamePlayGetMode(void)
{
    return _GamePlay_pState->mUnknown0;
}

extern "C" void GamePlayStartFreeze(float value)
{
    GamePlayState_t *p = _GamePlay_pState;

    if (p != 0 && value > 0.0f) {
        p->mUnknownC = value;
        p->mUnknown8 = 1;
        PauseBlock();
        ReplayHandleCommand(gpReplay, 4, 0);
    }
}
