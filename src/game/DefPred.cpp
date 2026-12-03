// DefPred.cpp: defensive coverage AI (which defender covers whom) and the DefPred
// module that predicts the offense's play.


extern "C" void DefCoverInterruptPlayer(PlyrInfo_t *p)
{
    PlyrStateMsg_t message;

    memset(&message, 0, sizeof(message));
    message.mId = 11;
    PlyrStateQueueSet(0, p->mpState, &message, p);
    memset(&message, 0, sizeof(message));
    message.mId = 2;
    PlyrStateQueueInsertNext(0, p->mpState, &message, p);
}

extern "C" void DefCoverInitReceivers(void)
{
    int team = ScrmGetOffenseTeam();
    DefCoverData_t *p = AssignPlayInfoGetDefCoverData();
    unsigned char i;

    p->mUnknown198 = 3;
    if (AssignPlayHasSlots() != 0) {
        for (i = 0; i < p->mUnknown198; i++) {
            p->mUnknown199[i] = PlayBookGetReceiver(team, i, &p->mUnknown19C[i]);
        }
    } else {
        for (i = 0; i < p->mUnknown198; i++) {
            p->mUnknown199[i] = i + 1;
            p->mUnknown19C[i] = 0;
        }
    }
}

extern "C" void DefCoverFlipFormation(int flag)
{
    unsigned char team;
    PlayBookFormation_t *pObject;

    AssignPlayInfoGetDefCoverData();
    team = ScrmGetDefenseTeam();
    pObject = PlayBookGetFormation(team);
    pObject->mUnknown8.mUnknownF ^= 1;
    if (flag != 0) {
        PlayAlignTeam(pObject, team, gPlayAlignNormSet);
    }
}

extern "C" int DefCoverComputeStrongSide(DefCoverData_t *p)
{
    int result = 0;
    int team = ScrmGetOffenseTeam();
    unsigned char minusSide = 0;
    unsigned char plusSide = 0;
    PlayBookFormation_t *pTeam = PlayBookGetFormation(team);
    unsigned char i = 0;
    float ballX = ScrmGetBallSpot().mX;
    int carrierId = PlayMotionGetSelectedRef();

    do {
        PlyrInfo_t *pObject = PlyrGet(team, p->mUnknown199[i]);
        FieldPoint_t pos;

        if ((pObject->mFlags & 0x40000) || carrierId == pObject->mId) {
            pos.mX = pObject->mMotion.mPos.mX;
        } else {
            PlayBookPosition_t *pEntry = PlaySetGetEntry(pTeam, p->mUnknown199[i], 0);

            pos.mX = (pTeam->mUnknown8.mUnknownF == 1 ? &pEntry->mUnknown18 : &pEntry->mUnknown10)->mX;
            // FAKEMATCH: Y is stored through &pos while X is stored directly, which places &pos after the first ternary as the target does
            (&pos)->mY = (pTeam->mUnknown8.mUnknownF == 1 ? &pEntry->mUnknown18 : &pEntry->mUnknown10)->mY;
            pos.mX += ballX;
        }
        p->mUnknown1AC[i] = pos.mX;
        if (!(__builtin_fabsf(pos.mX - ballX) <= 0.5f)) {
            if (!(pos.mX < ballX)) {
                plusSide++;
            } else {
                minusSide++;
            }
        }
        i++;
    } while (i <= 2);
    if (plusSide >= minusSide) {
        result = 1;
    }
    return result;
}

extern "C" void DefCoverClearState(DefCoverData_t *p)
{
    unsigned int i;

    memset(p, 0, 20);
    p->mUnknown0 = 0;
    for (i = 0; i <= 1; i++) {
        p->mUnknown4[i] = 0;
    }
    if (PlyrCtrlGetTeamPad(ScrmGetDefenseTeam()) == 0xFF) {
        SyncRandGetRange(0, 100);
    }
}

extern "C" int DefCoverShouldSwitchMark(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    int result = 0;

    if (p != 0 && pOther != 0 && SyncRandGetFloat(0) < p->mRatings[8] / 255.0f
        && DefCoverIsFacingPlayer(p, pOther, 0x400000) != 0) {
        PlyrInfo_t *pCarrier = BallGetCurrentHolder();

        if (pCarrier != 0) {
            FieldPoint_t carrierDelta;
            FieldPoint_t otherDelta;
            float carrierDistance;
            float otherDistance;

            Vec2Sub(&carrierDelta, &pCarrier->mMotion.mPos, &p->mMotion.mPos);
            Vec2Sub(&otherDelta, &pOther->mMotion.mPos, &p->mMotion.mPos);
            carrierDistance = Vec2Magnitude(&carrierDelta);
            otherDistance = Vec2Magnitude(&otherDelta);
            if (carrierDistance > 3.0f) {
                result = carrierDistance > otherDistance;
            }
        }
    }
    return result;
}

extern "C" void DefCoverPreSnapInit(void)
{
    DefCoverData_t *p = AssignPlayInfoGetDefCoverData();

    if (SyncRandGetRange(0, 100) < 75) {
        p->mUnknown1C5 = 1;
    } else {
        p->mUnknown1C5 = 0;
    }
    PassLaneResetReceivers();
    DefCoverClearState(p);
    AssignCoverReset();
    DefCoverBuildZones();
}

