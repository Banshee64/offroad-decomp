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
extern s32 D_80082750, gLinkSlot;
extern s32 D_80095998, D_8015E5D0;
extern u32 gRaceTimeLeft, gRandIndex, D_80102068, gGameMode;
extern u32 D_800D5410, D_8012C204, D_8012C33C;
extern s32 D_800963C0, D_8009632C, D_800971C8, gNumRacers;
extern s32 D_80094970, gNumPlayers, D_80105D84;
extern u32 D_8007F954;
extern s32 gRaceStarted, D_800903F4, D_800D541C;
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
   a link session is active (D_80105D84), scans the player slots: drops
   players whose link bit vanished from D_800D5410 (ending the session when
   fewer than two remain), adopts the highest active slot's settings, and
   counts slots flagged 0x100/0x800/0x200 into the all-ready flags
   gRaceStarted, D_800D541C and D_800903F4. When D_800D541C is set it starts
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

    if (gRaceTimeLeft != 0 && D_80094970 != 0) {
        D_80094970 = 0;
    }
    for (i = 0; i < gNumPlayers; i++) {
        PlayerUpdateInput(i);
    }
    if (D_80082750 == 0) {
        best = gLinkSlot;
        D_80102068 = gRaceTimeLeft;
        func_80048330();
        D_8012C33C &= ~0x400;
    }
    if (D_80105D84 != 0) {
        if (D_80082750 != 0) {
            ArcadeStubCount(135);
            D_80105D84 = 0;
            D_8009632C = 1;
            D_800971C8 = gNumRacers;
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
            gRaceStarted = D_80095998;
            D_800903F4 = D_8015E5D0;
        } else {
            for (i = 0; i < gNumRacers; i++) {
                p = &gRacers[i];
                flags = p->flags;
                if (!(flags & 1)) {
                    continue;
                }
                slot = p->slot;
                bit = 1 << slot;
                if (!(D_800D5410 & bit)) {
                    if (D_8012C204 & bit) {
                        D_8012C204 &= ~bit;
                        D_800963C0--;
                        ArcadeStubCount(134);
                        p->flags &= 0x3FFFFFFE; p->unk18 = p->unk1C = AiControl;
                        if (gMarkers[p->slot] != 0) {
                            ObjFree(gMarkers[p->slot]);
                            gMarkers[p->slot] = 0;
                        }
                        if (!(D_800D5410 & ~bit)) {
                            D_80082750 |= 2;
                        }
                        D_800971C8 = --D_8009632C;
                        if (D_8009632C < 2) {
                            ArcadeStubCount(135);
                            D_80105D84 = 0;
                            D_8009632C = 1;
                            D_800971C8 = gNumRacers;
                            gRaceStarted = D_80095998;
                            D_800903F4 = D_8015E5D0;
                            for (j = 0; j < gNumRacers; j++) {
                                p = &gRacers[j];
                                p->flags &= ~4;
                            }
                        }
                    }
                } else if (flags < 0) {
                    e = (Entry8008277C *)(slot * sizeof(Entry8008277C) + (u32)gLinkPackets);
                    if ((e->flags & 0xF) == 3 && (D_8012C204 & bit)) {
                        if (best < slot) {
                            best = slot;
                            gRandIndex = e->unk4 & D_8007F954;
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
            gRaceStarted = ready == D_800963C0;
            D_800D541C = fast == D_800963C0;
            D_800903F4 = done == D_800963C0;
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
    if (D_800D541C != 0) {
        t = TaskCreate(RaceEndCountdownTask, 0x801);
        if (t != 0) {
            t[5] = 180;
            D_800D541C = 0;
            D_80094970 = 0;
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
