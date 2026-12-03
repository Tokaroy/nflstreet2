#ifndef ENGINE_PHYSCONSTRAINT_H
#define ENGINE_PHYSCONSTRAINT_H

#include "engine/vec.h"

class RigidBody;

/* Interface of a body constraint: one solve step. */
class Constraint {
public:
    virtual void Solve(float dt) = 0;
};

/* Point-to-point joint between two bodies. */
class PointConstraint : public Constraint {
public:
    PointConstraint(RigidBody *pBodyA, RigidBody *pBodyB, Vector3_t *pAnchorA,
                   Vector3_t *pAnchorB);
    virtual void Solve(float dt);
    virtual ~PointConstraint();

    RigidBody *mpBodyA;
    Vector3_t mAnchorA;
    RigidBody *mpBodyB;
    Vector3_t mAnchorB;
};

#endif
