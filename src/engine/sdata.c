/* Sound library global state: the code-less data file of the sound library that defines sndgs,
   the state record every SND* function reads (system options, the voice count and voice records,
   the bank slots, memory pools and callback tables). */

#include "engine/sndgs.h"

SndGlobalState_t sndgs;
