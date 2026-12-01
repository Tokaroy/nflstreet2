// PlayResult.cpp: builds the result of each play (yards, events, turnovers) and
// applies it to the game state.


extern "C" void PlayResultSetRef(int a, int *p, int value)
{
    *p = value;
}

extern "C" void PlayResultInitState(PlayResultState_t *p)
{
    MemFill(p, sizeof(PlayResultState_t), 0, 4);
    p->mUnknown0 = 0;
    p->mUnknown4 = 0;
    PlyrRefSetPlayer(0, &p->mUnknownC);
    PlyrRefSetPlayer(0, &p->mUnknown10);
}

extern "C" void PlayResultInit(PlayResultInfo_t *p)
{
    MemFill(p, sizeof(PlayResultInfo_t), 0, 4);
    PlyrRefSetPlayer(0, &p->mUnknown0);
    p->mUnknown8 = ScrmGetBallSpot();
    p->mUnknown4 = ScrmGetDown();
    p->mUnknown1C = ScrmGetOffenseTeam();
}

extern "C" void PlayResultApplyEvents(PlayResultState_t *state,ScrmPlayResult_t *out)
{
    int team=ScrmGetSnapOffense();
    bool special=false,placed=false,tracked=false;
    FieldPoint_t point,to;
    point=ScrmGetBallSpot();
    unsigned short count=GameEventGetCount();
    int ref=0;
    if(count>1 && !AssignIsSnapPlayType21()) {
        PlayTrackPushPlay(team,PlayBookGetSavedPlay(team)->mUnknown4);
        PlayTrackSetEntryWord4(team,PlayBookGetSavedPlay((unsigned char)(team^1))->mUnknown4);
        if(AssignPlayHasSlots())PlayTrackSetKind(team,2);
        else {
            PlayTrackSetKind(team,1);
            if(AssignIsSnapPlayType2Or17())PlayTrackSetResult(team,6);
            to.mY=point.mY;to.mX=AssignPlayInfoGetSpotX();
            PlayTrackSetDirection(team,point,to,DefCoverGetStrongSide());
        }
        PlayTrackSetFlag10(team,AssignGetPlayFlag16());
        tracked=true;
        PlayTrackSetFlag11(team,0);
    }
    for(unsigned short i=0;i<count;++i) {
        Record_800B15FC *e=GameEventGetRecord(i);
        switch(e->mUnknown14) {
        case 3:
            state->mUnknown0=1;
            out->mUnknown18|=0x2000;
            state->mUnknown4=2;
            PlyrRefSetPlayer(0,&ref);
            break;
        case 28:
            if(!placed){out->mUnknown08.mX=e->mUnknownC;out->mUnknown08.mY=e->mUnknown10;}
            state->mUnknown10=e->mUnknown4;SpchIGSetTackler(e->mUnknown4);
            PlayResultSetRef((int)state,&out->mUnknown00,state->mUnknown10);
            if(tracked) {
                if(fabsf(e->mUnknownC-point.mX)>4.0f)PlayTrackSetResult(team,5);
                else if(AssignPlayHasSlots() && !(e->mUnknown10>=point.mY))PlayTrackSetResult(team,4);
            }
            break;
        case 22:
            if(PlyrRefGetPlayer(&e->mUnknown0)){out->mUnknown08.mX=e->mUnknownC;out->mUnknown08.mY=e->mUnknown10;}
            else if((state->mUnknown4==3 || state->mUnknown4==5) && state->mWord8==1) {
                if(!(state->mFloat14>=e->mUnknown10 || e->mUnknown10<=ScrmGetGoalLineY())) {
                    out->mUnknown08.mX=0.0f;out->mUnknown08.mY=-e->mUnknown10;
                    if(MiniGameGetType()!=2)out->mUnknown18|=4;
                    out->mUnknown18|=0x100;
                    ScrmStatAddTeamGiveaway((unsigned short)ScrmGetOffenseTeam(),1);StyleTrackerOnTouchback(1);
                } else {
                    {out->mUnknown08.mX=e->mUnknownC;out->mUnknown08.mY=e->mUnknown10;}
                }
            }
            placed=true;break;
        case 5:
            ref=e->mUnknown0;state->mUnknown4=4;special=true;
            out->mUnknown18|=0x8000;
            if(!(fabsf(e->mUnknownC-point.mX)<=4.0f))PlayTrackSetResult(team,5);
            if(tracked && e->mUnknown8)PlayTrackSetEntryByteC(team,((Object_80039F5C *)e->mUnknown8)->mIdBytes[1]);
            break;
        case 7:
            ref=e->mUnknown0;state->mUnknown4=3;state->mWord8=1;state->mFloat14=e->mUnknown10;
            break;
        case 21:
            i=count;
            if(tracked) {
                to.mX=e->mUnknownC;to.mY=e->mUnknown10;
                PlayTrackSetDirection(team,point,to,DefCoverGetStrongSide());PlayTrackSetResult(team,1);
            }
            break;
        case 2:
            if(tracked)PlayTrackSetGain(team,out->mUnknown08.mY-point.mY);
            break;
        case 6:
            ref=e->mUnknown0;state->mUnknown4=1;state->mWord8=0;
            SpchIGSetPassCatcher(e->mUnknown0);out->mUnknown18|=0x10000;
            if(tracked) {
                to.mX=e->mUnknownC;to.mY=e->mUnknown10;
                PlayTrackSetDirection(team,point,to,DefCoverGetStrongSide());
                PlayTrackSetEntryByteC(team,PlyrRefGetPlayer(&e->mUnknown0)->mIdBytes[1]);
            }
            break;
        case 20:
            ref=e->mUnknown0;out->mUnknown18|=0x400;SpchIGSetTurnoverPlayer(e->mUnknown0);
            if(tracked) {
                to.mX=e->mUnknownC;to.mY=e->mUnknown10;
                PlayTrackSetDirection(team,point,to,DefCoverGetStrongSide());PlayTrackSetResult(team,3);
            }
            break;
        case 4:case 8:
            ref=e->mUnknown0;state->mUnknown4=1;state->mWord8=0;
            if(tracked)PlayTrackSetEntryByteC(team,PlyrRefGetPlayer(&e->mUnknown0)->mIdBytes[1]);
            break;
        case 10:case 13:
            ref=e->mUnknown0;state->mUnknown4=1;state->mWord8=0;
            if(e->mUnknown14==13){out->mUnknown08.mX=e->mUnknownC;out->mUnknown08.mY=e->mUnknown10;}
            break;
        case 18:case 55:
            state->mWord8=1;state->mUnknown4=5;state->mFloat14=e->mUnknown10;
            {out->mUnknown08.mX=e->mUnknownC;out->mUnknown08.mY=e->mUnknown10;}
            if(tracked)PlayTrackSetResult(team,2);
            break;
        case 19:
            ref=e->mUnknown0;SpchIGSetTurnoverPlayer(e->mUnknown0);
            if(e->mUnknown0Bytes[2]==ScrmGetSnapDefense())out->mUnknown18|=0x200;
            {out->mUnknown08.mX=e->mUnknownC;out->mUnknown08.mY=e->mUnknown10;}break;
        case 11:case 31:
            {out->mUnknown08.mX=e->mUnknownC;out->mUnknown08.mY=e->mUnknown10;}break;
        case 17:ref=e->mUnknown0;break;
        case 24:
            if(tracked && !special && AssignPlayHasSlots() && PlyrRefGetPlayer(&e->mUnknown0)) {
                PlayTrackSetKind(team,1);PlayTrackSetEntryByteC(team,PlyrRefGetPlayer(&e->mUnknown0)->mIdBytes[1]);
                to.mX=e->mUnknownC;to.mY=e->mUnknown10;
                PlayTrackSetDirection(team,point,to,DefCoverGetStrongSide());PlayTrackSetResult(team,5);
            }
            break;
        case 16:out->mUnknown18|=0x4000;break;
        case 47:case 54:out->mUnknown18|=0x20000;break;
        case 61:PlayTrackSetFlag11(ScrmGetOffenseTeam(),1);break;
        case 25:case 30:case 32:case 33:case 34:case 35:case 36:case 37:case 38:case 39:
        case 40:case 41:case 42:case 43:case 44:case 45:case 46:case 48:case 49:case 50:
        case 51:case 52:case 53:case 56:case 57:case 58:case 59:case 60:
            break;
        }
    }
}

