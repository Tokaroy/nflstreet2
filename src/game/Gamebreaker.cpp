// Gamebreaker.cpp: the Gamebreaker meter, firing, boosts, its cut-scene and the
// level-2 scripted scene.


extern "C" void GamebreakerSetTutorialHud(int value)
{
    if (TutorialIsActive() && (value == 0 || _Gamebreaker_apTeamState[0]->mUnknown68 != 2 || _Gamebreaker_apTeamState[1]->mUnknown68 != 2)) {
        TutorialSetHudVisible(value);
    }
}

extern "C" PlyrInfo_t *GamebreakerPickCinemaPlayer(int team)
{
    PlyrInfo_t *p = 0;
    unsigned int count = ScrmGetActivePlayerCount(team);
    unsigned char i;

    if (team == ScrmGetOffenseTeam()) {
        PlayBookPlay_t *pRecord = PlayBookGetPlay(team);

        for (i = 0; i < count; i++) {
            p = PlyrGet(team, i);
            if (pRecord->mUnknownC == p->mIdBytes[1]) {
                break;
            }
        }
        if (p != 0 && p->mUnknown9[2] != 1) {
            p = 0;
        }
    } else if (PlyrCtrlGetTeamPad(team) != 0xFF) {
        int index = PlyrCtrlGetTeamPad(team);

        if (index != 0xFF) {
            for (i = 0; i < count; i++) {
                p = PlyrGet(team, i);
                if (p->mUnknown8 == index) {
                    break;
                }
            }
        }
    }
    if (p == 0) {
        p = PlyrGet(team, SyncRandGetRange(0, count));
    }
    return p;
}

extern "C" void GamebreakerGetPlayers(int team, PlyrInfo_t **ppOut)
{
    int mode = GamePlayGetMode();
    PlyrInfo_t *pFirst;
    PlyrInfo_t *pSecond;
    Ball_t *pBall;
    int ref;

    if (GamebreakerSceneIsRunning() != 0 || (mode != 3 && (mode != 2 || GamebreakerIsCutscenePlaying() != 0))) {
        ppOut[0] = ppOut[1] = 0;
        return;
    }
    if (PlyrCtrlGetTeamPad(team) != 0xFF) {
        ppOut[0] = PlyrCtrlGetPadPlayer(PlyrCtrlGetTeamPad(team));
        if (PlyrCtrlFindOtherTeamPad(team) != 0xFF) {
            ppOut[1] = PlyrCtrlGetPadPlayer(PlyrCtrlFindOtherTeamPad(team));
        } else {
            ppOut[1] = 0;
        }
    } else {
        pBall = BallGetCurrent();
        if (team == 0) {
            ref = TurboGetRef(0, 0);
            pFirst = PlyrRefGetPlayer(&ref);
            ref = TurboGetRef(0, 1);
            pSecond = PlyrRefGetPlayer(&ref);
        } else {
            ref = TurboGetRef(1, 0);
            pFirst = PlyrRefGetPlayer(&ref);
            ref = TurboGetRef(1, 1);
            pSecond = PlyrRefGetPlayer(&ref);
        }
        if (ScrmGetOffenseTeam() == team && BallGetCurrentHolder() != 0) {
            ppOut[0] = BallGetCurrentHolder();
            if (pFirst != 0 && pFirst != ppOut[0]) {
                ppOut[1] = pFirst;
            } else if (pSecond != 0 && pSecond != ppOut[0]) {
                ppOut[1] = pSecond;
            } else {
                ppOut[1] = 0;
            }
        } else if (pFirst == 0 && pSecond == 0) {
            ppOut[0] = ppOut[1] = 0;
        } else if (pFirst == 0) {
            ppOut[0] = pSecond;
            ppOut[1] = pFirst;
        } else if (pSecond == 0) {
            ppOut[0] = pFirst;
            ppOut[1] = pSecond;
        } else {
            Vec3_t delta;
            Vec3_t ballPos;
            float distance;

            BallGetPosition(pBall, &ballPos);
            Vec3Sub(&delta, &pFirst->mMotion.mPos, &ballPos);
            distance = Vec2Magnitude(&delta);
            Vec3Sub(&delta, &pSecond->mMotion.mPos, &ballPos);
            if (distance < Vec2Magnitude(&delta)) {
                ppOut[0] = pFirst;
                ppOut[1] = pSecond;
            } else {
                ppOut[0] = pSecond;
                ppOut[1] = pFirst;
            }
        }
        if (PlyrCtrlFindOtherTeamPad((team + 1) & 1) == 0xFF) {
            ppOut[1] = 0;
        }
    }
}

extern "C" int GamebreakerTypeToEffectMask(int value)
{
    switch (value) {
    case 0:
        return 1;
    case 1:
        return 2;
    case 2:
    default:
        return 16;
    }
}

extern "C" void GamebreakerRefreshRatings(void)
{
    unsigned char team;

    for (team = 0; team <= 1; team++) {
        unsigned int count = ScrmGetTeamPlayerCount(team);
        unsigned char i;

        for (i = 0; i < count; i++) {
            PlyrInfo_t *p = PlyrGet(team, i);

            PlyrRestoreRatings((PlyrRatings_t *)p->mRatings, (PlyrRatings_t *)p->mUnknown3020);
            PlyrAdjustRatings(p->mRatings, team, i, &p->mUnknown2900);
        }
        GamebreakerBoostRatings(team);
    }
}

extern "C" unsigned char GamebreakerRollStrength(int team)
{
    int other = team == 0;
    int lead = ScrmGetTeamScore(team) - ScrmGetTeamScore(other);
    unsigned char level;
    signed char count;
    int step;

    for (level = 0; level <= 1 && lead <= _Gamebreaker_aiLeadLevels[level]; level++) {
    }
    count = level + 1;
    step = 1;
    if (SyncRandGetFloat(0) < 0.5f) {
        step = -1;
    }
    while (SyncRandGetFloat(0) < 0.3f) {
        count += step;
    }
    count = count > 0 ? (count > 3 ? 3 : count) : 1;
    return count;
}

extern "C" void GamebreakerApplyOffense(int team)
{
    _Gamebreaker_apTeamState[team]->mUnknown74[2] = 2;
    _Gamebreaker_apTeamState[team]->mUnknown74[0] = 2;
    _Gamebreaker_apTeamState[team]->mUnknown74[1] = 2;
    _Gamebreaker_apTeamState[team]->mUnknownA0 = _Gamebreaker_uOffenseLevel11;
    _Gamebreaker_apTeamState[team]->mUnknown74[5] = 2;
    _Gamebreaker_apTintedPlayers[team][0] = 0;
    _Gamebreaker_apTintedPlayers[team][1] = 0;
}

extern "C" void GamebreakerApplyDefense(int team)
{
    int other = (team + 1) & 1;

    _Gamebreaker_apTeamState[other]->mUnknown74[2] = 0;
    _Gamebreaker_apTeamState[other]->mUnknown74[0] = 0;
    _Gamebreaker_apTeamState[team]->mUnknown74[9] = 2;
    _Gamebreaker_apTeamState[team]->mUnknown74[8] = 2;
    _Gamebreaker_apTintedPlayers[team][0] = 0;
    _Gamebreaker_apTintedPlayers[team][1] = 0;
}

extern "C" void GamebreakerUpdateOffense(int team)
{
    PlyrInfo_t *pair[2];
    unsigned char i;
    PlyrObj_t *pObject;

    GamebreakerGetPlayers(team, pair);
    if (pair[0] == _Gamebreaker_apTintedPlayers[team][1] || pair[1] == _Gamebreaker_apTintedPlayers[team][0]) {
        PlyrInfo_t *pSwap = pair[1];

        pair[1] = pair[0];
        pair[0] = pSwap;
    }
    for (i = 0; i <= 1; i++) {
        if (_Gamebreaker_apTintedPlayers[team][i] != pair[i]) {
            if (_Gamebreaker_apTintedPlayers[team][i] != 0) {
                pObject = (PlyrObj_t *)_Gamebreaker_apTintedPlayers[team][i]->mpUnknown4;
                ParticleTrailClearTint(&pObject->mUnknown5188);
                ParticleTrailStopAfterimage(pObject);
            }
            _Gamebreaker_apTintedPlayers[team][i] = pair[i];
            if (_Gamebreaker_apTintedPlayers[team][i] != 0) {
                pObject = (PlyrObj_t *)_Gamebreaker_apTintedPlayers[team][i]->mpUnknown4;
                ParticleTrailSetTint(&pObject->mUnknown5188, 20.0f, 20.0f, 20.0f);
            }
        }
    }
    if (team == ScrmGetDefenseTeam()) {
        DbCursor cursor;

        DbCursorOpenTable(&cursor, 'KRBG', 'DIBG');
        if (GamebreakerFind(&cursor, _Gamebreaker_apTeamState[team]->mUnknown4, 0)) {
            GamebreakerRemoveOffense(team);
            GamebreakerRead(&cursor, _Gamebreaker_apTeamState[team]);
            _Gamebreaker_apTeamState[team]->mUnknown10 = 10000;
            _Gamebreaker_apApplyFns[_Gamebreaker_apTeamState[team]->mUnknown8](team);
        } else {
            GamebreakerDeactivate(team);
        }
        DbCursorClose(&cursor);
    }
    GamebreakerRefreshRatings();
}

