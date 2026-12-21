/* Sound slots, master volume, music and the radio (0x80046D80-0x80048310).
 * One retail object: a pad word follows it. */
/* module: 0x80046D80 0x80048310 */
/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"
#include "offroad_race.h"
#include "offroad_draw.h"

extern volatile s32 gSoundStopPending;
extern s32 gSoundReady;
extern void TaskExit(void);     /* end this task */
extern void TextSetFont(s32);        /* select a font */

/* Volatile here as in GameModeStartTask/RaceResultsStep; the volatile store is also
   why retail leaves the first jal delay slot empty (reorg treats a volatile
   reference as a resource conflict and stops its backward scan). */
/* Clear the slots and set the volumes from the settings. */
void SoundInit(void)
{
    float startVolume, musicVolume, effectsVolume;

    SoundClearSlots();
    startVolume = gMusicSetting * 250.0f / 10.0f;
    musicVolume = gMusicSetting * 255.0f / 10.0f;
    effectsVolume = gEffectsSetting * 255.0f / 10.0f;
    gSoundStopPending = 0;
    gRadioNameShown = 0;
    gMusicStartVolume = startVolume;
    gMusicVolume = musicVolume;
    gEffectsVolume = effectsVolume;
    SeqSetEffectVolume(127);
    SeqSetMusicVolume(127);
}

/* Mark every slot as empty. */
void SoundClearSlots(void)
{
    s32 i;
    s16 none = -1;
    float one = 1.0f;

    for (i = 0; i < SOUND_NUM_SLOTS; i++) {
        gSoundSlots[i].volume = 0;
        gSoundSlots[i].flags = 0;
        gSoundSlots[i].id = none;
        gSoundSlots[i].priority = 0;
        gSoundSlots[i].unk8 = 0;
        gSoundSlots[i].priorityScale = one;
    }
}

/* Set the master volume to its start value, 32. */
void MasterVolumeInit(void)
{
    MasterVolumeSet(32);
}

/* Set the master volume (gMasterVolume). */
void MasterVolumeSet(s32 volume)
{
    gMasterVolume = volume;
}

/* Change the volume (0-255) of the sound playing in a slot, scaled by the
   music or effects volume. Reusing `volume` for the scaled value keeps
   the signed /2 that retail emits. */
void SoundSetVolume(s32 slot, s32 volume)
{
    SeqTrackParams params;

    if (gSoundSlots[slot].id != -1 && gSoundReady != 0) {
        if (slot == SOUND_MUSIC_SLOT) {
            volume = (u8)(u32)((float)gMusicVolume * (float)volume / 255.0f);
        } else {
            volume = (u8)(u32)((float)gEffectsVolume * (float)volume / 255.0f);
        }
        gSoundSlots[slot].volume = volume;
        params.flags = SEQ_PARAM_VOLUME;
        params.volume = volume / 2;
        SeqUpdateTag(SOUND_SLOT_TAG(slot), &params);
    }
}

/* Button 0x200 raises the volume and 0x100 lowers it; holding one repeats
   every 15 frames. */
void MasterVolumeInput(void)
{
    s32 elapsed = (s32)((u32)gMasterVolumeTimer + (u32)gFrameTicks);

    gMasterVolumeTimer = elapsed;
    if (gPadInputPressed[0] & 0x200) {
        gPadInputPressed[0] &= ~0x200U;
        MasterVolumeUp();
    } else if ((gPadInput[0] & 0x200) && elapsed >= 15) {
        MasterVolumeUp();
    } else if (!(gPadInputPressed[0] & 0x100)) {
        MasterVolumeRepeatDown();
    } else {
        /* A new press of 0x100 is cleared but does not lower the volume. */
        gPadInputPressed[0] &= ~0x100U;
    }
}

/* Raise the master volume by 8 (at most 255), restart the repeat timer and
   make the new volume the fade target. */
void MasterVolumeUp(void)
{
    s32 volume = gMasterVolume + 8;

    gMasterVolumeTimer = 0;
    if (volume >= 256) volume = 255;
    gMasterVolumeTarget = volume;
    MasterVolumeSet(volume);
}

/* Lower the master volume by 8 (not below gMasterVolumeMin), restart the
   repeat timer and make the new volume the fade target. */
