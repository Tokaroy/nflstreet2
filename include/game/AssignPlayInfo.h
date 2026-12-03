#ifndef GAME_ASSIGNPLAYINFO_H
#define GAME_ASSIGNPLAYINFO_H

#include "game/AssignPassRecord.h"
#include "game/AssignBallRelease.h"

/* Record at AssignPlayInfo_t +8, whose address AssignPlayInfoGetCover returns. The
   48-byte span is the one AssignPlayInfoSyncCompare compares as a unit (li r5,48 at
   0x8011F008); inside it only the accessed fields are declared. */
struct AssignPlayCover_t {
    short mUnknown0;
    unsigned short mUnknown2;
    unsigned char mUnknown4;
    unsigned char mUnknown5;
    unsigned char mUnknown6;
    char mUnknown7[1];
    unsigned char mUnknown8[4];
    unsigned char mUnknown12[4];
    unsigned char mUnknown16[7];
    char mUnknown23[1];
    unsigned char mUnknown24[8];
    unsigned char mUnknown32[7];
    char mUnknown39[1];
    unsigned char mUnknown40[8];
};

/* State allocated through SyncStateRegister under the id 'pinf' (AssignPlayInfoInit):
   576 bytes followed by mUnknown572 records of 32 bytes. */
struct AssignPlayInfo_t {
    float mUnknown0;
    unsigned char mUnknown4;
    unsigned char mUnknown5;
    unsigned char mUnknown6[2];
    AssignPlayCover_t mUnknown8;
    char mUnknown56[456];
    AssignPassRecord_t mUnknown512;
    char mUnknown528[44];
    unsigned char mUnknown572;
    char mUnknown573[3];
    AssignBallRelease_t mUnknown576[1];
};

#endif
