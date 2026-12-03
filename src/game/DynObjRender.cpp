/* Dynamic world objects (DYNAMIC_RENDER): shared model caches by tideRef
   name, drawing with facing cull and distance fade, child objects,
   animated palettes and scrolling UVs; crowd groups use it too. */
#include "game/DynObjRender.h"
#include "engine/viewport.h"
#include "engine/vptmanager.h"
#include "game/GameVpt.h"
#include "game/PlyrInfo.h"
#include "engine/texfile.h"
#include "engine/llmodel.h"
#include "game/LightTracker.h"
#include "game/UVScroll.h"
#include <string.h>
#include "game/fn_801D2B7C.h"
#include "game/ResLoad.h"
#include "game/Vec3Magnitude.h"
#include "game/SyncRandGetRange.h"
#include <dolphin/gx/GXStruct.h>
typedef float Mtx44[4][4];
#include <dolphin/os/OSCache.h>
#include <string.h>
#include <dolphin/gx/GXGeometry.h>
#include <dolphin/gx/GXTev.h>
#include <dolphin/gx/GXCull.h>
#include <dolphin/gx/GXPixel.h>
#include <dolphin/gx/GXLighting.h>
#include <dolphin/gx/GXTransform.h>

struct DynObjTexHeader { unsigned char mUnknown0[16]; unsigned short mUnknown10; };
struct DynObjMeshData { unsigned char mUnknown0[0x18]; UVScrollMesh mUnknown18; };
struct DynObjMeshRef { unsigned char mUnknown0[8]; DynObjMeshData *mpUnknown8; };
struct DynObjTexCursor { int mUnknown0; unsigned char *mpUnknown4; };
struct DynObjAsset;
struct DynObjGeometry { DynObjAsset *mpUnknown0; unsigned char mUnknown4[0xC]; DynObjTexCursor *mpUnknown10; };
struct DynObjModelData { DynObjAsset *mpUnknown0; unsigned char mUnknown4[0x6C]; DynObjMeshRef *mpUnknown70; };
struct DynObjModel { unsigned char mUnknown0[8]; DynObjModelData *mpUnknown8; unsigned char mUnknownC[0x10]; int mUnknown1C; };
struct DynObjAsset { unsigned char mUnknown0[0x11]; unsigned char mUnknown11; };
struct DynObjModelRef { DynObjGeometry *mpUnknown0; };
struct DynObjContext { unsigned int mUnknown0; DynObjModelRef *mpUnknown4; };

