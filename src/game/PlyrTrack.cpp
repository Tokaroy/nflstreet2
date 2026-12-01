// PlyrTrack.cpp: head look and wrist reach tracking, so players look at and reach
// for the ball and other players.


extern "C" int PlyrTrackSetEntry(Entry_8009C684 *pEntry, PlyrIKEntry_t *pEntries,
                           void (*pCallback)(Object_80039F5C *, Vector_80039F5C *, void *), int b, int c)
{
    memset(pEntry->mUnknown10, 0, 8);
    pEntry->mpCallback0 = pCallback;
    if (c == 0) {
        c = 6;
    }
    PlyrIKSetTarget(pEntries, b, &pEntry->mUnknown4, c);
    return 2;
}

extern "C" Entry_8009C684 *PlyrTrackStart(PlyrIKEntry_t *pEntries, Block_8009C6F4 *pBlock,
                                       void (*pCallback)(Object_80039F5C *, Vector_80039F5C *, void *),
                                       Vector_80039F5C *pVec, int c, int b, int d)
{
    Entry_8009C684 *pEntry = 0;

    if (pBlock->mUnknown0 != 0 && pBlock->mUnknown0 != 4) {
        PlyrIKSetupEntry(pEntries, b, pBlock->mpPose, 0, d);
        pBlock->mUnknown6 = b;
        pBlock->mUnknown4 = pBlock->mUnknown4 == 0;
        pEntry = &pBlock->mEntries[pBlock->mUnknown4];
        pEntry->mUnknown4.mX = pVec->mX;
        pEntry->mUnknown4.mY = pVec->mY;
        pEntry->mUnknown4.mZ = pVec->mZ;
        pBlock->mUnknown0 = PlyrTrackSetEntry(pEntry, pEntries, pCallback, b, c);
    }
    return pEntry;
}

extern "C" int PlyrTrackIsOutsideLimit(Vector_80039F5C *pVec)
{
    FieldPoint_t point;
    int angle;

    point.mX = pVec->mX;
    point.mY = pVec->mZ;
    angle = (point.Heading() - 0x400000) << 8 >> 8;

    angle = abs(angle);
    return angle > _PlyrTrack_iLookLimit;
}

extern "C" unsigned char PlyrTrackCheckHeadLimit(Object_80039F5C *p, Block_8009C6F4 *pBlock)
{
    Entry_8009C684 *pEntry = &pBlock->mEntries[pBlock->mUnknown4];

    if (pBlock->mUnknown0 == 2 && PlyrTrackIsOutsideLimit(&pEntry->mUnknown4) == 1) {
        PlyrTrackRelease(p, pBlock, 6);
    }
    return pBlock->mUnknown0 > 1;
}

extern "C" unsigned char PlyrTrackUpdate(Object_80039F5C *p, Block_8009C6F4 *pBlock)
{
    unsigned short index = pBlock->mUnknown4;

    switch (pBlock->mUnknown0) {
    case 1:
        break;
    case 4:
        if (PlyrIKIsActive((PlyrIKEntry_t *)p->mUnknown816, pBlock->mUnknown6) == 0) {
            pBlock->mUnknown0 = 0;
        }
        break;
    case 3:
        if (PlyrIKIsActive((PlyrIKEntry_t *)p->mUnknown816, pBlock->mUnknown6) == 0) {
            pBlock->mUnknown0 = 1;
        }
        break;
    case 2: {
        Entry_8009C684 *pEntry = &pBlock->mEntries[index];

        pEntry->mpCallback0(p, &pEntry->mUnknown4, pEntry->mUnknown10);
        MatPush();
        MatLoad((float *)p->mUnknown704);
        Vec3Mat34Mul(&pEntry->mUnknown4, &pEntry->mUnknown4);
        MatPop();
        if (PlyrTrackIsOutsideLimit(&pEntry->mUnknown4) == 1) {
            PlyrTrackRelease(p, pBlock, 6);
        }
        break;
    }
    }
    return pBlock->mUnknown0 > 1;
}

extern "C" void PlyrTrackTargetJoint(void *p, Vector_80039F5C *pOut, int *pRef)
{
    PlyrGetJointWorldPos(PlyrRefGetPlayer(pRef), pRef[1], pOut, 0);
}

