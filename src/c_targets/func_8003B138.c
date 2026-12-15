/* kmc-flags: -g */
/* Per-player surface sound task: tracks the air-time bonus, picks the
   loudest-priority rear and front wheel surfaces, then chooses a slide/
   brake/skid sound (voice 1, kept 10 ticks after it stops) and a rolling
   surface sound (voice 2), restarting or re-volumeing them as they change.
   Each surface-priority pair is read into priorityA/priorityB on its own
   lines: that keeps the first pair's table loads in symbol+offset form and
   puts the table base in a register for the second pair, as in retail.
   otherSurface holds the second surface of each pair, and the wheel-flag
   masks are built two-address. Retail's 'rollVolume = -slideVolume' bug is
   reproduced deliberately. */
#include "offroad_sound.h"
#include "offroad_collision.h"
#include "offroad_object.h"
#include "offroad_race.h"

extern u32 gAirTimeBonus;
extern s32 gSurfaceSoundPriority[]; /* surface priority */
extern s32 gSurfaceRollSounds[], gSurfaceRearSlipSounds[], gSurfaceSlideSounds[], gSurfaceBrakeSounds[];

void RacerSurfaceSoundTask(void)
{
    s32 i = TASK_CTX(RacerSurfaceSoundCtx)->player;
    Racer *racer = &gRacers[gPlayerRacers[i]];
    s32 slideSound = 0;
    s32 rollSound = 0;
    float slideVolume;
    float rollVolume;
    s32 rear;
    s32 front;
    u32 frontFlags;
    u32 rearFlags;
    float yawSlip;
    s32 priorityA;
    s32 otherSurface;
    s32 priorityB;

    if (gGameMode != 4) {
        if (!(racer->flags & 0x20)) {
            if (racer->vel.y >= 0.0f) {
                if (racer->airTime > gAirTimeRecord) {
                    gAirTimeBonus += racer->airTime - gAirTimeRecord;
                    gAirTimeRecord = racer->airTime;
                }
            } else if (gAirTimeBonus != 0) {
                if (RandUpToA(20) < gAirTimeBonus) {
                    gAnnouncerEvents |= 8;
                }
                gAirTimeBonus = 0;
            }
        }
        rear = racer->wheel[2].surface;
        otherSurface = racer->wheel[3].surface;
        priorityA = gSurfaceSoundPriority[rear];
        priorityB = gSurfaceSoundPriority[otherSurface];
        if (priorityA < priorityB) {
            rear = otherSurface;
        }
        front = racer->wheel[0].surface;
        otherSurface = racer->wheel[1].surface;
        priorityA = gSurfaceSoundPriority[front];
        priorityB = gSurfaceSoundPriority[otherSurface];
        if (priorityA < priorityB) {
            front = otherSurface;
        }
        frontFlags = racer->wheel[0].flags;
        frontFlags |= racer->wheel[1].flags;
        rearFlags = racer->wheel[2].flags;
        rearFlags |= racer->wheel[3].flags;
        if (racer->nitroTimer >= 91) {
            rearFlags |= 0x10;
        }
        if (!(racer->groundedWheels & 0xC)) {
            rearFlags &= ~0x3C;
        }
        if (!(racer->groundedWheels & 3)) {
            frontFlags &= ~0x3C;
        }
        if (racer->speed > 7.82222223f && !(racer->flags & 8)) {
            if (racer->groundedWheels != 0) {
                if (rear == 6 || front == 6) {
                    rollVolume = (racer->speed * 0.0036525426f + 1.0f) * 0.5f;
                    rollSound = 897;
                }
                if (rear == 2 || front == 2) {
                    rollVolume = (racer->speed * 0.0036525426f + 1.0f) * 0.5f;
                    rollSound = 933;
                }
                if (!((rearFlags | frontFlags) & 0x10)) {
                    if (gSurfaceLooseFlags[rear] != 0) {
                        rollVolume = (racer->speed * 0.0036525426f + 1.0f) * 0.5f;
                        rollSound = gSurfaceRollSounds[rear];
                    } else if (gSurfaceLooseFlags[front] != 0) {
                        rollVolume = (racer->speed * 0.0036525426f + 1.0f) * 0.5f;
                        rollSound = gSurfaceRollSounds[front];
                    }
                }
            }
            if (gTrackSections[racer->section].flags & 2) {
                rollVolume = (racer->speed * 0.0036525426f + 1.0f) * 0.5f;
                rollSound = 915;
                if (racer->groundedWheels == 0) {
                    rollVolume *= 0.5f;
                }
            }
        }
        if (racer->gear == -1 && racer->groundedWheels != 0) {
            rollSound = 951;
            rollVolume = 1.0f;
        }
        if ((frontFlags & 0x3C) || (rearFlags & 0x3C)) {
            if (racer->forwardSpeed > 0.782222211f) {
                if (rearFlags & 0x10) {
                    slideSound = gSurfaceRearSlipSounds[rear];
                    slideVolume = 1.0f;
                }
                if (frontFlags & 4) {
                    slideVolume = racer->speed * 0.0036525426f + 0.5f;
                    slideSound = gSurfaceSlideSounds[front];
                    if (slideVolume > 1.0f) {
                        slideVolume = 1.0f;
                    }
                }
                if (rearFlags & 4) {
                    slideVolume = racer->speed * 0.0036525426f + 0.5f;
                    slideSound = gSurfaceSlideSounds[rear];
                    if (slideVolume > 1.0f) {
                        slideVolume = 1.0f;
                    }
                }
            }
        }
        if (racer->brake > 0.850000024f) {
            if (racer->longAccel < -0.0109999999f) {
                slideSound = gSurfaceBrakeSounds[rear];
                slideVolume = 1.0f;
            }
        }
        if ((rearFlags & 0x3C) && (frontFlags & 0x3C)) {
            yawSlip = racer->angle[1] - racer->heading;
            if (yawSlip < 0.0f ? -yawSlip > 536870912.0f : yawSlip > 536870912.0f) {
                slideVolume = racer->speed * 0.5f * 0.0036525426f + 0.5f;
                slideSound = 75;
            }
        }
        if ((TASK_CTX(RacerSurfaceSoundCtx)->timer -= gFrameTicks) < 0) {
            TASK_CTX(RacerSurfaceSoundCtx)->timer = 0;
        }
    }
    if (slideSound != 0) {
        if (slideSound != TASK_CTX(RacerSurfaceSoundCtx)->id1) {
            if (TASK_CTX(RacerSurfaceSoundCtx)->voice1 != 0 && TASK_CTX(RacerSurfaceSoundCtx)->id1 == gSoundSlotsPtr[TASK_CTX(RacerSurfaceSoundCtx)->voice1].id) {
                SoundStopSlot(TASK_CTX(RacerSurfaceSoundCtx)->voice1);
            }
            TASK_CTX(RacerSurfaceSoundCtx)->voice1 = SoundPlayForPlayer(slideSound, i);
        }
        if (TASK_CTX(RacerSurfaceSoundCtx)->voice1 != 0) {
            TASK_CTX(RacerSurfaceSoundCtx)->id1 = gSoundSlotsPtr[TASK_CTX(RacerSurfaceSoundCtx)->voice1].id;
        } else {
            TASK_CTX(RacerSurfaceSoundCtx)->id1 = 0;
        }
        if (slideSound == TASK_CTX(RacerSurfaceSoundCtx)->id1) {
            TASK_CTX(RacerSurfaceSoundCtx)->timer = 10;
            if (slideVolume < 0.0f) {
                slideVolume = -slideVolume;
            }
            if (slideVolume > 1.0f) {
                slideVolume = 1.0f;
            }
            TASK_CTX(RacerSurfaceSoundCtx)->vol1 = slideVolume * 128.0f + 64.0f;
            SoundSetVolume(TASK_CTX(RacerSurfaceSoundCtx)->voice1, TASK_CTX(RacerSurfaceSoundCtx)->vol1);
        } else {
            TASK_CTX(RacerSurfaceSoundCtx)->voice1 = 0;
            TASK_CTX(RacerSurfaceSoundCtx)->id1 = 0;
            TASK_CTX(RacerSurfaceSoundCtx)->vol1 = 255;
        }
    } else if (TASK_CTX(RacerSurfaceSoundCtx)->voice1 != 0 && TASK_CTX(RacerSurfaceSoundCtx)->timer == 0) {
        if (TASK_CTX(RacerSurfaceSoundCtx)->id1 == gSoundSlotsPtr[TASK_CTX(RacerSurfaceSoundCtx)->voice1].id) {
            SoundStopSlot(TASK_CTX(RacerSurfaceSoundCtx)->voice1);
        }
        TASK_CTX(RacerSurfaceSoundCtx)->voice1 = 0;
        TASK_CTX(RacerSurfaceSoundCtx)->id1 = 0;
        TASK_CTX(RacerSurfaceSoundCtx)->vol1 = 255;
    }
    if (rollSound != 0) {
        if (rollSound != TASK_CTX(RacerSurfaceSoundCtx)->id2) {
            if (TASK_CTX(RacerSurfaceSoundCtx)->voice2 != 0 && TASK_CTX(RacerSurfaceSoundCtx)->id2 == gSoundSlotsPtr[TASK_CTX(RacerSurfaceSoundCtx)->voice2].id) {
                SoundStopSlot(TASK_CTX(RacerSurfaceSoundCtx)->voice2);
            }
            TASK_CTX(RacerSurfaceSoundCtx)->voice2 = SoundPlayInOwnSlot(rollSound);
        }
        if (TASK_CTX(RacerSurfaceSoundCtx)->voice2 != 0) {
            TASK_CTX(RacerSurfaceSoundCtx)->id2 = gSoundSlotsPtr[TASK_CTX(RacerSurfaceSoundCtx)->voice2].id;
        } else {
            TASK_CTX(RacerSurfaceSoundCtx)->id2 = 0;
        }
        if (rollSound == TASK_CTX(RacerSurfaceSoundCtx)->id2) {
            if (rollVolume < 0.0f) {
                rollVolume = -slideVolume; /* sic: retail negates slideVolume here */
            }
            if (rollVolume > 1.0f) {
                rollVolume = 1.0f;
            }
            TASK_CTX(RacerSurfaceSoundCtx)->vol2 = rollVolume * 128.0f + 127.0f;
            SoundSetVolume(TASK_CTX(RacerSurfaceSoundCtx)->voice2, TASK_CTX(RacerSurfaceSoundCtx)->vol2);
        } else {
            TASK_CTX(RacerSurfaceSoundCtx)->voice2 = 0;
            TASK_CTX(RacerSurfaceSoundCtx)->id2 = 0;
            TASK_CTX(RacerSurfaceSoundCtx)->vol2 = 255;
        }
    } else if (TASK_CTX(RacerSurfaceSoundCtx)->voice2 != 0) {
        if (TASK_CTX(RacerSurfaceSoundCtx)->id2 == gSoundSlotsPtr[TASK_CTX(RacerSurfaceSoundCtx)->voice2].id) {
            SoundStopSlot(TASK_CTX(RacerSurfaceSoundCtx)->voice2);
        }
        TASK_CTX(RacerSurfaceSoundCtx)->voice2 = 0;
        TASK_CTX(RacerSurfaceSoundCtx)->id2 = 0;
        TASK_CTX(RacerSurfaceSoundCtx)->vol2 = 255;
    }
    TaskSetNext(TASK_CTX(RacerSurfaceSoundCtx)->callback, 1);
}
