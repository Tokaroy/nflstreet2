// GameSkill.cpp: the difficulty level and the skill scalers it sets for the CPU
// and the players.


extern "C" void GameSkillReadOption(GameSkillState_t *p)
{
    p->mUnknown0 = GameOptionsGet(0);
}

extern "C" void GameSkillInit(void)
{
    void *pHandle = SyncStateRegister(0, (void **)&_GameSkill_pState, sizeof(GameSkillState_t), 0, 0x67736B6C);
    GameSkillState_t *p = (GameSkillState_t *)SyncStateGetData(pHandle);

    GameSkillReadOption(p);
    p->mUnknown4 = 1;
    SyncStateCommit(pHandle);
}

extern "C" void GameSkillShutdown(void)
{
}

extern "C" void GameSkillRefresh(void)
{
    GameSkillReadOption(_GameSkill_pState);
}

extern "C" unsigned int GameSkillGetTeamLevel(int team)
{
    if (InGameIsDemo() != 0) {
        return 1;
    }
    if (PlyrCtrlGetTeamPad(team) != 255) {
        return _GameSkill_pState->mUnknown4;
    }
    return _GameSkill_pState->mUnknown0;
}

extern "C" void GameSkillResetUserLevel(void)
{
    _GameSkill_pState->mUnknown4 = 1;
}

extern "C" short GameSkillAdjustRating(int team, int index, short value)
{
    if (PlyrCtrlGetTeamPad(team) != 255) {
        GameSkillGetTeamLevel(team == 0);
    } else {
        switch (GameSkillGetTeamLevel(team)) {
        case 0:
            break;
        case 1:
            value = (short)(_GameSkill_afLevel1Blend[index][0] * 255.0f + _GameSkill_afLevel1Blend[index][1] * value);
            break;
        case 2:
            value = (short)(_GameSkill_afLevel2Blend[index][0] * 255.0f + _GameSkill_afLevel2Blend[index][1] * value);
            break;
        }
    }
    return value;
}

extern "C" void GameSkillBoostEngageStrengths(int team, GameSkillParams_t *p)
{
    float d0;
    float d1;
    float d2;
    float d3;

    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        d0 = p->mUnknown18 * _GameSkill_fLevel0Scale18;
        d1 = p->mUnknown1C * _GameSkill_fLevel0Scale1C;
        d2 = p->mUnknown20 * _GameSkill_fLevel0Scale20;
        d3 = p->mUnknown24 * _GameSkill_fLevel0Scale24;
        break;
    case 1:
        d0 = p->mUnknown18 * 0.05f;
        d1 = p->mUnknown1C * 0.05f;
        d2 = p->mUnknown20 * 0.05f;
        d3 = p->mUnknown24 * 0.05f;
        break;
    case 2:
        d0 = p->mUnknown18 * 0.15f;
        d1 = p->mUnknown1C * 0.15f;
        d2 = p->mUnknown20 * 0.15f;
        d3 = p->mUnknown24 * 0.15f;
        break;
    default:
        d0 = 0.0f;
        d1 = 0.0f;
        d2 = 0.0f;
        d3 = 0.0f;
        break;
    }
    p->mUnknown18 += d0;
    p->mUnknown1C += d1;
    p->mUnknown20 += d2;
    p->mUnknown24 += d3;
}

extern "C" float GameSkillScaleEngageFade(int team, float value)
{
    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        value *= 0.35f;
        break;
    case 1:
        value *= 1.15f;
        break;
    case 2:
        value *= 1.25f;
        break;
    }
    return value;
}

extern "C" unsigned int GameSkillScaleEngageOffense(int team, unsigned int value)
{
    int flag = 0;

    if (PlyrCtrlGetTeamPad(team) != 255) {
        flag = 1;
        team = team == 0;
    }
    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        if (flag != 0) {
            value = (unsigned int)(value * 2.0f);
        } else {
            value = (unsigned int)(value * 0.8f);
        }
        break;
    case 1:
        value = (unsigned int)(value * 1.2f);
        break;
    case 2:
        value = (unsigned int)(value * 1.0f);
        break;
    }
    return value;
}

extern "C" int GameSkillGetBallReactFrames(int team)
{
    int result;

    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        result = 20;
        break;
    case 2:
        result = 6;
        break;
    case 1:
    default:
        result = 12;
        break;
    }
    return result;
}

