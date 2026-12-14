#ifndef OFFROAD_DRAW_H
#define OFFROAD_DRAW_H

#include "offroad_scene.h"

/* 2D and model drawing records: the screen quad that GfxDrawSprite draws
 * (HUD blits, text glyph quads, sky panels), the sprite-sheet entries the
 * HUD builds them from, textured model faces and their projected vertices.
 *
 * Texture data is colour-indexed: images are 256 texels wide (128-byte rows
 * for CI4, 256-byte rows for CI8), palettes are big-endian RGBA5551 colours
 * (GfxLoadTileCI4/CI8 take the image first and the palette last). */

/* Screen-space quad command for GfxDrawSprite (gBlitCmd, gSkyQuads,
 * gTextQuads). Corners run clockwise from the top left on the 512x400
 * screen (x right, y down).
 * flags: 0x100 textured (clear: GfxDrawFlatQuad fills it with colour
 * `flags & 0xFF` of the RGBA5551 table at `palette`); 0x200 st are texels
 * (clear: screen units, scaled by 0.625 and 0.6); 0x1000 keep the current
 * prim colour; 0x2000 half transparent (flat quads, alpha 0x80);
 * 0x4000 CI8 image (GfxDrawSpriteCI8). */
typedef struct DrawBlit {
    /* 0x00 */ s32 flags;
    /* 0x04 */ u32 palette; /* palette address (GfxLoadTileCI4's TLUT), or the flat colour table */
    /* 0x08 */ s32 x0;
    /* 0x0C */ s32 y0;
    /* 0x10 */ s32 x1;
    /* 0x14 */ s32 y1;
    /* 0x18 */ s32 x2;
    /* 0x1C */ s32 y2;
    /* 0x20 */ s32 x3;
    /* 0x24 */ s32 y3;
    /* 0x28 */ s32 st[4]; /* per corner: (t << 8) | s, the texel row t and column s */
    /* 0x38 */ u32 texture; /* image address (start of a 256-texel row) */
} DrawBlit; /* 0x3C bytes */

/* Byte views of a corner's texture coordinate word (GfxDrawSprite reads
 * them with lbu). */
#define BLIT_S(b, i) (((u8 *)&(b)->st[i])[3])
#define BLIT_T(b, i) (((u8 *)&(b)->st[i])[2])
/* A flat quad's colour index, the low byte of flags (lbu). */
#define BLIT_COLOR_INDEX(b) (((u8 *)&(b)->flags)[3])

/* One entry of a HUD sprite sheet (gHudSprites, gHudGlyphSprites and the
 * D_801BE7xx..9xx entries): HudDrawSprite and friends turn it into a
 * DrawBlit with palette = palette base + 2 * palette and
 * texture = image base + row * 128 (256 for the CI8 track sprites). */
typedef struct DrawSprite {
    /* 0x00 */ s32 flags; /* or-ed into the blit flags */
    /* 0x04 */ s32 palette; /* palette offset in colours from the sheet's palette base */
    /* 0x08 */ s32 width;
    /* 0x0C */ s32 height;
    /* 0x10 */ s32 s; /* left texel column in the image */
    /* 0x14 */ s32 row; /* image offset in 256-texel rows */
} DrawSprite; /* 0x18 bytes */

/* A texture sheet descriptor: (metadata, address) pairs for the palette and
 * the image. AssetDescUnpack returns the palette address (AssetPaletteAddr)
 * and stores the image address (AssetImageAddr); TextFontAdd does the same
 * for a font's sheet. */
typedef struct SheetDesc {
    /* 0x00 */ u32 paletteMeta;
    /* 0x04 */ u32 paletteAddr;
    /* 0x08 */ u32 imageMeta;
    /* 0x0C */ u32 imageAddr;
} SheetDesc; /* 0x10 bytes */

/* A font (gFontTable entry): its sheet, then the metrics TextSetFont copies
 * into the text globals. */
typedef struct FontDesc {
    /* 0x00 */ SheetDesc *sheet; /* TextFontAdd loads it into a font slot */
    /* 0x04 */ u32 unk04; /* -> D_8009617C */
    /* 0x08 */ u32 glyphHeight;
    /* 0x0C */ u32 cellWidth;
    /* 0x10 */ u32 lineHeight;
    /* 0x14 */ u32 glyphs; /* glyph table, 0 for none */
} FontDesc; /* 0x18 bytes */

/* A sprite placed in 3D (SpriteQuadDraw3D): four corners relative to an
 * origin on the 512x400 screen, rotated by the sprite view angles and
 * projected into gSpriteQuad's corners; SpriteQuadSetTexture fills the
 * quad's st words, palette (base + 2 * palette) and texture
 * (base + row * 256) from the tail. */