extern "C" void DefCoverSetupFormation(int flag)
{
    DefCoverData_t *p = AssignPlayInfoGetDefCoverData();
    int team;
    PlayBookFormation_t *pObject;
    PlayBookFormation_t *pOther;

    DefCoverInitReceivers();
    team = ScrmGetDefenseTeam();
    pObject = PlayBookGetFormation((unsigned char)team);
    pOther = PlayBookGetFormation(ScrmGetOffenseTeam());
    if ((pObject->mUnknown8.mUnknown14 & 1) && (PlayBookGetPlay((unsigned char)team)->mUnknown18 & 1)
        && PlyrCtrlGetTeamPad(team) == 0xFF) {
        p->mUnknown1A8 = pObject->mUnknown8.mUnknownF == 0;
        if (DefCoverComputeStrongSide(p) != 0) {
            if (p->mUnknown1A8 == 0) {
                p->mUnknown1A8 = 1;
            }
        } else if (p->mUnknown1A8 == 1) {
            p->mUnknown1A8 = 0;
        }
        if (pOther->mUnknown8.mUnknownF != 0) {
            DefCoverFlipFormation(flag);
        }
        p->mUnknown1A9 = 1;
    } else {
        p->mUnknown1A9 = 0;
        p->mUnknown1A8 = 1;
    }
    if (PlyrCtrlGetTeamPad(team) == 0xFF) {
        p->mUnknown11 = 1;
        p->mUnknownC = 60;
    }
}

extern "C" void DefCoverRefreshStrongSide(void)
{
    DefCoverData_t *p = AssignPlayInfoGetDefCoverData();
    int team;

    AssignCoverInitSlots();
    AssignCoverAssignSlots(0);
    team = ScrmGetDefenseTeam();
    if ((PlayBookGetFormation((unsigned char)team)->mUnknown8.mUnknown14 & 1) && (PlayBookGetPlay((unsigned char)team)->mUnknown18 & 1)
        && PlyrCtrlGetTeamPad(team) == 0xFF) {
        if (DefCoverComputeStrongSide(p) != 0) {
            if (p->mUnknown1A8 == 0) {
                p->mUnknown1A8 = 1;
            }
        } else if (p->mUnknown1A8 == 1) {
            p->mUnknown1A8 = 0;
        }
        p->mUnknown1A9 = 1;
    } else {
        p->mUnknown1A9 = 0;
        p->mUnknown1A8 = 1;
    }
}

extern "C" void DefCoverStartPlay(void)
{
    DefCoverData_t *p = AssignPlayInfoGetDefCoverData();

    DefCoverInitReceivers();
    p->mUnknown1A2 = 0;
    p->mUnknown1A8 = DefCoverComputeStrongSide(p);
    DefCoverBuildZones();
    DefReactResetCounts();
}

extern "C" void DefCoverUpdate(void)
{
    DefCoverData_t *p = AssignPlayInfoGetDefCoverData();

    DefCoverSortReceivers();
    p->mUnknown14--;
    if (p->mUnknown14 & 0x8000) {
        DefCoverBuildZones();
    }
}

extern "C" int DefCoverGetBallSituation(PlyrInfo_t *p)
{
    int check = 0;
    Ball_t *pBall = BallGetCurrent();
    PlyrInfo_t *pCarrier = BallGetCurrentHolder();

    if (pCarrier != 0) {
        if (pCarrier->mIdBytes[3] == 1) {
            int pending;

            if (ScrmTestPlayFlag(0) == 1) {
                return 6;
            }
            pending = PlyrStateQueueFind(0, pCarrier->mpState, 18, 0xFFFF);
            if (pending != 0xFFFF || PlyrStateQueueFind(0, pCarrier->mpState, 15, 0xFFFF) != pending
                || AssignIsPlayType2() != 0) {
                PlyrInfo_t *pTarget;
                FieldPoint_t ball;

                if (pCarrier->mFlags & 0x8000) {
                    return 2;
                }
                pTarget = PlyrRefGetPlayer(&p->mUnknown1036);
                if (pTarget != 0 && (pTarget->mUnknown1052 == 2 || pTarget->mUnknown1052 == 3)) {
                    unsigned int limit = GameSkillGetTargetReactFrames(p->mIdBytes[2]);
                    AssignPursueTable_t *pLookup = AssignPursueGet();

                    if (pLookup->mpUnknown4[0] != p->mIdBytes[1] && pLookup->mpUnknown4[1] != p->mIdBytes[1]) {
                        int kind = pLookup->mpUnknown12[p->mIdBytes[1]];

                        if ((kind == 2 || kind == 0) && AssignEngageSysGetFrames() > limit) {
                            check = 1;
                        }
                    }
                }
                ball = ScrmGetBallSpot();
                if (p->mpState->mId == 30 && p->mMotion.mPos.mY < ball.mY - 1.0f) {
                    if (AssignPlayHasSlots() != 0) {
                        return 4;
                    }
                    if (AssignIsPlayType11To18() != 0) {
                        return 5;
                    }
                }
            } else if (AnimStGetCurrentState(pCarrier->mpUnknown792) != 34) {
                check = 1;
            }
            if (check != 0) {
                unsigned int limit = GameSkillGetBallReactFrames(p->mIdBytes[2]);
                int kind = AssignPursueGet()->mpUnknown12[p->mIdBytes[1]];
                PlyrInfo_t *pHolder;

                if (kind == 4) {
                    limit += 15;
                } else if (kind == 3) {
                    limit += 6;
                }
                pHolder = BallGetHolder(pBall);
                if (AssignIsPlayType11To18() != 0 && (pHolder->mUnknown2914 != 0 || pHolder->mpState->mId == 91)) {
                    limit /= 2;
                }
                if (BallGetStateFrames(pBall) > limit) {
                    return 5;
                }
            }
        }
    } else {
        switch (BallStateGet(pBall, 0)) {
        case 4:
            if (BallGetTarget(BallGetCurrent()) != 0 || MiniGameGetType() == 1) {
                return 4;
            }
            break;
        case 2:
            break;
        case 3:
            if (ScrmTestPlayFlag(0) == 1) {
                return 6;
            }
            if (AssignIsPlayType2() != 0) {
                return 1;
            }
            return 3;
        default:
            return 6;
        }
    }
    return 0;
}

