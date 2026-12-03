#ifndef GAME_REPLAYEVENT_H
#define GAME_REPLAYEVENT_H

#include "game/Replay.h"

/* Event list of the replay object (src/game/ReplayEvent.cpp). */
extern "C" {
unsigned int ReplayEventFind(Replay_t *p, int id);
void ReplayEventAdd(Replay_t *p, int id, PlyrInfo_t *pObject, Vec3_t *pPos, int *pFacing);
int ReplayEventGetTime(Replay_t *p, int id);
int ReplayEventGetPos(Replay_t *p, int id, float *pOut);
PlyrInfo_t *ReplayEventGetObject(Replay_t *p, int id);
void ReplayEventClearAll(Replay_t *p);
int ReplayEventExists(Replay_t *p, int id);
int ReplayEventInWindow(Replay_t *p, int id);
void ReplayEventAddPlayer(PlyrInfo_t *p);
void ReplayEventAddForCode(PlyrInfo_t *p, int code);
}

#endif
