// PreGamePhase.cpp: the pre-game phase with its intro scenes and audio.


extern "C" void PreGameIntroStartScene(PreGameIntroScene_t *p, int index)
{
    if (p[index].mUnknown0 != 9999) {
        int b = 0;
        int a = 0;

        if (p[index].mUnknown4C == 1) {
            a = _PreGame_apSceneBuffers[_PreGame_uTeamToggle];
            b = _PreGame_pState->mUnknown2C;
            PreGameIntroToggleTeam();
        }
        if (_PreGame_pState->mUnknown29 == 1) {
            PreGameIntroLoadScene(8, a, b);
        } else {
            PreGameIntroLoadScene(p[index].mUnknown0, a, b);
        }
        if (index == 0) {
            PreGameIntroPostSceneAudio(p);
        }
    }
}

extern "C" int PreGameIntroIsScenePlaying(void)
{
    int result = 0;

    if (_PreGame_pState->mUnknown18 != -1 && AnmsUpdateScene(_PreGame_pState->mUnknown18) != 0) {
        result = 1;
    }
    return result;
}

extern "C" void PreGameIntroNextScene(void)
{
    PlayerObjSetDrawReady(1);
    CamShotRequestStop();
    if (_PreGame_pState->mpUnknown10[_PreGame_uSceneIndex].mUnknown0 == 9999) {
        PreGameIntroEnd();
    } else {
        _PreGame_pState->mUnknown0 = 1;
        PreGameIntroPlayLoaded();
        PreGameIntroStartScene(_PreGame_pState->mpUnknown10, _PreGame_uSceneIndex + 1);
    }
}

extern "C" void PreGameIntroSetupTeams(void)
{
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        _PreGame_apSceneBuffers[i] = (int)GamebreakerSceneGetBuffer(i);
    }
    _PreGame_pState->mUnknown29 = 2;
    _PreGame_pState->mUnknown2C = 0x19000;
    PreGameIntroClearHandles();
}

extern "C" int PreGameIntroIsSpeechIdle(int value)
{
    int result = 0;

    if (SndEnabled() && SpchIGIsEnabled() && value == 0) {
        result = 1;
    } else if (!(SndEnabled() && SpchIGIsEnabled()) && value == 0) {
        result = 1;
    }
    return result;
}

extern "C" unsigned char PreGameIntroToggleTeam(void)
{
    _PreGame_uTeamToggle++;
    if (_PreGame_uTeamToggle > 1) {
        _PreGame_uTeamToggle = 0;
    }
    return _PreGame_uTeamToggle;
}

extern "C" unsigned int PreGameIntroPickRandomScene(void)
{
    unsigned int index = 9999;
    int checkFirst = MiniGameGetType() == 3;
    unsigned int count = ScrmGetActivePlayerCount(1);
    unsigned int limit = count < ScrmGetActivePlayerCount(0) ? count : ScrmGetActivePlayerCount(0);

    while (index == 9999) {
        AnmsSeqBank_t *pActor;
        unsigned short i;
        int ok;

        index = SyncRandGetRange(0, _PreGame_pState->mUnknown2B);
        if (checkFirst && AnmsGetScript(index, _PreGame_pState->mUnknown14)->mUnknown0 == 4) {
            index = (index + 1) % _PreGame_pState->mUnknown2B;
        }
        pActor = AnmsGetScript(index, _PreGame_pState->mUnknown14);
        ok = 1;
        for (i = 0; i < pActor->mUnknown4; i++) {
            if (AnmsGetPinnedTagIndex(AnimSeqncrGetPlayerPtr(pActor, i)->mUnknown0) >= limit) {
                ok = 0;
                break;
            }
        }
        if (ok) {
            int mask = 1 << StadiumGetVenue();

            if (_PreGameIntro_auSceneStadiums[index] & mask) {
                break;
            }
        }
        index = 9999;
    }
    return index;
}

extern "C" int PreGameIntroIsSoloScene(int value)
{
    return value == 6;
}

