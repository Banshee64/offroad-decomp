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

extern s32 gFeSplashTimer;
extern s32 gFeLogoDepth;
extern u32 gFeSplashPalette, gFeSplashImage;
extern void FeLogoTask(void);

/* Draws the splash picture as two textured quads (x 35-331 and 332-481,
 * y 125-247) from the image at gFeSplashImage with palette gFeSplashPalette; the
 * right quad's texels start 0x2500 bytes in. */
void FeSplashDraw(void)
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
    gSpriteQuad->palette = gFeSplashPalette;
    gSpriteQuad->texture = gFeSplashImage;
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
    gSpriteQuad->palette = gFeSplashPalette;
    gSpriteQuad->texture = gFeSplashImage + 0x2500;
    GfxDrawSprite(gSpriteQuad);
}

/* Keeps drawing the splash picture while gFeLogoDepth is set. */
void FeSplashHoldTask(void)
{
    for (;;) {
        if (gFeLogoDepth == 0) {
            TaskExit();
        }
        SpriteDrawFullScreen();
        FeSplashDraw();
        TaskWait(0, 1);
    }
}

/* Splash: set the master volume, show the picture for 120 ticks
 * (gFeSplashTimer counts down by gFrameTicks), then start FeLogoTask and
 * FeSplashHoldTask (gFeLogoDepth = 1) and exit. */
void FrontEndSplashTask(void)
{
    gSpriteQuad = gFullScreenSprite;
    MasterVolumeSet(gMasterVolume);
    LinkStubSetState(6);
    gFeSplashTimer = 120;
    FrameCountersReset();
    for (;;) {
        if (gFeSplashTimer == 0) {
            TaskCreateRaw(FeLogoTask, 0xC000);
            gFeLogoDepth = 1;
            TaskCreateRaw(FeSplashHoldTask, 0xC000);
            TaskExit();
        }
        SpriteDrawFullScreen();
        FeSplashDraw();
        gFeSplashTimer -= gFrameTicks;
        if (gFeSplashTimer < 0) {
            gFeSplashTimer = 0;
        }
        TaskWait(0, 1);
    }
}
