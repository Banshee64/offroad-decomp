#include "offroad_names.h"
#include "offroad_synth_driver.h"

extern SynthDriver *D_80084D00;
extern int __nextSampleTime(SynthDriver *, SynthPlayer **);
extern int _timeToSamplesNoRound(SynthDriver *, int);
extern void _collectPVoices(SynthDriver *);

/* alAudioFrame: run due clients, then emit stereo audio in bounded chunks.
 * The former 8005C858 label is this routine's shared epilogue. */
SemanticAcmd *func_8005C6DC(SemanticAcmd *commands, int *count,
                           short *buffer, int samples)
{
    SynthPlayer *client;
    SemanticFilter *output;
    SynthDriver *driver = D_80084D00;
    short temporary = 0;
    SemanticAcmd *end = commands;
    SemanticAcmd *cursor;
    int chunk;
    short *destination = buffer;

    if (driver->head == 0) {
        *count = 0;
        return commands;
    }
    for (driver->param_samples = __nextSampleTime(driver, &client);
         driver->param_samples - driver->current_samples < samples;
         driver->param_samples = __nextSampleTime(driver, &client)) {
        driver->param_samples &= ~15;
        client->samples_left += _timeToSamplesNoRound(driver, client->handler(client));
    }
    driver->param_samples &= ~15;
    while (samples > 0) {
        chunk = driver->max_samples < samples ? driver->max_samples : samples;
        cursor = end;
        cursor->w0 = 0x07000000;
        cursor->w1 = 0;
        cursor++;
        output = driver->output;
        output->setParam(output, 6, destination);
        end = output->handler(output, &temporary, chunk, driver->current_samples, cursor);
        samples -= chunk;
        destination += chunk << 1;
        driver->current_samples += chunk;
    }
    *count = end - commands;
    _collectPVoices(driver);
    return end;
}
