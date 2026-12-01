// PlyrContactQuery.cpp: searching for contact plays and starting them.


extern "C" int _PlyrContactFilterKind0(Object_80039F5C *p)
{
    int result = 0;

    switch (p->mpState->mId) {
    case 16:
        if (fn_80114DE0(p) != 0) {
            result = 1;
        } else {
            result = (p->mFlags >> 19) & 1;
        }
        break;
    case 17:
        break;
    case 32:
        if (p->mUnknown1032 == 6 && p->mUnknown344 != 0) {
            result = 1;
        }
        break;
    default:
        result = 1;
        break;
    }
    return result;
}

extern "C" int _PlyrContactFilterKind1(Object_80039F5C *p)
{
    int result = 0;
    int check = 0;

    switch (p->mpState->mId) {
    case 16:
        if (fn_80114DE0(p) != 0) {
            result = 1;
        } else {
            result = (p->mFlags >> 19) & 1;
        }
        break;
    case 17:
        break;
    case 32:
        if (p->mUnknown1032 == 6 && p->mUnknown344 != 0) {
            result = 1;
            check = 1;
        }
        break;
    default:
        result = 1;
        if (AssignEngageIsEngaged(p) != 0) {
            check = 1;
        }
        break;
    }
    if (check && p->mIdBytes[2] == ScrmGetDefenseTeam()) {
        Object_80039F5C *pCarrier = BallGetCurrentHolder();

        if (pCarrier != 0) {
            Object_80039F5C *pTarget = PlyrRefGetPlayer(&p->mUnknown1036);

            if (pTarget != 0) {
                Delta_800CC6A8 delta;
                Delta_800CC6A8 carrierDelta;
                int angle;

                Vec2Sub(&delta, &p->mMotion.mPos, &pTarget->mMotion.mPos);
                angle = MathArcTan2(delta.mY, delta.mX);
                Vec2Sub(&carrierDelta, &pCarrier->mMotion.mPos, &pTarget->mMotion.mPos);
                if (MathAngleDiff(angle, MathArcTan2(carrierDelta.mY, carrierDelta.mX)) > 0x4E38E3) {
                    result = 0;
                }
            }
        }
    }
    return result;
}

extern "C" int _PlyrContactFilterKind2(Object_80039F5C *p)
{
    int result = 0;

    switch (p->mpState->mId) {
    case 10:
    case 11:
    case 12:
    case 15:
    case 16:
        break;
    case 57:
        result = LooseBallIsIdle(p);
        break;
    case 17:
        if (PlyrHitGetOpponent(p) != 0) {
            result = 1;
        }
        break;
    case 32:
        if (p->mUnknown1032 == 6) {
            if (p->mUnknown344 != 0) {
                result = 1;
            }
        } else if (p->mUnknown1032 == 7) {
            result = 1;
        }
        break;
    default:
        result = 1;
        break;
    }
    if (AnimStGetCurrentState(p->mpUnknown792) == 185) {
        result = 0;
    }
    if (PlyrContactIsPending(p) != 0) {
        result = 0;
    }
    return result;
}

extern "C" int _PlyrContactFilterKind3(Object_80039F5C *p)
{
    int result = 0;

    switch (p->mpState->mId) {
    case 17:
        result = fn_80113BCC(p);
        break;
    case 16:
        if (fn_80114DE0(p) != 0) {
            result = 1;
        } else {
            result = (p->mFlags >> 19) & 1;
        }
        break;
    case 32:
        if (p->mUnknown1032 == 6 && p->mUnknown344 != 0) {
            result = 1;
        }
        break;
    default:
        result = 1;
        break;
    }
    return result;
}

/* Group tests of PlyrContactQueryFilter, indexed by kind. */
static int (*const _PlyrContact_apFilterFuncs[4])(Object_80039F5C *p) = {
    _PlyrContactFilterKind0,
    _PlyrContactFilterKind1,
    _PlyrContactFilterKind2,
    _PlyrContactFilterKind3,
};

extern "C" int PlyrContactQueryFilter(Group_800CC98C *pGroup, int index)
{
    int (*pCallback)(Object_80039F5C *p) = _PlyrContact_apFilterFuncs[index];
    int result = 0;
    unsigned short i;

    if (pCallback(pGroup->mpUnknown0) != 0 && pCallback(pGroup->mpUnknown4Entries[0]) != 0) {
        result = 1;
        for (i = 0; i <= 6; i++) {
            if (pGroup->mpUnknown4Entries[i] != 0 && i != 0 && _PlyrContact_apFilterFuncs[index](pGroup->mpUnknown4Entries[i]) == 0) {
                pGroup->mpUnknown4Entries[i] = 0;
            }
        }
    }
    return result;
}

extern "C" void PlyrContactPlayGetEntry(PlyrContactSet_t *pSet, PlyrContactEntry_t **pOut, int kind, int index)
{
    unsigned short a;
    unsigned short b;
    unsigned int i;

    *pOut = 0;
    a = 0;
    b = 0;
    for (i = 0; i < pSet->mCount; i++) {
        if (pSet->mEntries[i].mUnknown2 == 0) {
            if (a == index && kind == 0) {
                *pOut = &pSet->mEntries[i];
                break;
            }
            a++;
        } else {
            if (b == index && kind == 1) {
                *pOut = &pSet->mEntries[i];
                break;
            }
            b++;
        }
    }
}

extern "C" void PlyrContactPlayFindEntry(PlyrContactSet_t *pSet, PlyrContactEntry_t **pOut, int kind, int key)
{
    unsigned int i;
    *pOut = 0;
    for (i = 0; i < pSet->mCount; i++) {
        if (pSet->mEntries[i].mUnknown2 == 0) {
            if (pSet->mEntries[i].mUnknown16 == key && kind == 0) {
                *pOut = &pSet->mEntries[i];
                break;
            }
        } else if (pSet->mEntries[i].mUnknown16 == key && kind == 1) {
            *pOut = &pSet->mEntries[i];
            break;
        }
    }
}

