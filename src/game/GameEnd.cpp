// GameEnd.cpp: the end-of-game ('gend') sequence and its game phase.


extern "C" void GameEndStopScenes(void)
{
    ResSync(0);
    if (_GameEnd_pState->mUnknown8 != -1) {
        if (_GameEnd_pState->mUnknown4 > 1) {
            AnmsStopCastAnims(_GameEnd_pState->mUnknown8);
        }
        AnmsEndScene(_GameEnd_pState->mUnknown8);
        _GameEnd_pState->mUnknown8 = -1;
    }
    if (_GameEnd_pState->mUnknownC != -1) {
        AnmsEndScene(_GameEnd_pState->mUnknownC);
        _GameEnd_pState->mUnknownC = -1;
    }
    AudmonEventPostArgs(109, 0, 0, 0, 0);
    AudmonEventPostArgs(109, 0, 1, 0, 0);
}

extern "C" void GameEndSetSingleBuffer(int value)
{
    _GameEnd_bSingleBuffer = value;
    _GameEnd_uBufferIndex = 0;
}

extern "C" void GameEndHideTeams(void)
{
    unsigned short i;
    unsigned int count;

    count = ScrmGetTeamPlayerCount(0);
    for (i = 0; i < count; i++) {
        Object_80039F5C *p = PlyrGet(0, i);
        Block_80170E64 *pBlock;

        p->mMotion.mPos.mX = 55.0f;
        p->mMotion.mPos.mY = -100.0f;
        pBlock = p->mpUnknown4;
        pBlock->mUnknown4.mY = -100.0f;
        pBlock->mUnknown4.mX = 55.0f;
        pBlock->mUnknown20 &= ~1;
    }
    count = ScrmGetTeamPlayerCount(1);
    for (i = 0; i < count; i++) {
        Object_80039F5C *p = PlyrGet(1, i);
        Block_80170E64 *pBlock;

        p->mMotion.mPos.mX = 55.0f;
        p->mMotion.mPos.mY = -100.0f;
        pBlock = p->mpUnknown4;
        pBlock->mUnknown4.mY = -100.0f;
        pBlock->mUnknown4.mX = 55.0f;
        pBlock->mUnknown20 &= ~1;
    }
    PlayerObjSetDrawReady(1);
}

extern "C" void GameEndShowTeams(void)
{
    unsigned short count = 7;
    unsigned short i;
    Block_80170E64 *p;

    for (i = 0; i < count; i++) {
        p = PlyrGet(0, i)->mpUnknown4;
        p->mUnknown20 |= 1;
    }
    for (i = 0; i < count; i++) {
        p = PlyrGet(1, i)->mpUnknown4;
        p->mUnknown20 |= 1;
    }
    PlayerObjSetDrawReady(1);
}

extern "C" void GameEndLoadScene(int a, int b)
{
    char *pBuffer;
    int size;
    Params_80092E54 request;

    if (a == 9999) {
        return;
    }
    pBuffer = 0;
    size = 0;
    if (b == 1) {
        if (_GameEnd_bSingleBuffer != 0) {
            pBuffer = _GameEnd_pSceneBuffer;
            size = 0x2C000;
        } else {
            pBuffer = _GameEnd_apSceneBuffers[_GameEnd_uBufferIndex];
            size = 0x16000;
            if (++_GameEnd_uBufferIndex > 1) {
                _GameEnd_uBufferIndex = 0;
            }
        }
    }
    memset(&request, 0, sizeof(request));
    request.mUnknown0 = a;
    request.mUnknown8 = 0x24;
    request.mUnknownE0.mUnknown0 = 1;
    request.mUnknownE0.mUnknown4.mWord = 1;
    request.mUnknownE0.mUnknown8.mWord = 0;
    if (_GameEnd_pState->mUnknown16 >= 0) {
        request.mUnknown4 = 5;
    } else {
        request.mUnknown4 = 2;
    }
    _GameEnd_pState->mUnknownC = AnmsStartScene(&request, pBuffer, size);
    if (_GameEnd_pState->mUnknown16 >= 0) {
        ResSync(0);
    }
}

