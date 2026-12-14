/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern char gTextNumBuf[16];
extern s32 StrLen(char *);
extern void StrCopy(char *, char *), TextPrependDigits(char **, s32);
/* Format value followed by suffix into the end of gTextNumBuf ("0" when
 * value <= 0); returns the start of the text. */
char *TextFormatIntSuffix(s32 value, char *suffix)
{
    char *text;
    char * result;
    s32 length = StrLen(suffix);
    text = gTextNumBuf + 15 - length;
    StrCopy(text, suffix);
    if (value <= 0) {
        *--text = '0';
    } else {
        TextPrependDigits(&text, value);
    }
    result = text;
    return result;
}
