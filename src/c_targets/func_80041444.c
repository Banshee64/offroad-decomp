/* kmc-flags: -g */
/* Runs one setup frame for each of the two player views, then hands the frame loop to func_800416F8. */
#include "offroad_types.h"
extern s32 D_800969AC, D_8006D0A0, D_8006EC20, D_8009639C;
extern u32 D_8009599C, D_80102210, D_8012C500;
extern u8 D_80094A70[], D_80094AB8[];
extern void *D_80100100;
extern u32 D_800CF60C[];
extern u32 *D_80103AFC;
extern void (*D_8012C350)(void);
extern void func_800416F8(void), func_80016A28(s32), func_80043EFC(void);
extern s32 func_80045020(s32), func_8004F6CC(s32);
extern void func_80044C14(s32, s32), func_8001856C(s32);
extern void func_8004D160(void), func_8001775C(s32), func_800451D0(s32);
extern void func_80011BD0(void), func_80044F68(s32), func_80044EF0(void);
extern void func_800380E0(u32), func_80030C50(void);
extern void func_8004F600(void), func_80048358(void);

void func_80041444(void)
{
    s32 count;

    D_800969AC = 2;
    func_80043EFC();
    D_8009599C = 0;
    D_8006D0A0 = 0;
    D_80100100 = D_80094A70;
    func_80016A28(1);
    count = func_80045020(D_8006D0A0);
    func_80044C14(count, D_8006D0A0);
    func_8001856C(D_8006D0A0);
    if (D_80103AFC[D_800CF60C[D_8006D0A0] * 4] & 4) func_8004D160();
    else func_8001775C(0);
    func_800451D0(D_8006D0A0);
    func_80011BD0();
    if (!D_8006EC20 && D_80102210 - 3 < 2) {
        func_800380E0(D_8009599C);
    }
    func_8004F6CC(0);
    func_8004F600();
    D_8009599C = 1;
    D_8006D0A0 = 1;
    D_80100100 = D_80094AB8;
    func_80016A28(1);
    count = func_80045020(D_8006D0A0);
    func_80044C14(count, D_8006D0A0);
    func_8001856C(D_8006D0A0);
    if (D_80103AFC[D_800CF60C[D_8006D0A0] * 4] & 4) func_8004D160();
    else func_8001775C(0);
    func_800451D0(D_8006D0A0);
    func_80011BD0();
    if (!D_8006EC20 && D_80102210 - 3 < 2) {
        func_800380E0(D_8009599C);
    }
    func_80044F68(1 - D_8006D0A0);
    func_80044EF0();
    func_80030C50();
    func_8004F6CC(0);
    func_8004F600();
    D_8009639C = 1;
    func_80048358();
    D_8012C350 = func_800416F8;
    D_8012C500++;
    D_8009599C ^= 1;
}
