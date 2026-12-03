#ifndef GAME_PLAMODEL_H
#define GAME_PLAMODEL_H

#include "game/Object_80233EAC.h"

struct PlayerHeadIds_t;
struct PlyrObj_t;

/* Called with the player by PlaModelLoadHairAsync, PlaModelLoadHatAsync, PlaModelLoadGlassesAsync and
   PlaModelLoadJewelAsync once the loads they start complete (directly when nothing
   needs loading). */
typedef void (*PlaModelLoadCallback_t)(PlyrObj_t *pPlayer);

extern "C" {
Object_8023417C *PlaModelGetPartLod(int type, int index, int a);
void PlaModelInit(unsigned int players, int mode);
void PlaModelLoadFace(int id);
void PlaModelFreeFace(int a);
void PlaModelResetFace(int a);
int PlaModelFindFace(const char *pName);
void PlaModelLoadHairAsync(int index, PlayerHeadIds_t *pIds, PlyrObj_t *pPlayer, PlaModelLoadCallback_t pCallback);
void PlaModelLoadHatAsync(int index, int id, PlyrObj_t *pPlayer, PlaModelLoadCallback_t pCallback);
void PlaModelLoadGlassesAsync(int index, int id, PlyrObj_t *pPlayer, PlaModelLoadCallback_t pCallback);
void PlaModelLoadJewelAsync(int index, int id, PlyrObj_t *pPlayer, PlaModelLoadCallback_t pCallback);
void PlaModelFinishAsyncLoads(void);
}

#endif
