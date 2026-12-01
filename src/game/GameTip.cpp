// GameTip.cpp: the in-game tips shown during play.


extern "C" void GameTipOpen(unsigned int index)
{
    int side = -1;

    if (InGameIsDemo() != 0 || GameModeTypeIsSpecial() != 0) {
        return;
    }
    switch (_GameTip_aTips[index].mUnknown10) {
    case 0:
        break;
    case 1:
        side = PlyrCtrlGetTeamPad(ScrmGetOffenseTeam());
        break;
    case 2:
        side = PlyrCtrlGetTeamPad(ScrmGetDefenseTeam());
        break;
    }
    _GameTip_bOpen = 1;
    switch (index) {
    case 0:
        PauseOpenScreen(7, 14, side);
        break;
    case 1:
        PauseOpenScreen(7, 11, side);
        break;
    case 2:
        PauseOpenScreen(7, 10, side);
        break;
    case 3:
        PauseOpenScreen(7, 13, side);
        break;
    case 4:
        PauseOpenScreen(7, 0, side);
        break;
    case 5:
        PauseOpenScreen(7, 1, side);
        break;
    case 8:
        PauseOpenScreen(7, 2, side);
        break;
    case 6:
        PauseOpenScreen(7, 4, side);
        break;
    case 7:
        PauseOpenScreen(7, 5, side);
        break;
    case 9:
        PauseOpenScreen(7, 6, side);
        break;
    case 10:
        PauseOpenScreen(7, 7, side);
        break;
    case 11:
        PauseOpenScreen(7, 8, side);
        break;
    case 12:
        PauseOpenScreen(7, 9, side);
        break;
    case 13:
        PauseOpenScreen(7, 12, side);
        break;
    case 14:
        PauseOpenScreen(7, 15, side);
        break;
    default:
        _GameTip_bOpen = 0;
        break;
    }
}

extern "C" void GameTipSelectPending(void)
{
    unsigned int i = 0;
    int found = 0;

    if (GameOptionsGet(15) != 0) {
        /* Whether the ScrmGetOffenseTeam / ScrmGetDefenseTeam team has a human controller. */
        int humanA = 1;
        int humanB;

        _GameTip_iCheckCount++;
        if (PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) == 255) {
            humanA = 0;
        }
        humanB = 1;
        if (PlyrCtrlGetTeamPad(ScrmGetDefenseTeam()) == 255) {
            humanB = 0;
        }
        if ((humanA && ScrmGetOffenseTeam() == ScrmGetSnapOffense()) || (humanB && ScrmGetDefenseTeam() == ScrmGetSnapDefense())) {
            _GameTip_iHumanSnapRun++;
        } else {
            _GameTip_iHumanSnapRun = 0;
        }
        for (i = 0; i < 15; i++) {
            if (_GameTip_aTips[i].mUnknown0 == 0 || _GameTip_abShown[i] != 0) {
                continue;
            }
            if ((_GameTip_aTips[i].mUnknown10 == 0 && (humanA || humanB)) || (_GameTip_aTips[i].mUnknown10 == 1 && humanA)
                || (_GameTip_aTips[i].mUnknown10 == 2 && humanB)) {
                if (_GameTip_aTips[i].mUnknown4 != 0 && _GameTip_iCheckCount >= _GameTip_aTips[i].mUnknown4 && _GameTip_abTriggered[i] == 0) {
                    found = 1;
                }
                if (_GameTip_aTips[i].mUnknown8 != 0 && _GameTip_abTriggered[i] != 0) {
                    found = 1;
                }
                if (_GameTip_aTips[i].mUnknownC != 0 && _GameTip_abTriggered[i] == 0 && _GameTip_iHumanSnapRun >= _GameTip_aTips[i].mUnknownC) {
                    found = 1;
                }
                if (_GameTip_bSuppressed != 0 && _GameTip_aTips[i].mUnknown1 != 0) {
                    found = 0;
                }
            }
            if (found) {
                break;
            }
        }
    }
    _GameTip_bPending = found;
    _GameTip_iPendingIndex = i;
    if (ScrmGetWinner() != 2) {
        _GameTip_bPending = 0;
    }
    if (ChallengeIsActive() != 0
        && (InGamePauseIsRestart() != 0
            || (ChallengeIsActive() != 0 && ChalGetCurrent()->mUnknown1A4 != 0 && GameClockGetTimerValue(4) == 0))) {
        _GameTip_bPending = 0;
    }
    if (InGameIsDemo() != 0 || GameModeTypeIsSpecial() != 0) {
        _GameTip_bPending = 0;
    }
    if (_GameTip_iPendingIndex == 3) {
        if (PlyrCtrlGetTeamPad(0) == 255 && GamebreakerIsEarned(0) == 0) {
            _GameTip_bPending = 0;
            _GameTip_abTriggered[3] = 0;
        }
        if (PlyrCtrlGetTeamPad(1) == 255 && GamebreakerIsEarned(1) == 0) {
            _GameTip_bPending = 0;
            _GameTip_abTriggered[3] = 0;
        }
    }
}

