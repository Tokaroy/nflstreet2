#ifndef GAME_ASSIGNISPATHCLEAR_H
#define GAME_ASSIGNISPATHCLEAR_H
#include "game/PlyrInfo.h"

struct AssignPathStateFilter_t {
    unsigned char mCount;
    unsigned char mValues[1];
};

extern "C" int AssignIsPathClear(PlyrInfo_t *p, Vec3_t *pPos, Vec3_t *pTarget, PlyrInfo_t **pOut, float margin, float width, AssignPathStateFilter_t *pFilter, PlyrInfo_t *pExclude);
#endif
