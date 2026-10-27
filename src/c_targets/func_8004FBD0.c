/* kmc-flags: -g */
#include "offroad_types.h"

extern void * volatile D_800849FC, * volatile D_800849F8;
extern volatile s32 D_800963A8, D_8012C220, D_80096998;
extern volatile u16 D_80094A64, D_800904B8;
extern u32 D_800971AC[];
extern OffroadOSTask D_80084A08;
extern void func_8005DAC0(void *), func_8004FE8C(void *);
extern void func_8004FEC4(s32);

/* Video task selector. With no task in flight, launch a queued one (the
   display-list path via func_8005DAC0, otherwise func_8004FE8C), relaunch
   the graphics task once if D_80094A64 asks for it, or else pick a free
   framebuffer slot for the ready display list, fill in the graphics task
   (func_8004FEC4) and launch it. */
void func_8004FBD0(void)
{
    void *task;
    s32 slot;
    s32 i;
    u32 offset;

    if (D_800849FC) {
        return;
    }
    task = D_800849F8;
    if (task) {
        slot = D_800963A8;
        D_800849FC = task;
        D_800849F8 = 0;
        if (slot >= 0) {
            D_80094A64 = 1;
            D_800904B8 = 0;
            func_8005DAC0(task);
        } else {
            D_800904B8 = 1;
            func_8004FE8C(task);
        }
        return;
    }
    if (D_80094A64) {
        D_80094A64 = 0;
        func_8004FE8C(&D_80084A08);
        return;
    }
    if (D_8012C220 < 0 && D_800963A8 < 0 && D_80096998 >= 0) {
        for (i = 0, offset = 0; i < 2; i++, offset += 8) {
            if (*(u32 *)((u8 *)D_800971AC + offset)) {
                *(u32 *)((u8 *)D_800971AC + offset) = 0;
                D_800963A8 = D_80096998;
                D_8012C220 = i;
                D_80096998 = -1;
                D_80084A08.flags = 0;
                func_8004FEC4(D_800963A8);
                func_8004FE8C(&D_80084A08);
                return;
            }
        }
    }
}
