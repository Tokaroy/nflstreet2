// Motion.cpp: per-player motion integration: velocity, turning, friction and
// ground clamping.

extern "C" void MotionClear(Motion_t *pMotion)
{
    pMotion->mPos.mX = 0.0f;
    pMotion->mPos.mY = 0.0f;
    pMotion->mPos.mZ = 0.0f;
    pMotion->mFacing = 0;
    pMotion->mUnknown32 = 0;
    pMotion->mUnknown28 = 0.0f;
    pMotion->mUnknown36 = 0.0f;
    pMotion->mUnknown52 = 0.0f;
    pMotion->mUnknown56 = 0;
}

extern "C" void MotionResetDecay(Motion_t *pMotion)
{
    pMotion->mUnknown52 = 0.0f;
    pMotion->mUnknown60 = 0.0036f;
    ((MotionExt_t *)pMotion)->mUnknown72 = 0.0f;
}

extern "C" void MotionSetTurn(Motion_t *pMotion, int a, int b, float c)
{
    pMotion->mUnknown56 = a;
    pMotion->mUnknown52 = c;
    pMotion->mFacing = b;
}

static inline float Snap(float value)
{
    return fabsf(value) < 1e-7f ? 0.0f : value;
}

static inline void Snap(Vec3_t *pV)
{
    pV->mX = Snap(pV->mX);
    pV->mY = Snap(pV->mY);
    pV->mZ = Snap(pV->mZ);
}

extern "C" void MotionIntegrate(Motion_t *pMotion)
{
    MotionExt_t *pTail = (MotionExt_t *)pMotion;
    Vec3_t *pVel = (Vec3_t *)&pMotion->mUnknown40;
    float maxSpeed = pMotion->mUnknown36;

    pTail->mUnknown68 = pMotion->mUnknown28;
    pMotion->mUnknown12.mX = pMotion->mPos.mX;
    pMotion->mUnknown12.mY = pMotion->mPos.mY;
    pMotion->mUnknown12.mZ = pMotion->mPos.mZ;
    pTail->mUnknown64 = maxSpeed;
    for (int i = 0; i < 1; i++) {
        float speed = pMotion->mUnknown28;

        if (pMotion->mPos.mZ == 0.0f) {
            speed -= pTail->mUnknown72;
            if (speed < 1e-7f) {
                speed = 0.0f;
            }
        }
        if (pMotion->mUnknown52 != 0.0f && maxSpeed != 0.0f) {
            Vec2_t push;

            Vec2FromAngle(&push, pMotion->mUnknown56, pMotion->mUnknown52);
            float ratio = speed / maxSpeed;
            speed -= ratio * ratio * pMotion->mUnknown52;
            if (speed < 0.0f) {
                speed = 0.0f;
            }
            Vec2FromAngle(pVel, pMotion->mUnknown32, speed);
            Vec2Add(pVel, &push, pVel);
            speed = Vec2Magnitude(pVel);
            if (speed < 1e-7f) {
                speed = 0.0f;
            } else if (speed > maxSpeed) {
                Vec2Scale(pVel, pVel, maxSpeed / speed);
                Snap(pVel);
                speed = maxSpeed;
            }
            pMotion->mUnknown32 = MathArcTan2(pVel->mY, pVel->mX);
        } else {
            if (speed < pMotion->mUnknown60) {
                pMotion->mUnknown60 = speed;
            }
            speed -= pMotion->mUnknown60;
            if (speed > maxSpeed) {
                speed = maxSpeed;
            }
            Vec2FromAngle(pVel, pMotion->mUnknown32, speed);
            Snap(pVel);
        }
        if (pMotion->mPos.mZ > 0.0f) {
            pVel->mZ -= 0.0029814816f;
        }
        Snap(pVel);
        Vec3Add(&pMotion->mPos, &pMotion->mPos, pVel);
        pMotion->mUnknown28 = speed;
    }
    pTail->mUnknown80 = 0.0f;
    pTail->mUnknown76 = pMotion->mUnknown32 = pMotion->mUnknown32 & 0xFFFFFF;
}

