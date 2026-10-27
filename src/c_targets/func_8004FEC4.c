/* kmc-flags: -g */
#include "offroad_types.h"

/* One RSP display-list command (gbi Gfx words). */
typedef struct DisplayCommand {
    u32 w0;
    u32 w1;
} DisplayCommand;

/* gSPSegment: G_MOVEWORD (0xBC) to G_MW_SEGMENT (6) at offset segment * 4. */
#define SEGMENT_COMMAND(pkt, segment, base)                                  \
    {                                                                        \
        DisplayCommand *_g = (pkt);                                          \
        _g->w0 = 0xBC000006 | ((segment) * 4 << 8);                          \
        _g->w1 = (base);                                                     \
    }

extern u32 D_80105EB0[][5], D_800971A8[][2];
extern volatile s32 D_8012C220;
extern u8 D_80069D70[], D_80069CA0[], D_800849E0[];
extern OffroadOSTask D_80084A08;

/* Point segments 1 and 2 at the current and the other D_800971A8 buffer
   (G_MOVEWORD/G_MW_SEGMENT), then fill in the graphics task for the given
   slot's display list. */
void func_8004FEC4(s32 index)
{
    DisplayCommand *commands = (DisplayCommand *)(unsigned long)D_80105EB0[index][0];

    SEGMENT_COMMAND(commands++, 1, D_800971A8[D_8012C220][0] - 0x80000000U);
    SEGMENT_COMMAND(commands++, 2, D_800971A8[D_8012C220 ^ 1][0] - 0x80000000U);
    D_80084A08.ucodeBootSize = D_80069D70 - D_80069CA0;
    D_80084A08.dataPtr = (void *)(unsigned long)D_80105EB0[index][0];
    D_80084A08.dataSize = D_80105EB0[index][2];
    D_80084A08.outputBuffSize = D_800849E0;
}

void func_8004FF9C(void) {}
