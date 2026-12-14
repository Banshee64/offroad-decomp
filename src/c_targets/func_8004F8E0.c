/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"

extern s32 gFbDrawing, gFbWaiting;
extern s32 gViFirstFrame;
extern s32 D_80100138; /* write-only: set to 1 before each osViSetSpecialFeatures call, never read */
extern s32 osTvType, gViUnblanked;
extern u32 gViSpecialFeatures, gViSavedXScale, gViSavedHStart, gViSavedYScale, gViSavedVStart;
extern OSViMode osViModeNtscLpn1, osViModePalLpn1, osViModeMpalLpn1;
extern void *gFramebuffers[];
extern void osViSetSpecialFeatures(u32), osViBlack(s32), osViSwapBuffer(void *);
extern void VideoKick(void);

/* DP done: the framebuffer just drawn becomes the waiting one. On the first
   frame also set the VI special features, save the mode's xScale/hStart (and
   PAL yScale/vStart), switch to the game's values and unblank the screen. Then
   swap to that framebuffer and kick the next task. */
void VideoOnDpDone(void)
{
    s32 framebuffer = gFbDrawing;

    gFbDrawing = -1;
    gFbWaiting = framebuffer;
    if (gViFirstFrame) {
        D_80100138 = 1;
        osViSetSpecialFeatures(gViSpecialFeatures);
        gViFirstFrame = 0;
        if (osTvType == 1) {
            u32 *word = &osViModeNtscLpn1.comRegs.xScale;
            u32 xScale = *word;
            u32 hStart = osViModeNtscLpn1.comRegs.hStart;
            *word = 0x21A;
            gViSavedHStart = hStart;
            gViSavedXScale = xScale;
            osViModeNtscLpn1.comRegs.hStart = hStart + 0xFFFF0;
        } else if (osTvType == 2) {
            u32 *word = &osViModeMpalLpn1.comRegs.xScale;
            u32 xScale = *word;
            u32 hStart = osViModeMpalLpn1.comRegs.hStart;
            *word = 0x21A;
            gViSavedHStart = hStart;
            gViSavedXScale = xScale;
            osViModeMpalLpn1.comRegs.hStart = hStart + 0xFFFF0;
        } else {
            u32 *word = &osViModePalLpn1.comRegs.xScale;
            u32 xScale = *word;
            u32 hStart = osViModePalLpn1.comRegs.hStart;
            u32 yScale = osViModePalLpn1.fldRegs[0].yScale;
            u32 vStart = osViModePalLpn1.fldRegs[0].vStart;
            gViSavedXScale = xScale;
            *word = 0x21A;
            gViSavedHStart = hStart;
            gViSavedYScale = yScale;
            osViModePalLpn1.fldRegs[0].yScale = 0x358;
            gViSavedVStart = vStart;
            osViModePalLpn1.comRegs.hStart = hStart + 0xFFFF0;
            osViModePalLpn1.fldRegs[0].vStart = 0x320258;
        }
        gViUnblanked = 1;
        osViBlack(0);
    }
    osViSwapBuffer(gFramebuffers[framebuffer * 2]);
    VideoKick();
}
