/* The built-in system font: the font file image that FileInitErrorMessages in llfileio.c
   registers with the font renderer, so the disc error screens can draw text without loading
   a font from the disc. The bytes are the original asset and are not kept in Git: the build
   extracts them from the original executable into llFileioFont.inc. */

unsigned char _SystemFontData[12064] __attribute__((aligned(64))) = {
#include "llFileioFont.inc"
};