extern "C" void PlyrTrackTurnBone(Object_80039F5C *p, Vector_80039F5C *pTarget, int bone)
{
    Object_8003DEC4 *pObject = (Object_8003DEC4 *)p->mpUnknown4;
    Block_8009C6F4 *pBlock = (Block_8009C6F4 *)&p->mUnknown16;
    float m[4][4];
    Vector_80039F5C pos;
    Vector_80039F5C dir;
    short rot;
    int angle;

    MatPush();
    MatTranslate((float *)&pObject->mUnknown100->mUnknown8[8 + bone * 16]);
    MatScalePos(pObject->mUnknown24);
    MatStore((float *)m);
    MatGetPos((float *)&pos);
    Vec3Sub(&dir, pTarget, &pos);
    MatTranspose();
    Vec3Mat33Mul(&dir, &dir);
    MatPop();
    angle = -MathArcTan2(dir.mZ, dir.mX);
    angle += 0x400000;
    if (angle > _PlyrTrack_iMaxTurnYaw) {
        angle = _PlyrTrack_iMaxTurnYaw;
    } else if (angle < _PlyrTrack_iMinTurnYaw) {
        angle = _PlyrTrack_iMinTurnYaw;
    }
    angle >>= 8;
    rot = angle;
    if (pBlock->mUnknown8 != 6) {
        short prev;

        if (bone == 29) {
            prev = pBlock->mUnknownC;
        } else {
            prev = pBlock->mUnknownE;
        }
        rot = (rot * (int)pBlock->mUnknown8 + prev * (6 - (int)pBlock->mUnknown8)) / 6;
    }
    pObject->mUnknown44.mUnknown48[bone * 3 + 1] = rot;
    pObject->mUnknown44.mUnknown48[bone * 3] = 0;
    pObject->mUnknown44.mUnknown48[bone * 3 + 2] = 0;
}

extern "C" void PlyrTrackApplyHeadTurn(Object_80039F5C *p)
{
    Object_8003DEC4 *pObject = (Object_8003DEC4 *)p->mpUnknown4;

    if (!(pObject->mUnknown20 & 0x80)) {
        Block_8009C6F4 *pBlock = (Block_8009C6F4 *)&p->mUnknown16;

        if (pBlock->mUnknown0 == 2) {
            Vector_80039F5C *pTarget = &pBlock->mEntries[pBlock->mUnknown4].mUnknown4;

            MatPush();
            MatLoad((float *)pObject->mUnknown44.mUnknown52[13]);
            if (pBlock->mUnknown8 < 6) {
                pBlock->mUnknown8++;
            }
            PlyrTrackTurnBone(p, pTarget, 29);
            PlyrTrackTurnBone(p, pTarget, 28);
            MatPop();
        } else {
            short *pRot29 = &pObject->mUnknown44.mUnknown48[29 * 3];
            short *pRot28;

            pRot29[0] = pRot29[1] = pRot29[2] = 0;
            pRot28 = &pObject->mUnknown44.mUnknown48[28 * 3];
            pRot28[0] = pRot28[1] = pRot28[2] = 0;
        }
    }
}

extern "C" void PlyrTrackGetHeadPos(Object_80039F5C *p, Vector_80039F5C *pOut)
{
    Object_8003DEC4 *pObject = (Object_8003DEC4 *)p->mpUnknown4;

    MatPush();
    MatLoad((float *)pObject->mUnknown44.mUnknown52[13]);
    Vec3Mat34Mul(pOut, &_PlyrTrack_vHeadOffset);
    MatPop();
}

extern "C" void PlyrTrackApplyHands(Object_80039F5C *p)
{
}