extern "C" void PlayResultApplyDowns(PlayResultState_t *state,ScrmPlayResult_t *out)
{
    Object_80039F5C *ballPlayer=BallGetCurrentHolder();
    bool removed=false,process=true;
    int previous=ScrmGetDown();
    FieldPoint_t point=ScrmGetBallSpot();
    if(state->mUnknown0) {
        if(MiniGameGetType()==3 && ScrmGetOffenseTeam()!=ScrmGetSnapOffense()) {
            out->mUnknown1D=-3;process=false;out->mUnknown18|=0x80;
        }
        if(process) {
            if((unsigned int)(previous-1)<5) {
                if((!(out->mUnknown08.mY<=ScrmGetGoalLineY()) && fabsf(out->mUnknown08.mX)<ScrmGetSidelineX()) ||
                    (ballPlayer && ballPlayer->mFlags&0x800000))out->mUnknown1D=6;
                if(!ScrmGetPlayTurnovers()) {
                    if((ScrmGetLineToGain()!=ScrmGetGoalLineY() && out->mUnknown08.mY>=ScrmGetLineToGain()) || out->mUnknown1D==6) {
                        out->mUnknown04=1;out->mUnknown18|=0x1040;
                    } else if(!(out->mUnknown18&0x84)) {
                        if(previous==4) {
                            AnmsSetContextValue(1,4,0);out->mUnknown04=1;out->mUnknown18|=0x844;
                            if(StyleTrackerGetWinner()==2)AudmonEventPostArgs(0x5D,0,ScrmGetSnapOffense(),0,0);
                            if(GameOptionsGet(14)==1)out->mUnknown18|=0x80;
                            if(MiniGameGetType()==4)out->mUnknown18|=0x80;
                        } else out->mUnknown04=previous+1;
                    }
                } else {
                    out->mUnknown04=1;out->mUnknown18|=0x40;
                    if(GameOptionsGet(14)==1 && ScrmGetSnapOffense()!=ScrmGetOffenseTeam() && out->mUnknown1D!=6)out->mUnknown18|=0x80;
                }
                if(ScrmGetPlayTurnovers()>1) {
                    out->mUnknown18|=0x40;
                    if(out->mUnknown18&4)removed=true;
                    out->mUnknown18&=~4;
                }
            } else if(previous==6) {
                if(out->mUnknown1D==3)out->mUnknown1D=1;
                else if(out->mUnknown08.mY>ScrmGetGoalLineY() || (ballPlayer && ballPlayer->mFlags&0x800000))out->mUnknown1D=2;
                else if(StyleTrackerGetWinner()==2)AudmonEventPostArgs(0x5B,0,ScrmGetSnapOffense(),0,0);
                if(!(out->mUnknown08.mY>=-ScrmGetGoalLineY()))out->mUnknown08.mY=0.0f;
                out->mUnknown04=1;out->mUnknown18|=0xC0;
                if(ScrmGetPlayTurnovers()==1 || ScrmGetPlayTurnovers()==3)out->mUnknown18&=~4;
                else out->mUnknown18|=4;
            } else {
                if(!(out->mUnknown08.mY<=ScrmGetGoalLineY()) && !(fabsf(out->mUnknown08.mX)>=ScrmGetSidelineX()))out->mUnknown1D=6;
                out->mUnknown04=1;out->mUnknown18|=0x44;
            }
            if(MiniGameGetType()==4 && ScrmGetPlayTurnovers()!=0) {
                if(out->mUnknown1D==6)out->mUnknown1D=9;
                else {out->mUnknown1D=3;out->mUnknown18|=0x80;}
            }
        }
        if(out->mUnknown1D==6 || out->mUnknown1D==9) {
            out->mUnknown04=6;out->mUnknown08.mX=0.0f;
            out->mUnknown08.mY=ScrmGetGoalLineY()-5.0f;
        }
        if((previous!=6 && out->mUnknown08.mY < -ScrmGetGoalLineY()) || out->mUnknown18&0x100) {
            if(ScrmTestPlayFlag(2) && !(out->mUnknown18&0x100)) {
                int count=0;
                out->mUnknown1D=-2;out->mUnknown04=1;
                out->mUnknown18=(out->mUnknown18|0x84)&~0x800;
                switch(ScrmGetScoreGoal(&count)) {
                case 0:
                    if((unsigned int)(ScrmGetTeamScore(ScrmGetSnapDefense())+2)<(unsigned int)count)AudmonEventPostArgs(0x5C,0,ScrmGetSnapOffense(),0,0);
                    else if(!ChallengeIsActive())AudmonEventPostArgs(0x5E,0,ScrmGetSnapDefense(),0,0);
                    break;
                case 1:
                    if(StyleTrackerGetWinner()==2)AudmonEventPostArgs(0x5C,0,ScrmGetSnapOffense(),0,0);
                    break;
                // FAKEMATCH: empty case label; it makes the dispatch tree test 1 first as the target does
                case 2:
                    break;
                }
            } else {
                if(previous!=6 && ScrmGetPlayTurnovers()>1 && removed)out->mUnknown18|=4;
                if(out->mUnknown18&4) {
                    float line=ScrmGetGoalLineY();out->mUnknown18|=0x100;out->mUnknown08.mY=line-7.0f;
                } else {
                    float line=ScrmGetGoalLineY();out->mUnknown18|=0x100;out->mUnknown08.mY=7.0f-line;
                }
                out->mUnknown04=1;out->mUnknown08.mX=0.0f;out->mUnknown18|=0x40;
            }
        }
    } else out->mUnknown04=previous;
    if(MiniGameGetType()==3)out->mUnknown18&=~4;
}

