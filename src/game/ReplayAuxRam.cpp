/* Keeps replay frames in auxiliary RAM: stores each recorded frame there and copies frames back
   into a ring of four main-RAM buffers for playback. */
#include "engine/MemAlloc.h"

extern "C" {
void AuxRamUpload(void *pDst, char *pSrc, int size);
void AuxRamDownload(char *pDst, void *pSrc, int size);
void *MemHAllocMem(int a, int size, int c, int d);
}

static unsigned int _ReplayAuxRam_iScratchSlot = 0;
static char *_ReplayAuxRam_pScratch;
static char *_ReplayAuxRam_pFrames;

extern "C" void ReplayAuxRamStoreFrame(char *pSrc, int index, int size)
{
    AuxRamUpload(_ReplayAuxRam_pFrames + index * size, pSrc, size);
}

extern "C" char *ReplayAuxRamGetScratch(int a, int size)
{
    unsigned int slot = _ReplayAuxRam_iScratchSlot;

    if (++_ReplayAuxRam_iScratchSlot > 3) {
        _ReplayAuxRam_iScratchSlot = 0;
    }
    return _ReplayAuxRam_pScratch + slot * size;
}

extern "C" char *ReplayAuxRamLoadFrame(int index, int size)
{
    unsigned int slot = _ReplayAuxRam_iScratchSlot;
    char *pDst;

    if (++_ReplayAuxRam_iScratchSlot > 3) {
        _ReplayAuxRam_iScratchSlot = 0;
    }
    pDst = _ReplayAuxRam_pScratch + slot * size;
    AuxRamDownload(pDst, _ReplayAuxRam_pFrames + index * size, size);
    return pDst;
}

extern "C" void ReplayAuxRamInit(int count, int size)
{
    _ReplayAuxRam_pScratch = (char *)MemAllocMem(size * 4, 0, 0);
    _ReplayAuxRam_pFrames = (char *)MemHAllocMem(16, count * size, 0, 0);
}

extern "C" void ReplayAuxRamShutdown(void)
{
    MemFree(_ReplayAuxRam_pScratch);
    _ReplayAuxRam_pScratch = 0;
    MemFree(_ReplayAuxRam_pFrames);
    _ReplayAuxRam_pFrames = 0;
}