extern "C" void DefCoverResetDefenders(void)
{
    int i = 0;
    int team = ScrmGetDefenseTeam();
    PlyrStateMsg_t message;
    int count;

    memset(&message, 0, sizeof(message));
    message.mId = 2;
    count = ScrmGetActivePlayerCount(team);
    for (; i < count; i++) {
        PlyrInfo_t *p = PlyrGet(team, (unsigned char)i);

        PlyrClearPendingMsg(p, 0);
        switch (p->mpState->mId) {
        case 32:
        case 94:
            if (p->mpState[1].mId != 2) {
                PlyrStateQueueInsertNext(0, p->mpState, &message, p);
            }
            break;
        case 28:
            if (p->mUnknown9[0] == 1) {
                PlyrStateQueueInsertNext(0, p->mpState, &message, p);
            } else {
                DefCoverInterruptPlayer(p);
            }
            break;
        default:
            if (p->mUnknown9[0] != 1 && p->mpState->mId != 11 && p->mpState->mId != 16
                && p->mpState->mId != 17 && p->mpState->mId != 10 && p->mpState->mId != 12) {
                DefCoverInterruptPlayer(p);
            } else {
                PlyrStateQueueSet(0, p->mpState, &message, p);
            }
            break;
        }
    }
}

extern "C" void DefCoverSortReceivers(void)
{
    DefCoverData_t *p = AssignPlayInfoGetDefCoverData();
    int team = ScrmGetOffenseTeam();

    if (AssignPlayHasSlots() == 1) {
        unsigned char i;
        int swapped;

        if (p->mUnknown1A2 == 0) {
            for (i = 0; i <= 2; i++) {
                p->mUnknown19F[i] = PlayBookGetReceiver(team, i, 0);
            }
        }
        do {
            swapped = 0;
            for (i = 0; i <= 1; i++) {
                PlyrInfo_t *pA = PlyrGet(team, p->mUnknown19F[i]);
                PlyrInfo_t *pB = PlyrGet(team, p->mUnknown19F[i + 1]);

                if (pA->mMotion.mPos.mY < pB->mMotion.mPos.mY) {
                    unsigned char temp = p->mUnknown19F[i];

                    swapped = 1;
                    p->mUnknown19F[i] = p->mUnknown19F[i + 1];
                    p->mUnknown19F[i + 1] = temp;
                }
            }
        } while (swapped == 1);
        p->mUnknown1A2 = 1;
    }
}

extern "C" void DefCoverBuildZones(void)
{
    DefCoverData_t *p = AssignPlayInfoGetDefCoverData();
    DefCoverZone_t *pBoxes;
    Vec3_t pos;
    FieldPoint_t ball;
    float offset;
    int i;

    BallGetPosition(BallGetCurrent(), &pos);
    pBoxes = p->mUnknown18;
    ball = ScrmGetBallSpot();
    p->mUnknown14 = 12;
    if (pos.mX > ScrmGetSidelineX() * 0.5f) {
        pos.mX = ScrmGetSidelineX() * 0.5f;
    } else if (pos.mX < -ScrmGetSidelineX() * 0.5f) {
        pos.mX = -ScrmGetSidelineX() * 0.5f;
    }
    offset = pos.mX * 0.25f;
    for (i = 0; i < 10; i++) {
        pBoxes[i].mUnknown0 = ScrmGetEndLineY();
        pBoxes[i].mUnknown4 = ball.mY + _DefCover_fDeepZoneNear;
        pBoxes[i].mUnknown8 = _DefCover_aDeepZoneSpans[i].mX * ScrmGetSidelineX();
        pBoxes[i].mUnknownC = _DefCover_aDeepZoneSpans[i].mY * ScrmGetSidelineX();
    }
    if (ball.mY < ScrmGetGoalLineY() - 5.0f) {
        pBoxes[10].mUnknown0 = pBoxes[11].mUnknown0 = ball.mY + 10.5f;
    } else {
        pBoxes[10].mUnknown0 = pBoxes[11].mUnknown0 = ScrmGetGoalLineY() + 7.0f;
    }
    pBoxes[10].mUnknown4 = pBoxes[11].mUnknown4 = ball.mY - 5.5f;
    pBoxes[10].mUnknown8 = -ScrmGetSidelineX();
    pBoxes[10].mUnknownC = offset - 8.0f;
    pBoxes[11].mUnknown8 = offset + 8.0f;
    pBoxes[11].mUnknownC = ScrmGetSidelineX();
    if (ball.mY < ScrmGetGoalLineY() - 8.0f) {
        pBoxes[12].mUnknown0 = pBoxes[13].mUnknown0 = ball.mY + 10.0f;
    } else {
        pBoxes[12].mUnknown0 = pBoxes[13].mUnknown0 = ScrmGetGoalLineY() + 7.0f;
    }
    pBoxes[12].mUnknown4 = pBoxes[13].mUnknown4 = ball.mY - 7.0f;
    pBoxes[12].mUnknown8 = -ScrmGetSidelineX();
    pBoxes[12].mUnknownC = offset - 8.0f;
    pBoxes[13].mUnknown8 = offset + 8.0f;
    pBoxes[13].mUnknownC = ScrmGetSidelineX();
    for (i = 14; i < 24; i++) {
        pBoxes[i].mUnknown4 = ball.mY + _DefCover_fShortZoneNear;
        pBoxes[i].mUnknown0 = ball.mY + _DefCover_fShortZoneDepth > ScrmGetGoalLineY() + _DefCover_fShortZoneGoalMargin
                                  ? ScrmGetGoalLineY() + _DefCover_fShortZoneGoalMargin
                                  : ball.mY + _DefCover_fShortZoneDepth;
        pBoxes[i].mUnknown8 = _DefCover_aShortZoneSpans[i - 14].mX;
        pBoxes[i].mUnknownC = _DefCover_aShortZoneSpans[i - 14].mY;
        pBoxes[i].mUnknown8 = pBoxes[i].mUnknown8 < -ScrmGetSidelineX() ? -ScrmGetSidelineX() : pBoxes[i].mUnknown8;
        pBoxes[i].mUnknownC = pBoxes[i].mUnknownC > ScrmGetSidelineX() ? ScrmGetSidelineX() : pBoxes[i].mUnknownC;
    }
}