extern "C" int PlyrContactPlayCountEntries(PlyrContactSet_t *pSet, int kind)
{
    unsigned short second = 0;
    unsigned short first = 0;
    unsigned int i;

    for (i = 0; i < pSet->mCount; i++) {
        if (pSet->mEntries[i].mUnknown2 == 0) {
            first++;
        } else {
            second++;
        }
    }
    if (kind == 0) {
        return first;
    }
    return second;
}

extern "C" int PlyrContactPlayTestAngle(Group_800CC98C *pGroup, PlyrContactPlay_t *pPlay)
{
    int result = 0;
    int angle;

    if (pGroup->mUnknown57 != 0) {
        angle = (pPlay->mpUnknown16->mUnknown4 - pPlay->mpUnknown20->mUnknown4) & 0xFFFFFF;
    } else {
        angle = (pPlay->mpUnknown20->mUnknown4 - pPlay->mpUnknown16->mUnknown4) & 0xFFFFFF;
    }
    if (MathAngleDiff(angle, (pPlay->mUnknown24 - pPlay->mUnknown28) & 0xFFFFFF) < pGroup->mUnknown36) {
        result = 1;
    }
    if (result == 0) {
        if (MathAngleDiff(angle, (pPlay->mUnknown32 - pPlay->mUnknown36) & 0xFFFFFF) < pGroup->mUnknown36) {
            result = 1;
        }
        if (result == 0) {
            if (MathAngleDiff(angle, (pPlay->mUnknown24 - pPlay->mUnknown36) & 0xFFFFFF) < pGroup->mUnknown36) {
                result = 1;
            }
            if (result == 0) {
                if (MathAngleDiff(angle, (pPlay->mUnknown32 - pPlay->mUnknown28) & 0xFFFFFF) < pGroup->mUnknown36) {
                    result = 1;
                }
            }
        }
    }
    return result;
}

extern "C" int PlyrContactPlayTestDistance(Group_800CC98C *p, PlyrContactPlay_t *pPlay)
{
    Delta_800CC6A8 delta;
    Delta_800CC6A8 point;
    Delta_800CC6A8 extra;
    Vec2Sub(&delta, &pPlay->mPoint0, &pPlay->mPoint8);
    Vec2Rotate(&delta, &delta, 0x1000000 - pPlay->mUnknown28);
    int result = 0;
    float distance = Vec2Magnitude(&delta);
    int angle = MathArcTan2(delta.mY, delta.mX);
    point = pPlay->mpUnknown20->mUnknown8;
    if (p->mUnknown57) point.mY = -point.mY;
    float limit = Vec2Magnitude(&point);
    int pointAngle = MathArcTan2(point.mY, point.mX);
    if (!(distance >= limit + p->mUnknown44)) {
        if (MathAngleDiff(angle, pointAngle) <= 0x155554) {
            if (p->mUnknown56 != 0) {
                Vec2Sub(&extra, &point, &pPlay->mpUnknown16->mUnknown8);
                float a = Vec2MagnitudeSqr(&delta);
                if (!(a > Vec2MagnitudeSqr(&extra))) result = 1;
            } else {
                result = 1;
            }
        }
        angle = MathArcTan2(delta.mY, delta.mX);
        pointAngle = MathArcTan2(point.mY, point.mX);
        if (MathAngleDiff(angle, pointAngle) > (int)(_PlyrContactCmd_fPlayAngle * 46603.37890625f)) result = 0;
    }
    return result;
}

extern "C" int PlyrContactPlayTestNodes(Group_800CC98C *pGroup, PlyrContactPlay_t *pPlay)
{
    int result = 0;
    int a = pPlay->mpUnknown16->mUnknown3;
    int b = pPlay->mpUnknown20->mUnknown3;

    if (pPlay->mUnknown41 == 2) {
        result = a == 5;
    } else if (pGroup->mUnknown52Unsigned == 175) {
        result = 1;
    } else if (a != 5) {
        switch (pPlay->mUnknown40) {
        case 2:
            if (b == 3) {
                result = 1;
                break;
            }
        case 1:
            if (b == 2) {
                result = 1;
            }
            break;
        case 0:
            switch (pGroup->mUnknown52Unsigned) {
            case 93:
            case 94:
                result = 1;
                break;
            default:
                if (b != 2 && b != 3) {
                    result = 1;
                }
                break;
            }
            break;
        default:
            result = 0;
            break;
        }
    }
    return result;
}

extern "C" int PlyrContactPlayHitsWall(Group_800CC98C *p, Command_800CEE74 *pRecord, Vector_80039F5C *pPoint, int angle)
{
    StateAnimList_t table;
    Vector_80039F5C start;
    Vector_80039F5C end;
    unsigned char value;
    int outAngle;
    FieldPoint_t a;
    FieldPoint_t b;
    Object_80039F5C *pA;
    PlyrContactPlay_t *pPlay;
    LevelWall_t *pRows;
    unsigned int count;
    unsigned char index;
    unsigned char i;
    int result = 0;

    AnimFileGetStateAnimList(1, pRecord->mUnknown60, &table.mTable);
    pA = p->mpUnknown0;
    pPlay = (PlyrContactPlay_t *)AnimFileGetStateData(pRecord->mUnknown60, pA->mpUnknown796->mUnknown2);
    for (index = 0; index < pPlay->mSet.mCount; index++) {
        if (table.mTable.mEntries[index].mpInfo->mUnknown52 == 1) {
            break;
        }
    }
    start.mX = pA->mMotion.mPos.mX;
    start.mY = pA->mMotion.mPos.mY;
    start.mZ = pA->mMotion.mPos.mZ;
    PlyrContactGetAnimEnd(pRecord->mUnknown60, index, pRecord, pA, pPoint, angle, &end, &outAngle, &value);
    count = (unsigned char)LevelGetData()->mUnknown136;
    pRows = LevelGetData()->mUnknown140;
    for (i = 0; i < count; i++, pRows++) {
        LevelGetWallBase(pRows, &a, &b);
        if (PlayerActionSegmentsCross(&start, &end, &a, &b)) {
            result = 1;
            break;
        }
    }
    return result;
}