struct DynObjCache {
    DynObjAsset *mpUnknown0; DynObjContext mUnknown4;
    unsigned char mUnknownC[0x2C]; char mUnknown38[0x100];
    int mUnknown138; void *mpUnknown13C; int mUnknown140;
    DynObjTexHeader *mpUnknown144; void *mpUnknown148; DynObjTexLib mUnknown14C;
};
struct DynObjPacket {
    unsigned char mUnknown0[0xC]; DynObjModel *mpUnknownC;
    unsigned char mUnknown10[0x4C]; int mUnknown5C;
    unsigned char mUnknown60[4]; DynObjMeshRef *mpUnknown64; unsigned char mUnknown68[0x78]; void *mpUnknownE0;
    unsigned char mUnknownE4[4]; void *mpUnknownE8;
};
struct DynObjInstance {
    DynObjCache *mpUnknown0; DynObjContext mUnknown4;
    DynObjPacket mUnknownC; unsigned char mUnknownF8[4];
    unsigned char mUnknownFC[12]; LightTracker_t mUnknown108;
};
struct DynObjPose { unsigned char mUnknown0[8]; Vec3_t mUnknown8; unsigned char mUnknown14[0x4C]; Vec3_t mUnknown60; };
struct DynObjSkeletonRef { void *mpUnknown0; };
extern "C" {
extern void *gpReplay;
int ReplayIsShowing(void *);
void ConGetCurrentContext(void);
void MatSetStack(int); void MatPush(void); void MatPushUnit(void);
void MatPop(void); void MatMakeUnit(void); void MatLoad(Mtx44);
void MatTranslate(void *); void MatRotQuat(void *); void MatRotX(int);
void MatRotY(int); void MatStore(Mtx44);
void TMXform(int, void *); void TMXformSelect(int);
void TMModelResRelocate(void *); void TMModelBindModelRes(void *, void *);
void *TMModelResGetChunk(void *, unsigned int, void *);
void TMModelRemapMaterials(void *, void *); void TMModelRemapClusters(void *, void *);
void TMModelAllocChannels(void *); void TMModelFreeChannels(void *);
void TMMaterialListAllocDefs(void *, void *); void TMMaterialListFree(void *);
void TMMaterialListSelect(void *, int); void TMMaterialBindClut(unsigned int, int);
void TMRenderBindModel(ModelLodModel_t *); void TMRenderBindClusterObj(void *);
void TMRenderBindTexture(int, int, unsigned char *);
void TMRenderBindMaterialList(void *); void TMRenderSetBlendMode(int);
void TMRenderGeomSkinAll(void); void TMRenderGeomList(void *, int); void TMRenderGeomAll(void);
void TMTexLibLoad(DynObjTexLib *, int); void TMTexLibUnload(DynObjTexLib *);
void TMTexLibRegistryReset(void); void TMTexLibRegister(const char *, DynObjTexLib *);
int TMTexLibGetClut(DynObjTexLib *, unsigned int, int);
void ModelClusterInit(void *, int, int); void ModelClusterSetSkeleton(void *, void *); void ModelClusterFree(void *);
void ModelSwapSetState(void *, int, int); void ModelClusterBuildMatrices(void *, void *, void *, unsigned int);
void ModelPacketInit(DynObjPacket *, int); void ModelPacketFree(DynObjPacket *);
void ModelPacketSetModel(DynObjPacket *, DynObjContext *);
void ModelDrawContextInit(void *); void ModelDrawContextBegin(void *); void ModelDrawContextSetMatrix(void *, Mtx44, Mtx44);
int ModelDrawContextFinish(void *); void ModelDrawContextSetMode(void *, int); void ModelDrawContextSetClipFlags(void *, unsigned int);
void ModelPacketUpdateGeomList(DynObjPacket *); void ModelPacketDraw(void *, DynObjPacket *, int);
void ModelPacketSetClusterObj(DynObjPacket *, void *); void ModelPacketSetMaterialList(DynObjPacket *, int, DynObjContext *);
void ModelPacketSetMode(DynObjPacket *, int); unsigned int ModelProjectBBox(float *, void *, void *, void *);
void Vec3Mat33Mul(void *, void *); void Vec3Normalize(void *, void *); float Vec3DotProduct(void *, void *);
int ObjParseGetString(int, const char *, char *, int); void ObjParseRewind(int);
int ObjParseFindPath(int, const char *); int ObjParseFindChild(int, const char *);
void DynObjSetPartState(DynObj *, int, int);
int ResFindIndexByName(void *, const char *);
int DynObjIsFacingAway(DynObj *); int DynObjChildIsFacingAway(DynObjChild *);
int DynObjDrawChild(DynObjChild *, int);
}

static float _DynObj_afCullBox[8] = {-3.1f,-1.5f,-2.0f,0.0f,3.9f,1.5f,5.0f,0.0f};
static DynObjCache *_DynObj_apCaches[104];
static unsigned int _DynObj_uNumCaches = 0;

