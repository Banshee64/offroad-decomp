/* kmc-flags: -g */
#define _LANGUAGE_C
#include <PR/ultratypes.h>
#include <PR/mbi.h>
#include <PR/gbi.h>
#include <PR/os.h>

extern Gfx *D_80103894;
extern s32 func_8004F538(void);
extern void guFrustumF(float mf[4][4], float l, float r, float b, float t, float n, float f, float scale);
extern void func_8005D420(float mf[4][4], Mtx *m);
extern void guMtxIdent(Mtx *m);

extern volatile s32 D_801001E8;
extern s32 D_800969A8;
extern s32 D_8012C344;
extern u8 *D_800971C4;
extern u8 D_8012C5B0[][0x19000];
extern s32 D_8006D0A0;
extern s32 D_8015E5B4;
extern float D_8006D090;
extern s32 D_8006D094;
extern s32 D_8006D098;
extern u32 D_8006D0A4[];
extern u32 D_8006D0B0[];
extern float D_8012C130[4][4];
extern Mtx D_801022E0;
extern Mtx D_800928E8;
extern Gfx D_80082870[];
extern Gfx D_80082940[];
extern Gfx D_80082A10[];
extern Gfx D_80082B20[];
extern Gfx D_80082B58[];
extern Gfx D_80083260[];
extern Gfx D_80083298[];
extern u8 D_8012C170;
extern u8 D_800971CC;
extern u8 D_80102328;

/* Start a frame: wait for a free graphics buffer, reset the cached
   texture/palette ids, select the frame's work area, clear segments 1, 2
   and 0, run the setup display lists for the mode (1: race view, with the
   two variants picked by D_8006D0A0 bit 0 and an extra list unless
   D_8015E5B4; otherwise the menu view), set texture filter and dither from
   the option tables, load an inverted-z frustum as the projection, identity
   as the modelview, and set the primitive colour. */
void func_80016A28(s32 mode)
{
    while (func_8004F538() != 0) {
    }
    D_800969A8 = -1;
    D_8012C344 = -1;
    D_800971C4 = D_8012C5B0[D_801001E8];
    gSPSegment(D_80103894++, 1, 0);
    gSPSegment(D_80103894++, 2, 0);
    gSPSegment(D_80103894++, 0, 0);
    if (mode == 1) {
        if (!(D_8006D0A0 & 1)) {
            gSPDisplayList(D_80103894++, OS_K0_TO_PHYSICAL(D_80082A10));
            gSPDisplayList(D_80103894++, OS_K0_TO_PHYSICAL(D_80083260));
            if (D_8015E5B4 == 0) {
                gSPDisplayList(D_80103894++, OS_K0_TO_PHYSICAL(D_80083298));
            }
            gSPDisplayList(D_80103894++, OS_K0_TO_PHYSICAL(D_80082A10));
            gDPSetTextureFilter(D_80103894++, D_8006D0A4[D_8006D094]);
            gDPSetColorDither(D_80103894++, D_8006D0B0[D_8006D098]);
            guFrustumF(D_8012C130, -128.0f, 128.0f, -50.0f, 50.0f, D_8006D090 / 2.0f, 32767.0f, 0.08f);
        } else {
            gSPDisplayList(D_80103894++, OS_K0_TO_PHYSICAL(D_80082940));
            gSPDisplayList(D_80103894++, OS_K0_TO_PHYSICAL(D_80082B20));
            if (D_8015E5B4 == 0) {
                gSPDisplayList(D_80103894++, OS_K0_TO_PHYSICAL(D_80082B58));
            }
            gSPDisplayList(D_80103894++, OS_K0_TO_PHYSICAL(D_80082940));
            gDPSetTextureFilter(D_80103894++, D_8006D0A4[D_8006D094]);
            gDPSetColorDither(D_80103894++, D_8006D0B0[D_8006D098]);
            guFrustumF(D_8012C130, -128.0f, 128.0f, -50.0f, 50.0f, D_8006D090 / 2.0f, 32767.0f, 0.08f);
        }
    } else {
        gSPDisplayList(D_80103894++, OS_K0_TO_PHYSICAL(D_80082870));
        gSPDisplayList(D_80103894++, OS_K0_TO_PHYSICAL(D_80082B20));
        gSPDisplayList(D_80103894++, OS_K0_TO_PHYSICAL(D_80082870));
        gDPSetTextureFilter(D_80103894++, D_8006D0A4[D_8006D094]);
        gDPSetColorDither(D_80103894++, D_8006D0B0[D_8006D098]);
        guFrustumF(D_8012C130, -128.0f, 128.0f, -100.0f, 100.0f, D_8006D090 / 2.0f, 32767.0f, 0.08f);
    }
    D_8012C130[2][0] = -D_8012C130[2][0];
    D_8012C130[2][1] = -D_8012C130[2][1];
    D_8012C130[2][2] = -D_8012C130[2][2];
    D_8012C130[2][3] = -D_8012C130[2][3];
    func_8005D420(D_8012C130, &D_801022E0);
    gSPMatrix(D_80103894++, OS_K0_TO_PHYSICAL(&D_801022E0), G_MTX_PROJECTION | G_MTX_LOAD | G_MTX_NOPUSH);
    guMtxIdent(&D_800928E8);
    gSPMatrix(D_80103894++, OS_K0_TO_PHYSICAL(&D_800928E8), G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
    gDPSetPrimColor(D_80103894++, 255, 255, D_8012C170, D_800971CC, D_80102328, 255);
}
