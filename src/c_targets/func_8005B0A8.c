/* ido: 5.3 -O2 -mips1 -Wab,-r4300_mul */
/* section: .bss 0x8008DED4 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

typedef struct { u8 op; u8 arg1; u8 arg2; } SeqCmd;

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
