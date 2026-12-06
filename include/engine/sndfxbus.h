#ifndef ENGINE_SNDFXBUS_H
#define ENGINE_SNDFXBUS_H

/* The global effects processor of the sound library (sndfxbus.cpp). */

namespace Snd {

class GlobalFxProcessor {
public:
    static int SetMaxBuses(int count);
};

}

#endif
