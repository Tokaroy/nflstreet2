#ifndef GAME_BIGOBJNODE_H
#define GAME_BIGOBJNODE_H

/* Emitter record allocated per "particle" block of BigObjParseSwapEvent and linked
   through mpNext from +128 of its node. */
struct BigObjEmitter_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    float mUnknown12[3];
    float mUnknown24[3];
    float mUnknown36;
    unsigned char mUnknown40;
    char mUnknown41[3];
    BigObjEmitter_t *mpNext;
};

/* Element of the list at +312 of BigObjInst (include/game/BigObjInst.h),
   linked through mpNext and matched by its name. mId is -1 for none; its low
   halfword is the animation key passed to AnimStStartState and the word is
   compared with AnimStGetCurrentState's result. */
struct BigObjNode_t {
    char mName[64];
    int mId;
    unsigned char mUnknown68;
    char mUnknown69[3];
    float mUnknown72;
    float mUnknown76;
    char mUnknown80[8];
    int mUnknown88;
    unsigned short mUnknown92;
    char mUnknown94[2];
    int mUnknown96;
    int mUnknown100;
    int mUnknown104;
    int mUnknown108;
    float mUnknown112;
    int mUnknown116;
    int mUnknown120;
    unsigned char mUnknown124;
    char mUnknown125[3];
    BigObjEmitter_t *mUnknown128;
    BigObjNode_t *mpNext;
};

#endif