extern "C" int GameSkillGetTargetReactFrames(int team)
{
    int result;

    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        result = 25;
        break;
    case 1:
        result = 15;
        break;
    case 2:
        result = 0;
        break;
    default:
        result = 12;
        break;
    }
    return result;
}

extern "C" int GameSkillGetRethinkFrames(int team)
{
    int result;

    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        result = 12;
        break;
    case 1:
        result = 6;
        break;
    case 2:
        result = 6;
        break;
    default:
        result = 6;
        break;
    }
    if (PlyrCtrlGetTeamPad(team ^ 1) == 255) {
        result += 2;
    }
    return result;
}

extern "C" int GameSkillGetPlayBallDelay(int team)
{
    int result;

    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        result = 35;
        break;
    case 1:
        result = 15;
        break;
    case 2:
        result = 10;
        break;
    default:
        result = 6;
        break;
    }
    if (PlyrCtrlGetTeamPad(team ^ 1) == 255) {
        result += 2;
    }
    return result;
}

extern "C" int GameSkillGetJumpBallDelay(void)
{
    int result;

    switch (GameSkillGetTeamLevel(ScrmGetOffenseTeam())) {
    case 0:
        result = 35;
        break;
    case 1:
        result = 20;
        break;
    case 2:
        result = 0;
        break;
    default:
        result = 6;
        break;
    }
    return result;
}

extern "C" int GameSkillPassesCoverRoll(int a, unsigned int value)
{
    int level = GameSkillGetTeamLevel(ScrmGetOffenseTeam());

    if (level == 1) {
        return value < 50;
    }
    return level == 0;
}

extern "C" float GameSkillScaleCatchChance(Object_80039F5C *p, float value)
{
    int team = p->mIdBytes[2];

    if (value > 0.0f) {
        switch (GameSkillGetTeamLevel(team)) {
        case 0:
            if (PlyrCtrlGetTeamPad(team) == 255) {
                value *= 0.15f;
            }
            break;
        case 1:
            break;
        case 2:
            if (PlyrCtrlGetTeamPad(team) == 255) {
                if (AnimStGetCurrentState(p->mpUnknown792) == 225) {
                    value *= 1.15f;
                } else {
                    value *= 1.15f;
                }
            }
            break;
        }
    }
    return value;
}

extern "C" float GameSkillScaleJarChance(int team, float value)
{
    if (value > 0.0f) {
        switch (GameSkillGetTeamLevel(team ^ 1)) {
        case 0:
        case 1:
            value *= 0.5f;
            break;
        case 2:
            PlyrCtrlGetTeamPad(team);
            break;
        }
    }
    return value;
}

extern "C" int GameSkillScaleContactChance(int team, int value)
{
    if (value > 0) {
        if (PlyrCtrlGetTeamPad(team) == 255) {
            switch (GameSkillGetTeamLevel(team)) {
            case 0:
                value = (int)(value * 0.85f);
                break;
            case 1:
                break;
            case 2:
                value = (int)(value * 1.15f);
                break;
            }
        } else {
            team = (team + 1) & 1;
            if (PlyrCtrlGetTeamPad(team) == 255) {
                switch (GameSkillGetTeamLevel(team)) {
                case 0:
                    value = (int)(value * 1.15f);
                    break;
                case 1:
                    break;
                case 2:
                    value = (int)(value * 0.85f);
                    break;
                }
            }
        }
    }
    return value;
}

extern "C" float GameSkillBoostCatchChance(int team, float value)
{
    if (PlyrCtrlGetTeamPad(team) != 255 && GameSkillGetTeamLevel(team ^ 1) == 0) {
        value += 0.15f;
    }
    if (value > 1.0f) {
        value = 1.0f;
    }
    return value;
}

extern "C" float GameSkillOffsetCatchChance(Object_80039F5C *p, float value)
{
    if (p->mUnknown8 != 255) {
        if (GameSkillGetTeamLevel(ScrmGetOffenseTeam()) == 0) {
            value += 0.15f;
        }
    } else {
        switch (GameSkillGetTeamLevel(ScrmGetOffenseTeam())) {
        case 0:
            value += -0.6f;
            break;
        case 1:
            value += -0.3f;
            break;
        case 2:
            break;
        }
    }
    if (value < 0.0f) {
        return 0.0f;
    }
    return value > 1.0f ? 1.0f : value;
}

