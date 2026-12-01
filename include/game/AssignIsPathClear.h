#ifndef GAME_ASSIGNISPATHCLEAR_H
#define GAME_ASSIGNISPATHCLEAR_H
#include "game/PlyrInfo.h"

struct Filter_801248D4 {
    unsigned char mCount;
    unsigned char mValues[1];
};

extern "C" int AssignIsPathClear(PlyrInfo_t *p, Vec3_t *pPos, Vec3_t *pTarget, PlyrInfo_t **pOut, float margin, float width, Filter_801248D4 *pFilter, PlyrInfo_t *pExclude);
#endif