extern "C" void GameEndLoadNextScene(void)
{
    GameEndLoadScene(_GameEnd_pState->mpUnknown0->mEntries[_GameEnd_iSceneIndex + 1].mUnknown0,
                _GameEnd_pState->mpUnknown0->mEntries[_GameEnd_iSceneIndex + 1].mUnknown4);
}

extern "C" void GameEndPlayLoadedScene(void)
{
    if (_GameEnd_pState->mUnknown4 != 13) {
        CamGameResumeAll();
    }
    AnmsCastStartedScene(_GameEnd_pState->mUnknownC);
    _GameEnd_pState->mUnknown8 = _GameEnd_pState->mUnknownC;
    _GameEnd_pState->mUnknownC = -1;
}

extern "C" void GameEndCastScene(GameEndSlot_t *pEntries, int index)
{
    // FAKEMATCH: redundant zero initializer of the roster index; the second loop sets it again
    unsigned int i = 0;
    int winner = ScrmGetWinner();

    if (!(_GameEnd_pState->mUnknown16 & 0x80)) {
        Actor_801C009C *pActor = AnmsGetScript(pEntries[index].mUnknown0, 5);
        GameEndHideTeams();
        for (unsigned int j = 0; j < pActor->mUnknown4; j++) {
            int slot = AnmsGetPinnedTagIndex(AnimSeqncrGetPlayerPtr(pActor, j)->mUnknown0);
            Object_80039F5C *p = StoryEventsFindLineupPlayer(pEntries[index].mUnknown0, slot);

            if (p != 0) {
                p->mUnknown9[2] = 1;
                p->mpUnknown4->mUnknown20 |= 1;
                AnmsSetPinnedPlayer(slot, (int)p);
            }
        }
    } else {
        unsigned int mode = MiniGameGetType();

        if (mode <= 1) {
            int value = 0;

            switch (mode) {
            case 1:
                value = MiniGameJumpBallGetLeader(gMiniGameJumpBall);
                break;
            case 0:
                value = MiniGameCrushCarrierGetLeader(MiniGameGetCurrent());
                break;
            }
            AnmsSetPinnedPlayer(0, value);
        } else {
            if (winner == 2) {
                if (ScrmGetTeamScore(0) > ScrmGetTeamScore(1)) {
                    winner = 0;
                } else {
                    winner = ScrmGetTeamScore(1) > ScrmGetTeamScore(0);
                }
            }
            int loser = !winner;

            if (pEntries != 0) {
                unsigned char winnerSide = winner;
                unsigned char loserSide = loser;

                for (i = 0; i <= 6; i++) {
                    AnmsSetPinnedPlayer(i, (int)PlyrGet(winnerSide, i));
                    AnmsSetPinnedPlayer(i + 7, (int)PlyrGet(loserSide, i));
                }
            }
        }
    }
}

extern "C" void GameEndPostSceneSpeech(GameEndSlot_t *pEntries, int index)
{
    Object_80039F5C *pObject = 0;
    Object_80039F5C *pOther = 0;
    Actor_801C009C *pActor;
    int key;

    if (!(_GameEnd_pState->mUnknown16 & 0x80)) {
        pActor = AnmsGetScript(pEntries[index].mUnknown0, 5);
        key = AnmsBankGetEntryParam(5, (unsigned short)pEntries[index].mUnknown0);
    } else {
        pActor = AnmsGetScript(pEntries[index].mUnknown0, 2);
        key = AnmsBankGetEntryParam(2, (unsigned short)pEntries[index].mUnknown0);
    }
    pObject = (Object_80039F5C *)AnmsGetPinnedPlayer(AnmsGetPinnedTagIndex(AnimSeqncrGetPlayerPtr(pActor, 0)->mUnknown0));
    if (pActor->mUnknown4 > 1) {
        pOther = (Object_80039F5C *)AnmsGetPinnedPlayer(AnmsGetPinnedTagIndex(AnimSeqncrGetPlayerPtr(pActor, 1)->mUnknown0));
    }
    if (!(_GameEnd_pState->mUnknown16 & 0x80)) {
        AnmsFindPlayerPair(key, &pObject, &pOther);
    }
    if (pObject != 0 && key != -1) {
        AudmonEventPostId(107, &pObject->mMotion.mPos, pObject->mId, key, _GameEnd_iSceneIndex & 1,
                    pOther != 0 ? pOther->mId : 0);
    }
}

