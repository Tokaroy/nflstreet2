// PlyrAnimWall.cpp: animation handlers for wall hits, paired alignment and the
// contact animation lists.


extern "C" int PlyrAnimPathHitsWall(PlyrInfo_t *p, int skip, unsigned short key, int index, PlyrContactCommand_t *pRecord,
                           Vec3_t *pPoint, int angle)
{
    int result = 0;
    int nearCorner = 0;
    Vec3_t start;
    Vec3_t end;
    Vec3_t a;
    Vec3_t b;
    Vec3_t closest;
    unsigned char value;
    int outAngle;
    float distance;
    float factor;
    unsigned int count;
    LevelWall_t *pRow;
    unsigned char i;

    if (ScrmGetSidelineX() - fabsf(pPoint->mX) < 2.0f) {
        nearCorner = ScrmGetEndLineY() - fabsf(pPoint->mY) < 2.0f;
    }
    start.mX = p->mMotion.mPos.mX;
    start.mY = p->mMotion.mPos.mY;
    start.mZ = p->mMotion.mPos.mZ;
    PlyrContactGetAnimEnd(key, index, pRecord, p, pPoint, angle, &end, &outAngle, &value);
    count = (unsigned char)LevelGetData()->mUnknown136;
    pRow = LevelGetData()->mUnknown140;
    for (i = 0; i < count; i++, pRow++) {
        if (i == skip) {
            continue;
        }
        LevelGetWallBase(pRow, &a, &b);
        b.mZ = 0.0f;
        a.mZ = 0.0f;
        if (key == 224 || key == 235) {
            if (nearCorner) {
                result = 1;
            } else {
                float limit;

                Vec3ClosestPointOnSegment(&a, &b, &end, &closest, &distance, &factor);
                limit = gLevelWallInfo[i].mUnknown0 < 3.0f ? 2.0f : 1.0f;
                if (distance < limit) {
                    result = 1;
                    break;
                }
            }
        } else if (!(fabsf(end.mY) < ScrmGetEndLineY())) {
            result = 1;
        } else if (PlayerActionSegmentsCross(&start, &end, &a, &b)) {
            result = 1;
            break;
        }
    }
    return result;
}

extern "C" void PlayerActionAnimStartStateAlign(PlyrInfo_t *p, AnimAlignState_t *pBlock, int key)
{
    AnimAlignNode_t *pRecord = 0;
    AnimFileStateAnimList_t *pTable = AnimStGetStateAnimList(p->mpUnknown796->mUnknown2, AnimStGetCurrentState(p->mpUnknown792));
    unsigned int i;

    pBlock->mUnknown3F = pBlock->mUnknown3E = -1;
    for (i = 0; i < pTable->mCount; i++) {
        AnimAlignNodeTable_t *pRecords = (AnimAlignNodeTable_t *)AnimFileGetStateData(AnimStGetCurrentState(p->mpUnknown792), p->mpUnknown796->mUnknown2);

        // FAKEMATCH: one row spelled as mEntries[i] and (mEntries + i) in one condition for the target's shared row pointer
        if (pRecords->mEntries[i].mUnknown2 == 1 && (pRecords->mEntries + i)->mUnknown0 == (key & ~0x8000)) {
            pRecord = &pRecords->mEntries[i];
            break;
        }
    }
    if (pRecord != 0) {
        pBlock->mUnknown1C = 1;
        if (key & 0x8000) {
            pBlock->mUnknown1F = 1;
        }
        pBlock->mUnknownC.mY = pBlock->mUnknownC.mX = 0.0f;
        PlayerActionAnimBuildAlignCommand(p, pBlock, AnimStGetCurrentState(p->mpUnknown792), 0, 0, pRecord);
    }
}

#define MIN(a, b) ((a) < (b) ? (a) : (b))