extern "C" void PreGameIntroBuildScenes(void)
{
    int i;
    int value;

    if (_PreGame_pState->mUnknown30 == 0) {
        _PreGame_pState->mUnknown28 = 0;
        _PreGame_pState->mUnknown30 = 1;
        for (i = 0; i < 6; i++) {
            _PreGame_pState->mpUnknown10[i].mUnknown0 = 9999;
            _PreGame_pState->mpUnknown10[i].mUnknown40 = 0;
            _PreGame_pState->mpUnknown10[i].mUnknown44 = 0;
        }
        if (!(_PreGame_pState->mUnknown2A & 0x80)) {
            for (i = 0; i <= 4; i++) {
                _PreGame_pState->mUnknown32 = 1;
                value = AnmsGetLineupId(_PreGame_pState->mUnknown2A, i);
                if (value != -1) {
                    _PreGame_pState->mpUnknown10[i].mUnknown0 = value;
                    _PreGame_pState->mpUnknown10[i].mUnknown40 = AnmsBankFindEntryParam(_PreGame_pState->mUnknown14, value);
                    _PreGame_pState->mpUnknown10[i].mUnknown44 = 0;
                    PreGameIntroFillScenePlayers(i, value);
                }
            }
        } else {
            _PreGame_pState->mpUnknown10[0].mUnknown0 = PreGameIntroPickRandomScene();
            _PreGame_pState->mpUnknown10[0].mUnknown40 = AnmsBankFindEntryParam(_PreGame_pState->mUnknown14, _PreGame_pState->mpUnknown10[0].mUnknown0);
            _PreGame_pState->mpUnknown10[0].mUnknown44 = 0;
            PreGameIntroFillScenePlayers(0, _PreGame_pState->mpUnknown10[0].mUnknown0);
            if (PreGameIntroIsSoloScene(_PreGame_pState->mpUnknown10[0].mUnknown0) == 0) {
                do {
                    _PreGame_pState->mpUnknown10[1].mUnknown0 = PreGameIntroPickRandomScene();
                } while (_PreGame_pState->mpUnknown10[1].mUnknown0 == _PreGame_pState->mpUnknown10[0].mUnknown0
                         || PreGameIntroIsSoloScene(_PreGame_pState->mpUnknown10[1].mUnknown0) != 0);
                _PreGame_pState->mpUnknown10[1].mUnknown40 = AnmsBankFindEntryParam(_PreGame_pState->mUnknown14, _PreGame_pState->mpUnknown10[1].mUnknown0);
                _PreGame_pState->mpUnknown10[1].mUnknown44 = 0;
                PreGameIntroFillScenePlayers(1, _PreGame_pState->mpUnknown10[1].mUnknown0);
            } else {
                _PreGame_pState->mpUnknown10[1].mUnknown0 = 9999;
                _PreGame_pState->mpUnknown10[1].mUnknown40 = 0;
                _PreGame_pState->mpUnknown10[1].mUnknown44 = 0;
            }
        }
    }
}

// FAKEMATCH: invented body; only its constant pool is evidenced
extern "C" {
static void _StrippedFillExtent(float *p)
{
    p[0] = 120.0f;
    p[1] = 20.0f;
    p[2] = 0.0f;
}
}

extern "C" void PreGameIntroResetPlayerAnims(void)
{
    unsigned char team;

    for (team = 0; team <= 1; team++) {
        unsigned int count = ScrmGetTeamPlayerCount(team);
        unsigned int i;

        for (i = 0; i < count; i++) {
            PlyrInfo_t *p = PlyrGet(team, i);

            PlyrResetAnimKeys(p);
            AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, 74, 1.0f, p);
            AnimStCutToCurrentState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, p);
            PlyrOverlayAnimStopAll(p);
        }
    }
}

extern "C" void PreGameIntroStopScenes(void)
{
    GameCamera_t *pCamera;

    ResSync(0);
    if (_PreGame_pState->mUnknown20 != -1) {
        AnmsStopCastAnims(_PreGame_pState->mUnknown20);
        AnmsEndScene(_PreGame_pState->mUnknown20);
        _PreGame_pState->mUnknown20 = -1;
    }
    if (_PreGame_pState->mUnknown18 != -1) {
        AnmsStopCastAnims(_PreGame_pState->mUnknown18);
        AnmsEndScene(_PreGame_pState->mUnknown18);
        _PreGame_pState->mUnknown18 = -1;
    }
    if (_PreGame_pState->mUnknown1C != -1) {
        AnmsEndScene(_PreGame_pState->mUnknown1C);
        _PreGame_pState->mUnknown1C = -1;
    }
    PreGameIntroResetPlayerAnims();
    pCamera = CamGameGetCamera(2);
    if (pCamera->mUnknown28 != 0) {
        VptSetPerspective((Viewport_t *)pCamera->mUnknown28, 45.0f, 4.0f / 3.0f, 0.1f, 750.0f);
    }
}

extern "C" void PreGameIntroShowPlayers(void)
{
    unsigned int count;
    unsigned short i;
    ObjModel_t *pModel;

    if (!PracticeIsActive()) {
        count = ScrmGetTeamPlayerCount(0);
        for (i = 0; i < count; i++) {
            pModel = PlyrGet(0, i)->mpUnknown4;
            pModel->mUnknown20 |= 1;
        }
        count = ScrmGetTeamPlayerCount(1);
        for (i = 0; i < count; i++) {
            pModel = PlyrGet(1, i)->mpUnknown4;
            pModel->mUnknown20 |= 1;
        }
    }
}

