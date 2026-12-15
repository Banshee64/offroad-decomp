#!/usr/bin/env python3
"""Synthetic list, submission, cache dispatch, and transfer-chunk boundary tests."""
import argparse
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
HARNESS = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
@SOURCES@
OffroadDmaRequestQueue D_8008837C, D_80088384;
volatile OffroadDmaRequest *volatile D_800849E0;
s32 D_8012C208; /* gDmaStopped */
u32 D_80088368[4];
OffroadDmaRequest D_80106020[16];
OSIoMesg D_80103950; /* gDmaIoMesg */
OSMesgQueue D_80105EE8; /* gDmaMesgQueue */
static OffroadDmaRequest nodes[32], request;
static OSIntMask mask = 0x123456;
static unsigned mask_gets, sets, cache_count, dma_count, cases, cache_mutation;
static unsigned submit_mutation, probes, expected_probes;
static u32 chunk_source, chunk_dest, chunk_remaining, chunk_flags;
static unsigned chunk_mutation;
static int cache_events[8];
OSIntMask func_80061B70(void) { mask_gets++; return mask; }
OSIntMask func_80061DA0(OSIntMask value) {
    OSIntMask old = mask; mask = value; sets++;
    if (submit_mutation) {
        submit_mutation = 0;
        /* Queue selection precedes the mask change; insertion direction does not. */
        request.flags ^= 0x18;
    }
    return old;
}
static void cache_event(int event, void *address, u32 size) {
    assert(cache_count < 8 && D_800849E0 == &request);
    if (event != 2) assert(address == request.dramAddr && size == request.size);
    cache_events[cache_count++] = event;
    if (cache_mutation) {
        request.dramAddr = (void *)(uintptr_t)0x81234560;
        request.size = 47;
        request.romAddr = 0x456;
        request.flags = 4;
        D_8012C208 = cache_mutation == 2;
    }
}
void func_80061E40(void *a, s32 n) { cache_event(1, a, (u32)n); }
void func_80061EC0(void) { cache_event(2, 0, 0); }
void func_80061BD0(void *a, s32 n) { cache_event(3, a, (u32)n); }
void func_80061C80(void *a, s32 n) { cache_event(4, a, (u32)n); }
s32 func_800613C0(OSIoMesg *message, s32 priority, s32 direction, u32 rom, void *dram, u32 size, OSMesgQueue *queue) {
    assert(message == &D_80103950 && !priority && queue == &D_80105EE8);
    assert(D_800849E0 == &request && !D_8012C208);
    assert(direction == (s32)(request.flags & 1) && rom == request.romAddr);
    assert(dram == request.dramAddr && size == request.size);
    dma_count++; return -7;
}
static void reset_events(void) {
    mask_gets = sets = cache_count = dma_count = 0;
    mask = 0x123456; cache_mutation = submit_mutation = 0;
}
static void check_list(OffroadDmaRequestQueue *queue, const unsigned *order, unsigned count) {
    unsigned i;
    assert(queue->head == (count ? &nodes[order[0]] : 0));
    assert(queue->tail == (count ? &nodes[order[count-1]] : 0));
    for (i = 0; i < count; i++) {
        OffroadDmaRequest *n = &nodes[order[i]];
        assert(n->prev == (i ? &nodes[order[i-1]] : 0));
        assert(n->next == (i+1 < count ? &nodes[order[i+1]] : 0));
        assert(n->romAddr == 0x12340000 + order[i] && n->flags == order[i]);
        assert(n->reserved18 == 0xcafe0000 + order[i]);
    }
    assert(mask == 0x123456 && sets == mask_gets*2);
}
static void test_lists(void) {
    unsigned seed, step, i, order[32], count, used[32];
    for (seed = 1; seed <= 32; seed++) {
        u32 random = seed;
        OffroadDmaRequestQueue queue = {0, 0};
        memset(nodes, 0, sizeof(nodes)); memset(used, 0, sizeof(used)); count = 0;
        for (i = 0; i < 32; i++) {
            nodes[i].romAddr = 0x12340000 + i; nodes[i].flags = i;
            nodes[i].reserved18 = 0xcafe0000 + i;
        }
        for (step = 0; step < 1000; step++) {
            unsigned action, which, index, expected_gets = 1;
            OffroadDmaRequest *result, *expected;
            random = random*1664525U + 1013904223U; action = (random >> 24) % 7;
            reset_events();
            if (action < 2 && count < 32) {
                for (index = 0; used[index]; index++) {}
                used[index] = 1;
                result = action ? func_8004E960(&queue, &nodes[index]) : func_8004E8E0(&queue, &nodes[index]);
                assert(result == &nodes[index]);
                if (action) order[count] = index;
                else { memmove(order+1, order, count*sizeof(*order)); order[0] = index; }
                count++;
            } else if (action == 5 || action == 6) {
                result = action == 5 ? func_8004E8E0(&queue, 0) : func_8004E960(&queue, 0);
                assert(!result); expected_gets = 0;
            } else {
                which = count ? (random >> 8) % count : 0;
                if (action == 2) which = 0;
                if (action == 3 && count) which = count-1;
                expected = count ? &nodes[order[which]] : 0;
                if (action == 2) { result = func_8004EA88(&queue); expected_gets = 2; }
                else if (action == 3) { result = func_8004EAE0(&queue); expected_gets = 2; }
                else result = func_8004E9E0(&queue, expected);
                assert(result == expected);
                if (count) {
                    assert(!expected->prev && !expected->next);
                    used[order[which]] = 0; count--;
                    memmove(order+which, order+which+1, (count-which)*sizeof(*order));
                }
            }
            assert(mask_gets == expected_gets); check_list(&queue, order, count); cases++;
        }
    }
}
static void test_constructor(void) {
    struct slot { OffroadDmaRequest node; u32 guard[4]; } slots[32];
    unsigned count, i, g;
    for (count = 0; count <= 32; count++) {
        OffroadDmaRequestQueue queue;
        memset(slots, 0xa5, sizeof(slots)); reset_events();
        queue.head = queue.tail = &request;
        func_8004EB38(&queue, count ? &slots[0].node : 0, sizeof(*slots), count);
        assert(queue.head == (count ? &slots[0].node : 0));
        assert(queue.tail == (count ? &slots[count-1].node : 0));
        assert(mask_gets == 1 && sets == 2 && mask == 0x123456);
        for (i = 0; i < count; i++) {
            assert(slots[i].node.prev == (i ? &slots[i-1].node : 0));
            assert(slots[i].node.next == (i+1 < count ? &slots[i+1].node : 0));
            assert(slots[i].node.romAddr == 0xa5a5a5a5 && slots[i].node.flags == 0xa5a5a5a5);
            for (g = 0; g < 4; g++) assert(slots[i].guard[g] == 0xa5a5a5a5);
        }
        cases++;
    }
}
static void test_dispatch(void) {
    unsigned flags, suppress, mutation;
    for (flags = 0; flags < 64; flags++) for (suppress = 0; suppress < 2; suppress++)
    for (mutation = 0; mutation < 3; mutation++) {
        unsigned n = 0; int events[4];
        reset_events(); cache_mutation = mutation;
        memset(&request, 0, sizeof(request));
        request.flags = flags | 0x80000000U; request.romAddr = 0x765;
        request.dramAddr = (void *)(uintptr_t)0x80345678; request.size = 0x123;
        D_8012C208 = suppress;
        if (flags & 1) { if (flags & 2) events[n++] = 1; }
        else {
            if (flags & 2) { events[n++] = 2; events[n++] = 3; }
            if ((flags & 4) || (mutation && (flags & 2))) events[n++] = 4;
        }
        func_8004EE74(&request);
        assert(cache_count == n && !memcmp(events, cache_events, n*sizeof(*events)));
        assert(dma_count == (unsigned)(n && mutation ? mutation != 2 : !suppress));
        assert(!mask_gets && !sets); cases++;
    }
    reset_events(); D_800849E0 = &request; func_8004EE74(0);
    assert(!D_800849E0 && !dma_count && !cache_count); cases++;
}
static void test_submit(void) {
    unsigned flags, busy, mutation;
    for (flags = 0; flags < 64; flags++) for (busy = 0; busy < 2; busy++)
    for (mutation = 0; mutation < 2; mutation++) {
        OffroadDmaRequestQueue *chosen = flags & 8 ? &D_80088384 : &D_8008837C;
        OffroadDmaRequestQueue *other = flags & 8 ? &D_8008837C : &D_80088384;
        unsigned front = (flags ^ (mutation ? 0x18 : 0)) & 0x10;
        reset_events(); memset(&request, 0, sizeof(request));
        memset(nodes, 0, sizeof(nodes));
        chosen->head = chosen->tail = &nodes[0]; other->head = other->tail = &nodes[1];
        request.flags = flags | 0x8000; request.dramAddr = (void *)(uintptr_t)0x80200000;
        request.romAddr = 0x1000; request.size = 32;
        D_800849E0 = busy ? &nodes[2] : 0; D_8012C208 = 0;
        submit_mutation = mutation;
        assert(func_8004ECF8(&request) == &request);
        assert(!(request.flags & 0x8000) && mask == 0x123456 && sets == mask_gets*2);
        assert(other->head == &nodes[1] && other->tail == &nodes[1]);
        if (busy) {
            assert(mask_gets == 2 && !dma_count && !cache_count && D_800849E0 == &nodes[2]);
            assert(chosen->head == (front ? &request : &nodes[0]));
            assert(chosen->tail == (front ? &nodes[0] : &request));
        } else {
            assert(mask_gets == 1 && dma_count == 1 && D_800849E0 == &request);
            assert(chosen->head == &nodes[0] && chosen->tail == &nodes[0]);
        }
        cases++;
    }
}
OffroadDmaRequest *submit_probe(OffroadDmaRequest *r) {
    u32 amount = chunk_remaining > 0x6000 && chunk_remaining < 0x80000000U ? 0x6000 : chunk_remaining;
    assert(probes < expected_probes && r == &D_80106020[probes]);
    assert(r->romAddr == chunk_source && (uintptr_t)r->dramAddr == chunk_dest);
    assert(r->size == amount && r->flags == (chunk_flags & ~0x20U));
    assert(r->reserved18 == 0xdeadbeef);
    probes++;
    if (chunk_mutation && probes == 1) {
        D_80088368[0] += 16; D_80088368[1] += 32;
        chunk_source += 16; chunk_dest += 32;
    }
    chunk_remaining -= amount;
    if (chunk_remaining) { chunk_source += amount; chunk_dest += amount; }
    r->flags |= 0x8000;
    return 0;
}
#define func_8004ECF8 submit_probe
/* func_8004EBF0 views D_80088368 as a four-word transfer struct; give that
   view its own name and alias it to the harness's word array. */
