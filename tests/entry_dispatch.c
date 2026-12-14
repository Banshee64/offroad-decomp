#include <assert.h>
#include <stdio.h>
#include <string.h>

/* The initializer has its own translation unit (tests/entry_dispatch_init.c):
   it views D_80096134 as a volatile u8[2] and D_8006D008 as volatile. */
void func_80010FB0(void);
#include DISPATCH_SOURCE

extern u8 D_80103338[4][10];
extern volatile u8 D_80096134[2];
extern u32 D_80097120[2]; /* gPadViewFlag */
u32 D_8006D008;
volatile u32 D_800903BC[4];
int D_80102210, D_8006DA10;

static PlayerTask items[4]; /* the camera-pick tasks' player word */
static int events[12], event_count, primary_count, mutation;
void func_8004CDD0(void) {}
void func_8004CF20(void) {}
void func_8004D030(void) {}
void func_80048188(void) {}

static int selected(u32 flags) {
    if (flags & 0x100000) return 1;
    if (flags & 0x200000) return 2;
    if (flags & 0x400000) return 3;
    return 0;
}

PlayerTask *func_80043CF0(OffroadSchedulerCallback entry, u32 mask) {
    int kind = entry == func_8004CDD0 ? 1 : entry == func_8004CF20 ? 2 :
               entry == func_8004D030 ? 3 : 0;
    assert(kind && mask == 2 && primary_count < 4 && event_count < 12);
    events[event_count++] = kind;
    if (primary_count == 0) {
        if (mutation == 1) D_8006DA10 = 1;
        if (mutation == 2) D_8006DA10 = 3;
        if (mutation == 3) D_800903BC[0] |= 0x20000;
        if (mutation == 4) D_800903BC[0] &= ~0x20000;
    }
    return &items[primary_count++];
}

OffroadSchedulerItem *func_80043E28(OffroadSchedulerCallback entry, u32 mask) {
    assert(entry == func_80048188 && mask == 2 && event_count < 12);
    events[event_count++] = 4;
    if (mutation == 5) D_8006DA10 = 0;
    return 0; /* The dispatcher does not dereference this result. */
}

static void reset(void) {
    memset(items, 0xA5, sizeof(items));
    memset(events, 0, sizeof(events));
    event_count = primary_count = mutation = 0;
}

int main(void) {
    static const u8 row[10] = {15, 13, 2, 0, 1, 6, 8, 5, 7, 4};
    int seed, i, mode, enabled, count, pattern, scenario, total = 0;
    for (seed = 0; seed < 256; seed++) {
        memset(D_80103338, seed, sizeof(D_80103338));
        D_80096134[0] = D_80096134[1] = seed;
        D_80097120[0] = D_80097120[1] = D_8006D008 = ~((u32)seed);
        func_80010FB0();
        for (i = 0; i < 4; i++) assert(memcmp(D_80103338[i], row, 10) == 0);
        assert(D_80096134[0] == 4 && D_80096134[1] == 4);
        assert(D_80097120[0] == 0x400000 && D_80097120[1] == 0x400000 && D_8006D008 == 0);
    }
    for (mode = 0; mode < 5; mode++)
        for (enabled = 0; enabled < 4; enabled++)
            for (count = -1; count <= 4; count++)
                for (pattern = 0; pattern < 16; pattern++) {
                    int expected[12], expected_count = 0, allocated = 0;
                    reset();
                    D_80102210 = mode; D_8006D008 = enabled; D_8006DA10 = count;
                    for (i = 0; i < 4; i++) {
                        int bits = (pattern + i * 3) & 15;
                        D_800903BC[i] = ((bits & 7) << 20) | ((bits & 8) ? 0x20000 : 0);
                    }
                    if (mode == 3 && (enabled & 1)) {
                        for (i = 0; i < count; i++) {
                            int kind = selected(D_800903BC[i]);
                            if (kind) expected[expected_count++] = kind;
                            if ((D_800903BC[i] & 0x20000) && count < 2)
                                expected[expected_count++] = 4;
                        }
                    }
                    func_800110B0();
                    assert(event_count == expected_count);
                    assert(memcmp(events, expected, expected_count * sizeof(int)) == 0);
                    if (mode == 3 && (enabled & 1))
                        for (i = 0; i < count; i++)
                            if (selected(D_800903BC[i])) assert(items[allocated++].player == i);
                    assert(primary_count == allocated);
                    total++;
                }
    for (scenario = 1; scenario <= 5; scenario++) {
        reset();
        mutation = scenario;
        D_80102210 = 3; D_8006D008 = 1;
        D_8006DA10 = mutation == 1 ? 3 : 1;
        for (i = 0; i < 4; i++) D_800903BC[i] = 0x100000;
        if (mutation == 1 || mutation == 2 || mutation == 4 || mutation == 5)
            D_800903BC[0] |= 0x20000;
        func_800110B0();
        assert(primary_count == (mutation == 2 ? 3 : 1));
        assert(event_count == (mutation == 2 ? 3 : mutation == 4 ? 1 : 2));
        assert(events[0] == 1 && items[0].player == 0);
        if (mutation != 2 && mutation != 4) assert(events[1] == 4);
        if (mutation == 2) {
            assert(events[1] == 1 && events[2] == 1);
            assert(items[1].player == 1 && items[2].player == 2);
        }
    }
    puts("PASS: 256 initializer seeds and 5 callback-mutation cases");
    printf("PASS: %d dispatcher cases, priority, gates and scheduler arguments\n", total);
    return 0;
}