extern "C" void MotionApplyInput(Motion_t *pMotion, PlyrSteerInput_t *pInput)
{
    MotionExt_t *pTail = (MotionExt_t *)pMotion;

    pTail->mUnknown68 = pMotion->mUnknown28;
    if (pInput->mTurn) {
        pMotion->mFacing = (pMotion->mFacing + pInput->mTurnAngle) & 0xFFFFFF;
    }
    if (pInput->mMove) {
        float speed = Vec2Magnitude(&pInput->mMove8);
        if (pTail->mUnknown76 != pMotion->mUnknown32) {
            if (pTail->mUnknown80 != 0.0f && speed > 0.05f) {
                speed *= pMotion->mUnknown28 / pTail->mUnknown80;
                if (speed > gPlyrMoveFwdSpeed) {
                    speed = gPlyrMoveFwdSpeed;
                }
            }
            Vec2FromAngle(&pInput->mMove8, pMotion->mUnknown32, speed);
        }
        pMotion->mUnknown40 = pInput->mMove8.mX;
        pMotion->mUnknown44 = pInput->mMove8.mY;
        pMotion->mUnknown52 = pMotion->mUnknown28 = speed;
        pMotion->mUnknown12.mX = pMotion->mPos.mX;
        pMotion->mUnknown12.mY = pMotion->mPos.mY;
        pMotion->mUnknown12.mZ = pMotion->mPos.mZ;
        Vec2Add(&pMotion->mPos, &pMotion->mPos, &pMotion->mUnknown40);

        FieldPoint_t delta;
        Vec2Sub(&delta, &pMotion->mPos, &pMotion->mUnknown12);
        pMotion->mUnknown56 = pMotion->mUnknown32 = delta.Heading();
    } else {
        pMotion->mUnknown28 = pMotion->mUnknown52 = pMotion->mUnknown40 = pMotion->mUnknown44 = 0.0f;
    }
    pMotion->mUnknown32 &= 0xFFFFFF;
    pTail->mUnknown76 = pMotion->mUnknown32;
    pTail->mUnknown80 = pMotion->mUnknown28;
}

extern "C" void MotionClampToGround(Motion_t *pMotion)
{
    if (pMotion->mPos.mZ <= 0.0f && pMotion->mUnknown48 < 0.0f) {
        pMotion->mUnknown48 = 0.0f;
        pMotion->mPos.mZ = 0.0f;
    }
}

extern "C" void MotionMirror(Motion_t *pMotion)
{
    pMotion->mPos.mX = -pMotion->mPos.mX;
    pMotion->mPos.mY = -pMotion->mPos.mY;
    pMotion->mUnknown12.mX = -pMotion->mUnknown12.mX;
    pMotion->mUnknown12.mY = -pMotion->mUnknown12.mY;
    pMotion->mUnknown40 = -pMotion->mUnknown40;
    pMotion->mUnknown44 = -pMotion->mUnknown44;
    pMotion->mFacing = (pMotion->mFacing + 0x800000) & 0xFFFFFF;
    pMotion->mUnknown32 = (pMotion->mUnknown32 + 0x800000) & 0xFFFFFF;
    ((MotionExt_t *)pMotion)->mUnknown76 = (pMotion->mUnknown32 + 0x800000) & 0xFFFFFF;
    pMotion->mUnknown56 = (pMotion->mUnknown56 + 0x800000) & 0xFFFFFF;
}

extern "C" int MotionTestApproach(Motion_t *pA, Motion_t *pB, int arc, unsigned char *pHitA,
                           unsigned char *pHitB)
{
    int half = arc / 2;
    FieldPoint_t delta;
    FieldPoint_t deltaB;

    Vec2Sub(&delta, &pA->mUnknown12, &pB->mUnknown12);
    int angle = delta.Heading();

    Vec2Sub(&delta, &pA->mPos, &pA->mUnknown12);
    *pHitA = 0;
    if (delta.mX != 0.0f || delta.mY != 0.0f) {
        if (MathAngleDiff(delta.Heading(), (angle + 0x800000) & 0xFFFFFF) < half) {
            *pHitA = 1;
        }
    }

    Vec2Sub(&deltaB, &pB->mPos, &pB->mUnknown12);
    *pHitB = 0;
    if (deltaB.mX != 0.0f || deltaB.mY != 0.0f) {
        if (MathAngleDiff(deltaB.Heading(), angle) < half) {
            *pHitB = 1;
        }
    }
    return *pHitA || *pHitB;
}

extern "C" void MotionSetFriction(Motion_t *pMotion, float speed)
{
    ((MotionExt_t *)pMotion)->mUnknown72 = speed * 0.0029814816f;
}

extern "C" void MotionAlignToFacing(Motion_t *pMotion)
{
    Vec2_t point;

    Vec2FromAngle(&point, pMotion->mFacing, pMotion->mUnknown28);
    pMotion->mUnknown40 = point.mX;
    pMotion->mUnknown44 = point.mY;
    pMotion->mUnknown32 = pMotion->mFacing;
    pMotion->mUnknown56 = pMotion->mFacing;
}
