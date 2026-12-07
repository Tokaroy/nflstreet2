/* Sound filter (sfbpffir8.c): the 8-tap FIR band-pass filter, its create, and its modify (low and high
   cutoff ratios from the parameters, then the coefficients through calcFIRCoeffs, type 4). No code of
   this build uses it: SN's linker discarded all three functions and only the modify's conversion
   constant remains (.rodata 0x802C2198-0x802C21A0). The bodies follow NFL Street's GameCube build, which
   keeps them (0x8022E640, 0x8022E6C0, 0x8022E714; Medal of Honor: European Assault lists the same three
   with the same sizes in sfbpffir8.c); they mirror sfhpffir8.c. */

#include "engine/sndsys.h"

extern "C" {

int SFILTER_bpfFIR8(SndFilterNode_t *node, int count, float *a, float *b, int flag)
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
    SNDI_fir8(&((SndHpfState_t *)node)->m1C, n, a, b);
    return n;
}

int SFILTER_createBPFFIR8(SndFilterNode_t *node)
{
    node->m8 = 0;
    node->mC = 0;
    node->m10 = 0;
    node->m14 = 0;
    node->m1B = 0;
    node->m4 = 0;
    node->m0 = SFILTER_bpfFIR8;
    SNDI_fir8init(&((SndHpfState_t *)node)->m1C);
    return 0;
}

void SFILTER_modifyBPFFIR8(SndFilterNode_t *node, int *params)
{
    float rate = (float)(params[2] >> 8);

    ((SndHpfState_t *)node)->m1C.m34 = (float)(params[0] >> 7) / rate;
    ((SndHpfState_t *)node)->m1C.m38 = (float)(params[1] >> 7) / rate;
    calcFIRCoeffs(&((SndHpfState_t *)node)->m1C, 4);
}

}