extern "C" int DefCoverGetMode(void)
{
    return AssignPlayInfoGetDefCoverData()->mUnknown0;
}

extern "C" int DefCoverGetStrongSide(void)
{
    return AssignPlayInfoGetDefCoverData()->mUnknown1A8;
}

/* Centre of zone box index of the play state; boxes 14-23 take their depth
   halfway between the box edge and the spot ScrmGetBallSpot returns. */
extern "C" void DefCoverGetZoneCenter(PlyrInfo_t *p, int index, FieldPoint_t *pOut)
{
    DefCoverData_t *pState = AssignPlayInfoGetDefCoverData();
    DefCoverZone_t *pBox = &pState->mUnknown18[index];

    pOut->mX = (pBox->mUnknown8 + pBox->mUnknownC) * 0.5f;
    if (index >= 14 && index <= 23) {
        pOut->mY = (pBox->mUnknown0 - ScrmGetBallSpot().mY) * 0.5f + ScrmGetBallSpot().mY;
    } else {
        pOut->mY = (pBox->mUnknown0 + pBox->mUnknown4) * 0.5f;
    }
}

/* Rebuilds the play state's roster list from the flagged players (state id
   not 31 or 32) whose spot lies inside zone box index. For boxes 0-9 the
   box's mUnknown4 edge is first lowered to 3 below p's depth, then raised to
   at least 4 past ScrmGetBallSpot's depth. Returns the new count. */
extern "C" unsigned char DefCoverFindZoneReceivers(PlyrInfo_t *p, unsigned int index)
{
    DefCoverData_t *pState = AssignPlayInfoGetDefCoverData();
    float depth = ScrmGetBallSpot().mY;
    DefCoverZone_t *pBox = &AssignPlayInfoGetDefCoverData()->mUnknown18[index];
    DefCoverZone_t box;
    unsigned char i;
    int team;

    box.mUnknown0 = pBox->mUnknown0;
    box.mUnknown4 = pBox->mUnknown4;
    box.mUnknown8 = pBox->mUnknown8;
    box.mUnknownC = pBox->mUnknownC;
    if (index <= 9) {
        float edge = p->mMotion.mPos.mY - 3.0f;

        if (edge < box.mUnknown4) {
            box.mUnknown4 = edge;
        }
        box.mUnknown4 = box.mUnknown4 < depth + 4.0f ? depth + 4.0f : box.mUnknown4;
    }
    team = ScrmGetOffenseTeam();
    pState->mUnknown1A3 = 0;
    pState->mUnknown1A4 = 0;
    for (i = 0; i < pState->mUnknown198; i++) {
        PlyrInfo_t *pPlayer = PlyrGet(team, pState->mUnknown199[i]);

        if (pPlayer->mpState->mId != 31 && pPlayer->mpState->mId != 32 && pState->mUnknown19C[i] != 0) {
            FieldPoint_t at;

            DefCoverPredictSpot(pPlayer, &at, 5, 1);
            if (at.mX > box.mUnknown8 && at.mX < box.mUnknownC && at.mY > box.mUnknown4 && at.mY < box.mUnknown0) {
                pState->mUnknown1A5[pState->mUnknown1A3] = pState->mUnknown199[i];
                pState->mUnknown1A3++;
            }
        }
    }
    return pState->mUnknown1A3;
}

/* Returns the index-th player of the play state's roster list after sorting
   it by depth (mode 1), and that player's spot through pOut. */
extern "C" PlyrInfo_t *DefCoverGetZoneReceiverByDepth(unsigned int index, FieldPoint_t *pOut)
{
    DefCoverData_t *pState;
    PlyrInfo_t *p;

    if (pOut != 0) {
        pOut->mX = pOut->mY = 0.0f;
    }
    pState = AssignPlayInfoGetDefCoverData();
    if (index < pState->mUnknown1A3) {
        int team = ScrmGetOffenseTeam();

        if (pState->mUnknown1A4 != 1) {
            int swapped;

            pState->mUnknown1A4 = 1;
            do {
                unsigned char i;

                swapped = 0;
                for (i = 0; i < pState->mUnknown1A3 - 1; i++) {
                    PlyrInfo_t *pB;
                    FieldPoint_t a;
                    FieldPoint_t b;

                    p = PlyrGet(team, pState->mUnknown1A5[i]);
                    pB = PlyrGet(team, pState->mUnknown1A5[i + 1]);
                    DefCoverPredictSpot(p, &a, 5, 1);
                    DefCoverPredictSpot(pB, &b, 5, 1);
                    if (a.mY < b.mY) {
                        unsigned char temp = pState->mUnknown1A5[i];

                        pState->mUnknown1A5[i] = pState->mUnknown1A5[i + 1];
                        pState->mUnknown1A5[i + 1] = temp;
                        swapped = 1;
                    }
                }
            } while (swapped == 1);
        }
        p = PlyrGet(team, pState->mUnknown1A5[index]);
        if (pOut != 0) {
            DefCoverPredictSpot(p, pOut, 5, 1);
        }
    } else {
        p = 0;
    }
    return p;
}

