#ifndef ENGINE_SNDSTRM_H
#define ENGINE_SNDSTRM_H

/* Declarations shared by the sound stream files of 0x8026D200-0x80270D6C: the stream
   channel and request records and the stream, voice and system calls they make. */

#include "engine/slinklst.h"
#include "engine/sndgs.h"
#include "engine/sndvoice.h"
#include "engine/sndsample.h"

/* One queued stream request: linked on its channel's request list. */
typedef struct SndStreamRequest_t {
    SndLinkNode_t mLink;
    int mData;
    // FAKEMATCH: mId and mHold are volatile for the target's reloads after the stores in SNDSTRMI_queue and SNDSTRMI_isheld
    volatile int mId;
    unsigned int mDataRate;
    volatile unsigned int unk_0x14;
    volatile unsigned int unk_0x18;
    volatile unsigned int unk_0x1C;
    volatile int mHold;
    unsigned char mActive;
    unsigned char unk_0x25[3];
} SndStreamRequest_t;

/* The azimuth and volume state of one speaker slot of a stream channel. */
typedef struct SndStreamSpeaker_t {
    float mAzimuth;
    unsigned char mAzimuthOn;
    unsigned char mIndex;
    unsigned char unk_0x6[2];
    float mVolume;
    SndStreamFader_t mFader;
    float mTarget;
    float mStep;
} SndStreamSpeaker_t;

/* An effect send of a stream channel: set on the channel's voice when its word +0x10 is set. */
typedef struct SndStreamTapSend_t {
    unsigned char unk_0x0[0x10];
    int m10;
    unsigned char unk_0x14[4];
} SndStreamTapSend_t;

/* One stream channel, found through the channel table by its index. */
typedef struct SndStreamChannel_t {
    void *mpTap;
    // FAKEMATCH: mVoice, mNextId and mSharedTap are volatile for the target's reloads and access order in SNDSTRMI_startstream, SNDSTRMI_queue and SNDSTRM_purge
    volatile int mVoice;
    int mBuffer;
    volatile int mNextId;
    unsigned char mState;
    volatile signed char mSharedTap;
    unsigned char mPanned;
    unsigned char unk_0x13;
    SndSampleFormat_t mFormat;
    SndSampleFormat_t mQueueFormat;
    SndSampleAttr_t mAttr;
    SndSampleAttr_t mQueueAttr;
    unsigned char unk_0xEC[4];
    unsigned char mDryLevel;
    unsigned char unk_0xF1[7];
    short mPitchMult;
    short mTimeMult;
    unsigned char unk_0xFC[4];
    short mLowPass;
    short mHighPass;
    float *mpFxLevels;
    SndStreamTapSend_t mSends[1];
    SndLinkList_t mRequests;
    SndLinkList_t mFreeRequests;
    SndStreamRequest_t *mpCurrent;
    SndStreamSpeaker_t mSpeakers[6];
} SndStreamChannel_t;

/* Filled by SNDSTRM_requeststatus. */
typedef struct SndStreamRequestStatus_t {
    int mState;
    int unk_0x4;
    int unk_0x8;
    int unk_0xC;
} SndStreamRequestStatus_t;

/* Filled by SNDSTRM_status. */
typedef struct SndStreamStatus_t {
    int mRequests;
    int mFirstId;
    int mBuffered;
} SndStreamStatus_t;

#ifdef __cplusplus
namespace Snd {
extern int gMaxFxBuses;
extern float gMasterVol;
}

extern "C" {
#endif

extern const signed char SNDSTRMIspeakerchannel[6][6];

int SNDSTRM_setvol(int stream, int speaker, float vol);
int SNDSTRM_autovol(int stream, int time, int vol);

int SNDSTRMI_create(void *opts, int numRequests, int numPackets, void *memory, int size, int tap, int shared);

void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
int SNDCTRL_drylevel(int voice, int level);
int SNDpitchmult(int voice, int mult);
int SNDCTRL_timemult(int handle, int mult);
int SNDPLATFORM_stop(int index);
void SndHalSetVol(int index);
int SNDPLATFORM_setfxlevel(int index, int slot);
int SNDCTRL_highpass(int voice, int value);
int SNDPKTPLAY_overhead(int count);
int SNDCTRL_lowpass(int voice, int value);
int SNDPKTPLAY_framesoutstanding(int index);
void STREAM_setgreedylevel(void *tap, int level);
int STREAM_gettable(void *tap);
int STREAM_overhead(int numRequests, int numFilters, int numTaps);

#ifdef __cplusplus
}
#endif

SndStreamRequest_t *SNDSTRMI_getrequestptr(int id);
SndStreamChannel_t *SNDSTRMI_getstreamptr(int index);
int SNDSTRMI_queue(int stream, int hold, char *name, int offset, int type);

#endif
