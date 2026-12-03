/* Sound filter (supxaf.cpp): the unpack filter for EA-XA compressed sample blocks held in memory.
   It decodes through an EA-XA block decoder, reports the frame position, and releases the decoder. */

#include "engine/sndsys.h"

extern "C" {

int SFILTER_unpackxaf(SndFilterNode_t *node, int count, float *a, float *b, int flag)
{
    SndXaUnpackFilter_t *decoder;
    int n;

    decoder = (SndXaUnpackFilter_t *)node;
    if (decoder->mFramePosition >= decoder->mFrameCount) {
        return -1;
    }
    n = decoder->mpDecoder->Decode(&b, count);
    decoder->mFramePosition += n;
    b += n;
    if (n < count) {
        count -= n;
        memset(b, 0, count * 4);
        n += count;
    }
    return n;
}

int SFILTER_unpackgetframexaf(SndFilterNode_t *node)
{
    return ((SndXaUnpackFilter_t *)node)->mFramePosition;
}

void SFILTER_unpackxafrestore(SndFilterNode_t *node)
{
    SndXaUnpackFilter_t *decoder;

    decoder = (SndXaUnpackFilter_t *)node;
    if (decoder->mpDecoder != 0) {
        delete decoder->mpDecoder;
    }
}

void SFILTER_unpackxafinit(SndFilterNode_t *node, SndUnpackInitParams_t *params)
{
    SndXaUnpackFilter_t *decoder;

    decoder = (SndXaUnpackFilter_t *)node;
    node->m0 = SFILTER_unpackxaf;
    node->m4 = SFILTER_unpackxafrestore;
    decoder->mpData = (char *)params->m0;
    decoder->mFrameCount = params->mC;
    decoder->mFramePosition = 0;
    decoder->mpDecoder = new Snd::CEAXABLKDecf;
    params->m28 = SFILTER_unpackgetframexaf;
    decoder->mpDecoder->Feed(decoder->mpData, decoder->mFrameCount * 4, decoder->mFrameCount);
}

}
