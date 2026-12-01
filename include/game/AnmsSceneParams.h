#ifndef GAME_ANMSSCENEPARAMS_H
#define GAME_ANMSSCENEPARAMS_H

struct PlyrInfo_t;
struct Ball_t;

struct CamCurveSelection_t { unsigned char mUnknown0; unsigned char mUnknown1[3]; union { int mWord; unsigned short mParts[2]; } mUnknown4,mUnknown8; };

/* 236-byte request that GamebreakerSceneRequestLoad, GameEndLoadScene and QuarterEndLoadClip build on
   the stack and pass to AnmsStartScene; AnmsStartScene and AnmsRequestScene copy it
   into the leading fields of a free AnmsCharacter_t. */
struct AnmsSceneParams_t {
    int mUnknown0,mUnknown4;
    int mUnknown8,mUnknownC,mUnknown10;
    PlyrInfo_t *mUnknown14[24];
    Ball_t *mUnknown74[24];
    int mUnknownD4;
    union { int mWord; unsigned short mParts[2]; } mUnknownD8;
    unsigned char mUnknownDC[4];
    CamCurveSelection_t mUnknownE0;
};

extern "C" int AnmsStartScene(AnmsSceneParams_t *pParams, void *pBuffer, int size);

#endif
