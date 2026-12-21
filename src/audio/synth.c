/* Synthesizer driver: voices, notes, envelopes and programs
 * (0x80059600-0x8005B570).
 * One retail object: a pad word follows it. */
/* module: 0x80059600 0x8005B570 */
/* ido: 5.3 -O2 -mips1 -Wab,-r4300_mul */
/* section: .bss 0x8008DE2C */
/* kmc-rodata: 0x80087C00 */
#include "offroad_synth.h"

extern void SynthSilence(SeqTrack *);
extern void alSynStartVoiceParams(void *, ALVoice *, SynthSound *, f32, u32, s16, u8, s32);

/* Scale pitches for the output rate: gSynthPitchScale = gSynthBaseRate /
 * outputRate. */
void SynthSetOutputRate(u32 outputRate)
{
    gSynthPitchScale = gSynthBaseRate / (f32)outputRate;
}

/* Set the ROM address of the sample data. */
void SynthSetWaveBase(s32 rom)
{
    gSynthWaveBase = rom;
}

/* Save the voices SynthSilence stops until SynthEndSave. `flags` picks music
 * and/or effects. */
void SynthBeginSave(s32 flags)
{
    if ((gSynthSaving = &gSynthSaveList) != 0) {
        gSynthSaving->count = 0;
        gSynthSaving->flags = flags;
    }
}

/* Stop saving the voices that SynthSilence stops. */
void SynthEndSave(void)
{
    gSynthSaving = 0;
}

/* Restart the voices saved for a track of sequence `seqId`. */
void SynthRestoreVoices(s16 seqId, u8 trackId, SeqTrack *track)
{
    s32 i;

    for (i = 0; i < gSynthSaveList.count; i++) {
        if (trackId == gSynthSaveList.voices[i].track && seqId == gSynthSaveList.voices[i].seqId &&
            gSynthSaveList.voices[i].region != 0) {
            SynthPlayRegion(track, gSynthSaveList.voices[i].region, gSynthSaveList.voices[i].sound,
                            gSynthSaveList.voices[i].key, gSynthSaveList.voices[i].velocity);
            gSynthSaveList.voices[i].region = 0;
        }
    }
}

/*
 * Synth voice code (0x80059758-0x8005ABE4), one IDO 5.3 translation unit
 * built with the SDK's -Wab,-r4300_mul workaround: saved voices, pitch from
 * cents, voice start, bank setup, the per-frame voice update and the driver
 * functions. SynthSilence and SynthPitchBend depend on IDO -O2 knowing (from
 * earlier in this file) that SynthSaveVoice and SynthCentsToPitch leave their
 * function-local statics alone, so the file must stay whole.
 */

#define CMD16(p, i) ((p)[(i) + 1] << 8 | (p)[i])

/* Remember a voice that is being stopped, if SynthBeginSave asked for it. */
void SynthSaveVoice(SeqTrack *track, s16 seqId, s16 trackId, u8 key, u8 velocity, SynthRegion *region,
                    SynthSound *sound)
{
    if (gSynthSaving != 0 &&
        ((track->soundClass == SEQ_CLASS_MUSIC && (gSynthSaving->flags & SYNTH_SAVE_MUSIC)) ||
         (track->soundClass == SEQ_CLASS_EFFECT && (gSynthSaving->flags & SYNTH_SAVE_EFFECTS)))) {
        if (gSynthSaving->count < SYNTH_MAX_SAVED) {
            gSynthSaving->voices[gSynthSaving->count].seqId = seqId;
            gSynthSaving->voices[gSynthSaving->count].track = trackId;
            gSynthSaving->voices[gSynthSaving->count].key = key;
            gSynthSaving->voices[gSynthSaving->count].velocity = velocity;
            gSynthSaving->voices[gSynthSaving->count].region = region;
            gSynthSaving->voices[gSynthSaving->count].sound = sound;
            gSynthSaving->count++;
        }
    }
}

void SynthSetRelease(s32 release)
{
    gSynthRelease = release;
}

s32 SynthGetRelease(void)
{
    return gSynthRelease;
}

/* Playback rate for a pitch offset: 2^(cents / 1200), scaled for the output
 * rate. */
f32 SynthCentsToPitch(s32 cents)
{
    f32 result = 1.0f;
    f32 base;

    if (cents >= 0) {
        base = gSynthCentUp;
    } else {
        base = gSynthCentDown;
        cents = -cents;
    }
    while (cents != 0) {
        if (cents & 1) {
            result *= base;
        }
        base *= base;
        cents >>= 1;
    }
    result *= gSynthPitchScale;
    return result;
}

