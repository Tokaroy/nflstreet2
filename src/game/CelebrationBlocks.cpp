// CelebrationBlocks.cpp: the celebration ('celb') blocks that track touchdown and
// big-play celebrations and cue their replay.


extern "C" void CelebrationBlockReset(CelebrationBlock_t *p)
{
    p->mUnknown4.mUnknown127 = 0;
    p->mUnknown4.mUnknown0 = -1;
}

extern "C" int CelebrationReplayStart(int value, int *pState)
{
    int result = GameTipIsPending() == 0;

    if (ScrmGetWinner() != 2) {
        result = 0;
    }
    if (ReplayIsShowing(gpReplay)) {
        result = 0;
    }
    if (result) {
        ReplayHandleCommand(gpReplay, 3, 0);
        if (InGameIsDemo() == 0) {
            PerPollSingleDevice(ConGetChannelInfo(_Celebration_iReplayChannel, 0));
        }
        if (PerGetDeviceStatus(ConGetChannelInfo(_Celebration_iReplayChannel, 0)) == 2) {
            ReplayHandleControl(gpReplay, 10, _Celebration_iReplayChannel);
        }
        *pState = 0;
        result = 1;
    }
    return result;
}

extern "C" int CelebrationReplayUpdate(unsigned int *pState)
{
    int result = 1;

    switch (*pState) {
    case 0:
        AudmonEventPost(126, 0);
        if (InGameOverlayOpen(0) == 0) {
            InGameOverlayReset();
            InGameOverlayOpen(0);
        }
        PauseBlock();
        *pState = 1;
        break;
    case 1:
        if (InGameOverlayGetState() == 1) {
            if (PauseIsUnblocked() == 0) {
                PauseUnblock();
            }
            InGameOverlayShow();
            ReplayStartAutoPlayback(gpReplay);
            HudHide();
            *pState = 2;
        }
        break;
    case 2:
        if (PostPlayGetSkipState(gPostPlayPhase) == 2) {
            ReplayHandleControl(gpReplay, 9, 0);
        }
        if (ReplayIsShowing(gpReplay) == 0) {
            GameCamera_t *pCamera;

            HudUnhide();
            result = 0;
            CamGameSetModeAll(1);
            pCamera = CamGameGetCamera(0);
            if (pCamera != 0) {
                CamMainWarpToDest(pCamera);
            }
            CamGameProcess();
        }
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

extern "C" void CelebrationReplayStop(int *pState)
{
    if (ReplayIsShowing(gpReplay)) {
        ReplayHandleControl(gpReplay, 9, 0);
    }
}

extern "C" void CelebrationBlocksInstallReplay(CelebrationBlock_t *p)
{
    CelebrationBlocksSetEntry(1, &_Celebration_sReplayBlockEntry);
    AnmsLoad(p->mpUnknown0);
}

extern "C" void CelebrationBlocksRemoveReplay(CelebrationBlock_t *p)
{
    CelebrationBlocksClearEntry(1);
    AnmsUnload();
}

extern "C" int CelebrationBlocksTryStart(int value, int index)
{
    int result = 0;
    int *pData = _Celebration_apBlocks[index]->mUnknown4.mUnknown28;

    if (_Celebration_apBlocks[index]->mUnknown4.mEntries[index].mpCallback0 != 0
        && _Celebration_apBlocks[index]->mUnknown4.mEntries[index].mpCallback0(value, pData)) {
        _Celebration_apBlocks[index]->mUnknown4.mUnknown0 = index;
        _Celebration_apBlocks[index]->mUnknown4.mUnknown24 = 0;
        result = 1;
    }
    return result;
}

extern "C" int CelebrationBlocksUpdate(int)
{
    int result = 0;
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        int *pData = _Celebration_apBlocks[i]->mUnknown4.mUnknown28;

        if (CelebrationBlockIsActive(i)) {
            int index = _Celebration_apBlocks[i]->mUnknown4.mUnknown0;

            if (CelebrationBlockGetFrames(i) < 900) {
                _Celebration_apBlocks[i]->mUnknown4.mUnknown24++;
                if (_Celebration_apBlocks[i]->mUnknown4.mEntries[index].mpCallback4(pData)) {
                    result = 1;
                } else {
                    _Celebration_apBlocks[i]->mUnknown4.mEntries[index].mpCallback8(pData);
                    result = 0;
                }
            } else {
                _Celebration_apBlocks[i]->mUnknown4.mEntries[index].mpCallback8(pData);
                result = 0;
            }
            if (result == 0) {
                CelebrationBlockReset(_Celebration_apBlocks[i]);
            }
        }
    }
    if (ChallengeIsActive() && result == 0) {
        GameClockResumeTimer(4);
    }
    return result;
}

extern "C" int CelebrationBlockCompare(void *p, void *q)
{
    int result;

    if (q != 0) {
        result = SyncStateCompareBytes(p, q, sizeof(CelebrationBlock_t));
    } else {
        result = Crc32Update(&((CelebrationBlock_t *)p)->mUnknown4, sizeof(CelebrationBlockData_t), 0);
    }
    return result;
}

extern "C" int CelebrationBlockSave(void *p, void *pBuffer)
{
    *(CelebrationBlock_t *)pBuffer = *(CelebrationBlock_t *)p;
    return 1;
}

extern "C" int CelebrationBlockLoad(void *p, void *pBuffer)
{
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        ((CelebrationBlock_t *)p)->mUnknown4 = ((CelebrationBlock_t *)pBuffer)->mUnknown4;
    }
    return 1;
}

