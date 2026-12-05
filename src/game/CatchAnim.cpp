// CatchAnim.cpp: catching: the receiver's wrist reach, the catch animation tables
// and the search for the catch animation that fits the ball.

// FAKEMATCH: invented name and body; only its constant pool (the 0.0f word 0x80296158) is evidenced
extern "C" {
static void _ReachClearTarget(PlyrInfo_t *p, Vec3_t *pOut, PlyrReachWristData_t *pData)
{
    pOut->mX = pOut->mY = pOut->mZ = 0.0f;
}

}

/* PlyrTrackStartHand callback: puts pOut at the wrist joint of the side pData
   names (1 = right), raised by _PlyrReach_fWristRaise, and once pData's end time has
   passed calls PlyrTrackRelease on that side's +200 (right) or +108 block. The
   clamped progress t is computed but never used. */

extern "C" void PlyrReachTrackWrist(PlyrInfo_t *p, Vec3_t *pOut, PlyrReachWristData_t *pData)
{
    int done = 0;
    char shoulder[10];
    char wrist[7];
    Vec3_t shoulderPos;
    Vec3_t wristPos;
    Quat_t angles;
    float t;
    unsigned int now;

    if (pData->mUnknown4 == 1) {
        strcpy(shoulder, "rshoulder");
        strcpy(wrist, "rwrist");
    } else {
        strcpy(shoulder, "lshoulder");
        strcpy(wrist, "lwrist");
    }
    PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, wrist), &wristPos, &angles);
    PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, shoulder), &shoulderPos, &angles);
    now = SyncTimeGetGameTime() + 2;
    t = (float)(pData->mUnknown0 - now) / _PlyrReach_fBlendFrames;
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    *pOut = wristPos;
    pOut->mZ += _PlyrReach_fWristRaise;
    if (pData->mUnknown0 <= SyncTimeGetGameTime()) {
        done = 1;
    }
    if (done != 0) {
        PlyrTrackRelease(p, pData->mUnknown4 == 1 ? (PlyrTrack_t *)&p->mUnknown200 : (PlyrTrack_t *)&p->mUnknown108, 12);
    }
}

extern "C" void PlyrReachHoldWrists(PlyrInfo_t *p)
{
    PlyrReachSetWristTargets(p, _PlyrReach_fBlendFrames);
}

/* Returns whether the slots the current state-28 handle selects (+0x6C/+0xC8)
   are active (status not 0 or 4). */
extern "C" unsigned char PlyrReachIsActive(PlyrInfo_t *p)
{
    int *pFirst;
    int *pSecond = 0;
    unsigned char kind;
    unsigned char unknown;
    int handle;
    unsigned char result;

    if (_PlyrReach_bEnabled != 0 && p->mpState->mId == 28) {
        CatchAnimUnpackHandle(p->mpState->mUnknown1, p->mpState->mUnknown2, &unknown, &handle);
        kind = CatchAnimGetSide(handle);
        switch (kind) {
        case 1:
            pFirst = &p->mUnknown200;
            break;
        case 2:
            pSecond = &p->mUnknown200;
        case 0:
            pFirst = &p->mUnknown108;
            break;
        default:
            pSecond = 0;
            pFirst = 0;
            break;
        }
        if (pFirst != 0) {
            result = *pFirst != 0 && *pFirst != 4;
        } else {
            result = 0;
        }
        if (pSecond != 0) {
            result |= *pSecond != 0 && *pSecond != 4;
        } else if (kind == 2) {
            result = 0;
        }
    } else {
        result = 0;
    }
    return result;
}

extern "C" int PlyrReachSetWristTargets(PlyrInfo_t *p, float duration)
{
    int *pFirst;
    int *pSecond = 0;
    unsigned char firstKind;
    unsigned char secondKind = 3;
    PlyrReachWristData_t *pData = 0;
    unsigned char unknown;
    int handle;
    unsigned int type;

    if (p->mpState->mId == 28) {
        CatchAnimUnpackHandle(p->mpState->mUnknown1, p->mpState->mUnknown2, &unknown, &handle);
        type = CatchAnimGetSide(handle);
        switch (type) {
        case 0:
            pFirst = &p->mUnknown108;
            firstKind = 0;
            break;
        case 1:
            pFirst = &p->mUnknown200;
            firstKind = 1;
            break;
        case 2:
            pFirst = &p->mUnknown200;
            firstKind = 1;
            pSecond = &p->mUnknown108;
            secondKind = 0;
            break;
        default:
            pSecond = 0;
            pFirst = 0;
            secondKind = 3;
            firstKind = 3;
            break;
        }
        if (pFirst != 0) {
            pData = (PlyrReachWristData_t *)PlyrTrackStartHand(p, PlyrReachTrackWrist, firstKind, (unsigned int)duration, 2);
            if (pData != 0) {
                pData->mUnknown4 = firstKind;
                pData->mUnknown0 = SyncTimeGetGameTime() + (unsigned int)duration + 2;
            }
        }
        if (pSecond != 0) {
            pData = (PlyrReachWristData_t *)PlyrTrackStartHand(p, PlyrReachTrackWrist, secondKind, (unsigned int)duration, 2);
            if (pData != 0) {
                pData->mUnknown4 = secondKind;
                pData->mUnknown0 = SyncTimeGetGameTime() + (unsigned int)duration + 2;
            }
        }
    }
    return pData != 0;
}

/* Converts a vector between the two horizontal angle conventions (the angle
   is negated, the length and height are kept). */
extern "C" void CatchAnimMirrorVector(Vec3_t *pOut, Vec3_t *pIn)
{
    int angle = MathArcTan2(pIn->mY, pIn->mX);
    float length = Vec2Magnitude(pIn);

    Vec2FromAngle((Vec2_t *)pOut, (0x1000000 - angle) & 0xFFFFFF, length);
    pOut->mZ = pIn->mZ;
}

extern "C" int CatchAnimMirrorSide(int value)
{
    int result;

    if (value == 2) {
        result = 2;
    } else if (value == 1) {
        result = 0;
    } else {
        result = 1;
    }
    return result;
}

extern "C" int CatchAnimMirrorAngle(int angle)
{
    return (0x1000000 - angle) & 0xFFFFFF;
}

extern "C" void CatchAnimBuildMirrorTable(unsigned short count, int index)
{
    unsigned short i;

    _CatchAnim_aStateLists[index].mpUnknownBE8 = (CatchAnimEntry_t *)MemAllocMem(count * sizeof(CatchAnimEntry_t), 0, 0);
    for (i = 0; i < count; i++) {
        CatchAnimEntry_t *p = &_CatchAnim_aStateLists[index].mpUnknownBE8[i];

        // FAKEMATCH: a cast keeps this an ordinary call instead of the inline builtin copy
        ((void (*)(void *, void *, unsigned int))memcpy)(p, _CatchAnim_aStateLists[index].mUnknown8[i].mpUnknown4,
                                                         sizeof(CatchAnimEntry_t));
        CatchAnimMirrorVector(&p->mUnknown8, &p->mUnknown8);
        CatchAnimMirrorVector(&p->mUnknown14, &p->mUnknown14);
        p->mUnknown28 = CatchAnimMirrorAngle(p->mUnknown28);
        p->mUnknown38 = CatchAnimMirrorAngle(p->mUnknown38);
        p->mUnknown24 = CatchAnimMirrorSide(p->mUnknown24);
    }
}

extern "C" void CatchAnimFreeMirrorTable(int index)
{
    if (_CatchAnim_aStateLists[index].mpUnknownBE8 != 0) {
        MemFree(_CatchAnim_aStateLists[index].mpUnknownBE8);
        _CatchAnim_aStateLists[index].mpUnknownBE8 = 0;
    }
}

