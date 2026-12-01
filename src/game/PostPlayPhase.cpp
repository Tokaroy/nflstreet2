// PostPlayPhase.cpp: the after-the-play phase: replays, skipping, the result
// announcement and the game-info flags, with the field-effect switch and the
// timed slots it drives.


extern "C" void _PostPlayShotDone(int value)
{
    int a;
    int b;
    int resultA;
    int resultB;

    GameInfoGetTeamIds(&a, &b);
    TDbCompilePerformOp(0, "select 'DIOT' into \x82 from 'MTTS' where 'DIGT' = \x82\n", &resultA, a);
    TDbCompilePerformOp(0, "select 'DIOT' into \x82 from 'MTTS' where 'DIGT' = \x82\n", &resultB, b);
    if (resultA == resultB) {
        PreGameSetIntroDone(gPreGamePhase, value);
        CamShotRequestStop();
    } else {
        PreGameSetIntroDone(gPreGamePhase, value);
    }
}

extern "C" void FieldFxSetActive(void)
{
    _FieldFx_bActive = 1;
}

extern "C" void FieldFxClearActive(void)
{
    _FieldFx_bActive = 0;
}

extern "C" void TimedSlotsInit(unsigned char count)
{
    TimedSlot_t *pRecord;
    int i;

    gTimedSlots.mCount = count;
    gTimedSlots.mpRecords = (TimedSlot_t *)fn_801D2B7C(count * sizeof(TimedSlot_t), 0, 0);
    for (i = 0; i < count; i++) {
        pRecord = &gTimedSlots.mpRecords[i];
        memset(pRecord, 0, sizeof(pRecord->mUnknown0));
        pRecord->mUnknownC0 = 1;
        pRecord->mUnknownBC = 0;
    }
}

extern "C" void TimedSlotsShutdown(void)
{
    fn_801D2BD0(gTimedSlots.mpRecords);
    gTimedSlots.mpRecords = 0;
    gTimedSlots.mCount = 0;
}

extern "C" void TimedSlotsUpdate(void)
{
    TimedSlot_t *pRecord;
    int i;

    for (i = 0; i < gTimedSlots.mCount; i++) {
        pRecord = &gTimedSlots.mpRecords[i];
        memset(pRecord, 0, sizeof(pRecord->mUnknown0));
        if (pRecord->mUnknownC0 == 0 && pRecord->mUnknownBC <= SyncTimeGetGameTime()) {
            pRecord->mUnknownC0 = 1;
        }
    }
}

extern "C" TimedSlot_t *TimedSlotsGet(int index)
{
    return &gTimedSlots.mpRecords[index];
}

extern "C" void PostPlayRequestSkip(int index)
{
    PostPlayState_t *p = _PostPlay_pState;

    if (p->mUnknown160 != 0 && (p->mUnknown164 == 2 || p->mUnknown164 == PlyrCtrlGetPadTeam(index))
        && (PlyrCtrlGetPadTeam(index) == 0 || PlyrCtrlGetPadTeam(index) == 1) && ReplayIsShowing(gpReplay) == 0) {
        switch (_PostPlay_pState->mUnknown14C) {
        case 0:
            _PostPlay_pState->mUnknown144 = 0;
        case 1:
            _PostPlay_pState->mUnknown14C = 2;
            break;
        }
        if (PracticeIsActive() != 0) {
            _PostPlay_pState->mUnknown148 = 1;
        }
    }
}

