/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 flags;
    s32 texels;
    s32 width;
    s32 height;
    s32 u;
    s32 palette;
} SpriteDef;

extern s32 D_8006E75C[];
extern SpriteDef D_801BE778[];
extern s32 D_800928E0;
extern s32 D_800CF618;
typedef struct {
    s32 flags;
    s32 image;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    s32 sx0;
    s32 sy0;
    s32 sx1;
    s32 sy1;
    s32 u0;
    s32 u1;
    s32 tile0;
    s32 tile1;
    s32 palette;
} Blit;

extern Blit D_800969F0;
extern s32 D_8010220C;
extern s32 D_80096410;
extern void func_80015160(Blit *);

/* Centre sprite id at 256x200 scaled by scale and fill the blit
   descriptor at D_800969F0 (field names are guesses). It must be a struct:
   in-struct stores keep the sprite-table reloads in retail order. */
void func_8003AC7C(s32 id, float scale)
{
    SpriteDef *def = &D_801BE778[D_8006E75C[id]];
    float w = scale * def->width;
    float h = scale * def->height;
    s32 left, top, right, bottom;

    D_800969F0.flags = def->flags | 0x200;
    D_800969F0.image = D_800928E0 + def->texels * 2;
    left = 256.0f - w * 0.5f;
    D_800969F0.palette = D_800CF618 + (def->palette << 7);
    top = 200.0f - h * 0.5f;
    D_800969F0.x0 = left;
    D_800969F0.sx1 = left;
    D_800969F0.y0 = top;
    D_800969F0.y1 = top;
    right = left + w - 1.0f;
    D_800969F0.x1 = right;
    D_800969F0.sx0 = right;
    bottom = top + h - 1.0f;
    D_800969F0.sy0 = bottom;
    D_800969F0.sy1 = bottom;
    D_800969F0.u0 = def->u;
    D_800969F0.u1 = def->u + def->width - 1;
    D_800969F0.tile0 = ((def->height - 1) << 8) | (def->u + def->width - 1);
    D_8010220C = left;
    D_80096410 = top;
    D_800969F0.tile1 = ((def->height - 1) << 8) | def->u;
    func_80015160(&D_800969F0);
}
