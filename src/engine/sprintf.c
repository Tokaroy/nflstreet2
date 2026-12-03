/* Formatted text output of the engine's C library: sprintf, snprintf and vsnprintf, which build
   the game's printed strings (labels, numbers, file names), and the integer, float, scientific,
   hex and string field writers vsnprintf uses for each conversion. */

#include <string.h>
#include <stdarg.h>


static char *_WriteInt(unsigned int value, char *pOut, char *pEnd, char pad, int width, int isSigned)
{
    char buf[16];
    int count = 0;
    int negative = 0;
    int i;

    if (isSigned) {
        negative = (int)value < 0;
        if (negative) {
            value = -value;
        }
    }
    do {
        buf[count++] = '0' + value - value / 10 * 10;
        value /= 10;
    } while (value);
    if (width) {
        // FAKEMATCH: the pad loop of for (i = width - negative - count; i > 0 && pOut < pEnd; i--)
        // written with a backward goto; without loop notes pOut's references are not loop-weighted,
        // so global-alloc gives value r3 before pOut as the target does. Same iterations and stores.
        i = width - negative - count;
        if (i > 0 && pOut < pEnd) {
        again:
            *pOut++ = pad;
            if (--i > 0 && pOut < pEnd) goto again;
        }
    }
    if (negative) {
        buf[count++] = '-';
    }
    while (--count >= 0 && pOut < pEnd) {
        *pOut++ = buf[count];
    }
    return pOut;
}

static char *_WriteFloat(float value, char *pOut, char *pEnd, int width, int precision)
{
    char buf[64];
    int count = 0;
    int negative;
    int digit;
    int i;
    float round;
    float fraction;
    float next;

    if (precision < 0) {
        precision = 6;
    }
    negative = value < 0.0f;
    if (negative) {
        value = -value;
    }
    round = 0.5f;
    for (i = 0; i < precision; i++) {
        round *= 0.1f;
    }
    value += round;
    fraction = value - (float)(int)value;
    do {
        next = value * 0.1f;
        buf[count++] = (int)(value - (float)((int)next * 10)) + '0';
        value = next;
    } while (value >= 1.0f);
    if (negative) {
        buf[count++] = '-';
    }
    if (width) {
        i = width - (precision + count + (precision != 0));
        for (; i > 0 && pOut < pEnd; i--) {
            *pOut++ = ' ';
        }
    }
    while (--count >= 0 && pOut < pEnd) {
        *pOut++ = buf[count];
    }
    if (precision && pOut < pEnd) {
        *pOut++ = '.';
        do {
            fraction *= 10.0f;
            digit = (int)fraction;
            *pOut++ = digit + '0';
            fraction -= (float)digit;
        } while (--precision && pOut < pEnd);
    }
    return pOut;
}

static char *_WriteSci(float value, char *pOut, char *pEnd, int width, int precision, int caseOffset, int isExponent)
{
    int exponent = 0;
    int negative;
    int expNegative;
    int digit;
    int length;
    float mantissa;

    if (precision < 0) {
        precision = 6;
    }
    negative = value < 0.0f;
    mantissa = value;
    if (negative) {
        mantissa = -mantissa;
    }
    if (mantissa != 0.0f) {
        if (!(mantissa < 10.0f)) {
            do {
                mantissa *= 0.1f;
                exponent++;
            } while (mantissa >= 10.0f);
        }
        if (!(mantissa >= 1.0f)) {
            do {
                mantissa *= 10.0f;
                exponent--;
            } while (mantissa < 1.0f);
        }
    }
    if (!isExponent && exponent >= -4 && exponent < precision) {
        return _WriteFloat(value, pOut, pEnd, width, precision);
    }
    expNegative = exponent < 0;
    if (expNegative) {
        exponent = -exponent;
    }
    if (precision) {
        length = precision + 6 + negative;
    } else {
        length = negative + 5;
    }
    width -= length;
    // FAKEMATCH: dead self-increment of length; the block boundary keeps the width subtraction apart from the pad test
    if (length) length++;
    while (width > 0 && pOut < pEnd) {
        *pOut++ = ' ';
    }
    if (negative) {
        *pOut++ = '-';
    }
    digit = (int)mantissa;
    *pOut++ = digit + '0';
    if (precision && pOut < pEnd) {
        *pOut++ = '.';
        mantissa -= (float)digit;
        do {
            mantissa *= 10.0f;
            digit = (int)mantissa;
            *pOut++ = digit + '0';
            mantissa -= (float)digit;
        } while (--precision && pOut < pEnd);
    }
    if (pOut + 4 < pEnd) {
        *pOut++ = 'e' + caseOffset;
        *pOut++ = expNegative ? '-' : '+';
        digit = exponent / 10;
        *pOut++ = digit + '0';
        exponent -= digit * 10;
        *pOut++ = exponent + '0';
    } else if (pOut < pEnd) {
        *pOut++ = 'e' + caseOffset;
        if (pOut < pEnd) {
            *pOut++ = expNegative ? '-' : '+';
            digit = exponent / 10;
            if (pOut < pEnd) {
                *pOut++ = digit + '0';
                exponent -= digit * 10;
                if (pOut < pEnd) {
                    *pOut++ = exponent + '0';
                }
            }
        }
    }
    return pOut;
}