extern "C" void PlyrAnimStartStateWithArgs(PlyrInfo_t *p, int a, int index, int value, int flag)
{
    if (flag != 0) {
        index |= 0x8000;
    }
    p->mUnknown1008.mUnknown0 = index;
    p->mUnknown1008.mUnknown1 = (unsigned int)index >> 8;
    p->mUnknown1008.mUnknown2 = value;
    p->mUnknown1011 = (unsigned int)value >> 8;
    AnimStStartState(p->mpUnknown792, p->mpUnknown796, p->mpUnknown800, a, 1.0f, p);
}

extern "C" int PlyrAnimPairAlignHandler(AnimFileStateAnimList_t *pTable, unsigned short key, void *pA, AnimChannel_t *pEntries,
                           PlyrInfo_t *p, unsigned int mode)
{
    AnimAlignState_t *pBlock = (AnimAlignState_t *)AnimStGetStateData(p->mpUnknown792, key);

    switch (mode) {
    case 0: {
        int index;

        AnimStSetStateFlags(p->mpUnknown792, key, 1);
        index = p->mUnknown1008.mUnknown0 | (p->mUnknown1008.mUnknown1 << 8);
        pBlock->mUnknown1D = AnimChanStartAnim(pA, pEntries, p->mUnknown1008.mUnknown2 | (p->mUnknown1011 << 8),
                                         index & 0x7FFF, key, p, 1.0f);
        pBlock->mUnknown18 = key;
        p->mFlags |= 0x200;
        PlayerActionAnimStartStateAlign(p, pBlock, index);
        if (pBlock->mUnknown1F) {
            AnimChannel_t *pEntry = &pEntries[pBlock->mUnknown1D];

            AnimChanSetMirrored(pEntry, AnimChanIsMirrored(pEntry) == 0);
            pBlock->mUnknown1F = AnimChanIsMirrored(&pEntries[pBlock->mUnknown1D]);
        }
        AnimMomentumInit(&pBlock->mUnknown20, p, pBlock->mUnknown1D);
        pBlock->mUnknown1E = ScrmIsFieldFlipped();
        break;
    }
    case 2:
        if (AnimStGetCurrentState(p->mpUnknown792) == key) {
            int side = ScrmIsFieldFlipped();

            if (side != pBlock->mUnknown1E) {
                pBlock->mUnknown1E = side;
                PlayerActionAnimMirrorAlign(p, (AnimStStateData_t *)pBlock);
            }
            PlayerActionAnimUpdatePairAlign(p, pBlock);
            AnimMomentumUpdate(&pBlock->mUnknown20, p);
        }
        break;
    case 1:
    case 3:
        pBlock->mUnknown1C = 0;
        p->mFlags &= ~0x200;
        break;
    }
    return 0;
}