extern "C" unsigned char *PlyrTrackStartHead(Object_80039F5C *p,
                                      void (*pCallback)(Object_80039F5C *, Vector_80039F5C *, void *), int a,
                                      int b)
{
    PlyrIKEntry_t *pEntries = (PlyrIKEntry_t *)p->mUnknown816;
    Block_8009C6F4 *pBlock = (Block_8009C6F4 *)&p->mUnknown16;
    Vector_80039F5C pos;
    Entry_8009C684 *pEntry;

    if (pBlock->mUnknown0 == 3) {
        pBlock->mUnknown0 = 2;
    }
    PlyrTrackGetHeadPos(p, &pos);
    pEntry = PlyrTrackStart(pEntries, pBlock, pCallback, &pos, a, 0, b);
    if (p->mIdBytes[3] == 1) {
        PlyrIKSetParams(pEntries, 0, _PlyrTrack_aiHeadIKParamsSide1);
    } else {
        PlyrIKSetParams(pEntries, 0, _PlyrTrack_aiHeadIKParamsSide2);
    }
    PlyrPoseStartBlink((Object_8003DEC4 *)p->mpUnknown4);
    pBlock->mUnknownE = pBlock->mUnknownC = pBlock->mUnknown8 = 0;
    return pEntry->mUnknown10;
}

extern "C" unsigned char *PlyrTrackStartHand(Object_80039F5C *p,
                                      void (*pCallback)(Object_80039F5C *, Vector_80039F5C *, void *), int right,
                                      int a, int b)
{
    Vector_80039F5C pos = {0.0f};
    Quat_801EB488 angles;
    PlyrIKEntry_t *pEntries;
    Block_8009C6F4 *pBlock;
    const char *pName;
    int side;
    Entry_8009C684 *pEntry;

    pEntries = (PlyrIKEntry_t *)p->mUnknown816;
    if (right == 0) {
        pBlock = (Block_8009C6F4 *)&p->mUnknown108;
        pName = "lwrist";
        side = 1;
    } else {
        pBlock = (Block_8009C6F4 *)&p->mUnknown200;
        pName = "rwrist";
        side = 2;
    }
    PlyrGetJointWorldPos(p, CharSkelGetJointByName(p->mpUnknown4->mpUnknown100, pName), &pos, &angles);
    MatPush();
    MatLoad(p->mUnknown704[0]);
    Vec3Mat34Mul(&pos, &pos);
    MatPop();
    pEntry = PlyrTrackStart(pEntries, pBlock, pCallback, &pos, a, side, b);
    if (pEntry) {
        return pEntry->mUnknown10;
    }
    return 0;
}

extern "C" void PlyrTrackUpdateAll(Object_80039F5C *p)
{
    Block_8009C6F4 *pBlock = (Block_8009C6F4 *)&p->mUnknown16;
    unsigned char active = PlyrTrackUpdate(p, pBlock);

    if (active) {
        active = PlyrTrackCheckHeadLimit(p, pBlock);
    }
    active |= PlyrTrackUpdate(p, (Block_8009C6F4 *)&p->mUnknown108);
    active |= PlyrTrackUpdate(p, (Block_8009C6F4 *)&p->mUnknown200);
    PlyrTurnUpdateTwist(p);
    if (active) {
        PlyrIKUpdate((PlyrIKEntry_t *)p->mUnknown816);
    }
    PlyrTrackApplyHands(p);
    PlyrTrackApplyHeadTurn(p);
}

extern "C" void PlyrTrackRelease(Object_80039F5C *p, Block_8009C6F4 *pBlock, int a)
{
    if (pBlock->mUnknown0 == 2) {
        pBlock->mUnknown4 = pBlock->mUnknown4 == 0;
        pBlock->mEntries[pBlock->mUnknown4].mpCallback0 = 0;
        pBlock->mUnknown0 = 3;
        PlyrIKReleaseTarget((PlyrIKEntry_t *)p->mUnknown816, pBlock->mUnknown6, a);
    }
}

extern "C" void PlyrTrackHeadOnJoint(Object_80039F5C *p, int ref, int joint, int a, int b)
{
    int *pData = (int *)PlyrTrackStartHead(p, (void (*)(Object_80039F5C *, Vector_80039F5C *, void *))PlyrTrackTargetJoint, a, b);

    pData[0] = ref;
    pData[1] = joint;
}

