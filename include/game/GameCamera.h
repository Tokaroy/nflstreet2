#ifndef GAME_GAME_CAMERA_H
#define GAME_GAME_CAMERA_H

#include "game/CamHdr.h"
#include "game/ReplayShotList.h"

struct GameCamera_t {
    CamHdr_t mHeader;
    void *mUnknown28;
    float mUnknown2C;
    float mUnknown30;
    float mUnknown34;
    int mUnknown38;
    char mPad3C[0x20];
    float mUnknown5C;
    float mUnknown60;
    float mUnknown64;
    float mUnknown68;
    float mUnknown6C;
    float mUnknown70;
    /* +0x5C..+0x88 as the kind 0 and 4 cameras use them (CamFreeFloatAdd and
       _CamMainBaseInit store floats to +0x5C..+0x70 and words to +0x74..+0x88);
       kind 1 lays this area out differently (GameCameraKind1_t). */
    int mUnknown74;
    int mUnknown78;
    int mUnknown7C;
    int mUnknown80;
    int mUnknown84;
    int mUnknown88;
    int mUnknown8C;
    int mUnknown90;
    int mUnknown94;
    /* Base camera kind: 0 and 4 use the type-0 layout below, 1 the type-1
       layout. */
    unsigned int mUnknown98;
    int mUnknown9C;
    int mUnknownA0;
    int mUnknownA4;
    int mUnknownA8;
    int mUnknownAC;
    int mUnknownB0;
    int mUnknownB4;
    Vec3_t mUnknownB8;
    float mUnknownC4;
    float mUnknownC8;
    float mUnknownCC;
    int mUnknownD0;
    int mUnknownD4;
    int mUnknownD8;
    /* Mode message callback; CamMainMsg passes the message and its
       argument. */
    void (*mUnknownDC)(GameCamera_t *pCamera, int msg, int arg);
    float mUnknownE0;
    unsigned char mUnknownE4;
    unsigned char mUnknownE5;
    char mPadE6[2];
    float mUnknownE8;
    float mUnknownEC;
    float mUnknownF0;
    float mUnknownF4;
    /* Mode state; the replay-target mode (10/11) reads it through the
       named fields. */
    union {
        char mPadF8[0x30];
        struct {
            float mUnknownF8;
            float mUnknownFC;
            int mUnknown100;
            unsigned char mUnknown104[4];
            int mUnknown108;
            int mUnknown10C;
        };
    };
    /* Script records of the replay camera (type 3). */
    ReplayShotList_t mUnknown128;
    char mPad6B0[0x8AC];
    int mUnknownF5C;
};

/* The leading part as CamMainStop resets it and CamFocusAdd sets it up
   for kind 1 (type descriptor 0x802F4884, 0x94 bytes): floats at
   +0x64..+0x80 and words at +0x84..+0x90. */
struct GameCameraKind1_t {
    char mPad00[0x4C];
    Vec3_t mUnknown4C;
    float mUnknown58;
    int mUnknown5C;
    int mUnknown60;
    float mUnknown64;
    float mUnknown68;
    float mUnknown6C;
    float mUnknown70;
    float mUnknown74;
    float mUnknown78;
    float mUnknown7C;
    float mUnknown80;
    int mUnknown84;
    int mUnknown88;
    int mUnknown8C;
    int mUnknown90;
};

/* Argument of CamCreate when it creates a camera; CamMainInitDesc clears it. */
struct CameraDesc_t {
    int mUnknown00;
    int mUnknown04;
    int mUnknown08;
    int mUnknown0C;
};

#endif
