/* kmc-flags: -g */
#include "offroad_types.h"

typedef void (*Task)(void);

typedef struct {
    u32 flags;
    u32 unk4;
    u8 unk8[36 - 8];
} Entry8008277C; /* 36 bytes */

extern u32 *gCurrentTask; /* current scheduler context */
extern s32 D_80082750, gLinkSlot;
extern Entry8008277C *gLinkPackets;
extern s32 D_80095998, D_8015E5D0;
extern u32 gRaceTimeLeft, gRandIndex, D_80102068;
extern u32 D_800D5410, D_8012C204;
extern s32 D_800963C0;
extern u32 D_8007F954;
extern s32 gRaceStarted, D_800903F4;
extern u32 D_80092954, D_8010394C;
extern s32 D_800CF620;
extern u32 gFrameFunc, gFrameFuncDefault;
extern void func_80048330(void);
extern u32 *TaskFind(Task);
extern void TaskKill(u32 *);
extern u32 *TaskCreate(Task, u32);
extern u32 *TaskCreateRaw(Task, u32);
extern void TaskKillClass(s32, s32);
extern void ClockStop(void);
extern void GfxFullScreenQuad(void);
extern void HudJoinNowStep(void), func_80048360(void), func_80048320(void);
extern void TaskSetNext(u32 callback, s32 delay);

/* Link-play slot task: publishes this machine's state in its gLinkPackets
   slot, then scans the four slots: drops slots that disappeared (mask in
   D_800D5410) from D_8012C204, adopts the highest active slot's settings,
   counts slots flagged 0x100/0x200 (all-ready flags gRaceStarted and
   D_800903F4) and waiting slots, keeps task HudJoinNowStep running while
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
    u32 *t;

    if (D_80082750 != 0) {
        TaskSetNext(gCurrentTask[1], -1);
        return;
    }
    cur = gLinkSlot;
    gLinkPackets[cur].flags = 7;
    if (D_80095998 != 0) {
        gLinkPackets[cur].flags = 263;
    }
    if (D_8015E5D0 != 0) {
        gLinkPackets[cur].flags |= 0x200;
    }
    gLinkPackets[cur].unk4 = (gRaceTimeLeft << 16) | gRandIndex;
    D_80102068 = gRaceTimeLeft;
    func_80048330();
    for (i = 3, mask = 8; i >= 0; i--, mask >>= 1) {
        if (!(D_800D5410 & mask)) {
            if (D_8012C204 & mask) {
                D_8012C204 &= ~mask;
                D_800963C0--;
            }
            continue;
        }
        state = gLinkPackets[i].flags & 0xF;
        if (state == 7) {
            if (D_8012C204 & mask) {
                if (cur < i) {
                    cur = i;
                    gRaceTimeLeft = *(u16 *)&gLinkPackets[i].unk4;
                    gRandIndex = gLinkPackets[i].unk4 & D_8007F954;
                }
                ready += (s32)(gLinkPackets[i].flags & 0x100) > 0;
                done += (s32)(gLinkPackets[i].flags & 0x200) > 0;
            }
        } else {
            if (D_8012C204 & mask) {
                D_8012C204 &= ~mask;
                D_800963C0--;
            }
            if (state == 5) {
                goto quit;
            }
        }
        waiting += state < 2;
    }
    gRaceStarted = ready == D_800963C0;
    D_800903F4 = done == D_800963C0;
    D_80092954 = D_8010394C;
    t = TaskFind(HudJoinNowStep);
    if (t != 0) {
        if (waiting == 0) {
            TaskKill(t);
            goto end;
        }
        goto set;
    }
    goto spawn;
quit:
    TaskKillClass(2048, 2048);
    TaskKillClass(2560, 2560);
    TaskCreateRaw(func_80048320, 17);
    ClockStop();
    GfxFullScreenQuad();
    D_800CF620 = 8;
    gFrameFunc = gFrameFuncDefault;
    TaskSetNext(gCurrentTask[1], -1);
    return;
spawn:
    if (waiting != 0) {
        t = TaskFind(func_80048360);
        if (t != 0) {
            TaskKill(t);
        }
        t = TaskCreate(HudJoinNowStep, 0x8800);
        if (t != 0) {
            t[5] = 20;
        }
    set:
        t[6] = waiting + D_800963C0;
    }
end:
    TaskSetNext(gCurrentTask[1], 1);
}