extern "C" int PlayResultStepCanStart(void *unused)
{
    return 1;
}

extern "C" int PlayResultStepIsBusy(void *unused)
{
    return PlayResultStepPoll() != 1;
}

extern "C" void PlayResultStepFinish(void *context)
{
    PlayResultStepArgs_t *p=(PlayResultStepArgs_t *)context;
    PlayResultCommit(p->mpFirst, p->mpSecond);
    RumbleEnable(0);
    AudmonEventPost(124, 0);
}

extern "C" void PlayResultAwardScore(ScrmPlayResult_t *pResult, unsigned char update)
{
    unsigned char team = pResult->mUnknown1C;
    signed char delta = pResult->mUnknown1D;

    ScrmGetBallSpot();
    ScrmGetGoalLineY();
    if (delta == 2) {
        if (!(pResult->mUnknown18 & 4)) {
            delta = 4;
        } else if (ScrmGetConversionKind() == 1) {
            delta = 1;
        }
    }
    if (MiniGameGetType() == 3 && delta == 6) {
        delta = 7;
    }
    if (MiniGameGetType() == 4 && delta == -2) {
        delta = 5;
        team ^= 1;
    }
    if (MiniGameGetType() != 3) {
        if (delta < 0) {
            delta = -delta;
            team ^= 1;
        }
    } else {
        team = ScrmGetSnapOffense();
    }
    PlayResultAddScore(team, delta);
    if (!update && pResult->mUnknown1D == -2) {
        if (pResult->mUnknown00 == 0) {
            ScoringLogAddScore(9, 0, (ScrmGetDefenseTeam() & 0xFF) << 8 | 1, 0);
        } else {
            ScoringLogAddScore(9, 0, pResult->mUnknown00, 0);
        }
    }
}

