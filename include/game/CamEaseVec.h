#ifndef GAME_CAMEASEVEC_H
#define GAME_CAMEASEVEC_H

#include "game/CamInterp.h"
#include "game/PlyrInfo.h"

/* Three eased angles and an eased distance around mBase; CamEaseVecUpdate
   advances them and leaves the resulting point in mResult. */
struct CamEaseVec_t {
    Vec3_t mBase;
    CamInterp_t mX;
    CamInterp_t mY;
    CamInterp_t mZ;
    Vec3_t mResult;
    CamInterp_t mScale;
};

#endif