extern "C" void CatchAnimFreeAllMirrorTables(void)
{
    unsigned char i;

    for (i = 0; i <= 2; i++) {
        CatchAnimFreeMirrorTable(i);
    }
}

extern "C" void CatchAnimPackHandle(unsigned char kind, int handle, unsigned char *pHigh, unsigned char *pLow)
{
    unsigned int value;

    if (pHigh == 0 || pLow == 0) {
        return;
    }
    value = (((unsigned int)handle >> 31) << 13) | (((kind & 3) << 14) | (handle & 0x7FF)) | (((handle >> 29) & 3) << 11);
    *pHigh = 0;
    *pLow = 0;
    *pHigh = value >> 8;
    *pLow = value;
}

extern "C" void StateAnimListSetState(unsigned short id, int flag, int index)
{
    if (_CatchAnim_aStateLists[index].mUnknown0 != id) {
        _CatchAnim_aStateLists[index].mUnknown0 = id;
        AnimFileGetStateAnimList(1, id, (AnimFileStateAnimList_t *)&_CatchAnim_aStateLists[index].mUnknown4);
        if (flag != 0) {
            unsigned char groups[11];
            unsigned short i;
            unsigned short j;

            groups[1] = 0;
            groups[2] = 0;
            groups[3] = 1;
            groups[4] = 2;
            groups[5] = 3;
            groups[6] = 0;
            groups[7] = 2;
            groups[8] = 4;
            groups[9] = 5;
            groups[10] = 6;
            for (j = 0; j <= 6; j++) {
                _CatchAnim_aStateLists[index].mUnknownBEC[j] = 0;
                _CatchAnim_aStateLists[index].mUnknownBFA[j] = 0;
            }
            for (i = 0; i < _CatchAnim_aStateLists[index].mUnknown4; i++) {
                unsigned char group = groups[_CatchAnim_aStateLists[index].mUnknown8[i].mpUnknown4->mUnknown4];

                if (i != _CatchAnim_aStateLists[index].mUnknownBEC[group]) {
                    AnimFileStateAnimList_t *pTable = (AnimFileStateAnimList_t *)&_CatchAnim_aStateLists[index].mUnknown4;
                    CatchAnimSlot_t slot;
                    unsigned short start = _CatchAnim_aStateLists[index].mUnknownBEC[group];

                    memcpy(&slot, &_CatchAnim_aStateLists[index].mUnknown8[i], sizeof(slot));

                    memmove(&pTable->mEntries[start + 1], &pTable->mEntries[start], (i - start) * sizeof(AnimFileStateAnimEntry_t));
                    // FAKEMATCH: the slot row of list index is formed by byte offset from list 0, then indexed (record term first in the add)
                    memcpy(&((CatchAnimSlot_t *)((char *)_CatchAnim_aStateLists[0].mUnknown8 + index * sizeof(_CatchAnim_aStateLists[0])))[_CatchAnim_aStateLists[index].mUnknownBEC[group]], &slot, sizeof(slot));
                }
                _CatchAnim_aStateLists[index].mUnknownBFA[group]++;
                for (j = group; ++j <= 6;) {
                    _CatchAnim_aStateLists[index].mUnknownBEC[j]++;
                }
            }
        }
        CatchAnimFreeMirrorTable(index);
        CatchAnimBuildMirrorTable(_CatchAnim_aStateLists[index].mUnknown4, index);
    }
}

extern "C" int CatchIsBallNotFreeFlight(PlyrInfo_t *p, Ball_t *pBall)
{
    Vec3_t velocity;

    float rate;

    BallGetSpin(pBall, &velocity);
    rate = gFrameTimeScale;
    return __builtin_fabsf(velocity.mZ / rate + 0.0029814816f) > 1e-07f;
}

extern "C" int CatchIsNearSidelineFacingOut(PlyrInfo_t *p)
{
    if (__builtin_fabsf(p->mMotion.mPos.mX) > ScrmGetSidelineX() - 4.0f) {
        FieldPoint_t direction;

        direction.mX = p->mMotion.mPos.mX;
        direction.mY = 0.0f;
        if (MathAngleDiff(direction.Heading(), p->mMotion.mUnknown32) <= 0x355554) {
            return 1;
        }
    }
    return 0;
}

extern "C" void CatchAnimSetupSlide(PlyrInfo_t *p, CatchAnimEntry_t *pItem, Vec2_t *pTarget, Vec3_t *pPos,
                            float time, int *pTurn, Ball_t *pBall)
{
    Vec3_t ballPos;
    Vec2_t target;
    Vec2_t offset;
    Vec2_t start;
    Vec2_t velocity;
    Vec2_t delta;
    int angle;
    int facing;

    if (p == 0 || pItem == 0 || pTurn == 0 || pBall == 0) {
        return;
    }
    BallGetVelocity(pBall, &ballPos);
    angle = (MathArcTan2(ballPos.mY, ballPos.mX) + 0x800000) & 0xFFFFFF;
    target.mX = pTarget->mX;
    target.mY = pTarget->mY;
    Vec2Rotate(&offset, pPos, angle);
    Vec2Add(&start, &p->mMotion.mPos, &offset);
    Vec2Sub(&velocity, &target, &start);
    _Catch_pState->mUnknown4.mUnknownC = time;
    _Catch_pState->mUnknown4.mUnknown18 = velocity.mX / time;
    _Catch_pState->mUnknown4.mUnknown1C = velocity.mY / time;
    Vec2Sub(&delta, pPos, &pItem->mUnknown14);
    facing = p->mMotion.mFacing & 0xFFFFFF;
    *pTurn = MathAngleDiff(angle, facing);
    if (((angle - facing) & 0xFFFFFF) > 0x800000) {
        *pTurn = -*pTurn;
    }
    if (Vec2Magnitude(&velocity) > 2.0f) {
        Vec2FromAngle(&velocity, MathArcTan2(velocity.mY, velocity.mX), 2.0f);
        _Catch_pState->mUnknown4.mUnknown18 = velocity.mX / time;
        _Catch_pState->mUnknown4.mUnknown1C = velocity.mY / time;
    }
}

/* Catch timing for player p and the catch record of handle against the ball:
   a skill factor from ratings 0 and 3 (with a random part) scales the
   record's reach, the ball is flown forward to the record's time (and that
   time is stretched or shrunk, within skill-based limits, so the ball meets
   the reach height), and from the ball's spot relative to p the playback
   speed and the turn are worked out. *pScale gets the time ratio, *pTurn 0;
   the time, the absolute facing and the turn per unit time go to
   _Catch_pState. Returns the playback speed. */
