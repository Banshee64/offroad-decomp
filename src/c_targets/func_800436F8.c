/* kmc-flags: -g */
#include "offroad_draw.h"


/* Fill the texture part of the gSpriteQuad blit: the four st corners from
 * the source's s/width/height offset by gSpriteSrcY and
 * gSpriteQuadOffsetS, flags 0x4900, palette = paletteBase + 2 * palette,
 * image = imageBase + 256 * row. */
void SpriteQuadSetTexture(DrawSprite3D *source, u32 paletteBase, u32 imageBase) {
    DrawBlit *packet = gSpriteQuad;
    u32 base = (gSpriteSrcY << 8) | (gSpriteQuadOffsetS + source->s);
    packet->st[0] = base;
    packet->st[1] = base + source->width;
    packet->st[2] = base + ((source->height << 8) | source->width);
    packet->st[3] = base + (source->height << 8);
    packet->flags = 0x4900;
    packet->palette = paletteBase + (source->palette << 1);
    packet->texture = imageBase + (source->row << 8);
}