extern "C" void GameEndSceneOnBegin(GameEndSlot_t *pEntries, int index)
{
    if (_GameEnd_pState->mUnknown14 != 0 && _GameEnd_pSceneBuffer != 0) {
        int id = pEntries[_GameEnd_iSceneIndex].mUnknown0;

        if (id != 9999) {
            GameEndLoadScene(id, pEntries[_GameEnd_iSceneIndex].mUnknown4);
            GameEndCastScene(_GameEnd_pState->mpUnknown0->mEntries, index);
            GameEndPostSceneSpeech(_GameEnd_pState->mpUnknown0->mEntries, index);
        }
    }
}

extern "C" void GameEndSceneOnEnd(GameEndSlot_t *pEntries, int index)
{
    if (SpchIGGetSceneSpeaker() != 0) {
        AudmonEventPostId(109, 0, 0, 0, 0, 0);
    }
    GameEndStopScenes();
}

extern "C" void GameEndSelectScene(GameEndPhase *p)
{
    if (ChallengeIsActive() == 1 || p->SkipsCelebration() != 0
        || (ScrmGetWinner() == 2 && ScrmGetTeamScore(0) == ScrmGetTeamScore(1))) {
        _GameEnd_pState->mUnknown4 = 3;
    } else {
        unsigned int mode = MiniGameGetType();

        _GameEnd_pState->mpUnknown0 = _GameEnd_pDefaultScenes;
        if (mode <= 2) {
            _GameEnd_pState->mpUnknown0->mEntries[0].mUnknown0 = 2;
        } else {
            int count = AnmsGetBankScriptCount(2);

            do {
                _GameEnd_pState->mpUnknown0->mEntries[0].mUnknown0 = SyncRandGetRange(0, count);
            } while (_GameEnd_pState->mpUnknown0->mEntries[0].mUnknown0 == 1);
        }
        _GameEnd_pState->mUnknown4 = 0;
    }
}

extern "C" int GameEndSetupStoryScene(void *p)
{
    int i;

    _GameEnd_pState->mpUnknown0 = &_GameEnd_sStoryScene;
    for (i = 0; i <= 4; i++) {
        int value = AnmsGetLineupId(_GameEnd_pState->mUnknown16, i);

        if (value == -1) {
            _GameEnd_pState->mpUnknown0->mEntries[i].mUnknown0 = 9999;
        } else {
            _GameEnd_pState->mpUnknown0->mEntries[i].mUnknown0 = value;
        }
    }
    _GameEnd_bStoryScene = 1;
    GameEndSetSingleBuffer(1);
    return 1;
}

extern "C" void GameEndClearPlayerMessages(void)
{
    unsigned char i;

    for (i = 0; i <= 6; i++) {
        Object_80039F5C *p = PlyrGet(0, i);

        PlyrClearPendingMsg(p, 0);
        PlyrStateQueueClear(0, p->mQueue);
        p = PlyrGet(1, i);
        PlyrClearPendingMsg(p, 0);
        PlyrStateQueueClear(0, p->mQueue);
    }
}

/* Event callback registered through CallbackListAdd; the float is not read. */
extern "C" void GameEndOnSkipEvent(int a, unsigned int value, float unused)
{
    if (_GameEnd_pState->mUnknown15 == 0) {
        switch ((unsigned int)value) {
        case 0:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
            if (_GameEnd_pState->mUnknown10 > 90) {
                switch (_GameEnd_pState->mUnknown4) {
                case 3:
                    break;
                case 13:
                case 14:
                case 15:
                    if (GameModeTypeIsSpecial() == 0 && _GameEnd_bStoryScene == 0) {
                        GameEndResetPlayerStates();
                        GameEndStopScenes();
                        _GameEnd_pState->mUnknown4 = 16;
                    }
                    break;
                case 0:
                case 1:
                case 2:
                    if (GameModeTypeIsSpecial() == 0) {
                        GameEndResetPlayerStates();
                        GameEndStopScenes();
                        _GameEnd_pState->mUnknown4 = 3;
                    }
                    break;
                }
            }
            break;
        }
    }
}

