/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gSpriteSrcY;
extern u32 gSpriteQuadOffsetS;
extern u32 *gSpriteQuad;

/* Fill the texture part of the gSpriteQuad blit: the four st corners from
 * the source's s/width/height words (14-16) offset by gSpriteSrcY and
 * gSpriteQuadOffsetS, flags 0x4900, palette = paletteBase + 2 * word 17,
 * image = imageBase + 256 * word 18. */
void SpriteQuadSetTexture(u32 *source, u32 paletteBase, u32 imageBase) {
    u32 *packet = gSpriteQuad;
    u32 base = (gSpriteSrcY << 8) | (gSpriteQuadOffsetS + source[14]);
    packet[10] = base;
    packet[11] = base + source[15];
    packet[12] = base + ((source[16] << 8) | source[15]);
    packet[13] = base + (source[16] << 8);
    packet[0] = 0x4900;
    packet[1] = paletteBase + (source[17] << 1);
    packet[14] = imageBase + (source[18] << 8);
}