extern "C" int PlyrContactPlayPlaceAtWall(Group_800CC98C *p, PlyrContactPlay_t *pPlay, int key)
{
    Object_80039F5C *pA = p->mpUnknown0;
    Object_80039F5C *pB = p->mpUnknown4;
    Delta_800CC6A8 point;
    int angle;
    PlyrContactNodeToWorld(pPlay->mpUnknown20, &point, &angle, pA, p->mUnknown57);
    Vector_80039F5C resultPoint;
    Command_800CEE74 record;
    PlyrContactCommandInit(&record, pA, pB, &point, angle, key, p->mUnknown57);
    int resultAngle;
    int result = 0;
    if (PlyrContactCommandHitWall(p, &record, &resultPoint, &resultAngle)) {
        pA->mUnknown1160.mUnknown16 = resultPoint.mX;
        pA->mUnknown1160.mUnknown20 = resultPoint.mY;
        pA->mUnknown1160.mUnknown12Word = resultAngle;
        result = 1;
    }
    return result;
}

extern "C" int PlyrContactIsOutsideSpan(Delta_800CC6A8 *pA, Delta_800CC6A8 *pB, Delta_800CC6A8 *pC)
{
    float a = pA->mX - pC->mX;
    float b = pB->mX - pC->mX;
    int result = 0;
    if (!(a * b <= 0.0f) && !(__builtin_fabsf(a) <= _PlyrContact_fSpanMargin) && __builtin_fabsf(b) > _PlyrContact_fSpanMargin) {
        result = 1;
    } else {
        a = pA->mY - pC->mY;
        b = pB->mY - pC->mY;
        if (!(a * b <= 0.0f) && !(__builtin_fabsf(a) <= _PlyrContact_fSpanMargin) && !(__builtin_fabsf(b) <= _PlyrContact_fSpanMargin)) {
            result = 1;
        }
    }
    return result;
}

extern "C" int PlyrContactPlayIsValid(Group_800CC98C *pGroup, PlyrContactPlay_t *pPlay, int a)
{
    int result = 0;

    if (PlyrContactPlayTestNodes(pGroup, pPlay) != 0 && PlyrContactPlayTestAngle(pGroup, pPlay) != 0 && PlyrContactPlayTestDistance(pGroup, pPlay) != 0) {
        result = 1;
    }
    if (result != 0 && pGroup->mUnknown59 != 0) {
        result = PlyrContactPlayPlaceAtWall(pGroup, pPlay, a);
    }
    return result;
}

extern "C" int PlyrContactIsShallowPath(int mode, Object_80039F5C *p)
{
    int result = 0;
    if (mode == 1) {
        Record_800EA284 *pRecord = p->mpUnknown3092->mpUnknown32;
        if (!(pRecord->mUnknown8 >= 1.5f)) {
            float distance = Vec2Distance(&pRecord->mUnknown32, &pRecord->mUnknown16);
            if (!(distance <= 0.0f)) {
                result = MathArcTan(__builtin_fabsf(pRecord->mUnknown32.mZ - pRecord->mUnknown16.mZ) / distance) <= 0x18E38E;
            }
        }
    }
    return result;
}

extern "C" int PlyrContactRatePath(int mode, Object_80039F5C *p)
{
    int result = 0;
    if (PlyrContactIsShallowPath(mode, p)) {
        result = 2;
        if (!(p->mpUnknown3092->mpUnknown32->mUnknown8 >= 1.2f)) result = 1;
    }
    return result;
}

extern "C" PlyrContactPlay_t *PlyrContactFindPlay(Group_800CC98C *p, PlyrContactPlay_t *pOut, unsigned short *pKey)
{
    PlyrContactPlayers_t selected;
    PlyrContactPlayers_t available;
    PlyrContactCandidate_t candidates[12];
    Object_80039F5C *pA = p->mpUnknown0;
    PlyrContactPlay_t *result = 0;
    unsigned int i;
    unsigned short count = 0;
    unsigned short key;
    int complete = 0;
    Table_80089904 *pTable;

    pOut->mPoint8.mX = pA->mMotion.mPos.mX;
    pOut->mPoint8.mY = pA->mMotion.mPos.mY;
    pOut->mUnknown28 = pA->mMotion.mFacing;
    pOut->mUnknown36 = pOut->mUnknown28 + PlyrTurnGetAngle(pA, 0);
    pTable = AnimStGetStateAnimList(pA->mpUnknown796->mUnknown2, p->mUnknown52Unsigned);
    pOut->mUnknown41 = PlyrContactGetWallKind(pA);
    for (i = 0; i < pTable->mCount; i++) {
        Info_80089904 *pInfo;
        unsigned short id;
        PlyrContactPlay_t *pPlay;
        unsigned short size;
        unsigned short slot;

        if (p->mUnknown55 != 255 && p->mUnknown55 != i) {
            continue;
        }
        pInfo = pTable->mEntries[i].mpInfo;
        if (p->mUnknown54 != 255 && p->mUnknown54 != pInfo->mValue) {
            continue;
        }
        key = pTable->mEntries[i].mUnknown0;
        id = pTable->mEntries[i].mUnknown2 & 0x7FFF;
        pPlay = (PlyrContactPlay_t *)AnimFileGetStateData(id, pA->mpUnknown796->mUnknown2);
        size = PlyrContactPlayCountEntries(&pPlay->mSet, 0);
        if (size > 1) {
            PlyrContactPlayFindEntry(&pPlay->mSet, &pOut->mpUnknown16, 1, 1);
        } else {
            PlyrContactPlayGetEntry(&pPlay->mSet, &pOut->mpUnknown16, 1, 0);
        }
        memset(&selected, 0, sizeof(selected));
        available = *(PlyrContactPlayers_t *)p->mpUnknown4Entries;
        for (slot = 0; slot < size; slot++) {
            unsigned short n;

            complete = 0;
            if (size > 1) {
                PlyrContactPlayFindEntry(&pPlay->mSet, &pOut->mpUnknown20, 0, (unsigned char)(slot + 1));
            } else {
                PlyrContactPlayGetEntry(&pPlay->mSet, &pOut->mpUnknown20, 0, slot);
            }
            for (n = 0; n <= 6; n++) {
                Object_80039F5C *pB = available.mPlayers[n];

                if (pB == 0) {
                    continue;
                }
                if (p->mUnknown52Unsigned == 247 && slot == 0 && PlyrHitGetOpponent(pA) != pB) {
                    continue;
                }
                pOut->mPoint0.mX = pB->mMotion.mPos.mX;
                pOut->mPoint0.mY = pB->mMotion.mPos.mY;
                pOut->mUnknown24 = pB->mMotion.mFacing;
                pOut->mUnknown32 = pOut->mUnknown24 + PlyrTurnGetAngle(pB, 0);
                if (pB->mpState->mId == 12 || pB->mpState->mId == 94) {
                    pOut->mUnknown40 = PlyrContactRatePath(p->mUnknown58, pB);
                } else {
                    pOut->mUnknown40 = 0;
                }
                if (PlyrContactPlayIsValid(p, pOut, id)) {
                    selected.mPlayers[slot] = pB;
                    available.mPlayers[n] = 0;
                    break;
                }
            }
            if (selected.mPlayers[slot] == 0) {
                break;
            }
            complete = 1;
        }
        if (available.mPlayers[0] != 0) {
            complete = 0;
        }
        if (complete && count < 12) {
            candidates[count].mpPlay = pPlay;
            candidates[count].mKey = key;
            candidates[count].mSnapshot = pA->mUnknown1160.mSnapshot12;
            candidates[count].mPlayers = selected;
            count++;
        }
    }
    if (count != 0) {
        int chosen = SyncRandGetRange(0, count);

        result = candidates[chosen].mpPlay;
        *pKey = candidates[chosen].mKey;
        pA->mUnknown1160.mSnapshot12 = candidates[chosen].mSnapshot;
        *(PlyrContactPlayers_t *)p->mpUnknown4Entries = candidates[chosen].mPlayers;
    }
    return result;
}

