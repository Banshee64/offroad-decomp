/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_80000300;
extern s32 D_800839C4[];
extern u8 D_800839B0[];
extern u8 D_800839C0[];
extern u8 D_800D5328[][104];
extern s32 func_8004E680(s32);
extern s32 func_8004D5C0(void *, u32, u32, void *, void *, s32 *);
extern s32 func_8004D8DC(void *, s32 *, u32 *);
extern u32 func_8004E858(u32 *);
extern void func_8004E890(u32 *);

/* Find the game's Controller Pak note on `port` (company/game code
   0x3544 with game code "NOFE", or "NOFP" when D_80000300 is clear) and
   read it into `block`. Returns 0 on success, 4 when the block's
   checksum (word 2) is wrong; other codes come from the pak calls. */
s32 func_8004E248(s32 port, u32 *block)
{
    s32 file;
    s32 state = 0;
    u32 game = 0x4E4F4645;
    s32 result;

    if (D_80000300 == 0) {
        game = 0x4E4F4650;
    }
    if (D_800839C4[port] == 0) {
        result = func_8004E680(port);
        if (result != 0) {
            return result;
        }
    }
    while (1) {
        switch (state) {
        case 0:
            result = func_8004D5C0(D_800D5328[port], 0x3544, game, D_800839B0, D_800839C0, &file);
            switch (result) {
            case 0:
                state = 1;
                break;
            case 1:
                return 1;
            case 2:
                return 5;
            case 3:
            case 4:
                return 6;
            case 5:
                func_8004E890(block);
                return 0;
            default:
                return 1;
            }
            break;
        case 1:
            result = func_8004D8DC(D_800D5328[port], &file, block);
            switch (result) {
            case 0:
                return (func_8004E858(block) != block[2]) ? 4 : 0;
            case 1:
                return 1;
            case 2:
                return 5;
            case 3:
            case 4:
                return 6;
            case 5:
                func_8004E890(block);
                return 0;
            case 6:
                return 4;
            default:
                return 1;
            }
        }
    }
}
