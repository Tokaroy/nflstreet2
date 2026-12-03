#ifndef GAME_PLYRCONTACTQUERY_H
#define GAME_PLYRCONTACTQUERY_H

struct PlyrInfo_t;

/* 64-byte stack block that PlyrContactQueryInit prepares before it is passed to
   PlyrContactRunQuery or PlyrContactRunTripleQuery. Only the members the reconstructed callers
   access are declared; the rest stays opaque. */
struct PlyrContactQuery_t {
    PlyrInfo_t *mpUnknown0;
    union {
        PlyrInfo_t *mpUnknown4;
        PlyrInfo_t *mpUnknown4Entries[7];
    };
    int mUnknown32;
    int mUnknown36;
    int mUnknown40;
    float mUnknown44;
    float mUnknown48;
    union {
        short mUnknown52;
        unsigned short mUnknown52Unsigned;
        unsigned char mBytes52[2];
    };
    unsigned char mUnknown54;
    unsigned char mUnknown55;
    unsigned char mUnknown56;
    unsigned char mUnknown57;
    unsigned char mUnknown58;
    unsigned char mUnknown59;
    unsigned char mUnknown60;
    char mUnknown61[3];
};

/* Parameter lists follow register use at the call sites only. */
extern "C" {
void PlyrContactQueryInit(PlyrContactQuery_t *pQuery);
int PlyrContactRunQuery(PlyrContactQuery_t *pQuery);
int PlyrContactRunTripleQuery(PlyrContactQuery_t *pQuery);
}

#endif