extern "C" PlyrContactPlay_t *PlyrContactFindPlayInRange(Group_800CC98C *p, PlyrContactPlay_t *pOut, unsigned short *pIndex)
{
    Delta_800CC6A8 delta;
    PlyrContactPlay_t *result = 0;
    Object_80039F5C *pB = p->mpUnknown4;
    Vec2Sub(&delta, &p->mpUnknown0->mMotion, &pB->mMotion);
    if (!(Vec2Magnitude(&delta) >= p->mUnknown48)) {
        int angle = MathArcTan2(delta.mY, delta.mX);
        if (MathAngleDiff(pB->mMotion.mFacing, angle) < p->mUnknown32
            || (pB->mIdBytes[3] == 1 && pB->mUnknown1032 != 0)) {
            result = PlyrContactFindPlay(p, pOut, pIndex);
        }
    }
    return result;
}

extern "C" void PlyrContactStartAttacker(Group_800CC98C *p, PlyrContactPlay_t *pPlay, unsigned int index)
{
    Object_80039F5C *pA = p->mpUnknown0;
    Object_80039F5C *pB = p->mpUnknown4;
    int hadMessage = 0;
    int carrier = pA == BallGetCurrentHolder();
    if (pA->mpState->mId == 16) {
        if (fn_80113BCC(pB) == 0) {
            PlyrHitImpactRelease(pA);
        } else {
            HudClearMashPlayers(pA->mId, pB->mId);
            pB = p->mpUnknown4Entries[1];
        }
    }
    if (PlyrStateQueueFind(0, pA->mpState, 18, 0xFFFF) != 0xFFFF || pA->mpState->mId == 15) hadMessage = 1;
    if (carrier) PlyrStateQueueExitAndClear(0, pA->mpState, pA);
    Message_800F01CC message;
    memset(&message, 0, 4);
    message.mId = 16;
    message.mUnknown1[0] = p->mUnknown52Unsigned >> 8;
    message.mUnknown1[1] = p->mBytes52[1];
    message.mUnknown1[2] = pB->mIdBytes[1];
    PlyrContactEntry_t *pEntry;
    if (pPlay->mSet.mCount > 2) PlyrContactPlayFindEntry(&pPlay->mSet, &pEntry, 1, 1);
    else PlyrContactPlayGetEntry(&pPlay->mSet, &pEntry, 1, 0);
    unsigned short key = pEntry->mUnknown0;
    pA->mUnknown1008.mUnknown0 = key;
    pA->mUnknown1008.mUnknown1 = key >> 8;
    pA->mUnknown1008.mUnknown2 = index;
    pA->mUnknown1011 = index >> 8;
    if (carrier) PlyrStateQueueSet(0, pA->mpState, &message, pA);
    else PlyrStateQueuePush(0, pA->mpState, &message, pA);
    if (carrier) {
        memset(&message, 0, 4);
        message.mId = hadMessage ? 18 : 1;
        PlyrStateQueueAppend(0, pA->mpState, &message, pA);
    }
}

