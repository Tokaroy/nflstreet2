// AnimPlayback.cpp: the two animation playback slots used by quarter-end and pause
// screens, with their camera mode and banners.


extern "C" int AnimPlaybackFindFree(void)
{
    int result = -1;
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        if (AnimPlaybackGet(i)->mUnknown0 == -1) {
            result = i;
            break;
        }
    }
    return result;
}

extern "C" int AnimPlaybackSlotAcquire(AnimPlayback_t *pPlayback, int *pSlot)
{
    int load = 1;
    unsigned int i = 0;
    AnmsSeqBank_t *pActor = AnimPlaybackGetScript(pPlayback->mUnknown0, pPlayback->mUnknown4);
    int id = pActor->mUnknown2 + _AnimPlayback_aiSlotBase[pPlayback->mUnknown4];

    for (i = 0; i < 2; i++) {
        if (_AnimPlayback_aSlots[i].mUnknown0 == id) {
            _AnimPlayback_aSlots[i].mUnknown4++;
            load = 0;
            pPlayback->mUnknown8.mWord = i + 5;
            break;
        }
    }
    if (load) {
        for (i = 0; i < 2; i++) {
            if (_AnimPlayback_aSlots[i].mUnknown4 == 0) {
                AnimFileLoadSeqDynamicAsync(i + 5, id, pActor);
                _AnimPlayback_aSlots[i].mUnknown0 = id;
                _AnimPlayback_aSlots[i].mUnknown4++;
                pPlayback->mUnknown8.mWord = i + 5;
                break;
            }
        }
    }
    if (*pSlot != i) {
        *pSlot = i;
    }
    return i < 2;
}

extern "C" AnmsScriptTable_t *AnimPlaybackGetTable(int index)
{
    return _AnimPlayback_pSys->mpUnknown0[index];
}

extern "C" void AnimPlaybackStartCamera(int index)
{
    FieldPoint_t pos = {0.0f, 0.0f};
    GameCamera_t *pCamera;

    AnimPlaybackGet(index);
    pCamera = CamGameGetCamera(2);
    pCamera->mUnknown108 = index;
    AnimPlaybackGetCameraSpot(index, &pos, &pCamera->mUnknown10C);
    pCamera->mUnknownF8 = pos.mX;
    pCamera->mUnknownFC = pos.mY;
    PlyrStarSetShown(0, 0);
    CamGameSelectCamera(2);
    CamGameSetModeAll(11);
}

extern "C" int AnimPlaybackIsSkipped(void)
{
    return 0;
}

extern "C" int AnimPlaybackIsRunning(unsigned int index)
{
    int result = 0;
    AnimPlayback_t *pPlayback = AnimPlaybackGet(index);

    if (pPlayback->mUnknown0 != -1) {
        float limit = pPlayback->mUnknown2C * 0.059999995f;
        float time;

        result = pPlayback->mUnknown10 == 2;
        time = pPlayback->mUnknown20;
        if (time < limit) {
            time = limit;
        }
        pPlayback->mUnknown20 = time;
        if (pPlayback->mUnknown24 >= time && pPlayback->mUnknown24 != 0.0f) {
            result = 0;
        }
    }
    return result;
}

/* Camera spot for playback index: by its flags, the ScrmGetBallSpot spot
   (flag 8), that spot pushed 3 forward (0x100), the spot with its depth
   pulled back 7 or 10 depending on ScrmGetGoalLineY (0x200), or the origin.
   Clears *pFlag. */
extern "C" void AnimPlaybackGetCameraSpot(int index, FieldPoint_t *pOut, int *pFlag)
{
    AnimPlayback_t *pPlayback = AnimPlaybackGet(index);
    FieldPoint_t spot = ScrmGetBallSpot();

    if (pPlayback->mUnknownC & 8) {
        pOut->mY = spot.mY;
        pOut->mX = spot.mX;
    } else if (pPlayback->mUnknownC & 0x200) {
        pOut->mX = spot.mX;
        pOut->mY = spot.mY;
        if (spot.mY < 3.0f - ScrmGetGoalLineY()) {
            pOut->mY -= 7.0f;
        } else {
            pOut->mY -= 10.0f;
        }
    } else if (pPlayback->mUnknownC & 0x100) {
        pOut->mX = spot.mX;
        pOut->mY = spot.mY;
        pOut->mY += 3.0f;
    } else {
        pOut->mX = pOut->mY = 0.0f;
    }
    *pFlag = 0;
}