extern "C" void GameEndAdvanceScene(void)
{
    GameEndClearPlayerMessages();
    AnmsStopCastAnims(_GameEnd_pState->mUnknown8);
    AnmsReleaseCastStates(_GameEnd_pState->mUnknown8);
    AnmsEndScene(_GameEnd_pState->mUnknown8);
    AnmsCastStartedScene(_GameEnd_pState->mUnknownC);
    _GameEnd_pState->mUnknown8 = _GameEnd_pState->mUnknownC;
    _GameEnd_pState->mUnknownC = -1;
    AnmsUpdateScene(_GameEnd_pState->mUnknown8);
    AnmsUpdateScene(_GameEnd_pState->mUnknown8);
}

extern "C" int GameEndIsScenePlaying(void)
{
    int result = 0;

    if (_GameEnd_pState->mUnknown8 != -1 && AnmsUpdateScene(_GameEnd_pState->mUnknown8) != 0) {
        result = 1;
    }
    return result;
}

extern "C" int GameEndIsNextSceneLoaded(void)
{
    int result = 1;

    if (_GameEnd_pState->mUnknownC != -1) {
        result = AnmsIsSceneLoaded(_GameEnd_pState->mUnknownC);
    }
    return result;
}

extern "C" void GameEndInitBuffers(void)
{
    unsigned int i;

    _GameEnd_pSceneBuffer = GamebreakerSceneGetBuffer(0);
    if (_GameEnd_pSceneBuffer != 0) {
        _GameEnd_pState->mUnknown14 = 1;
    } else {
        _GameEnd_pState->mUnknown14 = 0;
    }
    unsigned int size = 0x16000;

    for (i = 0; i <= 1; i++) {
        _GameEnd_apSceneBuffers[i] = _GameEnd_pSceneBuffer + i * size;
    }
    GameEndSetSingleBuffer(0);
}

void GameEndPhase::ShowEndScreen()
{
    if (ChallengeIsActive() == 0) {
        SndgMusicPumpFrame(0);
        UISLoadScreen(gUISMainInfo, 3, 5, 0, 0);
        UISProcessHint(gUISMainInfo, 0x80000035, 0, 0);
    }
}

void GameEndPhase::HideEndScreen()
{
    if (ChallengeIsActive() == 0) {
        SndgSfxPlay(119, 0);
        UISProcessHint(gUISMainInfo, 0x80000034, 0, 0);
        UISUnloadScreen(gUISMainInfo, 3, 5, 1);
    }
}

void GameEndPhase::OpenSummaryScreen()
{
    PauseOpenScreen(3, 6, -1);
}

void GameEndPhase::CloseSummaryScreen()
{
    UISUnloadScreen(gUISMainInfo, 3, 6, 1);
}

int GameEndPhase::SkipsLeaderScene()
{
    return ChallengeIsActive();
}

int GameEndPhase::SkipsCelebration()
{
    return 0;
}

extern "C" void GameEndSetPhase(GameEndPhase *pObject)
{
    if (pObject == 0) {
        gGameEndPhase = &_GameEnd_sPhase;
    } else {
        gGameEndPhase = pObject;
    }
}

void GameEndPhase::InitState()
{
    void *pHandle = SyncStateRegister(0, (void **)&_GameEnd_pState, sizeof(GameEndState_t), 0, 0x67656E64);
    GameEndState_t *pBlock = (GameEndState_t *)SyncStateGetData(pHandle);

    pBlock->mUnknown4 = 0;
    pBlock->mpUnknown0 = 0;
    SyncStateCommit(pHandle);
}

void GameEndPhase::Shutdown()
{
    GameEndSetPhase(0);
}

void GameEndPhase::OnEnter(float dt)
{
    GameRestartClearFlag();
    _GameEnd_bStoryScene = 0;
    _GameEnd_pState->mUnknown10 = 0;
    CallbackListAdd(GameEndOnSkipEvent);
    AudmonEventPost(131, 0);
    ReplayHandleCommand(gpReplay, 3, 0);
    _GameEnd_pState->mUnknown4 = 19;
    _GameEnd_pState->mUnknown15 = InGameIsDemo();
    _GameEnd_pState->mUnknown16 = _GameEnd_pState->mUnknownC = _GameEnd_pState->mUnknown8 = -1;
    _GameEnd_pState->mUnknown17 = 0;
    GameEndSelectScene(this);
    PlyrObjsSetDrawFlag(0);
    GameEndInitBuffers();
    ShowEndScreen();
}

