// PlyrHand.cpp: player hand poses (gripping, open hands) on their own animation
// channel.


extern "C" int PlyrHandAnimChannelCallback(Table_80089904 *pTable, unsigned short key, void *pA,
                           AnimChannel_t *pRecords, PlyrSlot_t *p, unsigned int phase)
{
    int side;
    Object_8003DEC4 *pObject;
    Block_801BE60C *pBlock;

    if (pRecords == p->mUnknown4032[0]) {
        side = 0;
    } else {
        side = pRecords == p->mUnknown4032[1];
    }
    pObject = (Object_8003DEC4 *)p->mObject.mpUnknown4;
    pBlock = AnimStGetStateData(p->mUnknown4528[side], key);
    switch (phase) {
    case 0:
        AnimChanStartAnim(pA, pRecords,
                    pTable->mEntries[p->mObject.mUnknown1008.mUnknown0 | (p->mObject.mUnknown1008.mUnknown1 << 8)].mUnknown0,
                    pTable->mEntries[p->mObject.mUnknown1008.mUnknown0 | (p->mObject.mUnknown1008.mUnknown1 << 8)].mUnknown2,
                    key, 0, 1.0f);
        pObject->mUnknown20 |= 0x20;
        pObject->mUnknown116[side].mUnknown0 = 1;
        pBlock->mUnknown0 = side;
        break;
    case 1:
        if (side == 1) {
            pObject->mUnknown20 &= ~0x20;
        }
        pObject->mUnknown116[pBlock->mUnknown0].mUnknown0 = 0;
        break;
    case 2:
        break;
    }
    return 0;
}

extern "C" void PlyrHandSetPose(PlyrPosePart_t *pElements, int value, unsigned int duration, int index)
{
    PlyrPosePart_t *p;

    duration = duration == 0 ? 1 : duration;
    duration = duration > 255 ? 255 : duration;
    p = &pElements[index];
    if (p->mUnknown0 == 0 && (signed char)p->mUnknown4 != value && value <= 10) {
        p->mUnknown5 = value;
        p->mUnknown6 = duration;
        p->mUnknown8 = 0;
        p->mUnknown0 = 1;
    }
}

extern "C" void PlyrHandSetPoseFor(Object_80039F5C *p, int value, unsigned int duration, int index)
{
    if (p != 0) {
        PlyrHandSetPose(((Object_8003DEC4 *)p->mpUnknown4)->mUnknown116, value, duration, index);
    }
}

extern "C" void PlyrHandSetPoseByKey(Object_80039F5C *p, int key, unsigned int duration, int index)
{
    int value = _PlyrHand_aPoseByKey[key];

    if (p != 0) {
        PlyrHandSetPose(((Object_8003DEC4 *)p->mpUnknown4)->mUnknown116, value, duration, index);
    }
}

extern "C" void PlyrHandOpcodeSetPose(Object_80039F5C *p, int mirror)
{
    int key = AnimSeqGetOpcodeParameter();
    unsigned int index = 0;
    int value = 0;
    unsigned char duration;

    if (p != 0) {
        index = p->mIdBytes[3];
    }
    switch (index) {
    case 1:
    case 2:
    case 3:
        value = _PlyrHand_aPoseByKey[key];
        break;
    }
    if (p != 0 && value == 9 && p->mpState->mId == 15
        && AssignPlayInfoGetBallRelease(((State_800FDA58 *)&p->mUnknown336)->mUnknown3Byte)->mUnknown1D == 4) {
        value = 5;
    }
    key = AnimSeqGetOpcodeParameter();
    index = _PlyrHand_auPoseIndex[key];
    duration = AnimSeqGetOpcodeParameter();
    if (mirror != 0) {
        index = index != 1;
    }
    if (p != 0) {
        Block_80170E64 *pBody = p->mpUnknown4;

        switch (p->mIdBytes[3]) {
        case 1:
        case 2:
        case 3:
            PlyrHandSetPose(((Object_8003DEC4 *)pBody)->mUnknown116, value, duration, index);
            break;
        }
    }
}

extern "C" void PlyrHandOpcodeNull(Object_80039F5C *p)
{
}

extern "C" void PlyrHandOpcodeSetBothPoses(Object_80039F5C *p)
{
    int key = AnimSeqGetOpcodeParameter();
    int value = _PlyrHand_aPoseByKey[key];
    unsigned char duration = AnimSeqGetOpcodeParameter();

    if (p != 0) {
        PlyrPosePart_t *pElements = ((Object_8003DEC4 *)p->mpUnknown4)->mUnknown116;

        PlyrHandSetPose(pElements, value, duration, 0);
        PlyrHandSetPose(pElements, value, duration, 1);
    }
}

