#include "engine/TibNew.h"
#include "engine/MemAlloc.h"

void *operator new(unsigned int size, int heap)
{
    return MemAllocMem(size, heap, 0);
}

void *operator new[](unsigned int size, int heap)
{
    return MemAllocMem(size, heap, 0);
}

void operator delete(void *p)
{
    if (p != 0) {
        MemFree(p);
    }
}

void operator delete[](void *p)
{
    if (p != 0) {
        MemFree(p);
    }
}