extern "C" float CatchAnimComputeTiming(PlyrInfo_t *p, int handle, Ball_t *pBall, float *pScale, int *pTurn)
{
    float ratio = 0.0f;
    float speed;
    float skill = 1.0f;
    unsigned int low = 222;
    unsigned int high = 445;
    unsigned int rating = p->mRatings[3] + p->mRatings[0] / 2 + p->mRatings[3] / 4;
    CatchAnimEntry_t *pItem;
    Vec3_t ballPos;
    Vec3_t startPos;
    Vec3_t drift;
    Vec3_t landing;
    Vec3_t velocity;
    Vec3_t spin;
    Vec3_t toReach;
    Vec3_t reach;
    Vec2_t toBall;
    int turn;
    float time;
    float reachLength;
    float ballLength;
    int angle;

    if (rating < low) {
        rating = low;
    }
    speed = skill;
    skill = (speed - (float)(rating - low) / (float)(high - low)) * 0.65f;
    skill = speed - SyncRandGetFloat(0) * skill;
    pItem = CatchAnimGetRecord(handle);
    reach.mX = pItem->mUnknown8.mX;
    reach.mY = pItem->mUnknown8.mY;
    reach.mZ = pItem->mUnknown8.mZ;
    Vec2Sub(&reach, &reach, &pItem->mUnknown14);
    Vec2Scale(&reach, &reach, p->mUnknown768);
    Vec2Add(&reach, &reach, &pItem->mUnknown14);
    reach.mZ *= p->mUnknown768;
    time = pItem->mUnknown20;
    *pScale = speed;
    BallGetPosition(pBall, &ballPos);
    startPos.mX = ballPos.mX;
    startPos.mY = ballPos.mY;
    startPos.mZ = ballPos.mZ;
    BallGetVelocity(pBall, &velocity);
    BallGetSpin(pBall, &spin);
    ballPos.mZ += velocity.mZ * time - 0.0029814816f * time * time * 0.5f;
    if (velocity.mY != ratio && velocity.mZ != ratio) {
        float height = ballPos.mZ - reach.mZ;

        if (!(fabsf(height) <= 0.03f)) {
            float target = height < 0.0f ? reach.mZ - 0.03f : reach.mZ + 0.03f;
            float t = (startPos.mZ - target) * 0.005962963f + velocity.mZ * velocity.mZ;

            t *= 112495.65f;
            t = t >= 0.0f ? t : 0.0f;
            t = sqrtf(t);
            t = velocity.mZ * 335.40372f + t;
            float longest;
            float shortest;

            if (((unsigned int)handle >> 29 & 3) == 1) {
                longest = 1.15f;
                shortest = 0.95f;
            } else {
                longest = 1.15f;
                shortest = 0.95f;
            }
            longest += skill * 0.25f;
            shortest -= skill * 0.15f;
            t = t <= time * longest ? t : time * longest;
            t = t >= time * shortest ? t : time * shortest;
            *pScale = t / time;
            time = t;
        }
    }
    Vec3Scale(&drift, &spin, time * 0.5f * time);
    Vec3ScaleAcc(&drift, &velocity, time);
    ballPos.mX += drift.mX;
    ballPos.mY += drift.mY;
    landing.mX = ballPos.mX;
    landing.mY = ballPos.mY;
    landing.mZ = ballPos.mZ;
    Vec2Sub(&ballPos, &ballPos, &p->mMotion.mPos);
    Vec2Rotate(&ballPos, &ballPos, -p->mMotion.mFacing);
    Vec3Sub(&toReach, &reach, &pItem->mUnknown14);
    reachLength = Vec2Magnitude(&toReach);
    Vec2Sub((Vec3_t *)&toBall, &pItem->mUnknown8, &ballPos);
    ballLength = Vec2Magnitude(&ballPos);
    MathAngleDiff((MathArcTan2(velocity.mY, velocity.mX) + 0x800000) & 0xFFFFFF,
                  (p->mMotion.mFacing + pItem->mUnknown28 + pItem->mUnknown38) & 0xFFFFFF);
    *pTurn = 0;
    angle = (MathArcTan2(toReach.mY, toReach.mX) - (MathArcTan2(pItem->mUnknown14.mY, pItem->mUnknown14.mX) - 0x800000)) &
            0xFFFFFF;
    if (pItem->mUnknown6[0] == 1) {
        CatchAnimSetupSlide(p, pItem, (Vec2_t *)&landing, &reach, time, &turn, pBall);
        // FAKEMATCH: this do { } while (0) and the one around the 0.33..3.0 clamp below run their body once;
        // they only raise speed's loop-weighted reference count so global allocation ranks it above time
        // (speed f31, time f30, as in the target)
        do {
            speed = 1.0f;
        } while (0);
    } else {
        int bend;

        ratio = reachLength * MathSin(0x800000 - angle) / ballLength;
        if (ratio > 1.0f) {
            bend = 0x400000;
        } else if (ratio < -1.0f) {
            bend = 0xC00000;
        } else {
            bend = MathArcSin(ratio);
        }
        speed = MathCos(bend);
        speed = speed * ballLength + MathCos(angle) * reachLength;
        speed /= Vec2Magnitude(&pItem->mUnknown14);
        turn = bend - (MathArcTan2(pItem->mUnknown14.mY, pItem->mUnknown14.mX) - MathArcTan2(reach.mY, reach.mX));
        turn = (turn + (MathArcTan2(ballPos.mY, ballPos.mX) - MathArcTan2(reach.mY, reach.mX))) & 0xFFFFFF;
        if (turn > 0x800000) {
            turn -= 0x1000000;
        }
        if (pItem->mUnknown6[0] != 1) {
            if (pItem->mUnknown6[1] != 1) {
                float minSpeed;
                float maxSpeed;

                if (((unsigned int)handle >> 29 & 3) == 1) {
                    maxSpeed = 1.33f;
                    minSpeed = 0.66f;
                } else {
                    maxSpeed = 1.33f;
                    minSpeed = 0.66f;
                }
                maxSpeed += skill * 0.66f;
                minSpeed -= skill * 0.61f;
                speed = speed < minSpeed ? minSpeed : (speed > maxSpeed ? maxSpeed : speed);
                if (!(fabsf((float)turn) <= 4194304.0f)) {
                    float limit = (float)turn * 2.1457672e-05f < 0.0f ? -90.0f : 90.0f;

                    turn = (int)(limit * 46603.38f);
                }
            } else {
                // FAKEMATCH: loop-depth wrapper, see the slide arm above
                do {
                    speed = speed < 0.33f ? 0.33f : (speed > 3.0f ? 3.0f : speed);
                } while (0);
            }
        }
    }
    _Catch_pState->mUnknown4.mUnknown0 = (p->mMotion.mFacing + turn) & 0xFFFFFF;
    _Catch_pState->mUnknown4.mUnknown8 = time;
    _Catch_pState->mUnknown4.mUnknown14 = (int)((float)turn / time);
    return speed;
}

/* Catch search: walks the catch records start[first] .. start[last] + count[last] of the
   record table kind, both mirror halves, and keeps the record whose reach the ball (flown forward
   by the record's time plus delay) passes closest to; the score adds reach, height and direction
   terms. pBlock, when given, holds the best record per side (+0/+4 or +8/+16 by kind). Returns
   the record handle, or 0x1FFFFFFF when none qualifies. */
