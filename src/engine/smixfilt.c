/* Mixer filter insert (smixfilt.c): builds a filter node from a filter definition and adds it to a
   mixer voice's filter chain. */

#include "engine/sndlib.h"

void MIX_filteradd(int index, int slot, SNDFILTERDEF *desc)
{
    SndMixVoice_t *record = &sndmix.m1DC[index];
    SndFilterNode_t *node = (SndFilterNode_t *)SNDMEMI_allocz(desc->m4);

    desc->mC(node, desc->m0, slot);
    node->m18 = desc->mA;
    node->m0 = desc->m10;
    node->m4 = desc->m14;
    node->m1A = 0;
    SFILTER_add(&record->m40, node);
}
