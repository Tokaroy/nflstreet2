#ifndef ENGINE_DBMANAGER_H
#define ENGINE_DBMANAGER_H

/* Start-up request passed to DbManagerInit with the file name template.dat. */
struct DbManagerInitRequest_t {
    int mMode;
    int mSize;
    const char *mpName;
    int mCount;
};

/* The three words of the start-up request after its mode, read by DbManagerCreateGameDb. */
typedef struct DbManagerCreateArgs_t {
    int mUnknown0;
    char *mpUnknown4;
    int mUnknown8;
} DbManagerCreateArgs_t;

#ifdef __cplusplus
extern "C" {
#endif
int DbManagerInit(struct DbManagerInitRequest_t *pRequest);
int DbManagerCreateGameDb(DbManagerCreateArgs_t *p);
#ifdef __cplusplus
}
#endif

#endif