extern "C" int CatchAnimSearch(PlyrInfo_t *p, Vec3_t *pPos, int facing, unsigned char delay,
                           Ball_t *pBall, int first, int last, float range, CatchSearchBlock_t *pBlock, int filter,
                           float *pZone, unsigned char loose, int kind, int side)
{
    Vec3_t velocity;
    Vec3_t ballPos;
    Vec3_t landing;
    Vec3_t reach;
    Vec2_t delta;
    CatchAnimEntry_t *pItem = 0;
    int mirror = 0;
    int heading;
    unsigned short end;
    int sideline;
    int team;
    int special = 0;
    int lucky;
    int turning;
    int bestHandle;
    float best;
    int state;
    int found;
    unsigned short i;
    unsigned short start;
    int j;
    float skill;
    float heightLimit;
    float heightScale;
    float edge;

    if (ScrmTestPlayFlag(11) || ScrmTestPlayFlag(12)) {
        special = 1;
    }
    lucky = SyncRandGetRange(0, 100) < 33;
    bestHandle = 0x1FFFFFFF;
    state = BallStateGet(pBall, 0);
    BallGetPosition(pBall, &ballPos);
    BallGetVelocity(pBall, &velocity);
    if (loose != 0 && velocity.mZ < 0.0f) {
        best = -20.0f;
    } else {
        best = 0.0f;
    }
    team = ScrmGetDefenseTeam();
    range *= gFrameTimeScale;
    heading = (MathArcTan2(velocity.mY, velocity.mX) + 0x800000) & 0xFFFFFF;
    if (CatchIsBallNotFreeFlight(p, pBall) == 0) {
        turning = MathAngleDiff(p->mMotion.mFacing, p->mMotion.mUnknown32) > 0x2AAAAA;
        skill = p->mRatings[1] * (1.0f / 255.0f);
        start = _CatchAnim_aStateLists[kind].mUnknownBEC[first];
        end = _CatchAnim_aStateLists[kind].mUnknownBEC[last] + _CatchAnim_aStateLists[kind].mUnknownBFA[last];
        if (skill > 1.0f) {
            skill = 1.0f;
        }
        heightScale = 1.1f - skill * 1.1f;
        heightLimit = 1.159353f;
        sideline = CatchIsNearSidelineFacingOut(p);
        edge = ScrmGetBallSpot().mY + 1.0f;
        if (kind == 1) {
            heightLimit += 0.75f;
        }
        for (i = start; i < end; i++) {
            for (j = 0; j <= 1; j++) {
                int handle;
                int ok;
                int diff;
                float time;
                float reachMax;
                float limit;
                float fall;
                float height;
                float maxDist;
                int angle;
                float dist;
                float score;

                ok = 1;
                switch (j) {
                case 0:
                    mirror = 0;
                    break;
                case 1:
                    mirror = 1;
                    break;
                }
                if (mirror != 0 ? side == 1 : side == 2) {
                    continue;
                }
                handle = (mirror << 31) | (kind << 29);
                handle |= i;
                pItem = CatchAnimGetRecord(handle);
                if (ScrmTestPlayFlag(20) && pItem->mUnknown6[0] == 1) {
                    ok = 0;
                }
                if (state == 4 && pItem->mUnknown6[1] == 1) {
                    ok = 0;
                }
                if (_CatchAnim_bFilterOffensePass != 0 && state == 3 && pItem->mUnknown6[1] == 2 && pItem->mUnknown6[0] != 1 &&
                    p->mIdBytes[2] == ScrmGetOffenseTeam()) {
                    ok = 0;
                }
                if (pItem->mUnknown6[0] == 4 && p->mIdBytes[2] == ScrmGetOffenseTeam()) {
                    ok = 0;
                }
                if (ok == 0) {
                    continue;
                }
                time = pItem->mUnknown20 + delay;
                if (time > range) {
                    continue;
                }
                if (!(filter == 0 || (filter == 1 && pItem->mUnknown4 != 6 && pItem->mUnknown4 != 7) ||
                      (filter == 2 && (pItem->mUnknown4 == 6 || pItem->mUnknown4 == 7)) || filter == 3)) {
                    continue;
                }
                if (!(pItem->mUnknown5 == 2 || pItem->mUnknown5 == 0 || (pItem->mUnknown5 == 1 && sideline == 1) ||
                      (pItem->mUnknown5 == 4 && sideline == 0))) {
                    continue;
                }
                diff = MathAngleDiff(heading,
                                     (facing + PlyrTurnGetAngle(p, 0) + pItem->mUnknown28 + pItem->mUnknown38) & 0xFFFFFF);
                if ((pItem->mUnknown24 == 2 || pItem->mUnknown4 == 6 || pItem->mUnknown4 == 7) &&
                    pItem->mUnknown4 != 5) {
                    reachMax = 1.3f;
                } else {
                    reachMax = 0.55f;
                }
                reachMax = reachMax < Vec2Magnitude(&pItem->mUnknown14) ? reachMax : Vec2Magnitude(&pItem->mUnknown14);
                if (pItem->mUnknown6[0] == 1) {
                    limit = 0.35f;
                    reachMax = 0.75f;
                    if (p->mMotion.mUnknown28 > 0.045f) {
                        continue;
                    }
                } else if (kind == 1) {
                    limit = 0.05f;
                } else {
                    limit = 0.4f;
                }
                if (loose != 0) {
                    limit *= 3.0f;
                } else if (diff >= pItem->mUnknown2C && (pItem->mUnknown6[0] != 1 || pItem->mUnknown20 >= 20.0f)) {
                    continue;
                }
                fall = time * 0.0029814816f;
                landing.mZ = ballPos.mZ + velocity.mZ * time - fall * time * 0.5f;
                height = pItem->mUnknown8.mZ * p->mUnknown768;
                if (pItem->mUnknown14.mZ > heightLimit &&
                    (pItem->mUnknown4 == 3 || pItem->mUnknown4 == 4 || pItem->mUnknown4 == 7)) {
                    height += (pItem->mUnknown14.mZ - heightLimit) * heightScale;
                }
                height = landing.mZ - height;
                if (landing.mZ < 0.0f) {
                    continue;
                }
                if (!((height < 0.0f && height > -limit * 0.5f) || (height >= 0.0f && height < limit))) {
                    continue;
                }
                fall = velocity.mZ - fall;
                if (MathAngleDiff(pItem->mUnknown30, MathArcTan2(fall, Vec2Magnitude(&velocity))) >= pItem->mUnknown34) {
                    continue;
                }
                landing.mX = ballPos.mX + velocity.mX * time;
                landing.mY = ballPos.mY + velocity.mY * time;
                if (landing.mY < ScrmGetGoalLineY() && pItem->mUnknown4 == 5 && kind == 2) {
                    continue;
                }
                if (kind == 1 && ScrmGetDistanceToBounds(&landing) <= 0.75f) {
                    continue;
                }
                Vec2Sub(&reach, &pItem->mUnknown8, &pItem->mUnknown14);
                Vec2Scale(&reach, &reach, p->mUnknown768);
                Vec2Add(&reach, &reach, &pItem->mUnknown14);
                if (pItem->mUnknown6[0] == 1) {
                    angle = heading;
                } else {
                    angle = facing + PlyrTurnGetAngle(p, 0);
                }
                Vec2Rotate(&reach, &reach, angle);
                Vec2Add(&reach, &reach, pPos);
                if (pZone != 0 && loose == 0) {
                    if (fabsf(pZone[0] - reach.mX) >= pZone[3]) {
                        continue;
                    }
                    if (fabsf(pZone[1] - reach.mY) >= pZone[3]) {
                        continue;
                    }
                    if (fabsf(height) >= pZone[3]) {
                        continue;
                    }
                }
                Vec2Sub(&delta, &landing, &reach);
                if (pItem->mUnknown6[1] != 2 && state == 3) {
                    maxDist = Vec2Magnitude(&pItem->mUnknown14) * _CatchAnim_fPassReachScale + 0.55f;
                } else {
                    maxDist = Vec2Magnitude(&pItem->mUnknown14) * 0.25f + reachMax;
                }
                if (special != 0 && lucky != 0 && pItem->mUnknown4 == 5) {
                    maxDist = 4.4f;
                }
                if (loose != 0) {
                    maxDist = 5.0f;
                }
                dist = Vec2Magnitude(&delta);
                if (dist > maxDist) {
                    continue;
                }
                score = (maxDist - dist) * (0.25f / maxDist);
                if (height > 0.0f) {
                    score += 0.4f - height;
                    if (height < 0.05f) {
                        score += 0.13333334f;
                    }
                } else {
                    score += (height + 0.4f) * 0.5f;
                }
                if (diff >= pItem->mUnknown2C) {
                    score -= (float)(diff - pItem->mUnknown2C) * 1.7881394e-08f;
                }
                if (pItem->mUnknown5 == 1) {
                    score += 0.5f;
                }
                if (state == 3 && pItem->mUnknown6[1] != 2) {
                    score += _CatchAnim_fPassScoreBonus;
                }
                if (p->mIdBytes[2] == team) {
                    if (pItem->mUnknown4 == 6 || pItem->mUnknown4 == 7) {
                        score += 0.2f;
                    }
                    if (turning != 0 && pItem->mUnknown6[0] == 4) {
                        score += 0.2f;
                    }
                } else {
                    Vec2InvMagnitude(&pItem->mUnknown14);
                    if (pItem->mUnknown6[0] == 1 && p->mMotion.mUnknown28 < 0.045f) {
                        score += 0.15f;
                    }
                }
                if (pItem->mUnknown4 == 5) {
                    if (reach.mY < edge && p->mIdBytes[2] != team) {
                        ok = 0;
                    }
                    if (state == 3) {
                        ok = 0;
                    }
                    if (ok != 0 && special != 0 && lucky != 0) {
                        score += dist / maxDist * 0.75f;
                    }
                }
                if (p->mMotion.mUnknown28 < 0.045f && pItem->mUnknown6[0] != 1) {
                    ok = 0;
                }
                if (ok != 0) {
                    if (handle != 0x1FFFFFFF) {
                        if (score > best) {
                            bestHandle = handle;
                            best = score;
                        }
                    } else {
                        bestHandle = handle;
                        best = score;
                    }
                }
            }
        }
        if (pBlock != 0) {
            found = 0;
            if (bestHandle != 0x1FFFFFFF) {
                if ((kind == 1 ? pBlock->mUnknown8 : pBlock->mUnknown0) != 0x1FFFFFFF) {
                    if (kind == 1 ? best > pBlock->mUnknown16 : best > pBlock->mUnknown4) {
                        (kind == 1 ? pBlock->mUnknown8 : pBlock->mUnknown0) = bestHandle;
                        (kind == 1 ? pBlock->mUnknown16 : pBlock->mUnknown4) = best;
                    } else if (pItem->mUnknown6[0] != 1) {
                        found = 1;
                    }
                } else {
                    (kind == 1 ? pBlock->mUnknown8 : pBlock->mUnknown0) = bestHandle;
                    (kind == 1 ? pBlock->mUnknown16 : pBlock->mUnknown4) = best;
                }
                pItem = CatchAnimGetRecord(kind == 1 ? pBlock->mUnknown8 : pBlock->mUnknown0);
                if (((kind == 1 ? pBlock->mUnknown16 : pBlock->mUnknown4) > 0.5f && pItem->mUnknown4 == 4) ||
                    ((kind == 1 ? pBlock->mUnknown16 : pBlock->mUnknown4) > 0.5f && pItem->mUnknown6[0] == 1) ||
                    ((kind == 1 ? pBlock->mUnknown16 : pBlock->mUnknown4) > 0.5f &&
                     ((unsigned int)bestHandle >> 29 & 3) == 1) ||
                    ((kind == 1 ? pBlock->mUnknown16 : pBlock->mUnknown4) > 0.5f && pItem->mUnknown6[0] != 1)) {
                    found = 1;
                }
            } else if ((kind == 1 ? pBlock->mUnknown8 : pBlock->mUnknown0) != bestHandle) {
                pItem = CatchAnimGetRecord(kind == 1 ? pBlock->mUnknown8 : pBlock->mUnknown0);
                found = 1;
            }
            if (found == 1) {
                bestHandle = kind == 1 ? pBlock->mUnknown8 : pBlock->mUnknown0;
            } else {
                bestHandle = 0x1FFFFFFF;
            }
        }
    }
    return bestHandle;
}