extern "C" {
/* Render the object and its child chain, sharing prepared model state
   within this draw and applying the optional distance fade. */
int DynObjDraw(DynObj *p, int arg)
{
    GXColor color = {255,255,255,255}; GXColor copy;
    unsigned char work[0x90]; Mtx44 m1, m2;
    DynObjInstance *s = p->mpUnknown12C;
    ConGetCurrentContext();
    DynObjModel *model = s->mUnknownC.mpUnknownC;
    int value = DynObjSetupLight(&s->mUnknown108,static_cast<LightSource_t *>(p->mpUnknown14C));
    copy=color; GXSetChanMatColor(GX_COLOR0,copy); GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0,GX_ENABLE,GX_SRC_REG,GX_SRC_REG,value,GX_DF_CLAMP,GX_AF_NONE);
    GXSetChanCtrl(GX_ALPHA0,GX_DISABLE,GX_SRC_REG,GX_SRC_REG,value,GX_DF_NONE,GX_AF_NONE);
    GXSetAlphaCompare(GX_GEQUAL, 16, GX_AOP_AND, GX_ALWAYS, 0); GXSetZCompLoc(GX_FALSE); GXSetZMode(GX_TRUE,GX_LEQUAL,GX_TRUE); GXSetCullMode(GX_CULL_FRONT);
    TMRenderSetBlendMode(2); MatSetStack(VptGetMatrixStack()); MatPush(); MatPushUnit();
    MatTranslate(&p->mUnknown4); MatRotQuat(&p->mUnknown18); MatRotX(0x400000);
    MatTranslate(&p->mUnknownB4); MatRotY(p->mUnknownCC); MatStore(m1);
    MatPop(); MatTranslate(&p->mUnknown4); MatRotQuat(&p->mUnknown18);
    MatRotX(0x400000); MatTranslate(&p->mUnknownB4); MatRotY(p->mUnknownCC);
    MatStore(m2); TMXform(0,m2); TMXformSelect(0);
    unsigned int flags=ModelProjectBBox(_DynObj_afCullBox,m1,0,0);
    if(DynObjIsFacingAway(p)) flags|=0x3F;
    p->mUnknown138=0;
    if(!(flags&0x3F)) {
        ModelDrawContextInit(work); ModelDrawContextSetClipFlags(work,flags&0xF2000); ModelDrawContextBegin(work);
        ModelDrawContextSetMatrix(work,m1,0); ModelDrawContextFinish(work); ModelDrawContextSetMode(work,0);
        if(!ReplayIsShowing(gpReplay)) ModelSwapSetState(&s->mUnknownC.mUnknown10[4],0,p->mUnknown13C);
        if(p->mUnknown140) {
            Vec3_t delta;
            void *viewport=VptManagerGetCurrentCamera(GameVpt::GetViewport());
            Vec3Sub(&delta,&p->mUnknown4,static_cast<unsigned char *>(viewport)+4);
            float distance=Vec3Magnitude(&delta);
            if(distance<=10.0f) color.a=255;
            else if(distance<=25.0f) color.a=(unsigned char)((float)(unsigned int)color.a*(1.0f-(distance-10.0f)*0.06666667f));
            else color.a=0;
            copy=color; GXSetChanMatColor(GX_COLOR0A0,copy);
        }
        s->mUnknownC.mUnknown5C=1;
        unsigned int enabled=ReplayIsShowing(gpReplay)?(p->mUnknownE8.mBytes[3]&4):(p->mUnknownE8.mBytes[3]&1);
        if(enabled) {
            if(p->mpUnknown130) {
                if(model->mpUnknown8->mpUnknown0->mUnknown11&8) {
                    TMRenderBindMaterialList(s->mUnknownC.mpUnknownE8); ModelPacketUpdateGeomList(&s->mUnknownC);
                    if(!p->mUnknown138) {
                        p->mUnknown138=1;
                        if(!s->mUnknownC.mpUnknownC->mUnknown1C) TMModelAllocChannels(s->mUnknownC.mpUnknownC);
                        TMRenderBindModel(reinterpret_cast<ModelLodModel_t *>(model));
                        TMRenderBindClusterObj(s->mUnknownC.mpUnknownE0); MatPush(); MatMakeUnit();
                        ModelClusterBuildMatrices(model,s->mUnknownFC,p->mpUnknownDC,0);
                        MatPop(); TMRenderGeomSkinAll();
                    }
                    GXSetCurrentMtx(GX_PNMTX0);GXLoadPosMtxImm(m2,GX_PNMTX0);GXLoadNrmMtxImm(m2,GX_PNMTX0);
                    GXSetNumTexGens(1);GXSetNumTevStages(1);GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
                    if(p->mUnknownE8.mWord&16) {
                        s->mUnknown4.mpUnknown4->mpUnknown0->mpUnknown10->mpUnknown4+=p->mUnknownFC*40;
                        TMRenderGeomAll();
                        s->mUnknown4.mpUnknown4->mpUnknown0->mpUnknown10->mpUnknown4-=p->mUnknownFC*40;
                    } else TMRenderGeomList(s->mUnknownC.mUnknown60,s->mUnknownC.mUnknown5C);
                } else {
                    p->mUnknown138=1;ModelClusterBuildMatrices(s->mUnknownC.mpUnknownC,s->mUnknownFC,p->mpUnknownDC,0);
                    ModelPacketDraw(work,&s->mUnknownC,0);
                }
            } else ModelPacketDraw(work,&s->mUnknownC,0);
        }
    }
    MatPop(); if(p->mpUnknown1E0)DynObjDrawChild(p->mpUnknown1E0,arg);
    GXSetCullMode(GX_CULL_NONE); return 0;
}
int DynObjFindCache(const char *name)
{
    for(int i=0;i<(int)_DynObj_uNumCaches;i++) if(!strcmp(name,_DynObj_apCaches[i]->mUnknown38))return i;
    return -1;
}
extern const Vec3_t _DynObj_vUpAxis={0.0f,1.0f,0.0f};
/* Cull frame-based geometry when its transformed axis dotted with the
   viewport-to-pose direction falls below -0.2. */
