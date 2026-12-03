/* The engine memory manager: creates the game's heaps over the console arenas, allocates, resizes
   and frees blocks from size-ordered free trees, and keeps debug labels and sentinel hooks. */
#include "engine/MemAlloc.h"
#include "engine/Memory.h"
#include "engine/llmemory.h"
#include <string.h>
#include "engine/SysCriticalSection.h"

typedef struct MemHeapRange_t {
    char *mpStart;
    char *mpEnd;
    int mId;
    MemHeap_t *mpHeap;
} MemHeapRange_t;

typedef struct MemDebugInfo_t {
    char mUnknown0[0x4];
    int mSerial;
    unsigned int mSize;
    char mFile[0x2C - 0xC];
    char mLabel[16];
    char mName[16];
    char mGuard[16];
    int mExtra;
} MemDebugInfo_t;

typedef struct MemHeapDesc_t {
    char mName[8];
    int mId;
    char *mStart;
    unsigned int mSize;
    unsigned short mAlign;
} MemHeapDesc_t;

typedef struct MemInitParams_t {
    char mUnknown0[0x40];
    MemHeapDesc_t *mpHeap;
} MemInitParams_t;

static int _Mem_heapCreatedByLib = 0;
static MemHeap_t *_Mem_pHeapList = 0;
static MemHeap_t *_Mem_pHeapDefault = 0;
static int _Mem_iHeapCount = 0;
static void (*_Mem_HeapPrint)(const char *pMessage) = 0;
static unsigned short _Mem_uHeapDebug = 0;
static unsigned char _Mem_uConsistCheck = 0;
static unsigned char _Mem_uMemoryFill = 0x80;
static unsigned char _Mem_bForceLabel = 0;
static unsigned int _Mem_uDebugOptions = 0;
static unsigned char _Mem_bTimeStampIsCounter = 0;
static int _Mem_uSerialCounter = 0;
static void (*_Mem_CheckSentinelAll)(int ident) = 0;
static int (*_Mem_CheckSentinel)(int a, void *pAddr) = 0;
static int (*_Mem_HeapBreakdown)(int ident, int flags, const char *pMessage, int d) = 0;
static MemHeapRange_t _Mem_pAddrToHeap[16];
SysCriticalSection_t _Mem_Crit;

extern void *memset(void *pDst, int value, unsigned int size);
extern void *memcpy();
extern int sprintf(char *pDst, const char *pFormat, ...);

static void *_MemAllocInternal(int ident, unsigned int size, int flags, int offset);
void *MemHReallocMem(int ident, void *pAddr, int size, int flags, int offset);
extern int SysGetSystemTime(void);
int MemInitHeap(MemHeapDesc_t *pParams);
extern int MemShutdownHeap(int ident);

static MemHeap_t *_FindHeapByIdent(int id)
{
    MemHeap_t *pHeap = _Mem_pHeapDefault;

    if (id == -1) {
        id = 1;
    }
    if (id == 0 && pHeap) {
        return pHeap;
    }
    for (pHeap = _Mem_pHeapList; pHeap && pHeap->mId != id; pHeap = pHeap->mpNext) {
    }
    return pHeap;
}

static MemHeap_t *_FindHeapByAddr(char *pAddr)
{
    int lo = 0;
    int hi = _Mem_iHeapCount - 1;
    int mid;
    MemHeap_t *pHeap;
    MemHeap_t *pSub;

    while (lo <= hi) {
        mid = (lo + hi) / 2;
        if (pAddr < _Mem_pAddrToHeap[mid].mpStart) {
            hi = mid - 1;
        } else if (pAddr >= _Mem_pAddrToHeap[mid].mpEnd) {
            lo = mid + 1;
        } else {
            pHeap = _Mem_pAddrToHeap[mid].mpHeap;
            for (pSub = pHeap->mpSub; pSub; pSub = pSub->mpSub) {
                if (pAddr >= pSub->mpStart && pAddr < pSub->mpEnd) {
                    pHeap = pSub;
                    break;
                }
            }
            return pHeap;
        }
    }
    return 0;
}

static void _BuildHeapAddrTable(void)
{
    MemHeap_t *pHeap;
    MemHeapRange_t *pRange;
    MemHeapRange_t *pPrev;
    MemHeapRange_t tmp;
    int i;

    i = 0;
    for (pHeap = _Mem_pHeapList; pHeap; pHeap = pHeap->mpNext) {
        if (!pHeap->mpParent && i < 16) {
            _Mem_pAddrToHeap[i].mpStart = pHeap->mpStart;
            _Mem_pAddrToHeap[i].mpEnd = pHeap->mpEnd;
            _Mem_pAddrToHeap[i].mId = pHeap->mId;
            _Mem_pAddrToHeap[i].mpHeap = pHeap;
            i++;
        }
    }
    _Mem_iHeapCount = i;
    for (i = 1; i < _Mem_iHeapCount; i++) {
        pRange = &_Mem_pAddrToHeap[i];
        pPrev = &_Mem_pAddrToHeap[i - 1];
        if (pPrev->mpStart > pRange->mpStart) {
            tmp = *pPrev;
            *pPrev = *pRange;
            *pRange = tmp;
            if (i > 1) {
                i -= 2;
            }
        }
    }
}

static void _FreeListInsert(MemHeap_t *pHeap, MemNode_t *pNode)
{
    MemNode_t *pParent = &pHeap->mRoot;
    MemNode_t **ppLink = &pHeap->mRoot.mpRight;
    int diff;

    if (*ppLink) {
        do {
            pParent = *ppLink;
            diff = pNode->mSize - pParent->mSize;
            if (diff == 0) {
                diff = pNode - pParent;
            }
            if (diff < 0) {
                ppLink = &pParent->mpLeft;
            } else if (diff > 0) {
                ppLink = &pParent->mpRight;
            }
        } while (*ppLink);
    }
    *ppLink = pNode;
    pNode->mpParent = pParent;
    pNode->mpLeft = 0;
    pNode->mpRight = 0;
    pHeap->mFreeBytes += pNode->mSize;
    if (++pHeap->mNumFree > pHeap->mMaxFree) {
        pHeap->mMaxFree = pHeap->mNumFree;
    }
}

static void _FreeListDelete(MemHeap_t *pHeap, MemNode_t *pNode)
{
    MemNode_t *pParent;
    MemNode_t *pPred;

    pHeap->mFreeBytes -= pNode->mSize;
    pHeap->mNumFree--;
    if (!pNode->mpRight) {
        pParent = pNode->mpParent;
        if (pParent->mpLeft == pNode) {
            pParent->mpLeft = pNode->mpLeft;
        } else {
            pParent->mpRight = pNode->mpLeft;
        }
        if (pNode->mpLeft) {
            pNode->mpLeft->mpParent = pNode->mpParent;
        }
    } else if (!pNode->mpLeft) {
        pParent = pNode->mpParent;
        if (pParent->mpLeft == pNode) {
            pParent->mpLeft = pNode->mpRight;
        } else {
            pParent->mpRight = pNode->mpRight;
        }
        if (pNode->mpRight) {
            pNode->mpRight->mpParent = pNode->mpParent;
        }
    } else if (!pNode->mpLeft->mpRight) {
        pNode->mpLeft->mpRight = pNode->mpRight;
        pNode->mpRight->mpParent = pNode->mpLeft;
        pParent = pNode->mpParent;
        if (pParent->mpLeft == pNode) {
            pParent->mpLeft = pNode->mpLeft;
        } else {
            pParent->mpRight = pNode->mpLeft;
        }
        pNode->mpLeft->mpParent = pNode->mpParent;
    } else {
        pPred = pNode->mpLeft;
        do {
            pPred = pPred->mpRight;
        } while (pPred->mpRight);
        pPred->mpParent->mpRight = pPred->mpLeft;
        if (pPred->mpLeft) {
            pPred->mpLeft->mpParent = pPred->mpParent;
        }
        pParent = pNode->mpParent;
        if (pParent->mpLeft == pNode) {
            pParent->mpLeft = pPred;
        } else {
            pParent->mpRight = pPred;
        }
        pPred->mpParent = pNode->mpParent;
        pPred->mpLeft = pNode->mpLeft;
        pPred->mpRight = pNode->mpRight;
        pPred->mpLeft->mpParent = pPred;
        pPred->mpRight->mpParent = pPred;
    }
}