/* The simpler catch search CatchFindReachAnim and CatchFindLeadInReachAnim use: same record walk and ball flight as
   CatchAnimSearch, scored on reach distance and height error only. */
extern "C" int CatchAnimSearchReach(PlyrInfo_t *p, Vec3_t *pPos, int facing, unsigned char delay,
                           Ball_t *pBall, int first, int last, int filter, unsigned char loose, int kind, int side)
{
    float best = -15.0f;
    int bestHandle;
    Vec3_t velocity;
    Vec3_t ballPos;
    Vec3_t landing;
    Vec3_t reach;
    Vec2_t delta;
    unsigned short end;
    int mirror;
    int heading;
    int sideline;
    unsigned short i;
    unsigned short start;
    int j;
    float skill;
    float heightLimit;
    float heightScale;

    mirror = 0;
    bestHandle = 0x1FFFFFFF;
    BallGetPosition(pBall, &ballPos);
    BallGetVelocity(pBall, &velocity);
    heading = (MathArcTan2(velocity.mY, velocity.mX) + 0x800000) & 0xFFFFFF;
    if (filter != 3) {
        loose = 0;
    }
    if (CatchIsBallNotFreeFlight(p, pBall) == 0) {
        skill = p->mRatings[1] * (1.0f / 255.0f);
        end = _CatchAnim_aStateLists[kind].mUnknownBEC[last] + _CatchAnim_aStateLists[kind].mUnknownBFA[last];
        start = _CatchAnim_aStateLists[kind].mUnknownBEC[first];
        if (skill > 1.0f) {
            skill = 1.0f;
        }
        heightScale = 1.1f - skill * 1.1f;
        heightLimit = 1.159353f;
        sideline = CatchIsNearSidelineFacingOut(p);
        if (kind == 1) {
            heightLimit += 0.75f;
        }
        for (i = start; i < end; i++) {
            for (j = 0; j <= 1; j++) {
                CatchAnimEntry_t *pItem;
                int handle;
                int diff;
                int angle;
                float limit;
                float time;
                float fall;
                float error;
                float dist;
                float reachMax;
                float score;

                switch (j) {
                case 0:
                    mirror = 0;
                    break;
                case 1:
                    mirror = 1;
                    break;
                }
                if (mirror != 0 ? side == 1 : side == 2) {
                    continue;
                }
                handle = (mirror << 31) | (kind << 29) | i;
                pItem = CatchAnimGetRecord(handle);
                if (BallStateGet(pBall, 0) == 4 && pItem->mUnknown6[1] == 1) {
                    continue;
                }
                if (!(filter == 0 || (filter == 1 && pItem->mUnknown4 != 6 && pItem->mUnknown4 != 7) ||
                      (filter == 2 && (pItem->mUnknown4 == 6 || pItem->mUnknown4 == 7)) || filter == 3)) {
                    continue;
                }
                if (!(pItem->mUnknown5 == 2 || pItem->mUnknown5 == 0 || (pItem->mUnknown5 == 1 && sideline == 1) ||
                      (pItem->mUnknown5 == 4 && sideline == 0))) {
                    continue;
                }
                diff = MathAngleDiff(heading, (facing + pItem->mUnknown28 + pItem->mUnknown38) & 0xFFFFFF);
                if (pItem->mUnknown6[0] == 1) {
                    limit = 0.3f;
                    if (p->mMotion.mUnknown28 > 0.045f) {
                        continue;
                    }
                } else {
                    limit = 0.75f;
                }
                if (diff >= pItem->mUnknown2C) {
                    continue;
                }
                time = pItem->mUnknown20 + delay;
                fall = time * 0.0029814816f;
                landing.mZ = ballPos.mZ + velocity.mZ * time - fall * time * 0.5f;
                error = pItem->mUnknown8.mZ * p->mUnknown768;
                if (pItem->mUnknown14.mZ > heightLimit &&
                    (pItem->mUnknown4 == 3 || pItem->mUnknown4 == 4 || pItem->mUnknown4 == 7)) {
                    error += (pItem->mUnknown14.mZ - heightLimit) * heightScale;
                }
                error = fabsf(landing.mZ - error);
                if (loose == 0 && error >= limit) {
                    continue;
                }
                fall = velocity.mZ - fall;
                angle = MathArcTan2(fall, Vec2Magnitude(&velocity));
                if (loose == 0 && MathAngleDiff(pItem->mUnknown30, angle) >= pItem->mUnknown34) {
                    continue;
                }
                landing.mX = ballPos.mX + velocity.mX * time;
                landing.mY = ballPos.mY + velocity.mY * time;
                if (kind == 1 && ScrmGetDistanceToBounds(&landing) <= 0.75f) {
                    continue;
                }
                Vec2Sub(&reach, &pItem->mUnknown8, &pItem->mUnknown14);
                Vec2Scale(&reach, &reach, p->mUnknown768);
                Vec2Add(&reach, &reach, &pItem->mUnknown14);
                Vec2Rotate(&reach, &reach, facing);
                Vec2Add(&reach, &reach, pPos);
                Vec2Sub(&delta, &landing, &reach);
                dist = Vec2Magnitude(&delta);
                reachMax = Vec2Magnitude(&pItem->mUnknown14) * 0.5f;
                if (reachMax < 0.3f) {
                    reachMax = 0.3f;
                }
                if (dist >= reachMax) {
                    continue;
                }
                score = (Vec2Magnitude(&pItem->mUnknown14) * 0.5f - dist) * 0.33333334f;
                if (score > 0.8f) {
                    score = 0.8f;
                }
                if (landing.mZ - pItem->mUnknown8.mZ > 0.0f && error < 0.3f) {
                    score += (0.75f - error) * 2.0f;
                } else {
                    score += 0.75f - error;
                }
                if (diff >= pItem->mUnknown2C) {
                    score -= (float)(diff - pItem->mUnknown2C) * 1.7881394e-08f;
                }
                if (pItem->mUnknown5 == 1) {
                    score += 0.5f;
                }
                if (score > best) {
                    best = score;
                    bestHandle = handle;
                }
            }
        }
    }
    return bestHandle;
}

