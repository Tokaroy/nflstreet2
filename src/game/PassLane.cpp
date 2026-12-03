// PassLane.cpp: rates receivers and solves the pass target for the passer.


// FAKEMATCH: release form of an assert macro whose empty inline keeps its float literals in the pool.
static inline void _PassLaneAssertRange(float, float, float)
{
}

#define PASSLANE_ASSERT_RANGE(v, lo, hi) _PassLaneAssertRange(v, lo, hi)

extern "C" int PassLaneRateReceiver(PlyrInfo_t *p, int kind, unsigned char *pLevel)
{
    unsigned char level = 0;
    int result = 0;
    PlyrInfo_t *pCarrier = BallGetCurrentHolder();

    if (pCarrier != 0 && pCarrier->mIdBytes[2] == p->mIdBytes[2]) {
        FieldPoint_t field;

        field = ScrmGetBallSpot();

        if (!(p->mFlags & 0x800) && pCarrier->mpState->mId != 52) {
            FieldPoint_t delta;
            int targetAngle;
            int carrierAngle;
            float distance;
            int angle;

            Vec2Sub(&delta, &p->mMotion.mPos, &pCarrier->mMotion.mPos);
            distance = Vec2Magnitude(&delta);
            angle = MathArcTan2(delta.mY, delta.mX);
            if (distance > 5.0f) {
                FieldPoint_t target;
                FieldPoint_t lead;
                float speed;
                int heading;
                FieldPoint_t aim;
                float targetDistance;
                int other;
                float carrierDistance;
                float rating;
                int count;
                int i;

                PassLaneSolveTarget(&target, pCarrier, p, kind, &lead, &speed, &heading, &aim);
                if ((ScrmGetDown() == 4 && target.mY < ScrmGetLineToGain())
                    || (target.mY - field.mY < 3.0f && target.mX < field.mX + 6.0f && target.mX > field.mX - 6.0f)) {
                    return 2;
                }
                if (!(pCarrier->mFlags & 0x4000)) {
                    FieldPoint_t offset;
                    float spread = pCarrier->mRatings[6] * 0.003921569f;
                    float accuracy = spread;

                    // FAKEMATCH: compiled-out range assert on the rating fraction; its 0.0f enters the pool before 1.0f
                    PASSLANE_ASSERT_RANGE(accuracy, 0.0f, 1.0f);
                    // FAKEMATCH: dead store (spread is overwritten below); it ends the copy's equivalence so the
                    // subtraction reads the accuracy copy as in the target
                    if (accuracy != 0.0f) {
                        spread = 0.0f;
                    }
                    spread = (1.0f - accuracy) * 20.0f;
                    if (spread != 0.0f) {
                        spread *= SyncRandGetFloat(0);
                    }
                    Vec2FromAngle(&offset, SyncRandGetRange(0, 0x1000000), spread);
                    Vec2Add(&target, &offset, &target);
                }
                Vec2Sub(&delta, &target, &p->mMotion.mPos);
                targetAngle = MathArcTan2(delta.mY, delta.mX);
                targetDistance = Vec2Magnitude(&delta);
                other = ScrmGetDefenseTeam();
                Vec2Sub(&delta, &target, &pCarrier->mMotion.mPos);
                carrierAngle = MathArcTan2(delta.mY, delta.mX);
                carrierDistance = Vec2Magnitude(&delta);
                if (p->mIdBytes[3] == 1) {
                    rating = p->mRatings[4] * 0.003921569f;
                } else {
                    rating = 0.75000006f;
                }
                count = ScrmGetTeamPlayerCount((unsigned char)other);
                for (i = 0; i < count; i++) {
                    unsigned char previous = level;
                    PlyrInfo_t *pDefender = PlyrGet((unsigned char)other, i);
                    float defenderRating;
                    int state;
                    float defenderDistance;

                    if (pDefender->mIdBytes[3] == 1) {
                        defenderRating = pDefender->mRatings[4] * 0.003921569f;
                    } else {
                        defenderRating = 0.75000006f;
                    }
                    state = pDefender->mpState->mId;
                    Vec2Sub(&delta, &p->mMotion.mPos, &pDefender->mMotion.mPos);
                    defenderDistance = Vec2Magnitude(&delta);
                    MathArcTan2(delta.mY, delta.mX);
                    if (state == 22 || state == 40 || state == 92 || state == 85) {
                        float laneDistance;
                        int laneAngle;
                        int defenderAngle;
                        float defenderGap;
                        int leadAngle;
                        float ratio;

                        Vec2Sub(&delta, &target, &pDefender->mMotion.mPos);
                        laneDistance = Vec2Magnitude(&delta);
                        laneAngle = MathArcTan2(delta.mY, delta.mX);
                        Vec2Sub(&delta, &pDefender->mMotion.mPos, &pCarrier->mMotion.mPos);
                        defenderAngle = MathArcTan2(delta.mY, delta.mX);
                        defenderGap = Vec2Magnitude(&delta);
                        Vec2Scale(&delta, &pDefender->mMotion.mUnknown40, 0.0f);
                        Vec2Add(&delta, &delta, &pDefender->mMotion.mPos);
                        Vec2Sub(&delta, &delta, &pCarrier->mMotion.mPos);
                        leadAngle = MathArcTan2(delta.mY, delta.mX);
                        Vec2Magnitude(&delta);
                        if (result != 2) {
                            ratio = laneDistance / carrierDistance;
                            if (laneDistance < targetDistance) {
                                if (rating < defenderRating
                                    || rating / defenderRating < targetDistance / laneDistance) {
                                    if (MathAngleDiff(angle, defenderAngle) <= 0x105B04 && distance < defenderGap) {
                                        level++;
                                    } else if (DefCoverIsBallInView(pDefender, GameSkillGetVisionAngle(pDefender->mIdBytes[2], 0))) {
                                        result = 2;
                                    }
                                }
                            } else if (defenderRating > rating
                                       && defenderRating / rating > laneDistance / targetDistance) {
                                if (MathAngleDiff(laneAngle, targetAngle) <= 0x155554 && carrierDistance > distance) {
                                    level++;
                                } else if (DefCoverIsBallInView(pDefender, GameSkillGetVisionAngle(pDefender->mIdBytes[2], 0))) {
                                    result = 2;
                                }
                            }
                            if (result != 2 && defenderGap < carrierDistance) {
                                // FAKEMATCH: one variable, zeroed first, carries the lane height and then the
                                // distance; set twice in the loop, its 0.0f load stays before the call as in the target
                                float distSqr = 0.0f;
                                int diff = MathAngleDiff(carrierAngle, leadAngle);
                                Vec3_t lane;

                                lane.mX = target.mX;
                                lane.mY = target.mY;
                                lane.mZ = distSqr;
                                distSqr = Vec3DistanceSqrToSegment(&pCarrier->mMotion.mPos, &lane, &pDefender->mMotion.mPos);
                                if (distSqr < 5.0f) {
                                    if (diff <= 0xAAAA9) {
                                        if (kind > 5
                                            || DefCoverIsBallInView(pDefender, GameSkillGetVisionAngle(pDefender->mIdBytes[2], 0))) {
                                            result = 2;
                                        } else {
                                            level += 2;
                                        }
                                    } else if (diff <= 0x11C71B) {
                                        if (kind > 5) {
                                            level += 2;
                                        } else if (DefCoverIsBallInView(pDefender, GameSkillGetVisionAngle(pDefender->mIdBytes[2], 0))) {
                                            level += 1;
                                        }
                                    }
                                }
                            }
                            if (result != 2) {
                                if (ratio < defenderRating * 0.1f) {
                                    if (DefCoverIsBallInView(pDefender, GameSkillGetVisionAngle(pDefender->mIdBytes[2], 0))) {
                                        level += 3;
                                    } else {
                                        level += 1;
                                    }
                                } else if (ratio < defenderRating * 0.35f) {
                                    if (DefCoverIsBallInView(pDefender, GameSkillGetVisionAngle(pDefender->mIdBytes[2], 0))) {
                                        level += 2;
                                    } else {
                                        level += 1;
                                    }
                                } else if (ratio < defenderRating * 0.7f) {
                                    if (DefCoverIsBallInView(pDefender, GameSkillGetVisionAngle(pDefender->mIdBytes[2], 0))) {
                                        level += 1;
                                    }
                                }
                            }
                            if (defenderDistance < 1.5f
                                && (p->mMotion.mUnknown28 <= gPlyrMoveFwdSpeed * 0.14f || defenderDistance < 1.0f)) {
                                result = 2;
                            }
                        }
                        if (result != 2 && previous < level) {
                            if (pDefender->mRatings[8] > 200) {
                                level++;
                            } else if (pDefender->mRatings[8] <= 126 && level != 0) {
                                level--;
                            }
                        }
                    } else if (state != 10 && pDefender->mUnknown8 != 255 && pDefender->mUnknown1032 != 4
                               && pDefender->mUnknown1032 != 6 && pDefender->mUnknown1032 != 5
                               && pDefender->mpState->mId != 32 && pDefender->mpState->mId != 11
                               && pDefender->mpState->mId != 17 && defenderDistance < 5.0f) {
                        level += 2;
                    }
                    if (result == 2) {
                        break;
                    }
                }
            } else {
                result = 2;
            }
        } else {
            result = 2;
        }
        if (result != 2) {
            if (level > 3) {
                result = 2;
            } else if (level != 0) {
                result = 1;
            }
        } else {
            level = 0;
        }
    } else {
        result = 2;
    }
    *pLevel = level;
    return result;
}

