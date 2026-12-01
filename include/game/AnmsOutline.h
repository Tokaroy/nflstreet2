#ifndef GAME_ANMSOUTLINE_H
#define GAME_ANMSOUTLINE_H

#include "game/PlyrInfo.h"

extern "C" {
unsigned int AnmsGetOutlineCount(void);
Vec3_t *AnmsGetOutlinePoint(int index);
}

#endif