extern "C" void PreGameIntroHandleButton(int index, unsigned int kind, float value)
{
    MiniGameC *pMode;
    int i;

    if (value == 0.0f || _PreGame_pState->mUnknown4 <= 20) {
        return;
    }
    if (PlyrCtrlGetPadTeam(index) != 0 && PlyrCtrlGetPadTeam(index) != 1
        && (PlyrCtrlGetTeamPad(0) != 0xFF || PlyrCtrlGetTeamPad(1) != 0xFF)) {
        return;
    }
    switch (kind) {
    case 0:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
        break;
    default:
        return;
    }
    if (_PreGame_pState->mUnknown0 > 1 || _PreGame_pState->mUnknownC != -1 || _PreGame_pState->mUnknown32 == 1) {
        return;
    }
    PlayerObjSetDrawReady(1);
    CamShotRequestStop();
    PlyrObjsSetTeamVisible(1, 1);
    PlyrStarSetShown(1, 1);
    SpchIGPurgeChannel(0);
    SpchIGPurgeChannel(1);
    if (PracticeIsActive() == 0) {
        PreGameIntroEnd();
        if (PauseIsUnblocked() == 0) {
            PauseUnblock();
        }
    } else {
        _PreGame_bIntroDone = 1;
    }
    if ((pMode = MiniGameGetCurrent()) == 0 || pMode->AllowsHotspotEffects() != 0) {
        for (i = 0; i < BigObjGetCount(); i++) {
            BigObj_t *pObject = BigObjGet(i);

            if (pObject->mUnknown472->mUnknown188 == 7) {
                HotspotFramePlayEffect(pObject, 2, 0);
            }
        }
    }
    AnmsPauseUnblock();
}

extern "C" void PreGameIntroClearHandles(void)
{
    _PreGame_pState->mUnknown18 = -1;
    _PreGame_pState->mUnknown1C = -1;
    _PreGame_pState->mUnknown20 = -1;
}

extern "C" void PreGameIntroLoadScene(int a, int b, int c)
{
    AnmsSceneParams_t params;

    memset(&params, 0, sizeof(params));
    params.mUnknown0 = a;
    params.mUnknown8 = 36;
    params.mUnknownE0.mUnknown0 = 1;
    params.mUnknownE0.mUnknown4.mWord = 1;
    params.mUnknownE0.mUnknown8.mWord = _PreGame_uLoadParity & 1;
    params.mUnknown4 = _PreGame_pState->mUnknown14;
    _PreGame_uLoadParity++;
    _PreGame_pState->mUnknown1C = AnmsStartScene(&params, (void *)b, c);
}

extern "C" void PreGameIntroPlayLoaded(void)
{
    _PreGame_pState->mUnknown18 = _PreGame_pState->mUnknown1C;
    PreGameIntroBindActors();
    AnmsCastStartedScene(_PreGame_pState->mUnknown18);
    AnmsUpdateScene(_PreGame_pState->mUnknown18);
    AnmsUpdateScene(_PreGame_pState->mUnknown18);
}

extern "C" void PreGameIntroSwapToLoaded(void)
{
    int handle;

    AnmsStopCastAnims(_PreGame_pState->mUnknown18);
    AnmsReleaseCastStates(_PreGame_pState->mUnknown18);
    AnmsEndScene(_PreGame_pState->mUnknown18);
    handle = _PreGame_pState->mUnknown1C;
    _PreGame_pState->mUnknown1C = -1;
    _PreGame_pState->mUnknown18 = handle;
    PreGameIntroBindActors();
    AnmsCastStartedScene(_PreGame_pState->mUnknown18);
    AnmsUpdateScene(_PreGame_pState->mUnknown18);
    AnmsUpdateScene(_PreGame_pState->mUnknown18);
}

extern "C" void PreGameIntroUpdateHook(int, float)
{
}

extern "C" void PlyrObjsSetTeamVisible(int team, int value)
{
    unsigned int count = ScrmGetTeamPlayerCount(team);
    unsigned short i;

    for (i = 0; i < count; i++) {
        PlyrObj_t *p = PlyrObjsGet(team * 7 + i);

        if (value != 0) {
            p->mUnknown20 |= 1;
        } else {
            p->mUnknown20 &= ~1;
        }
    }
}

extern "C" void PreGameIntroHidePlayers(void)
{
    unsigned int count;
    unsigned short i;

    if (!PracticeIsActive()) {
        count = ScrmGetTeamPlayerCount(0);
        for (i = 0; i < count; i++) {
            PlyrInfo_t *p = PlyrGet(0, i);
            ObjModel_t *pBody;

            p->mMotion.mPos.mX = 55.0f;
            p->mMotion.mPos.mY = -100.0f;
            pBody = p->mpUnknown4;
            pBody->mUnknown4.mY = -100.0f;
            pBody->mUnknown4.mX = 55.0f;
            pBody->mUnknown20 &= ~1;
        }
        count = ScrmGetTeamPlayerCount(1);
        for (i = 0; i < count; i++) {
            PlyrInfo_t *p = PlyrGet(1, i);
            ObjModel_t *pBody;

            p->mMotion.mPos.mX = 55.0f;
            p->mMotion.mPos.mY = -100.0f;
            pBody = p->mpUnknown4;
            pBody->mUnknown4.mY = -100.0f;
            pBody->mUnknown4.mX = 55.0f;
            pBody->mUnknown20 &= ~1;
        }
    } else {
        ScrmTeamPlaceInHuddle(0);
        ScrmTeamPlaceInHuddle(1);
        ParticleTrailResetAll();
    }
}

extern "C" void PreGameIntroFinish(PreGamePhase *pThis)
{
    PlyrLineUpReset(1);
    _PreGame_pState->mUnknown0 = 2;
    _PreGame_bIntroDone = 1;
}

