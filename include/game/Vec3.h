#ifndef GAME_VEC3_H
#define GAME_VEC3_H

/* Three-float point or direction. Kept apart from game/PlyrInfo.h so that headers which
   only need the vector do not take that header's declarations. */
struct Vec3_t {
    float mX;
    float mY;
    float mZ;
};

#endif