void MasterVolumeDown(void)
{
    s32 old = gMasterVolume;
    s32 min = gMasterVolumeMin;
    s32 volume = old - 8;

    gMasterVolumeTimer = 0;
    if (volume < min) volume = min;
    gMasterVolumeTarget = volume;
    MasterVolumeSet(volume);
}

/* Buttons held, volatile as in MasterVolumeInput; the volatile load is why retail
   materialises the address and leaves every delay slot empty. */

/* Lower the volume every 15 frames while button 0x100 is held. */
void MasterVolumeRepeatDown(void)
{
    if ((gPadInput[0] & 0x100) && gMasterVolumeTimer >= 15) MasterVolumeDown();
}

/* No callers found. */
void MasterVolumeDownTask(void)
{
    MasterVolumeDown();
    MasterVolumeTask();
}

/* No callers found. */
void MasterVolumeUpTask(void)
{
    MasterVolumeUp();
    MasterVolumeTask();
}

/* Handle the volume buttons until 60 frames pass without a change. Ends at
   once if the task is already running. */
void MasterVolumeTask(void)
{
    TASK_CTX(u32)[2] = (u32)MasterVolumeTask;
    if (TaskFind(MasterVolumeTask) != 0) {
        TaskExit();
    }
    for (;;) {
        if (gMasterVolumeTimer >= 60) {
            TaskExit();
        }
        TaskWait(0, 1);
        MasterVolumeInput();
        ArcadeStubSet(ARCADE_VOLUME, gMasterVolume);
    }
}

/* Lower the volume to 0, one step per frame, then stop all sound and put the
   volume back. No callers found. */
void MasterVolumeFadeOutTask(void)
{
    for (;;) {
        MasterVolumeFadeStep();
        if (gMasterVolume != 0) {
            TaskWait(0, 1);
        } else {
            gMasterVolume = gMasterVolumeTarget;
            SoundStopAll();
            TaskExit();
        }
    }
}

/* Lower the master volume by one unless it is already 0. */
void MasterVolumeFadeStep(void)
{
    if (gMasterVolume != 0) {
        MasterVolumeSet(gMasterVolume - 1);
    }
}

/* Raise the volume to its target, one step per frame. No callers found. */
void MasterVolumeFadeInTask(void)
{
    for (;;) {
        MasterVolumeSet(gMasterVolume + 1);
        if (gMasterVolume < gMasterVolumeTarget) {
            TaskWait(0, 1);
        } else {
            MasterVolumeSet(gMasterVolumeTarget);
            TaskExit();
        }
    }
}

/* Select and play a music track; tracks wrap at MUSIC_NUM_TRACKS. */
void MusicPlayTrack(s32 track)
{
    if (track >= MUSIC_NUM_TRACKS) track -= MUSIC_NUM_TRACKS;
    gRadioTrack = track;
    MusicPlay(gMusicSounds[track]);
}

/* Play a music track even when music is off, without selecting it. */
void MusicForceTrack(s32 track)
{
    u32 *sounds;
    u8 volume;
    u32 id;

    if (track >= MUSIC_NUM_TRACKS) track -= MUSIC_NUM_TRACKS;
    sounds = gMusicSounds;
    volume = gMusicStartVolume;
    id = sounds[track];
    SoundStart(id, volume);
}

/* Start a sound at the music volume, if music is on. */
s32 MusicPlay(u32 id)
{
    if (gMusicEnabled != 0) {
        return SoundStart(id, gMusicStartVolume);
    }
    return 0;
}

/* MusicPlay with the 0-255 volume. No callers found. */
s32 MusicPlayAtMusicVolume(u32 id)
{
    if (gMusicEnabled != 0) {
        return SoundStart(id, gMusicVolume);
    }
    return 0;
}

/* Update the volumes after a change of the settings. No callers found. */
void SoundApplySettings(void)
{
    s32 startVolume;
    s32 musicVolume;

    startVolume = (s32)((float)gMusicSetting * 250.0f / 10.0f);
    gEffectsVolume = (s32)((float)gEffectsSetting * 255.0f / 10.0f);
    musicVolume = (s32)((float)gMusicSetting * 255.0f / 10.0f);
    gMusicStartVolume = startVolume;
    gMusicVolume = musicVolume;
    if (musicVolume != 0) {
        SoundSetVolume(SOUND_MUSIC_SLOT, startVolume);
    } else {
        SoundStopSlot(SOUND_MUSIC_SLOT);
    }
}

