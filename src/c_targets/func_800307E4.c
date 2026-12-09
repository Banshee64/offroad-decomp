/* kmc-flags: -g */
#include "offroad_types.h"
extern float gTextScale;   /* scale factor */
extern s32 gTextCellWidth;     /* x extent */
extern s32 gTextLineHeight;     /* y extent */
extern void TextDrawInt(s32, s32, void *);

/* Scale x/y by the extents times gTextScale, then call TextDrawInt. */
void TextDrawIntScaled(s32 x, s32 y, void * extra)
{
    TextDrawInt((s32)((float)x * ((float)gTextCellWidth * gTextScale)),
                  (s32)((float)y * ((float)gTextLineHeight * gTextScale)), extra);
}
