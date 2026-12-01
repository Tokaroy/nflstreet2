// GameClock.cpp: the game clock ('clck') timers: start, stop, expiry and the
// period settings read from the game info table.


extern "C" int GameClockTimerIsExpired(GameClockTimer_t *p)
{
    return p->mUnknown8 == 0;
}

extern "C" void GameClockTimerDecrement(GameClockTimer_t *p)
{
    p->mUnknown8--;
    p->mUnknown10 = p->mUnknown4;
}

extern "C" void GameClockTimerCountDown(GameClockTimer_t *p, unsigned int time)
{
    if (!(p->mUnknown14 & 1)) {
        while (time >= p->mUnknown10) {
            if (p->mUnknown8 != 0) {
                time -= p->mUnknown10;
                GameClockTimerDecrement(p);
            } else {
                time = 0;
            }
        }
        p->mUnknown10 -= time;
    }
}

extern "C" void GameClockTimerIncrement(GameClockTimer_t *p)
{
    p->mUnknown8++;
    p->mUnknown10 = p->mUnknown4;
}

extern "C" void GameClockTimerCountUp(GameClockTimer_t *p, unsigned int time)
{
    while (time >= p->mUnknown10) {
        if (p->mUnknown8 <= 86399) {
            time += p->mUnknown10;
            GameClockTimerIncrement(p);
            if (p->mUnknown8 > 86399) {
                p->mUnknown8 = 0;
            }
        } else {
            p->mUnknown8 = 0;
        }
    }
    p->mUnknown10 -= time;
}

extern "C" void GameClockInit(int a, int b)
{
    void *pHandle = SyncStateRegister(0, (void **)&_GameClock_pState, sizeof(Block_8009D474), 0, 0x636C636B);
    Block_8009D474 *p = (Block_8009D474 *)SyncStateGetData(pHandle);

    p->mUnknown0 = 0;
    p->mUnknown98 = 0;
    p->mEntries[1].mUnknown0 = 0;
    p->mEntries[1].mUnknownC = a;
    p->mEntries[1].mUnknown8 = a;
    p->mEntries[1].mUnknown10 = b;
    p->mEntries[1].mUnknown4 = b;
    p->mEntries[0].mUnknown0 = 0;
    p->mEntries[0].mUnknownC = 1;
    p->mEntries[0].mUnknown8 = 1;
    p->mEntries[0].mUnknown10 = b;
    p->mEntries[0].mUnknown4 = b;
    p->mEntries[2].mUnknown0 = 0;
    p->mEntries[2].mUnknownC = 1;
    p->mEntries[2].mUnknown8 = 1;
    p->mEntries[2].mUnknown10 = b;
    p->mEntries[2].mUnknown4 = b;
    p->mEntries[3].mUnknown0 = 0;
    p->mEntries[3].mUnknownC = 1;
    p->mEntries[3].mUnknown8 = 1;
    p->mEntries[3].mUnknown10 = b;
    p->mEntries[3].mUnknown4 = b;
    p->mEntries[4].mUnknown0 = 0;
    p->mEntries[4].mUnknownC = 1;
    p->mEntries[4].mUnknown8 = 1;
    p->mEntries[4].mUnknown10 = b;
    p->mEntries[4].mUnknown4 = b;
    p->mEntries[5].mUnknown0 = 0;
    p->mEntries[5].mUnknownC = 1;
    p->mEntries[5].mUnknown8 = 1;
    p->mEntries[5].mUnknown10 = b;
    p->mEntries[5].mUnknown4 = b;
    SyncStateCommit(pHandle);
}

