/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gFbDrawing, gFbWaiting;
extern s32 gViFirstFrame, D_80100138;
extern s32 osTvType, gViUnblanked;
extern u32 gViSpecialFeatures, gViSavedXScale, gViSavedHStart, gViSavedYScale, gViSavedVStart;
extern u32 D_80084D5C, D_80084D60, D_8008561C, D_80085620;
extern u32 D_800851BC, D_800851C0, D_800851CC, D_800851D0;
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
            u32 *word = &D_80084D60;
            u32 a = *word;
            u32 b = D_80084D5C;
            *word = 0x21A;
            gViSavedHStart = b;
            gViSavedXScale = a;
            D_80084D5C = b + 0xFFFF0;
        } else if (osTvType == 2) {
            u32 *word = &D_80085620;
            u32 a = *word;
            u32 b = D_8008561C;
            *word = 0x21A;
            gViSavedHStart = b;
            gViSavedXScale = a;
            D_8008561C = b + 0xFFFF0;
        } else {
            u32 *word = &D_800851C0;
            u32 a = *word;
            u32 b = D_800851BC;
            u32 c = D_800851CC;
            u32 d = D_800851D0;
            gViSavedXScale = a;
            *word = 0x21A;
            gViSavedHStart = b;
            gViSavedYScale = c;
            D_800851CC = 0x358;
            gViSavedVStart = d;
            D_800851BC = b + 0xFFFF0;
            D_800851D0 = 0x320258;
        }
        gViUnblanked = 1;
        osViBlack(0);
    }
    osViSwapBuffer(gFramebuffers[framebuffer * 2]);
    VideoKick();
}
