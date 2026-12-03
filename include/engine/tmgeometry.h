#ifndef ENGINE_TMGEOMETRY_H
#define ENGINE_TMGEOMETRY_H

/* Model geometry of the TM model library: the vertex attribute arrays, the display-list nodes and
   the geometry header (TMModel_t +8) whose flag word modelobj.c also tests. */

typedef struct TMGeomAttr_t {
    void *mpData;
    unsigned short mCount;
    unsigned char mType;
    unsigned char mStride;
    unsigned char mCompCount : 8;
    unsigned char mCompType : 8;
    unsigned char mFrac : 8;
    unsigned int mUnknownB : 3;
    unsigned int mbDelta : 1;
    unsigned char mDescType : 4;
} TMGeomAttr_t;

typedef struct TMGeomNode_t {
    void *mpData;
    unsigned short mDisplayListSize;
    short mMaterial;
    int mUnknown8;
    unsigned short mNumVerts;
    unsigned short mFirstAttr;
    unsigned char mNumAttrs;
    unsigned char mFlags;
    unsigned char mFormatIndex;
    unsigned char mUnknown13;
    unsigned char mNumLods;
    unsigned char mUnknown15;
    unsigned short mUnknown16;
} TMGeomNode_t;

typedef struct TMGeom_t {
    TMGeomNode_t *mpNodes;
    unsigned int mNumNodes;
    TMGeomAttr_t *mpAttrs;
    int mNumAttrs;
    unsigned int mFlags;
    void *mpUnknown14;
} TMGeom_t;

#endif
