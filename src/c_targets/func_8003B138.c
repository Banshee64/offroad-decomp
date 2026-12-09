/* kmc-flags: -g */
/* Player engine/surface sound update. Each surface-priority pair is read
   into pa/pb on its own lines: that keeps the first pair's table loads in
   symbol+offset form and puts the table base in a register for the
   second pair, as in retail. k holds the second surface of each pair, and
   the wheel-flag masks are built two-address. Retail's 'vol2 = -vol1' bug
   is reproduced deliberately. */
#include "offroad_sound.h"

typedef struct {
    u32 flags;
    u8 pad4[0x48 - 4];
    s32 surface;
    u8 pad4C[0x68 - 0x4C];
} Wheel; /* 0x68 bytes */

typedef struct {
    s32 flags;
    u8 pad4[12];
} Cell; /* 16 bytes */

typedef struct {
    u8 pad0[2];
    s16 id;
    u8 pad4[12];
} Voice; /* 16 bytes */

typedef struct Player Player;
struct Player {
    u32 flags;
    u8 pad4[0x24];
    float brake;
    s32 gear;
    u8 pad30[0x4];
    s32 section;
    u8 pad38[0x48];
    float velY;
    u8 pad84[0x14];
    float angleY;
    u8 pad9C[0x2C];
    s32 unkC8;
    u8 padCC[0x14];
    float unkE0;
    u8 padE4[0x4];
    float forwardSpeed;
    u8 padEC[0x4];
    float speed;
    u8 padF4[0x4];
    s32 heading;
    u8 padFC[0x8];
    s32 unk104;
    u8 pad108[0x10];
    Wheel wheel[4];
    u8 pad2B8[0x4];
    s32 nitroTimer;
    u8 pad2C0[0x34];
}; /* 0x2F4 bytes */

typedef struct Ctx Ctx;
struct Ctx {
    u8 pad0[0x4];
    u32 callback;
    u8 pad8[0xC];
    s32 player;
    s32 timer;
    s32 voice1;
    s32 id1;
    s32 vol1;
    s32 voice2;
    s32 id2;
    s32 vol2;
}; /* 0x34 bytes */

extern Ctx *gCurrentTask; /* current scheduler context */
extern Player gRacers[];
extern s32 gPlayerRacers[];
extern s32 gGameMode, gAirTimeRecord, gAnnouncerEvents, gFrameTicks;
extern u32 gAirTimeBonus;
extern s32 gSurfaceSoundPriority[]; /* surface priority */
extern signed char gSurfaceLooseFlags[];
extern s32 gSurfaceRollSounds[], gSurfaceRearSlipSounds[], gSurfaceSlideSounds[], gSurfaceBrakeSounds[];
extern Cell *gTrackSections;
extern Voice *gSoundSlotsPtr;
extern u32 RandUpToA(s32);
extern void TaskSetNext(u32 callback, s32 delay);

