// PlyrSwing.cpp: the swinging-chain updates of player models.


extern const Vector_80039F5C _PlyrSwing_vSide = { -1.0f, 0.0f, 0.0f };

extern const Vector_80039F5C _PlyrSwing_vBack = { 0.0f, 0.0f, -1.0f };

extern "C" void PlyrSwing9Update(Object_8003DEC4 *pPlayer, Block_800C2788 *pBlock, int a)
{
    Vector_80039F5C pos;
    int dir[3];
    Vector_80039F5C vel;
    Vector_80039F5C acc;
    Vector_80039F5C side = _PlyrSwing_vSide;
    Vector_80039F5C back = _PlyrSwing_vBack;
    int angles[3];
    int target[3];
    Vector_80039F5C v;
    float speed;
    float dotSide;
    float dotBack;
    float pitch;
    float roll;
    unsigned int i;

    if (a == 0) {
        pBlock->mUnknown2 = 0;
        return;
    }
    MatPush();
    MatCat(pPlayer->mUnknown44.mUnknown52[pBlock->mUnknown1][0]);
    Vec3Mat33Mul(&back, &back);
    Vec3Mat33Mul(&side, &side);
    MatGetPos(&pos.mX);
    MatGetRotByOrder(dir, 0);
    if (pBlock->mUnknown2 == 0) {
        pBlock->mUnknown4[0] = pos.mX;
        pBlock->mUnknown4[1] = pos.mY;
        pBlock->mUnknown4[2] = pos.mZ;
        pBlock->mUnknown28[0] = dir[0];
        pBlock->mUnknown28[1] = dir[1];
        pBlock->mUnknown28[2] = dir[2];
    }
    Vec3Sub(&vel, &pos, pBlock->mUnknown4);
    if (pBlock->mUnknown2 == 0) {
        pBlock->mUnknown16[0] = vel.mX;
        pBlock->mUnknown16[1] = vel.mY;
        pBlock->mUnknown16[2] = vel.mZ;
    }
    Vec3Sub(&acc, &vel, pBlock->mUnknown16);
    speed = Vec3Magnitude(&acc);
    dotSide = -Vec3DotProduct(&acc, &side);
    dotBack = -Vec3DotProduct(&acc, &back);
    v.mX = 0.0f;
    v.mY = MathSin(pBlock->mUnknown40[2][0]);
    v.mZ = -MathCos(pBlock->mUnknown40[2][0]);
    Vec3Mat33Mul(&v, &v);
    pitch = -_PlyrSwing_fSwing9TiltScale * v.mZ;
    v.mX = -MathCos(pBlock->mUnknown40[2][2]);
    v.mY = MathSin(pBlock->mUnknown40[2][2]);
    v.mZ = 0.0f;
    Vec3Mat33Mul(&v, &v);
    roll = -_PlyrSwing_fSwing9TiltScale * v.mZ;
    MatPop();
    target[0] = (int)(speed * dotBack * _PlyrSwing_fSwing9SwayScale * 46603.37890625f) + (int)(pitch * 46603.37890625f);
    target[1] = 0;
    target[2] = (int)(speed * dotSide * _PlyrSwing_fSwing9SwayScale * 46603.37890625f) + (int)(roll * 46603.37890625f);
    for (i = 0; i < 9; i++) {
        if (pBlock->mUnknown2 == 0) {
            pBlock->mUnknown40[i][0] = (short)pBlock->mUnknown312->mUnknown1040[(i + 1) * 2][0] << 8;
            pBlock->mUnknown40[i][1] = (short)pBlock->mUnknown312->mUnknown1040[(i + 1) * 2][1] << 8;
            pBlock->mUnknown40[i][2] = (short)pBlock->mUnknown312->mUnknown1040[(i + 1) * 2][2] << 8;
            // FAKEMATCH: integer row address (i * 12 + pBlock) + offset, see evidence.tsv.
            int *pValues = (int *)(i * sizeof(pBlock->mUnknown148[0]) + (int)pBlock + offsetof(Block_800C2788, mUnknown148));
            pValues[0] = pValues[1] = pValues[2] = 0;
        }
        angles[0] = pBlock->mUnknown40[i][0] + pBlock->mUnknown148[i][0];
        angles[1] = pBlock->mUnknown40[i][1] + pBlock->mUnknown148[i][1];
        angles[2] = pBlock->mUnknown40[i][2] + pBlock->mUnknown148[i][2];
        pBlock->mUnknown148[i][0] = (int)(pBlock->mUnknown148[i][0] * _PlyrSwing_fSwing9Damping + target[0]);
        pBlock->mUnknown148[i][1] = (int)(pBlock->mUnknown148[i][1] * _PlyrSwing_fSwing9Damping + target[1]);
        pBlock->mUnknown148[i][2] = (int)(pBlock->mUnknown148[i][2] * _PlyrSwing_fSwing9Damping + target[2]);
        MathClampOffsetRange(_PlyrSwing9_aiJointLimits[9][2], 0, &pBlock->mUnknown148[i][0]);
        MathClampOffsetRange(_PlyrSwing9_aiJointLimits[9][2], 0, &pBlock->mUnknown148[i][1]);
        MathClampOffsetRange(_PlyrSwing9_aiJointLimits[9][2], 0, &pBlock->mUnknown148[i][2]);
        if (MathClampOffsetRange(_PlyrSwing9_aiJointLimits[i][0], 0, &angles[0])) {
            pBlock->mUnknown148[i][0] = 0;
        }
        if (MathClampOffsetRange(_PlyrSwing9_aiJointLimits[i][1], 0, &angles[1])) {
            pBlock->mUnknown148[i][1] = 0;
        }
        if (MathClampOffsetRange(_PlyrSwing9_aiJointLimits[i][2], 0, &angles[2])) {
            pBlock->mUnknown148[i][2] = 0;
        }
        pBlock->mUnknown256.mUnknown48[(i + 1) * 6 + 0] = angles[0] >> 8;
        pBlock->mUnknown256.mUnknown48[(i + 1) * 6 + 1] = angles[1] >> 8;
        pBlock->mUnknown256.mUnknown48[(i + 1) * 6 + 2] = angles[2] >> 8;
        {
            // FAKEMATCH: integer row address, as for pValues above.
            int *pJoint = (int *)(i * sizeof(pBlock->mUnknown40[0]) + (int)pBlock + offsetof(Block_800C2788, mUnknown40));
            pJoint[0] = angles[0];
            pJoint[1] = angles[1];
            pJoint[2] = angles[2];
        }
    }
    pBlock->mUnknown16[0] = vel.mX;
    pBlock->mUnknown16[1] = vel.mY;
    pBlock->mUnknown16[2] = vel.mZ;
    pBlock->mUnknown4[0] = pos.mX;
    pBlock->mUnknown4[1] = pos.mY;
    pBlock->mUnknown4[2] = pos.mZ;
    pBlock->mUnknown28[0] = dir[0];
    pBlock->mUnknown28[1] = dir[1];
    pBlock->mUnknown28[2] = dir[2];
    if (pBlock->mUnknown2 == 0) {
        pBlock->mUnknown2 = 1;
    }
}

