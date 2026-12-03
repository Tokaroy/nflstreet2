#ifndef GAME_CONTROLLERMAPS_H
#define GAME_CONTROLLERMAPS_H

/* The game's pad tables (src/game/ControllerMaps.cpp): the remap tables for RemapSetupEntries and
   the controller context tables for ConSetChannelInfo. */

#include "engine/context.h"

extern unsigned short gPadInputRemapStandard[34][3];
extern unsigned short gPadInputRemapType2[34][3];
extern ConEntry_t gDefaultConEntries[];
extern ConEntry_t gLivePlayConEntries[];
extern ConEntry_t gPreSnapConEntries[];
extern ConEntry_t gPreSnapLookConEntries[];
extern ConEntry_t gPreSnapAudibleConEntries[];
extern ConEntry_t gUnreferencedConEntries[];
extern ConEntry_t gPreSnapPredictConEntries[];
extern float gUnreferencedConValues[4];

#endif
