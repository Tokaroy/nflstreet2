// PlyrLineUp.cpp: lining teams up at the sideline.


extern "C" void PlyrSendStandAt(Object_80039F5C *p, Vector_80039F5C *pPos, int angle)
{
    if (ScrmIsFieldFlipped() != 0) {
        pPos->mX = -pPos->mX;
        pPos->mY = -pPos->mY;
        angle += 180;
        if (angle > 360) angle -= 360;
    }
    Message_800F01CC message;
    memset(&message, 0, 4);
    message.mUnknown1[0] = (int)(pPos->mX * 4.0f);
    message.mUnknown1[1] = (int)(pPos->mY * 2.0f);
    message.mId = 63;
    message.mUnknown1[2] = ((int)((float)angle * 46603.37890625f)) >> 16;
    PlyrStateQueuePush(0, p->mpState, &message, p);
}

extern "C" void PlyrLineUpTeamAtSideline(int team)
{
    float x = 0.0f;
    int angle = 0;
    switch (team) {
    case 0: x = -31.666668f; break;
    case 1: x = 31.666668f; angle = 180; break;
    }
    unsigned int count = ScrmGetActivePlayerCount((unsigned char)team);
    for (unsigned short i = 0; i < count; i++) {
        Object_80039F5C *p = PlyrGet((unsigned char)team, i);
        Vector_80039F5C pos;
        pos.mX = x;
        pos.mY = _PlyrLineUp_afSidelineY[i];
        PlyrSendStandAt(p, &pos, angle);
    }
}

extern "C" void PlyrLineUpCommitTeam(int team)
{
    unsigned int count = ScrmGetActivePlayerCount((unsigned char)team);
    for (unsigned short i = 0; i < count; i++) {
        Object_80039F5C *p = PlyrGet((unsigned char)team, i);
        if (p->mpState->mId == 63) {
            Block_800CC180 *pBlock = &p->mUnknown336Block;
            Object_800B26B0 *pMotion = &p->mMotion;
            pBlock->mUnknown0 = 0;
            pBlock->mUnknown8 = pMotion->mPos.mX;
            pBlock->mUnknown12 = pMotion->mPos.mY;
            pBlock->mUnknown16 = pMotion->mFacing;
            pMotion->mUnknown28 = 0.0f;
            p->mUnknown512.mUnknown14 = 1;
            p->mUnknown512.mUnknown8 = pMotion->mFacing;
            p->mUnknown512.mUnknown4 = pMotion->mFacing;
            p->mUnknown512.mUnknown0 = 0.0f;
        }
    }
}

extern "C" void PlyrLineUpResetPlayer(Object_80039F5C *p)
{
    if (p->mpState->mId == 63) {
        PlyrSnapToMovePoint(p);
    } else {
        if (BallFindHeldBy(p) != 0 && BallGetCurrentHolder() == p) {
            BallReleaseStill(BallFindHeldBy(p), 5, 0);
        }
        PlyrStateQueueExitAndClear(0, p->mpState, p);
        PlyrLineUpSendToSideline(p);
        PlyrSnapToMovePoint(p);
    }
}

extern "C" void PlyrLineUpSendIdle(void)
{
    for (int team = 0; team <= 1; team++) {
        int count = ScrmGetActivePlayerCount((unsigned char)team);
        for (int i = 0; i < count; i++) {
            Object_80039F5C *p = PlyrGet((unsigned char)team, (unsigned short)i);
            Message_800F01CC message;
            memset(&message, 0, 4);
            message.mId = 9;
            message.mUnknown1[0] = 203;
            message.mUnknown1[1] = 0;
            message.mUnknown1[2] = 255;
            PlyrStateQueueSet(0, p->mQueue, &message, p);
        }
    }
}

extern "C" void PlyrLineUpSendToSideline(Object_80039F5C *p)
{
    float x = 0.0f;
    int angle = 0;
    switch (p->mIdBytes[2]) {
    case 0: x = -31.666668f; break;
    case 1: x = 31.666668f; angle = 180; break;
    }
    Vector_80039F5C pos;
    pos.mX = x;
    pos.mY = _PlyrLineUp_afSidelineY[p->mIdBytes[1]];
    PlyrSendStandAt(p, &pos, angle);
}

extern "C" void PlyrLineUpStart(void)
{
    if (PracticeIsActive() == 0) {
        PlyrLineUpTeamAtSideline(0);
        PlyrLineUpTeamAtSideline(1);
        ScrmSetPlayFlag(18, 1);
    }
}

extern "C" void PlyrLineUpClearFlag(void)
{
    ScrmSetPlayFlag(18, 0);
}

extern "C" void PlyrLineUpCommit(void)
{
    if (ScrmTestPlayFlag(18)) {
        PlyrLineUpCommitTeam(0);
        PlyrLineUpCommitTeam(1);
        PlyrLineUpClearFlag();
    }
}

extern "C" int PlyrLineUpIsKickoff(Object_80039F5C *p)
{
    ScrmPlayResult_t *pRule = ScrmGetPlayResult();
    int result = 0;
    int team = ScrmGetSnapOffense();
    if (team != ScrmGetOffenseTeam() && (pRule->mUnknown18 & 0x2000) != 0 && pRule->mUnknown1D != 6) {
        result = 1;
    }
    if (GamePlayGetMode() == 6) result = 1;
    if (ScrmGetDown() == 0) result = 1;
    if (p != 0 && !(__builtin_fabsf(p->mMotion.mPos.mX) <= 26.666668f)) result = 0;
    return result;
}

extern "C" void PlyrLineUpReset(int mode)
{
    unsigned int i;
    unsigned int count;

    if (PracticeIsActive() == 0) {
        switch (mode) {
        case 0:
            break;
        case 1:
            PlyrLineUpSendIdle();
            break;
        }
        PlyrLineUpClearFlag();
        PlyrLineUpStart();
        count = ScrmGetActivePlayerCount(0);
        for (i = 0; i < count; i++) {
            PlyrLineUpResetPlayer(PlyrGet(0, i));
        }
        count = ScrmGetActivePlayerCount(1);
        for (i = 0; i < count; i++) {
            PlyrLineUpResetPlayer(PlyrGet(1, i));
        }
    }
}
