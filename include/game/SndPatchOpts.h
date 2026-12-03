#ifndef GAME_SNDPATCHOPTS_H
#define GAME_SNDPATCHOPTS_H

/* Sound parameters filled in by SndFillPatchOpts and passed to SndPlayPatch. */
struct SndPatchOpts_t {
    signed char mVolume;
    unsigned char mUnknown1[7];
    unsigned short mPan;
    short mSpan;
    unsigned short mUnknownC;
    char mUnknownE[10];
};

/* Two-word block passed to SndStreamQueueFile. */
struct SndStreamFile_t {
    void *mpUnknown0;
    int mUnknown4;
};

/* Status that SndStreamGetStatus writes for a playing sound. */
struct SndStreamPlayStatus_t {
    int mUnknown0;
    int mUnknown4;
    char mUnknown8[8];
};

extern "C" {
int SndPlayPatch(int a, int b, SndPatchOpts_t *pInfo);
void SndFillPatchOpts(SndPatchOpts_t *pInfo);
int SndStreamQueueFile(int handle, SndStreamFile_t *pPair, int a, int b);
void SndStreamGetStatus(int handle, SndStreamPlayStatus_t *pStatus);
}

#endif