#define D_80088368 D_80088368_transfer_view
#include "@DIRECTORY@/func_8004EBF0.c"
#undef D_80088368
__asm__(".globl D_80088368_transfer_view\n.set D_80088368_transfer_view, D_80088368");
#undef func_8004ECF8
static void test_chunks(void) {
    static const u32 sizes[] = {0, 1, 0x5fff, 0x6000, 0x6001, 0xbfff, 0xc000,
        0xc001, 0x18000, 0x80000000U, 0xffffffffU};
    unsigned s, flags, i;
    for (s = 0; s < sizeof(sizes)/sizeof(*sizes); s++) for (flags = 0; flags < 64; flags++)
    for (chunk_mutation = 0; chunk_mutation < 2; chunk_mutation++) {
        s32 result;
        for (i = 0; i < 16; i++) { memset(&D_80106020[i], 0, sizeof(D_80106020[i])); D_80106020[i].reserved18 = 0xdeadbeef; }
        chunk_source = 0xfffffff0U; chunk_dest = 0xfffffff8U;
        chunk_remaining = sizes[s]; chunk_flags = flags; probes = 0;
        expected_probes = sizes[s] && sizes[s] < 0x80000000U ? (sizes[s]+0x5fff)/0x6000 : 1;
        result = func_8004EBF0(chunk_source, chunk_dest, chunk_remaining, flags);
        assert(probes == expected_probes && !D_80088368[2]);
        assert(D_80088368[0] == chunk_source && D_80088368[1] == chunk_dest);
        assert(result == (flags & 0x20 ? 0x20 : 0x8000)); cases++;
    }
}
int main(void) {
    test_lists(); test_constructor(); test_dispatch(); test_submit(); test_chunks();
    printf("DMA queue/dispatch/chunks: %u synthetic cases passed\n", cases);
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--candidates', action='store_true')
    args = parser.parse_args()
    directory = 'src/nonmatching/state' if args.candidates else 'src/c_targets'
    names = ('8004E8E0', '8004E960', '8004E9E0', '8004EA88', '8004EAE0',
             '8004EB38', '8004ECF8', '8004EE74')
    includes = '\n'.join(f'#include "{directory}/func_{n}.c"' for n in names)
    with tempfile.TemporaryDirectory(prefix='dma-queue-') as tmp:
        source, binary = Path(tmp) / 'test.c', Path(tmp) / 'test'
        source.write_text(HARNESS.replace('@SOURCES@', includes).replace('@DIRECTORY@', directory))
        subprocess.run(['cc', '-std=gnu99', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-no-pie', '-Wno-int-to-pointer-cast', '-fno-strict-aliasing', '-fsanitize=undefined',
                        '-fno-sanitize-recover=all', '-I', str(ROOT), '-I', str(ROOT / 'include'),
                        str(source), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == '__main__':
    main()
