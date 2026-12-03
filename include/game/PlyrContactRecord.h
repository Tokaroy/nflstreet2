#ifndef GAME_PLYRCONTACTRECORD_H
#define GAME_PLYRCONTACTRECORD_H

/* 16-byte record PlyrContactQueryPairRecords fills and PlyrContactApplyRecord applies. */
struct PlyrContactRecord_t {
    int mUnknown0;
    float mUnknown4;
    unsigned short mUnknown8;
    union { unsigned short mUnknown10; unsigned char mBytes10[2]; };
    union { unsigned short mUnknown12; unsigned char mBytes12[2]; };
    unsigned short mUnknown14;
};

#endif