extern "C" int CelebrationBlockGetSaveSize(void *p)
{
    return sizeof(CelebrationBlock_t);
}

extern "C" void CelebrationBlocksInit(void *pData)
{
    CelebrationBlock_t *pBlock = 0;
    unsigned int i;

    _Celebration_bUnusedFlag = 0;
    for (i = 0; i <= 1; i++) {
        void *pHandle = SyncStateRegister(0, (void **)&_Celebration_apBlocks[i], sizeof(CelebrationBlock_t), 0, 0x63656C62);

        SyncStateSetCallbacks(pHandle, 0, 0, 0, CelebrationBlockCompare);
        SyncStateSetSaveCallbacks(pHandle, CelebrationBlockSave, CelebrationBlockGetSaveSize, CelebrationBlockLoad);
        pBlock = (CelebrationBlock_t *)SyncStateGetData(pHandle);
        pBlock->mpUnknown0 = pData;
        CelebrationBlockReset(pBlock);
        SyncStateCommit(pHandle);
    }
    CelebrationBlocksInstallReplay(pBlock);
}

extern "C" void CelebrationBlocksShutdown(void)
{
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        int *pData = _Celebration_apBlocks[i]->mUnknown4.mUnknown28;

        if (CelebrationBlockIsActive(i)) {
            _Celebration_apBlocks[i]->mUnknown4.mEntries[_Celebration_apBlocks[i]->mUnknown4.mUnknown0].mpCallback8(pData);
            _Celebration_apBlocks[i]->mUnknown4.mUnknown127 = 0;
            CelebrationBlockReset(_Celebration_apBlocks[i]);
        }
    }
    CelebrationBlocksRemoveReplay(_Celebration_apBlocks[i]);
}

extern "C" void CelebrationBlocksSetEntry(int index, CelebrationBlockFns_t *pEntry)
{
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        _Celebration_apBlocks[i]->mUnknown4.mEntries[index] = *pEntry;
    }
}

extern "C" void CelebrationBlocksClearEntry(int index)
{
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        _Celebration_apBlocks[i]->mUnknown4.mEntries[index].mpCallback0 = 0;
        _Celebration_apBlocks[i]->mUnknown4.mEntries[index].mpCallback4 = 0;
        _Celebration_apBlocks[i]->mUnknown4.mEntries[index].mpCallback8 = 0;
    }
}