/* Start a voice: work out pan, volume and pitch and key it on. */
void SynthKeyOn(SynthVoice *voice)
{
    static SeqTrack *track;
    static u32 volume;
    static s16 pan;
    static s32 cents;
    static ALVoiceConfig config;
    static f32 pitch;
    static s32 attackTime;

    track = &gSynthTracks[voice->track];
    if (gSynthStereo != 0) {
        pan = track->pan + voice->region->pan - 0x40;
        if (pan >= 0x80) {
            pan = 0x7F;
        }
        if (pan < 0) {
            pan = 0;
        }
    } else {
        pan = 0x40;
    }
    if (track->soundClass == SEQ_CLASS_EFFECT) {
        volume = (u32)(voice->velocity * voice->region->volume * track->volume * gSeqEffectVolume) >> 13;
    } else {
        volume = (u32)(voice->velocity * voice->region->volume * track->volume * gSeqMusicVolume) >> 13;
    }
    volume = (voice->region->attackLevel * volume) >> 7;
    if (track->pitchBend == 0) {
        cents = 0;
    } else if (track->pitchBend > 0) {
        cents = voice->region->bendUp * track->pitchBend * 0.0122;
    } else {
        cents = voice->region->bendDown * track->pitchBend * 0.0122;
    }
    if (voice->priority >= 0 && voice->priority < 0x80) {
        config.priority = voice->priority;
    } else {
        config.priority = 0x7F;
    }
    config.fxBus = 0;
    config.unityPitch = 0;
    alSynAllocVoice(gAudioSynth, &gAudioVoices[voice->index], &config);
    pitch = SynthCentsToPitch(voice->sound->pitch + cents +
                              (voice->key - voice->region->rootKey) * 100 - voice->region->detune);
    attackTime = voice->region->attackTime * 1000;
    alSynStartVoiceParams(gAudioSynth, &gAudioVoices[voice->index], voice->sound, pitch, volume, pan,
                          track->reverb, attackTime);
}

/* Find the tables of the instrument file and fix up the sample headers. */
void SynthInit(SeqPlayer *player)
{
    static s32 i;

    gSynthPlayer = player;
    gSynthClock = gSynthPlayer->clock;
    gSynthInstances = gSynthPlayer->instances;
    gSynthTracks = gSynthPlayer->tracks;
    gSynthVoices = gSynthPlayer->voices;
    gSynthBank = gSynthPlayer->info;
    gSynthNumVoices = gSynthMaxVoices;
    gSynthPrograms = (SynthProgram *)gSynthBank->data;
    gSynthRegions = (SynthRegion *)(gSynthBank->numPrograms * (s32)sizeof(SynthProgram) + (u32)gSynthPrograms);
    gSynthRegions = (SynthRegion *)(((u32)gSynthRegions + 7) & ~7);
    gSynthSounds = (SynthSound *)(gSynthBank->numRegions * (s32)sizeof(SynthRegion) + (u32)gSynthRegions);
    gSynthSounds = (SynthSound *)(((u32)gSynthSounds + 7) & ~7);
    gSynthTable10 = gSynthBank->numSounds * (s32)sizeof(SynthSound) + (u32)gSynthSounds;
    gSynthTable10 = (gSynthTable10 + 7) & ~7;
    gSynthLoopHeader = (SynthLoopHeader *)(gSynthBank->num10 * 4 + gSynthTable10);
    gSynthLoopHeader = (SynthLoopHeader *)(((u32)gSynthLoopHeader + 7) & ~7);
    gSynthRawLoops = (SynthRawLoop *)((u32)gSynthLoopHeader + sizeof(SynthLoopHeader));
    gSynthAdpcmLoops = (SynthAdpcmLoop *)(gSynthLoopHeader->numRawLoops * (s32)sizeof(SynthRawLoop) + (u32)gSynthRawLoops);
    gSynthAdpcmBooks = (SynthAdpcmBook *)(gSynthLoopHeader->numAdpcmLoops * (s32)sizeof(SynthAdpcmLoop) + (u32)gSynthAdpcmLoops);
    for (i = 0; i < gSynthBank->numSounds; i++) {
        gSynthSounds[i].base += gSynthWaveBase;
        gSynthSounds[i].flags = 1;
        gSynthSounds[i].pitch = (s32)gSynthSounds[i].loop;
        if (gSynthSounds[i].type == SYNTH_SOUND_RAW16) {
            if (gSynthSounds[i].book != -1) {
                gSynthSounds[i].loop = &gSynthRawLoops[gSynthSounds[i].book];
            } else {
                gSynthSounds[i].loop = &gSynthNoRawLoop;
            }
        } else {
            if (gSynthSounds[i].book != -1) {
                gSynthSounds[i].loop = &gSynthAdpcmLoops[gSynthSounds[i].book];
            } else {
                gSynthSounds[i].loop = &gSynthNoAdpcmLoop;
            }
            gSynthSounds[i].book = (s32)&gSynthAdpcmBooks[i];
        }
    }
}

