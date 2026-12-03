#ifndef GAME_ASSIGNPASSRECORD_H
#define GAME_ASSIGNPASSRECORD_H

/* Record whose address AssignPlayInfoGetPassRecord returns. Only the accessed fields are
   declared; the size is not established. */
struct AssignPassRecord_t {
    int mUnknown0;
    unsigned char mUnknown4;
    unsigned char mUnknown5;
    char mUnknown6[2];
    float mUnknown8;
    int mUnknown12;
};

extern "C" AssignPassRecord_t *AssignPlayInfoGetPassRecord(void);

#endif
