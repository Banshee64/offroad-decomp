/* kmc-flags: -g */
#include "offroad_draw.h"
#include "offroad_racer.h"

extern u32 gTextFlags; /* text flags */

extern DrawBlit gBlitCmd;
extern float gTextScale; /* text scale */
extern u32 gHudPaletteBase;
extern s32 gNumRacers;
extern Racer gRacers[];
extern void TextSetFont(s32);
extern void HudFillRect(s32, s32, s32, s32, s32);
extern void TextDrawChar(s32, s32, signed char);

/* Draw the progress strip: a background box, then one marker per racer
   placed by its progress relative to `self` (within 16384 ahead or 32768
   behind, scaled differently each way) and its road position difference.
   Racers flagged 2 get a fixed marker; human racers (flag 1) are drawn with
   TextDrawChar as character 52 - slot, the others as small boxes. */
void HudDrawProgressStrip(s32 unused, Racer *self)
{
    s32 i;
    s32 delta;
    s32 x;
    Racer *other;

    TextSetFont(1);
    gBlitCmd.palette = 0;
    gTextFlags |= 0xC;
    gTextScale = 0.6875f;
    HudFillRect(0, 16, 256, 64, 128);
    gBlitCmd.palette = gHudPaletteBase + 288;
    for (i = 0; i < gNumRacers; i++) {
        other = &gRacers[i];
        if (other->flags & 2) {
            HudFillRect(8, 45, 295, 6, 6);
            continue;
        }
        delta = other->progress - self->progress;
        if (delta >= 0) {
            if (delta > 16384) {
                continue;
            }
            delta = (float)delta * -0.00238037109f;
        } else {
            if (delta < -32768) {
                continue;
            }
            delta = (float)delta * -0.00253295898f;
        }
        x = (s32)((other->roadPos - self->roadPos) * 29.0f) + 48;
        delta += 298;
        if (other->flags & 1) {
            TextDrawChar(x, delta, 52 - other->slot);
        } else {
            HudFillRect(13, x - 3, delta - 3, 6, 6);
        }
    }
    TextSetFont(0);
}
