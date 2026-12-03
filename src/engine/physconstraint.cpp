/* Rigid-body physics: a point constraint that holds two bodies together at an anchor point
   (the game builds one for each "constraint" in an object's physics data). */

#include "engine/rigidbody.h"
#include "game/Vec3Magnitude.h"

#include "engine/physconstraint.h"
#include "engine/llmatrix.h"

PointConstraint::PointConstraint(RigidBody *pBodyA, RigidBody *pBodyB,
                               Vector3_t *pAnchorA, Vector3_t *pAnchorB)
    : mpBodyA(pBodyA), mAnchorA(*pAnchorA), mpBodyB(pBodyB), mAnchorB(*pAnchorB)
{
}

PointConstraint::~PointConstraint()
{
    mpBodyA = 0;
    mpBodyB = 0;
}

void PointConstraint::Solve(float dt)
{
    Vector3_t pointA;
    Vector3_t pointB;
    Vector3_t velA;
    Vector3_t velB;
    Vector3_t error;
    Vector3_t delta;
    Vector3_t normal;
    Vector3_t armA;
    Vector3_t armB;
    Vector3_t crossA;
    Vector3_t crossB;
    Vector3_t turnA;
    Vector3_t turnB;
    Vector3_t impulse;
    float *pMatrixA;
    float *pMatrixB;
    float *pInertiaA;
    float *pInertiaB;
    float length;
    float invMassA;
    float invMassB;
    float dotA;

    MatPush();
    pMatrixA = mpBodyA->mTransform[0];
    pMatrixB = mpBodyB->mTransform[0];
    MatLoad(pMatrixA);
    Vec3Mat34Mul(&pointA, &mAnchorA);
    MatLoad(pMatrixB);
    Vec3Mat34Mul(&pointB, &mAnchorB);
    GetBodyPointVelocity(mpBodyA, &pointA, &velA);
    GetBodyPointVelocity(mpBodyB, &pointB, &velB);
    Vec3Sub(&error, &velB, &velA);
    Vec3Sub(&delta, &pointB, &pointA);
    Vec3Scale(&delta, &delta, 1.0f);
    Vec3Add(&error, &error, &delta);
    length = Vec3Magnitude(&error);
    if (!(length <= 1e-06f)) {
        Vec3Scale(&normal, &error, 1.0f / length);
        Vec3Sub(&armA, &pointA, &mpBodyA->mPosition);
        Vec3Sub(&armB, &pointB, &mpBodyB->mPosition);
        pInertiaA = mpBodyA->mWorldInvInertia[0];
        pInertiaB = mpBodyB->mWorldInvInertia[0];
        Vec3CrossProduct(&crossA, &armA, &normal);
        Vec3CrossProduct(&crossB, &armB, &normal);
        MatLoad(pInertiaA);
        Vec3Mat33Mul(&turnA, &crossA);
        MatLoad(pInertiaB);
        Vec3Mat33Mul(&turnB, &crossB);
        Vec3CrossProduct(&crossA, &turnA, &armA);
        Vec3CrossProduct(&crossB, &turnB, &armB);
        invMassA = mpBodyA->mInvMass;
        invMassB = mpBodyB->mInvMass;
        dotA = Vec3DotProduct(&normal, &crossA);
        Vec3Scale(&impulse, &normal, length / (invMassA + invMassB + dotA + Vec3DotProduct(&normal, &crossB)));
        ApplyBodyImpulseAtPoint(mpBodyA, &impulse, &pointA);
        impulse.x = -impulse.x;
        impulse.y = -impulse.y;
        impulse.z = -impulse.z;
        ApplyBodyImpulseAtPoint(mpBodyB, &impulse, &pointB);
        UpdateBodyDerivedState(mpBodyA);
        UpdateBodyDerivedState(mpBodyB);
    }
    MatPop();
}
