// ResHold.cpp: holds loaded resources by key so they stay in memory while used.


extern "C" ResHoldItem_t *ResHoldFind(int key)
{
    ResHoldItem_t *pFound;

    if (_ResHold_pList == 0 || DSSearchList(_ResHold_pList, 0, &key, &pFound, _ResHoldMatchKey) != 2) {
        pFound = 0;
    }
    return pFound;
}

extern "C" int _ResHoldMatchKey(void *pItem, void *pContext, void *pResult)
{
    int result = -1;

    if (((ResHoldItem_t *)pItem)->mUnknown8 == *(int *)pContext) {
        *(ResHoldItem_t **)pResult = (ResHoldItem_t *)pItem;
        result = 0;
    }
    return result;
}

extern "C" void ResHoldInit(int a, int count)
{
    _ResHold_iHeap = a;
    _ResHold_pList = DSNewList(a, 0, count, sizeof(ResHoldItem_t), 0, 0);
}

extern "C" void ResHoldShutdown(void)
{
    ResHoldItem_t *pItem = (ResHoldItem_t *)DSGetListNode(_ResHold_pList, 0);

    while (pItem != 0) {
        ResHoldItem_t *pNext = (ResHoldItem_t *)DSNextListNode(_ResHold_pList, pItem);

        ResHoldRelease(pItem->mUnknown8);
        pItem = pNext;
    }
    DSDelList(_ResHold_pList);
    _ResHold_pList = 0;
}

extern "C" void ResHoldRelease(int key)
{
    ResHoldItem_t *pItem = ResHoldFind(key);

    if (pItem != 0) {
        ResUnLoad(pItem->mpUnknown0, pItem->mUnknown4);
        DSDelListNode(_ResHold_pList, pItem);
    }
}