extern "C" void GamebreakerUpdateDefense(int team)
{
    PlyrInfo_t *pair[2];
    unsigned char i;
    PlyrObj_t *pObject;

    GamebreakerGetPlayers(team, pair);
    if (pair[0] == _Gamebreaker_apTintedPlayers[team][1] || pair[1] == _Gamebreaker_apTintedPlayers[team][0]) {
        PlyrInfo_t *pSwap = pair[1];

        pair[1] = pair[0];
        pair[0] = pSwap;
    }
    for (i = 0; i <= 1; i++) {
        if (_Gamebreaker_apTintedPlayers[team][i] != pair[i]) {
            if (_Gamebreaker_apTintedPlayers[team][i] != 0) {
                pObject = (PlyrObj_t *)_Gamebreaker_apTintedPlayers[team][i]->mpUnknown4;
                ParticleTrailClearTint(&pObject->mUnknown5188);
                ParticleTrailStopAfterimage(pObject);
            }
            _Gamebreaker_apTintedPlayers[team][i] = pair[i];
            if (_Gamebreaker_apTintedPlayers[team][i] != 0) {
                pObject = (PlyrObj_t *)_Gamebreaker_apTintedPlayers[team][i]->mpUnknown4;
                ParticleTrailSetTint(&pObject->mUnknown5188, 20.0f, 20.0f, 20.0f);
            }
        }
    }
    if (team == ScrmGetOffenseTeam()) {
        DbCursor cursor;

        DbCursorOpenTable(&cursor, 'KRBG', 'DIBG');
        if (GamebreakerFind(&cursor, _Gamebreaker_apTeamState[team]->mUnknown4, 0)) {
            GamebreakerRemoveDefense(team);
            GamebreakerRead(&cursor, _Gamebreaker_apTeamState[team]);
            _Gamebreaker_apTeamState[team]->mUnknown10 = 10000;
            _Gamebreaker_apApplyFns[_Gamebreaker_apTeamState[team]->mUnknown8](team);
        } else {
            GamebreakerDeactivate(team);
        }
        DbCursorClose(&cursor);
    }
    GamebreakerRefreshRatings();
}

extern "C" void GamebreakerRemoveOffense(int team)
{
    unsigned int count;
    unsigned char i;

    _Gamebreaker_apTeamState[team]->mUnknown74[2] = 1;
    _Gamebreaker_apTeamState[team]->mUnknown74[0] = 1;
    _Gamebreaker_apTeamState[team]->mUnknown74[1] = 1;
    _Gamebreaker_apTeamState[team]->mUnknownA0 = 0;
    _Gamebreaker_apTeamState[team]->mUnknown74[5] = 1;
    count = ScrmGetTeamPlayerCount(team);
    for (i = 0; i < count; i++) {
        PlyrObj_t *pObject = (PlyrObj_t *)PlyrGet(team, i)->mpUnknown4;

        ParticleTrailClearTint(&pObject->mUnknown5188);
        ParticleTrailStopAfterimage(pObject);
    }
}

extern "C" void GamebreakerRemoveDefense(int team)
{
    int other = (team + 1) & 1;
    unsigned int count;
    unsigned char i;

    _Gamebreaker_apTeamState[other]->mUnknown74[2] = 1;
    _Gamebreaker_apTeamState[other]->mUnknown74[0] = 1;
    _Gamebreaker_apTeamState[team]->mUnknown74[9] = 1;
    _Gamebreaker_apTeamState[team]->mUnknown74[8] = 1;
    count = ScrmGetTeamPlayerCount(team);
    for (i = 0; i < count; i++) {
        PlyrObj_t *pObject = (PlyrObj_t *)PlyrGet(team, i)->mpUnknown4;

        ParticleTrailClearTint(&pObject->mUnknown5188);
        ParticleTrailStopAfterimage(pObject);
    }
}

extern "C" void GamebreakerStartCinematic(int team)
{
    AnmsSceneParams_t request;
    int none = 0;

    if (_Gamebreaker_iCinemaScene == -1) {
        memset(&request, 0, sizeof(request));
        request.mUnknown0 = team;
        request.mUnknown8 = 100;
        request.mUnknownE0.mUnknown0 = 1;
        request.mUnknownE0.mUnknown4.mWord = 1;
        request.mUnknownE0.mUnknown8.mWord = none;
        request.mUnknown4 = none;
        AnmsSetPinnedPlayer(0, (int)GamebreakerPickCinemaPlayer(ScrmGetOffenseTeam()));
        AnmsSetPinnedPlayer(1, (int)GamebreakerPickCinemaPlayer(ScrmGetDefenseTeam()));
        int handle = AnmsRequestScene(&request);

        _Gamebreaker_iCinemaScene = handle;
        if (handle != -1) {
            AnmsGetScene(handle);
        }
    }
}

extern "C" void GamebreakerBeginActivation(int team)
{
    _Gamebreaker_uActiveTeam = team;
    _Gamebreaker_bCutscenePlaying = 1;
    _Gamebreaker_bCinemaStarted = 0;
    PreSnapCloseMenus(gPreSnapPhase);
    GamebreakerSetTutorialHud(0);
    PlyrNameTagEnable(0);
}

extern "C" void GamebreakerPickCinemaSide(void)
{
    _Gamebreaker_uCinemaSide = SyncRandGetRange(0, 2);
}

extern "C" int GamebreakerSelectCinemaType(int team)
{
    int result = 8;
    int allowed = 1;

    if (MiniGameGetType() == 4) {
        allowed = 0;
    }
    if (team == ScrmGetOffenseTeam()) {
        if (ScrmGetGoalLineY() - ScrmGetBallSpot().mY < 10.0f) {
            if (allowed && AssignGetPlayFlag16()) {
                result = 5;
            } else if (AssignPlayHasSlots()) {
                result = 4;
            } else if (AssignIsPlayType11To18()) {
                result = 3;
            }
        } else if (allowed && AssignGetPlayFlag16()) {
            result = 2;
        } else if (AssignPlayHasSlots()) {
            result = 1;
        } else if (AssignIsPlayType11To18()) {
            result = 0;
        }
    } else if (AssignPlayHasSlots()) {
        result = 7;
    } else if (AssignIsPlayType11To18()) {
        result = 6;
    }
    return result;
}

extern "C" void GamebreakerBoostRatings(int team)
{
    if (GamebreakerIsActive(team)) {
        PlyrInfo_t *pair[2];
        unsigned char i;

        GamebreakerGetPlayers(team, pair);
        for (i = 0; i <= 1; i++) {
            if (pair[i] != 0) {
                switch (GamebreakerGetReadyType(team)) {
                case 0:
                    pair[i]->mRatings[0] = _Gamebreaker_fOffBoostRating0 * 255.0f;
                    pair[i]->mRatings[1] = _Gamebreaker_fOffBoostRating1 * 255.0f;
                    pair[i]->mRatings[2] = _Gamebreaker_fOffBoostRating2 * 255.0f;
                    pair[i]->mRatings[3] = _Gamebreaker_fOffBoostRating3 * 255.0f;
                    pair[i]->mRatings[4] = _Gamebreaker_fOffBoostRating4 * 255.0f;
                    pair[i]->mRatings[6] = _Gamebreaker_fOffBoostRating6 * 255.0f;
                    pair[i]->mRatings[7] = _Gamebreaker_fOffBoostRating7 * 255.0f;
                    break;
                case 1:
                    pair[i]->mRatings[0] = _Gamebreaker_fDefBoostRating0 * 255.0f;
                    pair[i]->mRatings[4] = _Gamebreaker_fDefBoostRating4 * 255.0f;
                    pair[i]->mRatings[8] = _Gamebreaker_fDefBoostRating8 * 255.0f;
                    pair[i]->mRatings[5] = _Gamebreaker_fDefBoostRating5 * 255.0f;
                    pair[i]->mRatings[9] = _Gamebreaker_fDefBoostRating9 * 255.0f;
                    break;
                }
            }
        }
    }
}

