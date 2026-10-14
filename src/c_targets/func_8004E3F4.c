/* kmc-flags: -g */
/* kmc-rodata: 0x80087A98 92 */
#include "offroad_types.h"

extern u32 D_80000300;
extern s32 D_800839C4[];
extern s32 D_800839D4;
extern u8 D_800839B0[];
extern u8 D_800839C0[];
extern u8 D_800D5328[][104];
extern u8 D_80094960[];
extern s32 func_8004E680(s32);
extern s32 func_8004D5C0(void *, u32, u32, void *, void *, s32 *);
extern s32 func_8004D65C(void *, u32, u32, void *, void *, s32 *);
extern s32 func_8004DB48(void *, s32 *, u32 *);

/* Run the pak routine on the separate pak stack that grows down from
   D_80094960; retail keeps the stack top in a frame slot (sp+0x18) and
   switches through $8 around each call. */
#define PAK_STACK_ENTER(top) \
    __asm__ volatile("lw $8, %0\n\tsw $29, 0($8)\n\taddiu $8, $8, -8\n\taddu $29, $8, $0" : : "m"(top) : "$8", "memory")
#define PAK_STACK_LEAVE() __asm__ volatile("addiu $29, $29, 8\n\tlw $29, 0($29)" : : : "memory")

/* Open the game's Controller Pak note on `port`, creating it when it does
   not exist yet, and read it into `block`. Returns 0 on success; the other
   codes follow func_8004E248. */
s32 func_8004E3F4(s32 port, u32 *block)
{
    u8 *top;
    s32 file;
    s32 state;
    u32 game;
    s32 result;

    top = D_80094960;
    state = 0;
    game = 0x4E4F4645;
    D_800839D4 = 0;
    if (D_80000300 == 0) {
        game = 0x4E4F4650;
    }
    if (D_800839C4[port] == 0) {
        result = func_8004E680(port);
        if (result != 0) {
            return result;
        }
    }
    for (;;) {
        switch (state) {
        case 0:
            PAK_STACK_ENTER(top);
            result = func_8004D5C0(D_800D5328[port], 0x3544, game, D_800839B0, D_800839C0, &file);
            PAK_STACK_LEAVE();
            switch (result) {
            case 0:
                state = 2;
                break;
            case 2:
                return 5;
            case 3:
            case 4:
                return 6;
            case 5:
                state = 1;
                break;
            default:
                return 1;
            }
            break;
        case 1:
            PAK_STACK_ENTER(top);
            result = func_8004D65C(D_800D5328[port], 0x3544, game, D_800839B0, D_800839C0, &file);
            PAK_STACK_LEAVE();
            switch (result) {
            case 0:
                D_800839D4 = 1;
                state = 2;
                break;
            case 2:
                return 5;
            case 3:
            case 4:
                return 6;
            case 7:
            case 8:
            case 9:
                return 3;
            default:
                return 1;
            }
            break;
        case 2:
            PAK_STACK_ENTER(top);
            result = func_8004DB48(D_800D5328[port], &file, block);
            PAK_STACK_LEAVE();
            switch (result) {
            case 0:
                return 0;
            case 2:
                return 5;
            case 3:
            case 4:
                return 6;
            case 6:
                return 4;
            default:
                return 1;
            }
        }
    }
}
