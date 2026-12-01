// PlyrIK.cpp: inverse-kinematics chains that bend a player's joints toward a target.


extern "C" void PlyrIKCopyJoints(PlyrIKChain_t *pChain, AnimPose_t *pPose, PlyrIKJointSource_t *pSource)
{
    unsigned int count = pChain->mUnknown8;
    unsigned int i;

    for (i = 0; i < count; i++) {
        int index = pSource->mUnknown6;

        pPose->mUnknown48[index * 3 + 0] = pSource->mUnknown0;
        pPose->mUnknown48[index * 3 + 1] = pSource->mUnknown2;
        pPose->mUnknown48[index * 3 + 2] = pSource->mUnknown4;
        pSource++;
    }
}

extern "C" void PlyrIKBlendJoints(PlyrIKChain_t *pChain, AnimPose_t *pPose, PlyrIKJointSource_t *pSource, float t)
{
    unsigned int count = pChain->mUnknown8;
    unsigned int i;
    unsigned int from[3];
    unsigned int to[3];

    for (i = 0; i < count; i++) {
        int index = pSource[i].mUnknown6;

        from[0] = pPose->mUnknown48[index * 3 + 0] << 8;
        from[1] = pPose->mUnknown48[index * 3 + 1] << 8;
        from[2] = pPose->mUnknown48[index * 3 + 2] << 8;
        to[0] = pSource[i].mUnknown0 << 8;
        to[1] = pSource[i].mUnknown2 << 8;
        to[2] = pSource[i].mUnknown4 << 8;
        Orient3Lerp(to, to, from, t);
        pPose->mUnknown48[index * 3 + 0] = to[0] >> 8;
        pPose->mUnknown48[index * 3 + 1] = to[1] >> 8;
        pPose->mUnknown48[index * 3 + 2] = to[2] >> 8;
    }
}

// FAKEMATCH: invented bodies; only their constant pools are evidenced
extern "C" {
static void _StrippedClearFirst(float *p)
{
    p[0] = 0.0f;
}

static void _StrippedFillZeroLimits(float *p)
{
    p[0] = 0.0f;
    p[1] = 3.5f;
    p[2] = 3.0f;
}
}

extern "C" void PlyrIKSolveChain(PlyrIKEntry_t *p, void *pResult, float *pTarget)
{
    PlyrIKChain_t *pChain = (PlyrIKChain_t *)p->mpUnknown8;

    pChain->mUnknown8 = 0;
    switch (pChain->mType) {
    case 0:
        CharIKSolveLookAt(pChain, pResult, p->mpUnknown0, p->mpUnknown4, pTarget, p->mUnknown30);
        break;
    case 1:
        CharIKSolveCCD(pChain, pResult, p->mpUnknown0, p->mpUnknown4, pTarget, (int)(float)_PlyrIK_iSolveIterations);
        break;
    }
}

extern "C" void PlyrIKUpdateEntry(PlyrIKEntry_t *p)
{
    Vector_80039F5C *pMax;
    Vector_80039F5C *pAccel;

    if (p->mpUnknown14 != 0) {
        PlyrIKSolveChain(p, _PlyrIK_aJoints, &p->mUnknown18.mX);
        if (p->mUnknownC == 1.0f) {
            PlyrIKCopyJoints((PlyrIKChain_t *)p->mpUnknown8, p->mpUnknown0, _PlyrIK_aJoints);
        } else {
            PlyrIKBlendJoints((PlyrIKChain_t *)p->mpUnknown8, p->mpUnknown0, _PlyrIK_aJoints, p->mUnknownC);
        }
        pMax = &_PlyrIK_avLerpMax[p->mUnknown3D];
        pAccel = &_PlyrIK_avLerpAccel[p->mUnknown3D];
        CamLerp(&p->mUnknown18.mX, &p->mUnknown24.mX, p->mpUnknown14->mX, pMax->mX, pAccel->mX);
        CamLerp(&p->mUnknown18.mY, &p->mUnknown24.mY, p->mpUnknown14->mY, pMax->mY, pAccel->mY);
        CamLerp(&p->mUnknown18.mZ, &p->mUnknown24.mZ, p->mpUnknown14->mZ, pMax->mZ, pAccel->mZ);
    } else {
        PlyrIKSolveChain(p, _PlyrIK_aJoints, &p->mUnknown18.mX);
        PlyrIKBlendJoints((PlyrIKChain_t *)p->mpUnknown8, p->mpUnknown0, _PlyrIK_aJoints, 1.0f - p->mUnknownC);
    }
    if (p->mUnknown10 != 0.0f) {
        p->mUnknownC += p->mUnknown10;
        if (p->mUnknownC >= 1.0f) {
            p->mUnknownC = 1.0f;
            p->mUnknown10 = 0.0f;
        }
    }
    if (p->mpUnknown14 == 0 && p->mUnknownC == 1.0f) {
        p->mUnknown3C = 0;
    }
}