extern "C" void GamebreakerInit(void)
{
    unsigned char team;

    for (team = 0; team <= 1; team++) {
        void *pHandle = SyncStateRegister(0, (void **)&_Gamebreaker_apTeamState[team], sizeof(GamebreakerTeamState_t), 0, 'gbrk' + team);
        GamebreakerTeamState_t *pBlock = (GamebreakerTeamState_t *)SyncStateGetData(pHandle);
        unsigned int count;
        unsigned short index;
        unsigned char i;

        pBlock->mUnknown0 = 0;
        pBlock->mUnknown8 = 3;
        pBlock->mUnknownC = -1;
        for (i = 0; i <= 9; i++) {
            pBlock->mUnknown24[i] = -1;
            pBlock->mUnknown38[i] = -1;
        }
        pBlock->mUnknown58 = 1.0f;
        pBlock->mUnknown5C = 0;
        pBlock->mUnknown60 = 0;
        pBlock->mUnknown64 = 0;
        pBlock->mUnknown54 = 0;
        pBlock->mUnknown68 = 0;
        pBlock->mUnknown6C = 0;
        for (i = 0; i <= 10; i++) {
            pBlock->mUnknown74[i] = 1;
        }
        pBlock->mUnknownA0 = 0;
        count = ScrmGetTeamPlayerCount(team);
        for (index = 0; index < count; index++) {
            ParticleTrailSetTeamColor(PlyrGet(team, index));
        }
        SyncStateCommit(pHandle);
    }
    _Gamebreaker_iCinemaScene = -1;
    _Gamebreaker_bCutscenePlaying = 0;
    _Gamebreaker_uCinemaSide = 0;
    _Gamebreaker_bForceDisabled = 0;
    GamebreakerClearSavedStates();
    for (team = 0; team <= 1; team++) {
        AnmsCelebSetEnabled(_Gamebreaker_aCinematics[team][0], 1);
    }
    GamebreakerSceneAllocBuffers();
}

extern "C" void GamebreakerShutdown(void)
{
    if (_Gamebreaker_iCinemaScene != -1) {
        AnmsEndScene(_Gamebreaker_iCinemaScene);
        _Gamebreaker_iCinemaScene = -1;
    }
    _Gamebreaker_bCutscenePlaying = 0;
    GamebreakerSceneFreeBuffers();
}

extern "C" void GamebreakerUpdateActive(void)
{
    DbCursor cursor;
    unsigned char team;

    if (_Gamebreaker_bCutscenePlaying != 0) {
        GamebreakerSetTutorialHud(1);
    }
    _Gamebreaker_bCutscenePlaying = 0;
    _Gamebreaker_bCinemaStarted = 0;
    for (team = 0; team <= 1; team++) {
        if (_Gamebreaker_apTeamState[team]->mUnknown68 == 2) {
            _Gamebreaker_apTeamState[team]->mUnknown68 = 1;
        }
        if (_Gamebreaker_apTeamState[team]->mUnknown68 == 1) {
            if (_Gamebreaker_apTeamState[team]->mUnknown10 == 0) {
                if (ScrmGetOffenseTeam() != ScrmGetSnapOffense()) {
                    GamebreakerDeactivate(team);
                }
            } else if (_Gamebreaker_apTeamState[team]->mUnknown54 == 0) {
                GamebreakerDeactivate(team);
            } else {
                HudSetGameBreakerMeter(team, StyleTrackerGetMeterFraction(team), 0, 0);
            }
        }
        if ((_Gamebreaker_apTeamState[team]->mUnknown6C == 1 || _Gamebreaker_apTeamState[team]->mUnknown6C == 2)
            && ((_Gamebreaker_apTeamState[team]->mUnknown8 == 1 && team == ScrmGetOffenseTeam())
                || (_Gamebreaker_apTeamState[team]->mUnknown8 == 0 && team == ScrmGetDefenseTeam()))
            && _Gamebreaker_apTeamState[team]->mUnknown1C != 0) {
            DbCursorOpenTable(&cursor, 'KRBG', 'DIBG');
            if (GamebreakerFind(&cursor, _Gamebreaker_apTeamState[team]->mUnknown4, 0)) {
                GameTipClearTriggered(GamebreakerTypeToEffectMask(GamebreakerGetReadyType(team)), team);
                if (_Gamebreaker_apTeamState[team]->mUnknown68 != 0) {
                    _Gamebreaker_apRemoveFns[_Gamebreaker_apTeamState[team]->mUnknown8](team);
                }
                GamebreakerRead(&cursor, _Gamebreaker_apTeamState[team]);
                _Gamebreaker_apTeamState[team]->mUnknown10 = 10000;
                _Gamebreaker_apTeamState[team]->mUnknown58 = 1.0f;
                _Gamebreaker_apTeamState[team]->mUnknown64 = 0;
                if (_Gamebreaker_apTeamState[team]->mUnknown68 != 0) {
                    GamebreakerActivate(team);
                }
            } else {
                GamebreakerDeactivate(team);
            }
            DbCursorClose(&cursor);
            HudSetGameBreakerMeter(team, StyleTrackerGetMeterFraction(team), 0, 0);
            GameTipTrigger(GamebreakerTypeToEffectMask(GamebreakerGetReadyType(team)), team, 0);
        }
    }
}

extern "C" void GamebreakerActivate(int team)
{
    int other = team == 0;

    if (_Gamebreaker_apTeamState[team]->mUnknown6C == 1 || _Gamebreaker_apTeamState[team]->mUnknown6C == 2) {
        GameTipMarkShown(GamebreakerTypeToEffectMask(GamebreakerGetReadyType(team)), team);
        HudHidePressPrompt(team);
        if (_Gamebreaker_apTeamState[team]->mUnknown68 == 0 && _Gamebreaker_apTeamState[other]->mUnknown68 != 2) {
            float mine = StyleTrackerGetMeterFraction(team);
            float theirs = StyleTrackerGetMeterFraction(other);

            TutorialSetMoveDone(34, 1);
            if (_Gamebreaker_apTeamState[team]->mUnknown6C == 2) {
                GamebreakerSceneQueue(GamebreakerSelectCinemaType(team));
                TutorialSetMoveDone(35, 1);
                if (_Gamebreaker_apTeamState[other]->mUnknown68 != 0) {
                    AudmonEventPostArgs(11, 0, 0, 0, 0);
                } else {
                    AudmonEventPostArgs(10, 0, team, 0, 0);
                }
            } else if (_Gamebreaker_apTeamState[other]->mUnknown68 == 0) {
                AudmonEventPostArgs(8, 0, team, 0, 0);
                SndgMusicWaitForStart(120);
            }
            _Gamebreaker_apTeamState[team]->mUnknown68 = _Gamebreaker_apTeamState[team]->mUnknown6C;
            _Gamebreaker_apTeamState[team]->mUnknown54 = mine * 2.0f * _Gamebreaker_apTeamState[team]->mUnknown10;
            if (_Gamebreaker_apTeamState[other]->mUnknown68 != 0) {
                if (theirs < mine) {
                    mine -= theirs;
                    theirs = 0.0f;
                    _Gamebreaker_apTeamState[team]->mUnknown54 = mine * 2.0f * _Gamebreaker_apTeamState[team]->mUnknown10;
                    StyleTrackerSetMeterFraction(team, mine, 0);
                    GamebreakerDeactivate(other);
                } else if (theirs > mine) {
                    theirs -= mine;
                    _Gamebreaker_apTeamState[other]->mUnknown54 = theirs * 2.0f * _Gamebreaker_apTeamState[other]->mUnknown10;
                    StyleTrackerSetMeterFraction(other, theirs, 0);
                    GamebreakerDeactivate(team);
                } else {
                    GamebreakerDeactivate(team);
                    GamebreakerDeactivate(other);
                }
                if (theirs < 0.5f) {
                    HudHidePressPrompt(other);
                }
            }
            GamebreakerBeginActivation(team);
        }
        if (_Gamebreaker_apTeamState[team]->mUnknown68 != 0) {
            int args[2];

            _Gamebreaker_apApplyFns[_Gamebreaker_apTeamState[team]->mUnknown8](team);
            GamebreakerRefreshRatings();
            args[0] = team;
            args[1] = 1;
            UISProcessHint(gUISMainInfo, 0x80000016, 2, args);
            if (TutorialIsActive() == 0 && team == ScrmGetDefenseTeam() && PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) == 0xFF) {
                PlyrInfo_t *p = PlyrFindByRole(ScrmGetOffenseTeam(), 0, 0);
                unsigned char side;

                if (p == 0) {
                    p = PlyrGet(ScrmGetOffenseTeam(), 0);
                }
                PlyrSnapperSetStore(p, 0, 0);
                PlayBookSelectAudible(ScrmGetOffenseTeam(), 0);
                PlayRealignTeam(ScrmGetOffenseTeam());
                PlayMotionReset();
                HotRtClearTeam(ScrmGetOffenseTeam());
                AssignPlayInfoInitSpot();
                PlyrRouteShowTeam(0, ScrmGetOffenseTeam());
                DefPredScoreGuess();
                for (side = 0; side <= 1; side++) {
                    PlayBookFormation_t *pRoster = PlayBookGetFormation(side);
                    unsigned int count = ScrmGetTeamPlayerCount(side);
                    unsigned char i;

                    for (i = 0; i < count; i++) {
                        PlyrInfo_t *pPlayer = PlyrGet(side, i);
                        unsigned char level;
                        unsigned char secondary;

                        PlaySetGetEntryRoles(pRoster, i, &level, &secondary);
                        pPlayer->mUnknown2914 = level;
                        PlyrRestoreRatings((PlyrRatings_t *)pPlayer->mRatings, (PlyrRatings_t *)pPlayer->mUnknown3020);
                        PlyrAdjustRatings(pPlayer->mRatings, side, i, &pPlayer->mUnknown2900);
                    }
                    GamebreakerBoostRatings(side);
                }
            }
        }
    }
}

