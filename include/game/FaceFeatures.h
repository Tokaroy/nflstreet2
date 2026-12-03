#ifndef GAME_FACEFEATURES_H
#define GAME_FACEFEATURES_H

struct FMCAPPORTValues;
struct PlayerCursor;

/* 40-byte block filled by PlayerDbGetFaceFeatures and read by FaceMorphIsAllowed. */
struct FaceFeatures_t {
    int mUnknown0[10];
};

extern "C" {
void FaceMorphBuildWeights(FaceFeatures_t *pBlock, FMCAPPORTValues *pValues);
int FaceMorphIsAllowed(FaceFeatures_t *pBlock);
void PlayerLookSetFeatures(int index, FaceFeatures_t *pBlock);
void PlayerLookGetFeatures(int index, FaceFeatures_t *pBlock);
void PlayerDbGetFaceFeatures(PlayerCursor *pObject, FaceFeatures_t *pBlock);
void PlayerDbSetFaceFeatures(PlayerCursor *pObject, FaceFeatures_t *pBlock);
}

#endif