extern "C" unsigned int CelebrationBlockGetFrames(int index)
{
    return _Celebration_apBlocks[index]->mUnknown4.mUnknown24;
}

extern "C" void CelebrationBlocksStopAll(void)
{
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        int *pData = _Celebration_apBlocks[i]->mUnknown4.mUnknown28;

        if (CelebrationBlockIsActive(i)) {
            _Celebration_apBlocks[i]->mUnknown4.mEntries[_Celebration_apBlocks[i]->mUnknown4.mUnknown0].mpCallback8(pData);
            _Celebration_apBlocks[i]->mUnknown4.mUnknown127 = 0;
        }
    }
}

extern "C" int CelebrationBlockIsActive(int index)
{
    return _Celebration_apBlocks[index]->mUnknown4.mUnknown127;
}

extern "C" int CelebrationBlocksIsReplayRunning(void)
{
    unsigned int i;

    for (i = 0; i <= 1; i++) {
        if (_Celebration_apBlocks[i]->mUnknown4.mUnknown0 == 1) {
            return 1;
        }
    }
    return 0;
}

extern "C" int CelebrationBlockExists(int index)
{
    return _Celebration_apBlocks[index] != 0;
}

extern "C" void CelebrationSetReplayPrompt(int value)
{
    int args[4];

    args[0] = 0;
    args[2] = 2;
    _Celebration_sReplayArg.mpText = _Celebration_szReplay;
    args[1] = value;
    args[3] = (int)&_Celebration_sReplayArg;
    _Celebration_sReplayArg.mLength = strlen(_Celebration_szReplay);
    if (VptManagerGetPassIcons()) {
        UISProcessHint(gUISMainInfo, 0x80000019, 4, args);
    }
    _Celebration_bReplayPrompt = value;
}

extern "C" unsigned char CelebrationGetReplayPrompt(void)
{
    return _Celebration_bReplayPrompt;
}

extern "C" void CelebrationBlocksStartForPlay(int value)
{
    ReplayShotList_t list;
    unsigned int i;

    _Celebration_bUnusedFlag = 0;
    for (i = 0; i <= 1; i++) {
        _Celebration_apBlocks[i]->mUnknown4.mUnknown128 = value;
    }
    ReplayShotListClear(&list);
    if (CelebrationBlocksTryStart(value, 0)) {
        _Celebration_apBlocks[0]->mUnknown4.mUnknown127 = 1;
    }
    ReplayHandleCommand(gpReplay, 3, 0);
    ReplayUpdate(gpReplay);
    for (i = 0; i <= 1; i++) {
        if (_Celebration_apBlocks[i]->mUnknown4.mUnknown127 == 0) {
            CelebrationBlockReset(_Celebration_apBlocks[i]);
        }
    }
}

extern "C" void CelebrationReplayScriptHook(int a, int b)
{
}

// FAKEMATCH: invented body; only its constant pool is evidenced
extern "C" {
static float _StrippedPositiveToCount(float x, int i)
{
    if (x > 0.0f)
        return (float)i;
    return x;
}
}

extern "C" float CelebrationBlockGetTimeLeft(int index)
{
    float result = 900 - CelebrationBlockGetFrames(index);
    CelebrationBlock_t *pBlock = _Celebration_apBlocks[index];

    if (pBlock->mUnknown4.mEntries[index].mpCallbackC != 0) {
        result = pBlock->mUnknown4.mEntries[index].mpCallbackC(pBlock->mUnknown4.mUnknown28);
    }
    return result;
}

extern "C" void CelebrationBlocksStartReplay(int value)
{
    if (CelebrationBlocksTryStart(value, 1)) {
        _Celebration_apBlocks[1]->mUnknown4.mUnknown127 = 1;
        if (ChallengeIsActive()) {
            GameClockPauseTimer(4);
        }
    } else {
        _Celebration_apBlocks[1]->mUnknown4.mUnknown127 = 0;
    }
}

extern "C" void CelebrationSetReplayChannel(int value)
{
    _Celebration_iReplayChannel = value;
}