extern "C" int PlyrAnimPickWallAnim(PlyrInfo_t *p, PlyrContactCommand_t *pCommand, int *pValue, int *pB)
{
    Vec3_t point;
    Vec3_t a;
    Vec3_t b;
    Vec3_t target;
    Vec3_t best;
    Vec3_t closest;
    FieldPoint_t offset;
    float distance;
    float factor;
    FieldPoint_t delta;
    float playerDistance;
    float playerFactor;
    AnimFileStateAnimList_t *pTable = 0;
    int found = 0;
    int row = -1;
    int rowAngle = 0;
    unsigned short entry;
    unsigned short tries;

    best.mX = best.mY = best.mZ = 0.0f;
    switch (pCommand->mUnknown60) {
    case 196:
        pTable = &_PlyrAnim_aContactLists[0].mTable;
        break;
    case 197:
        pTable = &_PlyrAnim_aContactLists[1].mTable;
        break;
    case 195:
        pTable = &_PlyrAnim_aContactLists[2].mTable;
        break;
    case 210:
        pTable = &_PlyrAnim_aContactLists[3].mTable;
        break;
    case 224:
        pTable = &_PlyrAnim_aContactLists[4].mTable;
        break;
    case 228:
        pTable = &_PlyrAnim_aContactLists[5].mTable;
        break;
    case 230:
        pTable = &_PlyrAnim_aContactLists[6].mTable;
        break;
    case 229:
        pTable = &_PlyrAnim_aContactLists[7].mTable;
        break;
    case 235:
        pTable = &_PlyrAnim_aContactLists[8].mTable;
        break;
    case 237:
        pTable = &_PlyrAnim_aContactLists[9].mTable;
        break;
    }
    if (pTable != 0) {
        entry = SyncRandGetRange(0, pTable->mCount);
        for (tries = pTable->mCount; tries != 0; tries--, entry++) {
            AnimFileStateAnimInfo_t *pInfo;

            if (entry >= pTable->mCount) {
                entry = 0;
            }
            pInfo = pTable->mEntries[entry].mpInfo;
            if (p->mUnknown1008.mUnknown0 == pInfo->mUnknown56Byte ||
                (pInfo->mUnknown56Byte == 0 && p->mUnknown1008.mUnknown0 == 8)) {
                int direction;
                unsigned int count;
                LevelWall_t *pRow;
                float height;
                unsigned char i;

                PlyrContactCommandSetAnchor(pCommand, pTable, pTable->mEntries[entry].mUnknown2);
                direction = MathArcTan2(pCommand->mVector0.mY, pCommand->mVector0.mX);
                count = (unsigned short)LevelGetData()->mUnknown136;
                pRow = LevelGetData()->mUnknown140;
                height = pCommand->mUnknown12.mZ;
                pCommand->mUnknown12.mZ = 0.0f;
                for (i = 0; i < count; i++, pRow++) {
                    int angle;
                    int turn;
                    float limit;

                    if (gLevelWallInfo[i].mUnknown0 <= 1.0f) {
                        continue;
                    }
                    angle = ScrmIsFieldFlipped() ? gLevelWallInfo[i].mUnknown8 : gLevelWallInfo[i].mUnknown4;
                    if (MathAngleDiff(angle, direction) >= (int)(_PlyrContact_fWallFacingAngle * 46603.37890625f)) {
                        continue;
                    }
                    // FAKEMATCH: the dead second set of zero keeps loop.c from hoisting the 0.0f load out of the wall loop
                    float zero = 0.0f;
                    point.mZ = zero;
                    b.mZ = zero;
                    a.mZ = zero;
                    zero = height;
                    LevelGetWallBase(pRow, &a, &b);
                    turn = (angle - direction) & 0xFFFFFF;
                    if (turn > 0x800000) {
                        turn -= 0x1000000;
                    }
                    // FAKEMATCH: dead branch on turn (zero is unused here) lengthens the wall loop for register allocation
                    if (turn != 0) {
                        zero++;
                    }
                    Vec2Sub(&target, &pCommand->mUnknown12, &pCommand->mUnknown32);
                    Vec2Rotate(&offset, (FieldPoint_t *)&target, turn);
                    Vec2Sub(&target, &offset, &target);
                    Vec2Add(&target, &target, &pCommand->mUnknown12);
                    if (PlyrContactIsOutsideSpan((FieldPoint_t *)&a, (FieldPoint_t *)&b, (FieldPoint_t *)&target)) {
                        continue;
                    }
                    target.mZ = pCommand->mUnknown12.mZ;
                    Vec3ClosestPointOnSegment(&a, &b, &target, &point, &distance, &factor);
                    if (pCommand->mUnknown60 == 224 || pCommand->mUnknown60 == 235) {
                        limit = _PlyrContact_fWallReachLong;
                    } else {
                        limit = _PlyrContact_fWallReach;
                    }
                    if (!(distance < limit)) {
                        continue;
                    }
                    Vec2Sub(&delta, &p->mMotion.mPos, &point);
                    if (MathAngleDiff(MathArcTan2(delta.mY, delta.mX), angle) > 0x3FFFFF) {
                        continue;
                    }
                    Vec3ClosestPointOnSegment(&a, &b, &p->mMotion.mPos, &closest, &playerDistance, &playerFactor);
                    switch (p->mpState->mId) {
                    case 12:
                    case 15:
                    case 23:
                    case 24:
                    case 28:
                    case 34:
                    case 36:
                    case 88:
                        limit = 16.0f;
                        break;
                    default:
                        limit = 2.0f;
                        break;
                    }
                    if (!(playerDistance < limit)) {
                        continue;
                    }
                    if (PlyrAnimPathHitsWall(p, i, pCommand->mUnknown60, entry, pCommand, &point, angle)) {
                        continue;
                    }
                    point.mZ = height;
                    found = 1;
                    row = (signed char)i;
                    rowAngle = angle;
                    best = point;
                    break;
                }
                if (found) {
                    break;
                }
            }
        }
        if (found) {
            p->mUnknown1160.mUnknown12Word = rowAngle;
            p->mUnknown1160.mUnknown16 = best.mX;
            p->mUnknown1160.mUnknown28 = row;
            p->mUnknown1160.mUnknown20 = best.mY;
            p->mUnknown1160.mUnknown24 = MIN(Vec2Distance(&best, &a), Vec2Distance(&best, &b));
            *pValue = pTable->mEntries[entry].mUnknown0;
            if (pB != 0) {
                *pB = entry;
            }
            return (short)pTable->mEntries[entry].mUnknown2;
        }
    }
    return -1;
}