extern "C" int PlyrHandUpdateBlend(PlyrPosePart_t *pElements, unsigned int index)
{
    PlyrPosePart_t *p = &pElements[index];
    int result = 0;

    if (p->mUnknown6 == 0) {
        return result;
    }
    if ((p->mUnknown8 >> 4) >= p->mUnknown6) {
        p->mUnknown6 = 0;
        p->mUnknown4 = p->mUnknown5;
        p->mUnknown8 = 0;
        p->mUnknown0 = 0;
    } else {
        result = 1;
    }
    p->mUnknown8 += 16;
    return result;
}

extern "C" int PlyrHandGetPartIndex(PlyrPosePart_t *pElements, unsigned int index)
{
    return _PlyrHand_aPartIndex[pElements[index].mUnknown4][index];
}

extern "C" void PlyrHandInitPose(Object_8003DEC4 *pObject, PlyrPosePart_t *pElement, int a)
{
    memset(pElement, 0, sizeof(PlyrPosePart_t));
    if (a != 0) {
        pElement->mUnknown1[0] = pObject->mUnknown0[0];
        pElement->mUnknown4 = 0;
        pElement->mUnknown8 = 0;
        pElement->mUnknown5 = 0;
        pElement->mUnknown6 = 1;
        pElement->mUnknown0 = 1;
    }
}

extern "C" void PlyrHandLoadFrames(void)
{
    AnimStateListing_t listing;
    unsigned int i;
    int handle;
    int key;
    Object_801BC084 *pRecord;
    PlyrHandClip_t *pClip;

    AnimFileGetStateAnimList(4, 1, &listing.mTable);
    handle = listing.mTable.mEntries[0].mUnknown0;
    key = listing.mTable.mEntries[0].mUnknown2;
    pRecord = AnimFileGetPtrFromSlot(handle);
    pClip = (PlyrHandClip_t *)AnimFileGetAnimation(pRecord, key);
    for (i = 0; i <= 10; i++) {
        _PlyrHand_apFrames[i] = AnimFileGetFrame(pRecord, pClip->mUnknown2, handle, pClip->mKeys[i]);
    }
}

/* Blend between an element's current and next pose, eased over its
   duration. */
extern "C" AnimBlendList *PlyrHandGetBlend(PlyrPosePart_t *pElements, unsigned int index)
{
    AnimBlendList *pBlend = &_PlyrHand_sBlendList;
    PlyrPosePart_t *p = &pElements[index];
    unsigned int length = p->mUnknown6 * 16;
    float t = (float)p->mUnknown8 / (float)length;
    t = (1.0f - MathCos((int)(t * 8388608.0f))) * 0.5f;

    pBlend->mUnknown0 = 2;
    pBlend->mUnknown4[0].mUnknown4 = 1.0f;
    pBlend->mUnknown4[0].mUnknown8 = index == 0;
    pBlend->mUnknown4[0].mpUnknown40 = _PlyrHand_apFrames[(signed char)p->mUnknown5];
    pBlend->mUnknown4[1].mUnknown4 = 1.0f - t;
    pBlend->mUnknown4[1].mUnknown8 = index == 0;
    pBlend->mUnknown4[1].mpUnknown40 = _PlyrHand_apFrames[(signed char)p->mUnknown4];
    return pBlend;
}

extern "C" void PlyrHandAnimStart(PlyrSlot_t *p, int side, unsigned short key)
{
    if (p->mObject.mIdBytes[3] == 1) {
        p->mObject.mUnknown1008.mUnknown0 = key;
        p->mObject.mUnknown1008.mUnknown1 = key >> 8;
        p->mObject.mUnknown1008.mUnknown2 = side;
        if (side == 1) {
            AnimStStartState(p->mUnknown4528[1], &p->mUnknown4008[1], p->mUnknown4032[1], 2, 1.0f, p);
        } else {
            AnimStStartState(p->mUnknown4528[side], &p->mUnknown4008[side], p->mUnknown4032[side], 3, 1.0f, p);
        }
    }
}

extern "C" void PlyrHandOpcodeStartAnim(Object_80039F5C *p)
{
    int key = AnimSeqGetOpcodeParameter();
    int index = _PlyrHand_auAnimIndex[key];

    key = AnimSeqGetOpcodeParameter();
    if (p != 0) {
        PlyrHandAnimStart((PlyrSlot_t *)p, index, key);
    }
}

extern "C" void PlyrHandInitCallbacks(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        _PlyrHand_apHandlers[i] = PlyrHandAnimChannelCallback;
    }
}
