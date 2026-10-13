/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 D_80096990;
extern float D_8010337C;
extern float D_80097158;
extern void func_8003E5CC(float, float, s32 *, s32, s32 *);
extern void func_8003E69C(float, float, s32 *, s32, s32 *, s32);

/* Record the query point, then test it against record: flag 1 records
   relative to their origin via func_8003E69C, the rest via func_8003E5CC. */
void func_8003E550(float x, float y, s32 *record, s32 d)
{
    s32 flag = record[0];

    D_80096990 = d;
    D_8010337C = x;
    D_80097158 = y;
    if (flag & 1) {
        s32 n = record[1];
        func_8003E69C(((float *)record)[5] - x, ((float *)record)[7] - y, record, d, record, n);
    } else {
        func_8003E5CC(x, y, record, d, record);
    }
}
