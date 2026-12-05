#ifndef GAME_PLYROBJ_H
#define GAME_PLYROBJ_H

#include "game/FMCAPPORT.h"
#include "game/ParticleTrail.h"
#include "game/Point2.h"
#include "game/Vec3.h"
#include "game/LightTracker.h"
#include "game/AnimPose.h"

struct PlyrNameTag_t;

/* Bone table referenced at +100 of the player object: a bone count at +6
   and three base values per bone from +1040. */
struct AnimSkeleton_t {
    char mUnknown0[6];
    unsigned short mUnknown6;
    char mUnknown8[1032];
    unsigned short mUnknown1040[1][3];
};

/* Element of the two-entry array at +116, passed to PlyrHandInitPose,
   PlyrHandUpdateBlend and PlyrHandGetBlend. */
struct PlyrPosePart_t {
    unsigned char mUnknown0;
    char mUnknown1[3];
    unsigned char mUnknown4;
    unsigned char mUnknown5;
    unsigned char mUnknown6;
    char mUnknown7[1];
    short mUnknown8;
    char mUnknown10[2];
    AnimPose_t mUnknown12;
    AnimSkeleton_t *mUnknown68;
};

/* Block at +280, passed to PlyrSwing9Init. */
struct PlyrSwing9_t {
    char mUnknown0[1];
    unsigned char mUnknown1;
    unsigned char mUnknown2;
    char mUnknown3[1];
    float mUnknown4[3];
    float mUnknown16[3];
    int mUnknown28[3];
    int mUnknown40[9][3];
    int mUnknown148[9][3];
    AnimPose_t mUnknown256;
    AnimSkeleton_t *mUnknown312;
};

/* Block at +596, passed to PlyrSwing5Init. */
struct PlyrSwing5_t {
    char mUnknown0[1];
    unsigned char mUnknown1;
    unsigned char mUnknown2;
    char mUnknown3[1];
    float mUnknown4[3];
    float mUnknown16[3];
    int mUnknown28[3];
    int mUnknown40[5][3];
    int mUnknown100[5][3];
    AnimPose_t mUnknown160;
    AnimSkeleton_t *mUnknown216;
};

/* Weight and two halfwords copied by PlyrPoseSetBlend from each of the first two
   entries of its blend argument. */
struct Weight_80042530 {
    float mUnknown0;
    unsigned short mUnknown4;
    unsigned short mUnknown6;
};

/* 0x34-byte record copied by TMModelClone; the static at 0x80365D54 in
   src/game/PlyrRender.cpp has the same layout. */
struct PlyrRenderModel_t {
    int mUnknown0;
    char mUnknown4[24];
    int mUnknown28;
    char mUnknown32[20];
};

/* One of the two 0x44-byte blocks at +0x400, selected by LOD. */
struct PlyrRenderLodModel_t {
    char mUnknown0[16];
    PlyrRenderModel_t mUnknown16;
};

struct PlyrRenderSlot_t;

/* Joint list of a model: four bytes per joint, the first a joint kind. The list is a variable-length
   array at the start of the table (indexing it as an array member keeps base-first indexed loads). */
struct JointTable_801A209C {
    unsigned char mUnknown0[1][4];
};
struct Joints_801A209C {
    JointTable_801A209C *mpUnknown0;
    unsigned int mUnknown4;
};

struct Model_801A209C {
    char mUnknown0[12];
    Joints_801A209C *mpUnknown12;
};

/* Parameter block at +0x14 of each part, set through ModelSwapSetState. */
struct Params_80233CBC {
    char mUnknown0[8];
    unsigned char mUnknown8[212];
};

/* One of the twelve 0xF0-byte model parts at +0x48C. */
struct PlyrModelPacket_t {
    char mUnknown0[12];
    Model_801A209C *mpUnknown12;
    char mUnknown16[4];
    Params_80233CBC mUnknown20;
};

/* Matrix palette set up by ModelClusterInit: one 3x4 float matrix per joint. */
struct JointMtx_8003DEC4 {
    float mUnknown0[12];
};
struct PlyrClusterObj_t {
    JointMtx_8003DEC4 *mpUnknown0;
    int mUnknown4;
    int mUnknown8;
};

