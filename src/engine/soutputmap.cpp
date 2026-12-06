/* Sound output map (soutputmap.cpp): for each output channel count (row count - 1) the output slot of
   every source channel, -128 where the layout has none. Nothing in this executable calls the lookup,
   so the linker discarded it and only the table remains. */

#include "engine/sndlib.h"

signed char ChannelToOutput[6][6] = {
    { -128, -128, -128, -128, -128, -128 },
    { 2, 1, -128, -128, -128, -128 },
    { -128, -128, -128, -128, -128, -128 },
    { 2, 4, 3, 1, -128, -128 },
    { -128, -128, -128, -128, -128, -128 },
    { 0, 2, 4, 3, 1, 5 },
};

namespace Snd {

int mapChannelToOutput(int channel)
{
    int i;

    for (i = 0; i < 6; i++) {
        if (ChannelToOutput[gTotalOutputChannels - 1][i] == channel) {
            break;
        }
    }
    return i;
}

}