extern "C" void GamebreakerDeactivate(int team)
{
    int args[4];

    if (_Gamebreaker_apTeamState[team]->mUnknown68 != 0) {
        _Gamebreaker_apRemoveFns[_Gamebreaker_apTeamState[team]->mUnknown8](team);
        if (_Gamebreaker_apTeamState[team]->mUnknown68 == 2) {
            AudmonEventPostArgs(12, 0, 0, 0, 0);
        } else if (_Gamebreaker_apTeamState[team == 0]->mUnknown68 == 0) {
            AudmonEventPostArgs(9, 0, team, 0, 0);
        }
    }
    _Gamebreaker_apTeamState[team]->mUnknown68 = 0;
    _Gamebreaker_apTeamState[team]->mUnknown6C = 0;
    _Gamebreaker_apTeamState[team]->mUnknown8 = 3;
    HudSetGameBreakerLevel(team, 0);
    HudSetGameBreakerHalf(team, 1);
    HudResetGameBreaker(team);
    args[0] = team;
    args[1] = 0;
    UISProcessHint(gUISMainInfo, 0x80000016, 2, args);
    StyleTrackerSetMeter(team, 0, 0);
    GamebreakerRefreshRatings();
    if (_Gamebreaker_bCutscenePlaying != 0) {
        GamebreakerSetTutorialHud(1);
    }
    GamebreakerRestoreScreenTint();
}

extern "C" void GamebreakerCheckEarned(void)
{
    DbCursor cursor;
    int row;
    int quiet = 0;
    unsigned char team;

    for (team = 0; team <= 1; team++) {
        if ((_Gamebreaker_apTeamState[team]->mUnknown6C == 0 && StyleTrackerGetMeterFraction(team) >= 0.5f) ||
            (_Gamebreaker_apTeamState[team]->mUnknown6C == 1 && StyleTrackerGetMeterFraction(team) >= 1.0f)) {
            GamebreakerTeamState_t *pBlock = _Gamebreaker_apTeamState[team];

            if (pBlock->mUnknown6C == 0) {
                pBlock->mUnknown5C++;
            } else if (pBlock->mUnknown6C == 1) {
                pBlock->mUnknown60++;
            }
            if (ScrmGetDown() != 6) {
                ScrmGetOffenseTeam();
            }
            DbCursorOpenTable(&cursor, 'KRBG', 'DIBG');
            GamebreakerRollStrength(team);
            if (team == ScrmGetOffenseTeam()) {
                GamebreakerFind(&cursor, 0, &row);
            } else {
                GamebreakerFind(&cursor, 1, &row);
            }
            GamebreakerRead(&cursor, _Gamebreaker_apTeamState[team]);
            DbCursorClose(&cursor);
            _Gamebreaker_apTeamState[team]->mUnknown10 = 10000;
            if (_Gamebreaker_iCinemaScene == -1) {
                GamebreakerPickCinemaSide();
                GamebreakerStartCinematic(_Gamebreaker_aCinematics[_Gamebreaker_uCinemaSide][0]);
            }
            if (StyleTrackerGetMeterFraction(team) >= 1.0f) {
                _Gamebreaker_apTeamState[team]->mUnknown6C = 2;
                HudSetGameBreakerLevel(team, 2);
            } else {
                _Gamebreaker_apTeamState[team]->mUnknown6C = 1;
                HudSetGameBreakerLevel(team, 1);
                if (StyleTrackerGetMeterFraction(team) >= 0.5f) {
                    HudSetGameBreakerHalf(team, 2);
                }
            }
            _Gamebreaker_apTeamState[team]->mUnknown58 = 1.0f;
            _Gamebreaker_apTeamState[team]->mUnknown64 = 0;
            HudSetGameBreakerMeter(team, StyleTrackerGetMeterFraction(team), 0, 0);
            GameTipTrigger(GamebreakerTypeToEffectMask(GamebreakerGetReadyType(team)), team, 0);
            if (ChallengeIsActive() != 0 &&
                ((team == 0 && ChalGetCurrent()->mUnknown1C3 != 0) ||
                 (team == 1 && ChalGetCurrent()->mUnknown1C2 != 0))) {
                quiet = 1;
            }
            if (!quiet) {
                if (_Gamebreaker_apTeamState[team]->mUnknown6C == 1) {
                    AudmonEventPostArgs(22, 0, team, 0, 0);
                } else if (_Gamebreaker_apTeamState[team]->mUnknown6C == 2) {
                    AudmonEventPostArgs(23, 0, team, 0, 0);
                }
            }
        }
    }
}

extern "C" int GamebreakerGetLevelOneCount(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown5C;
}

extern "C" int GamebreakerGetLevelTwoCount(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown60;
}

extern "C" void GamebreakerResetCounts(void)
{
    unsigned char team;

    for (team = 0; team <= 1; team++) {
        _Gamebreaker_apTeamState[team]->mUnknown5C = 0;
        _Gamebreaker_apTeamState[team]->mUnknown60 = 0;
        _Gamebreaker_apTeamState[team]->mUnknown6C = 0;
    }
}

extern "C" int GamebreakerGetTimerFlag(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown74[7];
}

extern "C" int GamebreakerGetFumbleFlag(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown74[0];
}

extern "C" int GamebreakerGetReactFlag(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown74[3];
}

extern "C" int GamebreakerGetCatchFlag(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown74[5];
}

extern "C" int GamebreakerGetSpeedFlag(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown74[6];
}

extern "C" int GamebreakerGetEngageFlag(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown74[4];
}

extern "C" int GamebreakerGetPassFlag(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown74[1];
}

extern "C" int GamebreakerGetPursueFlag(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown74[2];
}

extern "C" int GamebreakerGetPickFlag(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown74[8];
}

extern "C" int GamebreakerGetShedFlag(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown74[9];
}

extern "C" void GamebreakerUpdateEffects(void)
{
    unsigned char team;

    for (team = 0; team <= 1; team++) {
        if (_Gamebreaker_apTeamState[team]->mUnknown68 != 0) {
            _Gamebreaker_apUpdateFns[_Gamebreaker_apTeamState[team]->mUnknown8](team);
        }
    }
}

extern "C" int GamebreakerIsCutscenePlaying(void)
{
    return _Gamebreaker_bCutscenePlaying;
}

extern "C" int GamebreakerUpdateCutscene(void)
{
    AnmsCharacter_t *pCharacter = 0;
    PlyrInfo_t *p;

    if (_Gamebreaker_iCinemaScene == -1) {
        if (_Gamebreaker_bCutscenePlaying != 0) {
            GamebreakerSetTutorialHud(1);
        }
        _Gamebreaker_bCutscenePlaying = 0;
        PlyrObjsSetDrawFlag(1);
        return _Gamebreaker_bCutscenePlaying;
    } else if (_Gamebreaker_bCinemaStarted == 0) {
        _Gamebreaker_bCinemaStarted = 1;
        PlyrObjsSetDrawFlag(0);
        pCharacter = AnmsGetScene(_Gamebreaker_iCinemaScene);
        if (_Gamebreaker_uCinemaSide <= 1) {
            pCharacter->mUnknown14[0] = GamebreakerPickCinemaPlayer(ScrmGetOffenseTeam());
            pCharacter->mUnknown14[1] = GamebreakerPickCinemaPlayer(ScrmGetDefenseTeam());
        } else if (PlyrCtrlGetTeamPad(_Gamebreaker_uActiveTeam) != 0xFF) {
            pCharacter->mUnknown14[0] = PlyrCtrlGetPadPlayer(PlyrCtrlGetTeamPad(_Gamebreaker_uActiveTeam));
            pCharacter->mUnknown14[1] = PlyrCtrlGetPadPlayer(PlyrCtrlFindOtherTeamPad(_Gamebreaker_uActiveTeam));
        } else {
            unsigned int count = ScrmGetTeamPlayerCount(_Gamebreaker_uActiveTeam);

            pCharacter->mUnknown14[0] =
                PlyrGet(_Gamebreaker_uActiveTeam, SyncRandGetRange(0, count));
            do {
                pCharacter->mUnknown14[1] =
                    PlyrGet(_Gamebreaker_uActiveTeam, SyncRandGetRange(0, count));
            } while (pCharacter->mUnknown14[0] == pCharacter->mUnknown14[1]);
        }
        pCharacter->mUnknownE0.mUnknown8.mWord = _Gamebreaker_uActiveTeam == ScrmGetOffenseTeam() ? 0 : 1;
        if (pCharacter->mUnknownE0.mUnknown8.mWord == 0) {
            (pCharacter->mUnknown14[0])->mpUnknown4->mUnknown20 |= 0x400;
            p = pCharacter->mUnknown14[0];
            AudmonEventPostId(128, &p->mMotion.mPos, p->mId, _Gamebreaker_aCinematics[_Gamebreaker_uCinemaSide][1], 0, 0);
        } else {
            (pCharacter->mUnknown14[1])->mpUnknown4->mUnknown20 |= 0x400;
            p = pCharacter->mUnknown14[1];
            AudmonEventPostId(128, &p->mMotion.mPos, p->mId, _Gamebreaker_aCinematics[_Gamebreaker_uCinemaSide][2], 0, 0);
        }
        _Gamebreaker_bSavedTrails = ParticleTrailSetEnabled(0);
    } else {
        pCharacter = AnmsGetScene(_Gamebreaker_iCinemaScene);
        if (AnmsUpdateScene(_Gamebreaker_iCinemaScene) == 0) {
            if (pCharacter->mUnknownE0.mUnknown8.mWord == 0) {
                (pCharacter->mUnknown14[0])->mpUnknown4->mUnknown20 &= ~0x400;
            } else {
                (pCharacter->mUnknown14[1])->mpUnknown4->mUnknown20 &= ~0x400;
            }
            GamebreakerEndCutscene();
        }
    }
    return _Gamebreaker_bCutscenePlaying;
}

