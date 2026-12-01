#ifndef GAME_PRESNAPSTATE_H
#define GAME_PRESNAPSTATE_H

/* Read by PreSnapHandleStick through a pointer to +12 of PreSnapSlot_t. */
struct Stick_800BD608 {
    float mX;
    float mY;
    unsigned char mUnknown8;
    unsigned char mUnknown9;
    unsigned char mUnknownA;
    unsigned char mUnknownB;
};

/* One of the two 32-byte records at the start of PreSnapState_t. */
struct PreSnapSlot_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    union {
        struct {
            float mUnknownC;
            float mUnknown10;
            unsigned char mUnknown14;
            unsigned char mUnknown15[3];
        };
        Stick_800BD608 mStick;
    };
    unsigned char mUnknown18;
    unsigned char mUnknown19;
    unsigned char mUnknown1A[2];
    unsigned char mUnknown1C;
    unsigned char mUnknown1D[3];
};

/* Allocated through SyncStateRegister under the id 'prep' (0x800BFAD0). */
struct PreSnapState_t {
    PreSnapSlot_t mSlots[2];
    int mUnknown40;
    int mUnknown44;
    void *mUnknown48[20];
    int mUnknown98;
    int mUnknown9C;
    int mUnknownA0;
    short mUnknownA4;
    short mUnknownA6;
    unsigned char mUnknownA8;
    signed char mUnknownA9;
    signed char mUnknownAA;
    unsigned char mUnknownAB;
    unsigned int mUnknownAC;
    int mUnknownB0;
    int mUnknownB4;
    int mUnknownB8;
    int mUnknownBC;
    int mUnknownC0;
    unsigned char mUnknownC4;
    unsigned char mUnknownC5;
    unsigned char mUnknownC6;
    unsigned char mUnknownC7;
};

/* .sdata word that holds the allocated block. */
extern "C" PreSnapState_t *_PreSnap_pState;
extern "C" void PreSnapExitLookMode(int a, int index);

#endif
