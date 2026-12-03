/* Sound bank remove (sbremove.c): stops a bank's voices, releases its patches and ARAM copy and frees
   its bank-table slot; bank -1 removes every bank. */

#include "engine/sndbank.h"

int SNDbankremove(int bank)
{
    SNDIPATCHHEADER info;
    char *cursor;
    BankVer_t *hdr;
    int i;
    int more;

    if (bank == -1) {
        for (i = 0; i < sndgs.m1C.m8; i++) {
            SNDbankremove(i);
        }
        return 0;
    }
    if (SNDBANKI_valid(bank) != 0) {
        return -8;
    }
    SNDSYS_entercritical();
    hdr = sndgs.m1D0[bank].m0;
    for (i = 0; i < sndgs.m16C; i++) {
        // FAKEMATCH: the record-pointer local keeps the target's add order (array base first, index offset second)
        CHANPUB *rec = &sndgs.m1CC[i];

        if (rec->m4[7] == bank) {
            SNDstop(rec->m0);
        }
    }
    for (i = 0; i < hdr->m6; i++) {
        cursor = (char *)SNDBANKI_getppatch(hdr, i);
        if (cursor != 0) {
            cursor += 4;
            do {
                more = SNDI_parsetimbre(&cursor, &info);
                SNDBANKI_userdatacallback(&info, 2);
            } while (more != 0);
        }
    }
    if (sndgs.m1D0[bank].m4 != 0) {
        SNDPLATFORM_memfree(8, (void *)sndgs.m1D0[bank].m4);
    }
    sndgs.m1D0[bank].m0 = 0;
    sndgs.m1D0[bank].m8 = 0;
    SNDSYS_leavecritical();
    return 0;
}