static int _ShortenBlock(MemBlock_t *pBlock, int size)
{
    void **pTail;
    char *pNext;
    int n;
    MemBlock_t *pFree;
    MemNode_t *pNode;
    unsigned int rem;
    int need;
    void *pPrev;
    char *pEnd;

    if (size < 16) {
        size = 16;
    }
    size = (size + 15) & ~15;
    pEnd = (char *)pBlock->mpTail;
    pPrev = *(void **)pEnd;
    pTail = (void **)pEnd;
    /* FAKEMATCH: the empty loop's notes stop regmove from rewriting pEnd to pTail in the
       subtraction below, and the two dead clears of pEnd keep it cse's canonical register
       there; together they leave the tail load a scratch that dies in the subtraction after
       the copy to pTail, as in the target. */
    do {
    } while (0);
    need = size + 4;
    n = pEnd - (char *)pPrev - need;
    pEnd = 0;
    if (n < 32) {
        return -1;
    }
    pNext = (char *)(size + (unsigned int)pBlock) + 0x10;
    n = pBlock->mpHeap->mDebugSize;
    rem = (unsigned int)(pNext + n + 12);
    rem &= 15;
    if (rem) {
        rem = 16 - rem;
        if (n == 0 && rem < 2) {
            rem += 16;
        }
        n += rem;
    }
    pFree = (MemBlock_t *)(pNext + n);
    pNode = (MemNode_t *)(pFree + 1);
    if ((char *)(pNode + 1) > (char *)pTail) {
        return -1;
    }
    pBlock->mpTail = (void **)(pNext - 4);
    *(void **)(pNext - 4) = &pBlock->mpTail;
    if (pBlock->mpHeap->mFill != 0x80) {
        memset(pNext, pBlock->mpHeap->mFill, (char *)pTail - pNext);
    }
    *(short *)pNext = (char *)pNode - pNext;
    pFree->mOffset = (char *)pNode - pNext;
    pFree->mState = 0;
    pFree->mpHeap = pBlock->mpHeap;
    pFree->mpTail = pTail;
    *pTail = &pFree->mpTail;
    pNode->mSize = (char *)pTail - (char *)pNode;
    _FreeListInsert(pBlock->mpHeap, pNode);
    pEnd = 0;
    return size;
}

static MemBlock_t *_SplitBlock(MemBlock_t *pBlock, int align, int offset, int size)
{
    char *pStart;
    MemNode_t *pOld;
    unsigned int total;
    unsigned int used;
    MemHeap_t *pHeap;
    unsigned int rem;
    unsigned int extra;
    MemBlock_t *pNew;
    char *pData;
    void **pNewTail;
    char *pRest;
    int restSize;
    MemBlock_t *pRestBlock;
    MemNode_t *pRestNode;
    void **pRestTail;
    int n;

    if (align < 16) {
        align = 16;
    }
    align = (align + 15) & ~15;
    if (size < 16) {
        size = 16;
    }
    size = (size + 15) & ~15;
    if ((unsigned int)pBlock & 3) {
        return 0;
    }
    n = pBlock->mOffset;
    if ((unsigned int)(n - 12) > 500 || (n & 3)) {
        return 0;
    }
    pStart = (char *)pBlock - n + 12;
    pOld = (MemNode_t *)(pStart + n);
    total = (char *)pBlock->mpTail - pStart + 4;
    if (*pBlock->mpTail != &pBlock->mpTail) {
        return 0;
    }
    pHeap = pBlock->mpHeap;
    n = pHeap ? pHeap->mDebugSize : 0;
    /* FAKEMATCH: the padding variable holds the candidate data address first, which gives the
       target's (start + n + 12) + offset sum order and its remainder register. */
    extra = (unsigned int)(pStart + n + 12);
    extra += offset;
    rem = extra % (unsigned int)align;
    if (rem) {
        extra = align - rem;
        if (n == 0 && extra < 2) {
            extra += align;
        }
        n += extra;
    }
    pNew = (MemBlock_t *)(pStart + n);
    n += 12;
    pData = pStart + n;
    n += size;
    pNewTail = (void **)(pStart + n);
    used = n + 4;
    if (used > total) {
        return 0;
    }
    pRest = pStart + used;
    n = pHeap ? pHeap->mDebugSize : 0;
    rem = (unsigned int)(pRest + n + 12) & 15;
    if (rem) {
        extra = 16 - rem;
        if (n == 0 && extra < 2) {
            extra += 16;
        }
        n += extra;
    }
    restSize = total - used;
    pRestBlock = (MemBlock_t *)(pRest + n);
    n += 12;
    pRestNode = (MemNode_t *)(pRest + n);
    pRestTail = (void **)(pRest + restSize - 4);
    n = (char *)pRestTail - (char *)pRestNode;
    if (n < 16) {
        pNewTail = pRestTail;
        restSize = 0;
    }
    if (pHeap && pBlock->mState == 0) {
        _FreeListDelete(pHeap, pOld);
    }
    memset(pStart, 0, pData - pStart);
    *(short *)pStart = pData - pStart;
    pNew->mOffset = pData - pStart;
    pNew->mState = 1;
    pNew->mpHeap = pHeap;
    pNew->mpTail = pNewTail;
    *pNewTail = &pNew->mpTail;
    if (restSize) {
        memset(pRest, 0, (char *)pRestNode - pRest);
        *(short *)pRest = (char *)pRestNode - pRest;
        pRestBlock->mOffset = (char *)pRestNode - pRest;
        pRestBlock->mState = 0;
        pRestBlock->mpHeap = pHeap;
        pRestBlock->mpTail = pRestTail;
        *pRestTail = &pRestBlock->mpTail;
        pRestNode->mSize = (char *)pRestTail - (char *)pRestNode;
        if (pHeap) {
            _FreeListInsert(pHeap, pRestNode);
        }
    }
    return pNew;
}

static MemBlock_t *_FindAndSplit(MemNode_t *pNode, int align, int offset, int size)
{
    MemBlock_t *pResult;

    if (!pNode) {
        return 0;
    }
    if (pNode->mSize >= size) {
        if (pNode->mpLeft && (pResult = _FindAndSplit(pNode->mpLeft, align, offset, size))) {
            return pResult;
        }
        if ((pResult = _SplitBlock((MemBlock_t *)pNode - 1, align, offset, size))) {
            return pResult;
        }
    }
    return _FindAndSplit(pNode->mpRight, align, offset, size);
}

static MemBlock_t *_FindAndSplitHead(MemHeap_t *pHeap, int align, int offset, unsigned int size)
{
    MemBlock_t *pBlock;
    MemBlock_t *pResult;

    if (!pHeap) {
        return 0;
    }
    pBlock = (MemBlock_t *)(pHeap->mpStart + *(short *)pHeap->mpStart - 12);
    while (pBlock->mState != 3) {
        if ((unsigned int)((char *)pBlock->mpTail - (char *)*pBlock->mpTail - 4) >= size && pBlock->mState == 0) {
            if ((pResult = _SplitBlock(pBlock, align, offset, size))) {
                return pResult;
            }
        }
        pBlock = (MemBlock_t *)((char *)(pBlock->mpTail + 1) + *(short *)(pBlock->mpTail + 1) - 12);
    }
    return 0;
}

