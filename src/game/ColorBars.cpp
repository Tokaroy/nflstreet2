/* Colour bars: a code-less data file holding the eight SMPTE 75% colour bars as Y, Cb, Cr
   triples (ITU-R BT.601 video levels) - white, yellow, cyan, green, magenta, red, blue and
   black - the values a test pattern writes straight into the YCbCr external frame buffer.
   Nothing in the game reads the table. */

static int _ColorBars_aYCbCr[8][3] = {
    { 180, 128, 128 },
    { 162, 44, 142 },
    { 131, 156, 44 },
    { 112, 72, 58 },
    { 84, 184, 198 },
    { 65, 100, 212 },
    { 35, 212, 114 },
    { 16, 128, 128 },
};