void SynthExit(s32 player)
{
}

/* Free voices whose release is over and end attacks that have run out. */
void SynthUpdate(s32 tracks)
{
    static s32 count;
    static s32 i;
    static SynthVoice *voice;

    count = gSynthPlayer->numActiveVoices;
    if (count != 0) {
        for (i = gSynthNumVoices, voice = gSynthVoices; i--; voice++) {
            if (!voice->active) {
                continue;
            }
            if (voice->releasing && voice->time < *gSynthClock) {
                SynthFreeVoice(voice);
            } else if (voice->attacking && voice->time + voice->region->attackTime < *gSynthClock) {
                SynthEndAttack(voice);
            }
            if (--count == 0) {
                break;
            }
        }
    }
}

void SynthDriver3(s32 arg0)
{
}

void SynthDriver4(s32 arg0)
{
}

/* Stop a track. If it still has voices fading out, SynthFreeVoice closes it
 * with the last one. */
void SynthStop(SeqTrack *track)
{
    static SeqInstance *inst;

    inst = &gSynthInstances[track->instance];
    SynthSilence(track);
    if (track->numVoices != 0) {
        track->stopped = 1;
        if (--inst->numPlaying == 0) {
            inst->state = SEQ_STATE_STOPPED;
        }
    } else {
        SeqNullStop(track);
    }
}

/* Fade out every voice of `track`, saving them if asked to. */
void SynthSilence(SeqTrack *track)
{
    static s32 count;
    static s32 i;
    static SynthVoice *voice;
    static SeqInstance *inst;

    count = track->numVoices;
    if (count != 0) {
        for (i = gSynthNumVoices, voice = gSynthVoices; i--; voice++) {
            if (voice->active) {
                if (voice->track == track->id) {
                    if (gSynthSaving != 0 && !voice->releasing && voice->sustained == 0) {
                        inst = &gSynthInstances[track->instance];
                        SynthSaveVoice(track, inst->seqId, voice->track, voice->key, voice->velocity,
                                       voice->region, voice->sound);
                    }
                    SynthFadeVoice(voice, gSynthRelease);
                    if (--count == 0) {
                        break;
                    }
                }
            }
        }
    }
}

void SynthProgramChange(SeqTrack *track)
{
    static s16 value;

    track->program = value = CMD16(track->cmd, 1);
}

void SynthOp08(SeqTrack *track)
{
}

/* Pitch bend: retune every voice of the track. */
void SynthPitchBend(SeqTrack *track)
{
    static s32 count;
    static s32 i;
    static SynthVoice *voice;
    static s16 value;
    static f32 pitch;
    static s32 cents;

    value = CMD16(track->cmd, 1);
    if (value == track->pitchBend) {
        return;
    }
    track->pitchBend = value;
    count = track->numVoices;
    if (count != 0) {
        for (i = gSynthNumVoices, voice = gSynthVoices; i--; voice++) {
            if (voice->active) {
                if (voice->track == track->id) {
                    if (track->pitchBend == 0) {
                        cents = 0;
                    } else if (track->pitchBend > 0) {
                        cents = voice->region->bendUp * track->pitchBend * 0.0122;
                    } else {
                        cents = voice->region->bendDown * track->pitchBend * 0.0122;
                    }
                    pitch = SynthCentsToPitch(voice->sound->pitch + cents +
                                              (voice->key - voice->region->rootKey) * 100 - voice->region->detune);
                    alSynSetPitch(gAudioSynth, &gAudioVoices[voice->index], pitch);
                    if (--count == 0) {
                        break;
                    }
                }
            }
        }
    }
}

void SynthOp0A(SeqTrack *track)
{
}

void SynthOp0B(SeqTrack *track)
{
}

