// GameEvent.cpp: the game event queue (tackles and other play events) and its
// listeners.


extern "C" void GameEventInit(void)
{
    Args_800B1478 args;

    args.mNumRecords = 75;
    args.mRecordSize = 28;
    args.mNumListeners = 1;
    _GameEvent_iMonitor = EvMonCreate(&args);
}

extern "C" void GameEventShutdown(void)
{
    EvMonDestroy(_GameEvent_iMonitor);
    _GameEvent_iMonitor = 0xFF;
}

extern "C" void GameEventClear(void)
{
    EvMonClear(_GameEvent_iMonitor);
}

extern "C" void GameEventCommit(void)
{
    if (EvMonGetCount(_GameEvent_iMonitor) < 74) {
        Record_800B15FC *pRecord = (Record_800B15FC *)EvMonGetRecord(_GameEvent_iMonitor, EvMonGetCount(_GameEvent_iMonitor));

        pRecord->mUnknown18 = GameClockGetTimerValue(1);
        EvMonFire(_GameEvent_iMonitor, pRecord->mUnknown14 <= 61);
        StyleTrackerHandleGameEvent(pRecord);
    }
}

extern "C" void GameEventPost(int a, const float *pPos)
{
    Record_800B15FC *pRecord = GameEventNewRecord();

    pRecord->mUnknown14 = a;
    if (pPos != 0) {
        pRecord->mUnknownC = pPos[0];
        pRecord->mUnknown10 = pPos[1];
    }
    GameEventCommit();
}

extern "C" unsigned short GameEventGetCount(void)
{
    return EvMonGetCount(_GameEvent_iMonitor);
}

extern "C" Record_800B15FC *GameEventNewRecord(void)
{
    Record_800B15FC *pRecord = (Record_800B15FC *)EvMonGetCurrentRecord(_GameEvent_iMonitor);

    memset(pRecord, 0, sizeof(Record_800B15FC));
    PlyrRefSetPlayer(0, &pRecord->mUnknown0);
    return pRecord;
}

extern "C" Record_800B15FC *GameEventGetRecord(unsigned short index)
{
    return (Record_800B15FC *)EvMonGetRecord(_GameEvent_iMonitor, index);
}

extern "C" void GameEventAddListener(int value)
{
    EvMonAddListener(_GameEvent_iMonitor, value);
}

extern "C" void GameEventPostTackle(Object_80039F5C *pA, Object_80039F5C *pB)
{
    Record_800B15FC *pRecord = GameEventNewRecord();

    PlyrRefSetPlayer(pA, &pRecord->mUnknown0);
    pRecord->mUnknownC = pA->mMotion.mPos.mX;
    pRecord->mUnknown10 = ScrmSpotGetLine();
    pRecord->mUnknown16 = 0;
    pRecord->mUnknown8 = 0;
    PlyrRefSetPlayer(pB, &pRecord->mUnknown4);
    if (pRecord->mUnknown10 == 400.0f) {
        pRecord->mUnknown10 = pA->mMotion.mPos.mY;
    }
    if (pB != 0) {
        pRecord->mUnknown8 = (pB->mFlags >> 10) & 1;
        if (pRecord->mUnknown8 != 0) {
            pRecord->mUnknown16 = ScrmGetTacklerInfo();
        } else {
            pRecord->mUnknown16 = 0;
        }
    }
    pRecord->mUnknown14 = sizeof(Record_800B15FC);
    GameEventCommit();
}

extern "C" void GameEventPostNothing(int a, unsigned int b, float c)
{
}
