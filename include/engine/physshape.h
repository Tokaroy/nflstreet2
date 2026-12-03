#ifndef ENGINE_PHYSSHAPE_H
#define ENGINE_PHYSSHAPE_H

#include "engine/vec.h"

class BoundingBox;

/* Collision-shape interface used by queries, contact generation and debug drawing. The shape
   type selects the shape-pair test: 0 sphere, 1 capsule, 2 box. */
class CollisionShape {
public:
    CollisionShape(float friction, float bounce, int type);
    virtual ~CollisionShape();
    virtual void GetBounds(BoundingBox *pBounds) = 0;
    virtual float TestPoint(Vector3_t *pPoint, float (*pMatrix)[4], Vector3_t *pDelta,
                            float length, Vector3_t *pNormal, Vector3_t *pContact,
                            float *pDepth) = 0;
    virtual float GetSupportWeight(Vector3_t *pPoint, Vector3_t *pDirection,
                                   float (*pMatrix)[4]) = 0;
    virtual void Draw(const float pMatrix[4][4], int red, int green, int blue) = 0;
    virtual void GetMaterial(float *pFriction, float *pBounce, float (*pMatrix)[4],
                             Vector3_t *pPoint);

    float mFriction;
    float mBounce;
    int mType;
};

/* Capsule: the segment centre, radius and half axis in body space. */
class CapsuleShape : public CollisionShape {
public:
    CapsuleShape(float friction, float bounce, Vector3_t *pA, Vector3_t *pB, float radius);
    void GetBounds(BoundingBox *pBounds);
    float TestPoint(Vector3_t *pPoint, float (*pMatrix)[4], Vector3_t *pDelta,
                    float length, Vector3_t *pNormal, Vector3_t *pContact, float *pDepth);
    float GetSupportWeight(Vector3_t *pPoint, Vector3_t *pDirection, float (*pMatrix)[4]);
    void Draw(const float pMatrix[4][4], int red, int green, int blue);
    void GetWorldSegment(float (*pMatrix)[4], Vector3_t *pEnd, Vector3_t *pStart,
                         Vector3_t *pHalfAxis);
    void ClosestSurfacePoint(Vector3_t *pPoint, Vector3_t *pEnd, Vector3_t *pStart,
                             Vector3_t *pAxis, Vector3_t *pContact,
                             unsigned char *pOnSide);
    int ProjectsInside(Vector3_t *pEnd, Vector3_t *pStart, Vector3_t *pAxis,
                       Vector3_t *pPoint);
    unsigned int RingPoints(Vector3_t *pCenter, Vector3_t *pNormal, Vector3_t *pEnd,
                            Vector3_t *pStart, Vector3_t *pAxis, Vector3_t *pOut,
                            unsigned int max, float radius);

    Vector3_t mCenter;
    float mRadius;
    Vector3_t mHalfAxis;
};

/* Sphere: centre and radius in body space. */
class SphereShape : public CollisionShape {
public:
    SphereShape(float friction, float bounce, Vector3_t *pCenter, float radius);
    void GetBounds(BoundingBox *pBounds);
    float TestPoint(Vector3_t *pPoint, float (*pMatrix)[4], Vector3_t *pDelta,
                    float length, Vector3_t *pNormal, Vector3_t *pContact, float *pDepth);
    float GetSupportWeight(Vector3_t *, Vector3_t *, float (*)[4]) { return 1.0f; }
    void Draw(const float pMatrix[4][4], int red, int green, int blue);

    Vector3_t mCenter;
    float mRadius;
};

/* Box: centre and half extents in body space. */
class BoxShape : public CollisionShape {
public:
    BoxShape(float friction, float bounce, Vector3_t *pCenter, float halfX, float halfY,
             float halfZ);
    void GetBounds(BoundingBox *pBounds);
    float TestPoint(Vector3_t *pPoint, float (*pMatrix)[4], Vector3_t *pDelta,
                    float length, Vector3_t *pNormal, Vector3_t *pContact, float *pDepth);
    float GetSupportWeight(Vector3_t *, Vector3_t *, float (*)[4]) { return 0.0f; }
    void Draw(const float pMatrix[4][4], int red, int green, int blue);
    unsigned int SegmentHits(Vector3_t *pStart, Vector3_t *pEnd, Vector3_t *pOut,
                             unsigned int max, int withEnds);
    unsigned int QuadHits(Vector3_t *pQuad, Vector3_t *pOut, unsigned int max);
    void GetCornersIn(float (*pMatrix)[4], BoxShape *pOther, float (*pOtherMatrix)[4],
                      Vector3_t *pCorners);
    float ClosestSurfacePoint(Vector3_t *pPoint, float (*pMatrix)[4], Vector3_t *pLocal,
                              Vector3_t *pOut);

    Vector3_t mCenter;
    Vector3_t mHalfSize;
};

#endif