extern "C" void PlyrIKInit(void *pRes, unsigned int index, unsigned int count)
{
    unsigned int size;
    PlyrIKLimit_t *pItems;
    unsigned int i;

    _PlyrIK_bInitialized = 1;
    _PlyrIK_pPool = (PlyrIKPool_t *)fn_801D2B7C(sizeof(PlyrIKPool_t), 0, 0);
    memset(_PlyrIK_pPool, 0, sizeof(PlyrIKPool_t));
    _PlyrIK_pPool->mCount = 3;
    size = ResGetSize(pRes, index);
    _PlyrIK_pLimits = (PlyrIKLimit_t *)fn_801D2B7C(size * count, 0, 0);
    pItems = _PlyrIK_pLimits;
    _PlyrIK_iLimitsPerSet = size / sizeof(PlyrIKLimit_t);
    for (i = 0; i < count; i++) {
        memcpy(pItems, _PlyrIK_aDefaultLimits, _PlyrIK_iLimitsPerSet * sizeof(PlyrIKLimit_t));
        pItems += _PlyrIK_iLimitsPerSet;
    }
    CharIKEnableLimits(1);
}

extern "C" void PlyrIKShutdown(void)
{
    unsigned int count = _PlyrIK_pPool->mCount;
    unsigned int i;

    for (i = 0; i < count; i++) {
        fn_801D2BD0(_PlyrIK_pPool->mpUnknown4[i]);
    }
    fn_801D2BD0(_PlyrIK_pPool);
    fn_801D2BD0(_PlyrIK_pLimits);
    _PlyrIK_bInitialized = 0;
}

extern "C" void PlyrIKCreateChain(int index, void *p, const char *pNameA, const char *pNameB, int value)
{
    int a = CharSkelGetJointByName(p, pNameA);
    int b = CharSkelGetJointByName(p, pNameB);

    _PlyrIK_pPool->mpUnknown4[index] = CharIKCreateChain(p, a, b, value);
}

extern "C" void PlyrIKClearEntries(PlyrIKEntry_t *p)
{
    memset(p, 0, 3 * sizeof(PlyrIKEntry_t));
}

extern "C" void PlyrIKSetupEntry(PlyrIKEntry_t *p, int index, AnimPose_t *pPose, int b, int c)
{
    PlyrIKEntry_t *pEntry = p + index;

    if (pEntry->mUnknown3C == 0) {
        pEntry->mpUnknown0 = pPose;
        pEntry->mpUnknown14 = 0;
        pEntry->mpUnknown4 = &_PlyrIK_pLimits[b * _PlyrIK_iLimitsPerSet];
        pEntry->mpUnknown8 = _PlyrIK_pPool->mpUnknown4[index];
    }
    pEntry->mUnknown3D = c;
}

extern "C" void PlyrIKSetTarget(PlyrIKEntry_t *pEntries, int index, Vector_80039F5C *pTarget, unsigned int count)
{
    PlyrIKEntry_t *p = &pEntries[index];

    if (p->mpUnknown14 == 0) {
        if (p->mUnknown3C == 0) {
            p->mUnknownC = 1.0f / count;
            p->mUnknown18.mX = pTarget->mX;
            p->mUnknown18.mY = pTarget->mY;
            p->mUnknown18.mZ = pTarget->mZ;
            Vector_80039F5C *pVector = &p->mUnknown24;

            pVector->mX = pVector->mY = pVector->mZ = 0.0f;
            p->mUnknown3C = 1;
        } else {
            p->mUnknownC = 1.0f - p->mUnknownC;
        }
        p->mUnknown10 = 1.0f / count;
    }
    p->mpUnknown14 = pTarget;
}

extern "C" void PlyrIKReleaseTarget(PlyrIKEntry_t *p, int index, unsigned int count)
{
    PlyrIKEntry_t *pEntry = p + index;

    if (pEntry->mpUnknown14 != 0) {
        pEntry->mUnknownC = pEntry->mUnknown10 = 1.0f / count;
        pEntry->mUnknown3C = 1;
        pEntry->mpUnknown14 = 0;
    }
}

extern "C" void PlyrIKSetParams(PlyrIKEntry_t *p, int index, int *pValue)
{
    PlyrIKEntry_t *pEntry = p + index;

    pEntry->mUnknown30[0] = pValue[0];
    pEntry->mUnknown30[1] = pValue[1];
    pEntry->mUnknown30[2] = pValue[2];
}

extern "C" int PlyrIKIsActive(PlyrIKEntry_t *p, int index)
{
    PlyrIKEntry_t *pEntry = p + index;

    return pEntry->mUnknown3C;
}

extern "C" void PlyrIKUpdate(PlyrIKEntry_t *p)
{
    unsigned int count = _PlyrIK_pPool->mCount;
    unsigned int i;

    for (i = 0; i < count; i++) {
        if (p[i].mUnknown0 != 0 && p[i].mUnknown3C != 0) {
            PlyrIKUpdateEntry(&p[i]);
        }
    }
}