extern "C" int CatchSyncOnRestore(void *p, int value)
{
    if (value & 1) {
        CatchLoadAnimsForPlayType(((CatchSysState_t *)p)->mUnknown0);
    }
    return 0;
}

extern "C" int CatchIsPlayerEligible(PlyrInfo_t *p)
{
    bool even;

    if (p->mUnknown8 != 0xFF) {
        return 1;
    }
    even = ((p->mId >> 16 & 0xFF) + (p->mId >> 8 & 0xFF)) % 2 == 0;
    if (_Catch_bEvenParity == 0) {
        return !even;
    }
    if (even) {
        return 1;
    }
    return 0;
}

extern "C" void CatchLoadAnimLists(int kind)
{
    switch (kind) {
    case 1:
    case 3:
        StateAnimListSetState(67, 1, 0);
        StateAnimListSetState(225, 1, 1);
        StateAnimListSetState(227, 1, 2);
        break;
    case 0:
    case 2:
        StateAnimListSetState(67, 1, 0);
        break;
    case 4:
        StateAnimListSetState(67, 0, 0);
        StateAnimListSetState(225, 0, 1);
        StateAnimListSetState(227, 0, 2);
        break;
    }
}

extern "C" void CatchSysInit(void)
{
    void *pHandle = SyncStateRegister(0, (void **)&_Catch_pState, sizeof(CatchSysState_t), 0, 0x63746368);
    unsigned char i;

    SyncStateSetCallbacks(pHandle, 0, 0, CatchSyncOnRestore, 0);
    SyncStateGetData(pHandle);
    for (i = 0; i <= 2; i++) {
        _CatchAnim_aStateLists[i].mpUnknownBE8 = 0;
        _CatchAnim_aStateLists[i].mUnknown0 = 0;
    }
    _Catch_bEvenParity = 1;
    SyncStateCommit(pHandle);
}

extern "C" void CatchSysShutdown(void)
{
    _Catch_pState = 0;
    CatchAnimFreeAllMirrorTables();
}

extern "C" void CatchLoadAnimsForPlayType(int value)
{
    if (value == 21) {
        CatchLoadAnimLists(0);
    } else {
        CatchLoadAnimLists(1);
    }
}

extern "C" int CatchFindAnim(PlyrInfo_t *p, Ball_t *pBall, int a, int mode, float range,
                           CatchSearchBlock_t *pBlock, int b, float *c, unsigned char d, unsigned char e)
{
    int result = 0x1FFFFFFF;
    int flags = 0;

    if (CatchIsPlayerEligible(p) != 0) {
        if (e != 0) {
            flags = 2;
        }
        result = CatchAnimSearch(p, &p->mMotion.mPos, p->mMotion.mFacing, 0, pBall, a, mode, range, pBlock, b, c, d, flags, 0);
    }
    return result;
}

extern "C" int CatchFindLeadInAnim(PlyrInfo_t *p, Ball_t *pBall, float range, CatchSearchBlock_t *pBlock, int a,
                           float *b, unsigned char c, int *pOutA, int *pOutB)
{
    PlyrContactCommand_t command;
    unsigned char order[3] = { 1, 2, 3 };
    Vec3_t end;
    unsigned char key;
    int extra = 0;
    int index;
    int angle;
    int value = -1;
    int result = 0x1FFFFFFF;
    int last = 0x1FFFFFFF;
    unsigned char i;
    unsigned char j;

    if (CatchIsPlayerEligible(p) != 0) {
        *pOutA = value;
        if (__builtin_fabsf(p->mMotion.mPos.mY) < ScrmGetGoalLineY() - 5.0f) {
            order[0] = 2;
            order[1] = 1;
            order[2] = 3;
        } else if (p->mIdBytes[2] == ScrmGetDefenseTeam()) {
            order[0] = 3;
            order[1] = 2;
            order[2] = 1;
        }
        if (pBlock != 0) {
            last = pBlock->mUnknown8;
        }
        for (i = 0; i <= 2; i++) {
            for (j = 0; j <= 1; j++) {
                unsigned char flags;
                int kind;

                p->mUnknown1008.mUnknown0 = order[i];
                if (j == 1) {
                    PlyrContactCommandInit(&command, p, 0, 0, 0, 0xE0, 1);
                } else {
                    PlyrContactCommandInit(&command, p, 0, 0, 0, 0xE0, 0);
                }
                value = PlyrAnimPickWallAnim(p, &command, &extra, &index);
                if (value == -1) {
                    continue;
                }
                PlyrContactGetAnimEnd(0xE0, index, &command, p, (Vec3_t *)&p->mUnknown1160.mUnknown16,
                            p->mUnknown1160.mUnknown12Word, &end, &angle, &key);
                flags = 1;
                if (command.mUnknown62 != 0) {
                    flags = 2;
                }
                switch (p->mUnknown1008.mUnknown0) {
                case 2:
                    kind = 5;
                    break;
                case 3:
                    kind = 6;
                    break;
                case 1:
                    kind = 4;
                    break;
                default:
                    kind = 4;
                    break;
                }
                result = CatchAnimSearch(p, &end, angle, key + _CatchAnim_uExtraDelay, pBall, kind, kind, range, pBlock, a, b, c, 1,
                                     flags);
                if (pBlock != 0) {
                    if (pBlock->mUnknown8 == last) {
                        value = pBlock->mUnknown12;
                    } else {
                        pBlock->mUnknown12 = value;
                        last = pBlock->mUnknown8;
                    }
                }
                if (result != 0x1FFFFFFF) {
                    break;
                }
            }
            if (result != 0x1FFFFFFF) {
                break;
            }
        }
        if (result != 0x1FFFFFFF) {
            *pOutB = extra;
            *pOutA = value;
        }
    }
    return result;
}

