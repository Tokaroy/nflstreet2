/* Level lighting: picks the light scene and light colours for the current
   level (twelve sets) or for the front end and hands them to the engine's
   light code. */
#include "engine/lllight.h"

struct LightDirRecord;

extern "C" {
void LightDirSetFromLevel(LightDirRecord *pObject);
void LightDirRefreshFromLevel(LightDirRecord *pObject);
void LightDirSetOppositeLevelFlat(LightDirRecord *pObject);

void ModelObjSetLightParamsNop(void *p);
void ModelObjSetLightColorsNop(void *p);
int StadiumGetVenue(void);

void LevelLightsInit(void);
void LevelLightsSelect(int id);
void LevelLightsSelectFrontEnd(void);
void LevelLightsApplyColors(void);
}

static LLLight_t _LevelLights_FrontEndLights[8] = {
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {1, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.77084f, 0.3461f, -0.5348f}, {1.0f, 1.0f, 1.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {-0.1f, -0.27903f, -0.27565f}, {1.0f, 1.0f, 1.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {-0.99498f, -0.09999f, 0.0f}, {1.0f, 1.0f, 1.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {-0.3f, -0.2f, -0.5f}, {0.6f, 0.6f, 0.6f, 0.6f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {-1.0f, 1.0f, -1.0f}, {1.7f, 1.7f, 1.7f, 1.7f}, 0, {0.0f, 0.0f, 0.0f}},
    {4, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirRefreshFromLevel, {0.0f, 0.0f, 0.0f}}
};

static LLLightSetRef_t _LevelLights_FrontEndSets[6][5] = {
    {
        {2, {100.0f, 100.0f, 100.0f, 0.0f}},
        {3, {120.0f, 120.0f, 150.0f, 0.0f}},
        {4, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {30.0f, 30.0f, 30.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {50.0f, 50.0f, 50.0f, 0.0f}},
        {3, {50.0f, 50.0f, 50.0f, 0.0f}},
        {4, {250.0f, 250.0f, 250.0f, 0.0f}},
        {1, {30.0f, 30.0f, 30.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {0.0f, 0.0f, 0.0f, 0.0f}},
        {3, {0.0f, 0.0f, 0.0f, 0.0f}},
        {4, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {1, {0.5f, 0.5f, 1.0f, -0.5f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {200.0f, 200.0f, 200.0f, 0.0f}},
        {3, {50.0f, 50.0f, 50.0f, 0.0f}},
        {4, {80.0f, 80.0f, 80.0f, 0.0f}},
        {1, {30.0f, 30.0f, 30.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {100.0f, 100.0f, 100.0f, 0.0f}},
        {3, {120.0f, 120.0f, 150.0f, 0.0f}},
        {4, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {30.0f, 30.0f, 30.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    }
};

static LLLightScene_t _LevelLights_FrontEndScene = {
    8, _LevelLights_FrontEndLights, 6, (char *)_LevelLights_FrontEndSets, 1,
    {
        {2, {0.0f, 0.0f, 0.0f, 0.25f}, 0, 150.0f, 0.7f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f}
    },
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0.0f, 0.0f}
};

static float _LevelLights_afLevelColors[25] = {
    128.0f, 128.0f, 128.0f, 0.0f, 64.0f,
    64.0f, 64.0f, 0.0f, 80.0f, 80.0f,
    80.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    128.0f, -0.557f, 0.557f, 0.557f, 0.557f,
    0.557f, -0.557f, 0.0f, -0.777f, 0.777f
};

static float _LevelLights_afFrontEndColors[25] = {
    128.0f, 128.0f, 128.0f, 0.0f, 64.0f,
    64.0f, 64.0f, 0.0f, 80.0f, 80.0f,
    80.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    128.0f, -0.557f, 0.557f, 0.557f, 0.557f,
    0.557f, -0.557f, 0.0f, -0.777f, 0.777f
};

static LLLight_t _LevelLights_Level0Lights[8] = {
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {1, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.7071f, 0.0f, 0.7071f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetFromLevel, {0.0f, 0.0f, 0.0f}},
    {2, {0.44721f, 0.89442f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {4, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirRefreshFromLevel, {0.0f, 0.0f, 0.0f}}
};

static LLLightSetRef_t _LevelLights_Level0Sets[6][5] = {
    {
        {2, {10.0f, 5.0f, 10.0f, 0.0f}},
        {3, {70.0f, 60.0f, 40.0f, 0.0f}},
        {4, {25.0f, 15.0f, 25.0f, 0.0f}},
        {1, {25.0f, 40.0f, 40.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {10.0f, 30.0f, 35.0f, 0.0f}},
        {3, {130.0f, 130.0f, 75.0f, 0.0f}},
        {4, {0.0f, 0.0f, 8.0f, 0.0f}},
        {1, {50.0f, 50.0f, 55.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 40.0f, 0.0f}},
        {3, {40.0f, 40.0f, 60.0f, 0.0f}},
        {4, {20.0f, 20.0f, 25.0f, 0.0f}},
        {1, {65.0f, 65.0f, 70.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {1, {0.5f, 0.5f, 1.0f, 1.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {35.0f, 35.0f, 35.0f, 0.0f}},
        {3, {35.0f, 35.0f, 35.0f, 0.0f}},
        {4, {15.0f, 15.0f, 20.0f, 0.0f}},
        {1, {40.0f, 40.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 40.0f, 0.0f}},
        {3, {40.0f, 40.0f, 60.0f, 0.0f}},
        {4, {20.0f, 20.0f, 25.0f, 0.0f}},
        {1, {65.0f, 65.0f, 70.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    }
};

static LLLightScene_t _LevelLights_Level0Scene = {
    8, _LevelLights_Level0Lights, 6, (char *)_LevelLights_Level0Sets, 1,
    {
        {1, {0.15f, 0.25f, 0.2f, 0.5f}, 3, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f}
    },
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0.0f, 0.0f}
};

static LLLight_t _LevelLights_Level3Lights[8] = {
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {1, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.9819f, 0.17742f, 0.06619f}, {1.0f, 1.0f, 1.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 0.0f}, (void (*)(LLLight_t *))LightDirSetFromLevel, {0.0f, 0.0f, 0.0f}},
    {2, {0.62469f, -0.78086f, 0.0f}, {1.0f, 1.0f, 1.0f, 0.0f}, (void (*)(LLLight_t *))LightDirSetOppositeLevelFlat, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {4, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirRefreshFromLevel, {0.0f, 0.0f, 0.0f}}
};

static LLLightSetRef_t _LevelLights_Level3Sets[6][5] = {
    {
        {2, {0.0f, 0.0f, 0.0f, 0.0f}},
        {3, {80.0f, 70.0f, 60.0f, 0.0f}},
        {4, {10.0f, 15.0f, 35.0f, 0.0f}},
        {1, {25.0f, 25.0f, 25.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 85.0f, 0.0f}},
        {3, {160.0f, 160.0f, 160.0f, 0.0f}},
        {4, {30.0f, 30.0f, 45.0f, 0.0f}},
        {1, {30.0f, 35.0f, 55.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 20.0f, 0.0f}},
        {3, {150.0f, 140.0f, 130.0f, 0.0f}},
        {4, {55.0f, 50.0f, 50.0f, 0.0f}},
        {1, {40.0f, 40.0f, 40.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {1, {0.5f, 0.5f, 1.0f, -10.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {15.0f, 15.0f, 15.0f, 0.0f}},
        {3, {100.0f, 95.0f, 90.0f, 0.0f}},
        {4, {50.0f, 50.0f, 50.0f, 0.0f}},
        {1, {40.0f, 40.0f, 40.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 20.0f, 0.0f}},
        {3, {150.0f, 140.0f, 130.0f, 0.0f}},
        {4, {55.0f, 50.0f, 50.0f, 0.0f}},
        {1, {40.0f, 40.0f, 40.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    }
};

static LLLightScene_t _LevelLights_Level3Scene = {
    8, _LevelLights_Level3Lights, 6, (char *)_LevelLights_Level3Sets, 1,
    {
        {1, {0.0f, 0.1f, 0.2f, 0.45f}, 3, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f}
    },
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0.0f, 0.0f}
};

static LLLight_t _LevelLights_Level1Lights[8] = {
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {1, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.04006f, 0.99726f, 0.06204f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetFromLevel, {0.0f, 0.0f, 0.0f}},
    {2, {0.73881f, 0.49028f, 0.46235f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {4, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirRefreshFromLevel, {0.0f, 0.0f, 0.0f}}
};

static LLLightSetRef_t _LevelLights_Level1Sets[6][5] = {
    {
        {2, {15.0f, 15.0f, 10.0f, 0.0f}},
        {3, {65.0f, 50.0f, 35.0f, 0.0f}},
        {4, {0.0f, 0.0f, 15.0f, 0.0f}},
        {1, {35.0f, 35.0f, 40.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {60.0f, 30.0f, 15.0f, 0.0f}},
        {3, {150.0f, 120.0f, 80.0f, 0.0f}},
        {4, {5.0f, 10.0f, 12.0f, 0.0f}},
        {1, {40.0f, 40.0f, 60.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 40.0f, 0.0f}},
        {3, {90.0f, 90.0f, 65.0f, 0.0f}},
        {4, {30.0f, 30.0f, 40.0f, 0.0f}},
        {1, {40.0f, 40.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {1, {0.5f, 0.5f, 1.0f, -0.5f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {5.0f, 5.0f, 5.0f, 0.0f}},
        {3, {110.0f, 105.0f, 100.0f, 0.0f}},
        {4, {25.0f, 25.0f, 29.0f, 0.0f}},
        {1, {40.0f, 40.0f, 40.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 40.0f, 0.0f}},
        {3, {90.0f, 90.0f, 65.0f, 0.0f}},
        {4, {30.0f, 30.0f, 40.0f, 0.0f}},
        {1, {40.0f, 40.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    }
};

static LLLightScene_t _LevelLights_Level1Scene = {
    8, _LevelLights_Level1Lights, 6, (char *)_LevelLights_Level1Sets, 1,
    {
        {1, {0.04f, 0.1f, 0.18f, 0.7f}, 3, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f}
    },
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0.0f, 0.0f}
};

static LLLight_t _LevelLights_Level4Lights[8] = {
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {1, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.44721f, 0.89442f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetFromLevel, {0.0f, 0.0f, 0.0f}},
    {2, {-0.97081f, 0.23517f, 0.04703f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {4, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirRefreshFromLevel, {0.0f, 0.0f, 0.0f}}
};

static LLLightSetRef_t _LevelLights_Level4Sets[6][5] = {
    {
        {2, {10.0f, 10.0f, 0.0f, 0.0f}},
        {3, {80.0f, 70.0f, 70.0f, 0.0f}},
        {4, {20.0f, 20.0f, 25.0f, 0.0f}},
        {1, {20.0f, 20.0f, 20.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {18.0f, 10.0f, 0.0f, 0.0f}},
        {3, {210.0f, 150.0f, 100.0f, 0.0f}},
        {4, {50.0f, 30.0f, 30.0f, 0.0f}},
        {1, {20.0f, 30.0f, 30.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {0.0f, 0.0f, 0.5f, 0.0f}},
        {3, {140.0f, 130.0f, 130.0f, 0.0f}},
        {4, {50.0f, 50.0f, 65.0f, 0.0f}},
        {1, {40.0f, 40.0f, 45.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {1, {0.5f, 0.5f, 1.0f, -0.5f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {5.0f, 5.0f, 15.0f, 0.0f}},
        {3, {160.0f, 150.0f, 115.0f, 0.0f}},
        {4, {40.0f, 40.0f, 50.0f, 0.0f}},
        {1, {30.0f, 30.0f, 35.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {0.0f, 0.0f, 0.5f, 0.0f}},
        {3, {140.0f, 130.0f, 130.0f, 0.0f}},
        {4, {50.0f, 50.0f, 65.0f, 0.0f}},
        {1, {40.0f, 40.0f, 45.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    }
};

static LLLightScene_t _LevelLights_Level4Scene = {
    8, _LevelLights_Level4Lights, 6, (char *)_LevelLights_Level4Sets, 1,
    {
        {1, {0.13f, 0.1f, 0.1f, 0.6f}, 3, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f}
    },
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0.0f, 0.0f}
};

static LLLight_t _LevelLights_Level2Lights[8] = {
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {1, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.7f, 0.5f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetFromLevel, {0.0f, 0.0f, 0.0f}},
    {2, {0.50387f, 0.86377f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetOppositeLevelFlat, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {4, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirRefreshFromLevel, {0.0f, 0.0f, 0.0f}}
};

static LLLightSetRef_t _LevelLights_Level2Sets[6][5] = {
    {
        {2, {20.0f, 20.0f, 20.0f, 0.0f}},
        {3, {40.0f, 40.0f, 50.0f, 0.0f}},
        {4, {40.0f, 40.0f, 45.0f, 0.0f}},
        {1, {20.0f, 25.0f, 35.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {20.0f, 20.0f, 20.0f, 0.0f}},
        {3, {80.0f, 80.0f, 90.0f, 0.0f}},
        {4, {15.0f, 15.0f, 25.0f, 0.0f}},
        {1, {40.0f, 40.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {35.0f, 30.0f, 20.0f, 0.0f}},
        {3, {120.0f, 100.0f, 60.0f, 0.0f}},
        {4, {30.0f, 30.0f, 25.0f, 0.0f}},
        {1, {60.0f, 60.0f, 65.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {1, {0.5f, 0.5f, 1.0f, -10.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {35.0f, 30.0f, 20.0f, 0.0f}},
        {3, {85.0f, 80.0f, 58.0f, 0.0f}},
        {4, {20.0f, 20.0f, 20.0f, 0.0f}},
        {1, {45.0f, 45.0f, 49.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {35.0f, 30.0f, 20.0f, 0.0f}},
        {3, {120.0f, 100.0f, 60.0f, 0.0f}},
        {4, {30.0f, 30.0f, 25.0f, 0.0f}},
        {1, {60.0f, 60.0f, 65.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    }
};

static LLLightScene_t _LevelLights_Level2Scene = {
    8, _LevelLights_Level2Lights, 6, (char *)_LevelLights_Level2Sets, 1,
    {
        {1, {0.06f, 0.025f, 0.005f, 0.65f}, 3, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f}
    },
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0.8f, 2.0f}
};

static LLLight_t _LevelLights_Level5Lights[8] = {
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {1, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {1.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetFromLevel, {0.0f, 0.0f, 0.0f}},
    {2, {0.7071f, 0.7071f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetOppositeLevelFlat, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {4, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirRefreshFromLevel, {0.0f, 0.0f, 0.0f}}
};

static LLLightSetRef_t _LevelLights_Level5Sets[6][5] = {
    {
        {2, {0.0f, 0.0f, 0.0f, 0.0f}},
        {3, {70.0f, 70.0f, 60.0f, 0.0f}},
        {4, {20.0f, 20.0f, 10.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {0.0f, 0.0f, 0.0f, 0.0f}},
        {3, {120.0f, 120.0f, 140.0f, 0.0f}},
        {4, {10.0f, 10.0f, 10.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 20.0f, 0.0f}},
        {3, {150.0f, 140.0f, 130.0f, 0.0f}},
        {4, {55.0f, 50.0f, 50.0f, 0.0f}},
        {1, {40.0f, 40.0f, 40.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {1, {0.5f, 0.5f, 1.0f, -10.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {40.0f, 40.0f, 40.0f, 0.0f}},
        {3, {125.0f, 125.0f, 120.0f, 0.0f}},
        {4, {25.0f, 25.0f, 30.0f, 0.0f}},
        {1, {30.0f, 30.0f, 30.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 20.0f, 0.0f}},
        {3, {150.0f, 140.0f, 130.0f, 0.0f}},
        {4, {55.0f, 50.0f, 50.0f, 0.0f}},
        {1, {40.0f, 40.0f, 40.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    }
};

static LLLightScene_t _LevelLights_Level5Scene = {
    8, _LevelLights_Level5Lights, 6, (char *)_LevelLights_Level5Sets, 1,
    {
        {1, {0.07f, 0.07f, 0.05f, 0.6f}, 3, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f}
    },
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0.0f, 0.0f}
};

static LLLight_t _LevelLights_Level6Lights[8] = {
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {1, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {-0.0448f, -0.99778f, 0.04907f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetFromLevel, {0.0f, 0.0f, 0.0f}},
    {2, {0.7071f, 0.7071f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {4, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirRefreshFromLevel, {0.0f, 0.0f, 0.0f}}
};

static LLLightSetRef_t _LevelLights_Level6Sets[6][5] = {
    {
        {2, {0.0f, 0.0f, 0.0f, 0.0f}},
        {3, {80.0f, 70.0f, 60.0f, 0.0f}},
        {4, {20.0f, 20.0f, 20.0f, 0.0f}},
        {1, {35.0f, 35.0f, 35.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {0.0f, 0.0f, 0.0f, 0.0f}},
        {3, {195.0f, 160.0f, 105.0f, 0.0f}},
        {4, {30.0f, 20.0f, 20.0f, 0.0f}},
        {1, {35.0f, 40.0f, 45.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {60.0f, 60.0f, 70.0f, 0.0f}},
        {3, {100.0f, 100.0f, 80.0f, 0.0f}},
        {4, {40.0f, 40.0f, 40.0f, 0.0f}},
        {1, {30.0f, 30.0f, 40.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {1, {0.5f, 0.5f, 1.0f, -10.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {35.0f, 35.0f, 40.0f, 0.0f}},
        {3, {100.0f, 90.0f, 68.0f, 0.0f}},
        {4, {20.0f, 20.0f, 25.0f, 0.0f}},
        {1, {20.0f, 25.0f, 25.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {60.0f, 60.0f, 70.0f, 0.0f}},
        {3, {100.0f, 100.0f, 80.0f, 0.0f}},
        {4, {40.0f, 40.0f, 40.0f, 0.0f}},
        {1, {30.0f, 30.0f, 40.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    }
};

static LLLightScene_t _LevelLights_Level6Scene = {
    8, _LevelLights_Level6Lights, 6, (char *)_LevelLights_Level6Sets, 1,
    {
        {1, {0.04f, 0.05f, 0.06f, 0.4f}, 3, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f}
    },
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0.0f, 0.0f}
};

static LLLight_t _LevelLights_Level9Lights[8] = {
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {1, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.03381f, 0.55362f, 0.83207f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetFromLevel, {0.0f, 0.0f, 0.0f}},
    {2, {0.98994f, 0.14142f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetOppositeLevelFlat, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {4, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirRefreshFromLevel, {0.0f, 0.0f, 0.0f}}
};

static LLLightSetRef_t _LevelLights_Level9Sets[6][5] = {
    {
        {2, {0.0f, 10.0f, 10.0f, 0.0f}},
        {3, {70.0f, 70.0f, 60.0f, 0.0f}},
        {4, {20.0f, 20.0f, 30.0f, 0.0f}},
        {1, {20.0f, 20.0f, 20.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 20.0f, 0.0f}},
        {3, {100.0f, 90.0f, 60.0f, 0.0f}},
        {4, {25.0f, 20.0f, 30.0f, 0.0f}},
        {1, {40.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 50.0f, 0.0f}},
        {3, {150.0f, 130.0f, 90.0f, 0.0f}},
        {4, {20.0f, 20.0f, 20.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {1, {0.0f, 0.5f, 2.0f, 0.5f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {20.0f, 20.0f, 30.0f, 0.0f}},
        {3, {150.0f, 120.0f, 80.0f, 0.0f}},
        {4, {10.0f, 10.0f, 12.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 50.0f, 0.0f}},
        {3, {150.0f, 130.0f, 90.0f, 0.0f}},
        {4, {20.0f, 20.0f, 20.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    }
};

static LLLightScene_t _LevelLights_Level9Scene = {
    8, _LevelLights_Level9Lights, 6, (char *)_LevelLights_Level9Sets, 1,
    {
        {1, {0.0f, 0.05f, 0.07f, 0.4f}, 3, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f}
    },
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0.0f, 0.0f}
};

static LLLight_t _LevelLights_Level7Lights[8] = {
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {1, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetFromLevel, {0.0f, 0.0f, 0.0f}},
    {2, {0.36537f, 0.93086f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetOppositeLevelFlat, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {4, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirRefreshFromLevel, {0.0f, 0.0f, 0.0f}}
};

static LLLightSetRef_t _LevelLights_Level7Sets[6][5] = {
    {
        {2, {0.0f, 0.0f, 0.0f, 0.0f}},
        {3, {60.0f, 60.0f, 45.0f, 0.0f}},
        {4, {20.0f, 20.0f, 15.0f, 0.0f}},
        {1, {35.0f, 35.0f, 40.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {10.0f, 10.0f, 10.0f, 0.0f}},
        {3, {160.0f, 150.0f, 160.0f, 0.0f}},
        {4, {30.0f, 30.0f, 20.0f, 0.0f}},
        {1, {25.0f, 40.0f, 35.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 50.0f, 0.0f}},
        {3, {150.0f, 130.0f, 90.0f, 0.0f}},
        {4, {20.0f, 20.0f, 20.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {1, {0.0f, 0.5f, 2.0f, 0.5f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {20.0f, 20.0f, 30.0f, 0.0f}},
        {3, {150.0f, 120.0f, 80.0f, 0.0f}},
        {4, {10.0f, 10.0f, 12.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 50.0f, 0.0f}},
        {3, {150.0f, 130.0f, 90.0f, 0.0f}},
        {4, {20.0f, 20.0f, 20.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    }
};

static LLLightScene_t _LevelLights_Level7Scene = {
    8, _LevelLights_Level7Lights, 6, (char *)_LevelLights_Level7Sets, 1,
    {
        {1, {0.05f, 0.07f, 0.07f, 0.4f}, 3, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f}
    },
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0.0f, 0.0f}
};

static LLLight_t _LevelLights_Level8Lights[8] = {
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {1, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetFromLevel, {0.0f, 0.0f, 0.0f}},
    {2, {0.7071f, 0.7071f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetOppositeLevelFlat, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {4, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirRefreshFromLevel, {0.0f, 0.0f, 0.0f}}
};

static LLLightSetRef_t _LevelLights_Level8Sets[6][5] = {
    {
        {2, {5.0f, 5.0f, 10.0f, 0.0f}},
        {3, {60.0f, 50.0f, 40.0f, 0.0f}},
        {4, {25.0f, 25.0f, 15.0f, 0.0f}},
        {1, {30.0f, 30.0f, 30.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {50.0f, 40.0f, 30.0f, 0.0f}},
        {3, {150.0f, 150.0f, 100.0f, 0.0f}},
        {4, {25.0f, 25.0f, 20.0f, 0.0f}},
        {1, {30.0f, 20.0f, 15.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 50.0f, 0.0f}},
        {3, {150.0f, 130.0f, 90.0f, 0.0f}},
        {4, {20.0f, 20.0f, 20.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {1, {0.0f, 0.5f, 2.0f, 0.5f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {20.0f, 20.0f, 30.0f, 0.0f}},
        {3, {150.0f, 120.0f, 80.0f, 0.0f}},
        {4, {10.0f, 10.0f, 12.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 50.0f, 0.0f}},
        {3, {150.0f, 130.0f, 90.0f, 0.0f}},
        {4, {20.0f, 20.0f, 20.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    }
};

static LLLightScene_t _LevelLights_Level8Scene = {
    8, _LevelLights_Level8Lights, 6, (char *)_LevelLights_Level8Sets, 1,
    {
        {1, {0.1f, 0.03f, 0.02f, 0.45f}, 3, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f}
    },
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0.0f, 0.0f}
};

static LLLight_t _LevelLights_Level10Lights[8] = {
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {1, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetFromLevel, {0.0f, 0.0f, 0.0f}},
    {2, {0.95782f, -0.28734f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetOppositeLevelFlat, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {4, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirRefreshFromLevel, {0.0f, 0.0f, 0.0f}}
};

static LLLightSetRef_t _LevelLights_Level10Sets[6][5] = {
    {
        {2, {0.0f, 0.0f, 0.0f, 0.0f}},
        {3, {100.0f, 100.0f, 80.0f, 0.0f}},
        {4, {50.0f, 50.0f, 70.0f, 0.0f}},
        {1, {35.0f, 40.0f, 55.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {0.0f, 0.0f, 0.0f, 0.0f}},
        {3, {130.0f, 110.0f, 70.0f, 0.0f}},
        {4, {0.0f, 10.0f, 10.0f, 0.0f}},
        {1, {30.0f, 30.0f, 35.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 50.0f, 0.0f}},
        {3, {150.0f, 130.0f, 90.0f, 0.0f}},
        {4, {20.0f, 20.0f, 20.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {1, {0.0f, 0.5f, 2.0f, 0.5f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {20.0f, 20.0f, 30.0f, 0.0f}},
        {3, {150.0f, 120.0f, 80.0f, 0.0f}},
        {4, {10.0f, 10.0f, 12.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 50.0f, 0.0f}},
        {3, {150.0f, 130.0f, 90.0f, 0.0f}},
        {4, {20.0f, 20.0f, 20.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    }
};

static LLLightScene_t _LevelLights_Level10Scene = {
    8, _LevelLights_Level10Lights, 6, (char *)_LevelLights_Level10Sets, 1,
    {
        {1, {0.0f, 0.07f, 0.05f, 0.6f}, 3, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f}
    },
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0.0f, 0.0f}
};

static LLLight_t _LevelLights_Level11Lights[8] = {
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {1, {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {1.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {2, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetFromLevel, {0.0f, 0.0f, 0.0f}},
    {2, {0.7071f, 0.7071f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirSetOppositeLevelFlat, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {0, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, 0, {0.0f, 0.0f, 0.0f}},
    {4, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f, 1.0f, 1.0f}, (void (*)(LLLight_t *))LightDirRefreshFromLevel, {0.0f, 0.0f, 0.0f}}
};

static LLLightSetRef_t _LevelLights_Level11Sets[6][5] = {
    {
        {2, {20.0f, 10.0f, 8.0f, 0.0f}},
        {3, {120.0f, 100.0f, 80.0f, 0.0f}},
        {4, {30.0f, 20.0f, 10.0f, 0.0f}},
        {1, {25.0f, 25.0f, 30.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {60.0f, 30.0f, 30.0f, 0.0f}},
        {3, {150.0f, 130.0f, 110.0f, 0.0f}},
        {4, {20.0f, 20.0f, 30.0f, 0.0f}},
        {1, {45.0f, 45.0f, 60.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 50.0f, 0.0f}},
        {3, {150.0f, 130.0f, 90.0f, 0.0f}},
        {4, {20.0f, 20.0f, 20.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {1, {0.0f, 0.5f, 2.0f, 0.5f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}},
        {1, {128.0f, 128.0f, 128.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {20.0f, 20.0f, 30.0f, 0.0f}},
        {3, {150.0f, 120.0f, 80.0f, 0.0f}},
        {4, {10.0f, 10.0f, 12.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    },
    {
        {2, {30.0f, 30.0f, 50.0f, 0.0f}},
        {3, {150.0f, 130.0f, 90.0f, 0.0f}},
        {4, {20.0f, 20.0f, 20.0f, 0.0f}},
        {1, {45.0f, 45.0f, 50.0f, 128.0f}},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}}
    }
};

static LLLightScene_t _LevelLights_Level11Scene = {
    8, _LevelLights_Level11Lights, 6, (char *)_LevelLights_Level11Sets, 1,
    {
        {1, {0.07f, 0.05f, 0.07f, 0.6f}, 3, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f},
        {0, {0.0f, 0.0f, 0.0f, 0.0f}, 0, 0.0f, 0.0f}
    },
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0.0f, 0.0f}
};

static int _LevelLights_iCurrent = -1;
static char *_LevelLights_pColors = 0;

extern "C" {

void LevelLightsInit(void)
{
    LevelLightsSelect(StadiumGetVenue());
}

void LevelLightsSelect(int id)
{
    switch (id) {
    case 0:
        LLLightSetScene(&_LevelLights_Level0Scene);
        _LevelLights_iCurrent = id;
        break;
    case 2:
        LLLightSetScene(&_LevelLights_Level2Scene);
        _LevelLights_iCurrent = 1;
        break;
    case 3:
        LLLightSetScene(&_LevelLights_Level3Scene);
        _LevelLights_iCurrent = 2;
        break;
    case 1:
        LLLightSetScene(&_LevelLights_Level1Scene);
        _LevelLights_iCurrent = 3;
        break;
    case 4:
        LLLightSetScene(&_LevelLights_Level4Scene);
        _LevelLights_iCurrent = id;
        break;
    case 5:
        LLLightSetScene(&_LevelLights_Level5Scene);
        _LevelLights_iCurrent = id;
        break;
    case 6:
        LLLightSetScene(&_LevelLights_Level6Scene);
        _LevelLights_iCurrent = id;
        break;
    case 9:
        LLLightSetScene(&_LevelLights_Level9Scene);
        _LevelLights_iCurrent = 9;
        break;
    case 7:
        LLLightSetScene(&_LevelLights_Level7Scene);
        _LevelLights_iCurrent = id;
        break;
    case 8:
        LLLightSetScene(&_LevelLights_Level8Scene);
        _LevelLights_iCurrent = id;
        break;
    case 10:
        LLLightSetScene(&_LevelLights_Level10Scene);
        _LevelLights_iCurrent = id;
        break;
    case 11:
        LLLightSetScene(&_LevelLights_Level11Scene);
        _LevelLights_iCurrent = id;
        break;
    }
    _LevelLights_pColors = (char *)_LevelLights_afLevelColors;
    LevelLightsApplyColors();
}

void LevelLightsSelectFrontEnd(void)
{
    _LevelLights_pColors = (char *)_LevelLights_afFrontEndColors;
    LLLightSetScene(&_LevelLights_FrontEndScene);
    _LevelLights_iCurrent = 0;
    LevelLightsApplyColors();
}

void LevelLightsApplyColors(void)
{
    ModelObjSetLightParamsNop(_LevelLights_pColors + 64);
    ModelObjSetLightColorsNop(_LevelLights_pColors);
}

}
