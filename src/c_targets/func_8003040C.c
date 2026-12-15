/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"
extern float gTextScale;   /* scale factor */

/* Scale x/y by the extents times gTextScale, then call TextDraw. */
void TextDrawScaled(s32 x, s32 y, void * extra)
{
    TextDraw((s32)((float)x * ((float)gTextCellWidth * gTextScale)),
                  (s32)((float)y * ((float)gTextLineHeight * gTextScale)), extra);
}