static MemBlock_t *_SplitBlockTail(MemBlock_t *pBlock, int align, int offset, int size)
{
    char *pStart;
    MemNode_t *pOld;
    unsigned int total;
    unsigned int used;
    MemHeap_t *pHeap;
    unsigned int rem;
    unsigned int end;
    int hdr;
    char *pNewStart;
    MemBlock_t *pNew;
    char *pData;
    void **pNewTail;
    int restSize;
    MemBlock_t *pRestBlock;
    MemNode_t *pRestNode;
    void **pRestTail;
    int n;

    if (align < 16) {
        align = 16;
    }
    align = (align + 15) & ~15;
    if ((unsigned int)pBlock & 3) {
        return 0;
    }
    if (size < 16) {
        size = 16;
    }
    size = (size + 15) & ~15;
    n = pBlock->mOffset;
    if ((unsigned int)(n - 12) > 500 || (n & 3)) {
        return 0;
    }
    pStart = (char *)pBlock - n + 12;
    pOld = (MemNode_t *)(pStart + n);
    total = (char *)pBlock->mpTail - pStart + 4;
    if (*pBlock->mpTail != &pBlock->mpTail) {
        return 0;
    }
    end = (unsigned int)pBlock->mpTail - size;
    pData = (char *)(end / align * align);
    pHeap = pBlock->mpHeap;
    n = pHeap ? pHeap->mDebugSize : 0;
    if (n == 0) {
        n = 4;
    }
    hdr = n + 12;
    pNewStart = pData - hdr;
    pNew = (MemBlock_t *)(pNewStart + n);
    n = hdr + (size + end % align);
    pNewTail = (void **)(pNewStart + n);
    n += 4;
    used = n;
    if (used > total) {
        return 0;
    }
    n = pHeap ? pHeap->mDebugSize : 0;
    /* FAKEMATCH: the dead end-address variable is reused for the rest block's header address and
       its padding, which gives the target's remainder and used-size registers. */
    end = (unsigned int)(pStart + n + 12);
    rem = end & 15;
    if (rem) {
        end = 16 - rem;
        if (n == 0 && end < 2) {
            end += 16;
        }
        n += end;
    }
    restSize = total - used;
    pRestBlock = (MemBlock_t *)(pStart + n);
    n += 12;
    pRestNode = (MemNode_t *)(pStart + n);
    pRestTail = (void **)(pStart + restSize - 4);
    n = (char *)pRestTail - (char *)pRestNode;
    if (n < 16) {
        return _SplitBlock(pBlock, align, offset, size);
    }
    if (pHeap && pBlock->mState == 0) {
        _FreeListDelete(pHeap, pOld);
    }
    memset(pNewStart, 0, pData - pNewStart);
    *(short *)pNewStart = pData - pNewStart;
    pNew->mOffset = pData - pNewStart;
    pNew->mState = 1;
    pNew->mpHeap = pHeap;
    pNew->mpTail = pNewTail;
    *pNewTail = &pNew->mpTail;
    if (restSize) {
        memset(pStart, 0, (char *)pRestNode - pStart);
        *(short *)pStart = (char *)pRestNode - pStart;
        pRestBlock->mOffset = (char *)pRestNode - pStart;
        pRestBlock->mState = 0;
        pRestBlock->mpHeap = pHeap;
        pRestBlock->mpTail = pRestTail;
        *pRestTail = &pRestBlock->mpTail;
        pRestNode->mSize = (char *)pRestTail - (char *)pRestNode;
        if (pHeap) {
            _FreeListInsert(pHeap, pRestNode);
        }
    }
    return pNew;
}

static MemBlock_t *_FindAndSplitTail(MemHeap_t *pHeap, int align, int offset, unsigned int size)
{
    MemBlock_t *pBlock;
    MemBlock_t *pResult;

    if (pHeap == 0) {
        return 0;
    }
    for (pBlock = (MemBlock_t *)(pHeap->mpEnd - 0x10); pBlock->mState != 2;
         pBlock = (MemBlock_t *)((char *)((MemBlock_t *)((char *)pBlock - pBlock->mOffset))->mpTail - 8)) {
        if ((unsigned int)((char *)pBlock->mpTail - (char *)*pBlock->mpTail - 4) >= size && pBlock->mState == 0) {
            pResult = _SplitBlockTail(pBlock, align, offset, size);
            if (pResult != 0) {
                return pResult;
            }
        }
    }
    return 0;
}

static void _DebugSetup(MemDebugInfo_t *pInfo, const char *pFile, unsigned int line, const char *pLabel,
                        const char *pName, int extra)
{
    int i;

    memset(pInfo->mGuard, '*', sizeof(pInfo->mGuard));
    if (line > 999999) {
        line = 999999;
    }
    for (i = 0; pFile[i] != 0; i++) {
        if (pFile[i] == '/' || pFile[i] == '\\') {
            pFile += i + 1;
            i = -1;
        } else if (i == 22) {
            pFile++;
            i = 21;
        }
    }
    sprintf(pInfo->mFile, "%s (%d)", pFile, line);
    for (i = 0; i != 15 && pLabel[i] != 0; i++) {
        pInfo->mLabel[i] = pLabel[i];
    }
    pInfo->mLabel[i] = 0;
    for (i = 0; i != 15 && pName[i] != 0; i++) {
        pInfo->mName[i] = pName[i];
    }
    pInfo->mName[i] = 0;
    pInfo->mExtra = extra;
    if (_Mem_bTimeStampIsCounter) {
        pInfo->mSerial = _Mem_uSerialCounter;
        _Mem_uSerialCounter++;
    } else {
        pInfo->mSerial = SysGetSystemTime();
    }
}

/* The heap printers and checkers below (through MemDebugSetup), and the two statistics printers at the
   end of the file, are the debug code SN's linker strips from the game: nothing calls MemDebugSetup,
   which installs them, so only their string literals and pKind survive in Memory.c's .rodata and
   .data. The bodies follow the NFL Street 2 Xbox prototype's (NFLBig.xbe); _PrintBlock's one
   deviation is labeled FAKEMATCH where it stands. */
static void _PrintInfo(MemHeap_t *pHeap)
{
    char free[8];
    char msg[256];

    if (pHeap->mUnk74 == 0x7FFFFFFF) {
        strcpy(free, "???");
    } else if (pHeap->mDebugBytes >= (unsigned int)pHeap->mUnk74) {
        strcpy(free, "0K");
    } else {
        sprintf(free, "%dK", ((unsigned int)pHeap->mUnk74 - pHeap->mDebugBytes + 1023) >> 10);
    }
    sprintf(msg, "heap %d-%s (address/size=%08x/%08x)", pHeap->mId, pHeap->mName, pHeap->mpStart,
            pHeap->mSize);
    _Mem_HeapPrint(msg);
    sprintf(msg, "  blocks used/free=%d(%dpk)/%d(%dpk)", pHeap->mNumUsed, pHeap->mMaxUsed, pHeap->mNumFree,
            pHeap->mMaxFree);
    _Mem_HeapPrint(msg);
    sprintf(msg, "  bytes used/free/peak=%dK/%dK/%dK", (pHeap->mUsedBytes + 1023) >> 10,
            pHeap->mFreeBytes >> 10, (pHeap->mMaxUsedBytes + 1023) >> 10);
    _Mem_HeapPrint(msg);
    sprintf(msg, "  release used/free/peak=%dK/%s/%dK", (pHeap->mDebugBytes + 1023) >> 10, free,
            (pHeap->mMaxDebugBytes + 1023) >> 10);
    _Mem_HeapPrint(msg);
}

static void _PrintBlock(MemBlock_t *pBlock)
{
    static char *pKind[] = { "FREE", "USED", "HEAD", "TAIL" };
    MemDebugInfo_t *pInfo;
    char msg[256];

    if (pBlock == 0) {
        sprintf(msg, "-header- --data--, --size--, kind, hid, aud, timestamp, -relsiz-, -----group-----, "
                     "----module-----, -caller-");
        _Mem_HeapPrint(msg);
        return;
    }
    if (pBlock->mOffset > 0x6B) {
        pInfo = (MemDebugInfo_t *)((char *)pBlock - (pBlock->mOffset - 0xC));
    } else {
        pInfo = 0;
    }
    // FAKEMATCH: the Xbox body tests the debug-info case first; the GameCube .rodata holds the short
    // format before the long one, so the branches are swapped here (same output for every block).
    if (pInfo == 0 || pBlock->mState != 1) {
        sprintf(msg, "%08x:%08x, %8d, %4s, %3d,", (char *)pBlock - (pBlock->mOffset - 0xC), pBlock + 1,
                (char *)pBlock->mpTail - (char *)*pBlock->mpTail - 4, pKind[pBlock->mState],
                pBlock->mpHeap->mId);
    } else {
        sprintf(msg, "%08x:%08x, %8d, %4s, %3d,  %c, %9d, %8d, %15s, %15s, %s ", pInfo, pBlock + 1,
                (char *)pBlock->mpTail - (char *)*pBlock->mpTail - 4, pKind[pBlock->mState],
                pBlock->mpHeap->mId, pInfo->mExtra != 0 ? 'Y' : 'N', pInfo->mSerial, pInfo->mSize,
                pInfo->mName, pInfo->mLabel, pInfo->mFile);
    }
    _Mem_HeapPrint(msg);
}