extern "C" void PlyrSwing9Init(Object_8003DEC4 *pObject, Block_800C2788 *pBlock, int a)
{
    int i;

    if (a == 0) {
        return;
    }
    pBlock->mUnknown0[0] = 1;
    for (i = 0; i < 9; i++) {
        pBlock->mUnknown40[i][0] = (short)pBlock->mUnknown312->mUnknown1040[i * 2 + 2][0] << 8;
        pBlock->mUnknown40[i][1] = (short)pBlock->mUnknown312->mUnknown1040[i * 2 + 2][1] << 8;
        pBlock->mUnknown40[i][2] = (short)pBlock->mUnknown312->mUnknown1040[i * 2 + 2][2] << 8;
        pBlock->mUnknown148[i][0] = 0;
        pBlock->mUnknown148[i][1] = 0;
        pBlock->mUnknown148[i][2] = 0;
    }
    for (i = 0; i < 19; i++) {
        pBlock->mUnknown256.mUnknown48[i * 3 + 0] = pBlock->mUnknown312->mUnknown1040[i][0];
        pBlock->mUnknown256.mUnknown48[i * 3 + 1] = pBlock->mUnknown312->mUnknown1040[i][1];
        pBlock->mUnknown256.mUnknown48[i * 3 + 2] = pBlock->mUnknown312->mUnknown1040[i][2];
    }
}

