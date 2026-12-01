// CatchUp.cpp: the catch-up ('ctup') handicap that scales ratings and contact
// chances for the team that is behind.


extern "C" void CatchUpComputeHandicap(void)
{
    float handicap = 0.0f;
    unsigned int high = 0;
    unsigned int low = 0;
    unsigned int score0;
    unsigned int score1;
    float scale;

    _CatchUp_pState->mUnknown0[1] = _CatchUp_pState->mUnknown0[0] = handicap;
    if (_CatchUp_pState->mUnknown8 == 0) {
        return;
    }
    switch (GameOptionsGet(14)) {
    case 0:
        score0 = ScrmGetTeamScore(0);
        score1 = ScrmGetTeamScore(1);
        scale = 8.0f;
        break;
    case 1:
        score0 = StyleTrackerGetTotal(0);
        score1 = StyleTrackerGetTotal(1);
        scale = 100000.0f;
        break;
    case 2:
    default:
        return;
    }
    if (score0 > score1) {
        high = score0;
        low = score1;
    } else if (score1 > score0) {
        high = score1;
        low = score0;
    }
    if (high != low) {
        float ratio = (high - low) / scale;
        unsigned int steps;

        if ((high == score0 && PlyrCtrlGetTeamPad(1) != 0xFF) || (high == score1 && PlyrCtrlGetTeamPad(0) != 0xFF)) {
            ratio = ceilf(ratio);
        } else {
            ratio = floorf(ratio);
        }
        steps = ratio > 4.0f ? 4.0f : ratio;
        if (steps > 1) {
            handicap = (steps - 1) * 0.33333334f;
        }
        if (high == score0) {
            if (PlyrCtrlGetTeamPad(1) != 0xFF && PlyrCtrlGetTeamPad(0) == 0xFF) {
                _CatchUp_pState->mUnknown0[1] = handicap;
            }
        } else if (PlyrCtrlGetTeamPad(0) != 0xFF && PlyrCtrlGetTeamPad(1) == 0xFF) {
            _CatchUp_pState->mUnknown0[0] = handicap;
        }
    }
}

extern "C" void CatchUpInit(void)
{
    void *pHandle = SyncStateRegister(0, (void **)&_CatchUp_pState, sizeof(Block_8009AB34), 0, 0x63747570);
    Block_8009AB34 *p = (Block_8009AB34 *)SyncStateGetData(pHandle);

    p->mUnknown0[1] = p->mUnknown0[0] = 0.0f;
    if (PracticeIsActive() == 0 && GameOptionsGet(8) != 0) {
        p->mUnknown8 = 1;
    } else {
        p->mUnknown8 = 0;
    }
    SyncStateCommit(pHandle);
}

extern "C" void CatchUpShutdown(void)
{
}

extern "C" void CatchUpRefresh(void)
{
    if (GameOptionsGet(8) != 0 && PracticeIsActive() == 0) {
        _CatchUp_pState->mUnknown8 = 1;
    } else {
        _CatchUp_pState->mUnknown8 = 0;
    }
    CatchUpComputeHandicap();
}

extern "C" short CatchUpAdjustRating(int team, int index, short value)
{
    int other = 1;
    float result;

    if (team == 1) {
        other = 0;
    }
    if (_CatchUp_pState->mUnknown0[team] != 0.0f) {
        result = value * (_CatchUp_pState->mUnknown0[team] * _CatchUp_afBoostScale[index] + 1.0f);
        if (result > 255.0f) {
            result = 255.0f;
        }
        value = result;
    } else if (_CatchUp_pState->mUnknown0[other] != 0.0f) {
        result = value * (1.0f - _CatchUp_pState->mUnknown0[other] * _CatchUp_afPenaltyScale[index]);
        if (result < 1.0f) {
            result = 1.0f;
        }
        value = result;
    }
    return value;
}

extern "C" int CatchUpAdjustMoveTimer(Object_80039F5C *p, int value)
{
    return value;
}

// FAKEMATCH: invented body; only its constant pool is evidenced
extern "C" {
static float _StrippedClampNegativeToOne(float x)
{
    return x < 0.0f ? 1.0f : x;
}
}

extern "C" int CatchUpAdjustFumbleChance(int team, int value)
{
    int other = 1;

    if (team == 1) {
        other = 0;
    }
    if (_CatchUp_pState->mUnknown0[team] != 0.0f) {
        value -= (int)(value * _CatchUp_pState->mUnknown0[team] * _CatchUp_fFumbleOwnScale);
    } else if (_CatchUp_pState->mUnknown0[other] != 0.0f) {
        value += (int)(value * (_CatchUp_fFumbleOtherScale * _CatchUp_pState->mUnknown0[other]));
    }
    return value;
}

extern "C" int CatchUpAdjustDefendBallChance(int team, int value)
{
    int other = 1;

    if (team == 1) {
        other = 0;
    }
    if (_CatchUp_pState->mUnknown0[team] != 0.0f) {
        value -= (int)(value * _CatchUp_pState->mUnknown0[team] * _CatchUp_fDefendBallOwnScale);
    } else if (_CatchUp_pState->mUnknown0[other] != 0.0f) {
        value += (int)(value * (_CatchUp_fDefendBallOtherScale * _CatchUp_pState->mUnknown0[other]));
    }
    return value;
}

extern "C" signed char CatchUpAdjustReactDelay(int team, signed char value)
{
    int other = 1;

    if (team == 1) {
        other = 0;
    }
    if (_CatchUp_pState->mUnknown0[team] != 0.0f) {
        value -= (int)(value * _CatchUp_pState->mUnknown0[team] * _CatchUp_fDelayOwnScale);
    } else if (_CatchUp_pState->mUnknown0[other] != 0.0f) {
        value += (int)(value * (_CatchUp_fDelayOtherScale * _CatchUp_pState->mUnknown0[other]));
    }
    return value;
}

extern "C" int CatchUpAdjustTargetRoll(int team, int value)
{
    int other = 1;

    if (team == 1) {
        other = 0;
    }
    if (_CatchUp_pState->mUnknown0[team] != 0.0f) {
        value -= (int)(value * _CatchUp_pState->mUnknown0[team] * _CatchUp_fTargetRollOwnScale);
    } else if (_CatchUp_pState->mUnknown0[other] != 0.0f) {
        value += (int)(value * (_CatchUp_fTargetRollOtherScale * _CatchUp_pState->mUnknown0[other]));
    }
    return value;
}

extern "C" int CatchUpAdjustContactChance(int team, int value)
{
    int other = 1;

    if (team == 1) {
        other = 0;
    }
    if (_CatchUp_pState->mUnknown0[team] != 0.0f) {
        value -= (int)(value * _CatchUp_pState->mUnknown0[team] * _CatchUp_fContactOwnScale);
    } else if (_CatchUp_pState->mUnknown0[other] != 0.0f) {
        value += (int)(value * (_CatchUp_fContactOtherScale * _CatchUp_pState->mUnknown0[other]));
    }
    return value;
}
