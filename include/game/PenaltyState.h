#ifndef GAME_PENALTYSTATE_H
#define GAME_PENALTYSTATE_H

#include "game/Entry_800B206C.h"

/* The 96 bytes after the first word of PenaltyState_t, compared by
   _PenaltyCallCompare. */
struct PenaltySyncData_t {
    Entry_800B206C mUnknown0[1];
    Entry_800B206C mUnknown24[1];
    float mUnknown48;
    short mUnknown4C;
    unsigned char mUnknown4E[12];
    unsigned char mUnknown5A;
    unsigned char mUnknown5B;
    unsigned char mUnknown5C;
    unsigned char mUnknown5D;
    unsigned char mUnknown5E;
    unsigned char mUnknown5F[1];
};

/* Allocated through SyncStateRegister under the id 'penl' (PenaltyCallInit). */
struct PenaltyState_t {
    void *mpUnknown0;
    PenaltySyncData_t mUnknown4;
};

#endif
