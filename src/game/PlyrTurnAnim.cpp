// PlyrTurnAnim.cpp: turn animations: choosing the foot and step and starting the
// turn in place or to a target.


extern "C" int PlyrTurnAnimGetFoot(AnimFileStateAnimInfo_t *p, int swap)
{
    int value;

    if (_PlyrTurnAnim_iState == 143) {
        value = p->mValue;
    } else {
        value = p->mUnknown6;
    }
    if (swap != 0) {
        if (value == 1) {
            value = 2;
        } else if (value == 2) {
            value = 1;
        }
    }
    return value;
}

extern "C" int PlyrTurnAnimGetPlantFoot(PlyrInfo_t *p)
{
    AnimChannel_t *pRecord;
    unsigned char i;
    int foot;

    for (i = 0; i < 10; i++) {
        pRecord = &p->mpUnknown800[i];
        if (pRecord->mUnknown8 == 74 && pRecord->mUnknown1 == 2 && pRecord->mUnknown4C.mUnknown1A <= 16) {
            break;
        }
        pRecord = 0;
    }
    if (pRecord != 0) {
        switch (pRecord->mUnknown4C.mUnknown18) {
        case 4:
        case 5:
        case 12:
        case 13:
            foot = 255;
            break;
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
            foot = 2;
            break;
        case 1:
        case 2:
        case 3:
        case 16:
            foot = 1;
            break;
        default:
            foot = 1;
            break;
        }
        if (AnimChanIsMirrored(pRecord) != 0 && foot != 255) {
            if (foot == 1) {
                foot = 2;
            } else {
                foot = 1;
            }
        }
    } else {
        Vec3_t left;
        Vec3_t right;
        Vec3_t scratch;

        foot = 2;
        PlyrGetJointLocal(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "lankle"), &left, &scratch);
        PlyrGetJointLocal(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, "rankle"), &right, &scratch);
        if (!(left.mY <= right.mY)) {
            foot = 1;
        }
    }
    return foot;
}

extern "C" int PlyrTurnAnimCheckSide(PlyrInfo_t *p, AnimFileStateAnimInfo_t *pInfo, int angle, int check)
{
    int result = 0;

    if (check == 0 || pInfo->mType != 1) {
        int side = 1;
        int infoAngle = pInfo->mUnknown56;
        int infoSide;

        if (((angle - p->mMotion.mFacing) & 0xFFFFFF) > 0x800000) {
            side = -1;
        }
        infoSide = 1;
        if (infoAngle > 0x800000) {
            infoSide = -1;
        }

        if (side != infoSide) {
            _PlyrTurnAnim_bMirror = 1;
        }
        result = 1;
    }
    return result;
}

extern "C" int PlyrTurnAnimCheckFoot(PlyrInfo_t *p, AnimFileStateAnimInfo_t *pInfo, int angle)
{
    int result = 0;
    unsigned int turn = (angle - p->mMotion.mFacing) & 0xFFFFFF;
    unsigned int infoAngle = pInfo->mUnknown56;
    int side;
    int infoSide;
    int foot;

    if (turn > 0x955556 && turn <= 0xEAAAAA) {
        side = -1;
    } else if (turn > 0x155555 && turn <= 0x6AAAAA) {
        side = 1;
    } else {
        side = 0;
    }
    if (infoAngle > 0x8E38E4 && infoAngle <= 0xF1C71C) {
        infoSide = -1;
    } else if (infoAngle > 0xE38E3 && infoAngle < 0x71C71C) {
        infoSide = 1;
    } else {
        infoSide = 0;
    }
    foot = PlyrTurnAnimGetPlantFoot(p);
    if (foot != 255) {
        if (side == infoSide) {
            if (foot == PlyrTurnAnimGetFoot(pInfo, 0)) {
                result = 1;
            } else if (side == 0) {
                result = 1;
                _PlyrTurnAnim_bMirror = 1;
            }
        } else if (side == -infoSide) {
            if (foot == PlyrTurnAnimGetFoot(pInfo, 1)) {
                _PlyrTurnAnim_bMirror = 1;
                result = 1;
            }
        }
    }
    return result;
}

