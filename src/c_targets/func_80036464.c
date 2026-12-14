/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_race.h"

extern AnnouncerCtx *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern u32 gAnnouncerEvents;
extern s32 gPlayerRacers[];
extern Racer gRacers[];
extern s32 gAnnouncerAltLines[];
extern u32 gRaceTimeLeft;
extern s32 gPlaceSounds[];
extern float RandAbsA(void);
extern void AnnouncerStartLine(void);
extern void TaskSetNext(u32 callback, s32 delay);

#define CTX gCurrentTask

/* Announcer task: waits while the current voice plays, then picks the next
   voice line from the pending gAnnouncerEvents events (one per call, highest
   priority first; some only shortly after the previous line, lineTicks) and
   hands it to AnnouncerStartLine. An event whose test fails falls through. */
void AnnouncerPickLine(void)
{
    CTX->cooldown -= gFrameTicks;
    if (CTX->cooldown < 0) {
        CTX->cooldown = 0;
    }
    if (CTX->line != 0) {
        if (CTX->voice != 0 && SoundGetPlaying(CTX->voice)) {
            CTX->lineTicks += gFrameTicks;
            TaskSetNext(CTX->callback, 1);
            return;
        }
        CTX->line = 0;
    }
    if (gRacers[gPlayerRacers[0]].flags & 8) {
        gAnnouncerEvents &= ~0x203;
    }
    if (gAnnouncerEvents == 0) {
        TaskSetNext(CTX->callback, 1);
        return;
    }
    if (gAnnouncerEvents & 0x800) {
        gAnnouncerEvents &= ~0x800;
        if (CTX->lineTicks < 180) {
            CTX->line = 1335;
            goto play;
        }
    }
    if (gAnnouncerEvents & 0x1000) {
        gAnnouncerEvents &= ~0x1000;
        if (CTX->lineTicks < 180) {
            CTX->line = 1380;
            goto play;
        }
    }
    if (gAnnouncerEvents & 2) {
        gAnnouncerEvents &= ~2;
        CTX->line = gAnnouncerAltLines[CTX->altIndex];
        CTX->altIndex = (CTX->altIndex + 1) & 1;
        goto play;
    }
    if (gAnnouncerEvents & 1) {
        gAnnouncerEvents &= ~1;
        if (gRaceTimeLeft < 11) {
            CTX->line = 1263;
            goto play;
        }
    }
    if (gAnnouncerEvents & 8) {
        gAnnouncerEvents &= ~8;
        if (CTX->lineTicks < 60) {
            CTX->line = 1254;
            if (RandAbsA() > 0.5f) {
                CTX->line = 1389;
            }
            goto play;
        }
    }
    if (gAnnouncerEvents & 0x400) {
        gAnnouncerEvents &= ~0x400;
        CTX->line = 1398;
        goto play;
    }
    if (gAnnouncerEvents & 0x10) {
        gAnnouncerEvents &= ~0x10;
        CTX->line = 1407;
        goto play;
    }
    if (gAnnouncerEvents & 0x40) {
        gAnnouncerEvents &= ~0x40;
        CTX->line = 1353;
        goto play;
    }
    if (gAnnouncerEvents & 0x20) {
        gAnnouncerEvents &= ~0x20;
        CTX->line = 1326;
        if (RandAbsA() > 0.5f) {
            CTX->line = 1236;
        }
        goto play;
    }
    if (gAnnouncerEvents & 0x200) {
        gAnnouncerEvents &= ~0x200;
        CTX->line = 1344;
        goto play;
    }
    if (gAnnouncerEvents & 0x4000) {
        gAnnouncerEvents &= ~0x4000;
        SoundPlayInOwnSlot(gPlaceSounds[gRacers[gPlayerRacers[0]].place]);
        TaskSetNext(CTX->callback, 1);
        return;
    }
    if (gAnnouncerEvents & 0x2000) {
        gAnnouncerEvents &= ~0x2000;
        if (CTX->lineTicks < 60 && CTX->cooldown == 0) {
            CTX->line = 1245;
            if (RandAbsA() > 0.5f) {
                CTX->line = 1362;
            }
        }
    }
play: /* goto play: an event that found a line skips the rest of the chain */
    CTX->lineTicks = 0;
    if (CTX->line != 0) {
        TaskSetNext((u32)AnnouncerStartLine, 0);
    } else {
        TaskSetNext(CTX->callback, 1);
    }
}