extern "C" void PlyrContactStartTargets(Group_800CC98C *p, PlyrContactPlay_t *pPlay, unsigned int index)
{
    Object_80039F5C *pA = p->mpUnknown0;
    int carrier = pA == BallGetCurrentHolder();
    for (unsigned short i = 0; i <= 6; i++) {
        Object_80039F5C *pB = p->mpUnknown4Entries[i];
        if (pB == 0) continue;
        int oldIndex = 0xFFFF;
        int hadMessage = 0;
        if (!carrier) {
            for (unsigned int j = 0; j <= 3; j++) {
                oldIndex = PlyrStateQueueFind(0, pB->mpState, (unsigned char)_PlyrContact_aiPendingMsgs[j], 0xFFFF);
                if (oldIndex != 0xFFFF) { hadMessage = 1; break; }
            }
        }
        if (carrier || !hadMessage) PlyrStateQueueExitAndClear(0, pB->mpState, pB);
        Message_800F01CC message;
        memset(&message, 0, 4);
        message.mId = 17;
        message.mUnknown1[0] = p->mUnknown52Unsigned >> 8;
        message.mUnknown1[1] = p->mBytes52[1];
        message.mUnknown1[2] = pA->mIdBytes[1];
        PlyrContactEntry_t *pEntry;
        if (pPlay->mSet.mCount > 2) PlyrContactPlayFindEntry(&pPlay->mSet, &pEntry, 0, (unsigned char)(i + 1));
        else PlyrContactPlayGetEntry(&pPlay->mSet, &pEntry, 0, i);
        unsigned short key = pEntry->mUnknown0;
        pB->mUnknown1008.mUnknown0 = key;
        pB->mUnknown1008.mUnknown1 = key >> 8;
        pB->mUnknown1008.mUnknown2 = index;
        pB->mUnknown1011 = index >> 8;
        if (carrier || !hadMessage) {
            PlyrStateQueueSet(0, pB->mpState, &message, pB);
        } else {
            Message_800F01CC oldMessage;
            memset(&oldMessage, 0, 4);
            oldMessage = *(Message_800F01CC *)pB->mpState;
            PlyrStateQueueForceHead(0, pB->mpState, &message, pB);
            if (oldIndex == 0) PlyrStateQueueInsertNext(0, pB->mpState, &oldMessage, pB);
        }
        if (carrier || !hadMessage) {
            memset(&message, 0, 4);
            message.mId = 2;
            PlyrStateQueueAppend(0, pB->mpState, &message, pB);
        }
    }
}

extern "C" void PlyrContactStartPlay(Group_800CC98C *p, PlyrContactPlay_t *pPlay, int index)
{
    PlyrContactStartAttacker(p, pPlay, index);
    PlyrContactStartTargets(p, pPlay, index);
}

extern "C" void PlyrContactStartPair(Group_800CC98C *p, PlyrContactPlay_t *pPlay, int index)
{
    Record_800CE608 a;
    Record_800CE608 b;
    p->mpUnknown0->mFlags &= ~4;
    p->mpUnknown4->mFlags &= ~4;
    PlyrContactBuildPairRecords(p, pPlay, &a, &b, index);
    PlyrContactApplyRecord(p->mpUnknown0, &a);
    PlyrContactApplyRecord(p->mpUnknown4, &b);
}

extern "C" void PlyrContactStartTriple(Group_800CC98C *p, PlyrContactPlay_t *pPlay, unsigned int index)
{
    Object_80039F5C *pA = p->mpUnknown0;
    Object_80039F5C *pB = p->mpUnknown4;
    Object_80039F5C *pC = p->mpUnknown4Entries[1];
    Message_800F01CC message;
    PlyrContactEntry_t *pEntry;
    memset(&message, 0, 4);
    message.mId = 32;
    message.mUnknown1[0] = p->mUnknown52Unsigned >> 8;
    message.mUnknown1[1] = p->mBytes52[1];
    message.mUnknown1[2] = pB->mIdBytes[1];
    PlyrContactPlayGetEntry(&pPlay->mSet, &pEntry, 1, 0);
    unsigned short key = pEntry->mUnknown0;
    pA->mUnknown1008.mUnknown0 = key;
    pA->mUnknown1008.mUnknown1 = key >> 8;
    pA->mUnknown1008.mUnknown2 = index;
    pA->mUnknown1011 = index >> 8;
    if (pA->mpState->mId == 32 || pA->mpState->mId == 96) PlyrStateQueueReplaceHead(0, pA->mpState, &message, pA);
    else PlyrStateQueuePush(0, pA->mpState, &message, pA);
    memset(&message, 0, 4);
    message.mId = 32;
    message.mUnknown1[0] = p->mUnknown52Unsigned >> 8;
    message.mUnknown1[1] = p->mBytes52[1];
    message.mUnknown1[2] = pA->mIdBytes[1];
    PlyrContactPlayGetEntry(&pPlay->mSet, &pEntry, 0, 0);
    key = pEntry->mUnknown0;
    pB->mUnknown1008.mUnknown0 = key;
    pB->mUnknown1008.mUnknown1 = key >> 8;
    pB->mUnknown1008.mUnknown2 = index;
    pB->mUnknown1011 = index >> 8;
    if (pB->mpState->mId == 32 || pB->mpState->mId == 96) {
        PlyrStateQueueReplaceHead(0, pB->mpState, &message, pB);
    } else if (pB->mpState->mId == 17) {
        Link_800CDE50 *pLink = &pB->mUnknown336Link;
        Object_80039F5C *pOther = PlyrRefGetPlayer(&pLink->mRef);
        pOther->mFlags |= 0x80000;
        PlyrContactSendKnock();
        PlyrCollideRemoveExempt(pOther, pB);
        pLink->mUnknown15 = 1;
        PlyrStateQueueReplaceHead(0, pB->mpState, &message, pB);
        PlyrCollideRemoveExempt(pB, pOther);
        HudClearMashPlayers(pOther->mId, pB->mId);
    } else {
        PlyrStateQueuePush(0, pB->mpState, &message, pB);
    }
    if (pC != 0) {
        memset(&message, 0, 4);
        message.mId = 32;
        message.mUnknown1[0] = p->mUnknown52Unsigned >> 8;
        message.mUnknown1[1] = p->mBytes52[1];
        message.mUnknown1[2] = pA->mIdBytes[1];
        PlyrContactPlayGetEntry(&pPlay->mSet, &pEntry, 0, 1);
        key = pEntry->mUnknown0;
        pC->mUnknown1008.mUnknown0 = key;
        pC->mUnknown1008.mUnknown1 = key >> 8;
        pC->mUnknown1008.mUnknown2 = index;
        pC->mUnknown1011 = index >> 8;
        if (pC->mpState->mId == 32) {
            PlyrStateQueueReplaceHead(0, pC->mpState, &message, pC);
        } else if (pC->mpState->mId == 17) {
            Link_800CDE50 *pLink = &pC->mUnknown336Link;
            Object_80039F5C *pOther = PlyrRefGetPlayer(&pLink->mRef);
            pOther->mFlags |= 0x80000;
            PlyrContactSendKnock();
            PlyrCollideRemoveExempt(pOther, pC);
            pLink->mUnknown15 = 1;
            PlyrStateQueueReplaceHead(0, pC->mpState, &message, pC);
            PlyrCollideRemoveExempt(pC, pOther);
            HudClearMashPlayers(pOther->mId, pC->mId);
        } else {
            PlyrStateQueuePush(0, pC->mpState, &message, pC);
        }
    }
}