static void _PrintFree2(MemNode_t *pNode, unsigned int depth)
{
    MemBlock_t *pBlock = (MemBlock_t *)pNode - 1;
    char indent[256];
    char msg[256];

    if (depth > 255) {
        depth = 255;
    }
    indent[depth] = 0;
    while (depth != 0) {
        depth--;
        indent[depth] = 0;
    }
    sprintf(msg, "%08x:%08x, %06x, LIST, %8d,  %s, *", (char *)pBlock - (pBlock->mOffset - 0xC), pNode,
            pNode->mSize, (char *)pBlock->mpTail - (char *)*pBlock->mpTail - 4, indent);
    _Mem_HeapPrint(msg);
}

static void _PrintFree(MemNode_t *pNode, int depth)
{
    if (pNode != 0) {
        _PrintFree(pNode->mpRight, depth + 1);
        _PrintFree2(pNode, depth);
        _PrintFree(pNode->mpLeft, depth + 1);
    }
}

static void _PrintDefault(const char *pMessage)
{
}

static void _MemCheckSentinelAll(int ident)
{
    MemHeap_t *pHeap = _FindHeapByIdent(ident);
    MemBlock_t *pBlock;
    MemNode_t *pNode;
    char msg[256];

    if (pHeap == 0 || pHeap->mpSelf != pHeap) {
        return;
    }
    if (pHeap->mpFuncs != 0) {
        pHeap->mpFuncs->mVerify(pHeap + 1);
        return;
    }
    SysEnterCriticalSectionFunc(&_Mem_Crit);
    for (pBlock = (MemBlock_t *)pHeap - 1; pBlock->mState != 3;
         pBlock = (MemBlock_t *)((char *)pBlock->mpTail + 4 + *(short *)((char *)pBlock->mpTail + 4)) - 1) {
        if (*pBlock->mpTail != &pBlock->mpTail) {
            sprintf(msg, "MemCheckSentinelAll: block %08x has sentinel mismatch", pBlock);
            if (_Mem_HeapBreakdown != 0) {
                _Mem_HeapBreakdown(ident, 0x21, msg, 0);
                if (_Mem_HeapBreakdown != 0) {
                    _Mem_HeapBreakdown(ident, 0x20, 0, 0);
                }
            }
            break;
        }
        if (pBlock->mOffset < 0xC || pBlock->mOffset > 0x200) {
            sprintf(msg, "MemCheckSentinelAll: block %08x has invalid size (%d)", pBlock, pBlock->mOffset);
            if (_Mem_HeapBreakdown != 0) {
                _Mem_HeapBreakdown(ident, 0x21, msg, 0);
            }
            break;
        }
        if (pBlock->mpHeap->mpSelf != pBlock->mpHeap) {
            sprintf(msg, "MemCheckSentinelAll: block %08x has bad heap ref", pBlock);
            MemHeapBreakdown(ident, 1, msg);
            break;
        }
        if (pBlock->mState == 0) {
            pNode = (MemNode_t *)(pBlock + 1);
            if ((unsigned int)pNode->mSize < 16 || (unsigned int)pNode->mSize > pHeap->mSize
                || (pNode->mSize & 3) != 0) {
                sprintf(msg, "MemCheckSentinelAll: free block %08x has bad size", pBlock);
                MemHeapBreakdown(ident, 1, msg);
                break;
            }
            if ((char *)pNode->mpParent < pHeap->mpStart || (char *)pNode->mpParent > pHeap->mpEnd
                || ((unsigned int)pNode->mpParent & 15) != 0) {
                sprintf(msg, "MemCheckSentinelAll: free block %08x has bad pParent", pBlock);
                MemHeapBreakdown(ident, 1, msg);
                break;
            }
            if (pNode->mpLeft != 0
                && ((char *)pNode->mpLeft < pHeap->mpStart || (char *)pNode->mpLeft > pHeap->mpEnd
                    || ((unsigned int)pNode->mpLeft & 15) != 0)) {
                sprintf(msg, "MemCheckSentinelAll: free block %08x has bad pLess", pBlock);
                MemHeapBreakdown(ident, 1, msg);
                break;
            }
            if (pNode->mpRight != 0
                && ((char *)pNode->mpRight < pHeap->mpStart || (char *)pNode->mpRight > pHeap->mpEnd
                    || ((unsigned int)pNode->mpRight & 15) != 0)) {
                sprintf(msg, "MemCheckSentinelAll: free block %08x has bad pMore", pBlock);
                MemHeapBreakdown(ident, 1, msg);
                break;
            }
        }
    }
    SysExitCriticalSectionFunc(&_Mem_Crit);
}

static int _MemCheckSentinel(int a, void *pAddr)
{
    MemHeap_t *pHeap = _FindHeapByAddr(pAddr);
    MemBlock_t *pBlock;

    if (pHeap != 0) {
        if (pHeap->mpFuncs != 0) {
            return pHeap->mpFuncs->mVerifyAddr(pHeap + 1, pAddr);
        }
        if (((unsigned int)pAddr & 15) == 0 && (char *)pAddr >= pHeap->mpStart && (char *)pAddr <= pHeap->mpEnd) {
            SysEnterCriticalSectionFunc(&_Mem_Crit);
            pBlock = (MemBlock_t *)pAddr - 1;
            if (pBlock->mOffset >= 0xC && pBlock->mOffset <= 0x200 && pBlock->mpHeap == pHeap
                && pHeap->mpSelf == pHeap && (char *)pBlock->mpTail >= pHeap->mpStart
                && (char *)pBlock->mpTail <= pHeap->mpEnd && ((unsigned int)pBlock->mpTail & 3) == 0
                && *pBlock->mpTail == &pBlock->mpTail) {
                SysExitCriticalSectionFunc(&_Mem_Crit);
                return 0;
            }
            SysExitCriticalSectionFunc(&_Mem_Crit);
        }
    }
    return 0x10009;
}

static int _MemHeapBreakdown(int ident, int flags, const char *pMessage, int size)
{
    MemHeap_t *pHeap = _FindHeapByIdent(ident);
    MemBlock_t *pBlock;
    char msg[256];

    if ((flags & 0x20) && pMessage != 0 && *pMessage != 0) {
        sprintf(msg, "MemHeapBreakdown: %s", pMessage);
        _Mem_HeapPrint(msg);
    }
    if (flags & 0x10) {
        sprintf(msg, "memory.lib: pAlloc %d bytes failed: free list follows:", size);
        _Mem_HeapPrint(msg);
    }
    if (ident == -1) {
        for (pHeap = _Mem_pHeapList; pHeap != 0; pHeap = pHeap->mpNext) {
            if (_Mem_HeapBreakdown != 0) {
                _Mem_HeapBreakdown(pHeap->mId, (unsigned char)flags | 0x20, 0, 0);
            }
        }
        return 0;
    }
    if (pHeap == 0 || pHeap->mpSelf != pHeap) {
        return 0;
    }
    if (flags == 0) {
        flags = 7;
    }
    if (pHeap->mpFuncs != 0) {
        pHeap->mpFuncs->mDisplay(pHeap + 1, flags);
        return 0;
    }
    _PrintInfo(pHeap);
    if (flags & 0x45) {
        _PrintBlock(0);
        for (pBlock = (MemBlock_t *)pHeap - 1;;
             pBlock = (MemBlock_t *)((char *)pBlock->mpTail + 4 + *(short *)((char *)pBlock->mpTail + 4)) - 1) {
            if (!(flags & 0x40) || (unsigned int)((char *)pBlock->mpTail - (char *)*pBlock->mpTail - 4) >= 0x8000) {
                _PrintBlock(pBlock);
            }
            if (pBlock->mState == 3) {
                break;
            }
        }
    }
    if (flags & 2) {
        _PrintFree(pHeap->mRoot.mpRight, 0);
    }
    _Mem_HeapPrint(0);
    return 0;
}

