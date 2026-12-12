/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"

extern SoundZoneCtx *gCurrentTask;
extern Racer gRacers[];
extern s32 gPlayerRacers[];
extern s32 gSoundZone28BSteps;
extern s32 gNumPlayers;
extern float gOneOver32;
extern SoundSlot *gSoundSlotsPtr;
extern s32 gGameMode;
extern void ObjSoundZoneEnd(void);
extern void MusicVolumeRestoreTask(void);
extern s32 CameraProgressDelta(s32);
extern void TaskCreate(void *, s32);
extern void TaskSetNext(void *, s32);
extern void TaskKill(s32);
extern s32 TaskFindClass(s32, s32);
extern s32 TaskFind(void *);

/* Sound-zone step: fade the zone's sound with track position and
   distance. Zone flag 2 also turns the music down while the sound plays. */
void ObjSoundZoneStep(void)
{
    SoundZone *z;
    SoundZoneState *d;
    s32 pos;
    s32 sound;
    s32 v;
    s32 h;
    float dist;
    float dist2;

    z = &gCurrentTask->d.zones[gCurrentTask->d.zone];
    d = &gCurrentTask->d;
    if (z->sound == 0x28B) {
        gSoundZone28BSteps++;
    }
    pos = gRacers[gPlayerRacers[0]].flags & 8;
    if (gNumPlayers == 2) {
        pos &= gRacers[gPlayerRacers[1]].flags;
    }
    pos |= z->sound == 0;
    pos |= gGameMode == 4;
    if (!pos) {
        if (gCurrentTask->d.wait != 0 && TaskFindClass(gCurrentTask->d.wait, -1) == 0) {
            pos = 1;
        }
    }
    if (pos) {
        TaskSetNext((void *)ObjSoundZoneEnd, 0);
        return;
    }
    if (z->flags & 4) {
        pos = CameraProgressDelta(d->target);
    } else {
        pos = CameraProgressDelta(gCurrentTask->d.obj->progress);
    }
    if (pos < z->lo) {
        d->zone++;
    } else {
        sound = 0;
        if (pos < z->hi) {
            sound = z->sound;
        }
        if (sound != 0) {
            if (sound != d->sound) {
                d->handle = SoundPlay(sound);
            }
            if (d->handle != 0) {
                d->sound = gSoundSlotsPtr[d->handle].id;
            } else {
                d->sound = 0;
            }
            if (sound == d->sound) {
                if (pos < 0) {
                    pos += z->fadeLo;
                    if (pos > 0) {
                        pos = 0;
                    }
                    if (z->flags & 1) {
                        dist = gCurrentTask->d.obj->pos.y - gRacers[gPlayerRacers[0]].pos.y;
                        if (dist < 0.0f) {
                            dist = -dist;
                        }
                        if (gNumPlayers == 2) {
                            dist2 = gCurrentTask->d.obj->pos.y - gRacers[gPlayerRacers[1]].pos.y;
                            if (dist2 < 0.0f) {
                                dist2 = -dist2;
                            }
                            if (dist < dist2) {
                                dist2 = dist;
                            }
                            dist = dist2;
                        }
                        pos -= (s32)(dist * gOneOver32);
                        if (pos < z->lo) {
                            pos = z->lo;
                        }
                    }
                    d->volume = z->scaleLo * (float)(pos - z->lo);
                } else {
                    pos -= z->fadeHi;
                    if (pos < 0) {
                        pos = 0;
                    }
                    if (z->flags & 1) {
                        dist = gCurrentTask->d.obj->pos.y - gRacers[gPlayerRacers[0]].pos.y;
                        if (dist < 0.0f) {
                            dist = -dist;
                        }
                        if (gNumPlayers == 2) {
                            dist2 = gCurrentTask->d.obj->pos.y - gRacers[gPlayerRacers[1]].pos.y;
                            if (dist2 < 0.0f) {
                                dist2 = -dist2;
                            }
                            if (dist < dist2) {
                                dist2 = dist;
                            }
                            dist = dist2;
                        }
                        pos += (s32)(dist * gOneOver32);
                        if (pos > z->hi) {
                            pos = z->hi;
                        }
                    }
                    d->volume = z->scaleHi * (float)(z->hi - pos);
                }
                if (z->max < (float)d->volume) {
                    d->volume = z->max;
                }
                SoundSetVolume(d->handle, d->volume);
                if (z->flags & 2) {
                    h = TaskFind((void *)MusicVolumeRestoreTask);
                    if (h != 0) {
                        TaskKill(h);
                    }
                    v = d->volume - 0x10;
                    if (v <= 0) {
                        v = 0;
                    }
                    v = gMusicStartVolume - v;
                    if (v <= 0) {
                        v = 1;
                    }
                    SoundSetVolume(SOUND_MUSIC_SLOT, v);
                }
            } else {
                if (d->handle != 0 && (z->flags & 2) && gSoundSlotsPtr->volume < gMusicStartVolume &&
                    TaskFind((void *)MusicVolumeRestoreTask) == 0) {
                    TaskCreate((void *)MusicVolumeRestoreTask, 0x2800);
                }
                d->handle = 0;
                d->sound = 0;
                d->volume = 0;
            }
        } else if (d->handle != 0) {
            if ((z->flags & 2) && gSoundSlotsPtr->volume < gMusicStartVolume && TaskFind((void *)MusicVolumeRestoreTask) == 0) {
                TaskCreate((void *)MusicVolumeRestoreTask, 0x2800);
            }
            if (d->sound == gSoundSlotsPtr[d->handle].id) {
                SoundStopSlot(d->handle);
            }
            d->handle = 0;
            d->sound = 0;
            d->volume = 0;
        }
    }
    TaskSetNext((void *)gCurrentTask->callback, 1);
}
