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
            u32 a = *word;
            u32 b = osViModeNtscLpn1.comRegs.hStart;
            *word = 0x21A;
            gViSavedHStart = b;
            gViSavedXScale = a;
            osViModeNtscLpn1.comRegs.hStart = b + 0xFFFF0;
        } else if (osTvType == 2) {
            u32 *word = &osViModeMpalLpn1.comRegs.xScale;
            u32 a = *word;
            u32 b = osViModeMpalLpn1.comRegs.hStart;
            *word = 0x21A;
            gViSavedHStart = b;
            gViSavedXScale = a;
            osViModeMpalLpn1.comRegs.hStart = b + 0xFFFF0;
        } else {
            u32 *word = &osViModePalLpn1.comRegs.xScale;
            u32 a = *word;
            u32 b = osViModePalLpn1.comRegs.hStart;
            u32 c = osViModePalLpn1.fldRegs[0].yScale;
            u32 d = osViModePalLpn1.fldRegs[0].vStart;
            gViSavedXScale = a;
            *word = 0x21A;
            gViSavedHStart = b;
            gViSavedYScale = c;
            osViModePalLpn1.fldRegs[0].yScale = 0x358;
            gViSavedVStart = d;
            osViModePalLpn1.comRegs.hStart = b + 0xFFFF0;
            osViModePalLpn1.fldRegs[0].vStart = 0x320258;
        }
        gViUnblanked = 1;
        osViBlack(0);
    }
    osViSwapBuffer(gFramebuffers[framebuffer * 2]);
    VideoKick();
}
