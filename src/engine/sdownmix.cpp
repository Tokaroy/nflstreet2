/* Default speaker azimuths (sdownmix.cpp): gives each channel of a multichannel sound its default
   azimuth for the current output mode. */

#include "engine/sndsys.h"

namespace Snd {
extern const unsigned char gAzimuthFoldDownLut[][6][6];
}

extern "C" {


void SetDefaultAzimuths(CHANPUB *p)
{
    const unsigned char *table = Snd::gAzimuthFoldDownLut[Snd::gFoldDownTarget][p->m23 - 1];
    CHANPUB *record;
    int i;

    for (i = 0; i < p->m23; i++) {
        // FAKEMATCH: the record-pointer local is needed for the target code; indexing the array in the store differs
        record = &sndgs.m1CC[p->m4[i]];
        record->m1C = table[i] << 8;
    }
}

}