extern "C" void PlayResultComputeGain(ScrmPlayResult_t *out)
{
    float y=ScrmGetBallSpot().mY,finalY=out->mUnknown08.mY;
    if(ScrmGetOffenseTeam()!=ScrmGetSnapOffense())y=-y;
    float distance;
    if(out->mUnknown1D==0)distance=finalY-y;
    else distance=ScrmGetGoalLineY()-y;
    if(out->mUnknown1D && !(distance>=0.0f))distance=0.0f;
    out->mUnknown14=distance;
}

extern "C" ScrmPlayResult_t *PlayResultSelect(ScrmPlayResult_t *pResult, ScrmPlayResult_t *pOther, unsigned char *pUpdate)
{
    unsigned char update = 1;
    int flags = PenaltyCallGetFlags();

    if (flags & 1) {
        PlayCallClearDownFlag();
        if (flags & 2) {
            pResult = pOther;
            if (!(flags & 4)) {
                update = 0;
            }
        }
    }
    if (pUpdate) {
        *pUpdate = update;
    }
    return pResult;
}

extern "C" void PlayResultSetSummaryKind(ScrmPlayResult_t *out)
{
    int mode=ScrmGetWinner();
    if(mode!=2) {
        if(ScrmGetOffenseTeam()==1 ? ScrmGetWinner()==1 : ScrmGetWinner()==0)_PlayResult_aSummary[0].mUnknown0=13;
        else _PlayResult_aSummary[0].mUnknown0=16;
        return;
    }
    switch(out->mUnknown1D) {
    case 3:
    case -3:_PlayResult_aSummary[0].mUnknown0=9;break;
    case -2:_PlayResult_aSummary[0].mUnknown0=11;break;
    case 2:
        if(ScrmGetOffenseTeam()==ScrmGetSnapOffense())_PlayResult_aSummary[0].mUnknown0=1;
        else _PlayResult_aSummary[0].mUnknown0=15;
        break;
    case 6:
    case 9:
        if(ScrmGetOffenseTeam()==ScrmGetSnapOffense())_PlayResult_aSummary[0].mUnknown0=0;
        else _PlayResult_aSummary[0].mUnknown0=14;
        break;
    case 0:
        if(out->mUnknown04==1) {
            if(out->mUnknown18&0x800)_PlayResult_aSummary[0].mUnknown0=10;
            else if(ScrmGetDown()==6)_PlayResult_aSummary[0].mUnknown0=2;
            else if(ScrmGetOffenseTeam()!=ScrmGetSnapOffense())_PlayResult_aSummary[0].mUnknown0=9;
            else if(out->mUnknown18&0x100)_PlayResult_aSummary[0].mUnknown0=9;
            else _PlayResult_aSummary[0].mUnknown0=3;
        } else if(out->mUnknown14>1e-7f) {
            if(out->mUnknown14>30.0f)_PlayResult_aSummary[0].mUnknown0=4;
            else if(out->mUnknown14>15.0f)_PlayResult_aSummary[0].mUnknown0=5;
            else _PlayResult_aSummary[0].mUnknown0=6;
        } else if((out->mUnknown18&0x18000)==0x8000)_PlayResult_aSummary[0].mUnknown0=12;
        else {
            Vector_80039F5C pos;
            BallGetPosition(BallGetCurrent(),&pos);
            if(BallGetCurrentHolder()==PlyrGet(ScrmGetSnapOffense(),0) && pos.mX>-ScrmGetSidelineX() && pos.mX<ScrmGetSidelineX() &&
                pos.mY<ScrmGetBallSpot().mY)_PlayResult_aSummary[0].mUnknown0=8;
            else _PlayResult_aSummary[0].mUnknown0=7;
        }
        break;
    default:_PlayResult_aSummary[0].mUnknown0=6;break;
    }
    if(MiniGameIsEnabled() && MiniGameGetType()==2) {
        switch(_PlayResult_aSummary[0].mUnknown0) {
        case 4:
        case 5:
        case 6:_PlayResult_aSummary[0].mUnknown0=8;break;
        }
    }
}