int DynObjIsFacingAway(DynObj *p)
{
    int result=0;
    if(p->mUnknownE8.mWord&16) {
        Vec3_t delta,axis=_DynObj_vUpAxis;
        void *viewport=VptManagerGetCurrentCamera(0);MatPushUnit();MatRotQuat(&p->mpUnknown1D8->mUnknown60);
        Vec3Mat33Mul(&axis,&axis);MatPop();
        Vec3Sub(&delta,&p->mpUnknown1D8->mUnknown8,static_cast<unsigned char *>(viewport)+4);
        Vec3Normalize(&delta,&delta);result=Vec3DotProduct(&delta,&axis)<-0.2f;
    }
    return result;
}
/* Apply the frame-geometry facing test using the child transform and
   its owner's enable flag. */
int DynObjChildIsFacingAway(DynObjChild *p)
{
    int result=0;
    if(p->mpUnknown50->mUnknownE8.mWord&16) {
        Vec3_t delta,axis=_DynObj_vUpAxis;
        void *viewport=VptManagerGetCurrentCamera(0);MatPushUnit();MatRotQuat(&p->mUnknown3C);
        Vec3Mat33Mul(&axis,&axis);MatPop();
        Vec3Sub(&delta,&p->mUnknown30,static_cast<unsigned char *>(viewport)+4);
        Vec3Normalize(&delta,&delta);result=Vec3DotProduct(&delta,&axis)<-0.2f;
    }
    return result;
}
/* Avoid reusing the owner's frame by choosing an adjacent index when
   the texture offers more than one frame. */
void DynObjChildPickFrame(DynObjChild *p,DynObj *owner)
{
    DynObjInstance *s=owner->mpUnknown12C;
    unsigned int index=SyncRandGetRange(1,s->mpUnknown0->mpUnknown144->mUnknown10);
    p->mUnknown6C=index;
    if((unsigned char)index==owner->mUnknownFC && s->mpUnknown0->mpUnknown144->mUnknown10>1) {
        p->mUnknown6C=index+1;
        if(p->mUnknown6C>=s->mpUnknown0->mpUnknown144->mUnknown10) p->mUnknown6C=index-1;
    }
}
/* Acquire the shared tideRef model cache and initialize this object's
   render packet, texture binding, and draw callback. */