extern "C" void PlyrContactBuildPairRecords(Group_800CC98C *p, PlyrContactPlay_t *pPlay, Record_800CE608 *pA, Record_800CE608 *pB, int index)
{
    PlyrContactEntry_t *pEntry;
    pA->mUnknown0 = p->mUnknown36;
    pB->mUnknown0 = p->mUnknown36;
    pA->mUnknown4 = p->mUnknown44;
    pB->mUnknown4 = p->mUnknown44;
    PlyrContactPlayGetEntry(&pPlay->mSet, &pEntry, 1, 0);
    pA->mUnknown8 = p->mUnknown52Unsigned;
    pA->mUnknown10 = pEntry->mUnknown0;
    pA->mUnknown12 = index;
    PlyrContactPlayGetEntry(&pPlay->mSet, &pEntry, 0, 0);
    pB->mUnknown8 = p->mUnknown52Unsigned;
    pB->mUnknown10 = pEntry->mUnknown0;
    pB->mUnknown12 = index;
    pB->mUnknown14 = 0;
    pA->mUnknown14 = 0;
}

extern "C" void PlyrContactSetGroupMirror(Group_800CC98C *p)
{
    Block_800C8330 *pBlock = &p->mpUnknown0->mUnknown1160Wide;
    Block_800C8330 *pOther;
    Object_80039F5C *pB;
    unsigned char i;

    if (p->mUnknown60 != 0) {
        pBlock->mUnknown56[0] = 1;
        pBlock->mBlock.mUnknown55[0] = p->mUnknown57;
        for (i = 0; i <= 6; i++) {
            pB = p->mpUnknown4Entries[i];
            if (pB != 0) {
                pOther = &pB->mUnknown1160Wide;
                pOther->mUnknown56[0] = 1;
                pOther->mBlock.mUnknown55[0] = p->mUnknown57;
            }
        }
    } else {
        pBlock->mUnknown56[0] = 0;
        for (i = 0; i <= 6; i++) {
            pB = p->mpUnknown4Entries[i];
            if (pB != 0) {
                pOther = &pB->mUnknown1160Wide;
                pOther->mUnknown56[0] = 0;
            }
        }
    }
}

extern "C" int PlyrContactRunQuery(Query_800CE770 *p)
{
    PlyrContactPlay_t play;
    unsigned short index;
    int result = 0;
    int kind = p->mUnknown52Unsigned == 247 ? 3 : 1;
    for (unsigned char i = 0; i <= 6; i++) {
        Object_80039F5C *pB = p->mpUnknown4Entries[i];
        if (pB != 0 && AssignEngageIsEngaged(pB)) {
            p->mUnknown56 = 1;
            break;
        }
    }
    p->mUnknown57 = p->mpUnknown0->mUnknown776 == 1;
    if (p->mUnknown60 != 0 && (unsigned int)SyncRandGetRange(0, 100) <= 49) {
        p->mUnknown57 = p->mUnknown57 == 0;
    }
    if (PlyrContactQueryFilter(p, kind)) {
        PlyrContactPlay_t *pFound = PlyrContactFindPlayInRange(p, &play, &index);
        if (pFound != 0) {
            result = 1;
            PlyrContactSetGroupMirror(p);
            PlyrContactStartPlay(p, pFound, index);
        }
    }
    if (result == 0 && p->mUnknown60 != 0) {
        p->mUnknown57 = p->mUnknown57 == 0;
        if (PlyrContactQueryFilter(p, kind)) {
            PlyrContactPlay_t *pFound = PlyrContactFindPlayInRange(p, &play, &index);
            if (pFound != 0) {
                result = 1;
                PlyrContactSetGroupMirror(p);
                PlyrContactStartPlay(p, pFound, index);
            }
        }
    }
    return result;
}

extern "C" int PlyrContactRunPairQuery(Group_800CC98C *p)
{
    PlyrContactPlay_t play;
    unsigned short index;
    int result = 0;
    p->mUnknown57 = fn_80114DD8(p->mpUnknown0) == 1;
    PlyrContactPlay_t *pFound = PlyrContactFindPlayInRange(p, &play, &index);
    if (pFound != 0) {
        result = 1;
        PlyrContactStartPair(p, pFound, index);
    }
    return result;
}

extern "C" int PlyrContactRunEngageQuery(Query_800CE770 *p)
{
    PlyrContactPlay_t play;
    unsigned short index;
    int result = 0;
    if (PlyrContactQueryFilter(p, 2)) {
        PlyrContactPlay_t *pFound = PlyrContactFindPlayInRange(p, &play, &index);
        if (pFound != 0) {
            result = 1;
            PlyrContactStartTriple(p, pFound, index);
        }
    }
    return result;
}

extern "C" int PlyrContactRunTripleQuery(Query_800CE770 *p)
{
    PlyrContactPlay_t play;
    unsigned short index;
    int result = 0;
    p->mUnknown44 = 0.8f;
    p->mUnknown36 = 0xE38E3;
    if (PlyrContactQueryFilter(p, 0)) {
        PlyrContactPlay_t *pFound = PlyrContactFindPlayInRange(p, &play, &index);
        if (pFound != 0) {
            result = 1;
            PlyrContactStartTriple(p, pFound, index);
        }
    }
    return result;
}

extern "C" int PlyrContactQueryPairRecords(Group_800CC98C *p, Record_800CE608 *pA, Record_800CE608 *pB)
{
    PlyrContactPlay_t play;
    unsigned short index;
    int result = 0;
    if (PlyrContactQueryFilter(p, 0)) {
        PlyrContactPlay_t *pFound = PlyrContactFindPlayInRange(p, &play, &index);
        if (pFound != 0) {
            PlyrContactBuildPairRecords(p, pFound, pA, pB, index);
            result = 1;
        }
    }
    return result;
}