/* Track volume. */
void SynthVolume(SeqTrack *track)
{
    static s32 count;
    static s32 i;
    static u32 volume;
    static SynthVoice *voice;
    static u8 value;

    value = track->cmd[1];
    if (track->volume == value) {
        return;
    }
    track->volume = value;
    count = track->numVoices;
    if (count != 0) {
        for (i = gSynthNumVoices, voice = gSynthVoices; i--; voice++) {
            if (voice->active) {
                if (voice->track == track->id) {
                    if (track->soundClass == SEQ_CLASS_EFFECT) {
                        volume = (u32)(voice->velocity * voice->region->volume * track->volume * gSeqEffectVolume) >> 13;
                    } else {
                        volume = (u32)(voice->velocity * voice->region->volume * track->volume * gSeqMusicVolume) >> 13;
                    }
                    alSynSetVol(gAudioSynth, &gAudioVoices[voice->index], volume, 1000);
                    if (--count == 0) {
                        break;
                    }
                }
            }
        }
    }
}

/* Track pan. */
void SynthPan(SeqTrack *track)
{
    static s32 count;
    static s32 i;
    static SynthVoice *voice;
    static s16 pan;
    static u8 value;

    value = track->cmd[1];
    if (track->pan == value) {
        return;
    }
    track->pan = value;
    if (gSynthStereo != 0) {
        count = track->numVoices;
        if (count != 0) {
            for (i = gSynthNumVoices, voice = gSynthVoices; i--; voice++) {
                if (voice->active) {
                    if (voice->track == track->id) {
                        pan = track->pan + voice->region->pan - 0x40;
                        if (pan >= 0x80) {
                            pan = 0x7F;
                        }
                        if (pan < 0) {
                            pan = 0;
                        }
                        /* retail narrows pan to a byte before the call */
                        alSynSetPan(gAudioSynth, &gAudioVoices[voice->index], (u8)pan);
                        if (--count == 0) {
                            break;
                        }
                    }
                }
            }
        }
    }
}

/* Sustain pedal: when it goes up, release the notes it was holding. */
void SynthSustain(SeqTrack *track)
{
    static u8 count;
    static u8 i;
    static SynthVoice *voice;

    if (track->cmd[1] == 0) {
        count = track->numVoices;
        track->noSustain = 1;
        if (count != 0) {
            voice = gSynthVoices;
            i = gSynthNumVoices;
            while (i--) {
                if (voice->active && !voice->releasing && voice->track == track->id && voice->sustained != 0) {
                    voice->sustained = 0;
                    SynthReleaseVoice(voice);
                    if (--count == 0) {
                        return;
                    }
                }
                voice++;
            }
        }
    } else {
        track->noSustain = 0;
    }
}

/* Track reverb. Retail calls alSynSetPan here, so changing the reverb of a
 * playing voice moves its pan instead. */
void SynthReverb(SeqTrack *track)
{
    static s32 count;
    static s32 i;
    static SynthVoice *voice;
    static u8 value;

    value = track->cmd[1];
    if (track->reverb == value) {
        return;
    }
    track->reverb = value;
    count = track->numVoices;
    if (count != 0) {
        voice = gSynthVoices;
        i = gSynthNumVoices;
        while (i--) {
            if (voice->active && voice->track == track->id) {
                alSynSetPan(gAudioSynth, &gAudioVoices[voice->index], value);
                if (--count == 0) {
                    return;
                }
            }
            voice++;
        }
    }
}

void SynthOp10(SeqTrack *track)
{
}

/* Claim a voice for a note of `track` and start it. */
void SynthStartVoice(SynthVoice *voice, SeqTrack *track, SynthRegion *region, SynthSound *sound, u8 key, u8 velocity)
{
    voice->active = 1;
    voice->releasing = 0;
    voice->attacking = 1;
    voice->track = track->id;
    voice->priority = region->priority;
    voice->key = key;
    voice->velocity = velocity;
    voice->sustained = 0;
    voice->region = region;
    voice->sound = sound;
    voice->time = *gSynthClock;
    track->numVoices++;
    gSynthPlayer->numActiveVoices++;
    SynthKeyOn(voice);
}

/* Stop a voice now. A track that has stopped is closed with its last voice. */
void SynthFreeVoice(SynthVoice *voice)
{
    static SeqTrack *track;

    alSynStopVoice(gAudioSynth, &gAudioVoices[voice->index]);
    alSynFreeVoice(gAudioSynth, &gAudioVoices[voice->index]);
    track = &gSynthTracks[voice->track];
    gSynthPlayer->numActiveVoices--;
    track->numVoices--;
    if (track->numVoices == 0 && track->stopped && !track->muted) {
        SeqNullStop(track);
    }
    voice->active = 0;
    voice->releasing = 0;
    voice->attacking = 0;
}

