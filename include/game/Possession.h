#ifndef GAME_POSSESSION_H
#define GAME_POSSESSION_H

#include "game/Point2.h"

struct PlyrInfo_t;

extern "C" {
void PossCalcBallSpot(PlyrInfo_t *p, void *pBall, Point2_t *pOut, int a);
int PossCheckBallOut(void *pBall, Point2_t *pPos);
}

#endif
