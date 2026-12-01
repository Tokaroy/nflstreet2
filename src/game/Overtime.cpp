// Overtime.cpp: the overtime phase.


extern "C" void OvertimeInit(void)
{
    void *pHandle = SyncStateRegister(0, (void **)&_Overtime_pState, sizeof(int), 0, 0x6F767274);
    int *pState = (int *)SyncStateGetData(pHandle);

    *pState = 1;
    SyncStateCommit(pHandle);
}

extern "C" void OvertimeEnter(void)
{
    GameEventClear();
    *_Overtime_pState = 0;
    CallbackListAdd(GameEventPostNothing);
    ScrmQuarterEnd();
}

extern "C" void OvertimeUpdate(float value)
{
    switch (*_Overtime_pState) {
    case 0:
        if (ClockRuleIsOvertime()) {
            *_Overtime_pState = 1;
        } else {
            *_Overtime_pState = 4;
        }
        break;
    case 1:
        ScrmSetDown(1);
        CoinTossStart();
        *_Overtime_pState = 2;
        break;
    case 2:
        if (CoinTossUpdate() == 0) {
            *_Overtime_pState = 3;
        }
        break;
    case 3:
        CoinTossApplyResult();
        CoinTossFinish();
        *_Overtime_pState = 4;
        break;
    case 4:
        BallResetToSpot();
        GamePlaySetMode(5, value);
        break;
    }
}

extern "C" void OvertimeExit(void)
{
    GameEventClear();
    CallbackListRemove(GameEventPostNothing);
    ScrmQuarterEnd();
}
