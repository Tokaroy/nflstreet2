/* Particle effects tied to players and the ball: footstep dust, body trails, impacts
   with the ground, effects that follow a joint, and ball bounces. */

#include "game/ParticleEvent.h"
#include "game/Object_8003DEC4.h"
#include "game/Ball.h"
#include "engine/llquat.h"
#include "game/Vec3Magnitude.h"

extern "C" {
void DivotOnFootstep(Object_80039F5C *pPlayer, Vector_80039F5C *pPos, int foot0);
int StadiumGetTempLevel(void);
int GamebreakerIsActive(int team);
int ParticleSysGetFootstepEffect(int a);
int ParticleSysGetImpactEffect(int a);
void MatMakeUnitMatrix(float m[4][4]);
void MatPush(void);
void MatPushUnit(void);
void MatPop(void);
void MatCat(float (*m)[4]);
void MatLoad(void *p);
void MatRotZYX(int a, int b, int c);
void MatTranslate(void *a);
void MatScale(float a);
void MatStore(float m[4][4]);
void MatGetPos(Vector_80039F5C *pOut);
void MatGetRotByOrder(QuatEulerAngles_t *pOut, int a);
int Vec2Equal(float *pA, float *pB, float tolerance);
}

extern "C" void ParticleEventGetJoint(Object_8003DEC4 *pBody, int index, Vector_80039F5C *pPos, QuatEulerAngles_t *pAngles)
{
    MatPush();
    MatLoad(pBody->mUnknown908);
    MatScale(pBody->mUnknown24);
    MatCat(pBody->mUnknown44.mUnknown52[index]);
    MatGetPos(pPos);
    if (pAngles) {
        MatGetRotByOrder(pAngles, 0);
    }
    MatPop();
}

extern "C" void ParticleEventFootstep(ParticleEvent_t *pEvent)
{
    Object_80039F5C *pPlayer = pEvent->mUnknown0C;
    Object_8003DEC4 *pBody = (Object_8003DEC4 *)pPlayer->mpUnknown4;
    Vector_80039F5C pos;
    float m[4][4];
    ParticleSpawnArgs_t args;
    float speed;

    ParticleEventGetJoint(pBody, pEvent->mUnknown14, &pos, 0);
    speed = pPlayer->mMotion.mUnknown28;
    DivotOnFootstep(pPlayer, &pos, pEvent->mUnknown14 == 8);
    if (GamebreakerIsActive(0) || GamebreakerIsActive(1) || pos.mZ >= 0.09f || speed <= 0.05f) {
        return;
    }
    if ((pEvent->mUnknown14 == 8 && !Vec2Equal(pPlayer->mUnknown1016, &pos.mX, 0.5f))
        || (pEvent->mUnknown14 == 4 && !Vec2Equal(pPlayer->mUnknown1024, &pos.mX, 0.5f))) {
        if (pEvent->mUnknown14 == 8) {
            pPlayer->mUnknown1016[0] = pos.mX;
            pPlayer->mUnknown1016[1] = pos.mY;
        } else {
            pPlayer->mUnknown1024[0] = pos.mX;
            pPlayer->mUnknown1024[1] = pos.mY;
        }
        if (pEvent->mUnknown18 == 0 && pBody->mUnknown972 != 0) {
            MatMakeUnitMatrix(m);
            m[0][3] = 0.0f;
            m[1][3] = 0.0f;
            m[2][3] = 0.0f;
            MatMakeUnitMatrix(pEvent->mUnknown20);
            pEvent->mUnknown20[0][3] = pos.mX;
            pEvent->mUnknown20[1][3] = pos.mY;
            pEvent->mUnknown20[2][3] = pos.mZ;
            args.mUnknown0C = 0;
            args.mUnknown10 = 0;
            args.mUnknown08 = &m;
            args.mUnknown04 = &pEvent->mUnknown20;
            args.mUnknown00 = ParticleSysGetFootstepEffect(((ParticleSource_t *)pBody->mUnknown972)->mUnknown08);
            pEvent->mUnknown18 = ParticleSysSpawnEmitter(&args, 0, (ParticleSource_t *)pBody->mUnknown972);
        }
    }
}