extern "C" void CatchFindReachAnim(PlyrInfo_t *p, Ball_t *pBall, int a, int mode, int b, unsigned char d, unsigned char e)
{
    unsigned char flags = 0;
    int facing;
    int angle;
    Vec3_t delta;

    if (e != 0) {
        flags = 2;
    }
    if (CatchAnimSearchReach(p, &p->mMotion.mPos, p->mMotion.mFacing, 0, pBall, a, mode, b, d, flags, 0) != 0x1FFFFFFF) {
        return;
    }
    facing = p->mMotion.mFacing;
    BallGetLandingPoint(pBall, &delta);
    Vec2Sub(&delta, &delta, &p->mMotion.mPos);
    angle = MathArcTan2(delta.mY, delta.mX);
    if (MathAngleDiff(p->mMotion.mFacing, angle) <= 0xAAAA9) {
        p->mMotion.mFacing = angle & 0xFFFFFF;
    } else {
        angle = (angle - p->mMotion.mFacing) & 0xFFFFFF;
        if (angle <= 0x7FFFFF) {
            p->mMotion.mFacing = (p->mMotion.mFacing + 0xAAAAA) & 0xFFFFFF;
        } else {
            p->mMotion.mFacing = (p->mMotion.mFacing - 0xAAAAA) & 0xFFFFFF;
        }
    }
    p->mpUnknown796->mUnknown8 = p->mMotion.mFacing;
    if (CatchAnimSearchReach(p, &p->mMotion.mPos, p->mMotion.mFacing, 0, pBall, a, mode, b, d, flags, 0) == 0x1FFFFFFF) {
        p->mMotion.mFacing = facing;
        p->mpUnknown796->mUnknown8 = facing;
        CatchFindAnim(p, pBall, a, mode, 120.0f, 0, b, 0, d, e);
    }
}

extern "C" int CatchFindLeadInReachAnim(PlyrInfo_t *p, Ball_t *pBall, unsigned char b, int *pOutA, int *pOutB)
{
    PlyrContactCommand_t command;
    int value = -1;
    unsigned char order[3] = { 1, 2, 3 };
    Vec3_t end;
    unsigned char key;
    int extra = 0;
    int index;
    int angle;
    int result = 0x1FFFFFFF;
    unsigned char i;
    unsigned char j;

    *pOutA = -1;
    if (__builtin_fabsf(p->mMotion.mPos.mY) < ScrmGetGoalLineY() - 5.0f) {
        order[0] = 2;
        order[1] = 1;
        order[2] = 3;
    } else if (p->mIdBytes[2] == ScrmGetDefenseTeam()) {
        order[0] = 3;
        order[1] = 2;
        order[2] = 1;
    }
    for (i = 0; i <= 2; i++) {
        for (j = 0; j <= 1; j++) {
            unsigned char flags;
            int kind;

            PlyrContactCommandInit(&command, p, 0, 0, 0, 0xE0, j == 1);
            p->mUnknown1008.mUnknown0 = order[i];
            value = PlyrAnimPickWallAnim(p, &command, &extra, &index);
            if (value == -1) {
                continue;
            }
            PlyrContactGetAnimEnd(0xE0, index, &command, p, (Vec3_t *)&p->mUnknown1160.mUnknown16,
                        p->mUnknown1160.mUnknown12Word, &end, &angle, &key);
            flags = 1;
            if (command.mUnknown62 != 0) {
                flags = 2;
            }
            switch (p->mUnknown1008.mUnknown0) {
            case 2:
                kind = 5;
                break;
            case 3:
                kind = 6;
                break;
            case 1:
                kind = 4;
                break;
            default:
                kind = 4;
                break;
            }
            result = CatchAnimSearchReach(p, &end, angle, key + _CatchAnim_uExtraDelay, pBall, kind, kind, 3, b, 1, flags);
            if (result != 0x1FFFFFFF) {
                break;
            }
        }
        if (result != 0x1FFFFFFF) {
            break;
        }
    }
    if (result == 0x1FFFFFFF) {
        result = CatchFindLeadInAnim(p, pBall, 120.0f, 0, 3, 0, b, &value, &extra);
    }
    if (result != 0x1FFFFFFF) {
        *pOutA = value;
        *pOutB = extra;
    }
    return result;
}

