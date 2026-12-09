/* kmc-flags: -g */
#include "offroad_sound.h"

typedef struct {
    u32 flags;
    u8 unk4[0x64 - 0x4];
    s32 place;
    u8 unk68[0x2F4 - 0x68];
} Record80103BF0; /* 0x2F4 bytes */

extern s32 *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern u32 gAnnouncerEvents;
extern s32 gPlayerRacers[];
extern Record80103BF0 gRacers[];
extern s32 gAnnouncerAltLines[];
extern u32 gRaceTimeLeft;
extern s32 gPlaceSounds[];
extern float RandAbsA(void);
extern void AnnouncerStartLine(void);
extern void TaskSetNext(u32 callback, s32 delay);

#define CTX gCurrentTask

/* Announcer task: waits while the current voice (context word 6) plays,
   then picks the next voice line from the pending gAnnouncerEvents events (one
   per call, highest priority first; some only shortly after the previous
   line, context word 8) and hands it to AnnouncerStartLine (line in word 7). */
void AnnouncerPickLine(void)
{
    CTX[9] -= gFrameTicks;
    if (CTX[9] < 0) {
        CTX[9] = 0;
    }
    if (CTX[7] != 0) {
        if (CTX[6] != 0 && SoundGetPlaying(CTX[6])) {
            CTX[8] += gFrameTicks;
            TaskSetNext(CTX[1], 1);
            return;
        }
        CTX[7] = 0;
    }
    if (gRacers[gPlayerRacers[0]].flags & 8) {
        gAnnouncerEvents &= ~0x203;
    }
    if (gAnnouncerEvents == 0) {
        TaskSetNext(CTX[1], 1);
        return;
    }
    if (gAnnouncerEvents & 0x800) {
        gAnnouncerEvents &= ~0x800;
        if (CTX[8] < 180) {
            CTX[7] = 1335;
            goto play;
        }
    }
    if (gAnnouncerEvents & 0x1000) {
        gAnnouncerEvents &= ~0x1000;
        if (CTX[8] < 180) {
            CTX[7] = 1380;
            goto play;
        }
    }
    if (gAnnouncerEvents & 2) {
        gAnnouncerEvents &= ~2;
        CTX[7] = gAnnouncerAltLines[CTX[5]];
        CTX[5] = (CTX[5] + 1) & 1;
        goto play;
    }
    if (gAnnouncerEvents & 1) {
        gAnnouncerEvents &= ~1;
        if (gRaceTimeLeft < 11) {
            CTX[7] = 1263;
            goto play;
        }
    }
    if (gAnnouncerEvents & 8) {
        gAnnouncerEvents &= ~8;
        if (CTX[8] < 60) {
            CTX[7] = 1254;
            if (RandAbsA() > 0.5f) {
                CTX[7] = 1389;
            }
            goto play;
        }
    }
    if (gAnnouncerEvents & 0x400) {
        gAnnouncerEvents &= ~0x400;
        CTX[7] = 1398;
        goto play;
    }
    if (gAnnouncerEvents & 0x10) {
        gAnnouncerEvents &= ~0x10;
        CTX[7] = 1407;
        goto play;
    }
    if (gAnnouncerEvents & 0x40) {
        gAnnouncerEvents &= ~0x40;
        CTX[7] = 1353;
        goto play;
    }
    if (gAnnouncerEvents & 0x20) {
        gAnnouncerEvents &= ~0x20;
        CTX[7] = 1326;
        if (RandAbsA() > 0.5f) {
            CTX[7] = 1236;
        }
        goto play;
    }
    if (gAnnouncerEvents & 0x200) {
        gAnnouncerEvents &= ~0x200;
        CTX[7] = 1344;
        goto play;
    }
    if (gAnnouncerEvents & 0x4000) {
        gAnnouncerEvents &= ~0x4000;
        SoundPlayInOwnSlot(gPlaceSounds[gRacers[gPlayerRacers[0]].place]);
        TaskSetNext(CTX[1], 1);
        return;
    }
    if (gAnnouncerEvents & 0x2000) {
        gAnnouncerEvents &= ~0x2000;
        if (CTX[8] < 60 && CTX[9] == 0) {
            CTX[7] = 1245;
            if (RandAbsA() > 0.5f) {
                CTX[7] = 1362;
            }
        }
    }
play:
    CTX[8] = 0;
    if (CTX[7] != 0) {
        TaskSetNext((u32)AnnouncerStartLine, 0);
    } else {
        TaskSetNext(CTX[1], 1);
    }
}
