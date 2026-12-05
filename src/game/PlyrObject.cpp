// PlyrObject.cpp: the player object core: references, scale, world matrices, joint
// positions, poses, and the default animation-state handlers.


extern "C" void PlyrObjectInit(PlyrInfo_t *p, ObjModel_t *pBlock)
{
    memset(p, 0, 0x408);
    MotionClear(&p->mMotion);
    p->mUnknown768 = 1.0f;
    p->mpUnknown4 = pBlock;
    p->mUnknown292 = 0;
    p->mUnknown776 = 0;
    p->mUnknown777 = 0;
    p->mUnknown772 = 1.0f;
    p->mUnknown9[2] = 1;
    p->mUnknown778 = -1;
    PlyrTurnReset(p);
    PlyrIKClearEntries((PlyrIKEntry_t *)p->mUnknown816);
    PlyrTrackInit((PlyrTrack_t *)&p->mUnknown16, &pBlock->mUnknown44);
    PlyrTrackInit((PlyrTrack_t *)&p->mUnknown108, &pBlock->mUnknown44);
    PlyrTrackInit((PlyrTrack_t *)&p->mUnknown200, &pBlock->mUnknown44);
    p->mpUnknown780 = 0;
}

extern "C" PlyrInfo_t *PlyrRefGetPlayer(int *pRef)
{
    int ref = *pRef;
    int index = ref >> 16 & 0xFF;
    int team = ref >> 8 & 0xFF;
    PlyrInfo_t *p = 0;

    if ((ref & 0xFF) == 1) {
        p = PlyrGet(team, index);
    }
    return p;
}

extern "C" void PlyrRefSetPlayer(PlyrInfo_t *p, int *pRef)
{
    if (p != 0) {
        *pRef = p->mId;
    } else {
        *pRef = 0;
    }
}

extern "C" void PlyrRefSet(int *pRef, int a, int b, int c)
{
    *pRef = a | b << 8 | c << 16;
}

extern "C" void PlyrResetAnimKeys(PlyrInfo_t *p)
{
    p->mUnknown1008.mUnknown0 = p->mUnknown1008.mUnknown1 = p->mUnknown1008.mUnknown2 = p->mUnknown1011 = 0xFF;
    p->mUnknown1012[0] = p->mUnknown1012[1] = p->mUnknown1012[2] = p->mUnknown1012[3] = 0xFF;
}

extern "C" void PlyrSetScale(PlyrInfo_t *p, float scale)
{
    p->mUnknown768 = scale;
    if (p->mpUnknown4 != 0) {
        p->mpUnknown4->mScale = scale;
    }
}

extern "C" void PlyrBuildWorldMatrix(float m[4][4], Vec3_t *pPos, int angle, float scale)
{
    MatPushUnit();
    MatTranslate((float *)pPos);
    MatRotZ(angle + 0x400000);
    MatRotX(0x400000);
    MatScale(scale);
    MatStore((float *)m);
    MatPop();
}

extern "C" void PlyrBuildInverseMatrix(float m[4][4], Vec3_t *pPos, int angle, float scale)
{
    Vec3_t pos;

    MatPushUnit();
    MatScale(1.0f / scale);
    MatRotX(-0x400000);
    MatRotZ(-(angle + 0x400000));
    pos.mX = -pPos->mX;
    pos.mY = -pPos->mY;
    pos.mZ = -pPos->mZ;
    MatTranslate((float *)&pos);
    MatStore((float *)m);
    MatPop();
}

extern "C" void PlyrUpdateMatrices(PlyrInfo_t *p)
{
    PlyrBuildWorldMatrix(p->mUnknown640, &p->mMotion.mPos, p->mMotion.mFacing, p->mUnknown768);
    PlyrBuildInverseMatrix(p->mUnknown704, &p->mMotion.mPos, p->mMotion.mFacing, p->mUnknown768);
}

extern "C" void PlyrGetJointLocal(PlyrInfo_t *p, int joint, Vec3_t *pOut, void *pAngles)
{
    ObjModel_t *pBlock = p->mpUnknown4;

    MatPush();
    MatLoad((float *)pBlock->mUnknown44.mUnknown52[joint]);
    MatGetPos((float *)pOut);
    MatGetRotByOrder((int *)pAngles, 0);
    MatPop();
}

