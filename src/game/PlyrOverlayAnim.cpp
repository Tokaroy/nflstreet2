// PlyrOverlayAnim.cpp: the third animation layer that overlays upper-body
// animations on a player.

extern "C" int PlyrOverlayAnimTableCallback(Table_80089904 *table, unsigned short key, void *record,
                           AnimChannel_t *entries, Object_80039F5C *p, unsigned int phase)
{
    Block_801BE60C *block = AnimStGetStateData(p->mpUnknown804, key);
    switch (phase) {
    case 0:
        AnimStSetStateFlags(p->mpUnknown804, key, 1);
        if (p->mUnknown1012[0] < table->mCount) {
            int entry = AnimChanStartAnim(record, entries, table->mEntries[p->mUnknown1012[0]].mUnknown0,
                                    table->mEntries[p->mUnknown1012[0]].mUnknown2, key, p, 1.0f);
            block->mUnknown0Word = entry;
            block->mUnknown4Unsigned =
                (unsigned int)AnimSeqGetOpcodeTime(p->mpUnknown812[entry].mUnknown4C.mpUnknown0, 0x8000);
            p->mpUnknown4->mUnknown20 |= 0x10;
        }
        block->mUnknown8Byte = p->mUnknown1012[2];
        break;
    case 1:
        if (block->mUnknown8Byte == 1 && AnimStGetCurrentState(p->mpUnknown804) == key) {
            AnimWgtLinear_t data;
            data.mUnknown4 = 1;
            data.mUnknown0 = 1.0f;
            AnimStSetStateWeight(p->mpUnknown804, 1.0f, 0.0f, key, 1, &data);
            AnimStStartState(p->mpUnknown804, p->mpUnknown808, p->mpUnknown812, 2, 1.0f, p);
        }
        break;
    case 2:
        if (block->mUnknown8Byte == 1 && AnimStGetCurrentState(p->mpUnknown804) == key
            && (unsigned int)((float)block->mUnknown4Unsigned
                              - AnimSeqGetTime(&p->mpUnknown812[block->mUnknown0Word].mUnknown4C)) <= 7) {
            AnimWgtLinear_t data;
            data.mUnknown4 = 8;
            data.mUnknown0 = 1.0f;
            AnimStSetStateWeight(p->mpUnknown804, 1.0f, 0.0f, key, 1, &data);
            AnimStStartState(p->mpUnknown804, p->mpUnknown808, p->mpUnknown812, 2, 1.0f, p);
        }
        break;
    case 3:
        if (block->mUnknown8Byte == 1) {
            PlyrOverlayAnimSetActive(0);
            if (!PlyrOverlayAnimCountActive(p))
                PlyrPoseClearBlend((Object_8003DEC4 *)p->mpUnknown4);
        }
        break;
    }
    return 0;
}

extern "C" int PlyrOverlayAnimPoseCallback(Table_80089904 *table, unsigned short key, void *record,
                           AnimChannel_t *entries, Object_80039F5C *p, unsigned int phase)
{
    switch (phase) {
    case 0:
        AnimChanStartAnim(record, entries, _PlyrOverlayAnim_iAnimSlot, _PlyrOverlayAnim_iAnimIndex, key, p, 1.0f);
        p->mpUnknown4->mUnknown20 |= 0x10;
        break;
    case 1:
        if (!PlyrOverlayAnimCountActive(p))
            PlyrPoseClearBlend((Object_8003DEC4 *)p->mpUnknown4);
        break;
    case 2:
        break;
    case 3:
        if (!PlyrOverlayAnimCountActive(p))
            PlyrPoseClearBlend((Object_8003DEC4 *)p->mpUnknown4);
        break;
    }
    return 0;
}

extern "C" int PlyrOverlayAnimIndexCallback(Table_80089904 *table, unsigned short key, void *record,
                           AnimChannel_t *entries, Object_80039F5C *p, unsigned int phase)
{
    Block_801BE60C *block = AnimStGetStateData(p->mpUnknown804, key);
    switch (phase) {
    case 0: {
        AnimStSetStateFlags(p->mpUnknown804, key, 1);
        int index = (signed char)p->mUnknown1012[0];
        int entry = AnimChanStartAnim(record, entries, table->mEntries[index].mUnknown0,
                                table->mEntries[index].mUnknown2, key, p, 1.0f);
        block->mUnknown0Word = entry;
        block->mUnknown4Unsigned =
            (unsigned int)AnimSeqGetOpcodeTime(p->mpUnknown812[entry].mUnknown4C.mpUnknown0, 0x8000);
        p->mpUnknown4->mUnknown20 |= 0x10;
        p->mpUnknown4->mUnknown20 &= ~0x40000;
        break;
    }
    case 2:
        if (AnimStGetCurrentState(p->mpUnknown804) == key) {
            p->mpUnknown4->mUnknown20 |= 0x40000;
            if (block->mUnknown4Unsigned
                    - (unsigned int)AnimSeqGetTime(&p->mpUnknown812[block->mUnknown0Word].mUnknown4C) <= 7) {
            AnimWgtLinear_t data;
                data.mUnknown4 = 8;
                data.mUnknown0 = 1.0f;
                AnimStSetStateWeight(p->mpUnknown804, 1.0f, 0.0f, key, 1, &data);
                AnimStStartState(p->mpUnknown804, p->mpUnknown808, p->mpUnknown812, 2, 1.0f, p);
            }
        }
        break;
    case 1:
        if (AnimStGetCurrentState(p->mpUnknown804) == key) {
            AnimWgtLinear_t data;
            data.mUnknown4 = 1;
            data.mUnknown0 = 1.0f;
            AnimStSetStateWeight(p->mpUnknown804, 1.0f, 0.0f, key, 1, &data);
            AnimStStartState(p->mpUnknown804, p->mpUnknown808, p->mpUnknown812, 2, 1.0f, p);
        }
        break;
    case 3:
        if (AnimStGetCurrentState(p->mpUnknown804) == key && !PlyrOverlayAnimCountActive(p))
            PlyrPoseClearBlend((Object_8003DEC4 *)p->mpUnknown4);
        break;
    }
    return 0;
}

