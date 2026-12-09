/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_sequencer.h"

extern s32 gSoundReady;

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