extern "C" void PlyrGetJointWorldPos(PlyrInfo_t *p, int joint, Vec3_t *pOut, void *pAngles)
{
    ObjModel_t *pBlock = p->mpUnknown4;

    MatPush();
    MatLoad((float *)p->mUnknown640);
    MatCat((float *)pBlock->mUnknown44.mUnknown52[joint]);
    MatGetPos((float *)pOut);
    if (pAngles != 0) {
        MatGetRotByOrder((int *)pAngles, 0);
    }
    MatPop();
}

extern "C" void PlyrGetBallHoldTransform(PlyrInfo_t *p, Vec3_t *pOut, Quat_t *pRot)
{
    PlyrGetJointBallTransform(p, pOut, pRot, p->mpUnknown4->mUnknown44.mUnknown6);
}

extern "C" void PlyrGetJointBallTransform(PlyrInfo_t *p, Vec3_t *pOut, Quat_t *pRot, int joint)
{
    ObjModel_t *pBlock = p->mpUnknown4;

    if (joint != -1) {
        float (*m)[4] = pBlock->mUnknown44.mUnknown52[joint];
        QuatEulerAngles_t angles;

        MatPush();
        MatLoad((float *)p->mUnknown640);
        MatCat((float *)m);
        MatTranslate(pBlock->mUnknown44.mUnknown20);
        MatRotZYX(pBlock->mUnknown44.mUnknown36[2], pBlock->mUnknown44.mUnknown36[1],
                    pBlock->mUnknown44.mUnknown36[0]);
        MatGetPos((float *)pOut);
        MatGetRotByOrder((int *)&angles, 0);
        MatPop();
        QuatFromEuler(pRot, angles.mUnknown8, angles.mUnknown4, angles.mUnknown0);
    } else {
        pOut->mX = pOut->mY = pOut->mZ = 0.0f;
        QuatIdentity(pRot);
    }
}

extern "C" void PlyrCopyState(PlyrInfo_t *p, const PlyrInfo_t *pOther)
{
    p->mId = pOther->mId;
    memcpy(&p->mUnknown8, &pOther->mUnknown8, 8);
    memcpy((char *)p + 292, (const char *)pOther + 292, 524);
    p->mUnknown1008Word = pOther->mUnknown1008Word;
    memcpy(p->mUnknown1012, pOther->mUnknown1012, 4);
}

extern "C" void PlyrResetPose(PlyrInfo_t *p, int reset)
{
    ObjModel_t *pBlock;

    if (reset) {
        memset(&p->mUnknown16, 0, 92);
        memset(&p->mUnknown108, 0, 92);
        memset(&p->mUnknown200, 0, 92);
        memset(p->mUnknown816, 0, sizeof(p->mUnknown816));
        PlyrIKClearEntries((PlyrIKEntry_t *)p->mUnknown816);
        pBlock = p->mpUnknown4;
        if (pBlock != 0) {
            PlyrApplyPose(p);
            PlyrPoseSetFromModel(p);
            p->mpUnknown240 = p->mpUnknown148 = p->mpUnknown56 = &pBlock->mUnknown44;
        }
    } else {
        pBlock = p->mpUnknown4;
        if (pBlock != 0) {
            PlyrApplyPose(p);
            PlyrPoseSetFromModel(p);
        }
    }
}

extern "C" int PlyrSyncComparePoseEntries(void *pA, void *pB)
{
    PlyrSyncPoseEntry_t *p = (PlyrSyncPoseEntry_t *)pA;
    PlyrSyncPoseEntry_t *pOther = (PlyrSyncPoseEntry_t *)pB;
    int result = 0;
    // FAKEMATCH: pB's +20 pointer is read two ways, through ppB in the test and through pBase + offset in the
    // else arm; the parallel ppB/offset induction (stepped with ppA) and the dead pBase = 0 below only shape
    // loop.c's giv combination (pB + 20 formed inside the loop, lwzx). Same values and logic.
    Vec3_t **ppA = &p->mpUnknown20;
    int offset = 0;
    Vec3_t **ppB = &pOther->mpUnknown20;
    for (int i = 0; i < 3; i++) {
        result |= SyncStateCompareBytes(&p[i], &pOther[i], 20);
        char *pBase = (char *)pB + 20;
        if (*ppA && *ppB) {
            result |= (*ppA)->mX != (*ppB)->mX;
            result |= (*ppA)->mY != (*ppB)->mY;
            result |= (*ppA)->mZ != (*ppB)->mZ;
        } else {
            result |= *ppA != *(Vec3_t **)(pBase + offset);
            // FAKEMATCH: dead store; a second set of pBase in the loop keeps loop.c from hoisting the base address.
            pBase = 0;
        }
        ppA += 16;
        offset += 64;
        ppB += 16;
    }
    return result;
}

