/* kmc-flags: -g */
/* kmc-rodata: 0x80087B80 20 */
#include "offroad_types.h"

extern u8 D_801039A0[];
extern s32 func_800623F0(void *, s32 *, s32);
extern void func_8004F7F0(void);
extern void func_8004F8E0(void);
extern void func_8004FAA8(void);
extern void func_8004FBD0(void);
extern void func_8004FD3C(void);

/* Thread entry (started by 8004F148): block on the message queue at
   D_801039A0 and run the handler for each request code 1..5. */
void func_8004F6F4(void *arg)
{
    s32 msg;

    for (;;) {
        func_800623F0(D_801039A0, &msg, 1);
        switch (msg) {
        case 1:
            func_8004F7F0();
            break;
        case 2:
            func_8004F8E0();
            break;
        case 3:
            func_8004FAA8();
            break;
        case 4:
            func_8004FBD0();
            break;
        case 5:
            func_8004FD3C();
            break;
        }
    }
}
