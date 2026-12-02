#ifndef ENGINE_CTYPE_H
#define ENGINE_CTYPE_H

/* Character case conversion. */
#ifdef __cplusplus
extern "C" {
#endif

extern const unsigned char gCtypeCharacterClasses[257];

int toupper(int c);

#ifdef __cplusplus
}
#endif

#endif