/* No callers found. */
void SoundApplyEffectsSetting(void)
{
    gEffectsVolume = (s32)((float)gEffectsSetting * 255.0f / 10.0f);
}

/* Play an effect in any effect slot. */
s32 SoundPlayScaled(u32 id, u8 volume, float priorityScale)
{
    return SoundStartInSlots(id, volume, priorityScale, gEffectSlots);
}

/* Play an effect in one of the player's slots, or in any effect slot in a
   one-player game. */
s32 SoundPlayScaledForPlayer(u32 id, u8 volume, float priorityScale, s32 player)
{
    s16 *slots;

    if (gNumPlayers == 1) {
        slots = gEffectSlots;
    } else {
        slots = gPlayer1Slots;
        if (player == 1) {
            slots = gPlayer2Slots;
        }
    }
    return SoundStartInSlots(id, volume, priorityScale, slots);
}

/* Play an effect at full volume and priority in any effect slot. */
s32 SoundPlay(u32 id)
{
    return SoundStartInSlots(id, 255, 1.0f, gEffectSlots);
}

/* Play an effect at full volume and priority in one of the player's slots. */
s32 SoundPlayForPlayer(u32 id, s32 player)
{
    return SoundPlayScaledForPlayer(id, 255, 1.0f, player);
}

/* Start an effect in its definition's slot, if effects are on. */
s32 SoundPlayInOwnSlot(u32 id)
{
    if (gEffectsEnabled != 0) {
        return SoundStart(id, gEffectsVolume);
    }
    return 0;
}

/* Volatile: every slot access in retail is a separate load or store. */
/* Start an effect in the best slot of a list (see SoundPickSlot) if its
   priority beats the sound already there. `volume` (0-255) is scaled by the
   effects volume and `priorityScale` is at most 1. Returns the slot used, or
   0. SOUND_STOP_ALL and SOUND_STOP_SLOT ids work as in SoundStart. */
s32 SoundStartInSlots(u32 id, u8 volume, float priorityScale, s16 *slots)
{
    SeqTrackParams params;
    u16 playing[2]; /* state and priority of the sound in the slot */
    s32 unused[2];
    u16 priority;
    SoundDef *def;
    u16 seqId;
    s32 slot;

    volume = (u32)((float)gEffectsVolume * (float)volume / 255.0f);
    if (priorityScale > 1.0f) {
        priorityScale = 1.0f;
    }
    if (gEffectsEnabled == 0) {
        return 0;
    }
    if (gSoundReady != 0) {
        if (id >= SOUND_STOP_SLOT) {
            slot = (id - SOUND_STOP_SLOT) / 3;
            gSoundSlots[slot].id = -1;
            gSoundSlots[slot].priority = 0;
            gSoundSlots[slot].priorityScale = 1.0f;
            SeqStopTag(SOUND_SLOT_TAG(slot));
            return 0;
        }
        if (id == SOUND_STOP_ALL) {
            SeqStopAll();
            SoundClearSlots();
            return 0;
        }
        def = &gSoundDefs[id / 3];
        /* Retail reads seqId twice (lh for the test, lhu for the copy). */
        seqId = ((volatile SoundDef *)def)->seqId;
        if (def->seqId == -1) {
            return 0;
        }
        if ((def->flags & SOUND_ONCE) && SoundFindSlot(id) != -1) {
            return 0;
        }
        priority = def->priority * priorityScale;
        slot = SoundPickSlot(slots, &playing[0], &playing[1]);
        if (playing[1] < priority) {
            gSoundSlots[slot].volume = volume;
            gSoundSlots[slot].id = id;
            gSoundSlots[slot].flags = def->flags;
            gSoundSlots[slot].priority = def->priority;
            gSoundSlots[slot].priorityScale = priorityScale;
            params.flags = SEQ_PARAM_VOLUME;
            params.volume = volume >> 1;
            if (playing[0] == SEQ_TAG_PLAYING) {
                SeqStopTag(SOUND_SLOT_TAG(slot));
            }
            SeqPlayTaggedWithParams(seqId, SOUND_SLOT_TAG(slot), &params);
            return slot;
        }
    }
    return 0;
}

