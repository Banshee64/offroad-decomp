/* kmc-flags: -g */
#include "offroad_race.h"
#include "offroad_draw.h"

extern s32 gLinkSlot;
extern RaceLinkPacket *gLinkPackets;
extern s32 gLocalRaceStarted, gRaceTimeUp;
extern u32 gRandIndex, gLinkSyncTimeLeft;
extern s32 gLinkPlayerCount;
extern u32 gLow16Mask;
extern s32 gRaceEndReady;
extern s32 D_800CF620; /* write-only: set to 0/4/6/8 on game-state changes, never read */
extern void LinkSendStub(void);
extern void ClockStop(void);
extern void HudJoinNowStep(void), DemoExitTask(void), LinkStubTask(void);

/* Link-play slot task: publishes this machine's state in its gLinkPackets
   slot, then scans the four slots: drops slots that disappeared (mask in
   gLinkPresentMask) from gLinkSlotMask, adopts the highest active slot's settings,
   counts slots flagged 0x100/0x200 (all-ready flags gRaceStarted and
   gRaceEndReady) and waiting slots, keeps task HudJoinNowStep running while
   any slot waits, and aborts to the menu when a slot reports state 5. */
void LinkWaitTask(void)
{
    s32 waiting = 0;
    s32 ready = 0;
    s32 done = 0;
    s32 cur;
    s32 i;
    s32 mask;
    u32 state;
    RaceJoinTask *task;

    if (gLinkDisabled != 0) {
        TaskSetNext(gCurrentTask->callback, -1);
        return;
    }
    cur = gLinkSlot;
    gLinkPackets[cur].header = 7;
    if (gLocalRaceStarted != 0) {
        gLinkPackets[cur].header = 263;
    }
    if (gRaceTimeUp != 0) {
        gLinkPackets[cur].header |= 0x200;
    }
    gLinkPackets[cur].timeRand = (gRaceTimeLeft << 16) | gRandIndex;
    gLinkSyncTimeLeft = gRaceTimeLeft;
    LinkSendStub();
    for (i = 3, mask = 8; i >= 0; i--, mask >>= 1) {
        if (!(gLinkPresentMask & mask)) {
            if (gLinkSlotMask & mask) {
                gLinkSlotMask &= ~mask;
                gLinkPlayerCount--;
            }
            continue;
        }
        state = gLinkPackets[i].header & 0xF;
        if (state == 7) {
            if (gLinkSlotMask & mask) {
                if (cur < i) {
                    cur = i;
                    gRaceTimeLeft = LINK_PACKET_TIME(&gLinkPackets[i]);
                    gRandIndex = gLinkPackets[i].timeRand & gLow16Mask;
                }
                ready += (s32)(gLinkPackets[i].header & 0x100) > 0;
                done += (s32)(gLinkPackets[i].header & 0x200) > 0;
            }
        } else {
            if (gLinkSlotMask & mask) {
                gLinkSlotMask &= ~mask;
                gLinkPlayerCount--;
            }
            if (state == 5) {
                TaskKillClass(2048, 2048);
                TaskKillClass(2560, 2560);
                TaskCreateRaw(LinkStubTask, 17);
                ClockStop();
                GfxFullScreenQuad();
                D_800CF620 = 8;
                gFrameFunc = gFrameFuncDefault;
                TaskSetNext(gCurrentTask->callback, -1);
                return;
            }
        }
        waiting += state < 2;
    }
    gRaceStarted = ready == gLinkPlayerCount;
    gRaceEndReady = done == gLinkPlayerCount;
    gLinkInitMask = gRacerInitMask;
    task = TaskFind(HudJoinNowStep);
    if (task != 0) {
        if (waiting == 0) {
            TaskKill(task);
        } else {
            task->players = waiting + gLinkPlayerCount;
        }
    } else if (waiting != 0) {
        task = TaskFind(DemoExitTask);
        if (task != 0) {
            TaskKill(task);
        }
        task = TaskCreate(HudJoinNowStep, 0x8800);
        if (task != 0) {
            task->blink = 20;
        }
        task->players = waiting + gLinkPlayerCount;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
