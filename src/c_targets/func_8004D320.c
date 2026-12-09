/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

extern s32 gSpritePingPongFrame;
extern s32 gFrameTicks;
extern s32 gSpriteQuadOffsetS;
extern s32 gSpriteSrcY;
extern s32 gSpriteFrameTimer;
extern s32 gSpriteFrameReverse;

/* Animate a 3-frame ping-pong sprite: frame gSpritePingPongFrame selects the
   source offsets (x 86 per odd frame, y 82 per frame pair), advancing
   every 6 ticks and reversing direction at the ends. */
void SpritePingPongStep(void)
{
    s32 frame = gSpritePingPongFrame;
    s32 next;

    gSpriteQuadOffsetS = (frame & 1) * 86;
    gSpriteSrcY = (frame >> 1) * 82;
    gSpriteFrameTimer -= gFrameTicks;
    if (gSpriteFrameTimer <= 0) {
        gSpriteFrameTimer = 6;
        if (gSpriteFrameReverse == 0) {
            next = frame + 1;
            gSpritePingPongFrame = next;
            if (next >= 3) {
                gSpriteFrameReverse = 1;
            }
        } else {
            next = frame - 1;
            gSpritePingPongFrame = next;
            if (next == 0) {
                gSpriteFrameReverse = 0;
            }
        }
    }
}
