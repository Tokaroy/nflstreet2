/* T3DB helper that packs a list of table/column literals into the 64-bit column references the
   query code works with. */

#include <stdio.h>
#include "engine/t3db.h"

void TDbUtilFillTableColRefsForTableColLits(TDbColLiteral_t *pLits, unsigned long long *pOut)
{
    unsigned char i = 0;

    do {
        pOut[i] = ((unsigned long long)pLits[i].mTableId << 32) | (unsigned int)pLits[i].mId;
    } while (pLits[i++].mId != -1);
}

/* The build date and the version of the T3DB library. */
const char *TDbUtilGetBuildDate(void)
{
    /* FAKEMATCH: the library returned __DATE__; its expansion at the original build is written out */
    return "Sep 16 2004";
}

char *TDbUtilGetVersion(void)
{
    static char _tDbVersion[10];

    sprintf(_tDbVersion, "%d.%d", 2, 0);
    return _tDbVersion;
}
