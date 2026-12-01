#ifndef GAME_STEPSEQ_H
#define GAME_STEPSEQ_H

#include "game/ScrmPlayResult.h"

struct PlayResultStepArgs_t {
    ScrmPlayResult_t *mpFirst;
    ScrmPlayResult_t *mpSecond;
};

/* One of the eight 32-byte steps of StepSeq_t. */
struct StepSeqStep_t {
    int (*mpCallback0)(void *p);
    int (*mpCallback4)(void *p);
    void (*mpCallback8)(void *p);
    float mUnknownC;
    union { unsigned char mUnknown10[16]; PlayResultStepArgs_t mContext; StepSeqStep_t *mpUnknown10; };
};

/* 260-byte block cleared by StepSeqClear. */
struct StepSeq_t {
    StepSeqStep_t mSteps[8];
    unsigned char mUnknown100;
    unsigned char mUnknown101;
    unsigned char mUnknown102[2];
};

#endif