void RacerSurfaceSoundTask(void)
{
    s32 i = gCurrentTask->player;
    Player *p = &gRacers[gPlayerRacers[i]];
    s32 snd1 = 0;
    s32 snd2 = 0;
    float vol1;
    float vol2;
    s32 rear;
    s32 front;
    u32 fl;
    u32 rl;
    float d;
    s32 pa;
    s32 k;
    s32 pb;

    if (gGameMode == 4) {
        goto play;
    }
    if (!(p->flags & 0x20)) {
        if (p->velY >= 0.0f) {
            if (p->unk104 > gAirTimeRecord) {
                gAirTimeBonus += p->unk104 - gAirTimeRecord;
                gAirTimeRecord = p->unk104;
            }
        } else if (gAirTimeBonus != 0) {
            if (RandUpToA(20) < gAirTimeBonus) {
                gAnnouncerEvents |= 8;
            }
            gAirTimeBonus = 0;
        }
    }
    rear = p->wheel[2].surface;
    k = p->wheel[3].surface;
    pa = gSurfaceSoundPriority[rear];
    pb = gSurfaceSoundPriority[k];
    if (pa < pb) {
        rear = k;
    }
    front = p->wheel[0].surface;
    k = p->wheel[1].surface;
    pa = gSurfaceSoundPriority[front];
    pb = gSurfaceSoundPriority[k];
    if (pa < pb) {
        front = k;
    }
    fl = p->wheel[0].flags;
    fl |= p->wheel[1].flags;
    rl = p->wheel[2].flags;
    rl |= p->wheel[3].flags;
    if (p->nitroTimer >= 91) {
        rl |= 0x10;
    }
    if (!(p->unkC8 & 0xC)) {
        rl &= ~0x3C;
    }
    if (!(p->unkC8 & 3)) {
        fl &= ~0x3C;
    }
    if (p->speed > 7.82222223f && !(p->flags & 8)) {
        if (p->unkC8 != 0) {
            if (rear == 6 || front == 6) {
                vol2 = (p->speed * 0.0036525426f + 1.0f) * 0.5f;
                snd2 = 897;
            }
            if (rear == 2 || front == 2) {
                vol2 = (p->speed * 0.0036525426f + 1.0f) * 0.5f;
                snd2 = 933;
            }
            if (!((rl | fl) & 0x10)) {
                if (gSurfaceLooseFlags[rear] != 0) {
                    vol2 = (p->speed * 0.0036525426f + 1.0f) * 0.5f;
                    snd2 = gSurfaceRollSounds[rear];
                } else if (gSurfaceLooseFlags[front] != 0) {
                    vol2 = (p->speed * 0.0036525426f + 1.0f) * 0.5f;
                    snd2 = gSurfaceRollSounds[front];
                }
            }
        }
        if (gTrackSections[p->section].flags & 2) {
            vol2 = (p->speed * 0.0036525426f + 1.0f) * 0.5f;
            snd2 = 915;
            if (p->unkC8 == 0) {
                vol2 *= 0.5f;
            }
        }
    }
    if (p->gear == -1 && p->unkC8 != 0) {
        snd2 = 951;
        vol2 = 1.0f;
    }
    if ((fl & 0x3C) || (rl & 0x3C)) {
        if (p->forwardSpeed > 0.782222211f) {
            if (rl & 0x10) {
                snd1 = gSurfaceRearSlipSounds[rear];
                vol1 = 1.0f;
            }
            if (fl & 4) {
                vol1 = p->speed * 0.0036525426f + 0.5f;
                snd1 = gSurfaceSlideSounds[front];
                if (vol1 > 1.0f) {
                    vol1 = 1.0f;
                }
            }
            if (rl & 4) {
                vol1 = p->speed * 0.0036525426f + 0.5f;
                snd1 = gSurfaceSlideSounds[rear];
                if (vol1 > 1.0f) {
                    vol1 = 1.0f;
                }
            }
        }
    }
    if (p->brake > 0.850000024f) {
        if (p->unkE0 < -0.0109999999f) {
            snd1 = gSurfaceBrakeSounds[rear];
            vol1 = 1.0f;
        }
    }
    if ((rl & 0x3C) && (fl & 0x3C)) {
        d = p->angleY - p->heading;
        if (d < 0.0f ? -d > 536870912.0f : d > 536870912.0f) {
            vol1 = p->speed * 0.5f * 0.0036525426f + 0.5f;
            snd1 = 75;
        }
    }
    if ((gCurrentTask->timer -= gFrameTicks) < 0) {
        gCurrentTask->timer = 0;
    }
play:
    if (snd1 != 0) {
        if (snd1 != gCurrentTask->id1) {
            if (gCurrentTask->voice1 != 0 && gCurrentTask->id1 == gSoundSlotsPtr[gCurrentTask->voice1].id) {
                SoundStopSlot(gCurrentTask->voice1);
            }
            gCurrentTask->voice1 = SoundPlayForPlayer(snd1, i);
        }
        if (gCurrentTask->voice1 != 0) {
            gCurrentTask->id1 = gSoundSlotsPtr[gCurrentTask->voice1].id;
        } else {
            gCurrentTask->id1 = 0;
        }
        if (snd1 == gCurrentTask->id1) {
            gCurrentTask->timer = 10;
            if (vol1 < 0.0f) {
                vol1 = -vol1;
            }
            if (vol1 > 1.0f) {
                vol1 = 1.0f;
            }
            gCurrentTask->vol1 = vol1 * 128.0f + 64.0f;
            SoundSetVolume(gCurrentTask->voice1, gCurrentTask->vol1);
        } else {
            gCurrentTask->voice1 = 0;
            gCurrentTask->id1 = 0;
            gCurrentTask->vol1 = 255;
        }
    } else if (gCurrentTask->voice1 != 0 && gCurrentTask->timer == 0) {
        if (gCurrentTask->id1 == gSoundSlotsPtr[gCurrentTask->voice1].id) {
            SoundStopSlot(gCurrentTask->voice1);
        }
        gCurrentTask->voice1 = 0;
        gCurrentTask->id1 = 0;
        gCurrentTask->vol1 = 255;
    }
    if (snd2 != 0) {
        if (snd2 != gCurrentTask->id2) {
            if (gCurrentTask->voice2 != 0 && gCurrentTask->id2 == gSoundSlotsPtr[gCurrentTask->voice2].id) {
                SoundStopSlot(gCurrentTask->voice2);
            }
            gCurrentTask->voice2 = SoundPlayInOwnSlot(snd2);
        }
        if (gCurrentTask->voice2 != 0) {
            gCurrentTask->id2 = gSoundSlotsPtr[gCurrentTask->voice2].id;
        } else {
            gCurrentTask->id2 = 0;
        }
        if (snd2 == gCurrentTask->id2) {
            if (vol2 < 0.0f) {
                vol2 = -vol1; /* sic: retail negates vol1 here */
            }
            if (vol2 > 1.0f) {
                vol2 = 1.0f;
            }
            gCurrentTask->vol2 = vol2 * 128.0f + 127.0f;
            SoundSetVolume(gCurrentTask->voice2, gCurrentTask->vol2);
        } else {
            gCurrentTask->voice2 = 0;
            gCurrentTask->id2 = 0;
            gCurrentTask->vol2 = 255;
        }
    } else if (gCurrentTask->voice2 != 0) {
        if (gCurrentTask->id2 == gSoundSlotsPtr[gCurrentTask->voice2].id) {
            SoundStopSlot(gCurrentTask->voice2);
        }
        gCurrentTask->voice2 = 0;
        gCurrentTask->id2 = 0;
        gCurrentTask->vol2 = 255;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
