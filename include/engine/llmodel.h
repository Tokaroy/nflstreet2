#ifndef ENGINE_LLMODEL_H
#define ENGINE_LLMODEL_H

/* The model layer of src/engine/llmodel.c: model level-of-detail sets and swap-part states. */

typedef struct AnimSkeleton_t AnimSkeleton_t;

/* Per-level model record (0x34 bytes) embedded at +0x1C of ModelLod_t;
   ModelLodGetModel returns its address. */
typedef struct ModelLodModel_t {
    char mUnknown0[0x18];
    void *mpUnknown18;
    int mUnknown1C;
    char mUnknown20[0x14];
} ModelLodModel_t;

/* One level of detail of a model description (0x50 bytes). A list of them
   ends with an entry whose id is 0xFFFF. Ids above 50000 name models of the
   roster archive and are stored there as id - 50000. ModelLodLoad stores the
   loaded data at +0x18 and points +0x10 at the record at +0x1C (0 when the
   level has no model). */
typedef struct ModelLod_t {
    float mUnknown0;
    int mUnknown4;
    int mUnknown8;
    unsigned int mId;
    ModelLodModel_t *mpUnknown10;
    char mUnknown14[4];
    void *mpUnknown18;
    ModelLodModel_t mUnknown1C;
} ModelLod_t;

/* Model slot filled by ModelLodLoad: name, a, data or archive, level count
   and the level-of-detail list it was given. */
typedef struct ModelLodSet_t {
    const char *mpUnknown0;
    int mUnknown4;
    void *mpUnknown8;
    int mUnknownC;
    ModelLod_t *mpUnknown10;
} ModelLodSet_t;

#ifdef __cplusplus
extern "C" {
#endif
void ModelSwapSetState(void *p, int index, int value);
void ModelLodUnload(ModelLodSet_t *pObject);
int ModelLodSelectByBox(ModelLodSet_t *pObject, void *p);
ModelLodModel_t *ModelLodGetModel(ModelLodSet_t *pObject, int a);
void ModelLodLoad(ModelLodSet_t *pObject, ModelLod_t *pLods, const char *pName, int a,
                 void *pArchive, AnimSkeleton_t *pSkeleton, void **ppData, int c);
#ifdef __cplusplus
}
#endif

#endif
