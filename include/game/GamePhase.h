#ifndef GAME_GAMEPHASE_H
#define GAME_GAMEPHASE_H

#include "game/PlyrInfo.h"
#include "game/AnmsSceneParams.h"

struct Ball_t;

/* Views of the records returned by AnmsGetScript, AnmsGetScene and
   AnimPlaybackGet. Their original identities and the contents of the opaque
   spans remain unknown. */
struct AnmsSeqFirstPlayer_t { unsigned char mUnknown0[0x14]; int mUnknown14; float mUnknown18, mUnknown1C, mUnknown20, mUnknown24; unsigned char mUnknown28[2]; unsigned short mUnknown2A; unsigned char mUnknown2C[4]; float mUnknown30, mUnknown34, mUnknown38, mUnknown3C; };
struct AnmsSeqPlayer_t;

/* One of the mUnknown6 48-byte entries at +32 of an AnmsSeqBank_t;
   AnmsPlaceBallObjects looks for the id 'JMA'. */
struct AnmsActorProp_t {
    int mId;
    unsigned char mUnknown4[44];
};

struct AnmsSeqBank_t {
    union {
        struct { unsigned short mUnknown0, mUnknown2; };
        int mUnknown0Word;
    };
    union {
        struct { unsigned short mUnknown4, mUnknown6; };
        int mUnknown4Word;
    };
    unsigned int mUnknown8;
    unsigned char mUnknownC[12];
    AnmsSeqFirstPlayer_t *mUnknown18;
    AnmsSeqPlayer_t *mpUnknown1C;
    AnmsActorProp_t *mpUnknown20;
};

/* One of the four 912-byte records at +128 of the block AnmsInit
   allocates. */
struct AnmsCharacter_t : AnmsSceneParams_t {
    unsigned char mUnknownEC[0x2A0];
    int mUnknown38C;
};

struct CondTable_t;

/* Data whose word +4 AnmsGetBankScriptCount returns and whose words from +8
   AnmsGetScript indexes; the bound of that array is not established. */
struct AnmsScriptTable_t {
    unsigned char mUnknown0[4];
    int mUnknown4;
    AnmsSeqBank_t *mpUnknown8[1];
};

/* One of the six 20-byte entries at +4 of AnmsState_t. */
struct AnmsBank_t {
    AnmsScriptTable_t *mpUnknown0;
    int mUnknown4;
    int mUnknown8;
    int mUnknownC;
    int mUnknown10;
};

/* The 3664 bytes at +128 of AnmsState_t that AnmsSyncRestore copies and
   AnmsSyncCompare compares. */
struct AnmsSyncData_t {
    AnmsCharacter_t mCharacters[4];
    short mUnknownE40[7];
    unsigned char mUnknownE4E;
    unsigned char mUnknownE4F[1];
};

/* Allocated through SyncStateRegister under the id 'anms' (AnmsInit). */
struct AnmsState_t {
    CondTable_t *mpUnknown0;
    AnmsBank_t mEntries[6];
    void *mpUnknown7C;
    AnmsSyncData_t mUnknown80;
};

/* 16-byte records of the .data tables used by AnmsCelebGetScriptId, AnmsBankGetEntryParam,
   AnmsBankFindEntryParam and AnmsCelebSetEnabled. */
struct AnmsScript_t {
    int mUnknown0;
    int mUnknown4;
    unsigned int mUnknown8;
    unsigned char mUnknownC;
    unsigned char mUnknownD[3];
};

/* 12-byte .data block at 0x802D72BC: AnmsLoad clears the byte at +0
   and the halfword at +2; AnmsIsCastOverride returns the byte. */
struct AnmsCastOverride_t {
    unsigned char mUnknown0;
    unsigned char mUnknown1;
    short mUnknown2;
    unsigned char mUnknown4[8];
};

/* 16-byte records of the two-entry table cleared by AnimSeqDynSlotsReset. */
struct AnimSeqDynSlot_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    int mUnknownC;
};

/* One of the two 48-byte records at +16 of the block AnimPlaybackSysInit
   allocates. */
struct AnimPlayback_t {
    int mUnknown0,mUnknown4; union { int mWord; unsigned short mParts[2]; } mUnknown8; unsigned int mUnknownC;
    int mUnknown10; union { int mWord; unsigned short mParts[2]; } mUnknown14,mUnknown18,mUnknown1C;
    float mUnknown20,mUnknown24;
    unsigned short mUnknown28, mUnknown2A; unsigned int mUnknown2C;
};

/* One of the ten 40-byte entries of the block AnmsSysInit allocates under
   the id 'anmm'. */
struct AnmsQueueEntry_t {
    void *mpUnknown0;
    void *mpUnknown4;
    int mUnknown8;
    int mUnknownC;
    int mUnknown10;
    Vec3_t mUnknown14;
    void (*mpCallback20)(void *p);
    int mUnknown24;
};

