// FieldFx.cpp: field effects: step sequences and the field objects (divots, stars,
// ball marker, pass icons, field lines).


extern "C" void FieldFxSetIndex(int value)
{
    if (value > 41) {
        value = 41;
    }
    _FieldFx_iIndex = value;
    _FieldFx_bIndexSet = 1;
}

extern "C" void FieldFxClearIndex(void)
{
    _FieldFx_bIndexSet = 0;
}

extern "C" void StepSeqClear(StepSeq_t *p)
{
    memset(p, 0, sizeof(StepSeq_t));
}

extern "C" void StepSeqStart(StepSeq_t *p)
{
    if (p->mUnknown101 < p->mUnknown100) {
        StepSeqStep_t *pStep = &p->mSteps[p->mUnknown101];

        if (pStep->mpCallback0 != 0 && pStep->mpCallback0(pStep->mUnknown10) == 0) {
            p->mUnknown101++;
            StepSeqStart(p);
        }
    } else {
        p->mUnknown100 = 0;
    }
}

extern "C" void StepSeqUpdateStep(StepSeq_t *p)
{
    if (p->mUnknown101 < p->mUnknown100) {
        StepSeqStep_t *pStep = &p->mSteps[p->mUnknown101];

        if (pStep->mpCallback4 != 0 && pStep->mpCallback4(pStep->mUnknown10) == 0) {
            StepSeqEndStep(p);
            p->mUnknown101++;
            StepSeqStart(p);
        }
    } else {
        p->mUnknown100 = 0;
    }
}

extern "C" void StepSeqEndStep(StepSeq_t *p)
{
    if (p->mUnknown101 < p->mUnknown100) {
        StepSeqStep_t *pStep = &p->mSteps[p->mUnknown101];

        if (pStep->mpCallback8 != 0) {
            pStep->mpCallback8(pStep->mUnknown10);
        }
    } else {
        p->mUnknown100 = 0;
    }
}

extern "C" void StepSeqUpdate(StepSeq_t *p, float dt)
{
    if (p->mUnknown100 != 0) {
        StepSeqStep_t *pStep = &p->mSteps[p->mUnknown101];

        if (pStep->mUnknownC <= 0.0f) {
            StepSeqUpdateStep(p);
        } else {
            pStep->mUnknownC -= dt;
            if (pStep->mUnknownC > 0.0f) {
                StepSeqUpdateStep(p);
            } else {
                StepSeqEndStep(p);
                p->mUnknown101++;
                StepSeqStart(p);
            }
        }
    }
}

extern "C" StepSeqStep_t *StepSeqNewStep(StepSeq_t *p)
{
    StepSeqStep_t *pStep = &p->mSteps[p->mUnknown100];

    memset(pStep, 0, sizeof(StepSeqStep_t));
    return pStep;
}

extern "C" void StepSeqCommitStep(StepSeq_t *p)
{
    p->mUnknown100++;
}

extern "C" void FieldCreateObjects(int handle)
{
    DbFnigGetHomeTeam();
    FieldFxSetActive();
    DivotScatterRandom();
    PlyrStarInit((void *)handle);
    BallMarkerCreate(handle);
    ReplayCursorCreate(handle);
    PassIconsCreate((void *)handle);
    FieldFxSetIndex(0);
    FieldLinesCreate(handle);
    EffectDrawObjCreate(handle);
}

extern "C" void FieldDestroyObjects(int handle)
{
    DivotShutdown();
    FldObjRemoveObjType(handle);
    EnvObjRemoveObjType(handle);
    FieldFxClearActive();
    FieldFxClearIndex();
    FieldLinesDestroy();
    EffectDrawObjDestroy(handle);
    PlyrStarShutdown((void *)handle);
    BallMarkerDestroy(handle);
    ReplayCursorDestroy(handle);
    PassIconsDestroy((void *)handle);
}

extern "C" void FieldUpdateEffects(float dt)
{
    LightDirUpdate();
    EnvObjUpdateFades();
    EnvFogRefresh();
    FieldLinesUpdate();
    PlyrStarUpdate();
    BallMarkerUpdate();
    RouteArrowUpdateHighlights();
}

extern "C" void *FieldGetStaticsArchive(void)
{
    return gStaData.GetArchive();
}
