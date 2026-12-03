#ifndef ENGINE_MBTOWC_R_H
#define ENGINE_MBTOWC_R_H

#include "engine/reent.h"
#include <stddef.h>

typedef unsigned short RuntimeWideChar_t;

#ifdef __cplusplus
extern "C" {
#endif

int _mbtowc_r(_reent *r, RuntimeWideChar_t *pwc, const char *s, size_t n, int *state);

#ifdef __cplusplus
}
#endif

#endif
