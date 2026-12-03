// CallbackList.cpp: the callback list (block 'jmsg') that game systems register into
// and that is saved with the game state.


extern "C" int _CallbackListCreate(void *p, int value)
{
    CallbackListState_t *pBlock = (CallbackListState_t *)p;

    pBlock->mpUnknown4 = DSNewList(MemGetDefaultHeap(), 0, pBlock->mUnknown0, 4, 0, 0);
    return 0;
}

extern "C" int _CallbackListDestroy(void *p, int value)
{
    DSDelList(((CallbackListState_t *)p)->mpUnknown4);
    return 0;
}

extern "C" int _CallbackListCompare(void *p, void *q)
{
    CallbackListState_t *pBlock = (CallbackListState_t *)p;
    CallbackListState_t *pOther = (CallbackListState_t *)q;
    int result;

    if (pOther != 0) {
        result = memcmp(pBlock->mpUnknown4, pOther->mpUnknown4, DSGetListMemSize(0, pBlock->mUnknown0, 4));
    } else {
        result = Crc32Update(pBlock, 4, 0);
        result = Crc32Update(pBlock->mpUnknown4, DSGetListMemSize(0, pBlock->mUnknown0, 4), result);
    }
    return result;
}

extern "C" int _CallbackListSave(void *p, void *pBuffer)
{
    CallbackListState_t *pBlock = (CallbackListState_t *)p;
    char *pDest = (char *)pBuffer;

    // FAKEMATCH: a cast keeps this an ordinary call instead of the inline builtin copy
    ((void (*)(void *, void *, unsigned int))memcpy)(pDest, pBlock, sizeof(CallbackListState_t));
    pDest += sizeof(CallbackListState_t);
    memcpy(pDest, pBlock->mpUnknown4, DSGetListMemSize(0, pBlock->mUnknown0, 4));
    return 1;
}

extern "C" int _CallbackListLoad(void *p, void *pBuffer)
{
    CallbackListState_t *pBlock = (CallbackListState_t *)p;

    memcpy(pBlock->mpUnknown4, (char *)pBuffer + sizeof(CallbackListState_t), DSGetListMemSize(0, pBlock->mUnknown0, 4));
    return 1;
}

extern "C" int _CallbackListGetSize(void *p)
{
    return DSGetListMemSize(0, _CallbackList_pState->mUnknown0, 4) + sizeof(CallbackListState_t);
}

extern "C" int _CallbackListCallNode(void *pItem, void *pContext, void *pResult)
{
    CallbackListArgs_t *pArgs = (CallbackListArgs_t *)pContext;

    ((CallbackListItem_t *)pItem)->mpCallback0(pArgs->mUnknown0, pArgs->mUnknown4, pArgs->mUnknown8);
    return 1;
}

extern "C" int _CallbackListMatchNode(void *pItem, void *pContext, void *pResult)
{
    if (((CallbackListItem_t *)pItem)->mpCallback0 == ((CallbackListItem_t *)pContext)->mpCallback0) {
        *(void **)pResult = pItem;
        return 0;
    }
    return 1;
}

extern "C" void CallbackListInit(int value)
{
    void *pHandle = SyncStateRegister(0, (void **)&_CallbackList_pState, sizeof(CallbackListState_t), 0, 0x6A6D7367);

    SyncStateSetCallbacks(pHandle, _CallbackListCreate, _CallbackListDestroy, 0, _CallbackListCompare);
    SyncStateSetSaveCallbacks(pHandle, _CallbackListSave, _CallbackListGetSize, _CallbackListLoad);
    ((CallbackListState_t *)SyncStateGetData(pHandle))->mUnknown0 = value;
    SyncStateCommit(pHandle);
}

extern "C" void CallbackListShutdown(void)
{
}

extern "C" void CallbackListDispatch(int a, int b, float c)
{
    CallbackListState_t *pBlock = _CallbackList_pState;

    if (pBlock != 0 && pBlock->mpUnknown4 != 0) {
        CallbackListArgs_t args;
        void *pool;

        args.mUnknown0 = a;
        args.mUnknown4 = b;
        args.mUnknown8 = c;
        pool = pBlock->mpUnknown4;
        DSTraverseList(pool, DSGetListNode(pool, 0), &args, 0, _CallbackListCallNode, 1);
    }
}

extern "C" void CallbackListAdd(CallbackListFn_t pCallback)
{
    CallbackListItem_t *pItem = (CallbackListItem_t *)DSNewListNode(_CallbackList_pState->mpUnknown4);

    pItem->mpCallback0 = pCallback;
    DSAddListNode(_CallbackList_pState->mpUnknown4, pItem, 1);
}

extern "C" void CallbackListRemove(CallbackListFn_t pCallback)
{
    CallbackListItem_t key;
    void *pFound;
    void *pool;

    key.mpCallback0 = pCallback;
    pool = _CallbackList_pState->mpUnknown4;
    DSTraverseList(pool, DSGetListNode(pool, 0), &key, &pFound, _CallbackListMatchNode, 1);
    DSDelListNode(_CallbackList_pState->mpUnknown4, pFound);
}