extern "C" int PlyrOverlayAnimCountActive(Object_80039F5C *p)
{
    int count = 0;
    int i;

    if (p->mpUnknown808 != 0) {
        for (i = 0; i < p->mpUnknown808->mUnknown4; i++) {
            if (p->mpUnknown812[i].mUnknown1 == 2) {
                count++;
            }
        }
    }
    return count;
}

extern "C" void PlyrOverlayAnimNotify(Object_80039F5C *p, int a, int b)
{
}

extern "C" {
static void _StrippedSetPhaseIndex(Object_80039F5C *p, unsigned char index, unsigned short key)
{
    p->mUnknown1012[0] = index;
    p->mUnknown1012[1] = 0;
    p->mUnknown1012[2] = 0;
    AnimStStartState(p->mpUnknown804, p->mpUnknown808, p->mpUnknown812, key, 1.0f, p);
}
}

extern "C" void PlyrOverlayAnimStopAll(Object_80039F5C *p)
{
    if (p->mpUnknown808 != 0) {
        for (int i = 0; i < p->mpUnknown808->mUnknown4; i++) {
            if (p->mpUnknown812[i].mUnknown1 == 2)
                AnimChanStopAnim(p->mpUnknown808, p->mpUnknown812, i);
        }
        AnimStProcess(p->mpUnknown804, p->mpUnknown808, p->mpUnknown812, p, 1.0f);
        AnimStProcess(p->mpUnknown804, p->mpUnknown808, p->mpUnknown812, p, 1.0f);
    }
    PlyrPoseClearBlend((Object_8003DEC4 *)p->mpUnknown4);
}

extern "C" void PlyrOverlayAnimLoad(void)
{
    AnimStateListing_t listing;
    unsigned int i;
    Object_801BC084 *pRecord;
    PlyrHandClip_t *pClip;

    _PlyrOverlayAnim_bActive = 0;
    AnimFileGetStateAnimList(3, 2, &listing.mTable);
    for (i = 0; i < listing.mTable.mCount; i++) {
        if (listing.mTable.mEntries[i].mpInfo->mValue == 1) {
            int handle = listing.mTable.mEntries[i].mUnknown0;
            int key = listing.mTable.mEntries[i].mUnknown2;
            pRecord = AnimFileGetPtrFromSlot(handle);
            pClip = (PlyrHandClip_t *)AnimFileGetAnimation(pRecord, key);
            for (unsigned int j = 0; j < 1; j++)
                _PlyrOverlayAnim_pFile = AnimFileGetFrame(pRecord, pClip->mUnknown2, handle, pClip->mKeys[j]);
        } else {
            _PlyrOverlayAnim_iAnimSlot = listing.mTable.mEntries[i].mUnknown0;
            _PlyrOverlayAnim_iAnimIndex = listing.mTable.mEntries[i].mUnknown2;
            pRecord = AnimFileGetPtrFromSlot(_PlyrOverlayAnim_iAnimSlot);
            pClip = (PlyrHandClip_t *)AnimFileGetAnimation(pRecord, _PlyrOverlayAnim_iAnimIndex);
            AnimFrameKeys_t *pKeys =
                (AnimFrameKeys_t *)AnimFileGetFrame(pRecord, pClip->mUnknown2, _PlyrOverlayAnim_iAnimSlot, pClip->mKeys[0]);
            _PlyrOverlayAnim_pKeys = pKeys;
            for (unsigned int j = 0; j < pKeys->mCount; j++) {
                pKeys->mKeys[j] &= 0x3F;
                pKeys->mKeys[j] |= 0x4000;
            }
        }
    }
}

extern "C" void PlyrOverlayAnimSetActive(int value)
{
    _PlyrOverlayAnim_bActive = value;
}

extern "C" void PlyrOverlayAnimRegisterCallbacks(void)
{
    Callback_800A3530 *ppCallback = _PlyrOverlayAnim_apHandlers;
    int i;

    for (i = 0; i < 11; i++) {
        *ppCallback++ = PlyrOverlayAnimTableCallback;
    }
    _PlyrOverlayAnim_apHandlers[2] = PlyrOverlayAnimPoseCallback;
    _PlyrOverlayAnim_apHandlers[3] = PlyrOverlayAnimIndexCallback;
    _PlyrOverlayAnim_apHandlers[4] = PlyrOverlayAnimIndexCallback;
    _PlyrOverlayAnim_apHandlers[1] = PlyrOverlayAnimIndexCallback;
    _PlyrOverlayAnim_apHandlers[5] = PlyrOverlayAnimIndexCallback;
}
