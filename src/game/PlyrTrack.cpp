// PlyrTrack.cpp: head look and wrist reach tracking, so players look at and reach
// for the ball and other players.


extern "C" int PlyrTrackSetEntry(PlyrTrackEntry_t *pEntry, PlyrIKEntry_t *pEntries,
                           void (*pCallback)(PlyrInfo_t *, Vec3_t *, void *), int b, int c)
{
    memset(pEntry->mUnknown10, 0, 8);
    pEntry->mpCallback0 = pCallback;
    if (c == 0) {
        c = 6;
    }
    PlyrIKSetTarget(pEntries, b, &pEntry->mUnknown4, c);
    return 2;
}

extern "C" PlyrTrackEntry_t *PlyrTrackStart(PlyrIKEntry_t *pEntries, PlyrTrack_t *pBlock,
                                       void (*pCallback)(PlyrInfo_t *, Vec3_t *, void *),
                                       Vec3_t *pVec, int c, int b, int d)
{
    PlyrTrackEntry_t *pEntry = 0;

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

extern "C" int PlyrTrackIsOutsideLimit(Vec3_t *pVec)
{
    FieldPoint_t point;
    int angle;

    point.mX = pVec->mX;
    point.mY = pVec->mZ;
    angle = (point.Heading() - 0x400000) << 8 >> 8;

    angle = abs(angle);
    return angle > _PlyrTrack_iLookLimit;
}

extern "C" unsigned char PlyrTrackCheckHeadLimit(PlyrInfo_t *p, PlyrTrack_t *pBlock)
{
    PlyrTrackEntry_t *pEntry = &pBlock->mEntries[pBlock->mUnknown4];

    if (pBlock->mUnknown0 == 2 && PlyrTrackIsOutsideLimit(&pEntry->mUnknown4) == 1) {
        PlyrTrackRelease(p, pBlock, 6);
    }
    return pBlock->mUnknown0 > 1;
}

extern "C" unsigned char PlyrTrackUpdate(PlyrInfo_t *p, PlyrTrack_t *pBlock)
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
        PlyrTrackEntry_t *pEntry = &pBlock->mEntries[index];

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

extern "C" void PlyrTrackTargetJoint(void *p, Vec3_t *pOut, int *pRef)
{
    PlyrGetJointWorldPos(PlyrRefGetPlayer(pRef), pRef[1], pOut, 0);
}

extern "C" void PlyrTrackTurnBone(PlyrInfo_t *p, Vec3_t *pTarget, int bone)
{
    PlyrObj_t *pObject = (PlyrObj_t *)p->mpUnknown4;
    PlyrTrack_t *pBlock = (PlyrTrack_t *)&p->mUnknown16;
    float m[4][4];
    Vec3_t pos;
    Vec3_t dir;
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

extern "C" void PlyrTrackApplyHeadTurn(PlyrInfo_t *p)
{
    PlyrObj_t *pObject = (PlyrObj_t *)p->mpUnknown4;

    if (!(pObject->mUnknown20 & 0x80)) {
        PlyrTrack_t *pBlock = (PlyrTrack_t *)&p->mUnknown16;

        if (pBlock->mUnknown0 == 2) {
            Vec3_t *pTarget = &pBlock->mEntries[pBlock->mUnknown4].mUnknown4;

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

extern "C" void PlyrTrackGetHeadPos(PlyrInfo_t *p, Vec3_t *pOut)
{
    PlyrObj_t *pObject = (PlyrObj_t *)p->mpUnknown4;

    MatPush();
    MatLoad((float *)pObject->mUnknown44.mUnknown52[13]);
    Vec3Mat34Mul(pOut, &_PlyrTrack_vHeadOffset);
    MatPop();
}

extern "C" void PlyrTrackApplyHands(PlyrInfo_t *p)
{
}

extern "C" unsigned char *PlyrTrackStartHead(PlyrInfo_t *p,
                                      void (*pCallback)(PlyrInfo_t *, Vec3_t *, void *), int a,
                                      int b)
{
    PlyrIKEntry_t *pEntries = (PlyrIKEntry_t *)p->mUnknown816;
    PlyrTrack_t *pBlock = (PlyrTrack_t *)&p->mUnknown16;
    Vec3_t pos;
    PlyrTrackEntry_t *pEntry;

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
    PlyrPoseStartBlink((PlyrObj_t *)p->mpUnknown4);
    pBlock->mUnknownE = pBlock->mUnknownC = pBlock->mUnknown8 = 0;
    return pEntry->mUnknown10;
}

extern "C" unsigned char *PlyrTrackStartHand(PlyrInfo_t *p,
                                      void (*pCallback)(PlyrInfo_t *, Vec3_t *, void *), int right,
                                      int a, int b)
{
    Vec3_t pos = {0.0f};
    Quat_t angles;
    PlyrIKEntry_t *pEntries;
    PlyrTrack_t *pBlock;
    const char *pName;
    int side;
    PlyrTrackEntry_t *pEntry;

    pEntries = (PlyrIKEntry_t *)p->mUnknown816;
    if (right == 0) {
        pBlock = (PlyrTrack_t *)&p->mUnknown108;
        pName = "lwrist";
        side = 1;
    } else {
        pBlock = (PlyrTrack_t *)&p->mUnknown200;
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

extern "C" void PlyrTrackUpdateAll(PlyrInfo_t *p)
{
    PlyrTrack_t *pBlock = (PlyrTrack_t *)&p->mUnknown16;
    unsigned char active = PlyrTrackUpdate(p, pBlock);

    if (active) {
        active = PlyrTrackCheckHeadLimit(p, pBlock);
    }
    active |= PlyrTrackUpdate(p, (PlyrTrack_t *)&p->mUnknown108);
    active |= PlyrTrackUpdate(p, (PlyrTrack_t *)&p->mUnknown200);
    PlyrTurnUpdateTwist(p);
    if (active) {
        PlyrIKUpdate((PlyrIKEntry_t *)p->mUnknown816);
    }
    PlyrTrackApplyHands(p);
    PlyrTrackApplyHeadTurn(p);
}

extern "C" void PlyrTrackRelease(PlyrInfo_t *p, PlyrTrack_t *pBlock, int a)
{
    if (pBlock->mUnknown0 == 2) {
        pBlock->mUnknown4 = pBlock->mUnknown4 == 0;
        pBlock->mEntries[pBlock->mUnknown4].mpCallback0 = 0;
        pBlock->mUnknown0 = 3;
        PlyrIKReleaseTarget((PlyrIKEntry_t *)p->mUnknown816, pBlock->mUnknown6, a);
    }
}

extern "C" int *PlyrTrackHeadOnJoint(PlyrInfo_t *p, int ref, int joint, int a, int b)
{
    int *pData = (int *)PlyrTrackStartHead(p, (void (*)(PlyrInfo_t *, Vec3_t *, void *))PlyrTrackTargetJoint, a, b);

    pData[0] = ref;
    pData[1] = joint;
    return pData;
}

extern "C" void PlyrTrackInit(PlyrTrack_t *pBlock, AnimPose_t *pPose)
{
    int *pInts = pBlock->mUnknown1C;
    Vec3_t *pVec = &pBlock->mUnknown10;

    pBlock->mUnknown6 = pBlock->mUnknown4 = 0;
    pBlock->mUnknown0 = 1;
    pBlock->mpPose = pPose;
    pInts[0] = pInts[1] = pInts[2] = 0;
    pVec->mX = pVec->mY = pVec->mZ = 0.0f;
}

extern "C" void PlyrTrackDisable(PlyrInfo_t *p, PlyrTrack_t *pBlock, int a)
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

extern "C" int PlyrTrackIsInView(PlyrInfo_t *p, PlyrInfo_t *pOther, int limit)
{
    FieldPoint_t delta;

    Vec2Sub(&delta, &pOther->mMotion.mPos, &p->mMotion.mPos);
    return MathAngleDiff(MathArcTan2(delta.mY, delta.mX), p->mMotion.mFacing) < limit;
}

extern "C" void PlyrTrackPickLookTarget(PlyrInfo_t *p)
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
            PlyrInfo_t *pOther;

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

extern "C" void PlyrTrackStopLook(PlyrInfo_t *p)
{
    if (p->mUnknown292 != 0) {
        PlyrTrackRelease(p, (PlyrTrack_t *)&p->mUnknown16, 15);
        p->mUnknown292 = 0;
    }
}

extern "C" int PlyrTrackUpdateLook(PlyrInfo_t *p)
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

extern "C" int PlyrTrackLookAtPlayer(PlyrInfo_t *p, PlyrInfo_t *pOther)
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