extern "C" void ParticleEventAttached(ParticleEvent_t *pEvent)
{
    Object_80039F5C *pPlayer = pEvent->mUnknown0C;
    Vector_80039F5C pos;
    QuatEulerAngles_t angles;
    float m[4][4];
    ParticleSpawnArgs_t args;

    ParticleEventGetJoint((Object_8003DEC4 *)pPlayer->mpUnknown4, pEvent->mUnknown14, &pos, &angles);
    if (pEvent->mUnknown18 == 0) {
        MatMakeUnitMatrix(m);
        m[0][3] = 0.0f;
        m[1][3] = 0.0f;
        m[2][3] = 0.0f;
        MatPushUnit();
        MatTranslate(&pos);
        MatRotZYX(angles.mUnknown8, angles.mUnknown4, angles.mUnknown0);
        MatStore(pEvent->mUnknown20);
        MatPop();
        args.mUnknown0C = 0;
        args.mUnknown10 = 0;
        args.mUnknown08 = &m;
        args.mUnknown04 = &pEvent->mUnknown20;
        args.mUnknown00 = pEvent->mUnknown1C;
        pEvent->mUnknown18 = ParticleSysSpawnEmitter(&args, 0, 0);
    } else {
        MatPushUnit();
        MatTranslate(&pos);
        MatRotZYX(angles.mUnknown8, angles.mUnknown4, angles.mUnknown0);
        MatStore(pEvent->mUnknown20);
        MatPop();
    }
    if (pEvent->mUnknown18) {
        pEvent->mUnknown18->mUnknown39C = pPlayer->mMotion.mUnknown40;
        pEvent->mUnknown18->mUnknown3A0 = pPlayer->mMotion.mUnknown44;
        pEvent->mUnknown18->mUnknown3A4 = pPlayer->mMotion.mUnknown48;
    }
}

extern "C" void ParticleEventBodyTrail(ParticleEvent_t *pEvent)
{
    Object_8003DEC4 *pBody = (Object_8003DEC4 *)pEvent->mUnknown0C->mpUnknown4;
    ParticleTrailSet_t *pTrail = &pBody->mUnknown5188;
    Vector_80039F5C pos;
    QuatEulerAngles_t angles;
    float m[4][4];
    ParticleSpawnArgs_t args;

    if (StadiumGetTempLevel() != 0 && StadiumGetTempLevel() != 1 && pTrail->mUnknown57C != 1) {
        return;
    }
    ParticleEventGetJoint(pBody, pEvent->mUnknown14, &pos, &angles);
    if (pEvent->mUnknown18 == 0) {
        MatMakeUnitMatrix(m);
        m[0][3] = 0.0f;
        m[1][3] = 0.0f;
        m[2][3] = 0.0f;
        MatPushUnit();
        MatTranslate(&pos);
        MatRotZYX(angles.mUnknown8, angles.mUnknown4, angles.mUnknown0);
        MatScale(pBody->mUnknown24);
        MatStore(pEvent->mUnknown20);
        MatPop();
        args.mUnknown0C = 0;
        args.mUnknown10 = 0;
        args.mUnknown08 = &m;
        args.mUnknown04 = &pEvent->mUnknown20;
        args.mUnknown00 = 0;
        pEvent->mUnknown18 = ParticleSysSpawnEmitter(&args, 0, (ParticleSource_t *)pBody->mUnknown972);
        if (pEvent->mUnknown18 && pTrail->mUnknown57C == 1) {
            pEvent->mUnknown18->mUnknown7C *= 1.35f;
            pEvent->mUnknown18->mUnknown80 *= 1.35f;
            pEvent->mUnknown18->mUnknown84 *= 1.35f;
            pEvent->mUnknown18->mUnknown88 *= 1.35f;
            pEvent->mUnknown18->mUnknownA8 *= 1.35f;
            pEvent->mUnknown18->mUnknownAC *= 1.35f;
        }
    } else {
        MatPushUnit();
        MatTranslate(&pos);
        MatRotZYX(angles.mUnknown8, angles.mUnknown4, angles.mUnknown0);
        MatScale(pBody->mUnknown24);
        MatStore(pEvent->mUnknown20);
        MatPop();
    }
}