extern "C" short GamebreakerAdjustRating(int team, int unused, int index, short value)
{
    int other = team == 0;
    short result = value;
    int found = 0;

    if (_Gamebreaker_apTeamState[team]->mUnknown68 != 0 && _Gamebreaker_apTeamState[team]->mUnknown24[index] != -1) {
        found = 1;
        result = _Gamebreaker_apTeamState[team]->mUnknown24[index] * 255 / 99;
    }
    if (_Gamebreaker_apTeamState[other]->mUnknown68 != 0 && _Gamebreaker_apTeamState[other]->mUnknown38[index] != -1) {
        if (found) {
            result = value;
        } else {
            result = _Gamebreaker_apTeamState[other]->mUnknown38[index] * 255 / 99;
        }
    }
    return result;
}

extern "C" unsigned char GamebreakerUpdateAiTrigger(int team)
{
    unsigned char result = 0;
    int a = ScrmIsNearWin(team);
    int b = ScrmIsOpponentNearWin(team);
    int state = _Gamebreaker_apTeamState[team]->mUnknown6C;

    if (state == 2) {
        if (ScrmGetDown() != 6 || a != 0 || b != 0) {
            result = 1;
        }
    } else if (state == 1) {
        if (b != 0 || a != 0 ||
            (GamebreakerIsActive(team == 0) && ScrmGetDown() != 6 && StyleTrackerGetMeterFraction(team) < 0.75f)) {
            result = 1;
        }
    }
    _Gamebreaker_apTeamState[team]->mUnknown64 = result;
    return result;
}

extern "C" int GamebreakerGetReadyId(int team)
{
    GamebreakerTeamState_t *pBlock = _Gamebreaker_apTeamState[team];
    int result = -1;

    if (pBlock->mUnknown6C == 1 || pBlock->mUnknown6C == 2) {
        result = pBlock->mUnknownC;
    }
    return result;
}

extern "C" int GamebreakerGetReadyType(int team)
{
    GamebreakerTeamState_t *pBlock = _Gamebreaker_apTeamState[team];
    int result = 3;

    if (pBlock->mUnknown6C == 1 || pBlock->mUnknown6C == 2) {
        result = pBlock->mUnknown8;
    }
    return result;
}

extern "C" int GamebreakerGetPlayMode(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown18;
}

extern "C" int GamebreakerIsActive(int team)
{
    int result = 1;

    if (_Gamebreaker_apTeamState[team]->mUnknown68 == 0) {
        result = 0;
    }
    return result;
}

extern "C" int GamebreakerIsLevelTwoActive(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown68 == 2;
}

extern "C" int GamebreakerIsEarned(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown6C == 1 || _Gamebreaker_apTeamState[team]->mUnknown6C == 2;
}

extern "C" int GamebreakerGetAiTrigger(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown64;
}

extern "C" int GamebreakerIsAllowed(int team)
{
    return 1;
}

extern "C" int GamebreakerAnyFlagCleared(void)
{
    int result = 0;
    unsigned char team;
    unsigned char i;

    for (team = 0; team <= 1; team++) {
        for (i = 0; i <= 10; i++) {
            if (_Gamebreaker_apTeamState[team]->mUnknown74[i] != 1) {
                result = 1;
            }
        }
    }
    return result;
}

extern "C" int GamebreakerIsPlayer(int team, PlyrInfo_t *p)
{
    PlyrInfo_t *pair[2];
    int result;

    GamebreakerGetPlayers(team, pair);
    result = 0;
    if (p == pair[0] || p == pair[1]) {
        result = 1;
    }
    return result;
}

// FAKEMATCH: invented body; only its constant pool is evidenced
extern "C" {
static float _StrippedReplaceOne(unsigned int u, float x)
{
    if (x == 1.0f)
        return (float)u;
    return x;
}
}

extern "C" void GamebreakerFadeScreenTint(void)
{
    unsigned char *pColor = (unsigned char *)StadiumGetGamebreakerTint();
    unsigned int color = (pColor[2] << 16) + (pColor[1] << 8) + pColor[0];
    float alpha = (unsigned int)pColor[3] * (1.0f / 255.0f);

    ScreenTintSetActive(0, 1);
    ScreenTintFadeTo(0, color, alpha, 60);
    ScreenTintSetMode(0, 1);
}

extern "C" void GamebreakerRestoreScreenTint(void)
{
    StadiumApplyScreenTint(StadiumGetVenue(), 60);
}

extern "C" void GamebreakerOnReplayEnter(void)
{
    StadiumApplyScreenTint(StadiumGetVenue(), 1);
}

extern "C" void GamebreakerOnReplayExit(void)
{
    if (_Gamebreaker_apTeamState[0]->mUnknown68 != 0 || _Gamebreaker_apTeamState[1]->mUnknown68 != 0) {
        unsigned char *pColor = (unsigned char *)StadiumGetGamebreakerTint();
        unsigned int color = (pColor[2] << 16) + (pColor[1] << 8) + pColor[0];
        float alpha = (unsigned int)pColor[3] * (1.0f / 255.0f);

        ScreenTintSetActive(0, 1);
        ScreenTintFadeTo(0, color, alpha, 1);
        ScreenTintSetMode(0, 1);
    }
}

extern "C" void GamebreakerSetDisabled(int value)
{
    _Gamebreaker_bForceDisabled = value;
}

extern "C" int GamebreakerIsDisabled(void)
{
    if (_Gamebreaker_bForceDisabled != 0) {
        return 1;
    }
    if (GameModeTypeGet() == 11 && TutorialGetLesson() == 4) {
        return 0;
    }
    if (GameModeTypeGet() == 7 || GameModeTypeGet() == 10) {
        switch (MiniGameGetType()) {
        case 0:
        case 1:
        case 2:
        case 3:
            return 1;
        }
        return 0;
    }
    if (GameOptionsGet(19) == 0) {
        return 1;
    }
    return GameOptionsGet(14) == 1;
}

extern "C" void GamebreakerEndCutscene(void)
{
    if (GamebreakerIsCutscenePlaying() != 0) {
        AnmsCharacter_t *pCharacter = AnmsGetScene(_Gamebreaker_iCinemaScene);

        ParticleTrailStopAfterimage((PlyrObj_t *)(pCharacter->mUnknown14[0])->mpUnknown4);
        ParticleTrailStopAfterimage((PlyrObj_t *)(pCharacter->mUnknown14[1])->mpUnknown4);
        AnmsEndScene(_Gamebreaker_iCinemaScene);
        if (SpchIGGetSceneSpeaker() != 0) {
            AudmonEventPostId(130, 0, 0, 0, 0, 0);
        }
        _Gamebreaker_iCinemaScene = -1;
        if (((_Gamebreaker_apTeamState[0]->mUnknown6C == 1 || _Gamebreaker_apTeamState[0]->mUnknown6C == 2) &&
             _Gamebreaker_apTeamState[0]->mUnknown68 == 0) ||
            ((_Gamebreaker_apTeamState[1]->mUnknown6C == 1 || _Gamebreaker_apTeamState[1]->mUnknown6C == 2) &&
             _Gamebreaker_apTeamState[1]->mUnknown68 == 0)) {
            GamebreakerStartCinematic(_Gamebreaker_aCinematics[_Gamebreaker_uCinemaSide][0]);
        }
        if (_Gamebreaker_bCutscenePlaying != 0) {
            GamebreakerSetTutorialHud(1);
        }
        _Gamebreaker_bCutscenePlaying = 0;
        _Gamebreaker_bCinemaStarted = 0;
        CamGameSelectCamera(0);
        CamGameSetModeAll(1);
        CamMainWarpToDest(CamGameGetCamera(5));
        PlyrObjsSetDrawFlag(1);
        if (InGameOverlayGetState() != 4) {
            InGameOverlayReset();
        }
        ParticleTrailSetEnabled(_Gamebreaker_bSavedTrails);
        if (_Gamebreaker_apTeamState[0]->mUnknown68 != 0 || _Gamebreaker_apTeamState[1]->mUnknown68 != 0) {
            GamebreakerFadeScreenTint();
        }
        PlyrNameTagEnable(1);
    }
}

