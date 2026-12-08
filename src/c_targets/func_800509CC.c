/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_audio.h"

extern OffroadOSTask *AudioBuildTask(AudioOutput *, s32 *);

/* Build the next audio task and swap command lists; null before AudioInit. */
OffroadOSTask *AudioNextTask(void)
{
    OffroadOSTask *task;

    if (gAudioReady == 0) {
        return 0;
    }
    task = AudioBuildTask(gAudioManager.outputs[gAudioOutputIndex], &gAudioOutputIndex);
    gAudioLastOutput = gAudioManager.outputs[gAudioOutputIndex];
    if (++gAudioOutputIndex == AUDIO_NUM_OUTPUTS) {
        gAudioOutputIndex = 0;
    }
    if (task != 0) {
        gAudioCmdListIndex ^= 1;
    }
    return task;
}