extern "C" void PlyrContactApplyRecord(Object_80039F5C *p, Record_800CE608 *pRecord)
{
    p->mUnknown1008.mUnknown0 = pRecord->mBytes10[1];
    p->mUnknown1008.mUnknown1 = pRecord->mUnknown10 >> 8;
    p->mUnknown1008.mUnknown2 = pRecord->mBytes12[1];
    p->mUnknown1011 = pRecord->mUnknown12 >> 8;
    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, pRecord->mUnknown8, 1.0f, p);
}

extern "C" void PlyrContactClearHit(Object_800CE674 *p)
{
    p->mUnknown0 = -1;
    p->mUnknown2 = -1;
}

extern "C" void PlyrContactClearFoul(Object_800CE674 *p)
{
    p->mUnknown3 = -1;
}

extern "C" int PlyrContactGetHitIndex(Object_800CE674 *p)
{
    switch (p->mUnknown0) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 3:
        return 2;
    case 4:
        return 3;
    case 5:
        return 4;
    case 6:
        return 5;
    case 7:
        return 6;
    case 8:
        return 7;
    case 9:
        return 8;
    }
    return 0;
}

extern "C" float PlyrContactGetHitSpeed(Object_800CE674 *p)
{
    return _PlyrMove_afSpeedSteps[(signed char)p->mUnknown2 - 1] * (gPlyrMoveFwdSpeed * 100621.1171875f);
}

extern "C" void PlyrContactQueryInit(Query_800CE770 *p)
{
    memset(p, 0, 64);
    p->mUnknown32 = 0x800000;
    p->mUnknown36 = 0x44444;
    p->mUnknown40 = 0x155555;
    p->mUnknown44 = 0.2f;
    p->mUnknown48 = 4.0f;
    p->mUnknown52 = -1;
    p->mUnknown54 = 255;
    p->mUnknown55 = 255;
    p->mUnknown58 = 1;
    p->mUnknown59 = 0;
    p->mUnknown60 = 0;
}

extern "C" void PlyrContactCommandSetAnchor(Command_800CEE74 *p, Table_80089904 *pTable, int index)
{
    Anchor_800CE804 *pAnchor = 0;
    short i;
    Info_80089904 *pInfo;
    switch (p->mUnknown60) {
    case 195: case 196: case 197: case 210: case 224:
    case 228: case 229: case 230: case 235: case 237:
        for (i = 0; i < pTable->mCount; i++) {
            if (pTable->mEntries[i].mUnknown2 == index) {
                pInfo = pTable->mEntries[i].mpInfo;
                p->mUnknown12 = pInfo->mUnknown28Vector;
                p->mUnknown24 = pInfo->mUnknown24;
                if (pAnchor == 0) {
                    p->mVector0 = pInfo->mUnknown40;
                    pAnchor = &p->mAnchor28;
                }
                break;
            }
        }
        break;
    default:
        for (i = 0; i < pTable->mCount; i++) {
            pInfo = pTable->mEntries[i].mpInfo;
            if (pInfo->mUnknown52 == 1) {
                p->mUnknown12 = pInfo->mUnknown28Vector;
                p->mUnknown24 = pInfo->mUnknown24;
                p->mVector0 = pInfo->mUnknown40;
                pAnchor = &p->mAnchor28;
            }
        }
        break;
    }
    if (p->mUnknown62 != 0 && pAnchor == &p->mAnchor28) {
        p->mUnknown12.mY = -p->mUnknown12.mY;
        p->mVector0.mY = -p->mVector0.mY;
    }
    Vec2Rotate(&p->mUnknown12, &p->mUnknown12, pAnchor->mAngle);
    p->mUnknown12.mX += pAnchor->mPoint.mX;
    p->mUnknown12.mY += pAnchor->mPoint.mY;
    p->mVector0.mZ = 0.0f;
    Vec2Rotate(&p->mVector0, &p->mVector0, pAnchor->mAngle);
    Vec3Normalize(&p->mVector0, &p->mVector0);
    Vector_80039F5C delta;
    if (pAnchor->mUnknown12 == 2) Vec3Scale(&delta, &p->mVector0, _PlyrContactCmd_fAnchorPushKind2);
    else Vec3Scale(&delta, &p->mVector0, _PlyrContactCmd_fAnchorPush);
    Vec3Add(&p->mUnknown12, &p->mUnknown12, &delta);
    

    delta.mX = 0.0f;
}

