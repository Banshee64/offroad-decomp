/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gTrackSpriteSheets[], gTrackSpriteDescs[];
extern u32 D_8009708C, gTrackSpriteImageBase, gTrackSpritePaletteBase, D_80090420;
extern u32 gTrackSpriteKey, D_8010012C, gTrackSpriteTimer, gTrackSprite;
extern float gTrackSpriteX, gTrackSpriteY;
extern u32 AssetDescUnpack(u32, u32 *);
/* Load track sprite `index`: unpack its sheet (palette and image
 * bases), take its sprite descriptor, reset the slide-in key and timer and
 * place it at (180, -154). */
void HudLoadTrackSprite(u32 index)
{
    D_8009708C = index * 2;
    gTrackSpritePaletteBase = AssetDescUnpack(gTrackSpriteSheets[index], &gTrackSpriteImageBase);
    D_80090420 = 5;
    gTrackSpriteKey = 0;
    D_8010012C = 0;
    gTrackSpriteTimer = 10;
    gTrackSprite = gTrackSpriteDescs[index];
    gTrackSpriteX = 180.0f;
    gTrackSpriteY = -154.0f;
}
