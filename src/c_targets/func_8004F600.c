/* kmc-flags: -g */
#include "offroad_types.h"

/* One RSP display-list command (gbi Gfx words). */
typedef struct DisplayCommand {
    u32 w0;
    u32 w1;
} DisplayCommand;

/* gbi commands without parameters: gDPFullSync (0xE9), gSPEndDisplayList (0xB8). */
#define NO_PARAM_COMMAND(pkt, command)                                       \
    {                                                                        \
        DisplayCommand *_g = (pkt);                                          \
        _g->w0 = (u32)(command) << 24;                                       \
        _g->w1 = 0;                                                          \
    }

extern DisplayCommand *D_80103894;
extern volatile s32 D_801001E8;
extern u32 D_80103AE0;
extern u32 D_80105EB0[][5];
extern volatile s32 D_80096998;
extern void func_8004FE60(void);

/* Close the frame's display list and record its length for the current slot. */
void func_8004F600(void)
{
    u32 length;

    D_80103AE0++;
    NO_PARAM_COMMAND(D_80103894++, 0xE9);
    NO_PARAM_COMMAND(D_80103894++, 0xB8);
    length = (u32)(unsigned long)D_80103894 - D_80105EB0[D_801001E8][0];
    D_80105EB0[D_801001E8][2] = length;
    D_80096998 = D_801001E8;
    D_801001E8 = -1;
    func_8004FE60();
}
