/* Sound release (srelease.c): moves every voice of a playing sound into its release envelope stage,
   or stops the sound when a voice has no release stage. */

#include "engine/sndbank.h"

int SNDrelease(int handle)
{
    int index = SNDVOICEI_get(handle);
    int cursor;

    if (index >= 0) {
        cursor = -1;
        while (iSNDpatchkey(index, &cursor) != 0) {
            CHANPUB *rec = &sndgs.m1CC[cursor];
            int i;

            for (i = 0; i < rec->m23; i++) {
                CHANPUB *voice = &sndgs.m1CC[rec->m4[i]];

                if (voice->m5E < 0) {
                    if (voice->m0 >= 0) {
                        SNDPLATFORM_stop(cursor);
                        break;
                    }
                } else if (voice->m5D < voice->m5E) {
                    voice->m5D = voice->m5E;
                    voice->m44 = voice->m70[voice->m5E].m0;
                    voice->m3C = ((voice->m70[voice->m5E].m4 << 16) - voice->m40) / voice->m44;
                }
            }
        }
    }
    return index;
}
