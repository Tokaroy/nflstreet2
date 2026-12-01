// Surface.cpp: field surfaces and how they scale player turning, speed and
// acceleration, and the chance to slip.


extern "C" void SurfaceComputeFractions(LevelData_t *pLevel)
{
    unsigned int counts[14];
    unsigned int i;
    int kind;

    memset(counts, 0, sizeof(counts));
    for (i = 0; i < pLevel->mUnknown24; i++) {
        counts[pLevel->mUnknown28[i].mUnknown8]++;
    }
    for (kind = 0; kind < 14; kind++) {
        _Surface_afCoverage[kind] = (float)counts[kind] / (float)pLevel->mUnknown24;
    }
}

extern "C" float SurfaceScaleTurn(int index, float value)
{
    return value * _Surface_afTurnScale[index];
}

extern "C" float SurfaceScaleSpeed(int index, float value)
{
    return value * _Surface_afSpeedScale[index];
}

extern "C" float SurfaceScaleAccel(int index, float value)
{
    return value * _Surface_afAccelScale[index];
}

extern "C" float PlyrSurfaceScaleTurn(Object_80039F5C *p, float value)
{
    if (p->mpUnknown780 != 0) {
        value = SurfaceScaleTurn(PlyrGetSurface(p), value);
    }
    return value;
}

extern "C" float PlyrSurfaceScaleSpeed(Object_80039F5C *p, float value)
{
    if (p->mpUnknown780 != 0) {
        value = SurfaceScaleSpeed(PlyrGetSurface(p), value);
    }
    return value;
}

extern "C" float PlyrSurfaceScaleAccel(Object_80039F5C *p, float value)
{
    if (p->mpUnknown780 != 0) {
        value = SurfaceScaleAccel(PlyrGetSurface(p), value);
    }
    return value;
}

extern "C" float SurfaceScaleAverageSpeed(float value)
{
    float sum = 0.0f;
    int i;

    for (i = 0; i < 14; i++) {
        sum += _Surface_afCoverage[i] * _Surface_afSpeedScale[i];
    }
    return sum * value;
}

extern "C" float PlyrSurfaceGetMomentum(Object_80039F5C *p)
{
    float result = 0.0f;

    if (p->mpUnknown780 != 0) {
        int kind = PlyrGetSurface(p);

        result = _PlyrSurface_afMomentum[kind];
    }
    return result;
}

extern "C" float PlyrSurfaceGetSlipChance(Object_80039F5C *p, int index)
{
    int kind = PlyrGetSurface(p);
    float result;

    switch (p->mpState->mId) {
    case 35:
        result = _PlyrSurface_afSpinSlip[kind][index];
        break;
    case 34:
        result = _PlyrSurface_afJukeSlip[kind][index];
        break;
    case 36:
        result = _PlyrSurface_afMoveSlip[kind][index];
        break;
    case 20:
        result = _PlyrSurface_afCutSlip[kind][index];
        break;
    case 28:
        result = _PlyrSurface_afCatchSlip[kind][index];
        break;
    default:
        result = _PlyrSurface_afDefaultSlip[kind][index];
        break;
    }
    return result;
}

extern "C" int PlyrSurfaceTrySlip(Object_80039F5C *p)
{
    int result = 0;
    short *pRating = &p->mRatings[0];
    float chance = SyncRandGetFloat(0) * (1.0f / 255.0f);
    float value = chance * p->mRatings[0];

    if (GamebreakerIsAllowed(p->mIdBytes[2]) != 0) {
        int kind;

        switch (p->mpState->mId) {
        case 34:
            kind = 3;
            break;
        case 35:
            kind = 4;
            break;
        default:
            kind = 5;
            break;
        }
        if (value < PlyrSurfaceGetSlipChance(p, 0)) {
            PlyrContactSendCarrierAction(p, kind);
            result = 1;
        } else if (value < PlyrSurfaceGetSlipChance(p, 1)) {
            PlyrContactSendStumble(p, kind);
            result = 1;
        }
        if (result == 0 && (p->mpState->mId >= 34 && p->mpState->mId <= 36) && *pRating < _PlyrContact_iSlipRatingMax) {
            float roll = SyncRandGetFloat(0);
            value = *pRating * -_PlyrContact_fSlipFallChance / _PlyrContact_iSlipRatingMax + _PlyrContact_fSlipFallChance;
            if (roll < value) {
                PlyrContactSendCarrierAction(p, kind);
                result = 1;
            } else {
                value = *pRating * -_PlyrContact_fSlipStumbleChance / _PlyrContact_iSlipRatingMax + _PlyrContact_fSlipStumbleChance;
                if (roll < value) {
                    PlyrContactSendStumble(p, kind);
                    result = 1;
                }
            }
        }
    }
    return result;
}

extern "C" int PlyrSurfaceRollSlip(Object_80039F5C *p)
{
    int result = 0;
    float chance = SyncRandGetFloat(0) * (1.0f / 255.0f);
    float value = chance * p->mRatings[0];

    if (GamebreakerIsAllowed(p->mIdBytes[2]) != 0) {
        if (value < PlyrSurfaceGetSlipChance(p, 0)) {
            result = 1;
        } else if (value < PlyrSurfaceGetSlipChance(p, 1)) {
            result = 2;
        }
    }
    return result;
}

extern "C" int PlyrGetSurface(Object_80039F5C *p)
{
    if (p->mpUnknown780 == 0) {
        return 3;
    }
    return p->mpUnknown780->mSurface;
}
