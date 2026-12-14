/* kmc-flags: -g */
#include "offroad_os.h"
/* 1 when port's pak is ready, has no note of ours and cannot take one: less
   than 0x800 bytes free, or all 16 note slots answer osPfsFileState. Else 0.
   Every exit goes through `done` (direct returns change 22 words). */
extern u32 osTvType, gPakReady[];
extern OSPfs gPakFs[];
extern u8 gPakExtName[], gPakGameName[];
extern s32 PakFindFile(OSPfs *, u32, u32, void *, void *, s32 *);
extern s32 osPfsFreeBlocks(OSPfs *, u32 *), osPfsFileState(OSPfs *, s32, void *);
s32 PakIsFull(u32 port)
{
    u8 state[32];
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
    if (osPfsFreeBlocks(device, &free_bytes)) { result = 0; goto done; }
    if (free_bytes < 0x800) { result = 1; goto done; }
    file = 0;
    loop_offset = offset;
    loop_base = base;
    do {
        if (osPfsFileState((OSPfs *)(loop_offset + (unsigned long)loop_base), file, state)) { result = 0; goto done; }
        file++;
    } while (file < 16);
    result = 1;
done:
    return result;
}
