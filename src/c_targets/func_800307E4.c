/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"
extern float gTextScale;   /* scale factor */

/* Scale x/y by the extents times gTextScale, then call TextDrawInt. */
void TextDrawIntScaled(s32 x, s32 y, s32 value)
{
    TextDrawInt((s32)((float)x * ((float)gTextCellWidth * gTextScale)),
                  (s32)((float)y * ((float)gTextLineHeight * gTextScale)), value);
}