void DynObjRenderInit(void *data,int handle,DynObj *p)
{
    char name[256],behavior[128];
    ObjParseGetString(handle,"tideRef",name,256);
    int index=DynObjFindCache(name),hasBehavior=0;
    p->mpUnknown12C=static_cast<DynObjInstance *>(fn_801D2B7C(0x110,0,0));
    memset(p->mpUnknown12C,0,0x110);
    DynObjInstance *s=p->mpUnknown12C;DynObjSkeletonRef *skel=p->mpUnknown130;
    ObjParseRewind(handle);ObjParseFindPath(handle,"render");
    if(ObjParseFindChild(handle,"clut"))hasBehavior=ObjParseGetString(handle,"tideRef",behavior,128);
    if(index!=-1) {s->mpUnknown0=_DynObj_apCaches[index];s->mpUnknown0->mUnknown138++;}
    else {
        _DynObj_apCaches[_DynObj_uNumCaches]=static_cast<DynObjCache *>(fn_801D2B7C(0x174,0,0));
        memset(_DynObj_apCaches[_DynObj_uNumCaches],0,0x174);
        s->mpUnknown0=_DynObj_apCaches[_DynObj_uNumCaches++];s->mpUnknown0->mUnknown138=1;
        strcpy(s->mpUnknown0->mUnknown38,name);s->mpUnknown0->mpUnknown13C=data;
        s->mpUnknown0->mUnknown140=ResFindIndexByName(data,name);
        s->mpUnknown0->mpUnknown0=reinterpret_cast<DynObjAsset *>(ResLoad(data,s->mpUnknown0->mUnknown140,1));
        if(s->mpUnknown0->mpUnknown0) {
            TMModelResRelocate(s->mpUnknown0->mpUnknown0);
            TMModelBindModelRes(&s->mpUnknown0->mUnknown4,s->mpUnknown0->mpUnknown0);
            if(!hasBehavior || !strcmp(behavior,"CUSTOM_BEHAVIOR")) {
                s->mpUnknown0->mpUnknown144=static_cast<DynObjTexHeader *>(TMModelResGetChunk(s->mpUnknown0->mpUnknown0,0x54657874,0));
                p->mUnknownFC=0;
            } else {
                p->mUnknownF4=ResFindIndexByName(data,behavior);
                s->mpUnknown0->mpUnknown144=reinterpret_cast<DynObjTexHeader *>(ResLoad(data,p->mUnknownF4,1));
                p->mUnknownFC=SyncRandGetRange(1,s->mpUnknown0->mpUnknown144->mUnknown10);
            }
            if(s->mpUnknown0->mpUnknown144)TMTexLibLoad(&s->mpUnknown0->mUnknown14C,reinterpret_cast<int>(s->mpUnknown0->mpUnknown144));
            s->mpUnknown0->mpUnknown148=TMModelResGetChunk(s->mpUnknown0->mpUnknown0,0x4D61746C,0);
            TMModelRemapMaterials(&s->mpUnknown0->mUnknown4,s->mpUnknown0->mpUnknown148);
        }
    }
    TMTexLibRegistryReset();TMTexLibRegister("model",&s->mpUnknown0->mUnknown14C);
    TMMaterialListAllocDefs(&s->mUnknown4,s->mpUnknown0->mpUnknown148);TMTexLibRegistryReset();
    if(strstr(p->mUnknown158,"CROWDGROUP"))ModelPacketInit(&s->mUnknownC,0x80);else ModelPacketInit(&s->mUnknownC,0x40);
    ModelPacketSetMaterialList(&s->mUnknownC,0,&s->mUnknown4);ModelPacketSetMode(&s->mUnknownC,8);
    ModelPacketSetModel(&s->mUnknownC,&s->mpUnknown0->mUnknown4);
    if(skel) {
        TMModelRemapClusters(&s->mpUnknown0->mUnknown4,skel->mpUnknown0);
        ModelClusterInit(s->mUnknownFC,0x100,1);ModelClusterSetSkeleton(s->mUnknownFC,skel->mpUnknown0);
        ModelPacketSetClusterObj(&s->mUnknownC,s->mUnknownFC);
    } else ModelClusterInit(s->mUnknownFC,0,1);
    DynObjSetPartState(p,0,0);p->mUnknownE8.mWord=1;
    if(ObjParseGetString(handle,"tideEnvMapRef",name,256))p->mUnknownE8.mWord=2;
    p->mUnknown14=DynObjDraw;LightTrackerReset(&s->mUnknown108);
}
void DynObjRenderShutdown(DynObj *p)
{
    DynObjInstance *s=p->mpUnknown12C;
    TMMaterialListFree(&s->mUnknown4);ModelClusterFree(s->mUnknownFC);ModelPacketFree(&s->mUnknownC);
    if(s->mUnknownC.mpUnknownC->mUnknown1C)TMModelFreeChannels(s->mUnknownC.mpUnknownC);
    s->mpUnknown0->mUnknown138--;
    if(s->mpUnknown0->mUnknown138<=0) {
        TMTexLibUnload(&s->mpUnknown0->mUnknown14C);
        ResUnLoad(s->mpUnknown0->mpUnknown13C,s->mpUnknown0->mUnknown140);
    }
    fn_801D2BD0(s);p->mpUnknown12C=0;
}
void DynObjCacheReset(void) {_DynObj_uNumCaches=0;memset(_DynObj_apCaches,0,sizeof(_DynObj_apCaches));}
void DynObjCacheFree(void)
{
    for(unsigned int i=0;i<_DynObj_uNumCaches;i++)fn_801D2BD0(_DynObj_apCaches[i]);
    memset(_DynObj_apCaches,0,sizeof(_DynObj_apCaches));_DynObj_uNumCaches=0;
}
void DynObjLoadAnimPal(void *data,DynObj *p)
{
    p->mpUnknown100=reinterpret_cast<DynObjTexHeader *>(ResLoad(data,p->mUnknownF4,1));
    TexMipmapRelocate(p->mpUnknown100);TMTexLibRegistryReset();
    TMTexLibLoad(&p->mUnknown104,reinterpret_cast<int>(p->mpUnknown100));
    p->mUnknownF8=p->mpUnknown100->mUnknown10;
}
void DynObjFreeAnimPal(DynObj *p)
{
    TMTexLibUnload(&p->mUnknown104);
    ResUnLoad(p->mpUnknownA8,p->mUnknownF4);
}
void DynObjSetAnimPalFrame(DynObj *p,int index)
{
    DynObjInstance *s=p->mpUnknown12C;
    int palette=TMTexLibGetClut(&p->mUnknown104,0xFF000000,index);
    TMMaterialListSelect(&s->mUnknownC.mUnknown10[0x44],0);TMMaterialBindClut(0xFF000000,palette);
}
void DynObjScrollUVs(DynObj *p, void *pScroll)
{
    UVScrollMesh *mesh=&p->mpUnknown12C->mUnknownC.mpUnknown64->mpUnknown8->mUnknown18;
    if(mesh->mType==4)UVScrollFloat(mesh,static_cast<UVScrollState *>(pScroll));else if(mesh->mType==3)UVScrollFixed(mesh,static_cast<UVScrollState *>(pScroll));
    DCFlushRange(mesh->mpData,mesh->mCount*mesh->mStride);
}
/* Render one child using its owner's shared model preparation, then
   continue through the child chain. */