/* The volume byte is copied into vol before the ready test and the final
   call is written in both arms of the busy test; both change how long the
   values live and how often they are used, which gives retail's s5/s6 for
   seqId and vol. Retail reads seqId twice (lhu for the argument, lh for the
   -1 test), hence the one volatile read; busy keeps the 3 in a1 across both
   state tests. */

/* Start a sound in its definition's slot at `volume` (0-255) and return the
   slot. SOUND_STOP_SLOT ids stop a slot and SOUND_STOP_ALL stops everything.
   A playing sound is replaced only if the new one has at least its priority
   and it is not marked SOUND_KEEP. */
s32 SoundStart(u32 id, u8 volume)
{
    SeqTrackParams params;
    s32 unused[2];
    SoundDef *def;
    u32 slot;
    u16 seqId;
    u16 priority;
    s32 tag;
    s32 state;
    s32 busy;
    u8 vol;

    vol = volume;
    if (gSoundReady != 0) {
        if (id >= SOUND_STOP_SLOT) {
            slot = (id - SOUND_STOP_SLOT) / 3;
            gSoundSlots[slot].id = -1;
            gSoundSlots[slot].priority = 0;
            gSoundSlots[slot].priorityScale = 1.0f;
            SeqStopTag(SOUND_SLOT_TAG(slot));
            return 0;
        }
        if (id == SOUND_STOP_ALL) {
            SeqStopAll();
            SoundClearSlots();
            return 0;
        }
        def = &gSoundDefs[id / 3];
        slot = def->slot;
        seqId = ((volatile SoundDef *)def)->seqId;
        if (def->seqId == -1) {
            return 0;
        }
        priority = (s16)gSoundSlots[slot].priority * gSoundSlots[slot].priorityScale;
        tag = SOUND_SLOT_TAG(slot);
        state = SeqGetTagState(tag);
        busy = SEQ_TAG_PLAYING;
        if (state == busy) {
            if (def->priority < priority) {
                return 0;
            }
            if (gSoundSlots[slot].flags & SOUND_KEEP) {
                return 0;
            }
        }
        params.flags = SEQ_PARAM_VOLUME;
        params.volume = vol >> 1;
        gSoundSlots[slot].volume = vol;
        gSoundSlots[slot].id = id;
        gSoundSlots[slot].flags = def->flags;
        gSoundSlots[slot].priority = def->priority;
        gSoundSlots[slot].priorityScale = 1.0f;
        if (state == busy) {
            SeqStopTag(tag);
            SeqPlayTaggedWithParams(seqId, tag, &params);
        } else {
            SeqPlayTaggedWithParams(seqId, tag, &params);
        }
        return slot;
    }
    return 0;
}

/* Choose a slot from a list ended by -1: the first one that is not playing,
   otherwise the one with the lowest priority (255 for SOUND_KEEP). Also
   returns the state and priority of the sound there.
   The u16 state and the if/else priority add the loop insns that keep loop.c
   from hoisting the -1 terminator (retail reloads it at the bottom test). */
s32 SoundPickSlot(s16 *slots, u16 *outState, u16 *outPriority)
{
    s32 best = 0;

    *outPriority = 1000;
    while (*slots != -1) {
        s32 slot = *slots++;
        u16 state = SeqGetTagState(SOUND_SLOT_TAG(slot));
        u16 priority;

        if (state != SEQ_TAG_PLAYING) {
            *outState = state;
            *outPriority = 0;
            return slot;
        }
        if (gSoundSlots[slot].flags & SOUND_KEEP) {
            priority = 255;
        } else {
            priority = (u32)((s16)gSoundSlots[slot].priority * gSoundSlots[slot].priorityScale);
        }
        if ((u16)priority < *outPriority) {
            best = slot;
            *outState = state;
            *outPriority = priority;
        }
    }
    return best;
}

/* Start or update a player's engine sound, or stop it when `pitch` and
   `volume` are both 0. Only the pitch is used otherwise: the volume is always
   half the effects volume. */
