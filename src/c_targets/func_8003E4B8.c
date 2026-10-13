/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 D_80096990;
extern float D_8010337C;
extern float D_80097158;
extern void func_8003E9DC(float, float, s32 *, s32, s32);
extern void func_8003E5CC(float, float, s32 *, s32, s32 *);
extern void func_8003E69C(float, float, s32 *, s32, s32 *, s32);

/* As func_8003E550, but flag 8 records go to func_8003E9DC first. */
void func_8003E4B8(float x, float y, s32 *record, s32 d)
{
    s32 flags = record[0];
    s32 n;

    D_80096990 = d;
    if (flags & 8) {
        func_8003E9DC(x, y, record, d, flags & 1);
        return;
    }
    D_8010337C = x;
    D_80097158 = y;
    if (flags & 1) {
        n = record[1];
        func_8003E69C(((float *)record)[5] - x, ((float *)record)[7] - y, record, d, record, n);
    } else {
        func_8003E5CC(x, y, record, d, record);
    }
}