extern "C" PlyrInfo_t *DefCoverGetZoneReceiverBySide(unsigned int index, int side, FieldPoint_t *pOut)
{
    DefCoverData_t *pState = AssignPlayInfoGetDefCoverData();
    PlyrInfo_t *p;
    int team;
    int n;

    if (index < pState->mUnknown1A3) {
    team = ScrmGetOffenseTeam();
    if (pState->mUnknown1A4 != 2) {
        int swapped;

        pState->mUnknown1A4 = 2;
        do {
            unsigned char i;

            swapped = 0;
            for (i = 0; i < pState->mUnknown1A3 - 1; i++) {
                PlyrInfo_t *pB;
                FieldPoint_t a;
                FieldPoint_t b;

                p = PlyrGet(team, pState->mUnknown1A5[i]);
                pB = PlyrGet(team, pState->mUnknown1A5[i + 1]);
                DefCoverPredictSpot(p, &a, 5, 1);
                DefCoverPredictSpot(pB, &b, 5, 1);
                if (a.mX > b.mX) {
                    unsigned char temp = pState->mUnknown1A5[i];

                    pState->mUnknown1A5[i] = pState->mUnknown1A5[i + 1];
                    pState->mUnknown1A5[i + 1] = temp;
                    swapped = 1;
                }
            }
        } while (swapped == 1);
    }
    if (DefCoverGetZoneSideline(side) == 1) {
        index = pState->mUnknown1A3 - index - 1;
    }
    p = 0;
    for (n = index; n >= 0 && p == 0; n--) {
        p = PlyrGet(team, pState->mUnknown1A5[n]);
        if (pOut != 0) {
            DefCoverPredictSpot(p, pOut, 5, 1);
        }
        if (p->mpState->mId == 31 || p->mpState->mId == 32) {
            p = 0;
        }
    }
    } else {
        p = 0;
    }
    return p;
}

extern "C" int DefCoverIsZoneReceiver(PlyrInfo_t *p)
{
    DefCoverData_t *pState = AssignPlayInfoGetDefCoverData();
    unsigned char id = p->mIdBytes[1];
    unsigned char i;

    for (i = 0; i < pState->mUnknown1A3; i++) {
        if (id == pState->mUnknown1A5[i]) {
            return 1;
        }
    }
    return 0;
}

extern "C" int DefCoverGetZoneSideline(int index)
{
    DefCoverZone_t *pEntry = &AssignPlayInfoGetDefCoverData()->mUnknown18[index];

    if (pEntry->mUnknown8 != -ScrmGetSidelineX()) {
        return pEntry->mUnknownC == ScrmGetSidelineX();
    }
    return pEntry->mUnknownC == ScrmGetSidelineX() ? 0 : -1;
}

extern "C" int DefCoverIsFacingPlayer(PlyrInfo_t *p, PlyrInfo_t *pOther, int angle)
{
    FieldPoint_t delta;

    Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
    return MathAngleDiff(MathArcTan2(delta.mY, delta.mX), p->mMotion.mFacing) < angle;
}

extern "C" int DefCoverIsBallInView(PlyrInfo_t *p, int angle)
{
    Vec3_t ball;
    FieldPoint_t delta;
    int heading;

    BallGetPosition(BallGetCurrent(), &ball);
    Vec2Sub(&delta, &ball, &p->mMotion.mPos);
    heading = MathArcTan2(delta.mY, delta.mX);
    return MathAngleDiff(heading, p->mMotion.mFacing + PlyrTurnGetAngle(p, 0)) < angle;
}

extern "C" int DefCoverIsPlayingBall(PlyrInfo_t *p)
{
    if (p->mpState->mId == 28 || p->mUnknown16 == 2) {
        return 1;
    }
    return 0;
}

extern "C" float DefCoverGetInterceptTime(Vec3_t *p, Vec2_t *pVelocity,
                              Vec3_t *pOther, float speed)
{
    Vec3_t delta;
    Vec3Sub(&delta, pOther, p);
    float distance = Vec2Magnitude(&delta);
    float velocity = Vec2Magnitude(pVelocity);
    int angle = MathArcTan2(pVelocity->mY, pVelocity->mX);
    angle = angle - MathArcTan2(delta.mY, delta.mX);
    float sine = MathSin(angle);
    int correction = MathArcSin(velocity * sine / speed);
    float closing = speed * MathCos(correction) + velocity * MathCos(angle);
    float time = distance / closing;
    if (time <= 0.0f || !(time <= 5.0f)) {
        time = distance / speed;
    }
    return time;
}

/* Rolls whether p goes for the ball in flight to the current target. In
   state 22, with the target being p's mark (or a mark in state 23), the
   chance is 450 when p faces the ball or the mark qualifies (DefCoverIsPlayingBall),
   otherwise twice the landing time capped at 35 while the ball descends; a
   p not on the target's mark gets 1700 when facing the ball. In states 40
   and 92 the chance is 350 when facing, twice the landing time capped at 35
   while the ball descends, otherwise 2400. The chance is adjusted by
   DefCoverScaleBallChance, CatchUpAdjustDefendBallChance and GameSkillScaleDefendChance and scaled by _DefPred_fEarlyBallChanceScale under
   the AssignEngageSysGetFrames threshold, then rolled against rating 8. With no current
   target it returns 1. */