extern "C" void PostPlayHandleButton(int index, unsigned int event, float value)
{
    if (MiniGameGetType() == 0) {
        return;
    }
    switch (event) {
    case 0:
    case 6:
    case 7:
    case 8:
    case 14:
    case 15:
        if (CelebrationBlockIsActive(0) != 0 && value == 1.0f) {
            PostPlayRequestSkip(index);
        }
        break;
    case 9:
        if (_PostPlay_pState->mUnknown151 != 0 && CelebrationBlocksIsReplayRunning() == 0 && ReplayIsShowing(gpReplay) == 0
            && InGameIsDemo() == 0 && InGameIsPaused() == 0 && TeamPromptIsActive() == 0 && PauseRequestIsPending() == 0
            && PauseIsUnblocked() == 1 && (PlyrCtrlGetPadTeam(index) == 0 || PlyrCtrlGetPadTeam(index) == 1)) {
            ReplayHandleCommand(gpReplay, 3, 0);
            if (ReplayIsHalted(gpReplay) != 0) {
                CelebrationSetReplayPrompt(0);
                CelebrationBlocksStopAll();
                AnmsQueueFlush();
                ReplaySetHoldFlag(gpReplay, 1);
                while (BannerIsActive(7) != 0) {
                    BannerClear(7);
                }
                if (GameEventFlagsPollFlag2Hold() != 0) {
                    GameEventFlagsReset();
                    GameEventFlagsSetFlag3(1);
                    GameEventFlagsSetFlag0(2);
                }
                ReplayHandleControl(gpReplay, 10, index);
                ReplayHandleControl(gpReplay, 11, 0);
                ReplayHandleControl(gpReplay, 7, 0);
            }
        }
        break;
    }
}

extern "C" void PostPlayClearReplayWaitFlag(void)
{
    if (_PostPlay_pState->mUnknown158 == 1 && (unsigned char)PostPlayIsReplayAllowed(gPostPlayPhase) == 1) {
        _PostPlay_pState->mUnknown158 = 0;
    }
}

extern "C" int _PostPlayCompare(void *p, void *q)
{
    int result;

    if (q != 0) {
        result = SyncStateCompareBytes(p, q, sizeof(PostPlayState_t));
    } else {
        result = Crc32Update(p, sizeof(PostPlayState_t), 0);
    }
    return result;
}

extern "C" int _PostPlayDelayStepUpdate(void *pData)
{
    StepSeqStep_t *pStep;

    if (PostPlayGetSkipState(gPostPlayPhase) != 0) {
        return 0;
    }
    pStep = *(StepSeqStep_t **)pData;
    if (_PostPlay_pState->mUnknown150 != 0) {
        pStep->mUnknownC = pStep->mUnknownC <= 180.0f ? pStep->mUnknownC : 180.0f;
    }
    return 1;
}

void PostPlayPhase::SetupCamera()
{
    CamGameSelectCamera(0);
    CamGameSetModeAll(4);
}

int PostPlayPhase::IsFinished(int busy)
{
    int result = 0;

    if ((_PostPlay_pState->mSequence.mUnknown100 == 0 || _PostPlay_pState->mUnknown148 != 0) && busy == 0
        && ReplayIsShowing(gpReplay) == 0) {
        if (ChallengeIsActive() == 0 || _PostPlay_pState->mUnknown148 == 0) {
            result = 1;
            if (GameTipIsPending() != 0 || GameTipIsOpen() != 0 || CelebrationBlockIsActive(1) != 0 || CelebrationBlockIsActive(0) != 0
                || CamGameGetCurrentSlot() == 3) {
                result = 0;
            }
            if (_PostPlay_pState->mUnknown154 < _PostPlay_pState->mUnknown15C) {
                result = 0;
            }
        } else {
            result = 1;
        }
    }
    return result;
}

void PostPlayPhase::Finish(float dt)
{
    PlyrMgrClearStates();
    if (InGameOverlayGetState() != 4) {
        InGameOverlayReset();
    }
    if (PracticeIsActive() != 0) {
        if (PracticeIsResetPending() == 1) {
            GamePlaySetMode(5, dt);
        } else {
            PracticeEndHook();
            GamePlaySetMode(2, dt);
        }
    } else if (_PostPlay_pState->mUnknown150 == 0) {
        if (PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) != 0xFF) {
            _PostPlay_pState->mUnknown159[0] = PlayCallGetDefaultByte();
        } else if (GameClockIsTimerRunning(1) == 0) {
            _PostPlay_pState->mUnknown159[0] = 0;
        }
        if (_PostPlay_pState->mUnknown159[0] == 0) {
            ScrmSetPlayFlag(0x15, 0);
            if (ChallengeIsActive() == 0 || GameClockGetTimerValue(4) != 0) {
                GamePlaySetMode(5, dt);
            }
        } else {
            ScrmSetPlayFlag(0x15, 1);
            SndgSituationSetFlags(0x400);
            PlyrStarSetShown(1, 1);
            CamShotRequestStop();
            GamePlaySetMode(2, dt);
            gPreSnapPhase->SetSnapTime(0x27);
            PlyrLineUpCommit();
        }
    } else {
        ClockRuleEndPeriod();
    }
}