extern "C" float GameSkillAdjustJarChance(int team, float value)
{
    int flag = 0;

    if (PlyrCtrlGetTeamPad(team) != 255) {
        team ^= 1;
        flag = 1;
    }
    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        if (flag != 0) {
            value *= 0.75f;
        }
        break;
    case 1:
        break;
    case 2:
        if (flag == 0) {
            value *= 0.83f;
        }
        break;
    }
    return value;
}

extern "C" int GameSkillScaleHitValue(Object_80039F5C *p, int value)
{
    int team = p->mIdBytes[2];
    int flag = 0;

    if (PlyrCtrlGetTeamPad(team) != 255) {
        team ^= 1;
        flag = 1;
    }
    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        if (flag == 0) {
            value = (int)(value * 2.0f);
        } else {
            value = (int)(value * 0.75f);
        }
        break;
    case 1:
        break;
    case 2:
        if (flag == 0) {
            value = (int)(value * 0.75f);
        }
        break;
    }
    return value;
}

extern "C" int GameSkillScalePursueDelay(Object_80039F5C *p, int value)
{
    int team = p->mIdBytes[2];
    int flag = 0;

    if (PlyrCtrlGetTeamPad(team) != 255) {
        team ^= 1;
        flag = 1;
    }
    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        break;
    case 1:
        if (flag == 0) {
            value = (int)(value * 0.75f);
        }
        break;
    case 2:
        if (flag == 0) {
            value = (int)(value * 0.5f);
        }
        break;
    }
    return value;
}

extern "C" int GameSkillScaleHitReduction(int team, int value)
{
    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        break;
    case 1:
        value = value * 7 / 6;
        break;
    case 2:
        value = value * 7 / 5;
        break;
    }
    return value;
}

extern "C" void GameSkillScaleDefendChance(int team, unsigned int *pValue)
{
    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        *pValue = *pValue * 6 / 5;
        break;
    case 1:
        *pValue = *pValue * 3 / 4;
        break;
    case 2:
        *pValue = *pValue * 2 / 3;
        break;
    }
}

// FAKEMATCH: invented body; only its constant pool is evidenced
extern "C" {
static void _StrippedFillFourScales(float *p)
{
    p[0] = 1.0f;
    p[1] = 0.75f;
    p[2] = 1.07f;
    p[3] = 1.15f;
}
}

extern "C" float GameSkillGetPlayBallThreshold(int team)
{
    float result;

    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        result = _GameSkill_fLevel0Factor * 0.5f;
        break;
    case 1:
        result = 0.25f;
        break;
    case 2:
        result = 0.12f;
        break;
    default:
        result = 1.0f;
        break;
    }
    return result;
}

extern "C" unsigned int GameSkillGetMoveBudget(int team)
{
    unsigned int result = 1000000000;

    if (PlyrCtrlGetTeamPad(team) == 255) {
        switch (GameSkillGetTeamLevel(team ^ 1)) {
        case 0:
            result = 500000000;
            break;
        case 2:
            result = 1250000000;
            break;
        case 1:
        default:
            result = 1000000000;
            break;
        }
    }
    return result;
}

extern "C" short GameSkillScaleMoveDelay(Object_80039F5C *p, short value)
{
    short result;

    if (GameSkillGetTeamLevel(p->mIdBytes[2]) == 0) {
        result = (short)(value * _GameSkill_fMoveDelayScale);
    } else {
        result = value;
    }
    return result;
}

extern "C" int GameSkillGetTackleTurnLimit(Object_80039F5C *p)
{
    int team = p->mIdBytes[2];
    int flag = 0;

    if (PlyrCtrlGetTeamPad(team) != 255) {
        team ^= 1;
        flag = 1;
    }
    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        if (flag != 0) {
            return (int)(_GameSkill_auTackleTurnLimit[0] * 46603.378f);
        }
        return (int)(_GameSkill_auTackleTurnLimit[2] * 46603.378f);
    case 2:
        if (flag != 0) {
            return (int)(_GameSkill_auTackleTurnLimit[2] * 46603.378f);
        }
        return (int)(_GameSkill_auTackleTurnLimit[0] * 46603.378f);
    case 1:
    default:
        return (int)(_GameSkill_auTackleTurnLimit[1] * 46603.378f);
    }
}

