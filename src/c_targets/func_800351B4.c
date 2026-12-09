/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    u32 flags;
    u8 unk4[0x2F4 - 4];
} Record80103BF0; /* 0x2F4 bytes */

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 D_8015E5B4;
extern s32 gGameMode;
extern s32 D_8015E5D0;
extern s32 D_80105D84;
extern s32 D_800903F4;
extern Record80103BF0 gRacers[];
extern s32 gPlayerRacers[];
extern s32 gNumPlayers;
extern u32 gRaceTimeLeft;   /* countdown */
extern u32 gAnnouncerEvents;
extern s32 D_80094970;
extern s32 D_800D541C;
extern void TaskSetNext(u32 callback, s32 delay);
extern void RaceFinishTask(void);

void RaceTimerStep(void)
{
    u32 hidden;
    u32 count;

    D_8015E5B4 = 0;
    if (gGameMode != 4) {
        hidden = gRacers[gPlayerRacers[0]].flags & 8;
        if (gNumPlayers == 2) {
            hidden |= gRacers[gPlayerRacers[1]].flags & 8;
        }
        count = gRaceTimeLeft;
        if (count < gCurrentTask[5] && ((count < 11) & (hidden == 0))) {
            if (count == 10) {
                gAnnouncerEvents |= 1;
            } else if (count < 4 && gNumPlayers == 1) {
                SoundPlayInOwnSlot(960);
            }
            if (gRaceTimeLeft == 0 && gNumPlayers == 1) {
                D_80094970 = 1;
                if (D_80105D84 == 0) {
                    D_800D541C = 1;
                }
            }
        }
        gCurrentTask[5] = gRaceTimeLeft;
        TaskSetNext(gCurrentTask[1], 1);
    } else {
        D_8015E5D0 = 1;
        if (D_80105D84 == 0) {
            D_800903F4 = 1;
        }
        TaskSetNext((u32)RaceFinishTask, 1);
    }
}
