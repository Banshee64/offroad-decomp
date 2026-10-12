/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_801001F4;
extern u8 D_8006C4B4[];
extern u8 D_80094A08[];
extern u8 D_80102288[];
extern void func_80004C50(void *);
extern void func_80006228(void *);
extern void func_80004644(void *);
extern void func_80005D58(void);

/* Two 44-byte records indexed by D_801001F4. */
void func_80005810(void)
{
    func_80004C50(D_8006C4B4);
    func_80006228(D_80094A08 + D_801001F4 * 0x2C);
    func_80004644(D_80102288 + D_801001F4 * 0x2C);
    func_80005D58();
}
