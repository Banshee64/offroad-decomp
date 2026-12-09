/* kmc-flags: -g */
#include "offroad_types.h"
extern char gTextBuf[2];
extern void TextDraw(s32, s32, char *);

/* Draw a single character at (x, y). */
void TextDrawChar(s32 x, s32 y, char c)
{
    char *text = gTextBuf;

    text[0] = c;
    text[1] = 0;
    TextDraw(x, y, text);
}
