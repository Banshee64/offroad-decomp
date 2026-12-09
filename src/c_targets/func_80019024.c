/* kmc-flags: -g */
#include "offroad_sound.h"

typedef void (*Task)(void);

typedef struct Player Player;
struct Player {
    s32 flags;
    u8 unk4[12 - 4];
    s32 slot;
    u8 unk10[24 - 16];
    void (*unk18)(Player *);
    void (*unk1C)(Player *);
    u8 unk20[4];
    s32 throttle;
    u8 unk28[756 - 40];
}; /* 756 bytes */

typedef struct {
    s32 flags;
    u32 unk4;
    u8 unk8[36 - 8];
} Entry8008277C; /* 36 bytes */

extern u32 *gCurrentTask; /* current scheduler context */
extern Player gRacers[];
extern Entry8008277C *gLinkPackets;
extern s32 gMarkers[];
extern s32 gPlayerRacers[];
extern s32 gLinkDisabled, gLinkSlot;
extern s32 gLocalRaceStarted, gRaceTimeUp;
extern u32 gRaceTimeLeft, gRandIndex, D_80102068, gGameMode;
extern u32 gLinkPresentMask, gLinkSlotMask, gLinkHeaderFlags;
extern s32 gLinkPlayerCount, gNumHumanRacers, gHudRacerCount, gNumRacers;
extern s32 gTimeUpLocal, gNumPlayers, gLinkSession;
extern u32 gLow16Mask;
extern s32 gRaceStarted, gRaceEndReady, gTimeUpAll;
extern void AiControl(Player *);
extern void PlayerUpdateInput(s32);
extern void func_80048330(void);
extern void ArcadeStubCount(s32);
extern void ObjFree(s32);
extern u32 *TaskCreate(Task, u32);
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
    s32 v;
    Player *p;
    Entry8008277C *e;
    u32 *t;

    if (gRaceTimeLeft != 0 && gTimeUpLocal != 0) {
        gTimeUpLocal = 0;
    }
    for (i = 0; i < gNumPlayers; i++) {
        PlayerUpdateInput(i);
    }
    if (gLinkDisabled == 0) {
        best = gLinkSlot;
        D_80102068 = gRaceTimeLeft;
        func_80048330();
        gLinkHeaderFlags &= ~0x400;
    }
    if (gLinkSession != 0) {
        if (gLinkDisabled != 0) {
            ArcadeStubCount(135);
            gLinkSession = 0;
            gNumHumanRacers = 1;
            gHudRacerCount = gNumRacers;
            for (i = 0; i < gNumRacers; i++) {
                p = &gRacers[i];
                if ((p->flags & 3) == 1) {
                    ArcadeStubCount(134);
                    p->flags &= 0x3FFFFFFE; p->unk18 = p->unk1C = AiControl;
                    if (gMarkers[p->slot] != 0) {
                        ObjFree(gMarkers[p->slot]);
                        gMarkers[p->slot] = 0;
                    }
                }
                p->flags &= ~4;
            }
            gRaceStarted = gLocalRaceStarted;
            gRaceEndReady = gRaceTimeUp;
        } else {
            for (i = 0; i < gNumRacers; i++) {
                p = &gRacers[i];
                flags = p->flags;
                if (!(flags & 1)) {
                    continue;
                }
                slot = p->slot;
                bit = 1 << slot;
                if (!(gLinkPresentMask & bit)) {
                    if (gLinkSlotMask & bit) {
                        gLinkSlotMask &= ~bit;
                        gLinkPlayerCount--;
                        ArcadeStubCount(134);
                        p->flags &= 0x3FFFFFFE; p->unk18 = p->unk1C = AiControl;
                        if (gMarkers[p->slot] != 0) {
                            ObjFree(gMarkers[p->slot]);
                            gMarkers[p->slot] = 0;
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
                                p = &gRacers[j];
                                p->flags &= ~4;
                            }
                        }
                    }
                } else if (flags < 0) {
                    e = (Entry8008277C *)(slot * sizeof(Entry8008277C) + (u32)gLinkPackets);
                    if ((e->flags & 0xF) == 3 && (gLinkSlotMask & bit)) {
                        if (best < slot) {
                            best = slot;
                            gRandIndex = e->unk4 & gLow16Mask;
                            gRaceTimeLeft = e->unk4 >> 16;
                            gGameMode = (e->flags & 0xF0) >> 4;
                        }
                        if (!(p->flags & 2) && (gLinkPackets[p->slot].flags & 0x400)) {
                            TaskCreateRaw(RadioNextTask, 0x2800);
                        }
                        v = gLinkPackets[p->slot].flags;
                        ready += (v & 0x100) > 0;
                        fast += (v & 0x800) > 0;
                        done += (v & 0x200) > 0;
                    }
                    if (p->flags & 0x40000000) {
                        if (p->unk18 != 0) {
                            p->unk18(p);
                        }
                    }
                    if (p->flags & 0x200) {
                        p->throttle = 0;
                    }
                }
            }
            gRaceStarted = ready == gLinkPlayerCount;
            gTimeUpAll = fast == gLinkPlayerCount;
            gRaceEndReady = done == gLinkPlayerCount;
            goto end;
        }
    }
    for (i = 0; i < gNumPlayers; i++) {
        p = &gRacers[gPlayerRacers[i]];
        if (p->flags & 0x40000000) {
            if (p->unk18 != 0) {
                p->unk18(p);
            }
        }
        if (p->flags & 0x200) {
            p->throttle = 0;
        }
    }
end:
    if (gTimeUpAll != 0) {
        t = TaskCreate(RaceEndCountdownTask, 0x801);
        if (t != 0) {
            t[5] = 180;
            gTimeUpAll = 0;
            gTimeUpLocal = 0;
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