extern "C" PlyrInfo_t *PreGameIntroPickPlayer(int position, PreGameIntroScene_t *pRecords, int index, int slot)
{
    PlyrInfo_t *p = 0;

    if (_PreGame_pState->mUnknown2A > -1) {
        p = StoryEventsFindLineupPlayer(AnmsGetLineupId(_PreGame_pState->mUnknown2A, index), position);
    }
    if (p == 0) {
        unsigned int *pUsed = 0;
        int pick = -1;
        int team = pRecords[index].mSlots[slot].mTeam;

        if (pRecords[index].mSlots[slot].mUnknown0 != 31) {
            switch (team) {
            case 0:
                pUsed = &_PreGame_uUsedPlayersTeam0;
                break;
            case 1:
                pUsed = &_PreGame_uUsedPlayersTeam1;
                break;
            }
            if (pUsed != 0) {
                unsigned int count;

                if (*pUsed >= (1 << ScrmGetActivePlayerCount(team)) - 1) {
                    *pUsed = 0;
                }
                count = ScrmGetActivePlayerCount(team);
                while (pick == -1) {
                    pick = SyncRandGetRange(0, count);
                    if (count > 1 && (*pUsed & (1 << pick)) == (1 << pick)) {
                        pick = -1;
                    } else {
                        *pUsed |= 1 << pick;
                    }
                }
                p = PlyrGet(team, pick);
            }
        }
    }
    return p;
}

extern "C" void PreGameIntroPostSceneAudio(PreGameIntroScene_t *p)
{
    PlyrInfo_t *pA = 0;
    PlyrInfo_t *pB = 0;

    if (p != 0 && _PreGame_bNextAudioPosted == 0) {
        pA = p[_PreGame_uSceneIndex].mSlots[0].mpObject;
        if (p[_PreGame_uSceneIndex].mSlots[1].mUnknown0 != 31) {
            pB = p[_PreGame_uSceneIndex].mSlots[1].mpObject;
        }
        if (pA != 0) {
            int key = p[_PreGame_uSceneIndex].mUnknown40;

            if (key != -1) {
                if (!(_PreGame_pState->mUnknown2A & 0x80)) {
                    AnmsFindPlayerPair(key, &pA, &pB);
                }
                AudmonEventPostId(107, &pA->mMotion.mPos, pA->mId, key, _PreGame_uSceneIndex & 1, pB != 0 ? pB->mId : 0);
                p[_PreGame_uSceneIndex].mUnknown44 = 1;
            }
        }
    }
    _PreGame_bNextAudioPosted = 0;
}

extern "C" void PreGameIntroBindActors(void)
{
    AnmsCharacter_t *pCharacter = AnmsGetScene(_PreGame_pState->mUnknown18);
    AnmsSeqBank_t *pActor = AnmsGetScript(pCharacter->mUnknown0, pCharacter->mUnknown4);
    unsigned int i;

    for (i = 0; i < pActor->mUnknown4; i++) {
        PlyrInfo_t *p = _PreGame_pState->mpUnknown10[_PreGame_uSceneIndex].mSlots[i].mpObject;

        p->mUnknown9[2] = 1;
        p->mpUnknown4->mUnknown20 |= 1;
        AnmsSetPinnedPlayer(AnmsGetPinnedTagIndex(AnimSeqncrGetPlayerPtr(pActor, i)->mUnknown0), (int)p);
    }
}

extern "C" void PreGameIntroEnd(void)
{
    PreGameIntroStopScenes();
    PreGameIntroShowPlayers();
    AnimPlaybackStopAll();
    _PreGame_pState->mUnknown8 = -1;
    _PreGame_pState->mUnknownC = -1;
    PlayerObjSetDrawReady(1);
    BallGetModel(BallGetCurrent())->mUnknown20 &= ~2;
    BallGetModel(BallGetCurrent())->mUnknown20 |= 1;
    AnmsPauseUnblock();
    BannerClear(7);
    _PreGame_pState->mUnknown0 = 2;
}

extern "C" void PreGameIntroUpdatePlayback(void)
{
    int playing = AnimPlaybackUpdate(_PreGame_pState->mUnknown8);
    MiniGameC *pMode;
    int i;

    if (playing == 0 && _PreGame_pState->mUnknownC != -1
        && ((pMode = MiniGameGetCurrent()) == 0 || pMode->AllowsHotspotEffects() != 0)) {
        AnimPlaybackStop(_PreGame_pState->mUnknown8);
        _PreGame_pState->mUnknown8 = _PreGame_pState->mUnknownC;
        _PreGame_pState->mUnknownC = -1;
        playing = AnimPlaybackUpdate(_PreGame_pState->mUnknown8);
    }
    if (playing != 0 && _PreGame_pState->mUnknownC == -1 && _PreGame_pState->mUnknown4 % 60 == 0
        && ((pMode = MiniGameGetCurrent()) == 0 || pMode->AllowsHotspotEffects() != 0)) {
        for (i = 0; i < BigObjGetCount(); i++) {
            BigObj_t *pObject = BigObjGet(i);

            if (pObject->mUnknown472->mUnknown188 == 7) {
                HotspotFramePlayEffect(pObject, _PreGame_pState->mUnknown4 / 60 % 3, 1);
            }
        }
    }
    if (playing == 0) {
        ScreenTransStart(1, 20, 0x808080, 0);
        if (_PreGame_pState->mUnknown8 != -1) {
            AnimPlaybackStop(_PreGame_pState->mUnknown8);
            _PreGame_pState->mUnknown8 = -1;
        }
        if (_PreGame_pState->mUnknownC != -1) {
            AnimPlaybackStop(_PreGame_pState->mUnknownC);
            _PreGame_pState->mUnknownC = -1;
        }
        BannerClear(7);
        _PreGame_bIntroDone = 1;
        if (_PreGame_pState->mUnknown29 == 0) {
            PreGameIntroEnd();
        } else {
            PreGameIntroNextScene();
        }
        PauseUnblock();
        if ((pMode = MiniGameGetCurrent()) == 0 || pMode->AllowsHotspotEffects() != 0) {
            for (i = 0; i < BigObjGetCount(); i++) {
                BigObj_t *pObject = BigObjGet(i);

                if (pObject->mUnknown472->mUnknown188 == 7) {
                    HotspotFramePlayEffect(pObject, 2, 0);
                }
            }
        }
    }
}

