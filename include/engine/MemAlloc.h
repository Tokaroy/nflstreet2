#ifndef ENGINE_MEMALLOC_H
#define ENGINE_MEMALLOC_H

/* Allocation entry points of Memory.c (MemAllocMem, MemHAllocMem, MemFree). */

#ifdef __cplusplus
extern "C" {
#endif
void *MemAllocMem(int size, int flags, int offset);
void *MemHAllocMem(int ident, int size, int flags, int offset);
int MemFree(void *p);
#ifdef __cplusplus
}
#endif

#endif