static char *_WriteHex(unsigned int value, char *pOut, char *pEnd, int width, char pad, int caseOffset)
{
    char buf[16];
    int count = 0;
    char c;
    int i;

    do {
        c = (value & 0xF) | '0';
        if (c > '9') {
            c += 'a' - '9' - 1 + caseOffset;
        }
        buf[count++] = c;
        value >>= 4;
    } while (value);
    if (width) {
        for (i = width - count; i > 0 && pOut < pEnd; i--) {
            *pOut++ = pad;
        }
    }
    while (--count >= 0 && pOut < pEnd) {
        *pOut++ = buf[count];
    }
    return pOut;
}

static char *_WriteString(const char *pString, char *pOut, char *pEnd, int width, int precision, int leftAlign)
{
    int count = 0;
    int length;

    width = width < 0 ? -width : width;
    length = strlen(pString);
    if (!leftAlign) {
        for (; count < width - length; count++) {
            *pOut++ = ' ';
        }
    }
    while (*pString) {
        *pOut++ = *pString++;
        count++;
        if (pOut == pEnd) {
            break;
        }
    }
    if (leftAlign == 1) {
        for (; count < width; count++) {
            *pOut++ = ' ';
        }
    }
    return pOut;
}

int vsnprintf(char *pBuffer, int size, const char *pFormat, va_list args)
{
    char *pStart = pBuffer;
    char *pEnd = pStart + (size - 1);
    char c;
    int leftAlign;
    int width;
    int precision;
    int alt;
    int caseOffset;
    char pad;
    int length;

    if (pStart == NULL || size == 0 || pFormat == NULL) {
        return -1;
    }
    c = *pFormat++;
    while (c != 0 && pBuffer < pEnd) {
        leftAlign = 0;
        if (c == '%') {
            alt = 0;
            width = 0;
            precision = -1;
            pad = ' ';
            c = *pFormat++;
            if (c == '-') {
                leftAlign = 1;
                c = *pFormat++;
            }
            if (c == '0') {
                pad = '0';
                c = *pFormat++;
            }
            while ((unsigned int)(c - '0') <= 9) {
                width = width * 10 + c - '0';
                c = *pFormat++;
            }
            if (c == '.') {
                c = *pFormat++;
            }
            if (c == 'l') {
                c = *pFormat++;
            }
            if ((unsigned char)(c - '0') <= 9) {
                precision = c - '0';
                c = *pFormat++;
                while ((unsigned int)(c - '0') <= 9) {
                    precision = precision * 10 + c - '0';
                    c = *pFormat++;
                }
            }
            switch (c) {
            case 'h':
            case 'L':
            case 'l':
                c = *pFormat++;
                break;
            }
            caseOffset = 0;
            if (c >= 'A' && c <= 'Z') {
                caseOffset = 'A' - 'a';
            }
            switch (c) {
            case 'c':
                *pBuffer++ = va_arg(args, int);
                break;
            case 's': {
                const char *pString = va_arg(args, const char *);
                if (pString != NULL) {
                    pBuffer = _WriteString(pString, pBuffer, pEnd, width, precision, leftAlign);
                } else {
                    pBuffer = _WriteString("(null)", pBuffer, pEnd, width, precision, leftAlign);
                }
                break;
            }
            case 'u':
                alt = 1;
            case 'd':
            case 'i':
                alt = !alt;
                pBuffer = _WriteInt(va_arg(args, int), pBuffer, pEnd, pad, width, alt);
                break;
            case 'f':
                pBuffer = _WriteFloat(va_arg(args, double), pBuffer, pEnd, width, precision);
                break;
            case 'g':
            case 'G':
                alt = 1;
            case 'e':
            case 'E':
                alt = !alt;
                pBuffer = _WriteSci(va_arg(args, double), pBuffer, pEnd, width, precision, caseOffset, alt);
                break;
            case 'x':
            case 'X':
            case 'p':
                pBuffer = _WriteHex(va_arg(args, unsigned int), pBuffer, pEnd, width, pad, caseOffset);
                break;
            default:
                if (c != 0) {
                    *pBuffer++ = c;
                }
                break;
            }
        } else if (c != 0) {
            *pBuffer++ = c;
        }
        c = *pFormat++;
    }
    *pBuffer = 0;
    length = pBuffer - pStart;
    // FAKEMATCH: dead clear of pStart; its later last use makes cse keep pStart, not pBuffer, as the start
    // pointer's canonical register (the target's NULL test, end pointer and first loop test use it)
    pStart = NULL;
    return length;
}

int snprintf(char *pBuffer, int size, const char *pFormat, ...)
{
    va_list args;

    va_start(args, pFormat);
    return vsnprintf(pBuffer, size, pFormat, args);
}

int sprintf(char *pBuffer, const char *pFormat, ...)
{
    va_list args;

    va_start(args, pFormat);
    return vsnprintf(pBuffer, 2048, pFormat, args);
}