void MemDebugSetup(unsigned int flags, void (*pPrint)(const char *pMessage))
{
    unsigned int options = _Mem_uDebugOptions;

    if (flags & 1) {
        _Mem_uMemoryFill = 0xCC;
        options |= 1;
    }
    if (flags & 2) {
        _Mem_uHeapDebug = 0x60;
        options |= 2;
    }
    if (flags & 4) {
        _Mem_uConsistCheck = 1;
        options |= 4;
    }
    if (pPrint != 0) {
        _Mem_HeapPrint = pPrint;
    }
    if (flags & 8) {
        _Mem_CheckSentinelAll = _MemCheckSentinelAll;
        _Mem_CheckSentinel = _MemCheckSentinel;
        options |= 8;
    } else {
        _Mem_CheckSentinelAll = 0;
        _Mem_CheckSentinel = 0;
        options &= ~8;
    }
    if (flags & 0x10) {
        options |= 0x10;
        _Mem_HeapBreakdown = _MemHeapBreakdown;
    }
    if (flags & 0x20) {
        options |= 0x20;
        _Mem_bForceLabel = 1;
    }
    _Mem_uDebugOptions = options;
}

int MemInit(MemInitParams_t *pParams)
{
    int result = 0;

    SysInitCriticalSectionFunc(&_Mem_Crit);
    _Mem_pHeapList = 0;
    _Mem_pHeapDefault = 0;
    _Mem_HeapPrint = _PrintDefault;
    if (pParams != 0) {
        result = MemInitHeap(pParams->mpHeap);
        if (result == 0) {
            _Mem_heapCreatedByLib = pParams->mpHeap->mId;
        }
    }
    return result;
}

int MemShutdown(void)
{
    if (_Mem_heapCreatedByLib != 0) {
        MemShutdownHeap(_Mem_heapCreatedByLib);
    }
    while (_Mem_pHeapList != 0) {
        MemShutdownHeap(_Mem_pHeapList->mId);
    }
    _Mem_pHeapList = 0;
    _Mem_pHeapDefault = 0;
    _Mem_bForceLabel = 0;
    SysShutdownCriticalSectionFunc(&_Mem_Crit);
    return 0;
}

int MemInitHeap(MemHeapDesc_t *pParams)
{
    int ownsMemory = 0;
    int ident = pParams->mId;
    unsigned int align = pParams->mAlign;
    char *pStart = pParams->mStart;
    unsigned int size = pParams->mSize;
    MemHeap_t *pScan;
    MemHeap_t *pHeap;
    MemHeap_t *pParent;
    MemBlock_t *pBlock;
    MemDebugInfo_t *pInfo;
    unsigned int misalign;
    char *pEnd;
    char *pData;

    for (pScan = _Mem_pHeapList; pScan != 0; pScan = pScan->mpNext) {
        if (ident == pScan->mId) {
            return 0x10004;
        }
    }
    if (pStart == (char *)-1) {
        ownsMemory = 1;
        pStart = MemGetMemLL(size);
        if (pStart == 0) {
            size = 0;
        }
    }
    pParent = _FindHeapByIdent((int)pStart);
    if (pParent != 0) {
        pStart = MemHAllocMem(pParent->mId, size, 0, 0);
        if (pStart == 0) {
            size = 0;
        }
    } else {
        for (pScan = _Mem_pHeapList; pScan != 0; pScan = pScan->mpNext) {
            if (pStart < pScan->mpEnd && pStart + size > pScan->mpStart) {
                size = 0;
                break;
            }
        }
    }
    misalign = (unsigned int)pStart & 15;
    if (misalign != 0 || size <= 0xFF) {
        if (pParent != 0 && pStart != 0) {
            MemFree(pStart);
        }
        return 0x10009;
    }
    memset(pStart, 0, size);
    pEnd = pStart + size;
    pBlock = (MemBlock_t *)(pEnd - 0x10);
    pBlock->mOffset = 12;
    pBlock->mState = 3;
    pBlock->mpTail = (void **)(pEnd - 4);
    *(void ***)(pEnd - 4) = &pBlock->mpTail;
    pBlock = (MemBlock_t *)pStart;
    pBlock->mOffset = 12;
    pBlock->mState = 2;
    pBlock->mpTail = (void **)(pEnd - 0x14);
    *(void ***)(pEnd - 0x14) = &pBlock->mpTail;
    if (_SplitBlock(pBlock, 16, 0, sizeof(MemHeap_t)) == 0) {
        return 0x10006;
    }
    // FAKEMATCH: dead clear of pBlock ends its equivalence with pStart, so the record address is formed from
    // pStart (lha 0(r30), stwx through r30) as in the target
    pBlock = 0;
    pHeap = (MemHeap_t *)(pStart + ((MemBlock_t *)pStart)->mOffset);
    pBlock = (MemBlock_t *)pHeap - 1;
    pBlock->mState = 2;
    pBlock->mpHeap = pHeap;
    pHeap->mId = ident;
    pHeap->mAlign = (align + 15) & ~15;
    pHeap->mpStart = pStart;
    pHeap->mpEnd = pEnd;
    pHeap->mDebugBytes = 0;
    pHeap->mUnk74 = 0x7FFFFFFF;
    pHeap->mDebugSize = _Mem_uHeapDebug;
    pHeap->mpSelf = pHeap;
    pHeap->mSize = size;
    pHeap->mDebug = _Mem_uConsistCheck;
    pHeap->mFill = _Mem_uMemoryFill;
    pHeap->mMinLargestFree = size;
    pHeap->mOwnsMemory = ownsMemory;
    strcpy(pHeap->mName, pParams->mName);
    if (pBlock->mOffset > 0x6B) {
        pInfo = (MemDebugInfo_t *)((char *)pBlock - (pBlock->mOffset - 0xC));
    } else {
        pInfo = 0;
    }
    if (pInfo != 0) {
        memset(pInfo->mGuard, '*', sizeof(pInfo->mGuard));
        memcpy(pInfo->mLabel, "HEAD BLOCK", 11);
        memcpy(pInfo->mName, "HEAD BLOCK", 11);
        memcpy(pInfo->mFile, "memory.lib", 11);
    }
    pData = (char *)pBlock->mpTail + (*(short *)((char *)pBlock->mpTail + 4) + 4);
    pBlock = (MemBlock_t *)(pData - 0xC);
    pBlock->mpHeap = pHeap;
    _FreeListInsert(pHeap, (MemNode_t *)pData);
    pHeap->mUsedBytes = pHeap->mSize - pHeap->mFreeBytes;
    ((MemBlock_t *)((char *)pBlock->mpTail + 4 + *(short *)((char *)pBlock->mpTail + 4)) - 1)->mpHeap = pHeap;
    pHeap->mpNext = _Mem_pHeapList;
    _Mem_pHeapList = pHeap;
    if (pParent != 0) {
        pHeap->mpSub = pParent->mpSub;
        pParent->mpSub = pHeap;
    } else {
        pHeap->mpSub = 0;
    }
    pHeap->mpParent = pParent;
    _BuildHeapAddrTable();
    if (_Mem_pHeapDefault == 0) {
        _Mem_pHeapDefault = pHeap;
    }
    return 0;
}

void *MemCustomHeap(int ident, int parentIdent, char *pStart, unsigned int size, int dataSize,
                  MemHeapFuncs_t *pFuncs)
{
    MemHeap_t *pHeap;
    int total;

    for (pHeap = _Mem_pHeapList; pHeap != 0; pHeap = pHeap->mpNext) {
        if (ident == pHeap->mId || (pStart < pHeap->mpEnd && pStart + size > pHeap->mpStart)) {
            goto fail;
        }
    }
    if (dataSize == 0) {
        dataSize = 1;
    }
    total = dataSize + sizeof(MemHeap_t);
    pHeap = MemHAllocMem(parentIdent, total, 0, 0);
    if (pHeap == 0) {
        goto fail;
    }
    memset(pHeap, 0, total);
    pHeap->mId = ident;
    pHeap->mpSelf = pHeap;
    pHeap->mpStart = pStart;
    pHeap->mSize = size;
    pHeap->mpEnd = pStart + size;
    pHeap->mDebugSize = _Mem_uHeapDebug;
    pHeap->mDebug = _Mem_uConsistCheck;
    pHeap->mpFuncs = pFuncs;
    pHeap->mpNext = _Mem_pHeapList;
    _Mem_pHeapList = pHeap;
    _BuildHeapAddrTable();
    return pHeap + 1;
fail:
    return 0;
}

