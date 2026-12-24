#!/usr/bin/env python3
"""Exercise synthesizer construction and audio scheduling with SDK call spies."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
ABI_CHECK = r'''
#include <stddef.h>
#include "offroad_libaudio.h"
_Static_assert(sizeof(ALSynth) == 0x4c, "synth layout");
_Static_assert(offsetof(ALSynth, paramSamples) == 0x1c, "parameter clock");
_Static_assert(offsetof(ALSynth, curSamples) == 0x20, "sample clock");
_Static_assert(offsetof(ALSynth, outputFilter) == 0x38, "output filter");
_Static_assert(offsetof(ALSynth, maxOutSamples) == 0x48, "chunk limit");
_Static_assert(sizeof(PVoice) == 0xdc, "voice stride");
_Static_assert(offsetof(PVoice, decoder) == 0x10, "decoder");
_Static_assert(offsetof(PVoice, resampler) == 0x58, "resampler");
_Static_assert(offsetof(PVoice, envmixer) == 0x8c, "envelope mixer");
_Static_assert(sizeof(ALParam) == 0x1c, "update stride");
_Static_assert(sizeof(ALPlayer) == 0x14, "player layout");
_Static_assert(offsetof(ALPlayer, handler) == 8, "callback");
_Static_assert(offsetof(ALPlayer, samplesLeft) == 0x10, "callback clock");
_Static_assert(offsetof(ALSynConfig, fxType) == 0x1c, "effect selector");
_Static_assert(offsetof(ALSynConfig, params) == 0x20, "custom effect parameters");
_Static_assert(sizeof(ALSave) == 0x1c, "save filter allocation");
_Static_assert(sizeof(ALAuxBus) == 0x4c, "aux bus allocation");
_Static_assert(sizeof(ALMainBus) == 0x20, "main bus allocation");
'''
HARNESS = r'''
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "src/c_targets/func_8005C410.c"
#include "src/c_targets/func_8005C6DC.c"

static ALGlobals globals;
ALGlobals *alGlobals = &globals;
#define synth (globals.drvr)
static ALSynConfig config;
static void *blocks[7];
static size_t sizes[7];
static int allocs, effects, connections, voice_index, stage, save_connected;
static PVoice *active;

void *func_8005C3C0(u8 *file, s32 line, ALHeap *heap, s32 count, s32 size) {
    const int counts[] = {1, 1, config.maxPVoices, 1, config.maxPVoices,
                          config.maxPVoices, config.maxUpdates};
    const int widths[] = {sizeof(ALSave), sizeof(ALAuxBus), sizeof(void *), sizeof(ALMainBus),
                          sizeof(void *), sizeof(PVoice), sizeof(ALParam)};
    unsigned char *memory;
    assert(!file && !line && heap == (void *)config.heap && allocs < 7);
    assert(count == counts[allocs] && size == widths[allocs]);
    sizes[allocs] = count * size;
    memory = malloc(sizes[allocs] + 16);
    assert(memory);
    memset(memory, 0xa5, sizes[allocs] + 16);
    blocks[allocs++] = memory;
    return memory;
}
void func_800635B8(ALSave *save) { assert(allocs == 1 && save == blocks[0]); }
void func_80063500(ALAuxBus *bus, void *sources, int count) {
    assert(allocs == 3 && bus == blocks[1] && sources == blocks[2]);
    assert(count == config.maxPVoices);
}
void func_8006355C(ALMainBus *bus, void *sources, int count) {
    assert(allocs == 5 && bus == blocks[3] && sources == blocks[4]);
    assert(count == config.maxPVoices);
}
ALFx *func_8005D0F0(ALSynth *driver, s16 bus, ALSynConfig *cfg, ALHeap *heap) {
    assert(driver == &synth && bus == 0 && cfg == &config && heap == (void *)config.heap);
    assert(config.fxType && allocs == 5);
    effects++;
    return 0;
}
int func_800650B0(void *bus, int command, void *source) {
    assert(!config.fxType && bus == blocks[3] && command == 2 && source == blocks[1]);
    connections++;
    return 0;
}
void func_8005C32C(ALLink *node, ALLink *head) {
    assert(allocs == 6 && stage == 0 && head == &synth.pFreeList);
    active = &((PVoice *)blocks[5])[voice_index];
    assert(node == &active->node);
    node->next = head->next;
    node->prev = head;
    if (head->next) head->next->prev = node;
    head->next = node;
    stage++;
}
void func_800633C4(ALLoadFilter *decoder, ALDMANew dma, ALHeap *heap) {
    assert(stage++ == 1 && decoder == &active->decoder);
    assert((void *)dma == config.dmaproc && heap == (void *)config.heap && active->vvoice == 0);
}
void func_80063DE0(void *decoder, s32 command, void *source) {
    assert(stage++ == 2 && decoder == &active->decoder && command == 1 && !source);
}
void func_80063474(ALResampler *resampler, ALHeap *heap) {
    assert(stage++ == 3 && resampler == &active->resampler && heap == (void *)config.heap);
}
int func_800652CC(void *resampler, int command, void *source) {
    assert(stage++ == 4 && resampler == &active->resampler && command == 1);
    assert(source == &active->decoder);
    return 0;
}
void func_8006330C(ALEnvMixer *mixer, ALHeap *heap) {
    assert(stage++ == 5 && mixer == &active->envmixer && heap == (void *)config.heap);
}
int func_8006476C(void *mixer, int command, void *source) {
    assert(stage++ == 6 && mixer == &active->envmixer && command == 1);
    assert(source == &active->resampler);
    return 0;
}
int func_800641EC(void *bus, int command, void *source) {
    assert(stage == 7 && bus == blocks[1] && command == 2 && source == &active->envmixer);
    stage = 0;
    voice_index++;
    return 0;
}
int func_80066070(void *save, int command, void *source) {
    assert(voice_index == config.maxPVoices && stage == 0);
    assert(save == blocks[0] && command == 1 && source == blocks[3]);
    save_connected++;
    return 0;
}

static void test_constructor(void) {
    const int voices[] = {0, 1, 4}, updates[] = {0, 1, 5};
    int v, u, fx, i, j, heap_token, dma_token;
    for (v = 0; v < 3; v++) for (u = 0; u < 3; u++) for (fx = 0; fx < 2; fx++) {
        ALLink *link;
        ALParam *param;
        memset(&synth, 0xa5, sizeof(synth));
        memset(&config, 0, sizeof(config));
        config.maxPVoices = voices[v];
        config.maxUpdates = updates[u];
        config.fxType = fx;
        config.heap = (ALHeap *)(void *)&heap_token;
        config.dmaproc = &dma_token;
        config.outputRate = 32000;
        allocs = effects = connections = voice_index = stage = save_connected = 0;
        func_8005C410(&synth, &config);
        assert(allocs == 7 && effects == fx && connections == !fx && save_connected == 1);
        assert(!synth.head && synth.numPVoices == voices[v] && synth.maxAuxBusses == 1);
        assert(!synth.paramSamples && !synth.curSamples && synth.maxOutSamples == 160);
        assert(synth.outputRate == 32000 && (void *)synth.heap == (void *)&heap_token);
        assert((void *)synth.dma == (void *)&dma_token);
        assert((void *)synth.outputFilter == blocks[0] && (void *)synth.auxBus == blocks[1]);
        assert((void *)synth.mainBus == blocks[3] && !synth.pFreeList.prev);
        assert(!synth.pAllocList.next && !synth.pAllocList.prev);
        assert(!synth.pLameList.next && !synth.pLameList.prev);
        link = synth.pFreeList.next;
        for (i = voices[v] - 1; i >= 0; i--) {
            PVoice *p = &((PVoice *)blocks[5])[i];
            assert(link == &p->node && !p->vvoice && p->channelKnob == &p->envmixer.filter);
            assert(link->prev == (i == voices[v]-1 ? &synth.pFreeList :
                                 &((PVoice *)blocks[5])[i+1].node));
            link = link->next;
        }
        assert(!link);
        param = synth.paramList;
        for (i = updates[u] - 1; i >= 0; i--) {
            assert(param == &((ALParam *)blocks[6])[i]);
            param = param->next;
        }
        assert(!param);
        for (i = 0; i < 7; i++) {
            for (j = 0; j < 16; j++) assert(((unsigned char *)blocks[i])[sizes[i]+j] == 0xa5);
            free(blocks[i]);
        }
    }
}

static ALPlayer player;
static ALFilter output;
static int due, callbacks, next_calls, conversions, collected, chunks, sent, total, sets;
static short *audio_buffer;
static Acmd *command_buffer;
int func_8005C9F8(ALSynth *driver, ALPlayer **client) {
    assert(driver == &synth);
    next_calls++;
    *client = &player;
    return driver->curSamples + (callbacks < due ? 3 : total + 7);
}
static ALMicroTime client_handler(void *client) {
    assert(client == &player && callbacks < due);
    assert(synth.paramSamples == ((1003 + 3) & ~15));
    callbacks++;
    return 64;
}
int func_8005C964(ALSynth *driver, int usec) {
    assert(driver == &synth && usec == 64 && conversions + 1 == callbacks);
    conversions++;
    return 32;
}
void func_8005C8D0(ALSynth *driver) {
    assert(driver == &synth && sent == total);
    collected++;
}
static int set_destination(void *filter, int command, void *destination) {
    assert(filter == &output && command == 6 && sets == chunks);
    assert(destination == audio_buffer + 2*sent);
    sets++;
    return 0;
}
static Acmd *pull(void *filter, short *tmp, int samples, int time, Acmd *cursor) {
    int expected = total-sent < 160 ? total-sent : 160;
    assert(filter == &output && samples == expected && time == 1003+sent);
    assert(sets == chunks+1 && *tmp == chunks);
    assert(cursor == command_buffer + 2*chunks + 1);
    assert(cursor[-1].words.w0 == 0x07000000 && !cursor[-1].words.w1);
    cursor->words.w0 = 0x12340000u + chunks;
    cursor->words.w1 = samples;
    (*tmp)++;
    chunks++;
    sent += samples;
    return cursor+1;
}
static void test_frames(void) {
    const int lengths[] = {0, 1, 159, 160, 161, 321};
    short buffer[1024];
    Acmd commands[16];
    int i, active_client, schedule, count;
    for (i = 0; i < 6; i++) for (active_client = 0; active_client < 2; active_client++)
        for (schedule = 0; schedule < 2; schedule++) {
            Acmd *end;
            memset(&synth, 0, sizeof(synth));
            memset(commands, 0xa5, sizeof(commands));
            total = lengths[i];
            due = schedule && total > 3 ? 2 : 0;
            callbacks = next_calls = conversions = collected = chunks = sent = sets = 0;
            player.handler = client_handler;
            player.samplesLeft = 100;
            output.handler = pull;
            output.setParam = set_destination;
            synth.head = active_client ? &player : 0;
            synth.outputFilter = &output;
            synth.curSamples = 1003;
            synth.paramSamples = 123;
            synth.maxOutSamples = 160;
            audio_buffer = buffer;
            command_buffer = commands;
            count = -1;
            end = func_8005C6DC(commands, &count, buffer, total);
            assert(count == chunks*2 && end == commands+count);
            assert(commands[count].words.w0 == 0xa5a5a5a5u && commands[count].words.w1 == 0xa5a5a5a5u);
            if (active_client) {
                assert(callbacks == due && conversions == due && next_calls == due+1);
                assert(player.samplesLeft == 100+32*due);
                assert(chunks == (total+159)/160 && sent == total && collected == 1);
                assert(synth.curSamples == 1003+total);
                assert(synth.paramSamples == ((1003+total+7) & ~15));
            } else {
                assert(!next_calls && !callbacks && !conversions && !collected && !chunks);
                assert(synth.curSamples == 1003 && synth.paramSamples == 123);
            }
        }
}
int main(void) { test_constructor(); test_frames(); return 0; }
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-synth-driver-") as directory:
        source = Path(directory) / "test.c"
        binary = Path(directory) / "test"
        abi = Path(directory) / "abi.c"
        abi.write_text(resolve_includes(ABI_CHECK))
        subprocess.run(["mips64-elf-gcc", "-std=c11", "-mabi=32", "-EB",
                        "-fsyntax-only", "-I", str(ROOT / "include"), str(abi)], check=True)
        source.write_text(resolve_includes(HARNESS))
        for optimization in ("-O0", "-O2"):
            subprocess.run(["cc", "-std=c99", optimization, "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-I", str(ROOT),
                            "-I", str(ROOT / "include"), str(source),
                            "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)
    print("Synth driver: MIPS ABI checks and 18 constructor/24 frame cases passed at O0/O2 with UBSan")


if __name__ == "__main__":
    main()