/* 24-byte items of the array at _PlyrIK_pLimits. */
struct PlyrIKLimit_t {
    unsigned char mUnknown0[24];
};

/* 64-byte entries; PlyrIKClearEntries clears three of them. */
struct AnimPose_t;

struct PlyrIKEntry_t {
    union {
        int mUnknown0;
        AnimPose_t *mpUnknown0;
    };
    PlyrIKLimit_t *mpUnknown4;
    void *mpUnknown8;
    float mUnknownC;
    float mUnknown10;
    Vec3_t *mpUnknown14;
    Vec3_t mUnknown18;
    Vec3_t mUnknown24;
    int mUnknown30[3];
    unsigned char mUnknown3C;
    unsigned char mUnknown3D;
    unsigned char mUnknown3E[2];
};

/* 8-byte records from +12 of GameEndScene_t. */
struct GameEndSlot_t {
    int mUnknown0;
    unsigned char mUnknown4;
    unsigned char mUnknown5[3];
};

typedef void (*Callback_800AAE20)(GameEndSlot_t *pEntries, int index);

/* The .data table whose address GameEndSetupStoryScene stores at +0 of
   GameEndState_t: three callbacks, then the records. */
struct GameEndScene_t {
    Callback_800AAE20 mpCallback0;
    Callback_800AAE20 mpCallback4;
    Callback_800AAE20 mpCallback8;
    GameEndSlot_t mEntries[15];
    float mUnknown84;
};

/* 24-byte block allocated under the id 'gend' at 0x800AACFC. */
struct GameEndState_t {
    GameEndScene_t *mpUnknown0;
    int mUnknown4;
    int mUnknown8;
    int mUnknownC;
    unsigned int mUnknown10;
    unsigned char mUnknown14;
    unsigned char mUnknown15;
    signed char mUnknown16;
    unsigned char mUnknown17;
};

extern "C" {
AnmsSeqBank_t *AnmsGetScript(int,int);
AnmsCharacter_t *AnmsGetScene(unsigned int);
AnimPlayback_t *AnimPlaybackGet(unsigned int);
AnmsSeqBank_t *AnimPlaybackGetScript(unsigned int,int);
}

/* Partial view of the object whose word +40 PlyrContactGetDodgeChance decodes as a
   player reference. The size is unknown. */
struct PlyrContactDodgeInfo_t {
    unsigned char mUnknown0;
    unsigned char mUnknown1[31];
    float mUnknown32;
    unsigned char mUnknown36[4];
    int mUnknown40;
    unsigned char mUnknown44[9];
    unsigned char mUnknown53;
    unsigned char mUnknown54;
    unsigned char mUnknown55;
};

/* Header that PlyrIKEntry_t +8 points to; byte +8 is the number of
   records the solver wrote, which PlyrIKCopyJoints and PlyrIKBlendJoints copy. */
struct PlyrIKChain_t {
    void *mpUnknown0;
    unsigned char mType;
    unsigned char mUnknown5;
    unsigned char mUnknown6;
    unsigned char mUnknown7;
    unsigned char mUnknown8;
};

/* 8-byte source records read by PlyrIKCopyJoints; +6 indexes the destination. */
struct PlyrIKJointSource_t {
    short mUnknown0;
    short mUnknown2;
    short mUnknown4;
    unsigned short mUnknown6;
};

/* One of the 12-byte entries of the array at +0 of PlyrCtrlState_t. */
struct PlyrCtrlEntry_t {
    unsigned char mUnknown0;
    unsigned char mUnknown1;
    unsigned char mUnknown2[2];
    int mUnknown4;
    unsigned char mUnknown8;
    unsigned char mUnknown9[3];
};

/* Allocated through SyncStateRegister under the id 'pctl' (PlyrCtrlInit). */
struct PlyrCtrlState_t {
    PlyrCtrlEntry_t *mpEntries;
    unsigned char mCount;
    unsigned char mUnknown5;
    unsigned char mUnknown6[2];
    unsigned char mUnknown8[10];
    unsigned char mUnknown12[10];
};

/* Stack block whose address DefReactTryStart passes as the fourth argument of the
   callbacks of the .data table 0x802D7E20; the word at +16 is the level
   DefReactParamsBoost switches on. */
struct DefReactParams_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    int mUnknownC;
    unsigned int mUnknown10;
};

/* 8.24 fixed-point multiply used by the head/body turn easing. */
static inline int FixedMul(int a, int b)
{
    return (int)(((long long)a * b) >> 24);
}

/* Maps value in [0, range] linearly onto [from, to]. */
static inline int Interpolate(int value, int range, int from, int to)
{
    return from + value * (to - from) / range;
}

#endif
