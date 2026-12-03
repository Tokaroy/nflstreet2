/* Finds the next sound output mode that meets a patch's playback requirements. */

#include "engine/sndbank.h"
#include "engine/sndsys.h"

extern "C" {

int SNDI_validrendermode(int *modeCursor, const SNDIPATCHHEADER *header)
{
    int result = 0;
    int mode;
    int caps;

    for (mode = *modeCursor; mode < lbl_803A6C24.m1C.m28; mode = ++(*modeCursor)) {
        result = lbl_803A6C24.m1C.m2A[mode] & 0x70C;
        if (header->m18 & 0x70C) {
            result &= header->m18;
            if (result == 0) {
                // FAKEMATCH: dead reload of the cursor; it gives this path its own load so the
                // shared increment's load is not hoisted above the and. test.
                mode = *modeCursor;
                continue;
            }
        }
        caps = lbl_803A6C24.m1C.m2A[*modeCursor] & 0x60;
        if (header->m18 & 0x60) {
            caps &= header->m18;
            result |= caps;
            if (caps == 0) {
                result = 0;
                continue;
            }
        } else {
            result |= caps;
        }
        if (result != 0) {
            (*modeCursor)++;
            return result;
        }
    }
    return result;
}

}