extern "C" void PlyrTrackInit(Block_8009C6F4 *pBlock, AnimPose_t *pPose)
{
    int *pInts = pBlock->mUnknown1C;
    Vector_80039F5C *pVec = &pBlock->mUnknown10;

    pBlock->mUnknown6 = pBlock->mUnknown4 = 0;
    pBlock->mUnknown0 = 1;
    pBlock->mpPose = pPose;
    pInts[0] = pInts[1] = pInts[2] = 0;
    pVec->mX = pVec->mY = pVec->mZ = 0.0f;
}

extern "C" void PlyrTrackDisable(Object_80039F5C *p, Block_8009C6F4 *pBlock, int a)
{
    switch (pBlock->mUnknown0) {
    case 0:
        break;
    case 2:
        pBlock->mUnknown4 = pBlock->mUnknown4 == 0;
        pBlock->mEntries[pBlock->mUnknown4].mpCallback0 = 0;
        pBlock->mUnknown0 = 4;
        PlyrIKReleaseTarget((PlyrIKEntry_t *)p->mUnknown816, pBlock->mUnknown6, a);
        break;
    case 3:
        pBlock->mUnknown0 = 4;
        break;
    case 1:
        pBlock->mUnknown0 = 0;
        break;
    case 4:
        break;
    }
}

extern "C" void PlyrTrackEnable(void *p, int *pState)
{
    switch (*pState) {
    case 1:
    case 2:
    case 3:
        break;
    case 4:
        *pState = 3;
        break;
    case 0:
        *pState = 1;
        break;
    }
}

extern "C" int PlyrTrackIsInView(Object_80039F5C *p, Object_80039F5C *pOther, int limit)
{
    FieldPoint_t delta;

    Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
    return MathAngleDiff(MathArcTan2(delta.mY, delta.mX), p->mMotion.mFacing) < limit;
}

extern "C" void PlyrTrackPickLookTarget(Object_80039F5C *p)
{
    int ref = 0;

    if (PlyrMgrExists() != 0) {
        int i;
        int index;
        int *pTable;
        int *pRef;
        int count = 14;

        PracticeIsActive();
        i = 0;
        index = SyncRandGetRange(0, count);
        pTable = _PlyrTrack_aiLookTargets;
        pRef = &pTable[index];
        while (i < count) {
            Object_80039F5C *pOther;

            ref = *pRef;
            pOther = PlyrRefGetPlayer(&ref);
            if (pOther != p && PlyrTrackIsInView(p, pOther, 0x155555) == 1) {
                break;
            }
            index++;
            pRef++;
            if (index >= count) {
                pRef = pTable;
                index = 0;
            }
            i++;
        }
        if (i < count) {
            PlyrTrackHeadOnJoint(p, ref, 13, 15, 0);
            p->mUnknown292 = ref;
            p->mUnknown296 = SyncRandGetRange(0, 120) + 30;
        } else {
            PlyrTrackStopLook(p);
        }
    }
}

extern "C" void PlyrTrackStopLook(Object_80039F5C *p)
{
    if (p->mUnknown292 != 0) {
        PlyrTrackRelease(p, (Block_8009C6F4 *)&p->mUnknown16, 15);
        p->mUnknown292 = 0;
    }
}

extern "C" int PlyrTrackUpdateLook(Object_80039F5C *p)
{
    if (p->mUnknown292 != 0) {
        p->mUnknown296--;
        if (PlyrTrackIsInView(p, PlyrRefGetPlayer(&p->mUnknown292), 0x155555) == 0 || p->mUnknown296 < 0) {
            PlyrTrackPickLookTarget(p);
        }
    } else {
        PlyrTrackPickLookTarget(p);
    }
    return p->mUnknown292 == 0;
}

extern "C" int PlyrTrackLookAtPlayer(Object_80039F5C *p, Object_80039F5C *pOther)
{
    if (p->mUnknown292 == 0) {
        if (PlyrTrackIsInView(p, pOther, 0x471C72) == 1) {
            int ref;

            PlyrRefSetPlayer(pOther, &ref);
            PlyrTrackHeadOnJoint(p, ref, 26, 15, 1);
            p->mUnknown296 = 300;
            p->mUnknown292 = ref;
        }
    } else if (PlyrTrackIsInView(p, pOther, 0x471C72) == 0) {
        PlyrTrackStopLook(p);
    }
    return p->mUnknown292 == 0;
}
