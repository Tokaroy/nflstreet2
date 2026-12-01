// HandoffCam.cpp: the camera follow after a handoff.


extern "C" int HandoffCamIsExchange(PlyrInfo_t *a, PlyrInfo_t *b)
{
    int result = 0;

    if (a != 0 && b != 0) {
        if (a->mpState->mId == 26 && b->mpState->mId == 27) {
            result = 1;
        } else if (a->mpState->mId == 25 && (b->mpState->mId == 68 || b->mpState->mId == 90)) {
            result = 1;
        }
    }
    return result;
}

extern "C" unsigned char HandoffCamGetDuration(PlyrInfo_t *p)
{
    short average;

    BallGetCurrentHolder();
    average = (p->mRatings[4] + p->mRatings[2]) / 2;
    return Interpolate(average + 168, 510, 20, 40);
}

extern "C" int HandoffCamShouldEnd(void)
{
    PlyrInfo_t *p = BallGetCurrentHolder();
    PlyrCtrlInput_t input;

    if (_HandoffCam_sState.mUnknown4 == 0) {
        return 1;
    }
    if (p != 0) {
        PlyrInfo_t *pOther;

        PlyrCtrlReadInput(p, &input);
        if (input.mUnknown94 & 1) {
            return 1;
        }
        pOther = _HandoffCam_sState.mpUnknown0;
        if ((p->mFlags & 0x10000) || (pOther->mFlags & 0x10000) || (p->mFlags & 0x800)
            || (pOther->mFlags & 0x800) || p->mpState->mId == 15) {
            return 1;
        }
        if (p->mMotion.mPos.mY >= ScrmGetBallSpot().mY) {
            return 1;
        }
    }
    return 0;
}

extern "C" void HandoffCamEnd(void)
{
    PlyrInfo_t *p;
    int team;

    HandoffCamReset();
    CamMainFollowBall(CamGameGetCamera(5));
    p = BallGetCurrentHolder();
    team = ScrmGetOffenseTeam();
    if (p == 0) {
        CamGameSetModeAll(1);
    } else if (AssignPlayHasSlots() && PlyrCtrlGetTeamPad(team) != 255 && p->mpState->mId == 18) {
        PassIconsShow(0);
        CamGameSetModeAll(2);
    }
}

extern "C" void HandoffCamStart(PlyrInfo_t *a, PlyrInfo_t *b)
{
    HandoffCamReset();
    if (HandoffCamIsExchange(a, b)) {
        _HandoffCam_sState.mpUnknown0 = b;
        _HandoffCam_sState.mUnknown5 = 1;
        _HandoffCam_sState.mUnknown4 = HandoffCamGetDuration(b);
        PlyrStarLinkPlayer(PlyrCtrlGetTeamPad(b->mIdBytes[2]), b->mId);
        CamMainFollow(CamGameGetCamera(5), 2, b->mId, 0);
    }
}

extern "C" void HandoffCamUpdate(void)
{
    if (HandoffCamIsActive()) {
        if (HandoffCamShouldEnd()) {
            HandoffCamEnd();
        } else {
            _HandoffCam_sState.mUnknown4--;
        }
    }
}

extern "C" void HandoffCamReset(void)
{
    _HandoffCam_sState.mpUnknown0 = 0;
    _HandoffCam_sState.mUnknown4 = 0;
    _HandoffCam_sState.mUnknown5 = 0;
    PlyrStarClearLinks();
}

extern "C" int HandoffCamIsActive(void)
{
    return _HandoffCam_sState.mUnknown5;
}
