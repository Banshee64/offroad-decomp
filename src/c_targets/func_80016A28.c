/* kmc-flags: -g */
#include "offroad_names.h"
#include "offroad_types.h"
#include "offroad_gfx.h"
#include "offroad_os.h"
#include "offroad_camera.h"
#include "offroad_draw.h"

extern s32 GfxBeginList(void);
extern void guFrustumF(float mf[4][4], float l, float r, float b, float t, float n, float f, float scale);
extern void guMtxF2L(float mf[4][4], Mtx *m);
extern void guMtxIdent(Mtx *m);

extern volatile s32 gGfxBufferIndex;
extern s32 D_800969A8; /* write-only: set to -1 here, never read */
extern s32 D_8012C344; /* write-only: set to -1 here, never read */
extern u8 gVtxBuffers[][0x19000]; /* byte areas, one per graphics buffer: GfxBeginFrame casts the start to gVtxHead's Vtx * */
extern float gFocalLength;
extern s32 gTexFilterSetting;
extern s32 gDitherSetting;
extern u32 gTexFilterModes[];
extern u32 gDitherModes[];
extern float gProjMtxF[4][4];
extern Mtx gProjMtx;
extern Mtx gIdentityMtx;
extern Gfx gDlInitFullScreen[];
extern Gfx gDlInitTopHalf[];
extern Gfx gDlInitBottomHalf[];
extern Gfx gDlClearFrame[];
extern Gfx gDlCopyBottomHalf[];
extern Gfx gDlClearFrame2[];
extern Gfx gDlCopyTopHalf[];
extern u8 gPrimColorR;
extern u8 gPrimColorG;
extern u8 gPrimColorB;

/* Start a frame: wait for a free graphics buffer, reset the cached
   texture/palette ids, select the frame's work area, clear segments 1, 2
   and 0, run the setup display lists for the mode (1: race view, with the
   two variants picked by gViewIndex bit 0 and an extra list unless
   gScreenBlanked; otherwise the menu view), set texture filter and dither from
   the option tables, load an inverted-z frustum as the projection, identity
   as the modelview, and set the primitive colour. */
void GfxBeginFrame(s32 mode)
{
    while (GfxBeginList() != 0) {
    }
    D_800969A8 = -1;
    D_8012C344 = -1;
    gVtxHead = (Vtx *)gVtxBuffers[gGfxBufferIndex];
    gSPSegment(gDisplayListHead++, 1, 0);
    gSPSegment(gDisplayListHead++, 2, 0);
    gSPSegment(gDisplayListHead++, 0, 0);
    if (mode == 1) {
        if (!(gViewIndex & 1)) {
            gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlInitBottomHalf));
            gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlClearFrame2));
            if (gScreenBlanked == 0) {
                gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlCopyTopHalf));
            }
            gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlInitBottomHalf));
            gDPSetTextureFilter(gDisplayListHead++, gTexFilterModes[gTexFilterSetting]);
            gDPSetColorDither(gDisplayListHead++, gDitherModes[gDitherSetting]);
            guFrustumF(gProjMtxF, -128.0f, 128.0f, -50.0f, 50.0f, gFocalLength / 2.0f, 32767.0f, 0.08f);
        } else {
            gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlInitTopHalf));
            gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlClearFrame));
            if (gScreenBlanked == 0) {
                gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlCopyBottomHalf));
            }
            gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlInitTopHalf));
            gDPSetTextureFilter(gDisplayListHead++, gTexFilterModes[gTexFilterSetting]);
            gDPSetColorDither(gDisplayListHead++, gDitherModes[gDitherSetting]);
            guFrustumF(gProjMtxF, -128.0f, 128.0f, -50.0f, 50.0f, gFocalLength / 2.0f, 32767.0f, 0.08f);
        }
    } else {
        gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlInitFullScreen));
        gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlClearFrame));
        gSPDisplayList(gDisplayListHead++, OS_K0_TO_PHYSICAL(gDlInitFullScreen));
        gDPSetTextureFilter(gDisplayListHead++, gTexFilterModes[gTexFilterSetting]);
        gDPSetColorDither(gDisplayListHead++, gDitherModes[gDitherSetting]);
        guFrustumF(gProjMtxF, -128.0f, 128.0f, -100.0f, 100.0f, gFocalLength / 2.0f, 32767.0f, 0.08f);
    }
    gProjMtxF[2][0] = -gProjMtxF[2][0];
    gProjMtxF[2][1] = -gProjMtxF[2][1];
    gProjMtxF[2][2] = -gProjMtxF[2][2];
    gProjMtxF[2][3] = -gProjMtxF[2][3];
    guMtxF2L(gProjMtxF, &gProjMtx);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&gProjMtx), G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
    guMtxIdent(&gIdentityMtx);
    gSPMatrix(gDisplayListHead++, OS_K0_TO_PHYSICAL(&gIdentityMtx), G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
    gDPSetPrimColor(gDisplayListHead++, 255, 255, gPrimColorR, gPrimColorG, gPrimColorB, 255);
}
