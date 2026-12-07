/* Sound filter (sfecho.c): the echo (a ring buffer of delayed samples fed back with a gain, plus a tiny
   1e-20 bias against denormals), its restore (frees the buffer), create and modify (feedback from the
   first parameter in 1/127 steps, buffer length from the delay and rate). No code of this build uses it:
   SN's linker discarded all four functions and only their constants remain (.rodata
   0x802C21A0-0x802C21B8). The bodies follow NFL Street's GameCube build, which keeps them (0x8022E7CC,
   0x8022E990, 0x8022E9D4, 0x8022EA18; Medal of Honor: European Assault lists the same four with the same
   sizes in sfecho.c). The allocation and delay-length helpers it calls (0x80222CF4, 0x80230B58) have no
   copy in this build; their names here are descriptive. */

#include "engine/sndsys.h"

extern "C" {

typedef struct ECHOSTATE {
    SndFilterNode_t mNode;
    float *mBuffer;
    void *mAlloc;
    int mPos;
    int mLength;
    float mFeedback;
    float mMix;
} ECHOSTATE;

void *SNDMEMI_alloc(int size);
int SNDI_delaysamples(int delay, int rate);

int SFILTER_echo(SndFilterNode_t *node, int count, float *a, float *b, int flag)
{
    ECHOSTATE *s = (ECHOSTATE *)node;
    int n;
    int left;
    float *in;
    float *out;
    float *end;
    float *buf;
    float t0, t1, t2, t3;

    if (node->m8 != 0) {
        n = node->m8->m0(node->m8, count, b, a, node->m1A);
        if (n <= 0) {
            return n;
        }
    }
    in = a;
    out = b;
    for (left = count; left > 0; left -= n) {
        if (s->mPos >= s->mLength) {
            s->mPos = 0;
        }
        n = s->mLength - s->mPos;
        if (n > left) {
            n = left;
        }
        buf = s->mBuffer + s->mPos;
        for (end = out + n; out < end; out += 4, in += 4, buf += 4) {
            t0 = buf[0] * s->mFeedback + in[0] + 1e-20f;
            t1 = buf[1] * s->mFeedback + in[1] + 1e-20f;
            t2 = buf[2] * s->mFeedback + in[2] + 1e-20f;
            t3 = buf[3] * s->mFeedback + in[3] + 1e-20f;
            out[0] = t0 * s->mMix + buf[0];
            out[1] = t1 * s->mMix + buf[1];
            out[2] = t2 * s->mMix + buf[2];
            out[3] = t3 * s->mMix + buf[3];
            buf[0] = t0;
            buf[1] = t1;
            buf[2] = t2;
            buf[3] = t3;
        }
        s->mPos += n;
    }
    return count;
}

void SFILTER_echorestore(SndFilterNode_t *node)
{
    ECHOSTATE *s = (ECHOSTATE *)node;

    if (s->mAlloc != 0) {
        SNDMEMI_free(s->mAlloc);
        s->mBuffer = 0;
        s->mAlloc = 0;
    }
}

int SFILTER_createECHO(ECHOSTATE *s)
{
    s->mBuffer = 0;
    s->mNode.m4 = SFILTER_echorestore;
    s->mNode.m0 = SFILTER_echo;
    s->mNode.m8 = 0;
    s->mNode.mC = 0;
    s->mNode.m10 = 0;
    s->mNode.m14 = 0;
    s->mNode.m1B = 0;
    s->mAlloc = 0;
    return 0;
}

void SFILTER_modifyECHO(ECHOSTATE *s, int *params)
{
    int rate = params[2] >> 8;
    int feedback = params[0] >> 1;
    int delay = params[1] >> 8;
    int size;

    SFILTER_echorestore(&s->mNode);
    s->mFeedback = (float)feedback * (1.0f / 127.0f);
    s->mMix = -s->mFeedback;
    s->mLength = SNDI_delaysamples(delay, rate);
    size = s->mLength << 2;
    s->mAlloc = SNDMEMI_alloc(size + 16);
    s->mBuffer = (float *)(((unsigned int)s->mAlloc + 15) & ~15);
    memset(s->mBuffer, 0, size);
    s->mPos = 0;
}

}
