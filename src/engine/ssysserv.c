/* Sound system service clients (ssysserv.c): the list of functions the sound system calls on
   every service pass, with add, remove and the service pass itself. */

#include "engine/sndstrm.h"

void iSNDserveraddclient(void (*client)(void))
{
    sndgs.m18C[sndgs.m16B] = client;
    sndgs.m16B++;
}

void iSNDserverremoveclient(void (*client)(void))
{
    int i;

    for (i = 0; i < sndgs.m16B; i++) {
        if (sndgs.m18C[i] == client) {
            sndgs.m16B--;
            for (; i < sndgs.m16B; i++) {
                sndgs.m18C[i] = sndgs.m18C[i + 1];
            }
            return;
        }
    }
}

extern "C" {

void SNDSYS_service(void)
{
    int i;

    if (sndgs.m168 != 0) {
        for (i = 0; i < sndgs.m16B; i++) {
            sndgs.m18C[i]();
        }
    }
}

}
