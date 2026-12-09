/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    u32 flags;
    u8 unk4[0x2F4 - 4];
} Record80103BF0; /* 0x2F4 bytes */

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gScreenBlanked;
extern s32 gGameMode;
extern s32 gRaceTimeUp;
extern s32 gLinkSession;
extern s32 gRaceEndReady;
extern Record80103BF0 gRacers[];
extern s32 gPlayerRacers[];
extern s32 gNumPlayers;
extern u32 gRaceTimeLeft;   /* countdown */
extern u32 gAnnouncerEvents;
extern s32 gTimeUpLocal;
extern s32 gTimeUpAll;
extern void TaskSetNext(u32 callback, s32 delay);
extern void RaceFinishTask(void);

void RaceTimerStep(void)
{
    u32 hidden;
    u32 count;

    gScreenBlanked = 0;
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
                gTimeUpLocal = 1;
                if (gLinkSession == 0) {
                    gTimeUpAll = 1;
                }
            }
        }
        gCurrentTask[5] = gRaceTimeLeft;
        TaskSetNext(gCurrentTask[1], 1);
    } else {
        gRaceTimeUp = 1;
        if (gLinkSession == 0) {
            gRaceEndReady = 1;
        }
        TaskSetNext((u32)RaceFinishTask, 1);
    }
}
