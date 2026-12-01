#ifndef GAME_REPLAYEVENT_H
#define GAME_REPLAYEVENT_H

#include "game/Replay.h"

/* Event list of the replay object (src/game/ReplayEvent.cpp). */
extern "C" {
unsigned int ReplayEventFind(Type_803EA368 *p, int id);
void ReplayEventAdd(Type_803EA368 *p, int id, PlyrInfo_t *pObject, Vec3_t *pPos, int *pFacing);
int ReplayEventGetTime(Type_803EA368 *p, int id);
int ReplayEventGetPos(Type_803EA368 *p, int id, float *pOut);
PlyrInfo_t *ReplayEventGetObject(Type_803EA368 *p, int id);
void ReplayEventClearAll(Type_803EA368 *p);
int ReplayEventExists(Type_803EA368 *p, int id);
int ReplayEventInWindow(Type_803EA368 *p, int id);
void ReplayEventAddPlayer(PlyrInfo_t *p);
void ReplayEventAddForCode(PlyrInfo_t *p, int code);
}

#endif