extern "C" int DefCoverRollPlayBall(PlyrInfo_t *p)
{
    unsigned int chance = 0;
    FieldPoint_t ballSpot = ScrmGetBallSpot();
    int result = 0;
    Ball_t *pBall = BallGetCurrent();
    Vec3_t landing;
    Vec3_t velocity;
    unsigned char state;
    PlyrInfo_t *pTarget;

    BallGetVelocity(pBall, &velocity);
    BallGetLandingPoint(pBall, &landing);
    state = p->mpState->mId;
    pTarget = BallGetCurrentTarget();
    if (pTarget != 0) {
        short rating = p->mRatings[8];

        switch (state) {
        case 22: {
            PlyrInfo_t *pMark = PlyrRefGetPlayer(&p->mUnknown336);
            int facing = DefCoverIsBallInView(p, GameSkillGetVisionAngle(p->mIdBytes[2], 0));

            if (pTarget == pMark || (pMark != 0 && pMark->mpState->mId == 23)) {
                if (facing || DefCoverIsPlayingBall(pMark)) {
                    chance = 450;
                } else if (velocity.mZ < 0.0f) {
                    float time;

                    if (BallGetLandingTime(pBall, &time)) {
                        chance = (unsigned int)(time * 2.0f);
                        if (chance > 35) {
                            chance = 35;
                        }
                    }
                }
            } else if (facing) {
                chance = 1700;
            }
            break;
        }
        case 40:
        case 92:
            if (DefCoverIsBallInView(p, GameSkillGetVisionAngle(p->mIdBytes[2], 1))) {
                chance = 350;
            } else if (velocity.mZ < 0.0f) {
                float time;

                if (BallGetLandingTime(pBall, &time)) {
                    chance = (unsigned int)(time * 2.0f);
                    if (chance > 35) {
                        chance = 35;
                    }
                }
            } else {
                chance = 2400;
            }
            break;
        }
        if (!result && chance != 0) {
            DefCoverScaleBallChance(&chance);
            chance = CatchUpAdjustDefendBallChance(ScrmGetDefenseTeam(), chance);
            GameSkillScaleDefendChance(ScrmGetDefenseTeam(), &chance);
            if (PlyrCtrlGetTeamPad(ScrmGetOffenseTeam()) != 0xFF && (float)AssignEngageSysGetFrames() < _DefPred_fEarlyEngageFrames) {
                chance = (unsigned int)(chance * _DefPred_fEarlyBallChanceScale);
            }
            if (SyncRandGetRange(0, chance) < rating) {
                result = 1;
            }
        }
    } else {
        result = 1;
    }
    return result;
}

/* Scales *pValue down once BallGetLandingPoint gives the ball's spot: to 85% when
   PlayTrackMatchesGainFlags accepts that spot, then by a quarter of twice the
   PlayTrackGetPlayIdRate factor (capped at 1). */
extern "C" void DefCoverScaleBallChance(unsigned int *pValue)
{
    float scale = 0.25f;
    Ball_t *pBall;
    Vec3_t spot;

    pBall = BallGetCurrent();
    if (pBall != 0 && BallGetLandingPoint(pBall, &spot) != 0) {
        float factor;
        float value;

        if (PlayTrackMatchesGainFlags((FieldPoint_t *)&spot) != 0) {
            *pValue = *pValue * 85 / 100;
        }
        factor = PlayTrackGetPlayIdRate() * 2.0f;
        if (factor > 1.0f) {
            factor = 1.0f;
        }
        value = *pValue;
        *pValue = (unsigned int)(value - value * factor * scale);
    }
}

extern "C" int DefCoverGetLinebackerSet(void)
{
    int team = ScrmGetDefenseTeam();
    int result = 0;
    unsigned char count = 0;
    int found = 0;
    unsigned int total = ScrmGetTeamPlayerCount(team);
    unsigned char i;

    for (i = 0; i < total; i++) {
        unsigned int value = PlyrGet(team, i)->mUnknown2914;
        switch (value) {
        case 16:
        case 17:
        case 18:
            count++;
            break;
        }
        if (value > 20) {
            found = 1;
            break;
        }
    }
    if (found == 0) {
        if (count == 5) {
            result = 1;
        } else if (count == 6) {
            result = 2;
        } else if (count == 7) {
            result = 3;
        }
    }
    return result;
}

extern "C" int DefCoverIsLinebackerMatchup(void)
{
    return 0;
}

extern "C" int DefCoverIsAlignHeld(void)
{
    return AssignPlayInfoGetDefCoverData()->mUnknown10;
}

extern "C" int DefCoverFindSwitchReceiver(PlyrInfo_t *p, PlyrInfo_t **ppOut)
{
    unsigned int i;
    PlyrInfo_t *pOther;
    int index;
    int id;

    if (p != 0 && PlyrStateQueueFind(0, p->mpState, 22, 0xFFFF) != 0xFFFF && !ScrmTestPlayFlag(0)
        && BallStateGet(BallGetCurrent(), 0) == 1) {
        for (i = 0; i < PlyrMgrGetPerTeam(); i++) {
            pOther = PlyrGet(ScrmGetOffenseTeam(), i);
            if (pOther == 0) {
                continue;
            }
            if (pOther->mUnknown2914 != 1 && pOther->mUnknown2914 != 2 && pOther->mUnknown2914 != 4) {
                continue;
            }
            id = pOther->mpState->mId;
            if (id == 31 || id == 33 || id == 11 || id == 32) {
                continue;
            }
            if (PlyrStateQueueFind(0, pOther->mpState, 21, 0xFFFF) == 0xFFFF) {
                continue;
            }
            if (AssignFindNearestCoverDefender(pOther)) {
                continue;
            }
            index = PlyrStateQueueFind(0, p->mpState, 22, 0xFFFF);
            if (AssignGetReceiverSlot(pOther) == p->mpState[index].mUnknown1 && DefCoverShouldSwitchMark(p, pOther)) {
                if (ppOut) {
                    *ppOut = pOther;
                }
                return 1;
            }
        }
    }
    return 0;
}

/* p's spot projected ahead. In state 20 the step length is
   PlayerCutGetRunSpeed(p, scale) * distance: with predict set the angle comes from
   PlayerCutGetRunHeading and the move kind picks the scale; without it distance is
   forced to 30 and the move kind picks a fixed angle (or p's motion
   +32 heading). In other states the step follows that heading with a
   length from rating 4, gPlyrMoveMinSpeedFrac and gPlyrMoveFwdSpeed, times distance. */