extern "C" int GameEndStartSceneTable(void *p, float dt)
{
    int result = 0;
    GameEndScene_t *pTable;

    if (_GameEnd_pState->mpUnknown0 != 0) {
        _GameEnd_iSceneIndex = 0;
        GameEndSetSingleBuffer(0);
        pTable = _GameEnd_pState->mpUnknown0;
        if (pTable->mpCallback0 != 0) {
            pTable->mpCallback0(pTable->mEntries, _GameEnd_iSceneIndex);
            if (_GameEnd_pState->mUnknown14 == 0) {
                GameEndResetPlayerStates();
                return 0;
            }
        }
        pTable = _GameEnd_pState->mpUnknown0;
        if (pTable->mpCallback4 != 0) {
            result = 1;
            pTable->mpCallback4(pTable->mEntries, _GameEnd_iSceneIndex);
        } else {
            result = 2;
        }
    } else {
        GameEndResetPlayerStates();
    }
    return result;
}

extern "C" int GameEndWaitSceneLoad(void *p, float dt)
{
    int result;

    if (GameEndIsNextSceneLoaded() != 0) {
        if (BallGetCurrentHolder() != 0) {
            BallReleaseStill(BallGetCurrent(), 5, 0);
        }
        GameEndPlayLoadedScene();
        GameEndLoadNextScene();
        result = 2;
    } else {
        result = 1;
    }
    return result;
}

extern "C" int GameEndUpdateScenes(void *p, float dt)
{
    int result = 2;

    if (GameEndIsScenePlaying() == 0) {
        _GameEnd_iSceneIndex++;
        if (_GameEnd_pState->mpUnknown0->mEntries[_GameEnd_iSceneIndex].mUnknown0 == 9999) {
            GameEndScene_t *pTable;

            AnmsSetForceNoCollision(0);
            pTable = _GameEnd_pState->mpUnknown0;
            if (pTable->mpCallback8 != 0) {
                pTable->mpCallback8(pTable->mEntries, _GameEnd_iSceneIndex);
            }
            result = 0;
        } else {
            GameEndCastScene(_GameEnd_pState->mpUnknown0->mEntries, _GameEnd_iSceneIndex);
            GameEndAdvanceScene();
            GameEndLoadNextScene();
            GameEndPostSceneSpeech(_GameEnd_pState->mpUnknown0->mEntries, _GameEnd_iSceneIndex);
        }
    }
    return result;
}

extern "C" int GameEndHandleChallenge(void *p, float dt)
{
    if (ChallengeIsActive() != 0) {
        _GameEnd_pState->mUnknown4 = 16;
        HudPost3AOff();
        if (InGamePauseIsRestart() != 0) {
            GameRestart();
            GameClockSetTimer(4, 1);
            InGamePauseClearRestart();
        } else {
            ScreenTransStart(1, 30, 0x808080, 0);
            InGameRewardOpen(4);
        }
        return 1;
    }
    return 0;
}

extern "C" void GameEndStartExit(GameEndPhase *p, float dt)
{
    if (ScreenTransIsActive() == 0) {
        ScreenTransStart(5, 20, 0, 0);
        GamePlaySetMode(1, 0.0f);
        PauseClearBlocks();
        SndgAmbPostCue(3);
        SndgMusicResume();
        SndgCrowdTriggerEvent(3, 0);
    }
}

extern "C" void GameEndOpenSummary(GameEndPhase *p)
{
    GameEndResetPlayerStates();
    ScreenTransStart(1, 30, 0x808080, 0);
    p->OpenSummaryScreen();
}

extern "C" int GameEndWaitSummary(GameEndPhase *p, float dt)
{
    int result = 1;

    if (PauseIsOpen() == 0) {
        result = 0;
        p->CloseSummaryScreen();
    }
    return result;
}

extern "C" void GameEndStartFeatAwards(void *p)
{
    _GameEnd_uFeatIndex = 0;
    FeatAwardAfterGame();
}

