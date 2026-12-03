/* Sound filter (supmutpf.c): the unpack filter for MT-compressed samples, with its restore and
   init. */

#include "engine/sndsys.h"

extern "C" {

int SFILTER_unpackmtpf(SndFilterNode_t *node, int count, float *a, float *b, int flag)
{
    SndMtUnpackFilter_t *decoder;
    Snd::MTFSTATE format;
    int last;
    int total;
    int n;

    decoder = (SndMtUnpackFilter_t *)node;
    total = 0;
    if (decoder->mPendingCount != 0) {
        SNDPKTPLAYI_freeframes(decoder->mStream, decoder->mChannel, decoder->mPendingCount);
        decoder->mPendingCount = 0;
    }
    while (count > 0) {
        n = decoder->mpCodec->Decode(&b, count);
        decoder->mPacketPosition += n;
        b += n;
        decoder->mPendingCount += n;
        total += n;
        if (n < count) {
            count -= n;
            decoder->mpPacket = SNDPKTPLAYI_get(decoder->mStream, decoder->mChannel, &decoder->mPacketCount, &last);
            if (decoder->mpPacket != 0) {
                decoder->mPacketPosition = 0;
                if (decoder->mMode <= 2) {
                    if (last == 0) {
                        format = decoder->mpCodec->GetState();
                        format.m8 = 1;
                        decoder->mpCodec->SetState(&format, 0);
                    } else {
                        format = decoder->mpCodec->GetState();
                        format.m8 = 0;
                        decoder->mpCodec->SetState(&format, 0);
                    }
                    decoder->mpCodec->SetCodecVersion(0);
                } else {
                    if (last == 0) {
                        format = decoder->mpCodec->GetState();
                        format.m4 = 0;
                        format.m8 = 1;
                    } else {
                        format = decoder->mpCodec->GetState();
                        format.m8 = 0;
                    }
                    decoder->mpCodec->SetState(&format, 0);
                    decoder->mpCodec->SetCodecVersion(1);
                }
                decoder->mpCodec->Feed(decoder->mpPacket + 1, decoder->mPacketCount * 4, decoder->mPacketCount);
            } else {
                if (count > 0 && decoder->mPendingCount != 0) {
                    memset(b, 0, count * 4);
                }
                decoder->mPacketCount = 0;
                count = 0;
            }
        } else {
            count -= n;
        }
    }
    return total;
}

void SFILTER_unpackmtpfrestore(SndFilterNode_t *node)
{
    SndMtUnpackFilter_t *decoder;

    decoder = (SndMtUnpackFilter_t *)node;
    if (decoder->mpCodec != 0) {
        delete decoder->mpCodec;
    }
}

void SFILTER_unpackmtpfinit(SndFilterNode_t *node, SndUnpackInitParams_t *params)
{
    SndMtUnpackFilter_t *decoder;

    decoder = (SndMtUnpackFilter_t *)node;
    node->m0 = SFILTER_unpackmtpf;
    decoder->mStream = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(params->m1C));
    decoder->mChannel = SNDDRV_getsamplechan(params->m1C);
    decoder->mpPacket = 0;
    decoder->mPacketPosition = 0;
    decoder->mMode = params->m24;
    decoder->mPacketCount = params->mC;
    node->m4 = SFILTER_unpackmtpfrestore;
    decoder->mpCodec = new Snd::CMTBLKDecf;
    decoder->mPendingCount = 0;
}

}