void PostPlayPhase::ForceFinish()
{
    _PostPlay_pState->mUnknown148 = 1;
}

extern "C" void PostPlayTryShowReplayPrompt(void)
{
    if (_PostPlay_bReplayPrompted == 0) {
        if (gpReplay->mUnknownD90 != 0) {
            if (PlayResultIsDone() == 0 || InGameIsDemo() != 0 || GameTipIsPending() != 0 || CelebrationBlockIsActive(0) != 0
                || ReplayPickScript(0) == 0) {
                return;
            }
            CelebrationSetReplayPrompt(1);
        }
        _PostPlay_bReplayPrompted = 1;
    }
}

void PostPlayPhase::UpdateCue(float dt)
{
    PostPlayTryShowReplayPrompt();
    if (ReplayIsHalted(gpReplay) != 0 && _PostPlay_bAutoReplayStarted == 0 && _PostPlay_bAutoReplayEnabled != 0
        && _PostPlay_pState->mUnknown154 > 45) {
        CelebrationSetReplayChannel(_PostPlay_iReplayChannel);
        if (ReplayPickScript(0) != 0) {
            CelebrationSetReplayPrompt(0);
            CelebrationBlocksStartReplay((int)&_PostPlay_pState->mUnknown104);
        }
        _PostPlay_bAutoReplayStarted = 1;
    }
}

int PostPlayPhase::IsHeld(float dt)
{
    if (GameTipIsPending() != 0 && _PostPlay_pState->mUnknown154 > 174) {
        GameTipShowPending();
    }
    return GameTipIsOpen();
}

int PostPlayPhase::GetBusy(float dt)
{
    return CelebrationBlocksUpdate(0);
}

int PostPlayPhase::GetResultText(char *pText)
{
    char firstDown[] = "1st Down";
    char turnover[] = "Turnover On Downs";
    char safety[] = "Safety";
    char onePoint[] = "1 Pt. Conversion";
    char twoPoint[] = "2 Pt. Conversion";
    char defensive[] = "Defensive Conversion";
    char failed[] = "Conversion Failed";
    char touchdown[] = "Touchdown";
    char touchdown2[] = "Touchdown";
    char touchback[] = "Touchback";
    int changed = 0;
    int pending = BannerIsActive(3);
    int score = _PostPlay_pState->mUnknown104.mUnknown1D;
    int state = ScrmGetDown();

    if (pending == 0 && ClockRuleTestFlags(0x200) == 0) {
        if (_PostPlay_pState->mUnknown104.mUnknown04 == 1) {
            if (state == 6) {
                if (score == 0) {
                    strcpy(pText, failed);
                    changed = 1;
                }
            } else {
                if (_PostPlay_pState->mUnknown104.mUnknown18 & 0x40) {
                    if (!(_PostPlay_pState->mUnknown104.mUnknown18 & 0x40000) && (ScrmGetPlayTurnovers() & 1) == 0
                        && MiniGameGetType() != 2) {
                        strcpy(pText, firstDown);
                        changed = 1;
                    }
                }
                if (_PostPlay_pState->mUnknown104.mUnknown18 & 0x800) {
                    strcpy(pText, turnover);
                    changed = 1;
                    DriveLogEndDrive();
                }
            }
        } else if (_PostPlay_pState->mUnknown104.mUnknown18 & 0x20000) {
            changed = 1;
            strcpy(pText, "Out Of Bounds");
        } else if (_PostPlay_pState->mUnknown104.mUnknown04 == 4) {
            changed = 1;
            strcpy(pText, "4th Down");
        }
        if (_PostPlay_pState->mUnknown104.mUnknown18 & 0x100) {
            if (state == 6 && score == 0) {
                strcpy(pText, failed);
                changed = 1;
            } else {
                strcpy(pText, touchback);
                changed = 1;
            }
        }
    }
    if (score != 0) {
        if (score == -2) {
            strcpy(pText, safety);
            changed = 1;
        } else if (score == 6 || score == 9) {
            StyleTrackerOnTouchdown();
            if (ScrmGetPlayTurnovers() == 1 && ScrmTestPlayFlag(20)) {
                strcpy(pText, touchdown2);
                changed = 1;
            } else {
                strcpy(pText, touchdown);
                changed = 1;
            }
        } else if (score == 2) {
            if (ScrmGetPlayTurnovers() == 1 || ScrmGetPlayTurnovers() == 3) {
                strcpy(pText, defensive);
            } else if (ScrmGetConversionKind() == 1) {
                strcpy(pText, onePoint);
            } else {
                strcpy(pText, twoPoint);
            }
            changed = 1;
        }
    } else if (_PostPlay_pState->mUnknown104.mUnknown18 & 0x4000) {
        changed = 1;
        strcpy(pText, "No Good");
    }
    return changed;
}