extern "C" void PlyrTurnAnimStartInPlace(PlyrInfo_t *p, int key, AnimChannel_t *pRecords, PlyrTurnAnimData_t *pTurn,
                            AnimFileStateAnimInfo_t *pInfo)
{
    int index;
    int infoAngle;
    int facing;
    int desired;
    int turn;

    pTurn->mBeyond = _PlyrTurnAnim_bBeyond;
    pTurn->mRate = 0;
    pTurn->mUnknown10 = 0;
    pTurn->mUnknown14 = 0;
    pTurn->mUnknown18 = 0;
    index = pTurn->mRecord;
    if (_PlyrTurnAnim_bMirror != 0) {
        AnimChanSetMirrored(&pRecords[index], 1);
    }
    pRecords[index].mUnknown2C = 1.0f;
    AnimSeqSetSpeed(&pRecords[index].mUnknown4C, MathInverse(_PlyrTurnAnim_fInPlaceTime));
    infoAngle = pInfo->mUnknown56;
    facing = p->mMotion.mFacing;
    desired = _PlyrTurnAnim_iTargetAngle;
    if (infoAngle > 0x800000) {
        turn = infoAngle - 0x1000000;
    } else {
        turn = infoAngle;
    }
    if (_PlyrTurnAnim_bMirror != 0) {
        turn = -turn;
    }
    turn = (((desired - facing) & 0xFFFFFF) - turn) & 0xFFFFFF;
    if (turn > 0x800000) {
        turn -= 0x1000000;
    }
    pTurn->mFrames = 10;
    pTurn->mRate = (int)((float)turn * 0.1f);
}

extern "C" void PlyrTurnAnimStartToTarget(PlyrInfo_t *p, int key, AnimChannel_t *pRecords, PlyrTurnAnimData_t *pTurn,
                            AnimFileStateAnimInfo_t *pInfo)
{
    FieldPoint_t target;
    int index;
    int infoAngle;
    int facing;
    int desired;
    int turn;

    pTurn->mBeyond = _PlyrTurnAnim_bBeyond;
    pTurn->mRate = 0;
    pTurn->mUnknown10 = 0;
    pTurn->mUnknown14 = 0;
    pTurn->mUnknown18 = 0;
    index = pTurn->mRecord;
    target = _PlyrTurnAnim_sTarget;
    if (PlyrStateQueueFind(0, p->mpState, 9, 0xFFFF) == 0xFFFF) {
        PlyrStateQueueFind(0, p->mpState, 87, 0xFFFF);
    }
    GamePlayGetMode();
    pTurn->mTarget.mX = target.mX;
    pTurn->mTarget.mY = target.mY;
    if (_PlyrTurnAnim_bMirror != 0) {
        AnimChanSetMirrored(&pRecords[index], 1);
    }
    pRecords[index].mUnknown2C = _PlyrTurnAnim_fSpeedRatio;
    AnimSeqSetSpeed(&pRecords[index].mUnknown4C, MathInverse(_PlyrTurnAnim_fToTargetTime));
    pTurn->mScale = _PlyrTurnAnim_fToTargetTime;
    infoAngle = pInfo->mUnknown56;
    facing = p->mMotion.mFacing;
    desired = _PlyrTurnAnim_iTargetAngle;
    if (infoAngle > 0x800000) {
        turn = infoAngle - 0x1000000;
    } else {
        turn = infoAngle;
    }
    if (_PlyrTurnAnim_bMirror != 0) {
        turn = -turn;
    }
    turn = (((desired - facing) & 0xFFFFFF) - turn) & 0xFFFFFF;
    if (turn > 0x800000) {
        turn -= 0x1000000;
    }
    pTurn->mFrames = 10;
    pTurn->mRate = (int)((float)turn * 0.1f);
    if (pTurn->mBeyond == 2) {
        pTurn->mRate = 0;
    }
}