extern "C" void DefCoverPredictSpot(PlyrInfo_t *p, FieldPoint_t *pOut, unsigned int distance, int predict)
{
    if (p != 0) {
        if (pOut != 0) {
            int angle;
            float length;
            Vec2_t step;

            pOut->mX = p->mMotion.mPos.mX;
            pOut->mY = p->mMotion.mPos.mY;
            if (p->mpState->mId == 20) {
                float scale;

                if (predict != 0) {
                    angle = PlayerCutGetRunHeading(p);
                    switch (p->mpState->mUnknown2) {
                    case 8:
                    case 9:
                        scale = 0.5f;
                        break;
                    case 5:
                    case 11:
                        scale = 0.25f;
                        break;
                    case 1:
                    case 2:
                    case 3:
                    case 4:
                    case 6:
                    case 7:
                    case 10:
                    default:
                        scale = 1.0f;
                        break;
                    }
                } else {
                    distance = 30;
                    switch (p->mpState->mUnknown2) {
                    case 8:
                    case 9:
                        angle = 0xE00000;
                        scale = 1.0f;
                        if (p->mpState->mUnknown1 == 2) {
                            angle = 0xA00000;
                        }
                        break;
                    case 1:
                    case 2:
                    case 3:
                    case 4:
                    case 5:
                    case 7:
                    case 11:
                        angle = 0x400000;
                        scale = 1.0f;
                        break;
                    case 6:
                        angle = 0xC00000;
                        scale = 1.0f;
                        break;
                    default:
                        angle = p->mMotion.mUnknown32;
                        scale = 1.0f;
                        break;
                    }
                }
                length = PlayerCutGetRunSpeed(p, scale) * (float)distance;
            } else {
                float base = gPlyrMoveMinSpeedFrac;

                angle = p->mMotion.mUnknown32;
                length = gPlyrMoveFwdSpeed * ((1.0f - base) * (p->mRatings[4] / 255.0f) + base) * (float)distance;
            }
            Vec2FromAngle(&step, angle, length);
            Vec2Add(pOut, pOut, &step);
        }
    } else if (pOut != 0) {
        pOut->mX = pOut->mY = 0.0f;
    }
}

/* Release-build assert: the check is passed to an empty inline function and compiles to nothing. */
static inline void _DefPredAssert(int)
{
}

#define DEFPRED_ASSERT(e) _DefPredAssert(e)

/* Rolls whether p reacts to a loose ball (ball state 4 with play bit 24, 11
   or 12) within _DefPred_fLooseBallRange of it: a p on the ScrmGetDefenseTeam() side rolls
   rating 8 against _DefPred_fLooseBallDefChance and sends message 24; otherwise p rolls
   rating 3 against a distance-weighted chance and sends message 23 with
   the ball index. Returns whether a message was sent. */

extern "C" int DefCoverTryPlayLandingBall(PlyrInfo_t *p)
{
    int sent = 0;
    Ball_t *pBall = BallGetCurrent();

    if ((unsigned short)BallStateGet(pBall, 0) == 4 && (ScrmTestPlayFlag(24) || ScrmTestPlayFlag(11) || ScrmTestPlayFlag(12))) {
        Vec3_t spot;
        float distance;

        BallGetLandingPoint(pBall, &spot);
        distance = Vec2Distance(&spot, &p->mMotion.mPos);
        if (distance < _DefPred_fLooseBallRange) {
            PlyrStateMsg_t message;

            if (p->mIdBytes[2] == ScrmGetDefenseTeam()) {
                short rating = p->mRatings[8];

                // FAKEMATCH: compiled-out assert that the reaction chance is at most 1; its 1.0f enters the pool before 255.0f
                DEFPRED_ASSERT(_DefPred_fLooseBallDefChance <= 1.0f);
                if (SyncRandGetRange(0, (unsigned int)(_DefPred_fLooseBallDefChance * 255.0f)) < rating) {
                    memset(&message, 0, sizeof(message));
                    sent = 1;
                    message.mId = 24;
                    message.mUnknown1[0] = 0;
                    PlyrStateQueueSet(0, p->mpState, &message, p);
                }
            } else {
                short rating = p->mRatings[3];
                float chance = ((1.0f - (_DefPred_fLooseBallRange - distance) / _DefPred_fLooseBallRange) * _DefPred_fLooseBallOffWeight + 1.0f) * 255.0f;

                if (SyncRandGetRange(0, (unsigned int)chance) < rating) {
                    memset(&message, 0, sizeof(message));
                    sent = 1;
                    message.mId = 23;
                    message.mUnknown1[0] = BallGetIndex(pBall);
                    PlyrStateQueueSet(0, p->mpState, &message, p);
                }
            }
        }
    }
    return sent;
}

extern "C" int DefCoverRollAnticipate(PlyrInfo_t *p, PlyrInfo_t *pOther)
{
    int result = 0;
    short *pRatings = pOther->mRatings;
    int value = p->mRatings[8] - (pRatings[0] / 8 + pRatings[3] / 8);

    value = value < _DefPred_iReactMinChance ? _DefPred_iReactMinChance : (value > _DefPred_iReactMaxChance ? _DefPred_iReactMaxChance : value);
    if (SyncRandGetRange(0, _DefPred_iReactRollRange) < value) {
        result = 1;
    }
    return result;
}

extern "C" int DefCoverIsMatchupMan(PlyrInfo_t *p)
{
    int result = 0;
    PlayBookFormation_t *pObject = PlayBookGetFormation(p->mIdBytes[2]);

    if (p->mIdBytes[2] == ScrmGetDefenseTeam()) {
        PlyrStateMsg_t *pRecord = HotRtGetPlayerMessages(p);

        if (pRecord == 0) {
            if (pObject->mUnknown8.mUnknownF == 0) {
                pRecord = (PlyrStateMsg_t *)PlayAlignGetRoute(PlayBookGetPlay(p->mIdBytes[2]), p->mId >> 8 & 0xFF, p->mId >> 16 & 0xFF);
            } else {
                unsigned char index = PlaySetGetEntry(pObject, p->mIdBytes[1], 0)->mUnknownB;

                pRecord = (PlyrStateMsg_t *)PlayAlignGetRoute(PlayBookGetPlay(p->mIdBytes[2]), p->mIdBytes[2], index);
            }
        }
        if ((pRecord->mId & ~0x80) == 22 && (pRecord->mUnknown1[1] & 8)) {
            result = 1;
        }
    }
    return result;
}

