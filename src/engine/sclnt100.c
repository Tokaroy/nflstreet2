/* 100 Hz clients (sclnt100.c): adds and removes the functions the sound server calls every tick. */

#include "engine/sndbank.h"

void SNDSYS_add100hzclient(void (*client)(void))
{
    if (sndgs.m168 != 0) {
        sndgs.m174[sndgs.m16A] = client;
        sndgs.m16A++;
    }
}

void SNDSYS_remove100hzclient(void (*client)(void))
{
    int i;

    if (sndgs.m168 != 0) {
        SNDSYS_entercritical();
        for (i = 0; i < sndgs.m16A; i++) {
            if (sndgs.m174[i] == client) {
                sndgs.m16A--;
                for (; i < sndgs.m16A; i++) {
                    sndgs.m174[i] = sndgs.m174[i + 1];
                }
                break;
            }
        }
        SNDSYS_leavecritical();
    }
}