/* 0x28-byte level-of-detail record at +0x1078, set up by ModelLodAddInstance. */
struct PlyrModelLodInst_t {
    unsigned int mUnknown0;
    char mUnknown4[8];
    float mUnknown12;
    float mUnknown16;
    unsigned int mUnknown20;
    int mUnknown24;
    void *mpUnknown28;
    float (*mpUnknown32)[4][4];
    int mUnknown36;
};

/* Clipped shadow polygon: up to seven points and texture coordinates. */
struct PlyrShadowClip_t {
    Vec3_t mPoints[7];
    Point2_t mPairs[7];
    unsigned char mCount;
    unsigned char mUnknown141[3];
};

/* 0x2A4-byte shadow projection at +0x10A0: a colour, a quad, and up to
   mUnknown672 clipped polygons, drawn when mUnknown673 is set. */
struct PlyrShadow_t {
    float mColor[4];
    Vec3_t mPoints[4];
    Point2_t mPairs[4];
    PlyrShadowClip_t mRecords[4];
    unsigned char mUnknown672;
    unsigned char mUnknown673;
};

/* Object returned by PlyrObjsGet (0x19F0 bytes, the size PlayerObjAddObjType passes
   to ObjNewType_). */
struct PlyrObj_t {
    char mUnknown0[4];
    float mUnknown4[3];
    char mUnknown16[4];
    int mUnknown20;
    float mUnknown24;
    float mUnknown28;
    int mUnknown32;
    int mUnknown36;
    char mUnknown40[4];
    AnimPose_t mUnknown44;
    AnimSkeleton_t *mUnknown100;
    AnimSkeleton_t *mUnknown104;
    AnimSkeleton_t *mUnknown108;
    float (*mUnknown112)[4][4];
    PlyrPosePart_t mUnknown116[2];
    unsigned char mUnknown260;
    char mUnknown261[3];
    Weight_80042530 mUnknown264[2];
    PlyrSwing9_t mUnknown280;
    PlyrSwing5_t mUnknown596;
    int mUnknown816;
    float *mUnknown820;
    char mUnknown824[4];
    short mUnknown828;
    short mUnknown830;
    char mUnknown832[76];
    float mUnknown908[4][4];
    int mUnknown972;
    unsigned int mUnknown976;
    char mUnknown980[4];
    int mUnknown984;
    PlyrNameTag_t *mUnknown988;
    union {
        char mBytes992[3192];
        struct {
        int mUnknown992;
        int mUnknown996;
        int mUnknown1000;
        int mUnknown1004;
        int mUnknown1008;
        int mUnknown1012;
        int mUnknown1016;
        int mUnknown1020;
        PlyrRenderLodModel_t mUnknown1024[2];
        PlyrRenderSlot_t *mUnknown1160;
        PlyrModelPacket_t mUnknown1164[12];
        char mUnknown4044[16];
        ModelTexSlot_t *mUnknown4060;
        PlyrClusterObj_t mUnknown4064[6];
        PlyrClusterObj_t mUnknown4136[2];
        char mUnknown4160[24];
        };
    };
    char mUnknown4184[32];
    PlyrModelLodInst_t mUnknown4216;
    PlyrShadow_t mUnknown4256;
    char mUnknown4932[24];
    int mUnknown4956;
    LightTracker_t mUnknown4960;
    unsigned char mUnknown4968;
    unsigned char mUnknown4969;
    unsigned char mUnknown4970;
    unsigned char mUnknown4971;
    unsigned char mUnknown4972;
    char mUnknown4973[3];
    FMCAPPORTValues mUnknown4976;
    ParticleTrailSet_t mUnknown5188;
};

extern "C" {
PlyrObj_t *PlyrObjsGet(int index);
/* The callers zero-extend the index to 8 bits (clrlwi r4,r31,24 at
   0x800A926C). */
PlyrObj_t *PlyrObjsGetBySide(int side, unsigned char index);
void ParticleTrailStartAfterimage(PlyrObj_t *pObject);
/* Callback registered by PlayerObjAddObjType through ObjSetListObjFunc; its second
   argument is not read. */
int PlayerObjDraw(PlyrObj_t *pObject, int unused);
}

#endif