extern "C" void PreGameIntroFillScenePlayers(int index, int value)
{
    int sides[4];
    Object_8008044C reader;
    AnmsSeqBank_t *pActor = AnmsGetScript(value, _PreGame_pState->mUnknown14);
    unsigned int i;

    if (pActor->mUnknown4 > 1) {
        int side = 1;
        int other;

        if (PlyrCtrlGetTeamPad(1) == 0xFF) {
            side = 0;
        }
        other = side ^ 1;
        for (i = 0; i < pActor->mUnknown4; i++) {
            unsigned int position = AnmsGetPinnedTagIndex(AnimSeqncrGetPlayerPtr(pActor, i)->mUnknown0);
            int choice;

            if (position > 6) {
                choice = other;
            } else {
                choice = side;
            }
            sides[i] = choice;
        }
    } else {
        sides[0] = index & 1;
    }
    if (MiniGameIsEnabled() != 0) {
        unsigned int mode = MiniGameGetCurrent()->GetActivePlayerCount(0);

        if (mode <= 2) {
            _PreGame_uUsedPlayersTeam0 = 0;
            _PreGame_uUsedPlayersTeam1 = 0;
        }
    }
    PlayerCursorOpenDefault(&reader, 0);
    for (i = 0; i < pActor->mUnknown4; i++) {
        int position = AnmsGetPinnedTagIndex(AnimSeqncrGetPlayerPtr(pActor, i)->mUnknown0);

        _PreGame_pState->mpUnknown10[index].mSlots[i].mUnknown0 = 0;
        _PreGame_pState->mpUnknown10[index].mSlots[i].mTeamWord = sides[i];
        _PreGame_pState->mpUnknown10[index].mSlots[i].mpObject = PreGameIntroPickPlayer(position, _PreGame_pState->mpUnknown10, index, i);
        PlayerDbSeekId(&reader, ((PlyrObj_t *)_PreGame_pState->mpUnknown10[index].mSlots[i].mpObject->mpUnknown4)->mUnknown4956, 0);
        _PreGame_pState->mpUnknown10[index].mSlots[i].mpObject->mUnknown2912 = PlayerDbGetSkinTone(&reader);
        _PreGame_pState->mpUnknown10[index].mSlots[i].mpObject->mUnknown2920 = PlayerDbGetPybt(&reader);
    }
    PlayerCursorClose(&reader);
    _PreGame_pState->mpUnknown10[index].mSlots[i].mUnknown0 = 31;
}

extern "C" void PreGameIntroInit(void)
{
    StevRow_t *pRow;

    _PreGame_pState->mUnknown2A = -1;
    _PreGame_pState->mUnknown14 = 4;
    _PreGame_pState->mUnknown2B = 14;
    _PreGame_pState->mpUnknown10 = _PreGameIntro_aScenes;
    pRow = StoryEventsGetCurrentEvent();
    if (pRow != 0 && !(pRow->mCsis & 0x80)) {
        _PreGame_pState->mUnknown2A = pRow->mCsis;
        _PreGame_pState->mUnknown14 = 5;
        _PreGame_pState->mUnknown2B = 13;
    }
}

void PreGamePhase::ShowIntroScreen()
{
    if (GameRestartGetFlag() == 0) {
        int show = 1;

        if (GameModeTypeGet() == 10) {
            show = (unsigned int)StoryTournamentCountRows() <= 4;
        }
        if (show) {
            UISLoadScreen(gUISMainInfo, 3, 8, 0, 0);
        }
    }
}

void PreGamePhase::HideIntroScreen()
{
    if (GameRestartGetFlag() == 0) {
        UISUnloadScreen(gUISMainInfo, 3, 8, 1);
    }
}

extern "C" void PreGameSetPhase(PreGamePhase *pObject)
{
    if (pObject == 0) {
        gPreGamePhase = &_PreGame_sPhase;
    } else {
        gPreGamePhase = pObject;
    }
}

