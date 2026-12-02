#ifndef GAME_PLAYART_H
#define GAME_PLAYART_H

struct PlayBookPlay_t;

/* Database tags are word handles. Input and trailing context blocks are opaque
   at this API; PlayArtReadPositions reads the input's slot-byte representation. */
extern "C" {
void PlayArtReadPositions(int tag, void *input, void *play, int a, int b, signed char c, int group, int index);
void PlayArtReadRoutes(int tag, void *play, int a, int b, int group, int index);
void PlayArtBuild(int tag, PlayBookPlay_t *play, int a, int b, int c, int group, int index,
                  int first, unsigned char count, void *input);
void PlayArtStart(int mode);
void PlayArtSetFlip(signed char group, int value, int index);
}

#endif