extern "C" int PlyrSyncCompare(PlyrInfo_t *pA, PlyrInfo_t *pB)
{
    int result = SyncStateCompareBytes(pA, pB, 0x310);

    return result | PlyrSyncComparePoseEntries(pA->mUnknown816, pB->mUnknown816);
}

extern "C" void PlyrApplyPose(PlyrInfo_t *p)
{
    PlyrObj_t *pObject = (PlyrObj_t *)p->mpUnknown4;

    pObject->mUnknown24 = p->mUnknown768;
    pObject->mUnknown28 = p->mUnknown772;
    pObject->mUnknown32 = p->mUnknown776;
    PlyrPoseBlendEntries(pObject, AnimMotCreateWeightList(p->mpUnknown796, p->mpUnknown800, p->mpUnknown792));
    PlyrPoseBlendRootAngles(pObject, p->mpUnknown800, p->mpUnknown796->mUnknown4, p->mpUnknown792);
    PlyrTurnApply(p);
    PlyrPoseUpdate(pObject);
}

extern "C" int PlayerAnimStateStartBest(AnimFileStateAnimList_t *pTable, void *a, void *b, PlyrInfo_t *pRecord, unsigned short c)
{
    int index = PlayerAnimTablePickRandomBest(pTable, (unsigned char *)&pRecord->mUnknown1008);

    if (index >= 0) {
        AnimChanStartAnim(a, b, pTable->mEntries[index].mUnknown0, pTable->mEntries[index].mUnknown2, c, pRecord, 1.0f);
    }
    return 0;
}

extern "C" int PlayerAnimStateDefault(AnimFileStateAnimList_t *pTable, unsigned short c, void *a, void *b, PlyrInfo_t *pRecord,
                           unsigned int count)
{
    if (count <= 1) {
        PlayerAnimStateStartBest(pTable, a, b, pRecord, c);
    }
    return 0;
}

extern "C" signed char PlayerAnimTablePickRandomBest(AnimFileStateAnimList_t *pTable, const unsigned char *pValues)
{
    int i;
    int best = -1;
    signed char result = -1;

    for (i = 0; i < pTable->mCount; i++) {
        AnimFileStateAnimInfo_t *pInfo = pTable->mEntries[i].mpInfo;
        int score = SyncRandGetRange(0, 10);
        const unsigned char *pBytes = &pInfo->mValue;
        int k;

        for (k = 0; k < 4; k++) {
            if (pValues[k] == *pBytes++) {
                score += (10 - k) * 10;
            }
        }
        if (score > best) {
            best = score;
            result = i;
        }
    }
    return result;
}

extern "C" int PlayerAnimTablePickBest(AnimFileStateAnimList_t *pTable, const unsigned char *pValues)
{
    int i;
    int best = -1;
    signed char result = -1;

    for (i = 0; i < pTable->mCount; i++) {
        const unsigned char *pBytes = &pTable->mEntries[i].mpInfo->mValue;
        int score = 0;
        int k;

        for (k = 0; k < 4; k++) {
            if (pValues[k] == *pBytes++) {
                score += 10 - k;
            }
        }
        if (score > best) {
            best = score;
            result = i;
        }
    }
    return result;
}

extern "C" void PlayerAnimStateFillDefaults(int (**pCallbacks)(AnimFileStateAnimList_t *, unsigned short, void *, void *,
                                               PlyrInfo_t *, unsigned int),
                            unsigned int count)
{
    unsigned int i;

    for (i = 0; i < count; i++) {
        pCallbacks[i] = PlayerAnimStateDefault;
    }
}

extern "C" float PlayerAnimSlotFindValue(PlyrInfo_t *p, int id)
{
    float result = 0.0f;
    for (unsigned int i = 0; i <= 3; i++) {
        PlayerAnimSlot_t *pRec = &((PlayerAnimSlots_t *)p->mpUnknown792)->mEntries[i];

        if (pRec->mUnknown4 == id) {
            // FAKEMATCH: the float is re-indexed instead of read through pRec, for the target's addi/lfsx order
            result = ((PlayerAnimSlots_t *)p->mpUnknown792)->mEntries[i].mUnknown80;
            break;
        }
    }
    return result;
}
