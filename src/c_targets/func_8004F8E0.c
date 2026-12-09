/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gFbDrawing, gFbWaiting;
extern s32 gViFirstFrame, D_80100138;
extern s32 D_80000300, D_800963D8;
extern u32 D_8006D0C4, D_800971A0, D_8009698C, D_80097134, D_800928D0;
extern u32 D_80084D5C, D_80084D60, D_8008561C, D_80085620;
extern u32 D_800851BC, D_800851C0, D_800851CC, D_800851D0;
extern void *gFramebuffers[];
extern void func_8005DF50(u32), func_8005E400(s32), func_8005E0C0(void *);
extern void VideoKick(void);

void VideoOnDpDone(void)
{
    s32 framebuffer = gFbDrawing;

    gFbDrawing = -1;
    gFbWaiting = framebuffer;
    if (gViFirstFrame) {
        D_80100138 = 1;
        func_8005DF50(D_8006D0C4);
        gViFirstFrame = 0;
        if (D_80000300 == 1) {
            u32 *word = &D_80084D60;
            u32 a = *word;
            u32 b = D_80084D5C;
            *word = 0x21A;
            D_8009698C = b;
            D_800971A0 = a;
            D_80084D5C = b + 0xFFFF0;
        } else if (D_80000300 == 2) {
            u32 *word = &D_80085620;
            u32 a = *word;
            u32 b = D_8008561C;
            *word = 0x21A;
            D_8009698C = b;
            D_800971A0 = a;
            D_8008561C = b + 0xFFFF0;
        } else {
            u32 *word = &D_800851C0;
            u32 a = *word;
            u32 b = D_800851BC;
            u32 c = D_800851CC;
            u32 d = D_800851D0;
            D_800971A0 = a;
            *word = 0x21A;
            D_8009698C = b;
            D_80097134 = c;
            D_800851CC = 0x358;
            D_800928D0 = d;
            D_800851BC = b + 0xFFFF0;
            D_800851D0 = 0x320258;
        }
        D_800963D8 = 1;
        func_8005E400(0);
    }
    func_8005E0C0(gFramebuffers[framebuffer * 2]);
    VideoKick();
}
