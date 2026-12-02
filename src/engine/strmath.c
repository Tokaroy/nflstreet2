/* String to number conversion: atoi, used by the game to read numbers out of text. */

#include "engine/ctype.h"

#define CTYPE(c) ((gCtypeCharacterClasses + 1)[(unsigned char)(c)])

int atoi(const char *pString)
{
    int value = 0;
    int negative = 0;

    while (CTYPE(*pString) & 8) {
        pString++;
    }
    if (*pString == '+') {
        pString++;
    } else if (*pString == '-') {
        negative = 1;
        pString++;
    }
    while (CTYPE(*pString) & 4) {
        value *= 10;
        value += *pString++ - '0';
    }
    return negative ? -value : value;
}
