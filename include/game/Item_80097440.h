#ifndef GAME_ITEM_80097440_H
#define GAME_ITEM_80097440_H

#include "game/PlyrInfo.h"
#include "game/AnimStStateData.h"
#include "game/GamePhase.h"

/* 60-byte records that CatchAnimBuildMirrorTable copies into the buffer at +3048 of
   Record_80097518. */
struct Item_80097440 {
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

/* 8-byte entries from +8 of Record_80097518. */
struct Slot_80097440 {
    unsigned short mUnknown0;
    unsigned short mUnknown2;
    Item_80097440 *mpUnknown4;
};

/* 3080-byte records of the .bss array at 0x8030C2B8. */
struct Record_80097518 {
    int mUnknown0;
    unsigned short mUnknown4;
    unsigned char mUnknown6[2];
    Slot_80097440 mUnknown8[380];
    Item_80097440 *mpUnknownBE8;
    unsigned short mUnknownBEC[7];
    unsigned short mUnknownBFA[7];
};

/* Block at player +336 passed to CatchFindAnim, CatchFindLeadInAnim and CatchAnimSearch.
   Only the accessed fields are declared. */
struct Block_800997F4 {
    int mUnknown0;
    float mUnknown4;
    int mUnknown8;
    int mUnknown12;
    float mUnknown16;
};

/* 60-byte payload AnimStGetStateData returns for the state CatchAnimStateUpdate runs; phase
   0 initialises it from the template at +4 of Block_80099630. */
struct Block_8009A344 {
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
struct Block_80099630 {
    int mUnknown0;
    Block_8009A344 mUnknown4;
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
struct Entry_8009C684 {
    void (*mpCallback0)(PlyrInfo_t *p, Vec3_t *pVec, void *pData);
    Vec3_t mUnknown4;
    unsigned char mUnknown10[8];
};

/* The 8 bytes at +16 of Entry_8009C684 that PlyrTrackStartHand returns for the
   PlyrReachTrackWrist callback. */
struct Data_80096E74 {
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
    Entry_8009C684 mEntries[2];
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
   State_8011F4EC. */
struct Box_8009E674 {
    float mUnknown0;
    float mUnknown4;
    float mUnknown8;
    float mUnknownC;
};

typedef Box_8009E674 Entry_8011F4EC;

/* Object whose address AssignPlayInfoGetDefCoverData returns. Only the accessed bytes are
   declared; the size is not established. */
struct State_8011F4EC {
    int mUnknown0;
    int mUnknown4[2];
    int mUnknownC;
    unsigned char mUnknown10;
    unsigned char mUnknown11;
    unsigned char mUnknown12[2];
    unsigned short mUnknown14;
    unsigned char mUnknown16[2];
    Box_8009E674 mUnknown18[24];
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
