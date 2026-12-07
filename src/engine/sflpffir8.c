/* Sound filter (sflpffir8.c): the 8-tap FIR low-pass filter, its create, and its modify (cutoff ratio
   2 * f / rate, then the coefficients through calcFIRCoeffs, type 2). No code of this build uses it:
   SN's linker discarded all three functions and only the modify's conversion constant remains
   (.rodata 0x802C2210-0x802C2218). The bodies follow NFL Street's GameCube build, which keeps them
   (0x8022F4A4, 0x8022F520, 0x8022F574; Medal of Honor: European Assault lists the same three with the
   same sizes in sflpffir8.c). */

#include "engine/sndsys.h"

extern "C" {

int SFILTER_lpfFIR8(SndFilterNode_t *node, int count, float *a, float *b, int flag)
{
    int n;

    if (node->m8 != 0) {
        n = node->m8->m0(node->m8, count, b, a, node->m1A);
        if (n <= 0) {
            return n;
        }
    }
    SNDI_fir8(&((SndHpfState_t *)node)->m1C, count, a, b);
    return count;
}

int SFILTER_createLPFFIR8(SndFilterNode_t *node)
{
    node->m8 = 0;
    node->mC = 0;
    node->m10 = 0;
    node->m14 = 0;
    node->m1B = 0;
    node->m4 = 0;
    node->m0 = SFILTER_lpfFIR8;
    SNDI_fir8init(&((SndHpfState_t *)node)->m1C);
    return 0;
}

void SFILTER_modifyLPFFIR8(SndFilterNode_t *node, int *params)
{
    float f = (float)(params[0] >> 8);

    ((SndHpfState_t *)node)->m1C.m38 = (f + f) / (float)(params[1] >> 8);
    calcFIRCoeffs(&((SndHpfState_t *)node)->m1C, 2);
}

}