/* Fade a voice out over `time` milliseconds. */
void SynthFadeVoice(SynthVoice *voice, s32 time)
{
    alSynSetPriority(gAudioSynth, &gAudioVoices[voice->index], 0);
    alSynSetVol(gAudioSynth, &gAudioVoices[voice->index], 0, time * 1000);
    voice->releasing = 1;
    voice->attacking = 0;
    voice->time = *gSynthClock + time;
}

/* Fade a voice out over its region's release time. */
void SynthReleaseVoice(SynthVoice *voice)
{
    alSynSetPriority(gAudioSynth, &gAudioVoices[voice->index], 0);
    alSynSetVol(gAudioSynth, &gAudioVoices[voice->index], 0, voice->region->releaseTime * 1000);
    voice->releasing = 1;
    voice->attacking = 0;
    voice->time = *gSynthClock + voice->region->releaseTime;
}

/* End of the attack: start the decay to the region's decay level. Retail
 * leaves gSynthDecayEnabled at 0, so voices stay at their attack level. */
void SynthEndAttack(SynthVoice *voice)
{
    static u32 volume;
    static SeqTrack *track;

    track = &gSynthTracks[voice->track];
    if (track->soundClass == SEQ_CLASS_EFFECT) {
        volume = (u32)(voice->velocity * voice->region->volume * track->volume * gSeqEffectVolume) >> 13;
    } else {
        volume = (u32)(voice->velocity * voice->region->volume * track->volume * gSeqMusicVolume) >> 13;
    }
    volume = (voice->region->decayLevel * volume) >> 7;
    if (gSynthDecayEnabled != 0) {
        alSynSetVol(gAudioSynth, &gAudioVoices[voice->index], volume, voice->region->decayTime * 1000);
    }
    voice->attacking = 0;
}

/* Play a note with a free voice, or take one over. Only voices of the same or
 * lower priority than the region are considered. */
void SynthPlayRegion(SeqTrack *track, SynthRegion *region, SynthSound *sound, u8 key, u8 velocity)
{
    static s32 i;
    static s32 found;
    static SynthVoice *voice;
    static SynthVoice *best;
    static s32 priority;
    static u32 oldest;

    oldest = -1;
    priority = 0x100;
    best = 0;
    found = 0;
    i = gSynthNumVoices;
    voice = gSynthVoices;
    while (i--) {
        if (!voice->active) {
            SynthStartVoice(voice, track, region, sound, key, velocity);
            found = 0;
            break;
        }
        if (region->priority >= voice->priority) {
            if (voice->priority < priority) {
                oldest = voice->time;
                found = 1;
                priority = voice->priority;
                best = voice;
            } else if (voice->releasing) {
                if (best->releasing) {
                    if (voice->time < oldest) {
                        found = 1;
                        priority = voice->priority;
                        oldest = voice->time;
                        best = voice;
                    }
                } else {
                    oldest = voice->time;
                    found = 1;
                    priority = voice->priority;
                    best = voice;
                }
            } else if (!best->releasing) {
                if (voice->time < oldest) {
                    found = 1;
                    priority = voice->priority;
                    oldest = voice->time;
                    best = voice;
                }
            }
        }
        voice++;
    }
    if (found) {
        SynthFreeVoice(best);
        SynthStartVoice(best, track, region, sound, key, velocity);
    }
}

/* Note on: start a voice for every region of the program that covers
 * the key. */
void SynthNoteOn(SeqTrack *track)
{
    static s32 n;
    static u8 key;
    static u8 velocity;
    static u8 count;
    static SynthProgram *program;
    static SynthRegion *region;
    static SynthSound *sound;

    key = track->cmd[1];
    velocity = track->cmd[2];
    program = &gSynthPrograms[track->program];
    count = program->numRegions;
    for (n = 0; count--; n++) {
        region = &gSynthRegions[program->firstRegion + n];
        sound = &gSynthSounds[region->sound];
        if (key >= region->minKey && region->maxKey >= key) {
            SynthPlayRegion(track, region, sound, key, velocity);
        }
    }
}

/* Note off: release (or mark for release under sustain) the key's voices. */
void SynthNoteOff(SeqTrack *track)
{
    static s32 i;
    static SynthVoice *voice;

    voice = gSynthVoices;
    i = gSynthNumVoices;
    while (i--) {
        if (voice->active && !voice->releasing && voice->key == ((SeqCmd *)track->cmd)->arg1 &&
            voice->track == track->id) {
            if (track->noSustain) {
                SynthReleaseVoice(voice);
            } else {
                voice->sustained = 1;
            }
        }
        voice++;
    }
}