extern "C" int PlyrTurnAnimTestTarget(PlyrInfo_t *p, AnimFileStateAnimInfo_t *pInfo, int angle, FieldPoint_t target, float limit)
{
    FieldPoint_t step;
    FieldPoint_t delta;
    FieldPoint_t origin = {0.0f, 0.0f};
    FieldPoint_t toTarget;
    Vec2_t arc;
    FieldPoint_t aim;
    int infoAngle = pInfo->mUnknown56;
    int facing = p->mMotion.mFacing;
    int turn;
    int heading;
    int bend;
    float stepLength;
    float ratio;

    if (infoAngle > 0x800000) {
        turn = infoAngle - 0x1000000;
    } else {
        turn = infoAngle;
    }
    if (_PlyrTurnAnim_bMirror != 0) {
        turn = -turn;
    }
    turn = (((angle - facing) & 0xFFFFFF) - turn) & 0xFFFFFF;
    if (turn > 0x800000) {
        turn -= 0x1000000;
    }
    step.mX = pInfo->mUnknown20Float;
    step.mY = pInfo->mUnknown24;
    heading = (turn + facing) & 0xFFFFFF;
    PlyrTurnAnimGetStep(&delta, &origin, &step, _PlyrTurnAnim_bMirror, heading, 1.0f);
    turn = MathArcTan2(delta.mY, delta.mX);
    Vec2Sub(&toTarget, &target, &p->mMotion.mPos);
    bend = MathAngleDiff(MathArcTan2(toTarget.mY, toTarget.mX), turn);
    Vec2FromAngle(&arc, (0x400000 - bend) & 0xFFFFFF, Vec2Magnitude(&toTarget) * (3.7450704e-07f * bend));
    Vec2Add(&aim, &arc, &target);
    Vec2Sub(&arc, &aim, &p->mMotion.mPos);
    stepLength = Vec2Magnitude(&delta);
    ratio = Vec2Magnitude(&arc) / stepLength;
    if (ratio > 1.2f) {
        ratio = 1.2f;
    } else if (ratio < 0.9f) {
        ratio = 0.9f;
    }
    Vec2FromAngle(&arc, turn, stepLength * ratio);
    Vec2Add(&aim, &arc, &p->mMotion.mPos);
    if (Vec2Distance(&aim, &target) < limit) {
        _PlyrTurnAnim_fSpeedRatio = ratio;
        _PlyrTurnAnim_iTurnDelta = (heading - facing) & 0xFFFFFF;
        return 1;
    }
    _PlyrTurnAnim_iTurnDelta = 0;
    _PlyrTurnAnim_fSpeedRatio = 1.0f;
    return 0;
}

extern "C" void PlyrTurnAnimGetStep(FieldPoint_t *pOut, FieldPoint_t *pFrom, FieldPoint_t *pTo, int flip, int angle,
                            float scale)
{
    if (flip != 0) {
        pTo->mY = -pTo->mY;
    }
    Vec2Sub(pOut, pTo, pFrom);
    Vec2Rotate(pOut, pOut, angle);
    Vec2Scale(pOut, pOut, scale);
}

extern "C" void PlyrTurnAnimInit(void)
{
    AnimFileGetStateAnimList(1, 143, &_PlyrTurnAnim_sState143List.mTable);
    AnimFileGetStateAnimList(1, 144, &_PlyrTurnAnim_sState144List.mTable);
    _PlyrTurnAnim_pTable = 0;
    _PlyrTurnAnim_iState = 0;
    _PlyrTurnAnim_bMirror = 0;
    _PlyrTurnAnim_sTarget.mY = 0.0f;
    _PlyrTurnAnim_sTarget.mX = 0.0f;
    _PlyrTurnAnim_iTargetAngle = 0;
    _PlyrTurnAnim_iTurnDelta = 0;
    _PlyrTurnAnim_fSpeedRatio = 1.0f;
    _PlyrTurnAnim_bBeyond = 0;
}

extern "C" int PlyrTurnAnimFindStart(PlyrInfo_t *p, int *pIndex, FieldPoint_t target, int angle, int check)
{
    FieldPoint_t delta;
    int found = 0;
    int facing;
    unsigned int i;
    float distance;

    if (p->mUnknown2914 == 19 || p->mUnknown2914 == 23) {
        if (ScrmGetDown() == 0) {
            return 0;
        }
    }
    facing = p->mMotion.mFacing;
    Vec2Sub(&delta, &target, &p->mMotion.mPos);
    distance = Vec2Magnitude(&delta);
    MathAngleDiff(facing, angle);
    _PlyrTurnAnim_iState = 144;
    _PlyrTurnAnim_pTable = &_PlyrTurnAnim_sState144List.mTable;
    for (i = 0; i < _PlyrTurnAnim_pTable->mCount; i++) {
        AnimFileStateAnimInfo_t *pInfo;
        int limit;

        _PlyrTurnAnim_bMirror = 0;
        pInfo = _PlyrTurnAnim_pTable->mEntries[i].mpInfo;
        limit = 0x238E39;
        if (!(distance - Vec2Magnitude(&pInfo->mUnknown20) <= 0.5f)
            && MathAngleDiff(MathAngleDiff(pInfo->mUnknown56, 0), MathAngleDiff(facing, angle)) < limit
            && PlyrTurnAnimCheckSide(p, pInfo, angle, check) != 0) {
            *pIndex = i;
            found = 1;
            break;
        }
    }
    return found;
}