extern "C" int GameEndShowFeatAwards(void *p, float dt)
{
    int result = 0;

    if (_GameEnd_uFeatIndex < FeatGetAwardedCount()) {
        int args[3];

        result = 1;
        FeatGetAwarded(_GameEnd_uFeatIndex, &_GameEnd_sFeatAward);
        _GameEnd_sFeatNameArg.mpText = _GameEnd_sFeatAward.mName;
        _GameEnd_sFeatNameArg.mLength = strlen(_GameEnd_sFeatAward.mName);
        _GameEnd_sFeatTextArg.mpText = _GameEnd_sFeatAward.mText;
        _GameEnd_sFeatTextArg.mLength = strlen(_GameEnd_sFeatAward.mText);
        args[0] = (int)&_GameEnd_sFeatNameArg;
        args[1] = (int)&_GameEnd_sFeatTextArg;
        args[2] = _GameEnd_sFeatAward.mCredits;
        PauseOpenScreenArgs(1, 20, -1, 3, args, 1);
        _GameEnd_uFeatIndex++;
    } else {
        FeatClearAwarded();
        _GameEnd_bFeatAwardsShowing = 0;
        _GameEnd_uFeatIndex = 0;
        UISUnloadScreen(gUISMainInfo, 1, 20, 1);
    }
    return result;
}

extern "C" void GameEndStartLeaderScene(void *p)
{
    UISLoadScreen(gUISMainInfo, 3, 7, 0, 0);
    UISActivateScreen(gUISMainInfo, 3, 7);
    ScreenTransStart(1, 20, 0x808080, 0);
    GameEndSetupLeaderScene();
}

extern "C" int GameEndUpdateLeaderScene(void *p, float dt)
{
    int result = 0;

    if (InGameEndGameIsOpen() != 0) {
        if (AnmsUpdateScene(_GameEnd_pState->mUnknown8) == 0) {
            Message_800F01CC message;
            Object_80039F5C *pObject;

            memset(&message, 0, sizeof(message));
            message.mId = 9;
            message.mUnknown1[0] = 203;
            message.mUnknown1[1] = 0;
            message.mUnknown1[2] = 255;
            pObject = InGameLeaderGetPlayer(0);
            PlyrStateQueuePush(0, pObject->mpState, &message, pObject);
            pObject = InGameLeaderGetPlayer(1);
            PlyrStateQueuePush(0, pObject->mpState, &message, pObject);
        }
        result = 1;
    }
    return result;
}

