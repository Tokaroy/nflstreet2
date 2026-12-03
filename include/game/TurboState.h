#ifndef GAME_TURBOSTATE_H
#define GAME_TURBOSTATE_H

/* One of the five 24-byte entries per team of TurboState_t. */
struct TurboSlot_t {
    int mRef;
    unsigned int mUnknown4;
    int mUnknown8;
    unsigned int mUnknownC;
    unsigned char mUnknown10;
    unsigned char mUnknown11;
    unsigned short mUnknown12;
    unsigned int mUnknown14;
};

/* Allocated through SyncStateRegister under the id 'turb' (TurboInit). */
struct TurboState_t {
    int mRefs[3];
    unsigned int mCounts[2];
    TurboSlot_t mEntries[2][5];
    unsigned char mUnknown104;
    unsigned char mUnknown105;
};


extern "C" TurboState_t *TurboGetBlock(void);

#endif