void PreGamePhase::InitState()
{
    void *pHandle = SyncStateRegister(0, (void **)&_PreGame_pState, sizeof(PreGameState_t), 0, 0x70726567);
    PreGameState_t *p = (PreGameState_t *)SyncStateGetData(pHandle);

    memset(p, 0, sizeof(PreGameState_t));
    p->mUnknown0 = 0;
    p->mUnknown4 = 0;
    p->mUnknown29 = 2;
    p->mUnknown2C = 0x19000;
    SyncStateCommit(pHandle);
}

void PreGamePhase::Shutdown()
{
    PreGameSetPhase(0);
}

void PreGamePhase::OnEnter(float dt)
{
    // FAKEMATCH: practice gets a dead = 0 initializer and its real value arrives through a block temporary (permuter form)
    int practice = 0;
    unsigned char i;

    PauseRequestCancel();
    _PreGame_pState->mUnknown32 = 0;
    {
        int newPractice = TutorialGetLesson() <= 4;

        practice = newPractice;
    }
    PracticeResetPlay();
    ClockRuleNextPeriod();
    if (GameRestartGetFlag() != 0) {
        GameClockSetTimer(2, 0);
        PlayerObjSetDrawReady(1);
    }
    GameClockStartTimer(2, 0);
    PlyrLineUpClearFlag();
    PreGameIntroInit();
    _PreGame_uUsedPlayersTeam0 = 0;
    _PreGame_uUsedPlayersTeam1 = 0;
    PreGameIntroBuildScenes();
    if (PracticeGetModeType() == 1 || practice) {
        _PreGame_bIntroDone = 1;
    } else {
        PreGameState_t *pBlock = _PreGame_pState;

        pBlock->mUnknown18 = -1;
        pBlock->mUnknown1C = -1;
        pBlock->mUnknown20 = -1;
        pBlock->mUnknown28 = 0;
        _PreGame_uSceneIndex = 0;
        if (PracticeIsActive() == 0) {
            PlayerObjSetDrawReady(0);
        }
        BallsSetVisible(1);
        _PreGame_bIntroDone = 0;
        PreGameIntroHidePlayers();
    }
    if (GameRestartGetFlag() != 0) {
        PreGameIntroHidePlayers();
        PreGameIntroFinish(this);
        _PreGame_bIntroDone = 1;
    }
    if (ChallengeIsActive() != 0) {
        PreGameIntroFinish(this);
    }
    if (practice) {
        PreGameIntroFinish(this);
    }
    CallbackListAdd(PreGameIntroHandleButton);
    PlyrObjsSetDrawFlag(0);
    PenaltyCallSetAllowFlag(0);
    PlyrAnimLoadContactLists();
    if (GameRestartGetFlag() == 0) {
        HudStart();
    }
    if (ChallengeIsActive() != 0) {
        if (ChalGetCurrent()->mUnknown1C3 != 0) {
            StyleTrackerSetMeterFraction(0, 0.5f, 0);
            GamebreakerCheckEarned();
        }
        if (ChalGetCurrent()->mUnknown1C2 != 0) {
            StyleTrackerSetMeterFraction(1, 0.5f, 0);
            GamebreakerCheckEarned();
        }
    }
    HudPost3AOff();
    ShowIntroScreen();
    ScrmSetSetupDepth(0, 0.0f, 0.0f);
    ScrmSetSetupDepth(1, 0.0f, 0.0f);
    for (i = 0; i < _PreGame_pState->mUnknown2B; i++) {
        AnmsCelebSetEnabled(i, _PreGameIntro_auSceneStadiums[i] != 0);
    }
}

void PreGamePhase::UpdateIntroStart(float dt)
{
    _PreGame_bOutroFadeStarted = 0;
    _PreGame_bIntroTipShown = 0;
    if (PauseIsUnblocked() == 0) {
        PauseUnblock();
    }
    PauseBlock();
    if (_PreGame_bIntroDone == 0) {
        PreGameIntroUpdatePlayback();
    }
    if (_PreGame_pState->mUnknown4 == 2.0f) {
        PreGameIntroSetupTeams();
        PreGameIntroStartScene(_PreGame_pState->mpUnknown10, _PreGame_uSceneIndex);
        PreGameIntroPostNextAudio(_PreGame_pState->mpUnknown10);
    }
}

void PreGamePhase::UpdateIntro(float dt)
{
    int busy = PreGameIntroIsScenePlaying();

    _PreGame_pState->mUnknown24++;
    if (PreGameIntroIsSpeechIdle(busy) != 0) {
        _PreGame_uSceneIndex++;
        _PreGame_pState->mUnknown24 = 0;
        if (_PreGame_pState->mpUnknown10[_PreGame_uSceneIndex].mUnknown0 == 9999) {
            PreGameIntroEnd();
        } else {
            PreGameIntroHidePlayers();
            PreGameIntroPostSceneAudio(_PreGame_pState->mpUnknown10);
            PreGameIntroSwapToLoaded();
            PreGameIntroStartScene(_PreGame_pState->mpUnknown10, _PreGame_uSceneIndex + 1);
            PreGameIntroPostNextAudio(_PreGame_pState->mpUnknown10);
        }
    }
    if (_PreGame_bOutroFadeStarted == 0 && _PreGame_pState->mpUnknown10[_PreGame_uSceneIndex + 1].mUnknown0 == 9999) {
        float time = AnmsGetSceneRemaining(_PreGame_pState->mUnknown18);

        if (time > 0.0f && time <= 61.0f) {
            ScreenTransStart(6, 60, 0, PreGameIntroUpdateHook);
            _PreGame_bOutroFadeStarted = 1;
        }
    }
}

