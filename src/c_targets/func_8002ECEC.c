/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
#include "offroad_race.h"

extern s32 gSoundZone28BSteps;
extern float gOneOver32;
extern void ObjSoundZoneEnd(void);
extern void MusicVolumeRestoreTask(void);
extern s32 CameraProgressDelta(s32);

/* Sound-zone step: fade the zone's sound with track position and
   distance. Zone flag 2 also turns the music down while the sound plays. */
void ObjSoundZoneStep(void)
{
    SoundZone *zone;
    SoundZoneState *state;
    s32 pos;
    s32 sound;
    s32 musicVolume;
    OffroadSchedulerItem *restoreTask;
    float dist;
    float dist2;

    zone = &TASK_CTX(SoundZoneCtx)->d.zones[TASK_CTX(SoundZoneCtx)->d.zone];
    state = &TASK_CTX(SoundZoneCtx)->d;
    if (zone->sound == 0x28B) {
        gSoundZone28BSteps++;
    }
    pos = gRacers[gPlayerRacers[0]].flags & 8;
    if (gNumPlayers == 2) {
        pos &= gRacers[gPlayerRacers[1]].flags;
    }
    pos |= zone->sound == 0;
    pos |= gGameMode == 4;
    if (!pos) {
        if (TASK_CTX(SoundZoneCtx)->d.wait != 0 && TaskFindClass(TASK_CTX(SoundZoneCtx)->d.wait, -1) == 0) {
            pos = 1;
        }
    }
    if (pos) {
        TaskSetNext((u32)ObjSoundZoneEnd, 0);
        return;
    }
    if (zone->flags & 4) {
        pos = CameraProgressDelta(state->target);
    } else {
        pos = CameraProgressDelta(TASK_CTX(SoundZoneCtx)->d.obj->progress);
    }
    if (pos < zone->lo) {
        state->zone++;
    } else {
        sound = 0;
        if (pos < zone->hi) {
            sound = zone->sound;
        }
        if (sound != 0) {
            if (sound != state->sound) {
                state->handle = SoundPlay(sound);
            }
            if (state->handle != 0) {
                state->sound = gSoundSlotsPtr[state->handle].id;
            } else {
                state->sound = 0;
            }
            if (sound == state->sound) {
                if (pos < 0) {
                    pos += zone->fadeLo;
                    if (pos > 0) {
                        pos = 0;
                    }
                    if (zone->flags & 1) {
                        dist = TASK_CTX(SoundZoneCtx)->d.obj->pos.y - gRacers[gPlayerRacers[0]].pos.y;
                        if (dist < 0.0f) {
                            dist = -dist;
                        }
                        if (gNumPlayers == 2) {
                            dist2 = TASK_CTX(SoundZoneCtx)->d.obj->pos.y - gRacers[gPlayerRacers[1]].pos.y;
                            if (dist2 < 0.0f) {
                                dist2 = -dist2;
                            }
                            if (dist < dist2) {
                                dist2 = dist;
                            }
                            dist = dist2;
                        }
                        pos -= (s32)(dist * gOneOver32);
                        if (pos < zone->lo) {
                            pos = zone->lo;
                        }
                    }
                    state->volume = zone->scaleLo * (float)(pos - zone->lo);
                } else {
                    pos -= zone->fadeHi;
                    if (pos < 0) {
                        pos = 0;
                    }
                    if (zone->flags & 1) {
                        dist = TASK_CTX(SoundZoneCtx)->d.obj->pos.y - gRacers[gPlayerRacers[0]].pos.y;
                        if (dist < 0.0f) {
                            dist = -dist;
                        }
                        if (gNumPlayers == 2) {
                            dist2 = TASK_CTX(SoundZoneCtx)->d.obj->pos.y - gRacers[gPlayerRacers[1]].pos.y;
                            if (dist2 < 0.0f) {
                                dist2 = -dist2;
                            }
                            if (dist < dist2) {
                                dist2 = dist;
                            }
                            dist = dist2;
                        }
                        pos += (s32)(dist * gOneOver32);
                        if (pos > zone->hi) {
                            pos = zone->hi;
                        }
                    }
                    state->volume = zone->scaleHi * (float)(zone->hi - pos);
                }
                if (zone->max < (float)state->volume) {
                    state->volume = zone->max;
                }
                SoundSetVolume(state->handle, state->volume);
                if (zone->flags & 2) {
                    restoreTask = TaskFind((void *)MusicVolumeRestoreTask);
                    if (restoreTask != 0) {
                        TaskKill(restoreTask);
                    }
                    musicVolume = state->volume - 0x10;
                    if (musicVolume <= 0) {
                        musicVolume = 0;
                    }
                    musicVolume = gMusicStartVolume - musicVolume;
                    if (musicVolume <= 0) {
                        musicVolume = 1;
                    }
                    SoundSetVolume(SOUND_MUSIC_SLOT, musicVolume);
                }
            } else {
                if (state->handle != 0 && (zone->flags & 2) && gSoundSlotsPtr->volume < gMusicStartVolume &&
                    TaskFind((void *)MusicVolumeRestoreTask) == 0) {
                    TaskCreate((void *)MusicVolumeRestoreTask, 0x2800);
                }
                state->handle = 0;
                state->sound = 0;
                state->volume = 0;
            }
        } else if (state->handle != 0) {
            if ((zone->flags & 2) && gSoundSlotsPtr->volume < gMusicStartVolume && TaskFind((void *)MusicVolumeRestoreTask) == 0) {
                TaskCreate((void *)MusicVolumeRestoreTask, 0x2800);
            }
            if (state->sound == gSoundSlotsPtr[state->handle].id) {
                SoundStopSlot(state->handle);
            }
            state->handle = 0;
            state->sound = 0;
            state->volume = 0;
        }
    }
    TaskSetNext(TASK_CTX(SoundZoneCtx)->callback, 1);
}
