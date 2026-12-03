#ifndef ENGINE_PHYSAABB_H
#define ENGINE_PHYSAABB_H

#include "engine/vec.h"

/* Axis-aligned box. */
class BoundingBox {
public:
    BoundingBox();
    virtual ~BoundingBox();
    void SetBounds(Vector3_t *pMin, Vector3_t *pMax);
    void SetToPoint(Vector3_t *pPoint);
    void ExtendToPoint(Vector3_t *pPoint);
    void TransformBox(float (*m)[4], BoundingBox *pOut);
    void DrawDebug(int a, int b, int c);

    Vector3_t mMin;
    Vector3_t mMax;
};

#endif
