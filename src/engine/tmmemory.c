/* TM renderer memory: array allocation and release on the engine heap. */

#include "engine/tmlib.h"
#include "engine/MemAlloc.h"

void *TMMemAllocArray(int count, int size)
{
    if (count > 0 && size > 0) {
        return MemAllocMem(count * size, 0, 0);
    }
    return 0;
}

void TMMemFreeArray(void *p)
{
    if (p != 0) {
        MemFree(p);
    }
}