int MemShutdownHeap(int ident)
{
    MemHeap_t **ppLink = &_Mem_pHeapList;
    MemHeap_t *pHeap;
    MemHeap_t *pParent;
    int freeStart = 0;
    int ownsMemory;
    char *pStart;

    while ((pHeap = *ppLink) != 0) {
        if (ident == -1 || ident == pHeap->mId) {
            if (pHeap->mpParent != 0) {
                freeStart = 1;
                for (pParent = pHeap->mpParent; pParent != 0; pParent = pParent->mpSub) {
                    if (pParent->mpSub == pHeap) {
                        pParent->mpSub = pHeap->mpSub;
                        break;
                    }
                }
            }
            ownsMemory = pHeap->mOwnsMemory;
            *ppLink = pHeap->mpNext;
            pStart = pHeap->mpStart;
            if (pHeap->mpFuncs != 0) {
                pHeap->mpFuncs->mDestroy(pHeap + 1);
                MemFree(pHeap);
            } else if (pHeap->mFill != 0x80) {
                memset(pStart, pHeap->mFill, pHeap->mSize);
            }
            if (freeStart) {
                MemFree(pStart);
            }
            if (ownsMemory) {
                MemFreeMemLL(pStart);
            }
        } else {
            ppLink = &pHeap->mpNext;
        }
    }
    _BuildHeapAddrTable();
    return 0;
}

void MemCheckSentinelAll(int ident)
{
    if (_Mem_CheckSentinelAll != 0) {
        _Mem_CheckSentinelAll(ident);
    }
}

int MemHeapBreakdown(int ident, int flags, const char *pMessage)
{
    if (_Mem_HeapBreakdown != 0) {
        _Mem_HeapBreakdown(ident, flags | 0x20, pMessage, 0);
    }
    return 0;
}

int MemHeapActive(int ident)
{
    return _FindHeapByIdent(ident) != 0;
}

int MemFindUnusedHeap(void)
{
    int ident;
    MemHeap_t *pHeap;

    for (ident = 1;; ident++) {
        if ((ident & -ident) != ident) {
            for (pHeap = _Mem_pHeapList; pHeap != 0; pHeap = pHeap->mpNext) {
                if (pHeap->mId == ident) {
                    break;
                }
            }
            if (pHeap == 0) {
                return ident;
            }
        }
    }
}

void MemSetDefaultHeap(int ident)
{
    _Mem_pHeapDefault = _FindHeapByIdent(ident);
}

int MemGetDefaultHeap(void)
{
    MemHeap_t *pHeap = _Mem_pHeapDefault;
    int ident = 1;

    if (pHeap != 0) {
        ident = pHeap->mId;
    }
    return ident;
}

char *MemGetHeapStart(int ident)
{
    char *pStart = 0;
    MemHeap_t *pHeap = _FindHeapByIdent(ident);

    if (pHeap != 0) {
        pStart = pHeap->mpStart;
    }
    return pStart;
}

unsigned int MemGetLargestFree(int ident)
{
    unsigned int largest = 0;
    MemHeap_t *pHeap = _FindHeapByIdent(ident);
    MemNode_t *pNode;

    if (pHeap == 0) {
        return 0;
    }
    if (pHeap->mpFuncs != 0) {
        return pHeap->mpFuncs->mInfo(pHeap + 1, 3);
    }
    for (pNode = pHeap->mRoot.mpRight; pNode != 0; pNode = pNode->mpRight) {
        largest = pNode->mSize;
    }
    return largest;
}

int MemCheckSentinel(int a, void *pAddr)
{
    if (_Mem_CheckSentinel != 0) {
        _Mem_CheckSentinel(a, pAddr);
    }
    return 0;
}

static void *_MemAllocInternal(int ident, unsigned int size, int flags, int offset)
{
    MemHeap_t *pHeap = _FindHeapByIdent(ident);
    const char *pName = "";
    const char *pContext = pName;
    const char *pFile = pContext;
    MemBlock_t *pBlock;
    MemDebugInfo_t *pInfo;
    void *pResult;
    unsigned int align;
    unsigned int used;
    unsigned int largest;

    if (pHeap == 0 || size > pHeap->mSize) {
        goto fail;
    }
    if (size == 0) {
        size = 1;
    }
    pName = pHeap->mLabels[pHeap->mLabelDepth];
    if (pHeap->mpFuncs != 0) {
        pResult = pHeap->mpFuncs->mAlloc(pHeap + 1, size, flags, pName, pContext, pContext, 0);
        if (pResult == 0 && pHeap->mpFailHook != 0) {
            pHeap->mpFailHook(pHeap->mId, size);
        }
        return pResult;
    }
    if (pHeap->mDebug) {
        MemCheckSentinelAll(pHeap->mId);
    }
    SysEnterCriticalSectionFunc(&_Mem_Crit);
    align = 16;
    if (flags & 0x20) {
        align = 32;
    }
    if (flags & 0x40) {
        align = 64;
    }
    if (flags & 0x80) {
        align = 128;
    }
    if (flags & 0x100) {
        align = 256;
    }
    if (align < pHeap->mAlign) {
        align = pHeap->mAlign;
    }
    if (flags & 2) {
        pBlock = _FindAndSplitHead(pHeap, align, offset, size);
    } else if (flags & 4) {
        pBlock = _FindAndSplitTail(pHeap, align, offset, size);
    } else {
        pBlock = _FindAndSplit(&pHeap->mRoot, align, offset, size);
    }
    if (pBlock == 0) {
        if (_Mem_HeapBreakdown != 0) {
            _Mem_HeapBreakdown(pHeap->mId, 18, 0, size);
        }
        SysExitCriticalSectionFunc(&_Mem_Crit);
    fail:
        if (pHeap->mpFailHook != 0) {
            pHeap->mpFailHook(pHeap->mId, size);
        }
        return 0;
    }
    used = ((char *)pBlock->mpTail - (char *)*pBlock->mpTail) + pBlock->mOffset;
    pHeap->mUsedBytes += used;
    pHeap->mNumUsed++;
    if (pHeap->mUsedBytes > pHeap->mMaxUsedBytes) {
        pHeap->mMaxUsedBytes = pHeap->mUsedBytes;
    }
    if (pHeap->mNumUsed > pHeap->mMaxUsed) {
        pHeap->mMaxUsed = pHeap->mNumUsed;
    }
    largest = MemGetLargestFree(pHeap->mId);
    if (pHeap->mMinLargestFree > largest) {
        pHeap->mMinLargestFree = largest;
    }
    pHeap->mAllocCount++;
    if (pBlock->mOffset > 0x6B) {
        pInfo = (MemDebugInfo_t *)((char *)pBlock - (pBlock->mOffset - 0xC));
    } else {
        pInfo = 0;
    }
    if (pInfo != 0) {
        _DebugSetup(pInfo, pFile, 0, pContext, pName, pHeap->mDebugExtra);
        pInfo->mSize = (char *)pBlock->mpTail - (char *)*pBlock->mpTail + 12;
        pHeap->mDebugBytes += pInfo->mSize;
        if (pHeap->mDebugBytes > pHeap->mMaxDebugBytes) {
            pHeap->mMaxDebugBytes = pHeap->mDebugBytes;
        }
    }
    SysExitCriticalSectionFunc(&_Mem_Crit);
    return pBlock + 1;
}

void *MemAllocMem(int size, int flags, int offset)
{
    return _MemAllocInternal(0, size, flags, offset);
}

void *MemHAllocMem(int ident, int size, int flags, int offset)
{
    return _MemAllocInternal(ident, size, flags, offset);
}

