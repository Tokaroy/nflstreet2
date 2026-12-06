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

void IdctColumn(int *pIn, int *pOut)
{
    // FAKEMATCH: the load, statement and store order came from a search (hill climb with the permuter oracle), and
    // the variable reuse is grouped by the target's registers: values the target keeps in one register share one
    // local (d53, d17, s17, zs).
    int x0, x1, x2, x3, x4, x5, x6, x7;
    int s26, d53, s53, s17, z26, d17, zs, m53, ms, zz, a0, m26, mz, a2, a4;

    x5 = pIn[5];
    x1 = pIn[1];
    x3 = pIn[3];
    x2 = pIn[2];
    x4 = pIn[4];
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
        s26 = x2 + x6;
        d53 = x5 - x3;
        s53 = x5 + x3;
        s17 = x1 + x7;
        x5 = s53 + s17;
        z26 = x2 - x6;
        d17 = x1 - x7;
        zs = s17 - s53;
        x0 = pIn[0];
        m53 = IDCT_MUL(d53, 35468);
        ms = IDCT_MUL(zs, 46341);
        zz = d53 + d17;
        a0 = x0 + x4;
        m26 = IDCT_MUL(z26, 46341);
        mz = IDCT_MUL(zz, 25080);
        a2 = s26 + m26;
        d53 = m53 + mz;
        s17 = a0 - a2;
        a4 = x0 - x4;
        a0 += a2;
        d17 = IDCT_MUL(d17, 85627) - mz;
        zs = ms + d53;
        a2 = a4 - m26;
        a4 += m26;
        x5 += d17;
        d17 += ms;
        pOut[0] = a0 + x5;
        pOut[8] = a4 + d17;
        pOut[16] = a2 + zs;
        pOut[24] = s17 + d53;
        pOut[32] = s17 - d53;
        pOut[40] = a2 - zs;
        pOut[48] = a4 - d17;
        pOut[56] = a0 - x5;
    }
}

void IdctRow(int *pIn, int *pOut)
{
    // FAKEMATCH: the load, statement and store order came from a search (hill climb with the permuter oracle), and
    // the variable reuse is grouped by the target's registers: values the target keeps in one register share one
    // local (x5, d53, d17, s17, zs, s26).
    int x0, x1, x2, x3, x4, x5, x6, x7;
    int d53, s17, d17, zz, zs, mz, m53, ms, z26, a0, s26, m26, a4;

    x1 = pIn[1];
    x7 = pIn[7];
    x5 = pIn[5];
    x3 = pIn[3];
    d53 = x5 - x3;
    s17 = x1 + x7;
    x6 = pIn[6];
    x4 = pIn[4];
    d17 = x1 - x7;
    x2 = pIn[2];
    zz = d53 + d17;
    x5 += x3;
    zs = s17 - x5;
    x0 = pIn[0];
    mz = IDCT_MUL(zz, 25080);
    m53 = IDCT_MUL(d53, 35468);
    ms = IDCT_MUL(zs, 46341);
    d53 = m53 + mz;
    zs = ms + d53;
    x5 += s17;
    z26 = x2 - x6;
    a0 = x0 + x4;
    s26 = x2 + x6;
    m26 = IDCT_MUL(z26, 46341);
    d17 = IDCT_MUL(d17, 85627) - mz;
    a4 = x0 - x4;
    s26 += m26;
    x5 += d17;
    s17 = a0 - s26;
    a0 += s26;
    d17 += ms;
    s26 = a4 - m26;
    a4 += m26;
    pOut[0] = a0 + x5;
    pOut[1] = a4 + d17;
    pOut[2] = s26 + zs;
    pOut[3] = s17 + d53;
    pOut[4] = s17 - d53;
    pOut[5] = s26 - zs;
    pOut[6] = a4 - d17;
    pOut[7] = a0 - x5;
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
