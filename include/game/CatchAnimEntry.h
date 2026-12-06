#ifndef GAME_CATCHANIMENTRY_H
#define GAME_CATCHANIMENTRY_H

#include "game/PlyrInfo.h"
#include "game/AnimStStateData.h"
#include "game/GamePhase.h"

/* 60-byte records that CatchAnimBuildMirrorTable copies into the buffer at +3048 of
   CatchAnimStateList_t. */
struct CatchAnimEntry_t {
    unsigned char mUnknown0[4];
    unsigned char mUnknown4;
    unsigned char mUnknown5;
    unsigned char mUnknown6[2];
    Vec3_t mUnknown8;
    Vec3_t mUnknown14;
    float mUnknown20;
    unsigned short mUnknown24;
    unsigned char mUnknown26[2];
    int mUnknown28;
    int mUnknown2C;
    int mUnknown30;
    int mUnknown34;
    int mUnknown38;
};

/* 8-byte entries from +8 of CatchAnimStateList_t. */
struct CatchAnimSlot_t {
    unsigned short mUnknown0;
    unsigned short mUnknown2;
    CatchAnimEntry_t *mpUnknown4;
};

/* 3080-byte records of the .bss array at 0x8030C2B8. */
struct CatchAnimStateList_t {
    int mUnknown0;
    unsigned short mUnknown4;
    unsigned char mUnknown6[2];
    CatchAnimSlot_t mUnknown8[380];
    CatchAnimEntry_t *mpUnknownBE8;
    unsigned short mUnknownBEC[7];
    unsigned short mUnknownBFA[7];
};

/* Block at player +336 passed to CatchFindAnim, CatchFindLeadInAnim and CatchAnimSearch.
   Only the accessed fields are declared. */
struct CatchSearchBlock_t {
    int mUnknown0;
    float mUnknown4;
    int mUnknown8;
    int mUnknown12;
    float mUnknown16;
};

/* 60-byte payload AnimStGetStateData returns for the state CatchAnimStateUpdate runs; phase
   0 initialises it from the template at +4 of CatchSysState_t. */
struct CatchAnimStateData_t {
    int mUnknown0;
    float mUnknown4;
    float mUnknown8;
    float mUnknownC;
    float mUnknown10;
    int mUnknown14;
    float mUnknown18;
    float mUnknown1C;
    int mUnknown20;
    AnimMomentum_t mUnknown24;
};

/* The 64-byte block CatchSysInit allocates under the id 'ctch'. */
struct CatchSysState_t {
    int mUnknown0;
    CatchAnimStateData_t mUnknown4;
};

/* 12-byte block allocated by CatchUpInit under the id 'ctup'. */
struct CatchUpState_t {
    float mUnknown0[2];
    unsigned char mUnknown8;
};

/* 16-byte callback records copied into CelebrationBlockData_t by CelebrationBlocksSetEntry. */
struct CelebrationBlockFns_t {
    int (*mpCallback0)(int value, int *pData);
    int (*mpCallback4)(int *pData);
    void (*mpCallback8)(int *pData);
    float (*mpCallbackC)(int *pData);
};

/* The 300 bytes at +4 of CelebrationBlock_t that CelebrationBlockLoad copies and
   CelebrationBlockCompare checks. */
struct CelebrationBlockData_t {
    int mUnknown0;
    CelebrationBlockFns_t mEntries[2];
    unsigned int mUnknown24;
    int mUnknown28[63];
    unsigned char mUnknown124[3];
    unsigned char mUnknown127;
    int mUnknown128;
};

/* 304-byte blocks allocated by CelebrationBlocksInit under the id 'celb'. */
struct CelebrationBlock_t {
    void *mpUnknown0;
    CelebrationBlockData_t mUnknown4;
};

/* 24-byte entries at +44 of PlyrTrack_t. */
struct PlyrTrackEntry_t {
    void (*mpCallback0)(PlyrInfo_t *p, Vec3_t *pVec, void *pData);
    Vec3_t mUnknown4;
    unsigned char mUnknown10[8];
};

/* The 8 bytes at +16 of PlyrTrackEntry_t that PlyrTrackStartHand returns for the
   PlyrReachTrackWrist callback. */
struct PlyrReachWristData_t {
    unsigned int mUnknown0;
    unsigned char mUnknown4;
};

/* Record passed to PlyrTrackStart, PlyrTrackCheckHeadLimit and PlyrTrackUpdate. Only the
   accessed fields are declared; the size is unknown. */
struct PlyrTrack_t {
    int mUnknown0;
    unsigned short mUnknown4;
    unsigned short mUnknown6;
    unsigned int mUnknown8;
    short mUnknownC;
    short mUnknownE;
    Vec3_t mUnknown10;
    int mUnknown1C[3];
    AnimPose_t *mpPose;
    PlyrTrackEntry_t mEntries[2];
};

/* One of the six timers of GameClockState_t: running flag +0, reload +4, count +8, start
   value +0xC, ticks left +0x10, pause flags +0x14. */
struct GameClockTimer_t {
    int mUnknown0;
    unsigned int mUnknown4;
    unsigned int mUnknown8;
    int mUnknownC;
    unsigned int mUnknown10;
    int mUnknown14;
};

/* Allocated through SyncStateRegister under the id 'clck' (GameClockInit). */
struct GameClockState_t {
    int mUnknown0;
    GameClockTimer_t mEntries[6];
    int mUnknown94;
    int mUnknown98;
};

/* One of the 24 four-float boxes DefCoverBuildZones lays out at +0x18 of
   DefCoverData_t. */
struct DefCoverZone_t {
    float mUnknown0;
    float mUnknown4;
    float mUnknown8;
    float mUnknownC;
};

/* Object whose address AssignPlayInfoGetDefCoverData returns. Only the accessed bytes are
   declared; the size is not established. */
struct DefCoverData_t {
    int mUnknown0;
    int mUnknown4[2];
    int mUnknownC;
    unsigned char mUnknown10;
    unsigned char mUnknown11;
    unsigned char mUnknown12[2];
    unsigned short mUnknown14;
    unsigned char mUnknown16[2];
    DefCoverZone_t mUnknown18[24];
    unsigned char mUnknown198;
    unsigned char mUnknown199[3];
    unsigned char mUnknown19C[3];
    unsigned char mUnknown19F[3];
    unsigned char mUnknown1A2;
    unsigned char mUnknown1A3;
    unsigned char mUnknown1A4;
    unsigned char mUnknown1A5[3];
    unsigned char mUnknown1A8;
    unsigned char mUnknown1A9;
    unsigned char mUnknown1AA[2];
    float mUnknown1AC[3];
    unsigned char mUnknown1B8[3];
    unsigned char mUnknown1BB[3];
    unsigned char mUnknown1BE[3];
    unsigned char mUnknown1C1[3];
    unsigned char mUnknown1C4;
    unsigned char mUnknown1C5;
};

#endif
