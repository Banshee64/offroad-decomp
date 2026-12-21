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
    /* 0x04 */ u32 unk04; /* -> gTextFontWord1 */
    /* 0x08 */ u32 glyphHeight;
    /* 0x0C */ u32 cellWidth;
    /* 0x10 */ u32 lineHeight;
    /* 0x14 */ struct TextGlyph *glyphs; /* glyph table, 0 for none */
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

/* ---- Model and screen drawing (0x80013238-0x800171B0) ---- */

/* Set while the screen is blanked: GfxBeginFrame skips the copy of the
 * other half, the render loop draws nothing. */
extern s32 gScreenBlanked;

/* Face culling on four projected vertices: GfxQuadOffscreen is 1 when all
 * lie past one screen edge; GfxQuadBackfacing 1 when the quad faces away. */
extern s32 GfxQuadOffscreen(DrawVertex *a, DrawVertex *b, DrawVertex *c, DrawVertex *d);
extern s32 GfxQuadBackfacing(DrawVertex *a, DrawVertex *b, DrawVertex *c, DrawVertex *d);
/* Load an image tile (texels; image and palette are KSEG0 addresses) and its
 * 256-colour palette into TMEM; both return 1. */
extern s32 GfxLoadTileCI4(u8 *image, u32 top, s32 left, u32 bottom, s32 right, u8 *palette);
extern s32 GfxLoadTileCI8(u8 *image, u32 top, s32 left, u32 bottom, s32 right, u8 *palette);
extern void GfxDrawSprite(DrawBlit *blit);
/* The current text font and mode (TextSetFont, TextSetRenderMode; read by
 * TextDraw): image and palette addresses for the glyph quads, glyph height
 * in rows, mode bits (0x10000 batch into gTextQuads, 0x2C00 quad flags). */
extern u32 gTextMode;
extern s32 gTextGlyphHeight;
extern u32 gTextFontTexels;
extern u32 gTextFontPalette;
/* 1/n for n = 0..: [0] holds a huge value (FLT_MAX-like), the "no
 * contacts" factor; some callers read only [0] as a starting minimum. */
extern float gReciprocals[];
/* Projected vertex buffer (DrawVertex records, six words each, written by
 * VecTransformProject). The face renderers address it in words: a face's
 * vertex fields are 3 * index, doubled to the record. */
extern s32 gXformVerts[];
/* Holds &gXformVerts. Collision and object code borrow it as RacerVec3
 * scratch (box corners, offsets); the projection code as records. */
extern RacerVec3 *gXformVertsPtr;
/* Wheel matrices of the truck being drawn (MtxEuler of gWheelEulerAngles,
 * translation filled per wheel), and the chassis part's matrix. */
extern float gFrontWheelMtx[3][4];
extern float gRearWheelMtx[3][4];
extern float gCullPartMtx[3][4];

/* Face renderers (owner: the object whose palette table and bases texture
 * the faces; truck bodies are passed as (SceneObject *), the RacerBody head
 * being a SceneObject). verts is a projected-vertex buffer addressed in words. */
extern void GfxDrawFace(SceneObject *owner, DrawFace *face, s32 *verts);
extern void GfxDrawMesh(SceneObject *owner, SceneModel *mesh, DrawVertex *pts);
extern void ModelDrawBsp(RacerBody *body, s32 *nodes);
/* Draw wheel `cursor` (the BodyWheel) of owner with transform; the second
 * argument goes unread. */
extern void ObjDrawWheel(float height, s32 unusedResource, void *cursor, float transform[][4], SceneObject *owner);
extern void ObjDrawSpriteList(SceneObject *item);
/* @@B1 */