extern "C" int PlyrTurnAnimFindArrive(PlyrInfo_t *p, int *pIndex, FieldPoint_t target, int angle, int beyond)
{
    float offset = 0.0f;
    int message;
    int mode;
    int found;
    int facing;
    int kind;
    int direction;
    int turn;
    unsigned int i;
    float distance;
    FieldPoint_t aim;
    FieldPoint_t delta;
    FieldPoint_t goal;

    mode = GamePlayGetMode();
    found = 0;
    facing = p->mMotion.mFacing;
    message = PlyrStateQueueFind(0, p->mpState, 9, 0xFFFF);
    if (message == 0xFFFF) {
        message = PlyrStateQueueFind(0, p->mpState, 87, 0xFFFF);
    }
    kind = 0;
    if (message != 0xFFFF && mode == 2) {
        kind = p->mpState[message].mUnknown1;
    }
    aim.mX = target.mX;
    aim.mY = offset + target.mY;
    Vec2Sub(&delta, &aim, &p->mMotion.mPos);
    goal = ScrmGetTeamSetupSpot(p->mIdBytes[2]);
    direction = MathArcTan2(delta.mY, delta.mX);
    distance = Vec2Magnitude(&delta);
    turn = MathAngleDiff(facing, direction);
    if (beyond != 2 && turn > 0x18E38E) {
        return 0;
    }
    if (mode == 2) {
        int allowed = 1;

        if (MathAngleDiff(facing, angle) < 621378.0f && MathAngleDiff(direction, facing) < 621378.0f) {
            switch (p->mUnknown2914) {
            case 24:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
                allowed = 0;
                break;
            case 10:
            case 11:
            case 12:
            case 16:
            case 17:
            case 18:
                allowed = 0;
                break;
            case 4:
                if (kind == 86) {
                    allowed = 0;
                }
                break;
            case 0:
                if (target.mY > goal.mY - 3.0f) {
                    allowed = 0;
                }
                break;
            case 1:
            case 2:
                if (kind == 85) {
                    allowed = 0;
                }
                break;
            }
        }
        if (allowed == 0) {
            return 0;
        }
    }
    _PlyrTurnAnim_iState = 143;
    _PlyrTurnAnim_pTable = &_PlyrTurnAnim_sState143List.mTable;
    for (i = 0; i < _PlyrTurnAnim_pTable->mCount; i++) {
        AnimFileStateAnimInfo_t *pInfo;
        float length;

        _PlyrTurnAnim_bMirror = 0;
        pInfo = _PlyrTurnAnim_pTable->mEntries[i].mpInfo;
        length = Vec2Magnitude(&pInfo->mUnknown20);
        if (beyond == 2 || !(fabsf(length - distance) >= 2.0f)) {
            int infoAngle = MathAngleDiff(pInfo->mUnknown56, 0);
            int limit = 0x155555;
            int turn = MathAngleDiff(facing, angle);

            if (turn > 0x555554) {
                limit = 0x2AAAAA;
            }
            if (MathAngleDiff(infoAngle, turn) < limit && PlyrTurnAnimCheckFoot(p, pInfo, angle) != 0) {
                float scale = 0.25f;

                switch (beyond) {
                case 0:
                    break;
                case 1:
                    if (mode != 4) {
                        scale = 0.45f;
                    } else {
                        scale = 1.0f;
                    }
                    break;
                }
                if (beyond == 2 || PlyrTurnAnimTestTarget(p, pInfo, angle, aim, scale) != 0) {
                    *pIndex = i;
                    found = 1;
                    break;
                }
            }
        }
    }
    return found;
}

extern "C" int PlyrTurnAnimBegin(PlyrInfo_t *p, int index, FieldPoint_t target, int angle, int beyond)
{
    unsigned short first;
    unsigned short second;

    p->mUnknown512.mUnknown14 = 0;
    second = _PlyrTurnAnim_pTable->mEntries[index].mUnknown2;
    first = _PlyrTurnAnim_pTable->mEntries[index].mUnknown0;
    p->mUnknown9[0] = 1;
    p->mUnknown1008.mUnknown0 = second;
    p->mUnknown1008.mUnknown1 = second >> 8;
    p->mUnknown1008.mUnknown2 = first;
    p->mUnknown1011 = first >> 8;
    p->mFlags &= ~4;
    _PlyrTurnAnim_bBeyond = beyond;
    _PlyrTurnAnim_sTarget = target;
    _PlyrTurnAnim_iTargetAngle = angle;
    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, _PlyrTurnAnim_iState, 1.0f, p);
    return 1;
}