extern "C" void PostPlayAnnounceResult(void *p, char *pText)
{
    char firstDown[] = "1st Down";
    char turnover[] = "Turnover On Downs";
    char safety[] = "Safety";
    char onePoint[] = "1 Pt. Conversion";
    char twoPoint[] = "2 Pt. Conversion";
    char defensive[] = "Defensive Conversion";
    char failed[] = "Conversion Failed";
    char touchdown[] = "Touchdown";
    char touchdown2[] = "Touchdown";
    char touchback[] = "Touchback";

    if (pText != 0) {
        HudShowAlert(pText);
        if (strcmp(pText, firstDown) == 0) {
            StyleTrackerOnFirstDown();
            GameTipSetSuppressed();
        }
        if (strcmp(pText, turnover) == 0) {
            StyleTrackerOnTurnoverOnDowns();
        }
        if (strcmp(pText, onePoint) == 0 || strcmp(pText, twoPoint) == 0) {
            StyleTrackerOnConversion();
            GameTipSetSuppressed();
        }
        if (strcmp(pText, defensive) == 0) {
            StyleTrackerOnDefensiveConversion();
            GameTipSetSuppressed();
        }
        if (strcmp(pText, failed) == 0) {
            StyleTrackerOnFailedConversion();
        }
        if (strcmp(pText, safety) == 0) {
            StyleTrackerOnSafety();
        }
        if (strcmp(pText, touchback) == 0) {
            StyleTrackerOnTouchback(0);
        }
        if (strcmp(pText, touchdown) == 0 || strcmp(pText, touchdown2) == 0) {
            GameTipSetSuppressed();
        }
    }
}

void PostPlayPhase::ShowResultText()
{
    char text[32];

    if (GetResultText(text) != 0) {
        PostPlayAnnounceResult(this, text);
    }
}

extern "C" void PostPlaySetPhase(PostPlayPhase *p)
{
    if (p == 0) {
        gPostPlayPhase = &_PostPlay_sPhase;
    } else {
        gPostPlayPhase = p;
    }
}

void PostPlayPhase::InitState()
{
    void *pHandle = SyncStateRegister(0, (void **)&_PostPlay_pState, sizeof(PostPlayState_t), 0, 0x70737470);
    PostPlayState_t *p;

    SyncStateSetCallbacks(pHandle, 0, 0, 0, _PostPlayCompare);
    p = (PostPlayState_t *)SyncStateGetData(pHandle);
    StepSeqClear(&p->mSequence);
    p->mUnknown15C = 30;
    SyncStateCommit(pHandle);
}

void PostPlayPhase::Shutdown()
{
    PostPlaySetPhase(0);
}

