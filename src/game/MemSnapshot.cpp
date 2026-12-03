/* Copies a block of memory aside and later copies it back; the front-end DLL module uses
   it to keep a code range while that memory is reused. */

#include "engine/MemAlloc.h"
extern "C" {
void AuxRamUpload(void *pDst, char *pSrc, int size);
void AuxRamDownload(char *pDst, void *pSrc, int size);
void *MemHAllocMem(int a, int size, int c, int d);
}

static void *_MemSnapshot_pBuffer = 0;
static int _MemSnapshot_iSize;
static char *_MemSnapshot_pStart;

extern "C" void MemSnapshotRestore(char *pStart, char *pEnd)
{
    AuxRamDownload(_MemSnapshot_pStart, _MemSnapshot_pBuffer, _MemSnapshot_iSize);
    MemFree(_MemSnapshot_pBuffer);
    _MemSnapshot_pBuffer = 0;
}

extern "C" void MemSnapshotSave(char *pStart, char *pEnd)
{
    int size = (pEnd - pStart + 31) & ~31;

    _MemSnapshot_pBuffer = MemHAllocMem(16, size, 0, 0);
    AuxRamUpload(_MemSnapshot_pBuffer, pStart, size);
    _MemSnapshot_iSize = size;
    _MemSnapshot_pStart = pStart;
}
