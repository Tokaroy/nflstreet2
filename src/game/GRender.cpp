#include "game/Module.h"

extern "C" {
void GlibSyncFrame(void);
void ModelPassShadersInit(int);
void ModelPassShadersClear(void);
}

static void *sDependencies[] = { 0 };
GRender gGRender;

ModuleDependency *GRender::GetDependencies() { return (ModuleDependency *)sDependencies; }
ModuleDependency *GRender::GetLinks() { return 0; }
const char *GRender::GetName() { return "GRender"; }

int GRender::Init()
{
    ModelPassShadersInit(0);
    return 1;
}

int GRender::Shutdown()
{
    GlibSyncFrame();
    ModelPassShadersClear();
    return 1;
}
