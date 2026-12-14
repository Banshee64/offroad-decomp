/* kmc-flags: -g */
/* kmc-rodata: 0x80087A98 92 */
#include "offroad_types.h"

extern u32 osTvType;
extern s32 gPakReady[];
extern s32 gPakNoteCreated;
extern u8 gPakGameName[];
extern u8 gPakExtName[];
extern u8 gPakFs[][104];
extern u8 gCabinetLamps[];
extern s32 PakInitPort(s32);
extern s32 PakFindFile(void *, u32, u32, void *, void *, s32 *);
extern s32 PakAllocateFile(void *, u32, u32, void *, void *, s32 *);
extern s32 PakWriteNote(void *, s32 *, u32 *);

/* Run the pak routine on the separate pak stack that grows down from
   gCabinetLamps; retail keeps the stack top in a frame slot (sp+0x18) and
   switches through $8 around each call. */
#define PAK_STACK_ENTER(top) \
    __asm__ volatile("lw $8, %0\n\tsw $29, 0($8)\n\taddiu $8, $8, -8\n\taddu $29, $8, $0" : : "m"(top) : "$8", "memory")
#define PAK_STACK_LEAVE() __asm__ volatile("addiu $29, $29, 8\n\tlw $29, 0($29)" : : : "memory")

/* Open the game's Controller Pak note on `port`, creating it when it does
   not exist yet (gPakNoteCreated), and write `block` to it. Returns 0 on
   success, 3 when the pak is full; the other codes follow PakLoadSave. */
s32 PakWriteSave(s32 port, u32 *block)
{
    u8 *top;
    s32 file;
    s32 state;
    u32 game;
    s32 result;

    top = gCabinetLamps;
    state = 0;
    game = 0x4E4F4645;
    gPakNoteCreated = 0;
    if (osTvType == 0) {
        game = 0x4E4F4650;
    }
    if (gPakReady[port] == 0) {
        result = PakInitPort(port);
        if (result != 0) {
            return result;
        }
    }
    for (;;) {
        switch (state) {
        case 0:
            PAK_STACK_ENTER(top);
            result = PakFindFile(gPakFs[port], 0x3544, game, gPakGameName, gPakExtName, &file);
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
            result = PakAllocateFile(gPakFs[port], 0x3544, game, gPakGameName, gPakExtName, &file);
            PAK_STACK_LEAVE();
            switch (result) {
            case 0:
                gPakNoteCreated = 1;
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
            result = PakWriteNote(gPakFs[port], &file, block);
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