void PostPlayPhase::OnEnter(float dt)
{
    Vector_80039F5C pos;

    pos.mX = pos.mY = pos.mZ = 0.0f;
    SpchIGResetPlayResult();
    TurboResetForPlay();
    GameTipClearSuppressed();
    ParticleTrailSetEnabled(0);
    ScrmSetPlayFlag(21, 0);
    StepSeqClear(&_PostPlay_pState->mSequence);
    if (MiniGameGetType()) {
        SetupCamera();
    }
    PenaltyCallCheckPending();
    if (PracticeIsActive()) {
        PracticeOnPlayEnd();
    }
    PlayResultBeginPostPlay(&_PostPlay_pState->mUnknown104, &_PostPlay_pState->mUnknown124);
    _PostPlay_pState->mUnknown151 = 0;
    OnSequenceStart();
    StepSeqStart(&_PostPlay_pState->mSequence);
    if (ReplayIsShowing(gpReplay) == 0) {
        CallbackListAdd(PostPlayHandleButton);
    }
    AudmonEventPost(123, 0);
    PassIconsHide();
    PassIconsClearReplayFlag();
    if (ReplayIsRecording(gpReplay)) {
        ReplayEventAdd(gpReplay, 37, 0, &pos, 0);
    }
    _PostPlay_pState->mUnknown148 = 0;
    _PostPlay_pState->mUnknown14C = 0;
    _PostPlay_pState->mUnknown144 = 0;
    _PostPlay_pState->mUnknown150 = 0;
    _PostPlay_pState->mUnknown158 = 0;
    _PostPlay_pState->mUnknown159[0] = 0;
    _PostPlay_pState->mUnknown154 = 0;
    _PostPlay_pState->mUnknown160 = 1;
    _PostPlay_pState->mUnknown164 = 2;
    ShowResultText();
    EngineParamWords desc = { 3, 14 };
    fn_802345C4(&desc, 2);
    ScrmQuarterEnd();
    _PostPlay_iReplayChannel = -1;
    _PostPlay_bAutoReplayStarted = 0;
    _PostPlay_bAutoReplayEnabled = 0;
    _PostPlay_bReplayPrompted = 0;
    DefPredSetResult(0);
    DefPredSetGuess(0);
}

void PostPlayPhase::OnUpdate(float dt)
{
    int finished;

    HudCycleMashPrompt();
    SpchIGUpdatePlayResult();
    UpdateCue(dt);
    if (ReplayIsShowing(gpReplay) == 0) {
        StepSeqUpdate(&_PostPlay_pState->mSequence, dt);
    }
    if (ChallengeIsActive() != 0 && GameClockGetTimerValue(4) == 0) {
        ForceFinish();
    }
    if (_PostPlay_pState->mUnknown14C != 0) {
        _PostPlay_pState->mUnknown144++;
    }
    _PostPlay_pState->mUnknown154++;
    finished = 0;
    PostPlayClearReplayWaitFlag();
    if (IsHeld(dt) == 0) {
        int busy = GetBusy(dt);

        if (IsFinished(busy) != 0) {
            finished = 1;
        }
    }
    if (finished == 1) {
        Finish(dt);
    }
}

void PostPlayPhase::OnExit()
{
    SpchIGFlushPlayResult();
    GameEventClear();
    CelebrationSetReplayPrompt(0);
    PlyrCtrlLoadPadTeams();
    CelebrationBlocksStopAll();
    AnmsQueueFlush();
    ReplayHandleCommand(gpReplay, 3, 0);
    if (ReplayIsShowing(gpReplay) == 0) {
        CallbackListRemove(PostPlayHandleButton);
    }
    StepSeqEndStep(&_PostPlay_pState->mSequence);
    PlyrCtrlReleaseAll();
    if (PracticeIsActive()) {
        PracticeResetField();
    }
    BannerClear(7);
    AudmonEventPost(125, 0);
    _PostPlay_pState->mUnknown148 = 0;
    HudPost3AOn();
    GamebreakerClearSavedStates();
    ScrmClearConversion();
}

extern "C" void *PostPlayNewStep(PostPlayPhase *p)
{
    return StepSeqNewStep(&_PostPlay_pState->mSequence);
}

