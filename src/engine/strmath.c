/* String to number conversion: atoi, used by the game to read numbers out of text, and the float
   conversions atoff and atof, which nothing in the game calls and the linker discards. */

#include "engine/ctype.h"

#define CTYPE(c) ((gCtypeCharacterClasses + 1)[(unsigned char)(c)])

// FAKEMATCH: atoff's body is not recovered; this reconstruction gives its .rodata (the pow10 table,
// then 10.0f, the int-to-float bias and 0.1f) in the target's order.
float atoff(const char *pString)
{
    static const float pow10[17] = {
        1e-1f, 1e-2f, 1e-3f, 1e-4f, 1e-5f, 1e-6f, 1e-7f, 1e-8f, 1e-9f, 1e-10f, 1e-11f, 1e-12f,
        1e-13f, 1e-14f, 1e-15f, 1e-16f, 1e-17f
    };
    float value = 0.0f;
    int negative = 0;

    while (CTYPE(*pString) & 8) {
        pString++;
    }
    if (*pString == '-') {
        negative = 1;
        pString++;
    }
    while (CTYPE(*pString) & 4) {
        value = value * 10.0f + (float)(*pString++ - '0');
    }
    if (*pString == '.') {
        float scale = 0.1f;

        pString++;
        while (CTYPE(*pString) & 4) {
            value += (float)(*pString++ - '0') * scale;
            scale *= 0.1f;
        }
    }
    if (*pString == 'e' || *pString == 'E') {
        int exponent = 0;

        pString++;
        if (*pString == '-') {
            pString++;
            while (CTYPE(*pString) & 4) {
                exponent = exponent * 10 + (*pString++ - '0');
            }
            if (exponent > 0 && exponent <= 17) {
                value *= pow10[exponent - 1];
            }
        }
    }
    return negative ? -value : value;
}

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

double atof(const char *pString)
{
    return atoff(pString);
}