extern "C" int PlyrGetZoneIndex(PlyrInfo_t *p)
{
    PlyrStateQueueEntry_t *pState = p->mpState;
    signed char result = 0;

    switch (pState->mId) {
    case 40:
        result = pState->mUnknown1;
        break;
    case 92:
        result = pState->mUnknown1;
        break;
    }
    return result;
}

extern "C" void PassLaneUpdateReceivers(void)
{
    DefCoverData_t *pState = AssignPlayInfoGetDefCoverData();

    if (ScrmIsNotReplay() == 0) {
        PlyrInfo_t *pCarrier = BallGetCurrentHolder();
        unsigned char start = pState->mUnknown1C4;
        unsigned char i = start;
        unsigned char found;
        unsigned char level;

        pState->mUnknown1C1[i] = PlayBookGetReceiver(ScrmGetOffenseTeam(), i, &found);
        while (pState->mUnknown1C1[i] == 255 || found == 0) {
            i = (i + 1) % 3;
            if (i == start) {
                return;
            }
            pState->mUnknown1C1[i] = PlayBookGetReceiver(ScrmGetOffenseTeam(), i, &found);
        }
        if (pCarrier != 0 && (pCarrier->mpState->mId == 18 || pCarrier->mpState->mId == 15)) {
            PlyrInfo_t *p = PlyrGet(ScrmGetOffenseTeam(), pState->mUnknown1C1[i]);
            int value;

            pState->mUnknown1B8[i] = PassLaneRateReceiver(p, 5, &level);
            pState->mUnknown1BB[i] = level;
            pState->mUnknown1BE[i] = 5;
            value = PassLaneRateReceiver(p, 12, &level);
            if (value < pState->mUnknown1B8[i] ||
                (value == pState->mUnknown1B8[i] && level <= pState->mUnknown1BB[i])) {
                pState->mUnknown1B8[i] = value;
                pState->mUnknown1BB[i] = level;
                pState->mUnknown1BE[i] = 12;
            }
            value = PassLaneRateReceiver(p, 20, &level);
            if (value < pState->mUnknown1B8[i] ||
                (value == pState->mUnknown1B8[i] && level <= pState->mUnknown1BB[i])) {
                pState->mUnknown1B8[i] = value;
                pState->mUnknown1BB[i] = level;
                pState->mUnknown1BE[i] = 20;
            }
        }
        pState->mUnknown1C4 = (i + 1) % 3;
    }
}