/* Per-event records of GamebreakerOnEvent. */
static const GamebreakerAward_t _Gamebreaker_aAwards[27] = {
    {0, 0, 0, 0},
    {250, 250, 0, 1},
    {250, 250, 0, 1},
    {250, 250, 0, 1},
    {1000, 1000, 0, 1},
    {250, 0, 0, 1},
    {0, 0, 0, 0},
    {250, 0, 0, 1},
    {0, 100, 0, 1},
    {8000, 8000, 1, 1},
    {250, 250, 0, 1},
    {500, 500, 0, 1},
    {0, 0, 0, 1},
    {1000, 1000, 0, 1},
    {0, 0, 0, 0},
    {2500, 7500, 1, 1},
    {500, 500, 0, 1},
    {10000, 10000, 1, 0},
    {10000, 10000, 1, 0},
    {10000, 10000, 1, 0},
    {2000, 2000, 1, 0},
    {10000, 10000, 1, 0},
    {0, 0, 1, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {9000, 9000, 0, 1},
};

extern "C" void GamebreakerOnEvent(int event, int team, PlyrInfo_t *p)
{
    int other = team == 0;
    int isUser = team == ScrmGetSnapOffense();
    PlyrInfo_t *pair[2];
    unsigned int amount;
    float fraction;

    if (GamebreakerIsActive(team)) {
        if (p != 0 && _Gamebreaker_aAwards[event].mUnknown9 != 0) {
            GamebreakerGetPlayers(team, pair);
            if (GamebreakerSceneIsRunning() == 0 && (p == pair[0] || p == pair[1])) {
                ParticleTrailStartAfterimage((PlyrObj_t *)p->mpUnknown4);
                AudmonEventPost(14, &p->mMotion.mPos);
            }
        }
        if (isUser) {
            amount = _Gamebreaker_aAwards[event].mUnknown0 * 2.0f;
        } else {
            amount = _Gamebreaker_aAwards[event].mUnknown4 * 2.0f;
        }
        if (GamebreakerGetLevel(team) == 2) {
            amount = amount * 0.5f;
        }
        if (amount > _Gamebreaker_apTeamState[team]->mUnknown54) {
            amount = _Gamebreaker_apTeamState[team]->mUnknown54;
        }
        _Gamebreaker_apTeamState[team]->mUnknown54 -= amount;
        fraction = (float)_Gamebreaker_apTeamState[team]->mUnknown54 / (float)_Gamebreaker_apTeamState[team]->mUnknown10;
        StyleTrackerSetMeterFraction(team, 0.5f * fraction, 0);
        if (_Gamebreaker_apTeamState[team]->mUnknown54 == 0) {
            if (event == 9 || event == 14 || event == 16) {
                SndgEventSetMusicHold(1);
            }
            GamebreakerDeactivate(team);
        }
    }
    if (_Gamebreaker_aAwards[event].mUnknown8 != 0 && GamebreakerIsActive(other)) {
        if (_Gamebreaker_aAwards[event].mUnknown9 != 0) {
            GamebreakerGetPlayers(other, pair);
            if (GamebreakerSceneIsRunning() == 0 && (p == pair[0] || p == pair[1])) {
                ParticleTrailStartAfterimage((PlyrObj_t *)p->mpUnknown4);
                AudmonEventPost(14, &p->mMotion.mPos);
            }
        }
        if (!isUser) {
            amount = _Gamebreaker_aAwards[event].mUnknown0 * 2.0f;
        } else {
            amount = _Gamebreaker_aAwards[event].mUnknown4 * 2.0f;
        }
        if (GamebreakerGetLevel(other) == 2) {
            amount = amount * 0.5f;
        }
        if (amount > _Gamebreaker_apTeamState[other]->mUnknown54) {
            amount = _Gamebreaker_apTeamState[other]->mUnknown54;
        }
        _Gamebreaker_apTeamState[other]->mUnknown54 -= amount;
        fraction = (float)_Gamebreaker_apTeamState[other]->mUnknown54 / (float)_Gamebreaker_apTeamState[other]->mUnknown10;
        StyleTrackerSetMeterFraction(other, 0.5f * fraction, 0);
        if (_Gamebreaker_apTeamState[other]->mUnknown54 == 0) {
            if (event == 9 || event == 14 || event == 16) {
                SndgEventSetMusicHold(1);
            }
            GamebreakerDeactivate(other);
        }
    }
}

extern "C" int GamebreakerGetLevel(int team)
{
    return _Gamebreaker_apTeamState[team]->mUnknown6C;
}

extern "C" void GamebreakerDeactivateAll(void)
{
    int i;

    for (i = 0; i <= 1; i++) {
        unsigned char team = i;

        if (GamebreakerIsActive(team)) {
            GamebreakerDeactivate(team);
        }
    }
}

extern "C" void GamebreakerSaveStates(void)
{
    unsigned char team;

    for (team = 0; team <= 1; team++) {
        if (GamebreakerIsActive(team)) {
            _Gamebreaker_aiSavedState[team] = GamebreakerGetLevel(team);
        } else {
            _Gamebreaker_aiSavedState[team] = 0;
        }
    }
}

extern "C" void GamebreakerClearSavedStates(void)
{
    _Gamebreaker_aiSavedState[0] = 0;
    _Gamebreaker_aiSavedState[1] = 0;
}

extern "C" int GamebreakerGetSavedState(int team)
{
    return _Gamebreaker_aiSavedState[team];
}

extern "C" int GamebreakerGetActivatingTeam(void)
{
    return _Gamebreaker_uActiveTeam;
}

extern "C" void GamebreakerSceneNullHook(void)
{
}

extern "C" int GamebreakerSceneRequestLoad(int a, int b, char *pBuffer, int size)
{
    AnmsSceneParams_t request;

    memset(&request, 0, sizeof(request));
    request.mUnknown0 = b;
    request.mUnknown8 = 0x24;
    request.mUnknownE0.mUnknown0 = 1;
    request.mUnknownE0.mUnknown4.mWord = 0;
    request.mUnknownE0.mUnknown8.mWord = 0;
    request.mUnknown4 = a;
    return AnmsStartScene(&request, pBuffer, 0x19800);
}

extern "C" void GamebreakerSceneAssignCast(unsigned int step)
{
    unsigned int i;

    AnmsClearPinnedPlayers();
    for (i = 0; i <= 1; i++) {
        int isOffense = i == ScrmGetOffenseTeam();
        unsigned int j = 0;
        unsigned int count = ScrmGetTeamPlayerCount((unsigned char)i);

        FormationLineupFetchUser(PlayBookGetTeam((unsigned char)i)->mUnknown20.mUnknown14.mUnknown8.mUnknown4, i);
        for (; j < count; j++) {
            PlyrInfo_t *p = PlyrGet((unsigned char)i, j);
            int slot = FormationLineupFindSlot(p->mUnknown2908, isOffense);

            if (MiniGameIsEnabled() != 0 && MiniGameGetType() == 4) {
                if (_GamebreakerScene_sState.mUnknown0 == 7) {
                    AnmsSetPinnedPlayer(AnmsGetPinnedTagIndex(_Gamebreaker_aPinTagsScene7[slot]), (int)p);
                } else if (_GamebreakerScene_sState.mUnknown0 == 4) {
                    if (step > 1) {
                        AnmsSetPinnedPlayer(AnmsGetPinnedTagIndex(_Gamebreaker_aPinTagsScene4Late[slot]), (int)p);
                    } else {
                        AnmsSetPinnedPlayer(AnmsGetPinnedTagIndex(_Gamebreaker_aPinTagsScene4[slot]), (int)p);
                    }
                } else {
                    AnmsSetPinnedPlayer(AnmsGetPinnedTagIndex(_Gamebreaker_aPinTagsMiniGame[slot]), (int)p);
                }
            } else {
                AnmsSetPinnedPlayer(AnmsGetPinnedTagIndex(_Gamebreaker_aPinTags[slot]), (int)p);
            }
        }
    }
}

extern "C" int GamebreakerSceneStartStep(void)
{
    int changed = 0;

    if (MiniGameGetType() == 4 && _GamebreakerScene_sState.mUnknown0 == 4) {
        changed = _GamebreakerScene_sState.mUnknown4 > 1;
    }
    if (_GamebreakerScene_sState.mUnknown4 == 0 || changed) {
        GamebreakerSceneAssignCast(_GamebreakerScene_sState.mUnknown4);
    }
    AnmsCastStartedScene(_GamebreakerScene_sState.mUnknown14[_GamebreakerScene_sState.mUnknownC]);
    if (GamebreakerSceneIsStepReady() == 0) {
        AnmsWaitSceneLoad((unsigned char)_GamebreakerScene_sState.mUnknown14[_GamebreakerScene_sState.mUnknownC]);
    }
    return AnmsUpdateScene(_GamebreakerScene_sState.mUnknown14[_GamebreakerScene_sState.mUnknownC]);
}

extern "C" void GamebreakerSceneResetPlayerStates(void)
{
    unsigned char team;

    for (team = 0; team <= 1; team++) {
        unsigned int i = 0;
        unsigned int count = ScrmGetTeamPlayerCount(team);

        for (; i < count; i++) {
            PlyrInfo_t *p = PlyrObjsFindPlayer((ObjModel_t *)PlyrObjsGetBySide(team, i));
            PlyrStateMsg_t message;

            PlyrStateQueueExitAndClear(0, p->mpState, p);
            memset(&message, 0, sizeof(message));
            message.mId = 0;
            PlyrStateQueueSet(0, p->mpState, &message, p);
        }
    }
}

extern "C" void GamebreakerSceneAllocBuffers(void)
{
    char *p = (char *)MemAllocMem(0x33000, 0, 0);

    _GamebreakerScene_sState.mpUnknown24[0] = p;
    _GamebreakerScene_sState.mpUnknown24[1] = p + 0x19800;
    _GamebreakerScene_sState.mpUnknown2C = p;
}

extern "C" void GamebreakerSceneFreeBuffers(void)
{
    GamebreakerSceneEnd(0);
    MemFree(_GamebreakerScene_sState.mpUnknown2C);
    _GamebreakerScene_sState.mpUnknown2C = 0;
    _GamebreakerScene_sState.mpUnknown24[0] = 0;
    _GamebreakerScene_sState.mpUnknown24[1] = 0;
}

extern "C" int GamebreakerSceneIsQueued(void)
{
    return _GamebreakerScene_bQueued;
}

extern "C" void GamebreakerSceneQueue(int mode)
{
    unsigned int i;

    ReplayHandleCommand(gpReplay, 3, 0);
    ReplayHandleCommand(gpReplay, 1, 0);
    ReplayUpdate(gpReplay);
    _GamebreakerScene_sState.mUnknown4 = 0;
    _GamebreakerScene_bQueued = 1;
    _GamebreakerScene_sState.mUnknown8 = 0;
    _GamebreakerScene_sState.mUnknownC = 0;
    _GamebreakerScene_sState.mUnknown10 = 0;
    _GamebreakerScene_bStarted = 0;
    GamebreakerSceneNullHook();
    _GamebreakerScene_sState.mUnknown4 = 0;
    _GamebreakerScene_sState.mUnknown8 = 0;
    _GamebreakerScene_sState.mUnknownC = 0;
    _GamebreakerScene_sState.mUnknown10 = 0;
    _GamebreakerScene_sState.mUnknown0 = mode;
    for (i = 0; i <= 1; i++) {
        int id = _Gamebreaker_aSceneIds[mode][i];

        if (id != -1) {
            _GamebreakerScene_sState.mUnknown14[i] = GamebreakerSceneRequestLoad(1, id, _GamebreakerScene_sState.mpUnknown24[i], 0x19800);
            _GamebreakerScene_sState.mUnknown1C[i] = 1;
            _GamebreakerScene_sState.mUnknown8 = i;
            _GamebreakerScene_sState.mUnknown10 = i;
        }
    }
}

extern "C" void GamebreakerSceneEnd(int skipPlayerReset)
{
    if (_GamebreakerScene_bQueued != 0) {
        int lost = 0;
        unsigned int i;
        unsigned int step;
        Vec3_t pos;

        ReplayHandleCommand(gpReplay, 3, 0);
        ReplayHandleCommand(gpReplay, 1, 0);
        BallGetPosition(BallGetCurrent(), &pos);
        if (ScrmClassifyPosition((FieldPoint_t *)&pos, 0, 0) != 1) {
            lost = 1;
        }
        for (i = 0; i <= 1; i++) {
            if (_GamebreakerScene_sState.mUnknown1C[i] != 0) {
                if (AnmsIsSceneLoaded(_GamebreakerScene_sState.mUnknown14[i]) == 0) {
                    AnmsWaitSceneLoad((unsigned char)_GamebreakerScene_sState.mUnknown14[i]);
                }
                AnmsEndScene(_GamebreakerScene_sState.mUnknown14[i]);
                _GamebreakerScene_sState.mpUnknown24[i] = 0;
                _GamebreakerScene_sState.mUnknown1C[i] = 0;
            }
        }
        _GamebreakerScene_bQueued = 0;
        _GamebreakerScene_bStarted = 0;
        GamebreakerSceneResetCamera();
        if (skipPlayerReset == 0) {
            GamebreakerSceneHandOffBall();
        }
        for (step = 0; step <= 19; step++) {
            PlyrMgrUpdate();
            BallsProcessMotion(1.0f);
            PlyrMgrRunBrains(gFrameTimeScale);
            PlyrMgrUpdatePoses(gFrameTimeScale);
            PlyrMgrUpdateMotion(gFrameTimeScale);
            PlyrMgrUpdateSkeletons(gFrameTimeScale);
            BallsProcessStates(gFrameTimeScale);
            BallsProcessCollision(gFrameTimeScale);
        }
        if (TutorialIsActive()) {
            TutorialSetHudVisible(1);
        }
        if (lost) {
            ReplayHandleCommand(gpReplay, 2, 0);
        }
        CamGameResumeAll();
        HudPost3AOn();
        if (GamebreakerIsLevelTwoActive(0) || GamebreakerIsLevelTwoActive(1)) {
            AudmonEventPostArgs(13, 0, 0, 0, 0);
        }
    }
}

extern "C" int GamebreakerSceneIsStepReady(void)
{
    return AnmsIsSceneLoaded(_GamebreakerScene_sState.mUnknown14[_GamebreakerScene_sState.mUnknownC]);
}

extern "C" int GamebreakerSceneIsRunning(void)
{
    return _GamebreakerScene_bStarted;
}

extern "C" void GamebreakerSceneStart(void)
{
    HudPost3AOff();
    if (TutorialIsActive()) {
        TutorialSetHudVisible(0);
    }
    PlyrCtrlReleaseAll();
    GamebreakerSceneResetPlayerStates();
    GamebreakerSceneStartStep();
    _GamebreakerScene_bStarted = 1;
}

extern "C" int GamebreakerSceneUpdate(void)
{
    int result = AnmsUpdateScene(_GamebreakerScene_sState.mUnknown14[_GamebreakerScene_sState.mUnknownC]);

    if (result == 0) {
        AnmsStopCastAnims(_GamebreakerScene_sState.mUnknown14[_GamebreakerScene_sState.mUnknownC]);
        AnmsReleaseCastStates(_GamebreakerScene_sState.mUnknown14[_GamebreakerScene_sState.mUnknownC]);
        AnmsEndScene(_GamebreakerScene_sState.mUnknown14[_GamebreakerScene_sState.mUnknownC]);
        _GamebreakerScene_sState.mUnknown1C[_GamebreakerScene_sState.mUnknownC] = result;
        _GamebreakerScene_sState.mUnknownC = (_GamebreakerScene_sState.mUnknownC + 1) & 1;
        if (++_GamebreakerScene_sState.mUnknown4 <= 5 &&
            _Gamebreaker_aSceneIds[_GamebreakerScene_sState.mUnknown0][_GamebreakerScene_sState.mUnknown4] != -1) {
            _GamebreakerScene_sState.mUnknown8++;
            _GamebreakerScene_sState.mUnknown10 = (_GamebreakerScene_sState.mUnknown10 + 1) & 1;
            if (_GamebreakerScene_sState.mUnknown8 <= 5 &&
                _Gamebreaker_aSceneIds[_GamebreakerScene_sState.mUnknown0][_GamebreakerScene_sState.mUnknown8] != -1) {
                _GamebreakerScene_sState.mUnknown14[_GamebreakerScene_sState.mUnknown10] =
                    GamebreakerSceneRequestLoad(1, _Gamebreaker_aSceneIds[_GamebreakerScene_sState.mUnknown0][_GamebreakerScene_sState.mUnknown8],
                                _GamebreakerScene_sState.mpUnknown24[_GamebreakerScene_sState.mUnknown10], 0x19800);
                _GamebreakerScene_sState.mUnknown1C[_GamebreakerScene_sState.mUnknown10] = 1;
            }
            result = GamebreakerSceneStartStep();
        }
    }
    return result;
}

extern "C" void GamebreakerSceneResetCamera(void)
{
    CamGameSelectCamera(0);
    CamGameSetModeAll(1);
    CamMainWarpToDest(CamGameGetCamera(5));
}

extern "C" void GamebreakerSceneHandOffBall(void)
{
    PlyrInfo_t *pCarrier;
    PlyrInfo_t *p;
    PlyrStateMsg_t message;
    unsigned int i;
    unsigned int count;
    int team;
    int index;

    pCarrier = (PlyrInfo_t *)AnmsGetPinnedPlayer(AnmsGetPinnedTagIndex(_Gamebreaker_aSceneIds[_GamebreakerScene_sState.mUnknown0][6]));
    BallGiveToPlayer(BallGetCurrent(), pCarrier);
    pCarrier->mFlags &= ~4;

    team = ScrmGetDefenseTeam();
    count = ScrmGetTeamPlayerCount(team);
    for (i = 0; i < count; i++) {
        p = PlyrObjsFindPlayer((ObjModel_t *)PlyrObjsGetBySide(team, i));
        if (p != pCarrier) {
            p->mFlags &= ~4;
            if (p->mUnknown9[2] != 0) {
                if (p->mUnknown9[0] != 1) {
                    memset(&message, 0, sizeof(message));
                    message.mId = 11;
                    message.mUnknown1[0] = p->mUnknown9[0];
                    message.mUnknown1[1] = 15;
                    PlyrStateQueueSet(0, p->mpState, &message, p);
                    memset(&message, 0, sizeof(message));
                    message.mId = 2;
                    PlyrStateQueueInsertNext(0, p->mpState, &message, p);
                } else {
                    memset(&message, 0, sizeof(message));
                    message.mId = 2;
                    PlyrStateQueueSet(0, p->mpState, &message, p);
                }
            } else {
                MiniGameBenchPlayer(p);
            }
        }
    }

    team = ScrmGetOffenseTeam();
    count = ScrmGetTeamPlayerCount(team);
    for (i = 0; i < count; i++) {
        p = PlyrObjsFindPlayer((ObjModel_t *)PlyrObjsGetBySide(team, i));
        if (p != pCarrier) {
            p->mFlags &= ~4;
            if (p->mUnknown9[2] != 0) {
                if (p->mUnknown9[0] != 1) {
                    memset(&message, 0, sizeof(message));
                    message.mId = 11;
                    message.mUnknown1[0] = p->mUnknown9[0];
                    message.mUnknown1[1] = 15;
                    PlyrStateQueueSet(0, p->mpState, &message, p);
                    memset(&message, 0, sizeof(message));
                    message.mId = 33;
                    PlyrStateQueueInsertNext(0, p->mpState, &message, p);
                } else {
                    memset(&message, 0, sizeof(message));
                    message.mId = 33;
                    PlyrStateQueueSet(0, p->mpState, &message, p);
                }
            } else {
                MiniGameBenchPlayer(p);
            }
        }
    }

    memset(&message, 0, sizeof(message));
    message.mId = 1;
    PlyrStateQueueAppend(0, pCarrier->mpState, &message, pCarrier);
    PlyrCtrlRestoreForPlay();
    team = pCarrier->mIdBytes[2];
    index = PlyrCtrlGetTeamPad(team);
    if (index != 0xFF && pCarrier->mUnknown8 == 0xFF) {
        PlyrCtrlAssignPad(pCarrier, index);
    }
    index = PlyrCtrlGetTeamPad(team == 1 ? 0 : 1);
    if (index != 0xFF) {
        PlyrCtrlSwitchToBall(index);
    }
    PlyrStarSetShown(1, 1);
}

extern "C" void GamebreakerScenePostEvent(int event, PlyrInfo_t *p)
{
    GameEventRecord_t *pRecord;

    if (event == 17 || event == 18) {
        return;
    }
    GamebreakerOnEvent(event, p->mIdBytes[2], p);
    pRecord = GameEventNewRecord();
    PlyrRefSetPlayer(p, &pRecord->mUnknown0);
    pRecord->mUnknownC = p->mMotion.mPos.mX;
    pRecord->mUnknown10 = p->mMotion.mPos.mY;
    switch (event) {
    case 5:
        ScrmSetPlayFlag(13, 1);
        ScrmSetPlayFlag(1, 0);
        pRecord->mUnknown14 = event;
        pRecord->mUnknown16 = 0x99;
        pRecord->mUnknown4 = 0;
        pRecord->mUnknown8 = 0;
        GameEventCommit();
        break;
    case 23:
        ScrmSetPlayFlag(1, 1);
        pRecord->mUnknown14 = 8;
        GameEventCommit();
        AudmonEventPostId(30, &p->mMotion.mPos, p->mId, 1, 1, 0);
        break;
    case 25:
        pRecord->mUnknown14 = 4;
        GameEventCommit();
        break;
    case 6:
        pRecord->mUnknown14 = event;
        pRecord->mUnknown4 = 2;
        GameEventCommit();
        break;
    case 9:
        ScrmSetPlayFlag(19, 1);
        ScrmSetPlayFlag(4, 0);
        ScrmChangePossession(0);
        pRecord = GameEventNewRecord();
        PlyrRefSetPlayer(p, &pRecord->mUnknown0);
        pRecord->mUnknownC = p->mMotion.mPos.mX;
        pRecord->mUnknown10 = p->mMotion.mPos.mY;
        pRecord->mUnknown14 = 20;
        GameEventCommit();
        StyleTrackerOnInterception(0, p);
        break;
    case 12:
        pRecord->mUnknown14 = 28;
        pRecord->mUnknown16 = 0;
        pRecord->mUnknown8 = 0;
        GameEventCommit();
        break;
    case 14:
        ScrmSetPlayFlag(20, 1);
        pRecord->mUnknown14 = 18;
        GameEventCommit();
        break;
    case 15:
        ScrmSetPlayFlag(4, 0);
        ScrmChangePossession(0);
        pRecord = GameEventNewRecord();
        PlyrRefSetPlayer(p, &pRecord->mUnknown0);
        pRecord->mUnknownC = p->mMotion.mPos.mX;
        pRecord->mUnknown10 = p->mMotion.mPos.mY;
        pRecord->mUnknown14 = 19;
        GameEventCommit();
        break;
    }
}

/* Release-build assert: the check is passed to an empty inline function and compiles to nothing. */
static inline void _ScrimAssert(int)
{
}

#define SCRIM_ASSERT(e) _ScrimAssert(e)

extern "C" void GamebreakerSceneAdjustSpot(FieldPoint_t *pOut)
{
    int midRound = _GamebreakerScene_sState.mUnknown0 >= 3 && _GamebreakerScene_sState.mUnknown0 <= 5;
    int first = _GamebreakerScene_sState.mUnknown4 == 0;
    FieldPoint_t pos = ScrmGetBallSpot();
    float y = pos.mY;
    float d;
    float near;

    if (!midRound || first) {
        pOut->mY = y;
    }
    pOut->mX = pos.mX;
    if (first) {
        return;
    }
    d = ScrmGetGoalLineY() - y;
    // FAKEMATCH: dead near = 3.5f in the switch index; the index is expanded after the case bodies, so 3.5f keeps its pool slot and the dispatch block holds the high half of its address that cases 4 and 3 share
    switch (near = 3.5f, _GamebreakerScene_sState.mUnknown0) {
    case 5:
        if (d > 6.0f) {
            if (_GamebreakerScene_sState.mUnknown4 > 2) {
                pOut->mY += d - 6.0f;
            }
        } else if (d < 0.75f) {
            pOut->mY -= 0.75f - d;
        }
        break;
    case 4:
        if (d > 9.0f) {
            pOut->mY += d - 9.0f;
        } else if (d < 3.5f) {
            pOut->mY -= 3.5f - d;
        }
        break;
    case 3:
        // FAKEMATCH: dead branch (first is no longer used) lengthens the 3.5f address's life so global allocation gives the scene-state pointer r11 first
        if (pOut == 0) first++;
        if (d > 3.5f) {
            pOut->mY += d - 3.5f;
        }
        break;
    case 7:
        if (d < 10.33f) {
            if (_GamebreakerScene_sState.mUnknown4 > 4) {
                pOut->mY -= 10.33f - d;
            } else if (_GamebreakerScene_sState.mUnknown4 > 3) {
                // FAKEMATCH: compiled-out assert that d is inside the 10.33 band; its 1.0f enters the pool before 0.5f
                SCRIM_ASSERT(d / 10.33f < 1.0f);
                pOut->mY -= (10.33f - d) * 0.5f;
            }
        }
        break;
    case 6:
        if (d < 1.0f) {
            pOut->mY -= 1.0f - d;
        }
        break;
    }
}

extern "C" char *GamebreakerSceneGetBuffer(int index)
{
    return _GamebreakerScene_sState.mpUnknown24[index];
}