extern "C" void PlayResultSysInit(void)
{
    _PlayResult_uEventBits = 0;
    _PlayResult_aSummary[0].mUnknown4 = 1;
    _PlayResult_aSummary[0].mUnknown0 = 18;
    _PlayResult_aSummary[0].mUnknown5 = 0;
}

extern "C" void PlayResultSysShutdown(void)
{
}

extern "C" void PlayResultBuild(ScrmPlayResult_t *pResult, ScrmPlayResult_t *pSaved)
{
    PlayResultState_t state;

    _PlayResult_aSummary[0].mUnknown4 = 0;
    PlayResultInit((PlayResultInfo_t *)pResult);
    PlayResultInitState(&state);
    PlayResultApplyEvents(&state, pResult);
    PlayResultApplyDowns(&state, pResult);
    PlayResultComputeGain(pResult);
    if ((ScrmGetSnapOffense() != ScrmGetOffenseTeam() && !(pResult->mUnknown18 & 4))
        || (ScrmGetSnapOffense() == ScrmGetOffenseTeam() && (pResult->mUnknown18 & 4))) {
        pResult->mUnknown18 |= 8;
    }
    ClockRuleApplyPlayEvents();
    *pSaved = *pResult;
    PlayResultSetSummaryKind(pResult);
    switch (PlayResultGetSummaryKind()) {
    case 0:
        if (pResult->mUnknown18 & 0x8000) {
            GamebreakerOnEvent(17, pResult->mUnknown1C, 0);
        } else {
            GamebreakerOnEvent(18, pResult->mUnknown1C, 0);
        }
        break;
    case 11:
        GamebreakerOnEvent(21, pResult->mUnknown1C, 0);
        break;
    case 1:
    case 2:
    case 15:
        GamebreakerOnEvent(20, pResult->mUnknown1C, 0);
        break;
    case 14:
        GamebreakerOnEvent(19, pResult->mUnknown1C, 0);
        break;
    }
    if (PlayResultGetSummaryKind() == 0) {
        TutorialSetMoveDone(33, 1);
    }
}