typedef struct DrawSprite3D {
    /* 0x00 */ s32 originX;
    /* 0x04 */ s32 originY;
    /* 0x08 */ s32 corner[4][3]; /* x, y, z per corner */
    /* 0x38 */ s32 s; /* left texel column */
    /* 0x3C */ s32 width;
    /* 0x40 */ s32 height;
    /* 0x44 */ s32 palette; /* palette offset in colours */
    /* 0x48 */ s32 row; /* image offset in 256-texel rows */
} DrawSprite3D; /* 0x4C bytes */

/* An 8-bit RGB triple (gSkyPrimColors: SkyLoad copies it to
 * gPrimColorR/G/B). */
typedef struct DrawRgb8 {
    u8 r, g, b;
} DrawRgb8;

/* A screen position (gGearSpritePos). */
typedef struct DrawPoint {
    /* 0x00 */ s32 x;
    /* 0x04 */ s32 y;
} DrawPoint;

/* One glyph of the text font (gTextGlyphs): TextDraw maps it to a quad
 * from texel (cell & 0xFF, (cell >> 8) * gTextGlyphHeight) of the font
 * image, `width` texels wide. */
typedef struct TextGlyph {
    /* 0x00 */ u32 cell; /* (glyph row << 8) | left texel column */
    /* 0x04 */ s32 width;
} TextGlyph;

/* A rotated needle key (gTachNeedleKeys): HudDrawTachNeedle interpolates
 * the centre and angle between key i and i + 1. */
typedef struct HudNeedleKey {
    /* 0x00 */ s32 x; /* centre, relative to (402, 265) */
    /* 0x04 */ s32 y;
    /* 0x08 */ float angle; /* degrees (scaled by 11930465 = 2^32 / 360) */
} HudNeedleKey;

/* A projected model vertex (VecTransformProject output, gSubXformVerts):
 * view-space position, then the screen position around the centre
 * (GfxQuadOffscreen rejects beyond +-128, +-100). */
typedef struct DrawVertex {
    /* 0x00 */ s32 x;
    /* 0x04 */ s32 y;
    /* 0x08 */ s32 z; /* depth; GfxQuadBackfacing keeps faces with a negative one */
    /* 0x0C */ s32 sx;
    /* 0x10 */ s32 sy;
    /* 0x14 */ s32 pad14; /* never written by VecTransformProject (the record is six words) */
} DrawVertex; /* 0x18 bytes */

/* A textured model face (quad, or a triangle when vertex 3 equals vertex 0),
 * drawn by GfxDrawFace / GfxDrawMesh with the owner object's palette table
 * and bases. flags: 0x100 drawn; byte 0 caches which corners hold the
 * texture extremes (2 bits each, from the top: min t, min s, max t, max s;
 * 0 = not cached yet); byte 1 indexes the owner's palette-offset table. */
typedef struct DrawFace {
    /* 0x00 */ s32 flags;
    /* 0x04 */ s32 uv01; /* bytes from the low end: s0, t0, s1, t1 */
    /* 0x08 */ s32 uv23; /* s2, t2, s3, t3 */
    /* 0x0C */ u16 normal; /* packed normal index (asset_geo_notes: stored face normals) */
    /* 0x0E */ u16 row; /* image offset in 128-byte CI4 rows */
    /* 0x10 */ u32 vert01; /* vertex word offsets (3 * index): low half corner 0, high half corner 1 */
    /* 0x14 */ u32 vert23; /* corners 2 and 3 */
} DrawFace; /* 0x18 bytes */

#define FACE_UV_EXTREMES(f) (*(s8 *)&(f)->flags)
#define FACE_PALETTE(f) (((u8 *)&(f)->flags)[1])
/* normal and row as one word (GfxDrawMesh reads it with lw and masks the row). */
#define FACE_NORMAL_ROW(f) (*(s32 *)&(f)->normal)

/* A BSP model node (ModelDrawBsp walks them, 7 words each): a face whose
 * plane (stored normal through corner 0) splits the model, then the two
 * child node indices (0 = none), one per side of that plane in the high
 * and low halves. Leaves of type -1..-4 (the flags word's high half) stand
 * for the wheels: ModelDrawBsp draws wheel slot ~type there instead of the
 * face. */
typedef struct DrawBspNode {
    /* 0x00 */ DrawFace face;
    /* 0x18 */ u32 children;
} DrawBspNode; /* 0x1C bytes */

/* Halfword views ModelDrawBsp reads with lh / lhu. */
#define BSP_LEAF_TYPE(n) (*(s16 *)&(n)->face.flags)
#define BSP_CORNER0(n) (((u16 *)&(n)->face.vert01)[1])

/* One RSP display-list command (gbi Gfx words). */
typedef struct DrawGfxCmd {
    u32 w0;
    u32 w1;
} DrawGfxCmd;

#endif