int DynObjDrawChild(DynObjChild *p,int arg)
{
    DynObjInstance *s=p->mpUnknown50->mpUnknown12C;
    GXColor color={255,255,255,255},copy;unsigned char work[0x90];Mtx44 m1,m2;
    ConGetCurrentContext();DynObjModel *model=s->mUnknownC.mpUnknownC;int value=DynObjSetupLight(&p->mTracker60,static_cast<LightSource_t *>(p->mpUnknown58));
    copy=color;GXSetChanMatColor(GX_COLOR0,copy);GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0,GX_ENABLE,GX_SRC_REG,GX_SRC_REG,value,GX_DF_CLAMP,GX_AF_NONE);
    GXSetChanCtrl(GX_ALPHA0,GX_DISABLE,GX_SRC_REG,GX_SRC_REG,value,GX_DF_NONE,GX_AF_NONE);
    MatSetStack(VptGetMatrixStack());MatPushUnit();
    MatTranslate(&p->mUnknown30);MatRotQuat(&p->mUnknown3C);MatRotX(0x400000);
    MatTranslate(&p->mpUnknown50->mUnknownB4);MatRotY(p->mpUnknown50->mUnknownCC);MatStore(m1);
    MatPop();MatPush();MatTranslate(&p->mUnknown30);MatRotQuat(&p->mUnknown3C);
    MatRotX(0x400000);MatTranslate(&p->mpUnknown50->mUnknownB4);MatRotY(p->mpUnknown50->mUnknownCC);MatStore(m2);
    unsigned int flags=ModelProjectBBox(_DynObj_afCullBox,m1,0,0);if(DynObjChildIsFacingAway(p))flags|=0x3F;
    if(!(flags&0x3F)) {
        ModelDrawContextInit(work);ModelDrawContextSetClipFlags(work,flags&0xF2000);ModelDrawContextBegin(work);ModelDrawContextSetMatrix(work,m1,0);
        ModelDrawContextFinish(work);ModelDrawContextSetMode(work,0);s->mUnknownC.mUnknown5C=1;
        unsigned int enabled=ReplayIsShowing(gpReplay)?(p->mpUnknown50->mUnknownE8.mBytes[3]&4):(p->mpUnknown50->mUnknownE8.mBytes[3]&1);
        if(enabled) {
            if(model->mpUnknown8->mpUnknown0->mUnknown11&8) {
                ModelPacketUpdateGeomList(&s->mUnknownC);TMRenderBindMaterialList(s->mUnknownC.mpUnknownE8);
                if(!p->mpUnknown50->mUnknown138) {
                    p->mpUnknown50->mUnknown138=1;
                    if(!s->mUnknownC.mpUnknownC->mUnknown1C)TMModelAllocChannels(s->mUnknownC.mpUnknownC);
                    TMRenderBindModel(reinterpret_cast<ModelLodModel_t *>(model));TMRenderBindClusterObj(s->mUnknownC.mpUnknownE0);
                    MatPush();MatMakeUnit();ModelClusterBuildMatrices(model,s->mUnknownFC,p->mpUnknown50->mpUnknownDC,0);
                    MatPop();TMRenderGeomSkinAll();GXSetNumTexGens(1);GXSetNumTevStages(1);GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
                }
                GXSetCurrentMtx(GX_PNMTX0);GXLoadPosMtxImm(m2,GX_PNMTX0);GXLoadNrmMtxImm(m2,GX_PNMTX0);
                if(p->mpUnknown50->mUnknownE8.mWord&16) {
                    s->mUnknown4.mpUnknown4->mpUnknown0->mpUnknown10->mpUnknown4+=p->mUnknown6C*40;
                    TMRenderBindTexture(0,s->mUnknown4.mpUnknown4->mpUnknown0->mpUnknown10->mUnknown0,s->mUnknown4.mpUnknown4->mpUnknown0->mpUnknown10->mpUnknown4);
                    TMRenderGeomAll();
                    s->mUnknown4.mpUnknown4->mpUnknown0->mpUnknown10->mpUnknown4-=p->mUnknown6C*40;
                } else TMRenderGeomList(s->mUnknownC.mUnknown60,s->mUnknownC.mUnknown5C);
            } else {
                if(!p->mpUnknown50->mUnknown138) {
                    MatLoad(m2);p->mpUnknown50->mUnknown138=1;
                    ModelClusterBuildMatrices(s->mUnknownC.mpUnknownC,s->mUnknownFC,p->mpUnknown50->mpUnknownDC,0);
                }
                ModelPacketDraw(work,&s->mUnknownC,0);
            }
        }
    }
    MatPop();if(p->mpUnknown5C)DynObjDrawChild(p->mpUnknown5C,arg);
    GXSetCullMode(GX_CULL_NONE);return 0;
}
}