int MemFree(void *pAddr)
{
    MemHeap_t *pHeap = _FindHeapByAddr(pAddr);
    MemBlock_t *pBlock;
    MemBlock_t *pNext;
    MemBlock_t *pPrev;
    char *pData;
    void **pLink;
    MemDebugInfo_t *pInfo;

    if (pHeap == 0) {
        return 0;
    }
    if (pHeap->mpFuncs != 0) {
        return pHeap->mpFuncs->mFree(pHeap + 1, pAddr);
    }
    pBlock = (MemBlock_t *)((char *)pAddr - 0xC);
    if (pBlock->mState != 1) {
        return 0x10009;
    }
    if (pBlock->mpHeap != pHeap) {
        return 0x10003;
    }
    if (pHeap->mDebug) {
        MemCheckSentinel(pHeap->mId, pAddr);
        MemCheckSentinelAll(pHeap->mId);
    }
    SysEnterCriticalSectionFunc(&_Mem_Crit);
    pHeap->mUsedBytes -= ((char *)pBlock->mpTail - (char *)*pBlock->mpTail) + pBlock->mOffset;
    pHeap->mNumUsed--;
    pHeap->mFreeCount++;
    if (pBlock->mOffset > 0x6B) {
        pInfo = (MemDebugInfo_t *)((char *)pBlock - (pBlock->mOffset - 0xC));
    } else {
        pInfo = 0;
    }
    if (pInfo != 0) {
        pHeap->mDebugBytes -= pInfo->mSize;
    }
    if (pHeap->mFill != 0x80) {
        memset(pBlock + 1, pHeap->mFill, (char *)pBlock->mpTail - (char *)*pBlock->mpTail - 4);
    }
    pData = (char *)pBlock->mpTail + (*(short *)((char *)pBlock->mpTail + 4) + 4);
    pNext = (MemBlock_t *)(pData - 0xC);
    if (pNext->mState == 0) {
        _FreeListDelete(pHeap, (MemNode_t *)pData);
        pBlock->mpTail = pNext->mpTail;
        *pBlock->mpTail = &pBlock->mpTail;
        memset((char *)pNext - pNext->mOffset + 0xC, pHeap->mFill, pNext->mOffset);
    }
    pLink = ((MemBlock_t *)((char *)pBlock - pBlock->mOffset))->mpTail;
    pPrev = (MemBlock_t *)((char *)pLink - 8);
    if (pPrev->mState == 0) {
        _FreeListDelete(pHeap, (MemNode_t *)(pLink + 1));
        pPrev->mpTail = pBlock->mpTail;
        *pPrev->mpTail = pLink;
        memset((char *)pBlock - pBlock->mOffset + 0xC, pHeap->mFill, pBlock->mOffset);
        pBlock = pPrev;
    }
    if (pBlock->mOffset > 0x6B) {
        pInfo = (MemDebugInfo_t *)((char *)pBlock - (pBlock->mOffset - 0xC));
    } else {
        pInfo = 0;
    }
    if (pInfo != 0) {
        memset(pInfo->mGuard, '*', sizeof(pInfo->mGuard));
        if (pInfo->mLabel[0] != 0) {
            pInfo->mLabel[0] = '*';
        }
        if (pInfo->mName[0] != 0) {
            pInfo->mName[0] = '*';
        }
        if (pInfo->mFile[0] != 0) {
            pInfo->mFile[0] = '*';
        }
    }
    pBlock->mState = 0;
    ((MemNode_t *)(pBlock + 1))->mSize = (char *)pBlock->mpTail - (char *)*pBlock->mpTail - 4;
    _FreeListInsert(pHeap, (MemNode_t *)(pBlock + 1));
    SysExitCriticalSectionFunc(&_Mem_Crit);
    return 0;
}

void *MemHReallocMem(int ident, void *pAddr, int size, int flags, int offset)
{
    MemHeap_t *pHeap = _FindHeapByAddr(pAddr);
    MemBlock_t *pBlock;
    MemBlock_t *pNext;
    MemDebugInfo_t *pInfo;
    void *pNew;
    int oldSize;
    int avail;
    int need;

    if (pHeap == 0) {
        return 0;
    }
    if (pHeap->mpFuncs != 0) {
        return pHeap->mpFuncs->mResize(pHeap + 1, pAddr, size, flags);
    }
    pBlock = (MemBlock_t *)((char *)pAddr - 0xC);
    if (pBlock->mState != 1 || pBlock->mpHeap != pHeap) {
        return 0;
    }
    if (pHeap->mDebug) {
        MemCheckSentinel(ident, pAddr);
        MemCheckSentinelAll(pHeap->mId);
    }
    SysEnterCriticalSectionFunc(&_Mem_Crit);
    pNext = (MemBlock_t *)((char *)pBlock->mpTail + 4 + *(short *)((char *)pBlock->mpTail + 4)) - 1;
    oldSize = (char *)pBlock->mpTail - (char *)*pBlock->mpTail - 4;
    if (pNext->mState == 0) {
        if (pBlock->mOffset > 0x6B) {
            pInfo = (MemDebugInfo_t *)((char *)pBlock - (pBlock->mOffset - 0xC));
        } else {
            pInfo = 0;
        }
        if (pInfo != 0) {
            pInfo->mSize += ((char *)pNext->mpTail - (char *)*pNext->mpTail) + pNext->mOffset;
            pHeap->mDebugBytes += ((char *)pNext->mpTail - (char *)*pNext->mpTail) + pNext->mOffset;
        }
        pHeap->mUsedBytes += ((char *)pNext->mpTail - (char *)*pNext->mpTail) + pNext->mOffset;
        _FreeListDelete(pHeap, (MemNode_t *)(pNext + 1));
        pBlock->mpTail = pNext->mpTail;
        *pBlock->mpTail = &pBlock->mpTail;
        memset((char *)pNext - pNext->mOffset + 0xC, 0, pNext->mOffset);
    }
    avail = (char *)pBlock->mpTail - (char *)*pBlock->mpTail;
    need = size + 4;
    if (avail - need < 0) {
        pNew = _MemAllocInternal(ident, size, flags, offset);
        if (pNew == 0) {
            MemFree(pAddr);
            SysExitCriticalSectionFunc(&_Mem_Crit);
            return 0;
        }
        memcpy(pNew, pAddr, oldSize);
        MemFree(pAddr);
        pAddr = pNew;
    } else {
        pHeap->mUsedBytes -= avail + pBlock->mOffset;
        _ShortenBlock(pBlock, size);
        pHeap->mUsedBytes += ((char *)pBlock->mpTail - (char *)*pBlock->mpTail) + pBlock->mOffset;
        if (pBlock->mOffset > 0x6B) {
            pInfo = (MemDebugInfo_t *)((char *)pBlock - (pBlock->mOffset - 0xC));
        } else {
            pInfo = 0;
        }
        if (pInfo != 0) {
            pHeap->mDebugBytes -= pInfo->mSize;
            pInfo->mSize = (char *)pBlock->mpTail - (char *)*pBlock->mpTail + 12;
            pHeap->mDebugBytes += pInfo->mSize;
        }
    }
    SysExitCriticalSectionFunc(&_Mem_Crit);
    return pAddr;
}

void *MemReallocMem(void *pAddr, int size, int ident, int flags)
{
    return MemHReallocMem(0, pAddr, size, ident, flags);
}

int MemGetSizeByAddr(int a, void *pAddr)
{
    MemHeap_t *pHeap = _FindHeapByAddr(pAddr);
    void **pTail;
    int size;

    if (pHeap == 0) {
        return 0;
    }
    if (pHeap->mpFuncs != 0) {
        return pHeap->mpFuncs->mSizeof(pHeap + 1, pAddr);
    }
    if (pHeap->mDebug) {
        MemCheckSentinel(a, pAddr);
    }
    SysEnterCriticalSectionFunc(&_Mem_Crit);
    pTail = ((void ***)pAddr)[-1];
    size = (char *)pTail - (char *)*pTail - 4;
    SysExitCriticalSectionFunc(&_Mem_Crit);
    return size;
}

