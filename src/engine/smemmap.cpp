/* Sound memory map: prints the sound library's main-RAM heap, each allocated block's offset and size
   and then the total in use. */

#include <stdio.h>
#include "engine/sndsys.h"

extern "C" {

void SNDMEM_printmap(void)
{
    SndMemPool_t *p;
    int count;
    int total;
    int i;

    p = sndgs.m1D4;
    count = -p->mNegativeEntryCount;
    total = 0;
    printf("\n");
    printf("SND library main RAM heap map.\n");
    printf("------------------------------\n");
    for (i = 0; i < count; i++) {
        printf("addr: %-6i size: %i\n", p->mEntries[i].mOffset, p->mEntries[i].mSize);
        total += p->mEntries[i].mSize;
    }
    printf("   Total main RAM in use: %i\n\n", total);
}

}
