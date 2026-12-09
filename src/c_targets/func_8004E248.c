/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 D_80000300;
extern s32 gPakReady[];
extern u8 gPakGameName[];
extern u8 gPakExtName[];
extern u8 gPakFs[][104];
extern s32 PakInitPort(s32);
extern s32 PakFindFile(void *, u32, u32, void *, void *, s32 *);
extern s32 PakReadNote(void *, s32 *, u32 *);
extern u32 PakSaveChecksum(u32 *);
extern void PakSaveClear(u32 *);

/* Find the game's Controller Pak note on `port` (company/game code
   0x3544 with game code "NOFE", or "NOFP" when D_80000300 is clear) and
   read it into `block`. Returns 0 on success, 4 when the block's
   checksum (word 2) is wrong; other codes come from the pak calls. */
s32 PakLoadSave(s32 port, u32 *block)
{
    s32 file;
    s32 state = 0;
    u32 game = 0x4E4F4645;
    s32 result;

    if (D_80000300 == 0) {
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
            result = PakFindFile(gPakFs[port], 0x3544, game, gPakGameName, gPakExtName, &file);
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
            result = PakReadNote(gPakFs[port], &file, block);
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
