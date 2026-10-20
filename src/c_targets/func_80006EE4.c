/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 words[11];
} Record44; /* 44 bytes */

extern s32 D_801001F4;
extern s32 D_8006D0A0;
extern u8 *volatile D_80100100;
extern u8 D_80094A70[];
extern volatile s32 D_801067C4;
extern volatile s32 D_80096170;
extern volatile s32 D_80097174;
extern s32 D_8010227C;
extern s32 D_80105F18;
extern s32 D_80096A50[];
extern s32 D_80097128;
extern Record44 D_8006C4C4;   /* template */
extern Record44 D_80102288[];
extern Record44 D_80094A08[];
extern Record44 D_8015E698;
extern void func_80004644(Record44 *);
extern u32 *func_80043E28(void (*)(void), u32);
extern void func_80004420(void);

/* Reset the race-start view state: clear the player/mode globals, point the
   camera record cursor at its table, select the start view for the current
   course, copy the 44-byte view template into the three view records and
   start the camera task. The four volatile globals are stored in source
   order in retail (func_80007088 declares D_80100100/D_801067C4 volatile
   too, and still matches with the other two volatile). */
void func_80006EE4(void)
{
    D_801001F4 = 0;
    D_8006D0A0 = 0;
    D_80100100 = D_80094A70;
    D_801067C4 = 0;
    D_80096170 = 0;
    D_80097174 = 0;
    D_8010227C = 7;
    D_80105F18 = D_80096A50[D_80097128];
    D_80102288[0] = D_8006C4C4;
    D_80094A08[0] = D_8006C4C4;
    D_8015E698 = D_8006C4C4;
    func_80004644(&D_80102288[0]);
    func_80043E28(func_80004420, 0xC000)[5] = 0;
}