extern "C" int CatchStartAnim(PlyrInfo_t *p, int handle, int kind)
{
    PlyrStateMsg_t message;
    unsigned char high;
    unsigned char low;
    int result;

    if (!(p->mFlags & 0x800)) {
        float blend;
        int value;
        AnimChannel_t *pRecords;
        float duration;
        int index;
        unsigned short key;
        unsigned short group;
        unsigned short entry;

        p->mUnknown512.mUnknown14 = 0;
        _Catch_pState->mUnknown4.mUnknown0 = p->mpUnknown796->mUnknown8;
        _Catch_pState->mUnknown4.mUnknown4 = 0.0f;
        _Catch_pState->mUnknown4.mUnknown8 = 0.0f;
        _Catch_pState->mUnknown4.mUnknownC = 0.0f;
        _Catch_pState->mUnknown4.mUnknown10 = 0.0f;
        _Catch_pState->mUnknown4.mUnknown14 = 0;
        duration = CatchAnimComputeTiming(p, handle, BallGet(kind), &blend, &value);
        index = (handle >> 29) & 3;
        group = _CatchAnim_aStateLists[index].mUnknown8[handle & 0x1FFFFFFF].mUnknown2;
        key = _CatchAnim_aStateLists[index].mUnknown8[handle & 0x1FFFFFFF].mUnknown0;
        p->mFlags &= ~4;
        p->mUnknown1011 = key >> 8;
        p->mUnknown1008.mUnknown1 = group >> 8;
        p->mUnknown1008.mUnknown0 = group;
        p->mUnknown1008.mUnknown2 = key;
        if (_CatchAnim_aStateLists[index].mUnknown8[handle & 0x1FFFFFFF].mpUnknown4->mUnknown14.mZ > 1.159353f) {
            unsigned char type = _CatchAnim_aStateLists[index].mUnknown8[handle & 0x1FFFFFFF].mpUnknown4->mUnknown4;

            if (type == 3 || type == 4 || type == 7) {
                float rating = p->mRatings[1] * (1.0f / 255.0f);
                float maxScale = 1.0f;
                float scale;

                // FAKEMATCH: dead increment of type (unused after this test); the
                // branch keeps the rating-to-scale copy in its own block.
                if (rating != duration) {
                    type++;
                }
                scale = rating;
                if (scale > maxScale) {
                    scale = maxScale;
                }
                p->mUnknown772 = scale * 1.1f;
            }
        }
        p->mUnknown9[0] = 1;
        AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, _CatchAnim_aStateLists[index].mUnknown0, 1.0f, p);
        pRecords = p->mpUnknown800;
        entry = AnimChanGetStateChannelByIndex(p->mpUnknown796, pRecords, _CatchAnim_aStateLists[index].mUnknown0, 0);
        if (handle < 0) {
            AnimChanSetMirrored(&pRecords[entry], AnimChanIsMirrored(&pRecords[entry]) == 0);
        }
        pRecords[entry].mUnknown2C = duration;
        AnimSeqSetSpeed(&pRecords[entry].mUnknown4C, blend);
        p->mpUnknown800[entry].mUnknownC = _Catch_pState->mUnknown4.mUnknown0;
        memset(&message, 0, sizeof(PlyrStateMsg_t));
        message.mId = 28;
        CatchAnimPackHandle(kind, handle, &high, &low);
        message.mUnknown1[0] = high;
        message.mUnknown1[1] = low;
        message.mUnknown1[2] = value >> 16;
        if (p->mpState->mId == 28) {
            PlyrStateQueueReplaceHead(0, p->mpState, &message, p);
        } else {
            PlyrStateQueuePush(0, p->mpState, &message, p);
        }
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

extern "C" int CatchStartLeadInAnim(PlyrInfo_t *p, int handle, int b, int c, int kind)
{
    PlyrStateMsg_t message;
    unsigned char high;
    unsigned char low;
    int result;

    if (p->mFlags & 0x800) {
        result = 0;
    } else {
        p->mUnknown512.mUnknown14 = 0;
        p->mFlags &= ~4;
        PlyrAnimStartStateWithArgs(p, 224, b, c, handle < 0);
        memset(&message, 0, sizeof(PlyrStateMsg_t));
        message.mId = 28;
        CatchAnimPackHandle(kind, handle, &high, &low);
        message.mUnknown1[0] = high;
        message.mUnknown1[1] = low;
        message.mUnknown1[2] = 0;
        PlyrStateQueuePush(0, p->mpState, &message, p);
        result = 1;
    }
    return result;
}

extern "C" void CatchResetHeightBoost(PlyrInfo_t *p)
{
    p->mUnknown772 = 1.0f;
}

extern "C" float CatchAnimGetTime(int handle)
{
    return _CatchAnim_aStateLists[(handle >> 29) & 3].mUnknown8[handle & 0x1FFFFFFF].mpUnknown4->mUnknown20;
}

extern "C" int CatchAnimGetSide(int handle)
{
    CatchAnimEntry_t *p = _CatchAnim_aStateLists[(handle >> 29) & 3].mUnknown8[handle & 0x1FFFFFFF].mpUnknown4;
    int result;

    if (handle < 0) {
        result = CatchAnimMirrorSide(p->mUnknown24);
    } else {
        result = p->mUnknown24;
    }
    return result;
}

extern "C" int CatchAnimGetAngle(int handle)
{
    CatchAnimEntry_t *p = _CatchAnim_aStateLists[(handle >> 29) & 3].mUnknown8[handle & 0x1FFFFFFF].mpUnknown4;

    if (handle < 0) {
        CatchAnimMirrorAngle(p->mUnknown38);
    }
    return p->mUnknown38;
}

extern "C" int CatchAnimStateUpdate(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries,
                           PlyrInfo_t *p, unsigned int phase)
{
    CatchAnimStateData_t *pBlock = (CatchAnimStateData_t *)AnimStGetStateData(p->mpUnknown792, key);
    unsigned short animation;
    unsigned short value;

    switch (phase) {
    case 0:
    case 1:
        *pBlock = _Catch_pState->mUnknown4;
        animation = p->mUnknown1008.mUnknown0 | p->mUnknown1008.mUnknown1 << 8;
        value = p->mUnknown1008.mUnknown2 | p->mUnknown1011 << 8;
        pBlock->mUnknown20 = AnimChanStartAnim(pRecord, pEntries, value, animation, key, p, 1.0f);
        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        AnimMomentumInit(&pBlock->mUnknown24, p, _Catch_pState->mUnknown4.mUnknown20);
        break;
    case 2:
        if (AnimStGetCurrentState(p->mpUnknown792) == key) {
            pBlock->mUnknown4 += 1.0f;
            pBlock->mUnknown10 += 1.0f;
            if (!(pBlock->mUnknown4 > pBlock->mUnknown8)) {
                p->mMotion.mFacing = (p->mMotion.mFacing + pBlock->mUnknown14) & 0xFFFFFF;
                p->mpUnknown796->mUnknown8 = p->mMotion.mFacing;
            } else {
                pEntries[pBlock->mUnknown20].mUnknown2C = 1.0f;
            }
            if (!(pBlock->mUnknown10 > pBlock->mUnknownC)) {
                Vec3_t pos;
                Vec3_t delta;

                delta.mX = pBlock->mUnknown18;
                delta.mY = pBlock->mUnknown1C;
                delta.mZ = 0.0f;
                Vec3Add(&pos, &p->mMotion.mPos, &delta);
                if (AssignIsPathClear(p, 0, &pos, 0, 0.5f, 0.5f, 0, 0)) {
                    p->mMotion.mPos.mX += pBlock->mUnknown18;
                    p->mMotion.mPos.mY += pBlock->mUnknown1C;
                }
            }
            AnimMomentumUpdate(&pBlock->mUnknown24, p);
        }
        break;
    }
    return 0;
}

extern "C" int CatchAnimGetType(int handle)
{
    return _CatchAnim_aStateLists[(handle >> 29) & 3].mUnknown8[handle & 0x1FFFFFFF].mpUnknown4->mUnknown4;
}

extern "C" int CatchAnimIsSidelineRecord(int handle)
{
    return _CatchAnim_aStateLists[(handle >> 29) & 3].mUnknown8[handle & 0x1FFFFFFF].mpUnknown4->mUnknown5 == 1;
}

extern "C" int CatchAnimIsSpecialRecord(int handle)
{
    return 0;
}

extern "C" void CatchAnimUnpackHandle(int high, int low, void *pKind, int *pHandle)
{
    unsigned short value;

    if (pKind == 0 || pHandle == 0) {
        return;
    }
    value = (high << 8) | low;
    *(unsigned char *)pKind = 0;
    *pHandle = 0;
    *(unsigned char *)pKind = value >> 14;
    *pHandle = value & 0x7FF;
    if (value & 0x2000) {
        *pHandle |= 0x80000000;
    }
    *pHandle |= ((value >> 11) & 3) << 29;
}

extern "C" CatchAnimEntry_t *CatchAnimGetRecord(int ref)
{
    CatchAnimEntry_t *p;
    int index = ref & 0x1FFFFFFF;
    unsigned int record = (unsigned int)ref >> 29 & 3;

    if (ref < 0) {
        p = &_CatchAnim_aStateLists[record].mpUnknownBE8[index];
    } else {
        p = _CatchAnim_aStateLists[record].mUnknown8[index].mpUnknown4;
    }
    return p;
}

extern "C" int CatchIsInCatchAnim(PlyrInfo_t *p)
{
    switch (AnimStGetCurrentState(p->mpUnknown792)) {
    case 67:
    case 224:
    case 225:
    case 226:
    case 227:
        return 1;
    }
    return 0;
}

extern "C" void CatchToggleParity(void)
{
    _Catch_bEvenParity = !_Catch_bEvenParity;
}

extern "C" int CatchCanUseLeadIn(PlyrInfo_t *p)
{
    float distance;
    int result = ScrmGetDistanceToBounds(&p->mMotion.mPos) <= 5.0f;

    BallGetLandingTime(BallGetCurrent(), &distance);
    if (distance < 40.0f) {
        result = 0;
    }
    if (p->mUnknown8 == 0xFF && p->mRatings[0] <= 59) {
        result = 0;
    }
    return result;
}

extern "C" int PlyrRollContestedCatch(PlyrInfo_t *p)
{
    float distance = 1000.0f;
    int result = 0;
    int team = p->mIdBytes[2] ^ 1;
    int base = GameSkillAdjustContestedCatch(p, 70);
    signed char bonus;
    short chance;
    short rating;

    AssignFindNearestPlayer(p, team, 0, ScrmGetTeamPlayerCount(team), &distance, 1);
    if (ScrmGetDown() == 4) {
        bonus = (distance - 10.0f) * 20.0f;
    } else {
        bonus = (distance - 10.0f) * 10.0f;
    }
    chance = base + bonus;
    if (p->mIdBytes[2] == ScrmGetOffenseTeam()) {
        rating = p->mRatings[3];
    } else {
        rating = p->mRatings[8];
    }
    signed char adjust = (rating - 128) * 0.25f;
    chance = chance + adjust;
    if (chance > (signed char)SyncRandGetRange(0, 100)) {
        result = 1;
    }
    return result;
}

extern "C" void CatchResetSearch(void *p)
{
    if (p != 0) {
        ((int *)p)[2] = ((int *)p)[0] = 0x1FFFFFFF;
    }
}
