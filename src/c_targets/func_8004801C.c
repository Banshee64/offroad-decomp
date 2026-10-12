/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u16 id;
    u16 unk2[3];
} Entry80081850;

extern Entry80081850 D_80081850[];
extern void func_8005276C(u16);

void func_8004801C(u32 index)
{
    func_8005276C(D_80081850[index / 3].id);
}