extern "C" int PlyrIsIdleForCpu(PlyrInfo_t *p)
{
    if (p->mUnknown8 != 255) {
        return 0;
    }
    if (p->mFlags & 0x800) {
        return 0;
    }
    switch (p->mpState->mId) {
    case 5:
    case 10:
    case 11:
    case 12:
    case 15:
    case 16:
    case 17:
    case 19:
    case 20:
    case 22:
    case 25:
    case 26:
    case 27:
    case 32:
    case 36:
    case 40:
    case 50:
    case 57:
    case 88:
    case 92:
    case 94:
        return 0;
    case 34:
    case 58: {
        unsigned int kind = AnimStGetCurrentState(p->mpUnknown792);

        switch (kind) {
        case 195:
        case 196:
        case 197:
        case 210:
        case 224:
        case 229:
        case 235:
            return 0;
        }
        break;
    }
    case 28: {
        int unknown;
        int handle;

        CatchAnimUnpackHandle(p->mpState->mUnknown1, p->mpState->mUnknown2, &unknown, &handle);
        if (CatchAnimGetType(handle) == 5) {
            return 0;
        }
        if (((handle >> 29) & 3) == 1) {
            return 0;
        }
        break;
    }
    }
    return 1;
}

extern "C" void PlyrAnimLoadContactLists(void)
{
    AnimFileGetStateAnimList(1, 196, &_PlyrAnim_aContactLists[0].mTable);
    AnimFileGetStateAnimList(1, 197, &_PlyrAnim_aContactLists[1].mTable);
    AnimFileGetStateAnimList(1, 195, &_PlyrAnim_aContactLists[2].mTable);
    AnimFileGetStateAnimList(1, 210, &_PlyrAnim_aContactLists[3].mTable);
    AnimFileGetStateAnimList(1, 224, &_PlyrAnim_aContactLists[4].mTable);
    AnimFileGetStateAnimList(1, 228, &_PlyrAnim_aContactLists[5].mTable);
    AnimFileGetStateAnimList(1, 230, &_PlyrAnim_aContactLists[6].mTable);
    AnimFileGetStateAnimList(1, 229, &_PlyrAnim_aContactLists[7].mTable);
    AnimFileGetStateAnimList(1, 235, &_PlyrAnim_aContactLists[8].mTable);
    AnimFileGetStateAnimList(1, 237, &_PlyrAnim_aContactLists[9].mTable);
}