extern "C" int PlayResultStepPoll(void)
{
    PenaltyCallGetCount();
    return 1;
}

extern "C" void PlayResultCommit(ScrmPlayResult_t *result,ScrmPlayResult_t *input)
{
    unsigned char update=1;
    ScrmPlayResult_t *value=result;
    result=PlayResultSelect(result,input,&update);
    if(_PlayResult_aSummary[0].mUnknown5==1) {
        GameEventClear();_PlayResult_aSummary[0].mUnknown5=0;
    } else {
        if(!PracticeIsActive()) {
            if(result==input)AnmsSetPlayResult(value);
            if(result->mUnknown18&0x2000 || result==input)ScrmSetPlayResult(result);
        }
        PlayResultAwardScore(result,update);
        if(result->mUnknown18&8 && result->mUnknown1D==2 && MiniGameGetType()!=4 && GameOptionsGet(14)==0) {
            int score=GameInfoGetTeamScore(ScrmGetOffenseTeam());
            if(score>=GameOptionsGet(1)) {
                Vector_80039F5C pos={0};
                BallGetPosition(BallGetCurrent(),&pos);
                AudmonEventPostArgs(0x5E,&pos,ScrmGetOffenseTeam(),0,0);
            }
        }
        ScrmResetPlaySpot();StyleTrackerEndPlay();
        if(update==1)ScrmStatEndPlay(result);
        if(result->mUnknown18&0x80)ScrmPlaceBallForDrive(((result->mUnknown18^4)>>2)&1);
        ScrmGetWinner();
        if(ScrmGetDown()==6)ScrmSaveFieldFlip();
        if((result->mUnknown18&6)!=6) {
            if(result->mUnknown18&2) {ScrmChangePossession(1);ScrmSetPlayTurnovers(0);}
            if(result->mUnknown18&4) {
                {
                    // FAKEMATCH: both conditions are computed into flags before the tie test, as the target evaluates them
                    int value=1;
                    int notTie=0;

                    if(ScrmGetWinner()!=2)notTie=1;
                    if(result->mUnknown18&0x880)value=0;
                    if(!notTie)ScrmChangePossession(value);
                }
                GameClockStopTimer(1);ScrmSetPlayTurnovers(1);result->mUnknown18|=0x40;
            }
        }
        if(result->mUnknown18&0x10) {
            ScrmChangePossession(1);ScrmSetPlayTurnovers(0);GameClockStopTimer(1);ScrmSetPlayTurnovers(1);
        }
        if(result->mUnknown18&0x40 && ScrmGetDown()>0 && ScrmGetDown()<6) {
            ScrmSetDown(1);
            float line=ScrmGetBallSpot().mY+20.0f;
            if(!(line<=ScrmGetGoalLineY()))ScrmGetGoalLineY();
            ScrmSetFirstDownLine();
        }
        if(ScrmGetDown()==6)ScrmSetLineToGain(ScrmGetGoalLineY());
        if(PracticeIsActive())PracticeResetField();
        ClockRuleStopGameClock(result);GameEventClear();PenaltyCallClearFlags();PostPlayQueueDelay(gPostPlayPhase);
        ScrmQuarterEnd();PlayTrackRegister();
        if(HotspotPollCaptured())PauseOpenScreen(3,22,-1);
        GameTipSelectPending();
        if(result->mUnknown18&0x2000 || PenaltyCallGetFlags()&1)CelebrationBlocksStartForPlay((int)result);
        else ReplayHandleCommand(gpReplay,3,0);
        HudSetDown();
        if(MiniGameGetType()!=15)MiniGameGetCurrent()->ResetPlayTimer();
        _PlayResult_aSummary[0].mUnknown4=1;
    }
}