extern "C" void AnimPlaybackSysInit(void *pData)
{
    unsigned int i;

    _AnimPlayback_pSys = (AnimPlaybackSys_t *)fn_801D2B7C(sizeof(AnimPlaybackSys_t), 0, 0);
    _AnimPlayback_pSys->mpUnknown0[0] = (AnmsScriptTable_t *)ResLoad(pData, 3, 1);
    AnimSeqncrRelocateSeqFile((struct AnimSeqncrFile_t *)_AnimPlayback_pSys->mpUnknown0[0]);
    _AnimPlayback_pSys->mpUnknown8 = pData;
    for (i = 0; i < 2; i++) {
        AnimPlayback_t *pEntry;

        memset(&_AnimPlayback_pSys->mUnknown10[i], 0, sizeof(AnimPlayback_t));
        // FAKEMATCH: &mUnknown10[i] spelled as integer arithmetic (offset + block, then +0x10) for the target's address order
        pEntry = (AnimPlayback_t *)(i * sizeof(AnimPlayback_t) + (unsigned int)_AnimPlayback_pSys + 0x10);
        pEntry->mUnknown28 = 0xFFFF;
        pEntry->mUnknown2A = 0xFFFF;
        _AnimPlayback_pSys->mUnknown10[i].mUnknown0 = -1;
        _AnimPlayback_aSlots[i].mUnknown0 = 0;
        _AnimPlayback_aSlots[i].mUnknown4 = 0;
    }
}

extern "C" void AnimPlaybackSysShutdown(void)
{
    ResUnLoad(_AnimPlayback_pSys->mpUnknown8, 3);
    fn_801D2BD0(_AnimPlayback_pSys);
}

/* The request is the 48-byte AnimPlayback_t record that is stored into
   the free slot. */
extern "C" int AnimPlaybackStart(AnimPlaybackParams_t *pParams)
{
    AnimPlayback_t *pPlayback = (AnimPlayback_t *)pParams;
    int index = AnimPlaybackFindFree();

    if (index != -1) {
        AnimPlaybackGetScript(pPlayback->mUnknown0, pPlayback->mUnknown4);
        if (AnimPlaybackSlotAcquire(pPlayback, &index) != 0) {
            _AnimPlayback_pSys->mUnknown10[index] = *pPlayback;
        } else {
            index = -1;
        }
    }
    return index;
}

extern "C" int AnimPlaybackUpdate(int index)
{
    int result = 1;
    AnimPlayback_t *pPlayback = AnimPlaybackGet(index);

    switch (pPlayback->mUnknown10) {
    case 0:
        if (AnimFileGetDynamicLoadStatus(pPlayback->mUnknown8.mParts[1]) != 1) {
            break;
        }
        pPlayback->mUnknown10 = 1;
    case 1:
        pPlayback->mUnknown10 = 2;
        AnimPlaybackStartCamera(index);
        if (pPlayback->mUnknown2C != 0 && pPlayback->mUnknown28 != 0xFFFF && pPlayback->mUnknown2A != 0xFFFF) {
            BannerClear(7);
            BannerShow(pPlayback->mUnknown28, pPlayback->mUnknown2A, pPlayback->mUnknown2C, 0);
        }
        if ((pPlayback->mUnknownC & 2) && ScreenTransCanCapture(0x23000)) {
            ScreenTransStart(1, 60, 0x808080, 0);
        }
        if ((pPlayback->mUnknownC & 1) && ScreenTransCanCapture(0x23000)) {
            ScreenTransStart(1, 12, 0x808080, 0);
        }
        if (pPlayback->mUnknownC & 4) {
            ScreenTransStart(5, 60, 0xFFFFFF, 0);
        }
        if ((pPlayback->mUnknownC & 0x40) && ScreenTransCanCapture(0x23000)) {
            ScreenTransStart(7, 60, 0x808080, 0);
        }
        pPlayback->mUnknown10 = 2;
    case 2:
        if (AnimPlaybackIsSkipped() != 0 || AnimPlaybackIsRunning(index) == 0) {
            pPlayback->mUnknown10 = 3;
        } else {
            float step = gFrameTimeScale;

            pPlayback->mUnknown24 += step;
            break;
        }
    case 3:
        BannerClear(7);
        result = 0;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

extern "C" void AnimPlaybackStop(int index)
{
    AnimPlayback_t *p = AnimPlaybackGet(index);

    if (p != 0) {
        if (_AnimPlayback_aSlots[index].mUnknown4 != 0) {
            _AnimPlayback_aSlots[index].mUnknown4--;
            memset(&_AnimPlayback_pSys->mUnknown10[index], 0, sizeof(AnimPlayback_t));
            _AnimPlayback_pSys->mUnknown10[index].mUnknown0 = -1;
        }
        p->mUnknown10 = 3;
        BannerClear(7);
    }
}

extern "C" AnimPlayback_t *AnimPlaybackGet(unsigned int index)
{
    AnimPlayback_t *p = 0;

    if (index <= 1) {
        p = &_AnimPlayback_pSys->mUnknown10[index];
    }
    return p;
}

extern "C" AnmsSeqBank_t *AnimPlaybackGetScript(unsigned int a, int b)
{
    AnmsScriptTable_t *pTable = AnimPlaybackGetTable(b);
    AnmsSeqBank_t *pActor;

    if (a < pTable->mUnknown4) {
        pActor = pTable->mpUnknown8[a];
    } else {
        pActor = 0;
    }
    return pActor;
}

extern "C" void AnimPlaybackStopAll(void)
{
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        if (_AnimPlayback_pSys->mUnknown10[i].mUnknown0 != -1) {
            AnimPlaybackStop(i);
        }
    }
}