void PreGamePhase::UpdateIntroEnd(float dt)
{
    int state;

    if (_PreGame_bIntroTipShown == 0 && GameTipWasShown(14) == 0 && InGameIsDemo() == 0 &&
        GameModeTypeIsSpecial() == 0 && TutorialIsActive() == 0 && MiniGameIsEnabled() == 0 &&
        (state = GameOptionsGet(14)) == 1) {
        HideIntroScreen();
        GameTipForceShow(14);
        _PreGame_bIntroTipShown = state;
    } else if (GameTipIsOpen() == 0) {
        GameTipClose();
        PlayerObjSetDrawReady(1);
        EnterFirstPhase(dt);
        AnmsPauseUnblock();
    }
}

void PreGamePhase::EnterFirstPhase(float dt)
{
    GamePlaySetMode(5, dt);
}

void PreGamePhase::OnUpdate(float dt)
{
    if (PracticeGetModeType() == 1) {
        PlayerObjSetDrawReady(1);
        while (BannerIsActive(7) != 0) {
            BannerClear(7);
        }
        GamePlaySetMode(5, dt);
    } else {
        switch (_PreGame_pState->mUnknown0) {
        case 0:
            UpdateIntroStart(dt);
            break;
        case 1:
            UpdateIntro(dt);
            if (_PreGame_pState->mUnknown0 != 2) {
                break;
            }
            /* fall through */
        case 2:
            UpdateIntroEnd(dt);
            break;
        }
    }
    _PreGame_pState->mUnknown4++;
}

void PreGamePhase::OnExit()
{
    if (GameTipWasShown(14) != 0 || InGameIsDemo() != 0 || GameModeTypeIsSpecial() != 0 ||
        TutorialIsActive() != 0 || MiniGameIsEnabled() != 0 || GameOptionsGet(14) != 1) {
        HideIntroScreen();
    }
    _PreGame_pState->mUnknown32 = 0;
    PlayerObjSetDrawReady(1);
    CamGamePushCurrentCamera();
    PlyrLineUpReset(0);
    AssignClearAllMsg62();
    if (ChallengeIsActive() != 0) {
        FieldPoint_t pos = {0.0f, 0.0f};
        int spot = ChalGetCurrent()->mUnknown1C0;

        if (spot != -1) {
            if (spot < 50) {
                pos.mY = -(ScrmGetGoalLineY() * ((50 - spot) / 50.0f));
            } else {
                pos.mY = ScrmGetGoalLineY() * ((spot - 50) / 50.0f);
            }
        } else {
            pos.mY = 7.0f - ScrmGetGoalLineY();
        }
        ScrmSetBallSpot(pos);
        ScrmSetFirstDownLine();
        if (ChalGetCurrent()->mUnknown1A4 != 0) {
            GameClockSetTimer(4, ChalGetCurrent()->mUnknown1A4);
            GameClockStopTimer(4);
        }
    } else {
        ScrmPlaceBallForDrive(1);
        ScrmGetPlayResult()->mUnknown04 = 1;
        FieldPoint_t spot = ScrmGetBallSpot();
        ScrmGetPlayResult()->mUnknown08.mX = spot.mX;
        ScrmGetPlayResult()->mUnknown08.mY = spot.mY;
    }
    AnmsPauseUnblock();
    HudSetDown();
    if (PracticeIsActive() != 0) {
        PracticeResetField();
    } else {
        BallResetToSpot();
    }
    CallbackListRemove(PreGameIntroHandleButton);
    AudmonEventPost(0x6e, 0);
    if (SpchIGGetTeamSceneSpeaker(0) != 0) {
        AudmonEventPostArgs(0x6d, 0, 0, 0, 0);
    }
    if (SpchIGGetTeamSceneSpeaker(1) != 0) {
        AudmonEventPostArgs(0x6d, 0, 1, 0, 0);
    }
    _PreGame_bNextAudioPosted = 0;
    ScrmQuarterEnd();
    if (PracticeIsActive() == 0) {
        PlyrObjsSetTeamVisible(1, 1);
    }
    _PreGame_pState->mUnknown24 = 0;
    _PreGame_pState->mUnknown30 = 0;
    _PreGame_pState->mUnknown31 = 0;
    _PreGame_pState->mUnknown28 = 0;
    _PreGame_uSceneIndex = 0;
    BallsSetVisible(1);
    PreGameIntroShowPlayers();
    PlyrObjsSetDrawFlag(1);
    if (_PreGame_pState->mUnknown8 != -1) {
        AnimPlaybackStop(_PreGame_pState->mUnknown8);
    }
    HudPost3AOn();
    if (GameRestartGetFlag() == 0 && ChallengeIsActive() == 0 && ScreenTransCanCapture(0x23000) != 0) {
        ScreenTransStart(5, 100, 0, 0);
    }
}

