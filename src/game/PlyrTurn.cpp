// PlyrTurn.cpp: easing a player's turn toward a target heading.


extern "C" void PlyrTurnCheckReset(PlyrInfo_t *p)
{
    switch (AnimStGetCurrentState(p->mpUnknown792)) {
    case 73:
    case 74:
    case 157:
    case 159:
    case 160:
        break;
    default:
        PlyrTurnReset(p);
        break;
    }
}

extern "C" void PlyrTurnReset(PlyrInfo_t *p)
{
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        p->mTurn.mTarget[i] = 0;
        p->mTurn.mRate[i] = 1;
    }
    p->mTurn.mSettled = 0;
}

extern "C" void PlyrTurnSetTarget(PlyrInfo_t *p, int angle, int rate, int which, float scale)
{
    int delta = (angle - p->mMotion.mFacing) << 8 >> 8;

    delta = delta < -0x155555 ? -0x155555 : (delta > 0x155555 ? 0x155555 : delta);
    p->mTurn.mTarget[which] = FixedMul(delta, (int)(scale * 16777216.0f));
    p->mTurn.mRate[which] = rate;
}

extern "C" void PlyrTurnApply(PlyrInfo_t *p)
{
    PlyrTurn_t *pTurn = &p->mTurn;
    unsigned int i;

    if (pTurn != 0) {
        ObjModel_t *pBlock = p->mpUnknown4;

        for (i = 0; i <= 1; i++) {
            PlyrModelAddTwist(&pBlock->mModel44, pTurn->mAngle[i], i);
        }
    }
}

extern "C" void PlyrTurnUpdateTwist(PlyrInfo_t *p)
{
    PlyrTurn_t *pTurn = &p->mTurn;
    unsigned int i;

    PlyrTurnCheckReset(p);
    if (!pTurn->mSettled) {
        for (i = 0; i <= 1; i++) {
            if (pTurn->mAngle[i] != pTurn->mTarget[i]) {
                CamRLerp(&pTurn->mAngle[i], &pTurn->mSpeed[i], pTurn->mTarget[i],
                            _PlyrTurn_aiRateMax[pTurn->mRate[i]], _PlyrTurn_aiRateAccel[pTurn->mRate[i]]);
            }
        }
        pTurn->mSettled = 1;
    }
    PlyrTurnApply(p);
}

extern "C" int PlyrTurnGetAngle(PlyrInfo_t *p, int which)
{
    return p->mTurn.mAngle[which];
}