extern "C" int GameClockUpdate(unsigned int time)
{
    int flags = 0;

    if (_GameClock_pState->mEntries[1].mUnknown0 == 1) {
        int old = _GameClock_pState->mEntries[1].mUnknown8;

        GameClockTimerCountDown((GameClockTimer_t *)&_GameClock_pState->mEntries[1], time);
        if (_GameClock_pState->mEntries[1].mUnknown8 != old) {
            ScrmStatAddPossessionTime(1);
        }
    }
    if (ScrmIsTimed() != 0) {
        if (GameClockTimerIsExpired((GameClockTimer_t *)&_GameClock_pState->mEntries[1]) != 0) {
            if (PracticeIsActive() != 0) {
                GameClockSetTimer(1, GameClockGetTimerStart(1));
            } else {
                flags |= 1;
            }
        }
    } else if (ScrmGetWinner() != 2) {
        flags |= 1;
    }
    if (_GameClock_pState->mEntries[0].mUnknown0 == 1) {
        GameClockTimerCountDown((GameClockTimer_t *)&_GameClock_pState->mEntries[0], time);
        if (GameClockTimerIsExpired((GameClockTimer_t *)&_GameClock_pState->mEntries[0]) != 0) {
            if (PracticeIsActive() != 0) {
                GameClockSetTimer(0, GameClockGetTimerStart(0));
            } else {
                flags |= 2;
            }
        }
    }
    if (_GameClock_pState->mEntries[2].mUnknown0 == 1) {
        GameClockTimerCountUp((GameClockTimer_t *)&_GameClock_pState->mEntries[2], time);
    }
    if (_GameClock_pState->mEntries[3].mUnknown0 == 1) {
        GameClockTimerCountDown((GameClockTimer_t *)&_GameClock_pState->mEntries[3], time);
    }
    if (_GameClock_pState->mEntries[5].mUnknown0 == 1) {
        GameClockTimerCountDown((GameClockTimer_t *)&_GameClock_pState->mEntries[5], time);
    }
    if (ChallengeIsActive() != 0) {
        int mode = GamePlayGetMode();

        if (_GameClock_pState->mEntries[4].mUnknown0 == 1) {
            GameClockTimerCountDown((GameClockTimer_t *)&_GameClock_pState->mEntries[4], time);
        }
        if (GameClockTimerIsExpired((GameClockTimer_t *)&_GameClock_pState->mEntries[4]) != 0 && GamePlayGetMode() != 1) {
            flags |= 1;
            if (mode == 3) {
                ScrmEndPlay();
            } else if (mode == 5) {
                PlayCallRequestClose(1);
            }
        }
        if ((unsigned char)PostPlayIsReplayAllowed(gPostPlayPhase) != 0 && mode == 4 && ClockRuleTestFlags(0x10) == 0
            && ChallengeIsDecided(0) != 0) {
            flags |= 1;
        }
    } else if (ChallengeIsPairingGame() != 0) {
        int done = InGamePauseIsForfeit();
        int value;

        if (done != 0) {
            int mode = GamePlayGetMode();

            if (mode == 3) {
                ScrmEndPlay();
            } else if (mode == 5) {
                PlayCallRequestClose(1);
            }
        }
        value = 0;
        if (done != 0 || ChallengeIsDecided(&value) != 0) {
            flags |= 1;
            ChallengeRecordResult(value, 7);
        }
    }
    if (GameClockGetPeriod() == 5 && ScrmGetTeamScore(0) != ScrmGetTeamScore(1)) {
        flags |= 1;
    }
    _GameClock_pState->mUnknown94 = flags;
    return flags;
}

extern "C" void GameClockSetPeriod(int state)
{
    int previous = _GameClock_pState->mUnknown0;

    _GameClock_pState->mUnknown0 = state;
    _GameClock_pState->mUnknown98 = previous;
    TDbCompilePerformOp(0, "update 'FNIG' set 'RTQG' = \x85\n", state);
    _GameClock_pState->mUnknown94 &= ~1;
}

extern "C" int GameClockGetPeriod(void)
{
    if (_GameClock_pState != 0) {
        return _GameClock_pState->mUnknown0;
    }
    return 0;
}

extern "C" void GameClockStartTimer(int index, int value)
{
    Entry_8009D964 *pEntry = &_GameClock_pState->mEntries[index];

    if (value != 0) {
        GameClockSetTimer(index, value);
    }
    pEntry->mUnknown0 = 1;
}

extern "C" void GameClockStopTimer(int index)
{
    Block_8009D474 *p = _GameClock_pState;
    Entry_8009D964 *pEntry = &p->mEntries[index];

    if (p != 0) {
        if (index != 1 || ClockRuleTestFlags(0x800) == 0) {
            pEntry->mUnknown0 = 0;
        }
    }
}

extern "C" void GameClockPauseTimer(int index)
{
    Entry_8009D964 *pEntry = &_GameClock_pState->mEntries[index];

    pEntry->mUnknown14 |= 1;
}

extern "C" void GameClockResumeTimer(int index)
{
    Entry_8009D964 *pEntry = &_GameClock_pState->mEntries[index];

    pEntry->mUnknown14 &= ~1;
}

extern "C" void GameClockSetTimer(int index, int value)
{
    Entry_8009D964 *p = &_GameClock_pState->mEntries[index];

    p->mUnknown8 = value;
    p->mUnknown10 = p->mUnknown4;
}

extern "C" void GameClockSetGameLength(int value)
{
    _GameClock_pState->mEntries[1].mUnknownC = value;
}

extern "C" unsigned int GameClockGetTimerValue(int index)
{
    Entry_8009D964 *pEntry = &_GameClock_pState->mEntries[index];

    return pEntry->mUnknown8;
}

extern "C" int GameClockGetTimerStart(int index)
{
    Entry_8009D964 *pEntry = &_GameClock_pState->mEntries[index];

    return pEntry->mUnknownC;
}

extern "C" int GameClockGetTimerRate(int index)
{
    Entry_8009D964 *pEntry = &_GameClock_pState->mEntries[index];

    return pEntry->mUnknown4;
}

extern "C" int GameClockIsTimerRunning(int index)
{
    Entry_8009D964 *pEntry = &_GameClock_pState->mEntries[index];

    return pEntry->mUnknown0 == 1;
}

extern "C" int GameClockGetTimerTicks(int index)
{
    Entry_8009D964 *pEntry = &_GameClock_pState->mEntries[index];

    return pEntry->mUnknown10;
}