ModuleDependency *DefPred::GetDependencies()
{
    return (ModuleDependency *)&_DefPred_aDependencies;
}

ModuleDependency *DefPred::GetLinks()
{
    return 0;
}

const char *DefPred::GetName()
{
    return "DefPred";
}

int DefPred::Init()
{
    DefPredState *pState = new (0) DefPredState;

    mpState.mp = pState;
    pState->mUnknown0 = 0;
    pState->mUnknown4 = 0;
    return 1;
}

int DefPred::Shutdown()
{
    delete mpState.mp;
    mpState.mp = 0;
    return 1;
}

extern "C" void DefPredSetResult(unsigned int value)
{
    gDefPred.mpState.mp->mUnknown0 = value;
}

extern "C" unsigned int DefPredGetResult(void)
{
    return gDefPred.mpState.mp->mUnknown0;
}

extern "C" void DefPredSetGuess(unsigned int value)
{
    gDefPred.mpState.mp->mUnknown4 = value;
}

extern "C" unsigned int DefPredGetGuess(void)
{
    return gDefPred.mpState.mp->mUnknown4;
}

/* Scores the play prediction stored by DefPredSetGuess (1 run, 2
   pass, 3 trick) into the value DefPredSetResult stores, printing the result
   while _DefPred_bShowAlerts is set. */
extern "C" void DefPredScoreGuess(void)
{
    switch (DefPredGetGuess()) {
    case 0:
        DefPredSetResult(0);
        break;
    case 1:
        if (AssignIsPlayType11To18() && !AssignGetPlayFlag16()) {
            DefPredSetResult(1);
            if (_DefPred_bShowAlerts) {
                HudShowAlert("Correctly Predicted Run");
            }
        } else {
            DefPredSetResult(2);
            if (_DefPred_bShowAlerts) {
                HudShowAlert("Incorrectly Predicted Run");
            }
        }
        break;
    case 2:
        if (AssignPlayHasSlots() && !AssignGetPlayFlag16()) {
            DefPredSetResult(4);
            if (_DefPred_bShowAlerts) {
                HudShowAlert("Correctly Predicted Pass");
            }
        } else {
            DefPredSetResult(5);
            if (_DefPred_bShowAlerts) {
                HudShowAlert("Incorrectly Predicted Pass");
            }
        }
        break;
    case 3:
        if (AssignGetPlayFlag16()) {
            DefPredSetResult(4);
            if (_DefPred_bShowAlerts) {
                HudShowAlert("Correctly Predicted Trick");
            }
        } else {
            DefPredSetResult(5);
            if (_DefPred_bShowAlerts) {
                HudShowAlert("Incorrectly Predicted Trick");
            }
        }
        break;
    }
}

/* Per-kind rating multipliers of DefPredGetRatingScale, ten per table. */
static const float _DefPred_afRatingScale1[10] = {1.0f, 1.0f, 1.0f, 1.0f, 1.05f, 1.5f, 1.0f, 1.0f, 1.0f, 2.0f};
static const float _DefPred_afRatingScale2[10] = {1.0f, 1.0f, 1.0f, 1.0f, 0.95f, 0.85f, 1.0f, 1.0f, 0.5f, 0.5f};
static const float _DefPred_afRatingScale4[10] = {1.0f, 1.0f, 1.0f, 1.0f, 1.05f, 1.25f, 1.0f, 1.0f, 1.75f, 2.0f};
static const float _DefPred_afRatingScale5[10] = {1.0f, 1.0f, 1.0f, 1.0f, 0.95f, 0.85f, 1.0f, 1.0f, 0.5f, 0.5f};
static const float _DefPred_afRatingScale6[10] = {1.0f, 1.0f, 1.0f, 1.0f, 1.05f, 1.5f, 1.0f, 1.0f, 1.5f, 1.5f};
static const float _DefPred_afRatingScale7[10] = {1.0f, 1.0f, 1.0f, 1.0f, 0.95f, 0.85f, 1.0f, 1.0f, 0.75f, 0.75f};

extern "C" float DefPredGetRatingScale(int team,int unused,int index)
{
    float result=1.0f;
    unsigned int kind=DefPredGetResult();
    if(team==ScrmGetDefenseTeam()) {
        switch(kind) {
        case 0:result=1.0f;break;
        case 1:result=_DefPred_afRatingScale1[index];break;
        case 2:result=_DefPred_afRatingScale2[index];break;
        case 3:result=1.0f;break;
        case 4:result=_DefPred_afRatingScale4[index];break;
        case 5:result=_DefPred_afRatingScale5[index];break;
        case 6:result=_DefPred_afRatingScale6[index];break;
        case 7:result=_DefPred_afRatingScale7[index];break;
        }
    }
    return result;
}

extern "C" void DefPredPostAudio(void)
{
    switch (DefPredGetResult()) {
    case 0:
        break;
    case 1:
    case 4:
    case 6:
        AudmonEventPost(25, 0);
        break;
    case 2:
    case 5:
    case 7:
        AudmonEventPost(26, 0);
        break;
    }
}

extern "C" void DefPredApplyQbRunMod(void)
{
    if(DefPredGetGuess()==1) {
        DefPredSetResult(3);
        if(_DefPred_bShowAlerts)HudShowAlert("QB LOS Run Modif.");
    }
}

extern "C" void DefPredRefreshRatings(void)
{
    for (int team = 0; team <= 1; team++) {
        int count = ScrmGetTeamPlayerCount((unsigned char)team);
        for (int i = 0; i < count; i++) {
            PlyrInfo_t *p = PlyrGet((unsigned char)team, (unsigned short)i);
            PlyrRestoreRatings((PlyrRatings_t *)p->mRatings,
                         (const PlyrRatings_t *)p->mUnknown3020);
            PlyrAdjustRatings(p->mRatings, (unsigned char)team, (unsigned char)i, &p->mUnknown2900);
        }
        GamebreakerBoostRatings((unsigned char)team);
    }
}