extern "C" int PlyrTurnAnimHandler(AnimFileStateAnimList_t *pTable, unsigned short key, void *pOwner, AnimChannel_t *pRecords,
                           PlyrInfo_t *p, unsigned int event)
{
    PlyrTurnAnimData_t *pTurn = (PlyrTurnAnimData_t *)AnimStGetStateData(p->mpUnknown792, key);
    unsigned short index = 0;
    unsigned short second;
    unsigned short first;

    switch (event) {
    case 1:
        p->mUnknown512.mUnknown14 = 1;
        p->mFlags &= ~4;
        p->mUnknown512.mUnknown4 = p->mUnknown512.mUnknown8 = p->mMotion.mUnknown32;
        p->mUnknown512.mUnknown0 = p->mMotion.mUnknown28 / gPlyrMoveFwdSpeed;
        break;
    case 0: {
        unsigned short i;

        second = p->mUnknown1008.mUnknown0;
        second |= p->mUnknown1008.mUnknown1 << 8;
        first = p->mUnknown1008.mUnknown2;
        first |= p->mUnknown1011 << 8;
        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        pTurn->mRecord = AnimChanStartAnim(pOwner, pRecords, first, second, key, p, 1.0f);
        pTurn->mScale = 1.0f;
        for (i = 0; i < pTable->mCount; i++) {
            if (pTable->mEntries[i].mUnknown2 == second && pTable->mEntries[i].mUnknown0 == first) {
                index = i;
                break;
            }
        }
        switch (key) {
        case 143:
            PlyrTurnAnimStartToTarget(p, 143, pRecords, pTurn, pTable->mEntries[index].mpInfo);
            break;
        case 144:
            PlyrTurnAnimStartInPlace(p, 144, pRecords, pTurn, pTable->mEntries[index].mpInfo);
            break;
        }
        pTurn->mpInfo = pTable->mEntries[index].mpInfo;
        break;
    }
    case 2:
        if (AnimStGetCurrentState(p->mpUnknown792) == key) {
            short frames = pTurn->mFrames;

            if (frames > 0) {
                p->mMotion.mFacing = (p->mMotion.mFacing + pTurn->mRate) & 0xFFFFFF;
                p->mpUnknown800[pTurn->mRecord].mUnknownC =
                    (p->mpUnknown800[pTurn->mRecord].mUnknownC + pTurn->mRate) & 0xFFFFFF;
                pTurn->mFrames--;
                pTurn->mTotal += pTurn->mRate;
            } else if (frames == 0) {
                if (key == 144) {
                    pTurn->mUnknown10 = frames;
                    pTurn->mStepY = pTurn->mStepX = 0.0f;
                } else {
                    AnimChannel_t *pRecord = &pRecords[pTurn->mRecord];
                    FieldPoint_t origin;
                    FieldPoint_t step;
                    FieldPoint_t end;
                    FieldPoint_t delta;
                    float remaining;

                    remaining = AnimSeqGetOpcodeTime(pRecord->mUnknown4C.mpUnknown0, 0xC004) * (1.0f / pTurn->mScale)
                                - pRecord->mUnknown4C.mUnknown8;
                    pTurn->mUnknown10 = frames;
                    origin.mX = pRecord->mUnknown24.mUnknown0;
                    origin.mY = pRecord->mUnknown24.mUnknown4;
                    step.mX = pTurn->mpInfo->mUnknown20Float;
                    step.mY = pTurn->mpInfo->mUnknown24;
                    PlyrTurnAnimGetStep(&end, &origin, &step, AnimChanIsMirrored(pRecord),
                                p->mpUnknown800[pTurn->mRecord].mUnknownC, pRecord->mUnknown2C);
                    Vec2Add(&end, &p->mMotion.mPos, &end);
                    Vec2Sub(&delta, &pTurn->mTarget, &end);
                    pTurn->mSteps = (int)(remaining / _PlyrTurnAnim_fFramesPerStep);
                    pTurn->mStepX = delta.mX / pTurn->mSteps;
                    pTurn->mStepY = delta.mY / pTurn->mSteps;
                    if (pTurn->mBeyond != 0 || _PlyrTurnAnim_bNoDrift != 0) {
                        pTurn->mStepY = pTurn->mStepX = 0.0f;
                    }
                }
                pTurn->mFrames--;
            } else if ((p->mFlags & 4) == 0) {
                if (pTurn->mSteps > 0) {
                    p->mMotion.mPos.mX += pTurn->mStepX;
                    p->mMotion.mPos.mY += pTurn->mStepY;
                    pTurn->mSteps--;
                }
                pTurn->mUnknown10++;
            }
        }
        break;
    }
    return 0;
}
