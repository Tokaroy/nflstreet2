/* Sound filter (sfreson.c): the two-pole resonator (centre frequency, bandwidth and gain from the
   parameters, coefficients r = 1 - pi * bw / rate and 2r cos(2 pi f / rate) / (1 + r^2)), its sample
   loop, create and modify. No code of this build uses it: SN's linker discarded all four functions and
   only their constants remain (.rodata 0x802C2218-0x802C2248). The bodies follow NFL Street's GameCube
   build, which keeps them (resonx87 0x8022F758, 0x8022F888, 0x8022F908, 0x8022F950; Medal of Honor:
   European Assault lists resonx87 (304 bytes) and SFILTER_reson (128) in sfreson.c with the same sizes).
   The square-root helper 0x80230B8C has no copy in this build; its name here is descriptive. */

#include "engine/sndsys.h"

extern "C" {

typedef struct RESONSTATE {
    SndFilterNode_t mNode;
    int mRate;
    float mFreq;
    float mBandwidth;
    float mRadius;
    float mA1;
    float mGain;
    float mUnused34;
    float mY1;
    float mY2;
} RESONSTATE;

float SNDI_sqrt1(float x);

void resonx87(RESONSTATE *s, int count, float *a, float *b)
{
    int i;

    if (!(s->mBandwidth >= (float)s->mRate * 2.0f * 0.31830987f) && !(s->mFreq <= 0.0f)
        && !(s->mFreq >= (float)(s->mRate >> 1))) {
        for (i = 0; i < count; i++) {
            b[i] = s->mGain * (a[i] + 1e-20f) + (s->mRadius + s->mRadius) * s->mA1 * s->mY1
                   - s->mRadius * s->mRadius * s->mY2;
            s->mY2 = s->mY1;
            s->mY1 = b[i];
        }
    } else {
        for (i = 0; i < count; i++) {
            b[i] = a[i];
        }
    }
}

int SFILTER_reson(SndFilterNode_t *node, int count, float *a, float *b, int flag)
{
    int n;

    if (node->m8 != 0) {
        n = node->m8->m0(node->m8, count, b, a, node->m1A);
        if (n <= 0) {
            return n;
        }
    } else {
        n = count;
    }
    resonx87((RESONSTATE *)node, n, a, b);
    return n;
}

int SFILTER_createRESON(RESONSTATE *s)
{
    s->mY2 = 0.0f;
    s->mNode.m4 = 0;
    s->mNode.m0 = SFILTER_reson;
    s->mNode.m8 = 0;
    s->mNode.mC = 0;
    s->mNode.m10 = 0;
    s->mNode.m14 = 0;
    s->mNode.m1B = 0;
    s->mUnused34 = 0.0f;
    s->mY1 = 0.0f;
    return 0;
}

void SFILTER_modifyRESON(RESONSTATE *s, int *params)
{
    float gain = (float)(params[0] >> 8) * 0.00390625f;
    float rate;
    float r;
    float r2;
    float w;

    s->mRate = params[3];
    rate = (float)params[3];
    s->mFreq = (float)(params[2] >> 8);
    s->mBandwidth = (float)(params[1] >> 8);
    r = 1.0f - s->mBandwidth * 3.1415927f / rate;
    s->mRadius = r;
    w = s->mFreq * 6.2831855f / rate;
    r2 = r * r;
    s->mA1 = (r + r) / (r2 + 1.0f) * SNDI_cos(w);
    s->mGain = (1.0f - r2) * gain * SNDI_sqrt1(-s->mA1 * s->mA1);
}

}