extern "C" void GameTipRumblePads(void)
{
    unsigned char saved = RumbleIsEnabled();

    RumbleEnable(1);
    if (GameOptionsGet(9) != 0) {
        unsigned int i;

        for (i = 0; i <= 9; i++) {
            if (PerGetDeviceStatus(ConGetChannelInfo(i, 0)) == 2 && PlyrCtrlGetPadTeam(i) != 255) {
                RumbleStart(i, 127, 20);
            }
        }
    }
    RumbleEnable(saved);
}

extern "C" void GameTipShowPending(void)
{
    if (_GameTip_bPending != 0) {
        int index;

        GameTipOpen(_GameTip_iPendingIndex);
        index = _GameTip_iPendingIndex;
        _GameTip_iHumanSnapRun = 0;
        _GameTip_abShown[index] = 1;
        if (index == 1 || index == 2) {
            _GameTip_abShown[1] = 1;
            _GameTip_abShown[2] = 1;
        }
    }
}

extern "C" void GameTipMarkShown(int index, int team)
{
    if (PlyrCtrlGetTeamPad(team) != 255) {
        _GameTip_abShown[index] = 1;
    }
}

extern "C" void GameTipClearTriggered(int index, int team)
{
    if (PlyrCtrlGetTeamPad(team) != 255 && _GameTip_abShown[index] == 0) {
        _GameTip_abTriggered[index] = 0;
    }
}

extern "C" void GameTipTrigger(int index, int team, Object_80039F5C *p)
{
    if (PlyrCtrlGetTeamPad(team) == 255 && (index == 1 || index == 2)) {
        index = 3;
        team = team == 0;
    }
    if (PlyrCtrlGetTeamPad(team) != 255) {
        int flag = 0;

        if (_GameTip_aTips[index].mUnknown9 == 0 || p == 0 || (p->mFlags & 0x4000) != 0) {
            flag = 1;
        }
        if (flag && _GameTip_abTriggered[index] != 1) {
            _GameTip_abTriggered[index] = 1;
        }
    }
}

extern "C" void GameTipReset(void)
{
    _GameTip_iCheckCount = 0;
    _GameTip_iHumanSnapRun = 0;
    if (_GameTip_bResetHistory != 0) {
        int i;

        for (i = 0; i < 15; i++) {
            _GameTip_abShown[i] = 0;
            _GameTip_abTriggered[i] = 0;
        }
        _GameTip_bResetHistory = 1;
    }
}

extern "C" void GameTipForceShow(int index)
{
    if ((GameOptionsGet(15) != 0 || index == 14) && _GameTip_abShown[index] == 0) {
        _GameTip_iPendingIndex = index;
        _GameTip_bPending = 1;
        GameTipShowPending();
    }
}

extern "C" int GameTipWasShown(int index)
{
    return _GameTip_abShown[index];
}

extern "C" int GameTipIsPending(void)
{
    return _GameTip_bPending;
}

extern "C" int GameTipIsOpen(void)
{
    return _GameTip_bOpen;
}

extern "C" void GameTipClose(void)
{
    _GameTip_bPending = 0;
    _GameTip_bOpen = 0;
}

extern "C" float GameTipGetMoveThreshold(void)
{
    return 0.75f;
}

extern "C" void GameTipSetSuppressed(void)
{
    int team;

    if ((ScrmGetPlayTurnovers() & 1) == 0) {
        team = ScrmGetSnapOffense();
    } else {
        team = ScrmGetSnapDefense();
    }
    if (PlyrCtrlGetTeamPad(team) != 255) {
        _GameTip_bSuppressed = 1;
    }
}

extern "C" void GameTipClearSuppressed(void)
{
    _GameTip_bSuppressed = 0;
}