extern "C" void ParticleEventBodyImpact(ParticleEvent_t *pEvent)
{
    Object_8003DEC4 *pBody = (Object_8003DEC4 *)pEvent->mUnknown0C->mpUnknown4;
    Vector_80039F5C pos;
    float m[4][4];
    ParticleSpawnArgs_t args;

    ParticleEventGetJoint(pBody, pEvent->mUnknown14, &pos, 0);
    if (GamebreakerIsActive(0) || GamebreakerIsActive(1) || pos.mZ >= 0.25f || pEvent->mUnknown18 != 0 || pEvent->mUnknown04 != 0) {
        return;
    }
    BallGetHolder(BallGetCurrent());
    args.mUnknown00 = 21;
    if (pBody->mUnknown972 != 0) {
        MatMakeUnitMatrix(m);
        m[0][3] = 0.0f;
        m[1][3] = 0.0f;
        m[2][3] = 0.0f;
        MatMakeUnitMatrix(pEvent->mUnknown20);
        pEvent->mUnknown20[0][3] = pos.mX;
        pEvent->mUnknown20[1][3] = pos.mY;
        pEvent->mUnknown20[2][3] = pos.mZ;
        args.mUnknown0C = 0;
        args.mUnknown10 = 0;
        args.mUnknown08 = &m;
        args.mUnknown04 = &pEvent->mUnknown20;
        args.mUnknown00 = ParticleSysGetImpactEffect(((ParticleSource_t *)pBody->mUnknown972)->mUnknown08);
        pEvent->mUnknown18 = ParticleSysSpawnEmitter(&args, 0, (ParticleSource_t *)pBody->mUnknown972);
        pEvent->mUnknown04 = 1;
    }
}

extern "C" void ParticleEventBallBounce(ParticleEvent_t *pEvent)
{
    float m[4][4];
    ParticleSpawnArgs_t args;
    Vector_80039F5C pos;
    Vector_80039F5C velocity;
    float (*pMatrix)[4][4] = pEvent->mUnknown08;
    ParticleSource_t *pSource;
    float speed;

    pos.mX = (*pMatrix)[0][3];
    pos.mY = (*pMatrix)[1][3];
    pos.mZ = (*pMatrix)[2][3];
    BallGetVelocity((Ball_t *)pEvent->mUnknown10, &velocity);
    speed = Vec3Magnitude(&velocity);
    if (pos.mZ < 0.15f && ((Ball_t *)pEvent->mUnknown10)->mState.mState == 5 && speed > 0.06f
        && pEvent->mUnknown18 == 0) {
        pSource = (ParticleSource_t *)((Ball_t *)pEvent->mUnknown10)->mpUnknown00->mUnknown660;
        if (pSource != 0) {
            MatMakeUnitMatrix(m);
            m[0][3] = 0.0f;
            m[1][3] = 0.0f;
            m[2][3] = 0.0f;
            MatMakeUnitMatrix(pEvent->mUnknown20);
            pEvent->mUnknown20[0][3] = pos.mX;
            pEvent->mUnknown20[1][3] = pos.mY;
            pEvent->mUnknown20[2][3] = pos.mZ;
            args.mUnknown0C = 0;
            args.mUnknown10 = 0;
            args.mUnknown08 = &m;
            args.mUnknown04 = &pEvent->mUnknown20;
            args.mUnknown00 = ParticleSysGetFootstepEffect(pSource->mUnknown08);
            pEvent->mUnknown18 = ParticleSysSpawnEmitter(&args, 0, pSource);
        }
    }
}
