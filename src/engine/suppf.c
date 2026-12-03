/* Sound filter (suppf.c): the unpack filter for streamed 16-bit sample packets. It pulls packets from
   the sound stream, converts their samples to floats and acknowledges what it consumed. */

#include "engine/sndsys.h"

extern "C" {

int SFILTER_unpackpf(SndFilterNode_t *node, int count, float *a, float *b, int flag)
{
    SndPcmPacketUnpackFilter_t *decoder;
    int length;
    int last;
    int n;

    decoder = (SndPcmPacketUnpackFilter_t *)node;
    if (decoder->mPendingCount != 0) {
        SNDPKTPLAYI_freeframes(decoder->mStream, decoder->mChannel, decoder->mPendingCount);
        decoder->mPendingCount = 0;
    }
    while (count > 0) {
        if (decoder->mPosition >= decoder->mPacketLength) {
            decoder->mpPacket = SNDPKTPLAYI_get(decoder->mStream, decoder->mChannel, &length, &last);
            if (decoder->mpPacket == 0) {
                if (decoder->mPendingCount != 0) {
                    memset(b, 0, count * 4);
                }
                return decoder->mPendingCount;
            }
            decoder->mPosition = 0;
            decoder->mPacketLength = length;
        }
        n = decoder->mPacketLength - decoder->mPosition;
        if (count < n) {
            n = count;
        }
        if (decoder->mConvert != 0) {
            sndmix.m1E4(n, (short *)(decoder->mpPacket + (decoder->mPosition << 1)), b);
        }
        b += n;
        decoder->mPosition += n;
        decoder->mPendingCount += n;
        count -= n;
    }
    return decoder->mPendingCount;
}

void SFILTER_unpackpfinit(SndFilterNode_t *node, SndUnpackInitParams_t *params)
{
    SndPcmPacketUnpackFilter_t *decoder;

    decoder = (SndPcmPacketUnpackFilter_t *)node;
    node->m0 = SFILTER_unpackpf;
    decoder->mStream = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(params->m1C));
    decoder->mChannel = SNDDRV_getsamplechan(params->m1C);
    decoder->mPacketLength = -1;
    decoder->mpPacket = 0;
    decoder->mPosition = 0;
    decoder->mConvert = params->m18;
    decoder->mPendingCount = 0;
}

}
