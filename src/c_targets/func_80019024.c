/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_race.h"

typedef void (*Task)(void);



extern GameTask *gCurrentTask; /* current scheduler context */
extern Racer gRacers[];
extern RaceLinkPacket *gLinkPackets;
extern SceneObject *gMarkers[];
extern s32 gPlayerRacers[];
extern s32 gLinkDisabled, gLinkSlot;
extern s32 gLocalRaceStarted, gRaceTimeUp;
extern u32 gRaceTimeLeft, gRandIndex, gLinkSyncTimeLeft, gGameMode;
extern u32 gLinkPresentMask, gLinkSlotMask, gLinkHeaderFlags;
extern s32 gLinkPlayerCount, gNumHumanRacers, gHudRacerCount, gNumRacers;
extern s32 gTimeUpLocal, gNumPlayers, gLinkSession;
extern u32 gLow16Mask;
extern s32 gRaceStarted, gRaceEndReady, gTimeUpAll;
extern void AiControl(Racer *);
extern void PlayerUpdateInput(s32);
extern void LinkSendStub(void);
extern void ArcadeStubCount(s32);
extern void ObjFree(SceneObject *);
extern RaceCountdownTask *TaskCreate(Task, u32);
extern u32 *TaskCreateRaw(Task, u32);
extern void RaceEndCountdownTask(void);
extern void TaskSetNext(u32 callback, s32 delay);

/* Link-play host task: runs PlayerUpdateInput for each local player, then, while
   a link session is active (gLinkSession), scans the player slots: drops
   players whose link bit vanished from gLinkPresentMask (ending the session when
   fewer than two remain), adopts the highest active slot's settings, and
   counts slots flagged 0x100/0x800/0x200 into the all-ready flags
   gRaceStarted, gTimeUpAll and gRaceEndReady. When gTimeUpAll is set it starts
   task RaceEndCountdownTask. */
void RaceInputTask(void)
{
    s32 ready = 0;
    s32 fast = 0;
    s32 done = 0;
    s32 best;
    s32 i;
    s32 j;
    s32 flags;
    s32 slot;
    s32 bit;
    s32 header;
    Racer *racer;
    RaceLinkPacket *packet;
    RaceCountdownTask *task;

    if (gRaceTimeLeft != 0 && gTimeUpLocal != 0) {
        gTimeUpLocal = 0;
    }
    for (i = 0; i < gNumPlayers; i++) {
        PlayerUpdateInput(i);
    }
    if (gLinkDisabled == 0) {
        best = gLinkSlot;
        gLinkSyncTimeLeft = gRaceTimeLeft;
        LinkSendStub();
        gLinkHeaderFlags &= ~0x400;
    }
    if (gLinkSession != 0) {
        if (gLinkDisabled != 0) {
            ArcadeStubCount(135);
            gLinkSession = 0;
            gNumHumanRacers = 1;
            gHudRacerCount = gNumRacers;
            for (i = 0; i < gNumRacers; i++) {
                racer = &gRacers[i];
                if ((racer->flags & 3) == 1) {
                    ArcadeStubCount(134);
                    racer->flags &= 0x3FFFFFFE; racer->controlFunc = racer->defaultControlFunc = AiControl;
                    if (gMarkers[racer->slot] != 0) {
                        ObjFree(gMarkers[racer->slot]);
                        gMarkers[racer->slot] = 0;
                    }
                }
                racer->flags &= ~4;
            }
            gRaceStarted = gLocalRaceStarted;
            gRaceEndReady = gRaceTimeUp;
        } else {
            for (i = 0; i < gNumRacers; i++) {
                racer = &gRacers[i];
                flags = racer->flags;
                if (!(flags & 1)) {
                    continue;
                }
                slot = racer->slot;
                bit = 1 << slot;
                if (!(gLinkPresentMask & bit)) {
                    if (gLinkSlotMask & bit) {
                        gLinkSlotMask &= ~bit;
                        gLinkPlayerCount--;
                        ArcadeStubCount(134);
                        racer->flags &= 0x3FFFFFFE; racer->controlFunc = racer->defaultControlFunc = AiControl;
                        if (gMarkers[racer->slot] != 0) {
                            ObjFree(gMarkers[racer->slot]);
                            gMarkers[racer->slot] = 0;
                        }
                        if (!(gLinkPresentMask & ~bit)) {
                            gLinkDisabled |= 2;
                        }
                        gHudRacerCount = --gNumHumanRacers;
                        if (gNumHumanRacers < 2) {
                            ArcadeStubCount(135);
                            gLinkSession = 0;
                            gNumHumanRacers = 1;
                            gHudRacerCount = gNumRacers;
                            gRaceStarted = gLocalRaceStarted;
                            gRaceEndReady = gRaceTimeUp;
                            for (j = 0; j < gNumRacers; j++) {
                                racer = &gRacers[j];
                                racer->flags &= ~4;
                            }
                        }
                    }
                } else if (flags < 0) {
                    packet = (RaceLinkPacket *)(slot * sizeof(RaceLinkPacket) + (u32)gLinkPackets); /* retail adds the base after the scaled slot (&gLinkPackets[slot] differs) */
                    if ((packet->header & 0xF) == 3 && (gLinkSlotMask & bit)) {
                        if (best < slot) {
                            best = slot;
                            gRandIndex = packet->timeRand & gLow16Mask;
                            gRaceTimeLeft = packet->timeRand >> 16;
                            gGameMode = (packet->header & 0xF0) >> 4;
                        }
                        if (!(racer->flags & 2) && (gLinkPackets[racer->slot].header & 0x400)) {
                            TaskCreateRaw(RadioNextTask, 0x2800);
                        }
                        header = gLinkPackets[racer->slot].header;
                        ready += (header & 0x100) > 0;
                        fast += (header & 0x800) > 0;
                        done += (header & 0x200) > 0;
                    }
                    if (racer->flags & 0x40000000) {
                        if (racer->controlFunc != 0) {
                            racer->controlFunc(racer);
                        }
                    }
                    if (racer->flags & 0x200) {
                        racer->throttle = 0;
                    }
                }
            }
            gRaceStarted = ready == gLinkPlayerCount;
            gTimeUpAll = fast == gLinkPlayerCount;
            gRaceEndReady = done == gLinkPlayerCount;
            goto end; /* the scan ran the link racers' controls; a structured form needs a second test */
        }
    }
    for (i = 0; i < gNumPlayers; i++) {
        racer = &gRacers[gPlayerRacers[i]];
        if (racer->flags & 0x40000000) {
            if (racer->controlFunc != 0) {
                racer->controlFunc(racer);
            }
        }
        if (racer->flags & 0x200) {
            racer->throttle = 0;
        }
    }
end:
    if (gTimeUpAll != 0) {
        task = TaskCreate(RaceEndCountdownTask, 0x801);
        if (task != 0) {
            task->timer = 180;
            gTimeUpAll = 0;
            gTimeUpLocal = 0;
        }
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