void PostPlayPhase::OnSequenceStart()
{
}

extern "C" void PostPlayQueueStep(PostPlayPhase *p, void *q)
{
    StepSeqCommitStep(&_PostPlay_pState->mSequence);
}

extern "C" int PostPlayIsReplayAllowed(PostPlayPhase *p)
{
    return _PostPlay_pState->mUnknown151;
}

extern "C" void PostPlayQueueDelay(PostPlayPhase *)
{
    StepSeqStep_t *pStep;

    _PostPlay_pState->mUnknown151 = 1;
    pStep = (StepSeqStep_t *)PostPlayNewStep(gPostPlayPhase);
    pStep->mUnknownC = 120.0f;
    pStep->mpCallback4 = _PostPlayDelayStepUpdate;
    if (PracticeIsActive()) {
        pStep->mUnknownC = 10.0f;
    }
    pStep->mpUnknown10 = pStep;
    PostPlayQueueStep(gPostPlayPhase, pStep);
}

extern "C" int PostPlayGetSkipState(void *p)
{
    if (CelebrationBlockIsActive(0) != 0 || _PostPlay_pState->mUnknown144 > 120) {
        return _PostPlay_pState->mUnknown14C;
    }
    return 0;
}

extern "C" void PostPlaySetSkipAllowed(PostPlayPhase *p, int enable, int value)
{
    _PostPlay_pState->mUnknown160 = enable;
    _PostPlay_pState->mUnknown164 = enable != 0 ? value : 2;
    if (enable == 0) {
        _PostPlay_pState->mUnknown14C = 0;
    }
}

extern "C" void PostPlaySetShortDelay(PostPlayPhase *p)
{
    _PostPlay_pState->mUnknown150 = 1;
}

extern "C" void PostPlaySetReplayAllowed(PostPlayPhase *p)
{
    _PostPlay_pState->mUnknown151 = 1;
}

// FAKEMATCH: never-called inline helper; it stands in for the .data records that this unit does not compile
static inline const char *_StrippedDefenseNames(int index)
{
    switch (index) {
    case 0: return "4-3";
    case 1: return "Strong Zone";
    case 2: return "Lightning";
    case 3: return "Nickel";
    case 4: return "Cover 2";
    case 5: return "CB Blitz";
    case 6: return "Man Lock";
    case 7: return "NB Blitz";
    case 8: return "3-4";
    case 9: return "Drop Zone";
    case 10: return "Safe";
    case 11: return "Weak Blitz";
    case 12: return "Under 4";
    case 13: return "SS Blitz";
    case 14: return "Robber";
    case 15: return "Double Slot";
    case 16: return "Double Z";
    case 17: return "Dime";
    case 18: return "Double Wide";
    case 19: return "Cover 4";
    case 20: return "Double X";
    }
    return "Double TE";
}

extern "C" int GameInfoGetModeType(void)
{
    int value = 0;

    TDbCompilePerformOp(0, "select 'PYTM' into \x82 from 'NIOM'\n", &value);
    return value;
}

extern "C" unsigned char GameInfoGetFlagBSPG(void)
{
    unsigned char value = 0;

    TDbCompilePerformOp(0, "select 'BSPG' into \x80 from 'FNIG'\n", &value);
    return value;
}

extern "C" void GameInfoClearFlagBSPG(void)
{
    TDbCompilePerformOp(0, "update 'FNIG' set 'BSPG' = \x82\n", 0);
}

extern "C" unsigned char GameInfoGetFlagPNPG(void)
{
    unsigned char value = 0;

    TDbCompilePerformOp(0, "select 'PNPG' into \x80 from 'FNIG'\n", &value);
    return value;
}

extern "C" void GameInfoClearFlagPNPG(void)
{
    TDbCompilePerformOp(0, "update 'FNIG' set 'PNPG' = \x82\n", 0);
}

extern "C" int GameInfoGetFlagYTPG(void)
{
    int value = 0;

    TDbCompilePerformOp(0, "select 'YTPG' into \x82 from 'FNIG'\n", &value);
    return value;
}
