/* Sound filter (sfamplf.c): the amplitude filter (each sample times a gain), its create and its modify
   (gain from the first parameter, 1/256 per step). No code of this build uses it: SN's linker discarded
   all three functions and only their constants remain (.rodata 0x802C2180-0x802C2198). The bodies follow
   NFL Street's GameCube build, which keeps them (0x8022E528, 0x8022E5BC, 0x8022E5FC; Medal of Honor:
   European Assault lists the same three with the same sizes in sfamplf.c). */

#include "engine/sndsys.h"

extern "C" {

typedef struct AMPLFSTATE {
    SndFilterNode_t mNode;
    float mGain;
} AMPLFSTATE;

int SFILTER_amplf(SndFilterNode_t *node, int count, float *a, float *b, int flag)
{
    int n;
    int i;

    if (node->m8 != 0) {
        n = node->m8->m0(node->m8, count, b, a, node->m1A);
        if (n <= 0) {
            return n;
        }
    }
    for (i = 0; i < count; i++) {
        b[i] = ((AMPLFSTATE *)node)->mGain * a[i];
    }
    return count;
}

int SFILTER_createAMPLF(AMPLFSTATE *state)
{
    state->mGain = 0.0f;
    state->mNode.m4 = 0;
    state->mNode.m0 = SFILTER_amplf;
    state->mNode.m8 = 0;
    state->mNode.mC = 0;
    state->mNode.m10 = 0;
    state->mNode.m14 = 0;
    state->mNode.m1B = 0;
    return 0;
}

void SFILTER_modifyAMPLF(AMPLFSTATE *state, int *params)
{
    state->mGain = (float)params[0] * 0.00390625f;
}

}