extern "C" void PlyrSwing5Update(Object_8003DEC4 *pPlayer, Block_800C2EC0 *pBlock, int a)
{
    Vector_80039F5C pos;
    int dir[3];
    Vector_80039F5C vel;
    Vector_80039F5C acc;
    Vector_80039F5C side = _PlyrSwing_vSide;
    Vector_80039F5C back = _PlyrSwing_vBack;
    int angles[3];
    int target[3];
    Vector_80039F5C v;
    float speed;
    float dotSide;
    float dotBack;
    float pitch;
    float roll;
    unsigned int i;

    if (a == 0) {
        pBlock->mUnknown2 = 0;
        return;
    }
    MatPush();
    MatCat(pPlayer->mUnknown44.mUnknown52[pBlock->mUnknown1][0]);
    MatRotZYX(-0x22D82D, 0, -0x1C71C7);
    Vec3Mat33Mul(&back, &back);
    Vec3Mat33Mul(&side, &side);
    MatGetPos(&pos.mX);
    MatGetRotByOrder(dir, 0);
    if (pBlock->mUnknown2 == 0) {
        pBlock->mUnknown4[0] = pos.mX;
        pBlock->mUnknown4[1] = pos.mY;
        pBlock->mUnknown4[2] = pos.mZ;
        pBlock->mUnknown28[0] = dir[0];
        pBlock->mUnknown28[1] = dir[1];
        pBlock->mUnknown28[2] = dir[2];
    }
    Vec3Sub(&vel, &pos, pBlock->mUnknown4);
    if (pBlock->mUnknown2 == 0) {
        pBlock->mUnknown16[0] = vel.mX;
        pBlock->mUnknown16[1] = vel.mY;
        pBlock->mUnknown16[2] = vel.mZ;
    }
    Vec3Sub(&acc, &vel, pBlock->mUnknown16);
    speed = Vec3Magnitude(&acc);
    dotSide = -Vec3DotProduct(&acc, &side);
    dotBack = -Vec3DotProduct(&acc, &back);
    v.mX = 0.0f;
    v.mY = MathSin(pBlock->mUnknown40[3][0]);
    v.mZ = -MathCos(pBlock->mUnknown40[3][0]);
    Vec3Mat33Mul(&v, &v);
    pitch = -_PlyrSwing_fSwing5TiltScale * v.mZ;
    v.mX = -MathCos(pBlock->mUnknown40[3][2] - 0x22D82D);
    v.mY = MathSin(pBlock->mUnknown40[3][2] - 0x22D82D);
    v.mZ = 0.0f;
    Vec3Mat33Mul(&v, &v);
    roll = -_PlyrSwing_fSwing5TiltScale * v.mZ;
    MatPop();
    target[0] = (int)(speed * dotBack * _PlyrSwing_fSwing5SwayScale * 46603.37890625f) + (int)(pitch * 46603.37890625f);
    target[1] = 0;
    target[2] = (int)(speed * dotSide * _PlyrSwing_fSwing5SwayScale * 46603.37890625f) + (int)(roll * 46603.37890625f);
    for (i = 0; i < 5; i++) {
        pBlock->mUnknown160.mUnknown48[i * 3 + 0] = pBlock->mUnknown216->mUnknown1040[i][0];
        pBlock->mUnknown160.mUnknown48[i * 3 + 1] = pBlock->mUnknown216->mUnknown1040[i][1];
        pBlock->mUnknown160.mUnknown48[i * 3 + 2] = pBlock->mUnknown216->mUnknown1040[i][2];
    }
    i = 3;
    if (pBlock->mUnknown2 == 0) {
        pBlock->mUnknown40[i][0] = (short)pBlock->mUnknown216->mUnknown1040[i][0] << 8;
        pBlock->mUnknown40[i][1] = (short)pBlock->mUnknown216->mUnknown1040[i][1] << 8;
        pBlock->mUnknown40[i][2] = (short)pBlock->mUnknown216->mUnknown1040[i][2] << 8;
        int *pValues = pBlock->mUnknown100[i];
        pValues[0] = pValues[1] = pValues[2] = 0;
    }
    angles[0] = pBlock->mUnknown40[i][0] + pBlock->mUnknown100[i][0];
    angles[1] = pBlock->mUnknown40[i][1] + pBlock->mUnknown100[i][1];
    angles[2] = pBlock->mUnknown40[i][2] + pBlock->mUnknown100[i][2];
    pBlock->mUnknown100[i][0] = (int)(pBlock->mUnknown100[i][0] * _PlyrSwing_fSwing5Damping + target[0]);
    pBlock->mUnknown100[i][1] = (int)(pBlock->mUnknown100[i][1] * _PlyrSwing_fSwing5Damping + target[1]);
    pBlock->mUnknown100[i][2] = (int)(pBlock->mUnknown100[i][2] * _PlyrSwing_fSwing5Damping + target[2]);
    MathClampOffsetRange(_PlyrSwing5_aiJointLimits[5][2], 0, &pBlock->mUnknown100[i][0]);
    MathClampOffsetRange(_PlyrSwing5_aiJointLimits[5][2], 0, &pBlock->mUnknown100[i][1]);
    MathClampOffsetRange(_PlyrSwing5_aiJointLimits[5][2], 0, &pBlock->mUnknown100[i][2]);
    if (MathClampOffsetRange(_PlyrSwing5_aiJointLimits[i][0], 0, &angles[0])) {
        pBlock->mUnknown100[i][0] = 0;
    }
    if (MathClampOffsetRange(_PlyrSwing5_aiJointLimits[i][1], 0, &angles[1])) {
        pBlock->mUnknown100[i][1] = 0;
    }
    if (MathClampOffsetRange(_PlyrSwing5_aiJointLimits[i][2], 0, &angles[2])) {
        pBlock->mUnknown100[i][2] = 0;
    }
    pBlock->mUnknown160.mUnknown48[i * 3 + 0] = (angles[0] + 0x471C72) >> 8;
    pBlock->mUnknown160.mUnknown48[i * 3 + 1] = pBlock->mUnknown216->mUnknown1040[i][1];
    pBlock->mUnknown160.mUnknown48[i * 3 + 2] = pBlock->mUnknown216->mUnknown1040[i][2];
    {
        int *pJoint = pBlock->mUnknown40[i];
        pJoint[0] = angles[0];
        pJoint[1] = angles[1];
        pJoint[2] = angles[2];
    }
    pBlock->mUnknown16[0] = vel.mX;
    pBlock->mUnknown16[1] = vel.mY;
    pBlock->mUnknown16[2] = vel.mZ;
    pBlock->mUnknown4[0] = pos.mX;
    pBlock->mUnknown4[1] = pos.mY;
    pBlock->mUnknown4[2] = pos.mZ;
    pBlock->mUnknown28[0] = dir[0];
    pBlock->mUnknown28[1] = dir[1];
    pBlock->mUnknown28[2] = dir[2];
    if (pBlock->mUnknown2 == 0) {
        pBlock->mUnknown2 = 1;
    }
}

extern "C" void PlyrSwing5Init(Object_8003DEC4 *pObject, Block_800C2EC0 *pBlock, int a)
{
    int i;

    if (a == 0) {
        return;
    }
    pBlock->mUnknown0[0] = 1;
    for (i = 0; i < 5; i++) {
        pBlock->mUnknown40[i][0] = (short)pBlock->mUnknown216->mUnknown1040[i][0] << 8;
        pBlock->mUnknown40[i][1] = (short)pBlock->mUnknown216->mUnknown1040[i][1] << 8;
        pBlock->mUnknown40[i][2] = (short)pBlock->mUnknown216->mUnknown1040[i][2] << 8;
        int *pValues = pBlock->mUnknown100[i];
        pValues[0] = pValues[1] = pValues[2] = 0;
        pBlock->mUnknown160.mUnknown48[i * 3 + 0] = pBlock->mUnknown216->mUnknown1040[i][0];
        pBlock->mUnknown160.mUnknown48[i * 3 + 1] = pBlock->mUnknown216->mUnknown1040[i][1];
        pBlock->mUnknown160.mUnknown48[i * 3 + 2] = pBlock->mUnknown216->mUnknown1040[i][2];
    }
}
