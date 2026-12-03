#ifndef GAME_PLYRCONTACTCOMMAND_H
#define GAME_PLYRCONTACTCOMMAND_H

#include "game/PlyrInfo.h"
#include "game/ScrmPlayResult.h"

struct AnimFileStateAnimList_t;

struct PlyrContactAnchor_t {
    int mAngle;
    FieldPoint_t mPoint;
    unsigned char mUnknown12;
    char mUnknown13[3];
};

/* Command filled by PlyrContactCommandInit and passed to PlyrAnimPickWallAnim. */
struct PlyrContactCommand_t {
    union {
        struct {
            char mUnknown0[62];
            unsigned char mUnknown62;
            char mUnknown63[1];
        };
        struct {
            Vec3_t mVector0;
            Vec3_t mUnknown12;
            float mUnknown24;
            union {
                struct {
                    int mUnknown28;
                    FieldPoint_t mUnknown32;
                    unsigned char mUnknown40;
                    char mUnknown41[3];
                    int mUnknown44;
                    FieldPoint_t mUnknown48;
                    unsigned char mUnknown56;
                    char mUnknown57[3];
                };
                struct { PlyrContactAnchor_t mAnchor28; PlyrContactAnchor_t mAnchor44; };
            };
            unsigned short mUnknown60;
            unsigned char mUnknown62Value;
            unsigned char mUnknown63Value;
        };
    };
};

/* Parameter lists follow register use at the call sites only. */
extern "C" {
void PlyrAnimStartStateWithArgs(PlyrInfo_t *p, int a, int index, int value, int flag);
int PlyrAnimPickWallAnim(PlyrInfo_t *p, PlyrContactCommand_t *pCommand, int *pValue, int *pB);
void PlyrContactCommandSetAnchor(PlyrContactCommand_t *pCommand, AnimFileStateAnimList_t *pTable, int index);
void PlyrContactCommandInit(PlyrContactCommand_t *pCommand, PlyrInfo_t *p, PlyrInfo_t *pOther, void *pData, int a, int b, int flag);
}

#endif