/* Text, HUD and sprite drawing; angle and matrix maths (0x80041FEC-0x800436F8). */
extern u32 gTextFlags; /* 1 proportional widths, 4 centre horizontally, 8 centre vertically */
extern s32 gTextPalette;
extern s32 gTextX; /* text cursor */
extern s32 gTextY;
extern s32 gTextCellWidth;
extern s32 gTextLineHeight;
extern TextGlyph *gTextGlyphs; /* the current font's glyphs */
extern s32 gTextQuadCount;
extern char gTextNumBuf[16]; /* number formatting buffer, filled from the end */
extern DrawSprite gHudGlyphSprites[];
extern void TextDraw(s32 x, s32 y, const char *text);
extern void TextDrawChar(s32 x, s32 y, char character);
extern void TextFormatHex(s32 value, char *output); /* "0X" and eight digits, 11 bytes */
extern void TextDrawInt(s32 x, s32 y, s32 value);
extern void TextPrependDigits(char **cursor, u32 value);
extern char *TextFormatIntSuffix(s32 value, const char *suffix); /* into gTextNumBuf */
extern s32 StrLen(const char *source);
extern void StrCopy(char *destination, const char *source);
extern void TextDrawIntSuffix(s32 x, s32 y, s32 value, const char *suffix);
extern void TextDrawTruncated(char *text, s32 cut, s32 x, s32 y, u32 flags);
extern void TextDrawOrdinal(s32 x, s32 y, u32 n); /* n with its "st"/"nd"/"rd"/"th" suffix */
extern s32 gFxSheetData; /* SceneObject.paletteTable of fx objects (gFxPaletteTable) */
extern u32 gFxImageBase; /* AssetDescUnpack output */
extern u32 gFxPaletteBase; /* AssetDescUnpack output */
extern u32 gParticleImageBase; /* AssetDescUnpack output */
extern u32 gParticlePaletteBase; /* AssetDescUnpack output */
extern u32 gHudPaletteBase; /* AssetDescUnpack output */
extern u32 gHudImageBase; /* AssetDescUnpack output */
extern u32 gDigitPaletteBase; /* AssetDescUnpack output */
extern u32 gDigitImageBase; /* AssetDescUnpack output */
extern u32 gMarkerPaletteBase; /* AssetDescUnpack output */
extern u32 gMarkerImageBase; /* AssetDescUnpack output */
extern float gCountdownScale;
extern s32 gCountdownSprite; /* HUD sprite of the countdown digit plus one, 0 for none */
extern s32 gRaceHudActive;
extern s32 gHudBlinkTimer;
extern float gTachLevel[];
extern float gHudSpeed;
extern s32 gNitroIconFrame;
extern s32 gLeadLampTimer;
extern s32 gNitroBlinkTimer;
extern s32 gHudRateTimer;
extern s32 gEngineSoundVolume;
extern float gEngineVolCamBias;
extern s32 gShiftSoundCooldown[];
extern float gHudPrevGear[];
extern float gPrevRpm[];
extern float gHudPrevThrottle[];
extern s32 gHudBlitMode;
extern s32 gTrackSpriteTimer;
extern DrawSprite *gTrackSprite; /* track-name sprite HudLoadTrackSprite picked */
extern void HudDrawCentredSprite(s32 id, float scale);
extern void HudBlinkSprite(u32 x, u32 y);
extern DrawBlit *gSpriteQuad; /* blit SpriteQuadSetTexture and SpriteQuadDraw3D fill */
extern u32 gSpriteQuadOffsetS; /* texel column added to the sprite's s */
extern u32 gSpriteSrcY; /* texel row of the sprite image */
extern void SpriteQuadSetTexture(DrawSprite3D *source, u32 paletteBase, u32 imageBase);
extern void HudDrawTime(u16 minutes, u16 seconds, u16 hundredths, u32 offset);
extern void HudDrawSprite(volatile DrawSprite *sprite, u32 x, u32 y, u32 paletteBase, u32 imageBase); /* volatile: retail reloads the sprite words */
extern void HudDrawNumber(s32 value, u32 x, u32 y, u32 paletteBase, u32 imageBase, s32 bank);
extern void HudDrawSpriteSized(s32 x, s32 y, s32 width, s32 height, DrawSprite *sprite, s32 paletteBase, s32 imageBase);
extern void HudDrawNumberSized(s32 value, s32 x, s32 y, s32 paletteBase, s32 imageBase, s32 font);
extern void HudDrawSpriteScaled(DrawSprite *sprite, float x, float y);
extern void HudDrawRace1P(s32 player);
extern void HudDrawRace2P(s32 player);
extern void HudLoadTrackSprite(u32 index);
extern u32 AssetPaletteAddr(u32 address, u32 metadata); /* identity; metadata unread */
extern u32 TextFontPaletteAddr(u32 address); /* identity */
extern u32 AssetImageAddr(u32 address, u32 metadata); /* identity; metadata unread */
extern u32 AssetDescUnpack(SheetDesc *descriptor, u32 *image); /* stores the image address, returns the palette address */
extern SheetDesc *gTrackSlot1Descs[]; /* per track: sheet of the track-specific objects */
extern float AngleSinCos(s32 angle, float *cosOut); /* returns the sine */
extern float AngleSinCosLerp(s32 angle, float *cosOut); /* interpolated table; returns the sine */
extern float AngleSin(s32 angle);
extern float AngleCos(s32 angle);
extern float AngleSinLerp(s32 phase);
extern void MtxEuler(s32 *angles, float mtx[][4]); /* angles: pitch, yaw, roll */
extern void MtxEulerTransAndInv(s32 *angles, float *pos, MtxF34 *mtx, MtxF34 *inv);
extern void MtxEulerTrans(s32 *angles, float *position, float mtx[][4]);
extern void MtxEulerTransInv(s32 *angles, float *pos, MtxF34 *inv);
extern void MtxMulEuler(s32 *angles, MtxF34 *src, MtxF34 *dst); /* dst = src times the rotation */
extern void MtxSetRotY(s32 angle, float *mtx); /* 3x3 part of a 3x4 matrix */
extern s32 AngleAtan2Lerp(float x, float z); /* binary angle of (x, z), interpolated table */

/* Racer physics (RacerPhysicsDrive, RacerCrashPhysics): rebuild the current
 * body's angles and the racer's matrix pair from the racer state. */
static __inline__ void UpdateOrientation(Racer *racer)
{
    gCurRacerBody->angle[0] = MathAngleFromFloat(&racer->angle[0]);
    gCurRacerBody->angle[1] = MathAngleFromFloat(&racer->angle[1]);
    gCurRacerBody->angle[2] = MathAngleFromFloat(&racer->angle[2]);
    racer->heading = AngleAtan2Lerp(racer->vel.x, racer->vel.z);
    MtxEulerTransAndInv(gCurRacerBody->angle, &racer->pos.x, gCurRacerMtx, gCurRacerInvMtx);
    gRacerMtxPtrs[racer->index] = gCurRacerMtx;
    gRacerInvMtxPtrs[racer->index] = gCurRacerInvMtx;
}
extern void HudDrawProgressStrip(DrawSprite *unused, Racer *racer); /* the sprite argument is not read */

/* Screen helpers (0x80046C68) */
extern s32 GfxFullScreenQuad(void); /* returns 0 */

#endif
