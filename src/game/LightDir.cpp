/* Light direction callbacks of the level light sets: point a light along the
   level's light vector (or the opposite way, kept flat), plus the empty
   per-frame light update. */
#include "game/PlyrInfo.h"

/* Object passed to the callbacks held in the .data blocks referenced by
   src/game/LevelLights.cpp; only the direction at +4 is accessed here. */
struct LightDirRecord {
    int mUnknown0;
    Vec3_t mDir;
};

extern "C" {

void *StadiumGetLightDir(void);
void Vec3Normalize(float *pOut, float *pIn);

void LightDirUpdate(void)
{
}

void LightDirSetFromLevel(LightDirRecord *pObject)
{
    pObject->mDir.mX = ((Vec3_t *)StadiumGetLightDir())->mX;
    pObject->mDir.mY = ((Vec3_t *)StadiumGetLightDir())->mY;
    pObject->mDir.mZ = ((Vec3_t *)StadiumGetLightDir())->mZ;
}

void LightDirRefreshFromLevel(LightDirRecord *pObject)
{
    LightDirSetFromLevel(pObject);
}

/* Sets the direction to the negated 0x800A342C vector, then clears the z
   component before normalizing. */
void LightDirSetOppositeLevelFlat(LightDirRecord *pObject)
{
    pObject->mDir.mX = -((Vec3_t *)StadiumGetLightDir())->mX;
    pObject->mDir.mY = -((Vec3_t *)StadiumGetLightDir())->mY;
    pObject->mDir.mZ = -((Vec3_t *)StadiumGetLightDir())->mZ;
    pObject->mDir.mZ = 0.0f;
    Vec3Normalize(&pObject->mDir.mX, &pObject->mDir.mX);
}
}
