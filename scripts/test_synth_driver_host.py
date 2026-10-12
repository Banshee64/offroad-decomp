#!/usr/bin/env python3
"""Exercise synthesizer construction and audio scheduling with SDK call spies."""
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ABI_CHECK = r'''
#include <stddef.h>
#include "offroad_synth_driver.h"
_Static_assert(sizeof(SynthDriver) == 0x4c, "synth layout");
_Static_assert(offsetof(SynthDriver, param_samples) == 0x1c, "parameter clock");
_Static_assert(offsetof(SynthDriver, current_samples) == 0x20, "sample clock");
_Static_assert(offsetof(SynthDriver, output) == 0x38, "output filter");
_Static_assert(offsetof(SynthDriver, max_samples) == 0x48, "chunk limit");
_Static_assert(sizeof(SynthPhysicalVoice) == 0xdc, "voice stride");
_Static_assert(offsetof(SynthPhysicalVoice, decoder) == 0x10, "decoder");
_Static_assert(offsetof(SynthPhysicalVoice, resampler) == 0x58, "resampler");
_Static_assert(offsetof(SynthPhysicalVoice, envmixer) == 0x8c, "envelope mixer");
_Static_assert(sizeof(SynthParam) == 0x1c, "update stride");
_Static_assert(sizeof(SynthPlayer) == 0x14, "player layout");
_Static_assert(offsetof(SynthPlayer, handler) == 8, "callback");
_Static_assert(offsetof(SynthPlayer, samples_left) == 0x10, "callback clock");
_Static_assert(offsetof(SynthConfig, effect) == 0x1c, "effect selector");
_Static_assert(offsetof(SynthConfig, effect_params) == 0x20, "custom effect parameters");
'''
HARNESS = r'''
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "src/c_targets/func_8005C410.c"
#include "src/c_targets/func_8005C6DC.c"

static SynthDriver synth;
SynthDriver *D_80084D00 = &synth;
static SynthConfig config;
static void *blocks[7];
static size_t sizes[7];
static int allocs, effects, connections, voice_index, stage, save_connected;
static SynthPhysicalVoice *active;

void *func_8005C3C0(void *file, int line, void *heap, int count, int size) {
    const int counts[] = {1, 1, config.max_physical, 1, config.max_physical,
                          config.max_physical, config.max_updates};
    const int widths[] = {0x1c, 0x4c, sizeof(void *), 0x20, sizeof(void *),
                          sizeof(SynthPhysicalVoice), sizeof(SynthParam)};
    unsigned char *memory;
    assert(!file && !line && heap == config.heap && allocs < 7);
    assert(count == counts[allocs] && size == widths[allocs]);
    sizes[allocs] = count * size;
    memory = malloc(sizes[allocs] + 16);
    assert(memory);
    memset(memory, 0xa5, sizes[allocs] + 16);
    blocks[allocs++] = memory;
    return memory;
}
void func_800635B8(void *save) { assert(allocs == 1 && save == blocks[0]); }
void func_80063500(void *bus, void *sources, int count) {
    assert(allocs == 3 && bus == blocks[1] && sources == blocks[2]);
    assert(count == config.max_physical);
}
void func_8006355C(void *bus, void *sources, int count) {
    assert(allocs == 5 && bus == blocks[3] && sources == blocks[4]);
    assert(count == config.max_physical);
}
void *func_8005D0F0(SynthDriver *driver, short bus, void *cfg, void *heap) {
    assert(driver == &synth && bus == 0 && cfg == &config && heap == config.heap);
    assert(config.effect && allocs == 5);
    effects++;
    return 0;
}
int func_800650B0(void *bus, int command, void *source) {
    assert(!config.effect && bus == blocks[3] && command == 2 && source == blocks[1]);
    connections++;
    return 0;
}
void func_8005C32C(SynthLink *node, SynthLink *head) {
    assert(allocs == 6 && stage == 0 && head == &synth.free_list);
    active = &((SynthPhysicalVoice *)blocks[5])[voice_index];
    assert(node == &active->link);
    node->next = head->next;
    node->prev = head;
    if (head->next) head->next->prev = node;
    head->next = node;
    stage++;
}
void func_800633C4(void *decoder, void *dma, void *heap) {
    assert(stage++ == 1 && decoder == active->decoder);
    assert(dma == config.dma && heap == config.heap && active->voice == 0);
}
int func_80063DE0(void *decoder, int command, void *source) {
    assert(stage++ == 2 && decoder == active->decoder && command == 1 && !source);
    return 0;
}
void func_80063474(void *resampler, void *heap) {
    assert(stage++ == 3 && resampler == active->resampler && heap == config.heap);
}
int func_800652CC(void *resampler, int command, void *source) {
    assert(stage++ == 4 && resampler == active->resampler && command == 1);
    assert(source == active->decoder);
    return 0;
}
void func_8006330C(void *mixer, void *heap) {
    assert(stage++ == 5 && mixer == active->envmixer && heap == config.heap);
}
int func_8006476C(void *mixer, int command, void *source) {
    assert(stage++ == 6 && mixer == active->envmixer && command == 1);
    assert(source == active->resampler);
    return 0;
}
int func_800641EC(void *bus, int command, void *source) {
    assert(stage == 7 && bus == blocks[1] && command == 2 && source == active->envmixer);
    stage = 0;
    voice_index++;
    return 0;
}
int func_80066070(void *save, int command, void *source) {
    assert(voice_index == config.max_physical && stage == 0);
    assert(save == blocks[0] && command == 1 && source == blocks[3]);
    save_connected++;
    return 0;
}

static void test_constructor(void) {
    const int voices[] = {0, 1, 4}, updates[] = {0, 1, 5};
    int v, u, fx, i, j, heap_token, dma_token;
    for (v = 0; v < 3; v++) for (u = 0; u < 3; u++) for (fx = 0; fx < 2; fx++) {
        SynthLink *link;
        SynthParam *param;
        memset(&synth, 0xa5, sizeof(synth));
        memset(&config, 0, sizeof(config));
        config.max_physical = voices[v];
        config.max_updates = updates[u];
        config.effect = fx;
        config.heap = &heap_token;
        config.dma = &dma_token;
        config.output_rate = 32000;
        allocs = effects = connections = voice_index = stage = save_connected = 0;
        func_8005C410(&synth, &config);
        assert(allocs == 7 && effects == fx && connections == !fx && save_connected == 1);
        assert(!synth.head && synth.voice_count == voices[v] && synth.aux_count == 1);
        assert(!synth.param_samples && !synth.current_samples && synth.max_samples == 160);
        assert(synth.output_rate == 32000 && synth.heap == &heap_token && synth.dma == &dma_token);
        assert((void *)synth.output == blocks[0] && synth.aux_bus == blocks[1]);
        assert(synth.main_bus == blocks[3] && !synth.free_list.prev);
        assert(!synth.allocated_list.next && !synth.allocated_list.prev);
        assert(!synth.lame_list.next && !synth.lame_list.prev);
        link = synth.free_list.next;
        for (i = voices[v] - 1; i >= 0; i--) {
            SynthPhysicalVoice *p = &((SynthPhysicalVoice *)blocks[5])[i];
            assert(link == &p->link && !p->voice && p->channel == p->envmixer);
            assert(link->prev == (i == voices[v]-1 ? &synth.free_list :
                                 &((SynthPhysicalVoice *)blocks[5])[i+1].link));
            link = link->next;
        }
        assert(!link);
        param = synth.params;
        for (i = updates[u] - 1; i >= 0; i--) {
            assert(param == &((SynthParam *)blocks[6])[i]);
            param = param->next;
        }
        assert(!param);
        for (i = 0; i < 7; i++) {
            for (j = 0; j < 16; j++) assert(((unsigned char *)blocks[i])[sizes[i]+j] == 0xa5);
            free(blocks[i]);
        }
    }
}

static SynthPlayer player;
static SemanticFilter output;
static int due, callbacks, next_calls, conversions, collected, chunks, sent, total, sets;
static short *audio_buffer;
static SemanticAcmd *command_buffer;
int func_8005C9F8(SynthDriver *driver, SynthPlayer **client) {
    assert(driver == &synth);
    next_calls++;
    *client = &player;
    return driver->current_samples + (callbacks < due ? 3 : total + 7);
}
static int client_handler(SynthPlayer *client) {
    assert(client == &player && callbacks < due);
    assert(synth.param_samples == ((1003 + 3) & ~15));
    callbacks++;
    return 64;
}
int func_8005C964(SynthDriver *driver, int usec) {
    assert(driver == &synth && usec == 64 && conversions + 1 == callbacks);
    conversions++;
    return 32;
}
void func_8005C8D0(SynthDriver *driver) {
    assert(driver == &synth && sent == total);
    collected++;
}
static int set_destination(void *filter, int command, void *destination) {
    assert(filter == &output && command == 6 && sets == chunks);
    assert(destination == audio_buffer + 2*sent);
    sets++;
    return 0;
}
static SemanticAcmd *pull(void *filter, short *tmp, int samples, int time, SemanticAcmd *cursor) {
    int expected = total-sent < 160 ? total-sent : 160;
    assert(filter == &output && samples == expected && time == 1003+sent);
    assert(sets == chunks+1 && *tmp == chunks);
    assert(cursor == command_buffer + 2*chunks + 1);
    assert(cursor[-1].w0 == 0x07000000 && !cursor[-1].w1);
    cursor->w0 = 0x12340000u + chunks;
    cursor->w1 = samples;
    (*tmp)++;
    chunks++;
    sent += samples;
    return cursor+1;
}
static void test_frames(void) {
    const int lengths[] = {0, 1, 159, 160, 161, 321};
    short buffer[1024];
    SemanticAcmd commands[16];
    int i, active_client, schedule, count;
    for (i = 0; i < 6; i++) for (active_client = 0; active_client < 2; active_client++)
        for (schedule = 0; schedule < 2; schedule++) {
            SemanticAcmd *end;
            memset(&synth, 0, sizeof(synth));
            memset(commands, 0xa5, sizeof(commands));
            total = lengths[i];
            due = schedule && total > 3 ? 2 : 0;
            callbacks = next_calls = conversions = collected = chunks = sent = sets = 0;
            player.handler = client_handler;
            player.samples_left = 100;
            output.handler = pull;
            output.setParam = set_destination;
            synth.head = active_client ? &player : 0;
            synth.output = &output;
            synth.current_samples = 1003;
            synth.param_samples = 123;
            synth.max_samples = 160;
            audio_buffer = buffer;
            command_buffer = commands;
            count = -1;
            end = func_8005C6DC(commands, &count, buffer, total);
            assert(count == chunks*2 && end == commands+count);
            assert(commands[count].w0 == 0xa5a5a5a5u && commands[count].w1 == 0xa5a5a5a5u);
            if (active_client) {
                assert(callbacks == due && conversions == due && next_calls == due+1);
                assert(player.samples_left == 100+32*due);
                assert(chunks == (total+159)/160 && sent == total && collected == 1);
                assert(synth.current_samples == 1003+total);
                assert(synth.param_samples == ((1003+total+7) & ~15));
            } else {
                assert(!next_calls && !callbacks && !conversions && !collected && !chunks);
                assert(synth.current_samples == 1003 && synth.param_samples == 123);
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
        abi.write_text(ABI_CHECK)
        subprocess.run(["mips64-elf-gcc", "-std=c11", "-mabi=32", "-EB",
                        "-fsyntax-only", "-I", str(ROOT / "include"), str(abi)], check=True)
        source.write_text(HARNESS)
        for optimization in ("-O0", "-O2"):
            subprocess.run(["cc", "-std=c99", optimization, "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-I", str(ROOT),
                            "-I", str(ROOT / "include"), str(source),
                            "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)
    print("Synth driver: MIPS ABI checks and 18 constructor/24 frame cases passed at O0/O2 with UBSan")


if __name__ == "__main__":
    main()