extern "C" unsigned char PassLaneGetReceiverRating(PlyrStateQueueEntry_t *pState, unsigned char *pA, unsigned char *pB)
{
    unsigned char result = 2;
    DefCoverData_t *pBlock = AssignPlayInfoGetDefCoverData();
    unsigned char i;
    int id = pState->mUnknown1;

    for (i = 0; i <= 2; i++) {
        if (pBlock->mUnknown1C1[i] == id) {
            break;
        }
    }
    if (i != 3 && ScrmIsNotReplay() == 0) {
        unsigned char state[4];

        PlayBookGetReceiver(ScrmGetOffenseTeam(), i, state);
        if (id != 255 && state[0] != 0) {
            result = pBlock->mUnknown1B8[i];
            *pA = pBlock->mUnknown1BB[i];
            *pB = pBlock->mUnknown1BE[i];
        }
    }
    return result;
}

extern "C" float PassLaneSolveTarget(FieldPoint_t *pOut, PlyrInfo_t *pPasser, PlyrInfo_t *pReceiver, int ticks,
                             FieldPoint_t *pLead, float *pSpeed, int *pAngle, FieldPoint_t *pAim)
{
    float ratio = 1.0f;
    Vec3_t landing;
    PlyrSlot_t passer;
    PlyrSlot_t receiver;
    short passTicks = ticks;

    passer = *(PlyrSlot_t *)pPasser;
    receiver = *(PlyrSlot_t *)pReceiver;
    FieldPoint_t step;
    FieldPoint_t point;
    FieldPoint_t delta;
    FieldPoint_t dir;
    FieldPoint_t back;
    FieldPoint_t span;
    int heading;
    float speed;
    float flight;
    float distance;
    int remaining = 20;
    unsigned char i = 0;

    do {
        PlyrStateQueueEntry_t *pState = &pReceiver->mpState[i];
        PlyrStateQueueEntry_t *pNext = &pReceiver->mpState[i + 1];

        switch (pState->mId) {
        case 3:
        case 19: {
            int penalty;
            int frames;
            float length;

            if (i == 0) {
                FieldPoint_t *pTarget = (FieldPoint_t *)&pReceiver->mUnknown336Words[0];

                step.mX = pTarget->mX - receiver.mObject.mMotion.mPos.mX;
                step.mY = pTarget->mY - receiver.mObject.mMotion.mPos.mY;
                point.mX = pTarget->mX;
                point.mY = pTarget->mY;
                heading = (pState->mUnknown2 << 17) & 0xFFFFFF;
            } else {
                int angle = (pState->mUnknown2 << 17) & 0xFFFFFF;

                Vec2FromAngle(&step, angle, (unsigned int)pState->mUnknown1 * 0.125f);
                heading = angle;
                point.mX = receiver.mObject.mMotion.mPos.mX + step.mX;
                point.mY = receiver.mObject.mMotion.mPos.mY + step.mY;
            }
            penalty = 0;
            {
                int turn = MathAngleDiff(heading, receiver.mObject.mMotion.mUnknown32);

                if (turn > 0x1F49F4) {
                    turn -= 0x1F49F4;
                    penalty = (int)((float)turn * (25.0f / (float)MathAngleDiff(0x1F49F4, 0x800000)));
                }
            }
            Vec2Sub(&delta, &point, &receiver.mObject.mMotion.mPos);
            length = Vec2Magnitude(&delta);
            speed = PlyrMoveGetRatedSpeed(pReceiver, 1.0f, 1.0f);
            Vec2FromAngle(&dir, heading, speed);
            frames = (int)(length / speed);
            remaining -= penalty;
            if (remaining < 0) {
                remaining = 0;
            }
            receiver.mObject.mMotion.mUnknown32 = heading;
            receiver.mObject.mMotion.mUnknown28 = speed;
            receiver.mObject.mMotion.mUnknown40 = dir.mX;
            receiver.mObject.mMotion.mUnknown44 = dir.mY;
            if (frames >= remaining) {
                receiver.mObject.mMotion.mPos.mX += dir.mX * remaining;
                receiver.mObject.mMotion.mPos.mY += dir.mY * remaining;
            } else {
                receiver.mObject.mMotion.mPos.mX = point.mX;
                receiver.mObject.mMotion.mPos.mY = point.mY;
            }
            remaining -= frames;
            break;
        }
        case 20: {
            unsigned char kind = receiver.mObject.mpState[i].mUnknown1;
            int cut = receiver.mObject.mpState[i].mUnknown2;
            int length;

            // FAKEMATCH: the no-op narrowing of cut in each arm (the field is already unsigned char) keeps the target's per-arm clrlwi zero-extends
            if (i == 0) {
                cut = (unsigned char)cut;
                PlayerCutGetAnimTime(pReceiver);
                length = PlayerCutGetTimeLeft(pReceiver);
            } else {
                unsigned char id = cut;
                length = PlayerCutGetAnimLength(id);
                cut = id;
            }
            if (remaining < length) {
                ratio = 1.0f;
            } else {
                ratio = (float)length / (float)PlayerCutGetAnimLength(cut);
            }
            PlayerCutGetAnimOffset(cut, kind, receiver.mObject.mMotion.mUnknown32, &step);
            step.mX *= ratio;
            step.mY *= ratio;
            heading = (pNext->mUnknown2 << 17) & 0xFFFFFF;
            speed = PlyrMoveGetRatedSpeed(pReceiver, 1.0f, 1.0f);
            Vec2FromAngle(&dir, heading, speed);
            receiver.mObject.mMotion.mPos.mX += step.mX;
            receiver.mObject.mMotion.mPos.mY += step.mY;
            receiver.mObject.mMotion.mUnknown40 = dir.mX;
            receiver.mObject.mMotion.mUnknown32 = heading;
            receiver.mObject.mMotion.mUnknown28 = speed;
            receiver.mObject.mMotion.mUnknown44 = dir.mY;
            if (remaining < length) {
                Vec2FromAngle(&back, heading, (float)(length - remaining) * speed * 0.95f);
                Vec2Sub(&receiver.mObject.mMotion.mPos, &receiver.mObject.mMotion.mPos, &back);
            }
            remaining -= length;
            break;
        }
        case 21: {
            GetOpenGetRunOnPoint(&receiver.mObject, &step);
            speed = PlyrMoveGetRatedSpeed(pReceiver, 1.0f, 1.0f);
            Vec2Sub(&step, &step, &receiver.mObject.mMotion.mPos);
            heading = MathArcTan2(step.mY, step.mX);
            Vec2FromAngle(&dir, heading, speed);
            receiver.mObject.mMotion.mUnknown40 = dir.mX;
            receiver.mObject.mMotion.mUnknown32 = heading;
            receiver.mObject.mMotion.mUnknown28 = speed;
            receiver.mObject.mMotion.mUnknown44 = dir.mY;
            receiver.mObject.mMotion.mPos.mX += dir.mX * remaining;
            receiver.mObject.mMotion.mPos.mY += dir.mY * remaining;
            remaining = 0;
            break;
        }
        // FAKEMATCH: separate identical bodies for 13, 51 and 52 give the target's case-compare tree; a shared label folds them into default
        case 13:
            remaining = 0;
            break;
        case 51:
            remaining = 0;
            break;
        case 52:
            remaining = 0;
            break;
        default:
            remaining = 0;
            break;
        }
        i++;
    } while (remaining > 0);
    if (pLead != 0) {
        pLead->mX = receiver.mObject.mMotion.mPos.mX;
        pLead->mY = receiver.mObject.mMotion.mPos.mY;
    }
    if (pSpeed != 0) {
        *pSpeed = receiver.mObject.mMotion.mUnknown28;
    }
    if (pAngle != 0) {
        *pAngle = receiver.mObject.mMotion.mUnknown32;
    }
    if (pAim != 0) {
        pAim->mX = receiver.mObject.mMotion.mUnknown40;
        pAim->mY = receiver.mObject.mMotion.mUnknown44;
    }
    flight = AssignGetPassSpeed(&passer.mObject, &receiver.mObject, 0.9f, &passTicks);
    speed = receiver.mObject.mMotion.mUnknown28;
    AssignPassGetCatchPoint(BallGetCurrent(), receiver.mObject.mMotion.mPos, *(Vec3_t *)&receiver.mObject.mMotion.mUnknown40,
                speed, receiver.mObject.mMotion.mUnknown32, flight, &landing, &receiver.mObject);
    Vec2Sub(&span, &pReceiver->mMotion.mPos, &pPasser->mMotion.mPos);
    distance = Vec2Magnitude(&span);
    pOut->mX = landing.mX;
    pOut->mY = landing.mY;
    pOut->mX = pOut->mX > ScrmGetSidelineX() ? ScrmGetSidelineX() : pOut->mX;
    pOut->mX = pOut->mX < -ScrmGetSidelineX() ? -ScrmGetSidelineX() : pOut->mX;
    pOut->mY = pOut->mY > ScrmGetEndLineY() ? ScrmGetEndLineY() : pOut->mY;
    return distance;
}

extern "C" void PassLaneResetReceivers(void)
{
    DefCoverData_t *pBlock = AssignPlayInfoGetDefCoverData();
    unsigned char i;

    pBlock->mUnknown1C4 = 0;
    for (i = 0; i <= 2; i++) {
        pBlock->mUnknown1B8[i] = 2;
        pBlock->mUnknown1BB[i] = 0;
        pBlock->mUnknown1BE[i] = 20;
        pBlock->mUnknown1C1[i] = 255;
    }
}
