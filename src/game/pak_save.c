/* Controller Pak save files (0x8004E0F0-0x8004E8E0).
 * One retail object: a pad word follows it. */
/* module: 0x8004E0F0 0x8004E8E0 */
/* kmc-flags: -g */
/* kmc-rodata: 0x80087A60 */
#include "offroad_os.h"
#include "offroad_types.h"
#include "offroad_race.h"

extern u8 gPakExtName[], gPakGameName[];
extern s32 PakInitPort(s32);
extern u32 PakSaveChecksum(u32 *);
extern s32 gPakNoteCreated;
extern void *func_80069800(void *, int, u32);

/* 1 when port's pak is ready, has no note of ours and cannot take one: less
   than 0x800 bytes free, or all 16 note slots answer osPfsFileState. Else 0.
   Every exit goes through `done` (direct returns change 22 words). */
s32 PakIsFull(u32 port)
{
    OSPfsState state;
    s32 file;
    u32 free_bytes;
    OSPfs *device;
    u32 offset;
    u8 * base;
    u32 loop_offset;
    u8 * loop_base;
    u32 game = 0x4e4f4645U;
    s32 result;
    if (!osTvType) game = 0x4e4f4650U;
    if (!gPakReady[port]) { result = 0; goto done; }
    result = port * 13;
    offset = (u32)result << 3;
    base = (u8 *)gPakFs;
    device = (OSPfs *)(offset + (unsigned long)base);
    if (!PakFindFile(device, 0x3544, game, gPakGameName, gPakExtName, &file)) {
        result = 0; goto done;
    }
    if (osPfsFreeBlocks(device, (s32 *)&free_bytes)) { result = 0; goto done; } /* retail compares the count unsigned */
    if (free_bytes < 0x800) { result = 1; goto done; }
    file = 0;
    loop_offset = offset;
    loop_base = base;
    do {
        if (osPfsFileState((OSPfs *)(loop_offset + (unsigned long)loop_base), file, &state)) { result = 0; goto done; }
        file++;
    } while (file < 16);
    result = 1;
done:
    return result;
}

/* 0 when PadHasNoPak returns 0, otherwise 1. The case order (1, 0,
   default) decides the branch layout: retail keeps the beq for case 1 and a
   separate jump for default, which only survive when case 1 comes first. */

s32 PakCheckNoPak(void)
{
    s32 result;

    switch (PadHasNoPak()) {
    case 1:
        result = 1;
        break;
    case 0:
        result = 0;
        break;
    default:
        result = 1;
        break;
    }
    return result;
}

/* Find the game's Controller Pak note on `port` (company/game code
   0x3544 with game code "NOFE", or "NOFP" when osTvType is clear) and
   read it into `block`. Returns 0 on success, 4 when the block's
   checksum (word 2) is wrong; other codes come from the pak calls. */
s32 PakLoadSave(s32 port, u32 *block)
{
    s32 file;
    s32 state = 0;
    u32 game = 0x4E4F4645;
    s32 result;

    if (osTvType == 0) {
        game = 0x4E4F4650;
    }
    if (gPakReady[port] == 0) {
        result = PakInitPort(port);
        if (result != 0) {
            return result;
        }
    }
    while (1) {
        switch (state) {
        case 0:
            result = PakFindFile(&gPakFs[port], 0x3544, game, gPakGameName, gPakExtName, &file);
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
                PakSaveClear(block);
                return 0;
            default:
                return 1;
            }
            break;
        case 1:
            result = PakReadNote(&gPakFs[port], &file, block);
            switch (result) {
            case 0:
                return (PakSaveChecksum(block) != block[2]) ? 4 : 0;
            case 1:
                return 1;
            case 2:
                return 5;
            case 3:
            case 4:
                return 6;
            case 5:
                PakSaveClear(block);
                return 0;
            case 6:
                return 4;
            default:
                return 1;
            }
        }
    }
}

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

    top = &gCabinetLamps; /* the pak stack grows down from here */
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
            result = PakFindFile(&gPakFs[port], 0x3544, game, gPakGameName, gPakExtName, &file);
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
            result = PakAllocateFile(&gPakFs[port], 0x3544, game, gPakGameName, gPakExtName, &file);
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
            result = PakWriteNote(&gPakFs[port], &file, block);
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

/* Run the pak routine on the separate pak stack that grows down from
   gCabinetLamps; retail keeps the stack top in a frame slot and switches
   through $8 around each call. */
#define PAK_STACK_ENTER(top) \
    __asm__ volatile("lw $8, %0\n\tsw $29, 0($8)\n\taddiu $8, $8, -8\n\taddu $29, $8, $0" : : "m"(top) : "$8", "memory")
#define PAK_STACK_LEAVE() __asm__ volatile("addiu $29, $29, 8\n\tlw $29, 0($29)" : : : "memory")

/* Initialise the Controller Pak on `port`. On status 10 (PFS_ERR_ID_FATAL, as
   a Rumble Pak answers) try osMotorInit: a Rumble Pak sets gRumblePresent and
   returns 1. Status 2 retries. Returns 0 when the pak is ready, 6 for statuses
   3/4, 2 for status 10 without a Rumble Pak, else 1. */
s32 PakInitPort(s32 port)
{
    u8 *top;
    s32 result;

    top = &gCabinetLamps; /* the pak stack grows down from here */
    PAK_STACK_ENTER(top);
    gRumblePresent[port] = 0;
    gPakReady[port] = 0;
    result = PakInit(&gPakFs[port], port);
    PAK_STACK_LEAVE();
    if (result == 10) {
        s32 motorResult;

        PAK_STACK_ENTER(top);
        motorResult = RumbleInit(&gRumbleFs[port], port);
        PAK_STACK_LEAVE();
        if (motorResult == 0) {
            gRumblePresent[port] = 1;
            return 1;
        }
    }
    switch (result) {
    case 0:
        gPakReady[port] = 1;
        return 0;
    case 2:
        return PakInitPort(port);
    case 3:
    case 4:
        return 6;
    case 10:
        return 2;
    default:
        return 1;
    }
}

/* Repair the pak ID on `port` (osPfsRepairId) and map the status to the game's pak result code. */
s32 PakCheckRepair(s32 port)
{
    switch (PakRepairId(&gPakFs[port])) {
    case 0:
        return 0;
    case 2:
        return 5;
    case 3:
    case 4:
        return 6;
    case 10:
        return 2;
    default:
        return 1;
    }
}

/* XOR the 0x800-byte save block with its checksum word temporarily cleared. */
u32 PakSaveChecksum(u32 *block) {
    u32 checksum = 0;
    u32 saved = block[2];
    u32 count = 0;
    u32 *cursor = block;
    block[2] = 0;
    do {
        checksum ^= *cursor++;
    } while (++count < 0x200);
    block[2] = saved;
    return checksum;
}

/* Clear the 0x800-byte save block (memset) and set its eight bytes 12..19 to 1. */
void PakSaveClear(u32 *block) {
    int count;
    int enabled;
    unsigned long cursor;
    func_80069800(block, 0, 0x800);
    enabled = 1;
    count = 7;
    cursor = (unsigned long)block + 7;
    do {
        *(u8 *)(cursor + 12) = enabled;
        cursor--;
    } while (--count >= 0);
}
