#ifndef GAME_PLYROVERLAYANIM_H
#define GAME_PLYROVERLAYANIM_H

#include "game/AnimFileStateAnimList.h"
#include "game/PlyrInfo.h"
#include "engine/AnimChannel.h"

/* Motion-phase callbacks of the _PlyrOverlayAnim_apHandlers table. */
typedef int (*PlyrOverlayAnimStateFn_t)(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord,
                                 AnimChannel_t *pEntries, PlyrInfo_t *p, unsigned int phase);

extern "C" {
int PlyrOverlayAnimTableCallback(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries,
                PlyrInfo_t *p, unsigned int phase);
int PlyrOverlayAnimPoseCallback(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries,
                PlyrInfo_t *p, unsigned int phase);
int PlyrOverlayAnimIndexCallback(AnimFileStateAnimList_t *pTable, unsigned short key, void *pRecord, AnimChannel_t *pEntries,
                PlyrInfo_t *p, unsigned int phase);
int PlyrOverlayAnimCountActive(PlyrInfo_t *p);
}

#endif