void GameEndPhase::OnUpdate(float dt)
{
    _GameEnd_pState->mUnknown10++;
    switch (_GameEnd_pState->mUnknown4) {
    case 0:
        HudPost3AOff();
        switch (GameEndStartSceneTable(this, dt)) {
        case 0:
            _GameEnd_pState->mUnknown4 = 3;
            break;
        case 1:
            _GameEnd_pState->mUnknown4 = 1;
            break;
        case 2:
            _GameEnd_pState->mUnknown4 = 2;
            break;
        }
        break;
    case 1:
        if (GameEndWaitSceneLoad(this, dt) == 1) {
            break;
        }
        _GameEnd_pState->mUnknown4 = 2;
    case 2:
        if (GameEndUpdateScenes(this, dt) == 2) {
            break;
        }
        _GameEnd_pState->mUnknown4 = 3;
    case 3:
        if (GameEndHandleChallenge(this, dt) != 0) {
            break;
        }
        _GameEnd_pState->mUnknown4 = 4;
    case 4:
        SndgNullHook();
        if (InGameIsDemo() != 0) {
            PlyrNameTagEnable(0);
            FieldLinesEnable(0);
            SndgMusicFadeOut(250, 1);
            InGameStop();
            break;
        }
        HideEndScreen();
        _GameEnd_pState->mUnknown4 = 5;
    case 5:
        GameEndOpenSummary(this);
        if (SkipsLeaderScene() == 0) {
            GameEndLoadLeaderScene();
        }
        _GameEnd_pState->mUnknown4 = 6;
        break;
    case 6:
        if (GameEndWaitSummary(this, dt) != 0) {
            break;
        }
        if (GameModeTypeIsSpecial() != 0) {
            if (SkipsLeaderScene() != 0) {
                _GameEnd_pState->mUnknown4 = 13;
            } else {
                _GameEnd_pState->mUnknown4 = 11;
            }
            break;
        }
        _GameEnd_pState->mUnknown4 = 7;
    case 7:
        GameEndStartFeatAwards(this);
        _GameEnd_pState->mUnknown4 = 8;
    case 8:
        if (GameEndShowFeatAwards(this, dt) != 0) {
            break;
        }
        if (SkipsLeaderScene() != 0) {
            _GameEnd_pState->mUnknown4 = 13;
            break;
        }
        _GameEnd_pState->mUnknown4 = 11;
    case 11:
        GameEndStartLeaderScene(this);
        _GameEnd_pState->mUnknown4 = 12;
    case 12:
        if (GameEndUpdateLeaderScene(this, dt) != 0) {
            break;
        }
        if (GameModeTypeGet() != 8) {
            _GameEnd_pState->mUnknown4 = 13;
        } else {
            _GameEnd_pState->mUnknown4 = 16;
        }
    case 13:
        if (_GameEnd_pState->mUnknown4 == 13) {
            _GameEnd_pState->mUnknown16 = -1;
            if (ScrmGetWinner() == 1) {
                StevRow_t *pRow = StoryEventsGetCurrentEvent();

                if (pRow == 0) {
                    pRow = StoryTournamentGetEvent();
                }
                if (pRow != 0) {
                    _GameEnd_pState->mUnknown16 = pRow->mCsos;
                }
            }
            if (_GameEnd_pState->mUnknown16 >= 0) {
                GameEndStopScenes();
                AnmsSetForceNoCollision(1);
                if (ScrmIsFieldFlipped() != 0) {
                    ScrmMirrorField(0, 0);
                }
                if (GameEndSetupStoryScene(this) != 0) {
                    switch (GameEndStartSceneTable(this, dt)) {
                    case 0:
                        _GameEnd_pState->mUnknown4 = 16;
                        break;
                    case 1:
                        _GameEnd_pState->mUnknown4 = 14;
                        _GameEnd_pState->mUnknown17 = 1;
                        break;
                    case 2:
                        _GameEnd_pState->mUnknown4 = 15;
                        _GameEnd_pState->mUnknown17 = 1;
                        break;
                    }
                } else {
                    _GameEnd_pState->mUnknown16 = -1;
                }
            }
            if (_GameEnd_pState->mUnknown16 & 0x80) {
                _GameEnd_pState->mUnknown4 = 16;
            }
            break;
        }
    case 14:
        if (_GameEnd_pState->mUnknown4 == 14) {
            if (GameEndWaitSceneLoad(this, dt) == 1) {
                break;
            }
            _GameEnd_pState->mUnknown4 = 15;
        }
    case 15:
        if (_GameEnd_pState->mUnknown4 == 15) {
            if (GameEndUpdateScenes(this, dt) == 2) {
                break;
            }
            _GameEnd_pState->mUnknown4 = 16;
            break;
        }
    case 16:
        GameEndStopScenes();
        _GameEnd_pState->mUnknown16 = -1;
        GameEndSetSingleBuffer(0);
        GameEndShowTeams();
        SndgNullHook();
        if (GameRestartGetFlag() == 0) {
            if (GameModeTypeGet() == 11 && TutorialFinishCategory() != 0) {
                break;
            }
            SndgMusicFadeOut(250, 0);
            StoryEventsRecordGameResult();
            StoryTournamentOnGameEnd();
            PlyrNameTagEnable(0);
            FieldLinesEnable(0);
            if (MiniGameGetType() != 15 && _GameEnd_pState->mUnknown17 == 0) {
                PlayerObjSetDrawReady(0);
            }
            InGameStop();
            break;
        }
        PlayerObjSetDrawReady(1);
        ScreenTransStart(6, 60, 0, 0);
        _GameEnd_pState->mUnknown4 = 17;
    case 17:
        GameEndStartExit(this, dt);
        break;
    case 18:
        if (ScreenTransIsActive() == 0) {
            GlibSetUpRender();
            GlibFinishRender();
            SndgMusicFadeOut(250, 1);
            InGameStop();
        }
        break;
    }
}

extern "C" void GameEndCleanupPhase(void *p)
{
}