void MemCopy(void *pDst, void *pSrc, int size)
{
    MemHeap_t *pSrcHeap;
    MemHeap_t *pDstHeap;
    int kind;

    if (size <= 0) {
        return;
    }
    pSrcHeap = _FindHeapByAddr(pSrc);
    pDstHeap = _FindHeapByAddr(pDst);
    kind = 0;
    if (pSrcHeap != 0 && pSrcHeap->mpFuncs != 0) {
        kind = 1;
    }
    if (pDstHeap != 0 && pDstHeap->mpFuncs != 0) {
        kind |= 2;
    }
    if (kind == 0) {
        memcpy(pDst, pSrc, size);
    } else if (kind == 1) {
        if (pSrcHeap->mCopy != 0) {
            pSrcHeap->mCopy(pDst, 0, pSrc, 1, size);
        }
    } else if (kind == 2) {
        if (pDstHeap->mCopy != 0) {
            pSrcHeap->mCopy(pDst, 1, pSrc, 0, size);
        }
    } else if (pSrcHeap == pDstHeap) {
        pSrcHeap->mCopy(pDst, 1, pSrc, 1, size);
    }
}

void MemSetGroupLabel(int ident, const char *pLabel)
{
    MemHeap_t *pHeap;
    int i;
    char *pOut;

    if (pLabel == 0) {
        pLabel = "";
    }
    for (pHeap = _Mem_pHeapList; pHeap != 0; pHeap = pHeap->mpNext) {
        if (ident == -1 || ident == pHeap->mId) {
            pOut = pHeap->mLabels[pHeap->mLabelDepth];
            for (i = 0; i != 15 && pLabel[i] != 0; i++) {
                pOut[i] = pLabel[i];
            }
            pOut[i] = 0;
        }
    }
}

void MemPushGroupLabel(int ident)
{
    MemHeap_t *pHeap;

    for (pHeap = _Mem_pHeapList; pHeap != 0; pHeap = pHeap->mpNext) {
        if (ident == -1 || ident == pHeap->mId) {
            if (pHeap->mLabelDepth < 5) {
                pHeap->mLabelDepth++;
                strcpy(pHeap->mLabels[pHeap->mLabelDepth], pHeap->mLabels[pHeap->mLabelDepth - 1]);
            }
        }
    }
}

void MemPopGroupLabel(int ident)
{
    MemHeap_t *pHeap;

    for (pHeap = _Mem_pHeapList; pHeap != 0; pHeap = pHeap->mpNext) {
        if (ident == -1 || ident == pHeap->mId) {
            if (pHeap->mLabelDepth != 0) {
                pHeap->mLabelDepth--;
            }
        }
    }
}

void MemGetGroupLabelByAddr(void *pAddr, char *pOut, int size)
{
    MemBlock_t *pBlock = (MemBlock_t *)((char *)pAddr - 0xC);
    char *pDebug;

    if (pBlock->mOffset > 0x6B) {
        pDebug = (char *)pBlock - (pBlock->mOffset - 0xC);
    } else {
        pDebug = 0;
    }
    if (pDebug != 0) {
        strnzcpy(pOut, pDebug + 0x3C, size);
    }
}

void MemPrintHeapStatistics(int ident, const char *pMessage)
{
    MemHeap_t *pHeap;
    char msg[256];

    if (pMessage != 0 && *pMessage != 0) {
        _Mem_HeapPrint("--------------------------------------------------------------------------");
        sprintf(msg, "MEMORY.LIB: %s", pMessage);
        _Mem_HeapPrint(msg);
        _Mem_HeapPrint("--------------------------------------------------------------------------");
    }
    for (pHeap = _Mem_pHeapList; pHeap != 0; pHeap = pHeap->mpNext) {
        if (ident != -1 && ident != pHeap->mId) {
            continue;
        }
        _Mem_HeapPrint("--------------------------------------------------------------------------");
        sprintf(msg, "MEMORY.LIB: Memory statistics of Memory Heap %d", pHeap->mId);
        _Mem_HeapPrint(msg);
        _Mem_HeapPrint("--------------------------------------------------------------------------");
        _Mem_HeapPrint("\n");
        _Mem_HeapPrint("Statistic              Value             ");
        _Mem_HeapPrint("--------------------   ------------------");
        sprintf(msg, "Min Free Memory        %-8d  ", pHeap->mSize - pHeap->mMaxUsedBytes);
        _Mem_HeapPrint(msg);
        sprintf(msg, "Max Used Memory        %-8d  ", pHeap->mMaxUsedBytes);
        _Mem_HeapPrint(msg);
        sprintf(msg, "Min Largest Block      %-8d  ", pHeap->mMinLargestFree);
        _Mem_HeapPrint(msg);
        sprintf(msg, "Min Free Blocks        %-8d  ", pHeap->mMaxFree);
        _Mem_HeapPrint(msg);
        sprintf(msg, "Max Used Blocks        %-8d  ", pHeap->mMaxUsed);
        _Mem_HeapPrint(msg);
        sprintf(msg, "Max Total Blocks       %-8d  ", pHeap->mMaxFree + pHeap->mMaxUsed);
        _Mem_HeapPrint(msg);
        sprintf(msg, "Num Allocations        %-8d  ", pHeap->mAllocCount);
        _Mem_HeapPrint(msg);
        sprintf(msg, "Num Frees              %-8d  ", pHeap->mFreeCount);
        _Mem_HeapPrint(msg);
        _Mem_HeapPrint("\n\n");
    }
}

void MemPrintGroupStatistics(int ident, const char *pMessage)
{
    MemHeap_t *pHeap;
    MemBlock_t *pBlock;
    MemDebugInfo_t *pInfo;
    char msg[256];
    char aGroup[128][16];
    int aGroupBytes[128];
    int total;
    int size;
    int i;
    char overflow = 0;

    if (pMessage != 0 && *pMessage != 0) {
        _Mem_HeapPrint("--------------------------------------------------------------------------");
        sprintf(msg, "MEMORY.LIB: %s", pMessage);
        _Mem_HeapPrint(msg);
        _Mem_HeapPrint("--------------------------------------------------------------------------");
    }
    for (pHeap = _Mem_pHeapList; pHeap != 0; pHeap = pHeap->mpNext) {
        if (ident != -1 && ident != pHeap->mId) {
            continue;
        }
        _Mem_HeapPrint("--------------------------------------------------------------------------");
        sprintf(msg, "MEMORY.LIB: Group memory statistics of Memory Heap %d", pHeap->mId);
        _Mem_HeapPrint(msg);
        _Mem_HeapPrint("--------------------------------------------------------------------------");
        _Mem_HeapPrint("\n");
        memset(aGroupBytes, 0, sizeof(aGroupBytes));
        for (i = 0; i < 128; i++) {
            aGroup[i][0] = (char)0xFF;
            aGroup[i][1] = 0;
        }
        total = 0;
        for (pBlock = (MemBlock_t *)pHeap - 1; pBlock->mState != 3;
             pBlock = (MemBlock_t *)((char *)pBlock->mpTail + 4 + *(short *)((char *)pBlock->mpTail + 4)) - 1) {
            if (pBlock->mOffset > 0x6B) {
                pInfo = (MemDebugInfo_t *)((char *)pBlock - (pBlock->mOffset - 0xC));
            } else {
                pInfo = 0;
            }
            if (pInfo == 0 || pBlock->mState != 1) {
                continue;
            }
            for (i = 0; i < 128; i++) {
                if (strcmp(aGroup[i], pInfo->mName) == 0) {
                    break;
                }
                if (aGroup[i][0] == (char)0xFF) {
                    strcpy(aGroup[i], pInfo->mName);
                    break;
                }
            }
            if (i >= 128) {
                overflow = 1;
                continue;
            }
            size = (char *)pBlock->mpTail - (char *)*pBlock->mpTail - 4;
            aGroupBytes[i] += size;
            total += size;
        }
        if (overflow) {
            sprintf(msg, "!!Warning: MEM_MAX_NUM_GROUPS=%d groups exceeded; Results inaccurate", 128);
            _Mem_HeapPrint(msg);
        }
        _Mem_HeapPrint("Group               Usage             ");
        _Mem_HeapPrint("------------------  ------------------");
        for (i = 0; i < 128 && aGroup[i][0] != (char)0xFF; i++) {
            sprintf(msg, "%18s  %dK", aGroup[i], (aGroupBytes[i] + 1023) / 1024);
            _Mem_HeapPrint(msg);
        }
        _Mem_HeapPrint("------------------  ------------------");
        sprintf(msg, "%18s  %dK / %dK", "Total", (total + 1023) / 1024, (pHeap->mSize + 1023) >> 10);
        _Mem_HeapPrint(msg);
        _Mem_HeapPrint("\n\n");
    }
}
