/* MAD video decoder inverse DCT: turns one 8x8 block of decoded picture coefficients back
   into pixel values, a column pass then a row pass in 16.16 fixed point. */

#include "engine/maddec.h"

extern "C" {
void IdctColumn(int *pIn, int *pOut);
void IdctRow(int *pIn, int *pOut);
}

extern int idctinput[64];
static int work[64];

#define IDCT_MUL(a, c) ((int)(((long long)(a) * (c) + 0x8000) >> 16))

// FAKEMATCH: holdout draft; the order of the product statements is the best of 120 sampled orders, not a natural order
void IdctColumn(int *pIn, int *pOut)
{
    int x0, x1, x2, x3, x4, x5, x6, x7;
    int d17, d53, s17, m26, mz, m17, m53, ms, a3, a2, t, u, b2;

    x1 = pIn[1];
    x2 = pIn[2];
    x3 = pIn[3];
    x4 = pIn[4];
    x5 = pIn[5];
    x6 = pIn[6];
    x7 = pIn[7];
    if ((x1 | x2 | x3 | x4 | x5 | x6 | x7) == 0) {
        pOut[0] = pIn[0];
        pOut[8] = pIn[0];
        pOut[16] = pIn[0];
        pOut[24] = pIn[0];
        pOut[32] = pIn[0];
        pOut[40] = pIn[0];
        pOut[48] = pIn[0];
        pOut[56] = pIn[0];
    } else {
        d53 = x5 - x3;
        s17 = x1 + x7;
        x5 += x3;
        d17 = x1 - x7;
        m17 = IDCT_MUL(d17, 85627);
        ms = IDCT_MUL(s17 - x5, 46341);
        m26 = IDCT_MUL(x2 - x6, 46341);
        m53 = IDCT_MUL(d53, 35468);
        x5 += s17;
        mz = IDCT_MUL(d53 + d17, 25080);
        x2 += x6;
        x0 = pIn[0];
        x2 += m26;
        x1 = x0 + x4;
        a3 = x1 - x2;
        x0 -= x4;
        t = m17 - mz;
        x1 += x2;
        x5 += t;
        a2 = x0 - m26;
        u = m53 + mz;
        t += ms;
        x0 += m26;
        b2 = ms + u;
        pOut[0] = x1 + x5;
        pOut[8] = x0 + t;
        pOut[16] = a2 + b2;
        pOut[24] = a3 + u;
        pOut[32] = a3 - u;
        pOut[40] = a2 - b2;
        pOut[48] = x0 - t;
        pOut[56] = x1 - x5;
    }
}

// FAKEMATCH: holdout draft; the input loads follow the target's load order and the product statements are the best of 260 sampled orders, not a natural order
void IdctRow(int *pIn, int *pOut)
{
    int x0, x1, x2, x3, x4, x5, x6, x7;
    int d17, d53, s17, m26, mz, m17, m53, ms, a3, a2, t, u, b2;

    x3 = pIn[3];
    x6 = pIn[6];
    x2 = pIn[2];
    x5 = pIn[5];
    x1 = pIn[1];
    x7 = pIn[7];
    d53 = x5 - x3;
    m26 = IDCT_MUL(x2 - x6, 46341);
    d17 = x1 - x7;
    m53 = IDCT_MUL(d53, 35468);
    x5 += x3;
    mz = IDCT_MUL(d53 + d17, 25080);
    s17 = x1 + x7;
    x2 += x6;
    ms = IDCT_MUL(s17 - x5, 46341);
    m17 = IDCT_MUL(d17, 85627);
    x5 += s17;
    x0 = pIn[0];
    x4 = pIn[4];
    x2 += m26;
    x1 = x0 + x4;
    a3 = x1 - x2;
    x0 -= x4;
    t = m17 - mz;
    x1 += x2;
    x5 += t;
    a2 = x0 - m26;
    u = m53 + mz;
    t += ms;
    x0 += m26;
    b2 = ms + u;
    pOut[0] = x1 + x5;
    pOut[7] = x1 - x5;
    pOut[1] = x0 + t;
    pOut[6] = x0 - t;
    pOut[2] = a2 + b2;
    pOut[5] = a2 - b2;
    pOut[3] = a3 + u;
    pOut[4] = a3 - u;
}

void idctcompute(int *pOut, int stride)
{
    IdctColumn(&idctinput[0], &work[0]);
    IdctColumn(&idctinput[8], &work[1]);
    IdctColumn(&idctinput[16], &work[2]);
    IdctColumn(&idctinput[24], &work[3]);
    IdctColumn(&idctinput[32], &work[4]);
    IdctColumn(&idctinput[40], &work[5]);
    IdctColumn(&idctinput[48], &work[6]);
    IdctColumn(&idctinput[56], &work[7]);
    IdctRow(&work[0], pOut);
    IdctRow(&work[8], pOut + stride);
    IdctRow(&work[16], pOut + stride * 2);
    IdctRow(&work[24], pOut + stride * 3);
    IdctRow(&work[32], pOut + stride * 4);
    IdctRow(&work[40], pOut + stride * 5);
    IdctRow(&work[48], pOut + stride * 6);
    IdctRow(&work[56], pOut + stride * 7);
}