extern "C" void GameSkillAdjustDiveChance(Object_80039F5C *p, float *pA, float *pB)
{
    int team = p->mIdBytes[2];
    int flag = 0;

    if (PlyrCtrlGetTeamPad(team) != 255) {
        team ^= 1;
        flag = 1;
    }
    if (flag == 0) {
        switch (GameSkillGetTeamLevel(team)) {
        case 0:
            *pA *= 0.5f;
            *pB *= 2.0f;
            break;
        case 1:
            break;
        case 2:
            *pB *= 0.5f;
            break;
        }
    }
}

extern "C" void GameSkillScaleFumbleChance(Object_80039F5C *p, int *pValue)
{
    int team = p->mIdBytes[2];
    int flag = 0;

    if (PlyrCtrlGetTeamPad(team) != 255) {
        flag = 1;
    }
    if (flag == 0) {
        switch (GameSkillGetTeamLevel(team)) {
        case 0:
        case 1:
            break;
        case 2:
            *pValue = (int)(*pValue * 0.5f);
            break;
        }
    }
}

extern "C" int GameSkillAdjustContestedCatch(Object_80039F5C *p, signed char value)
{
    int team = p->mIdBytes[2];
    int flag = 0;

    if (PlyrCtrlGetTeamPad(team) != 255) {
        flag = 1;
    }
    if (flag == 0 && GameSkillGetTeamLevel(team) == 0) {
        value += 20;
    }
    return value;
}

extern "C" int GameSkillGetPitchThreshold(Object_80039F5C *p)
{
    int result;

    switch (GameSkillGetTeamLevel(p->mIdBytes[2])) {
    case 0:
        result = 76;
        break;
    case 2:
        result = 229;
        break;
    case 1:
    default:
        result = 153;
        break;
    }
    return result;
}

extern "C" short GameSkillScaleBlockRating(int team, short value)
{
    if (value > 0) {
        switch (GameSkillGetTeamLevel(team)) {
        case 0:
            if (PlyrCtrlGetTeamPad(team) == 255) {
                value = (short)(value * 0.5f);
            }
            break;
        case 1:
            break;
        case 2:
            if (PlyrCtrlGetTeamPad(team) == 255) {
                value = (short)(value * 1.15f);
            }
            break;
        }
    }
    return value;
}

extern "C" int GameSkillRollEngageGain(int team)
{
    int result = 0;

    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        result = SyncRandGetRange(0, 3) + 2;
        break;
    case 1:
        result = SyncRandGetRange(0, 5) + 3;
        break;
    case 2:
        result = SyncRandGetRange(0, 4) + 4;
        break;
    }
    return result;
}

extern "C" float GameSkillJitterObstacleDistance(int team, float value)
{
    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        value -= SyncRandGetFloat(0) * 3.0f;
        break;
    case 1:
        value -= SyncRandGetFloat(0) * 2.0f;
        break;
    case 2:
        value -= SyncRandGetFloat(0) * 0.0f;
        break;
    }
    if (value < 0.0f) {
        value = 0.0f;
    }
    return value;
}

extern "C" float GameSkillGetWideBlockScale(int team, int value)
{
    float result = value;
    int flag = 0;

    if (PlyrCtrlGetTeamPad(team) != 255) {
        flag = 1;
        team = team == 0;
    }
    switch (GameSkillGetTeamLevel(team)) {
    case 0:
        if (flag != 0) {
            result += 168.3f;
        } else {
            result += 63.75f;
        }
        break;
    case 1:
    case 2:
        result += 63.75f;
        break;
    default:
        result += 63.75f;
        break;
    }
    if (result > 255.0f) {
        result = 255.0f;
    }
    return result * (1.0f / 255.0f);
}

extern "C" int GameSkillGetVisionAngle(int team, int flag)
{
    int result;

    if (GameSkillGetTeamLevel(team) != 0) {
        if (flag != 0) {
            result = 0x400000;
        } else {
            result = 0x2AAAAA;
        }
    } else {
        result = 0x200000;
    }
    return result;
}