void SoundUpdateEngine(u8 pitch, u8 volume, s32 unused, s32 player)
{
    if ((pitch == 0) & (volume == 0)) {
        s32 tag = SOUND_ENGINE_TAG(player);

        if (SeqGetTagState(tag) == SEQ_TAG_PLAYING) {
            SeqStopTag(tag);
        }
    } else if (gEffectsEnabled != 0 && gSoundReady != 0) {
        s32 tag = SOUND_ENGINE_TAG(player);
        SeqTrackParams params;
        float bend;

        params.flags = SEQ_PARAM_VOLUME | SEQ_PARAM_PITCH_BEND;
        params.volume = gEffectsVolume / 2;
        bend = pitch;
        bend -= 127.0f;
        params.pitchBend = bend * 32.25197f; /* 127 steps to 4096 */
        if (SeqGetTagState(tag) != SEQ_TAG_PLAYING) {
            SeqPlayTaggedWithParams(SOUND_ENGINE_SEQ, tag, &params);
        } else {
            SeqUpdateTag(tag, &params);
        }
    }
}

/* The slot playing a sound, or -1. */
s32 SoundFindSlot(s32 id)
{
    s32 i;

    for (i = 0; i < SOUND_NUM_SLOTS; i++) {
        if (gSoundSlots[i].id == id && SeqGetTagState(SOUND_SLOT_TAG(i)) == SEQ_TAG_PLAYING) {
            return i;
        }
    }
    return -1;
}

/* The sound playing in a slot, or 0. */
s32 SoundGetPlaying(s32 slot)
{
    if (SeqGetTagState(SOUND_SLOT_TAG(slot)) == SEQ_TAG_PLAYING) {
        return gSoundSlots[slot].id;
    }
    return 0;
}

/* Stop every copy of a sound's sequence. No callers found. */
void SoundStopSequence(u32 id)
{
    SeqStop((u16)gSoundDefs[id / 3].seqId);
}

/* Stop the sound in a slot and mark the slot empty. */
void SoundStopSlot(s32 slot)
{
    gSoundSlots[slot].id = -1;
    gSoundSlots[slot].priorityScale = 1.0f;
    gSoundSlots[slot].priority = 0;
    SeqStopTag(SOUND_SLOT_TAG(slot));
}

/* Stop the effects of player 0 or 1, or of both (2). The explicit case 2
   shapes the retail decision tree. */
void SoundStopPlayer(s32 player)
{
    s16 *slots;

    switch (player) {
    case 0:
        slots = gPlayer1Slots;
        break;
    case 1:
        slots = gPlayer2Slots;
        break;
    case 2:
    default:
        slots = gEffectSlots;
        break;
    }
    while (*slots != -1) {
        SoundStopSlot(*slots++);
    }
}

/* Stop every sequence and clear the sound slots. */
void SoundStopAll(void)
{
    SeqStopAll();
    SoundClearSlots();
}

/* Stop the music, then change track. */
void RadioOpenTask(void)
{
    gLinkHeaderFlags |= 0x400;
    SeqStopTag(SOUND_SLOT_TAG(SOUND_MUSIC_SLOT));
    TaskSetNext((u32)RadioNextTask, 1);
}

/* Play the next radio choice and show its name for 60 frames. One-player
   games only. */
void RadioNextTask(void)
{
    s32 elapsed;

    if (gNumPlayers == 2) TaskExit();
    if (gRadioNameShown) {
        gRadioNameShown = 1;
    } else {
        gRadioTrack = (s32)((u32)gRadioTrack + 1);
        if (gRadioTrack >= RADIO_NUM_CHOICES) gRadioTrack = 0;
        MusicPlay(gRadioSounds[gRadioTrack]);
        elapsed = 0;
        gRadioNameShown = 1;
    /* Explicit back edge avoids KMC's loop-invariant table-address hoist. */
    again:
        {
            TaskWait(0, 1);
            TextSetFont(1);
            gTextFlags |= 4;
            TextDraw(256, 349, gRadioNames[gRadioTrack]);
            /* Retail discards the other bits here; this is not an AND-not. */
            gTextFlags = (~gTextFlags) & 4;
            TextSetFont(0);
            elapsed = (s32)((u32)elapsed + (u32)gFrameTicks);
        }
        if (elapsed < 60) goto again;
        gRadioNameShown = 0;
    }
    TaskExit();
}
