/* Position labels: the code-less file of a play-position label table (the one-letter and two-letter
   player position codes X, C, F, E, R, T, Z, Q, U, S, A, OP and DP, a second row of empty labels) and
   two text buffers. No kept code refers to any of it: the linker discarded the functions that used
   it, and only their data and literals remain. */

static char _PosLabel_szSlot[16] = "1-A";
static char _PosLabel_szRule[] = "------------------";

static char *_PosLabel_apNames[2][14] = {
    { "", "X", "C", "F", "E", "R", "T", "Z", "Q", "U", "S", "A", "OP", "DP" },
    { "", "", "", "", "", "", "", "", "", "", "", "", "", "" },
};
