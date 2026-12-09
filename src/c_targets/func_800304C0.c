/* kmc-flags: -g */
#include "offroad_types.h"
extern float gTextScale;   /* scale factor */
extern s32 gTextCellWidth;     /* x extent */
extern s32 gTextLineHeight;     /* y extent */
extern void TextDrawChar(s32, s32, signed char);

/* Scale x/y by the extents times gTextScale, then call TextDrawChar. */
void TextDrawCharScaled(s32 x, s32 y, signed char extra)
{
    TextDrawChar((s32)((float)x * ((float)gTextCellWidth * gTextScale)),
                  (s32)((float)y * ((float)gTextLineHeight * gTextScale)), extra);
}