extern "C" void PlayResultBeginPostPlay(ScrmPlayResult_t *result,ScrmPlayResult_t *value)
{
    StepSeqStep_t *step;
    PlayResultBuild(result,value);
    FieldPoint_t pos=result->mUnknown08;
    ScrmSetMarkerSpot(pos);
    if(PenaltyCallGetCount())PenaltyCallQueuePrompt(result,value);
    if(!ChallengeIsActive() || GameClockGetTimerValue(4)) {
        step=(StepSeqStep_t *)PostPlayNewStep(gPostPlayPhase);
        step->mUnknownC=45.0f;
        PostPlayQueueStep(gPostPlayPhase,step);
    }
    step=(StepSeqStep_t *)PostPlayNewStep(gPostPlayPhase);
    step->mpCallback0=PlayResultStepCanStart;
    step->mpCallback4=PlayResultStepIsBusy;
    step->mpCallback8=PlayResultStepFinish;
    step->mContext.mpFirst=result;step->mContext.mpSecond=value;
    PostPlayQueueStep(gPostPlayPhase,step);
}

extern "C" void PlayResultAddScore(int team, int delta)
{
    int value = GameInfoGetTeamScore(team);

    ScrmGetTeamScore(team);
    value += delta;
    value = value < -254 ? -254 : (value > 255 ? 255 : value);
    ScrmSetTeamScore(team, (short)value);
    GameInfoSetTeamScore(team, value);
    if (delta != 0) {
        HudSetScore(team, value);
        GameEventFlagsSetFlag5(1);
    }
}

extern "C" int PlayResultIsDone(void)
{
    return _PlayResult_aSummary[0].mUnknown4;
}

extern "C" void PlayResultSetSummaryFlag(int value)
{
    _PlayResult_aSummary[0].mUnknown4 = value;
}

extern "C" int PlayResultGetSummaryKind(void)
{
    return _PlayResult_aSummary[0].mUnknown0;
}

extern "C" void PlayResultClearEventBits(void)
{
    _PlayResult_uEventBits = 0;
}

extern "C" void PlayResultSetEventBit(int bit)
{
    _PlayResult_uEventBits |= 1 << bit;
}

extern "C" unsigned char PlayResultTestEventBit(int bit)
{
    return _PlayResult_uEventBits & (1 << bit);
}
