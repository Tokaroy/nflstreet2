#ifndef ENGINE_DBMODULES_H
#define ENGINE_DBMODULES_H
struct SaveStreamOps_t;
#ifdef __cplusplus
extern "C" {
#endif
int DbThcdSetLineups(int a, int *b, int c, int *d, int e);
int DbUslpFillSlots(int a, int b, int c, void *pPairs, int mode);
int DbEvasLoad(void);
int DbEvasUnload(void);
int DbEvasSaveStream(void *pTarget, struct SaveStreamOps_t *pOps);
int DbUserGetId(int index);
#ifdef __cplusplus
}
#endif
#endif