void GameEndPhase::OnExit()
{
    if (GameRestartGetFlag() != 0) {
        HudReset();
    } else {
        HudStop();
    }
    GameEndStopScenes();
    _GameEnd_bStoryScene = 0;
    AnmsQueueFlush();
    GameEndCleanupPhase(gGameEndPhase);
    CallbackListRemove(GameEndOnSkipEvent);
    BallGetModel(BallGetCurrent())->mUnknown20 |= 1;
    BallGetModel(BallGetCurrent())->mUnknown20 &= ~2;
    PlyrObjsSetDrawFlag(1);
    AnmsPauseUnblock();
    _GameEnd_pState->mUnknown4 = 19;
    _GameEnd_pState->mpUnknown0 = 0;
}

extern "C" float GameEndGetNearClip(GameEndPhase *p)
{
    float result = 0.1f;
    GameEndScene_t *pTable = _GameEnd_pState->mpUnknown0;

    if (pTable != 0) {
        result = pTable->mUnknown84;
    }
    return result;
}

extern "C" void GameEndResetPlayerStates(void)
{
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        unsigned int count = ScrmGetTeamPlayerCount((unsigned char)i);
        unsigned int index;

        for (index = 0; index < count; index++) {
            Object_80039F5C *p = PlyrGet((unsigned char)i, index);

            PlyrStateQueueExitAndClear(0, p->mpState, p);
        }
    }
    PlayerObjSetDrawReady(0);
}

extern "C" void GameEndLoadLeaderScene(void)
{
    GameEndSetSingleBuffer(0);
    GameEndLoadScene(1, 1);
    ResSync(0);
    AnmsSetPinnedPlayer(0, (int)InGameLeaderGetPlayer(0));
    AnmsSetPinnedPlayer(1, (int)InGameLeaderGetPlayer(1));
}

extern "C" void GameEndSetupLeaderScene(void)
{
    Message_800F01CC message;
    Object_80039F5C *pObject0;
    Object_80039F5C *pObject1;
    unsigned int i;

    memset(&message, 0, sizeof(message));
    message.mId = 9;
    message.mUnknown1[0] = 203;
    message.mUnknown1[1] = 0;
    message.mUnknown1[2] = 255;
    pObject0 = InGameLeaderGetPlayer(0);
    pObject1 = InGameLeaderGetPlayer(1);
    for (i = 0; i <= 1; i++) {
        unsigned int count = ScrmGetTeamPlayerCount((unsigned char)i);
        unsigned int index;

        for (index = 0; index < count; index++) {
            Object_80039F5C *p = PlyrGet((unsigned char)i, index);

            PlyrStateQueueExitAndClear(0, p->mpState, p);
            if (p != pObject0 && p != pObject1) {
                p->mMotion.mPos.mX = 0.0f;
                p->mMotion.mPos.mY = ScrmGetGoalLineY();
                p->mpUnknown4->mUnknown20 &= ~1;
                PlyrStateQueuePush(0, p->mpState, &message, p);
            }
        }
    }
    pObject1->mMotion.mPos.mX = 0.0f;
    pObject0->mMotion.mPos.mX = 0.0f;
    pObject1->mMotion.mPos.mY = 0.75f;
    pObject0->mMotion.mPos.mY = 0.75f;
    PlayerObjSetDrawReady(1);
    AnmsCastStartedScene(_GameEnd_pState->mUnknownC);
    _GameEnd_pState->mUnknown8 = _GameEnd_pState->mUnknownC;
    _GameEnd_pState->mUnknownC = -1;
    AnmsUpdateScene(_GameEnd_pState->mUnknown8);
    AnmsUpdateScene(_GameEnd_pState->mUnknown8);
}

extern "C" int GameEndAllowsSimulation(GameEndPhase *p)
{
    int value = _GameEnd_pState->mUnknown4;

    return value <= 2 || value == 6 || value == 7 || value == 8 || value == 9 || value == 10
        || value == 11 || value == 12 || value <= 15;
}

extern "C" int GameEndIsOutsideSummary(GameEndPhase *p)
{
    return _GameEnd_pState->mUnknown4 < 5 || _GameEnd_pState->mUnknown4 > 12;
}

extern "C" int GameEndGetSceneParity(void)
{
    return _GameEnd_iSceneIndex & 1;
}