extern "C" int PlyrContactCommandHitWall(Group_800CC98C *p, Command_800CEE74 *pRecord, Vector_80039F5C *pOut, int *pAngle)
{
    StateAnimList_t table;
    int result = 0;
    AnimFileGetStateAnimList(1, pRecord->mUnknown60, &table.mTable);
    PlyrContactCommandSetAnchor(pRecord, &table.mTable, 0);
    int direction = MathArcTan2(pRecord->mVector0.mY, pRecord->mVector0.mX);
    unsigned int count = (unsigned short)LevelGetData()->mUnknown136;
    LevelWall_t *pRow = LevelGetData()->mUnknown140;
    float height = pRecord->mUnknown12.mZ;
    pRecord->mUnknown12.mZ = 0.0f;
    for (unsigned char i = 0; i < count; i++, pRow++) {
        if (gLevelWallInfo[i].mUnknown0 <= 1.0f) continue;
        int angle = ScrmIsFieldFlipped() ? gLevelWallInfo[i].mUnknown8 : gLevelWallInfo[i].mUnknown4;
        if (MathAngleDiff(angle, direction) >= (int)(_PlyrContactCmd_fWallAngle * 46603.37890625f)) continue;
        Vector_80039F5C point;
        Vector_80039F5C a;
        Vector_80039F5C b;
        point.mZ = 0.0f;
        b.mZ = 0.0f;
        a.mZ = 0.0f;
        LevelGetWallBase(pRow, &a, &b);
        int difference = (angle - direction) & 0xFFFFFF;
        if (difference > 0x800000) difference -= 0x1000000;
        Vector_80039F5C delta;
        Delta_800CC6A8 rotated;
        Vec2Sub(&delta, &pRecord->mUnknown12, &pRecord->mUnknown32);
        Vec2Rotate(&rotated, &delta, difference);
        Vec2Sub(&delta, &rotated, &delta);
        Vec2Add(&delta, &delta, &pRecord->mUnknown12);
        if (PlyrContactIsOutsideSpan((Delta_800CC6A8 *)&a, (Delta_800CC6A8 *)&b, (Delta_800CC6A8 *)&delta)) continue;
        delta.mZ = pRecord->mUnknown12.mZ;
        float distance;
        float factor;
        int valid = 1;
        Vec3ClosestPointOnSegment(&a, &b, &delta, &point, &distance, &factor);
        if (distance >= _PlyrContactCmd_fWallReach) continue;
        if (PlyrContactPlayHitsWall(p, pRecord, &point, angle)) continue;
        if (_PlyrContactCmd_bWallDetourCheck != 0) {
            float current = Vec2DistanceSqr(&delta, &pRecord->mUnknown32);
            float chosen = Vec2DistanceSqr(&point, &pRecord->mUnknown32);
            if (!(current <= chosen)) {
                float chosenLength = sqrtf(chosen);
                float currentLength = sqrtf(current);
                if (currentLength - chosenLength >= chosenLength * _PlyrContactCmd_fWallDetourRatio) {
                    valid = 0;
                } else if (pRecord->mUnknown60 == 181 || pRecord->mUnknown60 == 186) {
                    float currentEnd = Vec2DistanceSqr(&delta, &pRecord->mUnknown48);
                    float chosenEnd = Vec2DistanceSqr(&point, &pRecord->mUnknown48);
                    if (!(chosenEnd >= currentEnd)) valid = 0;
                }
            }
        }
        if (valid) {
            point.mZ = height;
            *pOut = point;
            *pAngle = angle;
            result = 1;
            break;
        }
    }
    return result;
}

extern "C" void PlyrContactNodeToWorld(Node_800CCEBC *p, Delta_800CC6A8 *pPoint, int *pAngle, Object_80039F5C *pPlayer, int mirror)
{
    *pPoint = p->mUnknown8;
    *pAngle = p->mUnknown4;
    if (mirror) pPoint->mY = -pPoint->mY;
    Vec2Rotate(pPoint, pPoint, pPlayer->mMotion.mFacing);
    pPoint->mX += pPlayer->mMotion.mPos.mX;
    pPoint->mY += pPlayer->mMotion.mPos.mY;
    if (mirror) {
        *pAngle = (pPlayer->mMotion.mFacing + (0x1000000 - *pAngle)) & 0xFFFFFF;
    } else {
        *pAngle = (*pAngle + pPlayer->mMotion.mFacing) & 0xFFFFFF;
    }
}

extern "C" void PlyrContactCommandInit(Command_800CEE74 *pOut, Object_80039F5C *pA, Object_80039F5C *pB, void *pData, int angle, int key, int mirror)
{
    FieldPoint_t *pPoint = (FieldPoint_t *)pData;
    pOut->mUnknown62 = mirror;
    pOut->mUnknown60 = key;
    pOut->mUnknown32.mX = pA->mMotion.mPos.mX;
    pOut->mUnknown32.mY = pA->mMotion.mPos.mY;
    pOut->mUnknown28 = pA->mMotion.mFacing;
    pOut->mUnknown40 = pA->mUnknown2920;
    if (pPoint != 0) {
        pOut->mUnknown48 = *pPoint;
        pOut->mUnknown44 = angle;
        pOut->mUnknown56 = pB != 0 ? pB->mUnknown2920 : 1;
    }
    pOut->mUnknown63Value = 1;
}

extern "C" void PlyrContactGetAnimEnd(unsigned short key, int index, Command_800CEE74 *pRecord, Object_80039F5C *pPlayer,
                            Vector_80039F5C *pPoint, int angle, Vector_80039F5C *pOut, int *pAngle, unsigned char *pValue)
{
    StateAnimList_t table;
    AnimFileGetStateAnimList(1, key, &table.mTable);
    Info_80089904 *pInfo = table.mTable.mEntries[index].mpInfo;
    *pAngle = (int)(pInfo->mUnknown16Float * 46603.37890625f);
    pOut->mX = pInfo->mUnknown4Float;
    pOut->mY = pInfo->mUnknown8Float;
    pOut->mZ = pInfo->mUnknown12Float;
    if (pRecord->mUnknown62 != 0) {
        *pAngle = (0x1000000 - *pAngle) & 0xFFFFFF;
        pOut->mY = -pOut->mY;
    }
    *pValue = (unsigned int)pInfo->mUnknown20Float;
    unsigned int heading = angle & 0xFFFFFF;
    *pAngle = (*pAngle + pPlayer->mMotion.mFacing) & 0xFFFFFF;
    Vec2Rotate(pOut, pOut, pPlayer->mMotion.mFacing);
    Vec3Add(pOut, pOut, &pPlayer->mMotion.mPos);
    Delta_800CC6A8 delta;
    Vec2Sub(&delta, pPoint, &pRecord->mUnknown12);
    Vec2Add(pOut, pOut, &delta);
    unsigned int difference = (heading - MathArcTan2(pRecord->mVector0.mY, pRecord->mVector0.mX)) & 0xFFFFFF;
    *pAngle = (*pAngle + difference) & 0xFFFFFF;
    Vec2Sub(pOut, pOut, pPoint);
    Vec2Rotate(pOut, pOut, difference);
    Vec2Add(pOut, pOut, pPoint);
}

extern "C" int PlyrContactGetWallKind(Object_80039F5C *p)
{
    int result = 0;

    if ((p->mpState->mId == 36 || AnimStGetCurrentState(p->mpUnknown792) == 229 || AnimStGetCurrentState(p->mpUnknown792) == 237)
        && p->mUnknown361[0] == 0) {
        result = 2;
    }
    return result;
}
