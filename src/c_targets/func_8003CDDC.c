/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gTrackSpriteKey;
extern s32 gTrackSpriteTimer;
extern s32 gFrameTicks;
extern float gTrackSpriteSlideY[];
extern float gTrackSpriteY;
extern s32 gTrackSprite;
extern void HudDrawSpriteScaled(s32, float, float);

/* Slide the track sprite in: step through the eight gTrackSpriteSlideY keys
 * every 10 ticks, interpolating gTrackSpriteY, then draw it with
 * HudDrawSpriteScaled. */
void HudDrawTrackSprite(void)
{
    u32 index = gTrackSpriteKey;
    s32 remaining = gTrackSpriteTimer - gFrameTicks;

    if (index < 8) {
        float from;
        float scale;
        float to;

        if (remaining <= 0) {
            remaining += 10;
            index++;
        }
        from = gTrackSpriteSlideY[index];
        scale = (float)remaining * 0.1f;
        to = gTrackSpriteSlideY[index + 1];
        gTrackSpriteTimer = remaining;
        gTrackSpriteKey = index;
        from -= to;
        gTrackSpriteY = to + from * scale + 10.0f;
    }
    HudDrawSpriteScaled(gTrackSprite, 0.0f, 0.0f);
}
