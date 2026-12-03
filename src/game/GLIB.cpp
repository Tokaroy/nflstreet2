#include "game/Module.h"
#include <dolphin/gx/GXStruct.h>
#include "engine/llrender.h"

extern RenderBin_t RenderBin_GameDefs[16];

/* Parameter block passed to GlibInit, which copies all 44 bytes. */
struct GlibInitParams_t {
    int mUnknown0;
    int mUnknown4;
    int mUnknown8;
    int mUnknown12;
    int mUnknown16;
    int mUnknown20;
    unsigned char mUnknown24[2];
    GXColor mUnknown26;
    unsigned char mUnknown30[2];
    int mUnknown32;
    int mUnknown36;
    int mUnknown40;
};

extern "C" {

int GlibInit(GlibInitParams_t *pParams);
int GlibShutdown(void);
int GlibRenderInit(void);
int GlibRenderShutdown(void);
void GlibBinAllocList(void *pTable, int count);
void GlibRenderSetBinList(void *pTable, int count);
int GlibRenderGetBin(int index);
void GlibRenderSetDefaultBin(void);
}

static GlibInitParams_t sParams = { 640, 448, 0, 0, 0, 4, { 1 }, { 0 }, { 0 }, 0x100000, 1, 1 };
static void *sDependencies[] = { 0 };
GLIB gGLIB;

ModuleDependency *GLIB::GetDependencies() { return (ModuleDependency *)sDependencies; }
ModuleDependency *GLIB::GetLinks() { return 0; }
const char *GLIB::GetName() { return "GLIB"; }

int GLIB::Init()
{
    GlibInit(&sParams);
    GlibRenderInit();
    GlibBinAllocList(RenderBin_GameDefs, 16);
    GlibRenderSetBinList(RenderBin_GameDefs, 16);
    GlibRenderGetBin(14);
    GlibRenderSetDefaultBin();
    return 1;
}

int GLIB::Shutdown()
{
    GlibRenderShutdown();
    GlibShutdown();
    return 1;
}
