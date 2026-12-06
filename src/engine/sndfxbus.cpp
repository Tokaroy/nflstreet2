/* Global effects processor (sndfxbus.cpp): sets how many effects buses the mixer, reverb and stream
   loops run over; the count can only be changed before the sound system has started. */

#include "engine/sndsys.h"
#include "engine/sndlib.h"
#include "engine/sndfxbus.h"

namespace Snd {

int GlobalFxProcessor::SetMaxBuses(int count)
{
    if (sndgs.m168 == 0) {
        gMaxFxBuses = count;
    }
    return 0;
}

}
