/* Sound stream effect level (sstfxlev.c): sets one effect bus send of a stream channel and
   copies it to every voice of the stream. */

#include "engine/sndstrm.h"

extern "C" {

int SNDSTRM_fxlevel(int stream, int bus, int level)
{
    SndStreamChannel_t *channel;
    int voice;
    int i;
    CHANPUB *dst;

    channel = SNDSTRMI_getstreamptr(stream);
    if (channel == 0) {
        return -8;
    }
    channel->mpFxLevels[bus] = (float)level * (1.0f / 127.0f);
    voice = SNDVOICEI_get(channel->mVoice);
    if (voice >= 0) {
        for (i = 0; i < channel->mFormat.mChannels; i++) {
            dst = sndgs.m1CC + sndgs.m1CC[voice].m4[i];
            dst->m64[bus] = channel->mpFxLevels[bus];
        }
        SNDfxlevel(channel->mVoice, bus, level);
    }
    return 0;
}

}
