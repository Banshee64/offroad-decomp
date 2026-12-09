/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0xC - 0x4];
    s32 unkC;
    u8 unk10[0x54 - 0x10];
    s32 progress;
    u8 unk58[0x5C - 0x58];
    float lateral;
    u8 unk60[0x2F4 - 0x60];
} Record80103BF0; /* 0x2F4 bytes */

extern u32 gTextFlags; /* text flags */
typedef struct {
    u32 flags;
    u32 image;
} QuadCommand;

extern QuadCommand gBlitCmd;
extern float gTextScale; /* text scale */
extern u32 gHudTexels;
extern s32 gNumRacers;
extern Record80103BF0 gRacers[];
extern void TextSetFont(s32);
extern void HudFillRect(s32, s32, s32, s32, s32);
extern void TextDrawChar(s32, s32, signed char);

/* Draw the progress strip: a background box, then one marker per record
   placed by its progress relative to `self` (within 16384 ahead or 32768
   behind, scaled differently each way) and its lateral offset (float
   0x5C). Records flagged 2 get a fixed marker; records flagged 1 are
   drawn with TextDrawChar using colour 52 - word 0xC. */
void HudDrawProgressStrip(s32 unused, Record80103BF0 *self)
{
    s32 i;
    s32 d;
    s32 x;
    Record80103BF0 *rec;

    TextSetFont(1);
    gBlitCmd.image = 0;
    gTextFlags |= 0xC;
    gTextScale = 0.6875f;
    HudFillRect(0, 16, 256, 64, 128);
    gBlitCmd.image = gHudTexels + 288;
    for (i = 0; i < gNumRacers; i++) {
        rec = &gRacers[i];
        if (rec->flags & 2) {
            HudFillRect(8, 45, 295, 6, 6);
            continue;
        }
        d = rec->progress - self->progress;
        if (d >= 0) {
            if (d > 16384) {
                continue;
            }
            d = (float)d * -0.00238037109f;
        } else {
            if (d < -32768) {
                continue;
            }
            d = (float)d * -0.00253295898f;
        }
        x = (s32)((rec->lateral - self->lateral) * 29.0f) + 48;
        d += 298;
        if (rec->flags & 1) {
            TextDrawChar(x, d, 52 - rec->unkC);
        } else {
            HudFillRect(13, x - 3, d - 3, 6, 6);
        }
    }
    TextSetFont(0);
}
