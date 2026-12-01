#ifndef GAME_PLAYCALLSTATE_H
#define GAME_PLAYCALLSTATE_H

/* 72-byte block allocated through SyncStateRegister under the id 'pcal'. */
struct PlayCallState_t {
    unsigned char mUnknown0[4];
    int mUnknown4;
    unsigned int mUnknown8;
    int mUnknownC;
    int mUnknown10;
    int mUnknown14;
    int mUnknown18;
    unsigned char mUnknown1C;
    unsigned char mUnknown1D;
    unsigned char mUnknown1E;
    unsigned char mUnknown1F;
    int mUnknown20;
    int mUnknown24;
    int mUnknown28;
    int mUnknown2C;
    int mUnknown30;
    int mUnknown34[3];
    unsigned char mUnknown40;
    unsigned char mUnknown41;
    unsigned char mUnknown42;
    unsigned char mUnknown43;
    unsigned char mUnknown44;
    unsigned char mUnknown45[3];
};

extern "C" PlayCallState_t *_PlayCall_pState;

#endif
