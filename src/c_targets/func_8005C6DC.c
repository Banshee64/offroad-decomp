#include "offroad_names.h"
#include "offroad_libaudio.h"
#include "offroad_audio.h"

extern int __nextSampleTime(ALSynth *, ALPlayer **);
extern int _timeToSamplesNoRound(ALSynth *, int);
extern void _collectPVoices(ALSynth *);

/* alAudioFrame: run due clients, then emit stereo audio in bounded chunks.
 * The former 8005C858 label is this routine's shared epilogue. */
Acmd *alAudioFrame(Acmd *commands, int *count, short *buffer, int samples)
{
    ALPlayer *client;
    ALFilter *output;
    ALSynth *driver = &alGlobals->drvr;
    short temporary = 0;
    Acmd *end = commands;
    Acmd *cursor;
    int chunk;
    short *destination = buffer;

    if (driver->head == 0) {
        *count = 0;
        return commands;
    }
    for (driver->paramSamples = __nextSampleTime(driver, &client);
         driver->paramSamples - driver->curSamples < samples;
         driver->paramSamples = __nextSampleTime(driver, &client)) {
        driver->paramSamples &= ~15;
        client->samplesLeft += _timeToSamplesNoRound(driver, client->handler(client));
    }
    driver->paramSamples &= ~15;
    while (samples > 0) {
        chunk = driver->maxOutSamples < samples ? driver->maxOutSamples : samples;
        cursor = end;
        aSegment(cursor++, 0, 0);
        output = driver->outputFilter;
        output->setParam(output, AL_FILTER_SET_DRAM, destination);
        end = output->handler(output, &temporary, chunk, driver->curSamples, cursor);
        samples -= chunk;
        destination += chunk << 1;
        driver->curSamples += chunk;
    }
    *count = end - commands;
    _collectPVoices(driver);
    return end;
}
