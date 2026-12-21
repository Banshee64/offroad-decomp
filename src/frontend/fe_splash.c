/* Front-end overlay: the splash screen (0x80315880-0x80315AD0). One retail
 * object: pad words follow it. */
/* module: 0x80315880 0x80315AD0 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_race.h"
#include "offroad_draw.h"
#include "offroad_names.h"
#include "offroad_sound.h"
#include "offroad_os.h"

extern DrawBlit *gFullScreenSprite;
extern void SpriteDrawFullScreen(void);

extern s32 D_8031EBC0;
extern s32 D_80322BD8;
extern u32 D_80322C28, D_80322C44;
extern void func_80316038(void);

/* Draws the splash picture as two textured quads (x 35-331 and 332-481,
 * y 125-247) from the image at D_80322C44 with palette D_80322C28; the
 * right quad's texels start 0x2500 bytes in. */
void func_80315880(void)
{
    s32 v; /* one value variable, reassigned: retail re-loads 125/247/0x4900 for the second quad */

    v = 35;
    gSpriteQuad->x0 = v;
    gSpriteQuad->x3 = v;
    v = 331;
    gSpriteQuad->x1 = v;
    gSpriteQuad->x2 = v;
    v = 125;
    gSpriteQuad->y0 = v;
    gSpriteQuad->y1 = v;
    v = 247;
    gSpriteQuad->y2 = v;
    gSpriteQuad->y3 = v;
    v = 0xB9;
    gSpriteQuad->st[1] = v;
    v = 0x49B9;
    gSpriteQuad->st[2] = v;
    gSpriteQuad->st[0] = 0;
    v = 0x4900;
    gSpriteQuad->st[3] = v;
    gSpriteQuad->flags = 0xB00;
    gSpriteQuad->palette = D_80322C28;
    gSpriteQuad->texture = D_80322C44;
    GfxDrawSprite(gSpriteQuad);
    v = 332;
    gSpriteQuad->x0 = v;
    gSpriteQuad->x3 = v;
    v = 481;
    gSpriteQuad->x1 = v;
    gSpriteQuad->x2 = v;
    v = 125;
    gSpriteQuad->y0 = v;
    gSpriteQuad->y1 = v;
    v = 247;
    gSpriteQuad->y2 = v;
    gSpriteQuad->y3 = v;
    v = 0x5D;
    gSpriteQuad->st[1] = v;
    v = 0x495D;
    gSpriteQuad->st[2] = v;
    gSpriteQuad->st[0] = 0;
    v = 0x4900;
    gSpriteQuad->st[3] = v;
    gSpriteQuad->flags = 0xB00;
    gSpriteQuad->palette = D_80322C28;
    gSpriteQuad->texture = D_80322C44 + 0x2500;
    GfxDrawSprite(gSpriteQuad);
}

/* Keeps drawing the splash picture while D_80322BD8 is set. */
void func_80315990(void)
{
    for (;;) {
        if (D_80322BD8 == 0) {
            TaskExit();
        }
        SpriteDrawFullScreen();
        func_80315880();
        TaskWait(0, 1);
    }
}

/* Splash: set the master volume, show the picture for 120 ticks
 * (D_8031EBC0 counts down by gFrameTicks), then start func_80316038 and
 * func_80315990 (D_80322BD8 = 1) and exit. */
void FrontEndSplashTask(void)
{
    gSpriteQuad = gFullScreenSprite;
    MasterVolumeSet(gMasterVolume);
    LinkStubSetState(6);
    D_8031EBC0 = 120;
    FrameCountersReset();
    for (;;) {
        if (D_8031EBC0 == 0) {
            TaskCreateRaw(func_80316038, 0xC000);
            D_80322BD8 = 1;
            TaskCreateRaw(func_80315990, 0xC000);
            TaskExit();
        }
        SpriteDrawFullScreen();
        func_80315880();
        D_8031EBC0 -= gFrameTicks;
        if (D_8031EBC0 < 0) {
            D_8031EBC0 = 0;
        }
        TaskWait(0, 1);
    }
}
