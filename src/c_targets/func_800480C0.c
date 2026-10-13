/* kmc-flags: -g */
#include "offroad_types.h"

extern s16 D_80081810[];
extern s16 D_80081818[];
extern s16 D_80081820[];
extern void func_80048068(s16);

/* Call func_80048068 for each id in one of three -1-terminated lists. The
   explicit case 2 shapes the retail decision tree. */
void func_800480C0(s32 set)
{
    s16 *list;

    switch (set) {
    case 0:
        list = D_80081810;
        break;
    case 1:
        list = D_80081818;
        break;
    case 2:
    default:
        list = D_80081820;
        break;
    }
    while (*list != -1) {
        func_80048068(*list++);
    }
}