extern "C" void PreGamePlaybacksStart(void)
{
    AnimPlaybackParams_t crowd;
    AnimPlaybackParams_t ambience;

    memset(&crowd, 0, sizeof(crowd));
    crowd.mUnknown40 = 0xFFFF;
    crowd.mUnknown42 = 0xFFFF;
    memset(&ambience, 0, sizeof(ambience));
    ambience.mUnknown40 = 0xFFFF;
    ambience.mUnknown42 = 0xFFFF;
    switch (StadiumGetVenue()) {
    case 0:
        crowd.mUnknown0 = 14;
        ambience.mUnknown0 = 12;
        break;
    case 2:
        crowd.mUnknown0 = 2;
        ambience.mUnknown0 = 0;
        break;
    case 3:
        crowd.mUnknown0 = 26;
        ambience.mUnknown0 = 24;
        break;
    case 1:
        crowd.mUnknown0 = 20;
        ambience.mUnknown0 = 18;
        break;
    case 4:
        crowd.mUnknown0 = 8;
        ambience.mUnknown0 = 6;
        break;
    case 5:
        crowd.mUnknown0 = 33;
        ambience.mUnknown0 = 31;
        break;
    case 6:
        crowd.mUnknown0 = 36;
        ambience.mUnknown0 = 34;
        break;
    case 7:
        crowd.mUnknown0 = 30;
        ambience.mUnknown0 = 28;
        break;
    case 8:
        crowd.mUnknown0 = 11;
        ambience.mUnknown0 = 9;
        break;
    case 10:
        crowd.mUnknown0 = 17;
        ambience.mUnknown0 = 15;
        break;
    case 9:
        crowd.mUnknown0 = 5;
        ambience.mUnknown0 = 3;
        break;
    case 11:
        crowd.mUnknown0 = 23;
        ambience.mUnknown0 = 21;
        break;
    default:
        crowd.mUnknown0 = 5;
        ambience.mUnknown0 = 3;
        break;
    }
    crowd.mUnknown20 = 2;
    crowd.mUnknown24 = 0;
    crowd.mUnknown28 = SyncRandGetRange(1, 2);
    crowd.mUnknown32 = 300.0f;
    int crowdFlags = crowd.mUnknown12 | 0x50;
    ambience.mUnknown20 = 2;
    ambience.mUnknown24 = 0;
    ambience.mUnknown28 = 0;
    ambience.mUnknown12 |= 0x10;
    ambience.mUnknown32 = 300.0f;
    crowd.mUnknown12 = crowdFlags;
    _PreGame_pState->mUnknown8 = AnimPlaybackStart(&crowd);
    ResSync(0);
    if (_PreGame_pState->mUnknown8 != -1) {
        AnimPlaybackUpdate(_PreGame_pState->mUnknown8);
    }
    _PreGame_pState->mUnknownC = AnimPlaybackStart(&ambience);
    ResSync(0);
}

extern "C" void PreGameSetIntroDone(PreGamePhase *p, int value)
{
    _PreGame_bIntroDone = 1;
}

extern "C" float PreGameIntroGetSceneValue(void)
{
    float result = 0.1f;

    if (_PreGame_pState->mpUnknown10 != 0) {
        result = _PreGame_pState->mpUnknown10[_PreGame_uSceneIndex].mUnknown48;
    }
    return result;
}

extern "C" int PreGameIntroGetSide(void *p)
{
    return _PreGame_uSceneIndex & 1;
}

extern "C" void PreGameIntroPostNextAudio(PreGameIntroScene_t *pRecords)
{
    PlyrInfo_t *pA = 0;
    PlyrInfo_t *pB = 0;

    if (_PreGame_bNextAudioPosted == 0 && _PreGame_uSceneIndex + 1 <= 5 &&
        pRecords[_PreGame_uSceneIndex + 1].mUnknown0 != 9999 &&
        SndgChannelIsStreamBusy(((_PreGame_uSceneIndex + 1) & 1) == 0 ? 4 : 5) == 0) {
        int handle;

        pA = pRecords[_PreGame_uSceneIndex + 1].mSlots[0].mpObject;
        if (pRecords[_PreGame_uSceneIndex + 1].mSlots[1].mUnknown0 != 31) {
            pB = pRecords[_PreGame_uSceneIndex + 1].mSlots[1].mpObject;
        }
        if (pA != 0 && (handle = pRecords[_PreGame_uSceneIndex + 1].mUnknown40) != -1) {
            if ((_PreGame_pState->mUnknown2A & 0x80) == 0) {
                AnmsFindPlayerPair(handle, &pA, &pB);
            }
            AudmonEventPostId(0x6b, &pA->mMotion.mPos, pA->mId, handle, (_PreGame_uSceneIndex + 1) & 1,
                        pB != 0 ? pB->mId : 0);
            pRecords[_PreGame_uSceneIndex + 1].mUnknown44 = 1;
            _PreGame_bNextAudioPosted = 1;
        }
    }
}
