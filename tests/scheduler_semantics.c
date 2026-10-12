#include "offroad_types.h"
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

OffroadSchedulerItem *activeSchedulerItemHead;
OffroadSchedulerItem *currentSchedulerItem;
OffroadSchedulerItem *freeSchedulerItemHead;
OffroadSchedulerContext rootSchedulerContext;
void *D_80094B58;
u32 D_800D4270[16];
u32 D_8012C25C;
OffroadSchedulerItem schedulerItemPool[135];
int D_800FDC60;

extern void func_80043C50(void);
extern OffroadSchedulerItem *func_80043D68(OffroadSchedulerCallback, u32);
extern void func_80043DBC(void);
extern OffroadSchedulerItem *func_80043E28(OffroadSchedulerCallback, u32);
extern OffroadSchedulerItem *func_80043E6C(OffroadSchedulerCallback, u32);
extern void func_80043EBC(void *, int);
extern void func_80043ED0(OffroadSchedulerItem *, OffroadSchedulerCallback);
extern void func_80043EEC(OffroadSchedulerItem *, OffroadSchedulerCallback);
extern OffroadSchedulerItem *func_8004424C(void *);

extern OffroadSchedulerItem *func_80043CF0(OffroadSchedulerCallback, u32);
extern void func_80043FBC(int, int);
extern void func_80043FF0(void);
extern void func_8004407C(OffroadSchedulerItem *);
extern void func_800440E8(u32, u32);
extern OffroadSchedulerItem *func_80044158(u32, u32);
extern OffroadSchedulerItem *func_800441A8(u32, u32, OffroadSchedulerPredicate);
extern OffroadSchedulerItem *func_80044278(OffroadSchedulerCallback, OffroadSchedulerPredicate);
#ifdef TEST_SCHEDULER_TICK
extern void func_80043EFC(void);
#endif

static OffroadSchedulerItem items[6];
static int answers[6], calls, switches, tick_mode, mutate_current;
static OffroadSchedulerItem *visited[6];
static OffroadSchedulerContext *switch_to, *switch_from;
static jmp_buf restore_root;
static int root_saves, trampoline_calls, trampoline_mode;
static jmp_buf stop_trampoline;

static void callback_a(void) {}
static void callback_b(void) {}

static void reset(int count) {
    int i;
    memset(items, 0, sizeof(items));
    memset(answers, 0, sizeof(answers));
    calls = switches = tick_mode = mutate_current = 0;
    root_saves = trampoline_calls = trampoline_mode = 0;
    for (i = 0; i < count - 1; i++) items[i].next = &items[i + 1];
    activeSchedulerItemHead = count ? &items[0] : 0;
    freeSchedulerItemHead = currentSchedulerItem = 0;
}

static int predicate(OffroadSchedulerItem *item) {
    assert(calls < 6);
    visited[calls++] = item;
    if (mutate_current) currentSchedulerItem = &items[3];
    return answers[item - items];
}

void func_8004D444(OffroadSchedulerContext *context) {
    assert(context == &rootSchedulerContext);
    longjmp(restore_root, 1);
}

void func_800698A0(void *memory, int size, int value) {
    assert(memory == schedulerItemPool && size == sizeof(schedulerItemPool) && value == 0);
    memset(memory, value, size);
}

void func_8004D3F4(OffroadSchedulerContext *context) {
    assert(context == &rootSchedulerContext);
    assert(currentSchedulerItem == (OffroadSchedulerItem *)&activeSchedulerItemHead);
    assert(D_800FDC60 == 0);
    root_saves++;
}

/* Test context-switch arguments and side effects, not MIPS register restoration. */
void func_8004D4B8(OffroadSchedulerContext *to, OffroadSchedulerContext *from) {
    int i;
    switch_to = to;
    switch_from = from;
    switches++;
    if (trampoline_mode == 1) longjmp(stop_trampoline, 1);
    if (tick_mode) {
        assert(to == &currentSchedulerItem->context);
        assert(from == &rootSchedulerContext);
        assert(currentSchedulerItem->delay == 0);
        assert(D_8012C25C == 0);
        for (i = 0; i < 16; i++) {
            assert(D_800D4270[i] == 0);
            D_800D4270[i] = 99;
        }
        D_8012C25C = 99;
        if (tick_mode == 2 && currentSchedulerItem == &items[0]) {
            activeSchedulerItemHead = items[0].next;
            currentSchedulerItem = (OffroadSchedulerItem *)&activeSchedulerItemHead;
        }
    }
}

static void test_allocate(void) {
    OffroadSchedulerItem *item;
    reset(2);
    freeSchedulerItemHead = &items[2];
    items[2].next = &items[3];
    items[2].callback = callback_b;
    D_80094B58 = &items[5];
    item = func_80043CF0(callback_a, 0x1234);
    assert(item == &items[2] && activeSchedulerItemHead == item);
    assert(freeSchedulerItemHead == &items[3] && item->next == &items[0]);
    assert(item->entry == callback_a && item->classMask == 0x1234 && item->delay == 0);
    assert(item->callback == callback_b);
    assert(item->context.sp == item + 1 && item->context.fp == item + 1);
    assert(item->context.ra == (void *)callback_a && item->context.gp == D_80094B58);
    freeSchedulerItemHead = 0;
    assert(func_80043CF0(callback_b, 0) == 0 && activeSchedulerItemHead == item);
    reset(0);
    freeSchedulerItemHead = &items[0];
    assert(func_80043CF0(callback_b, 7) == &items[0]);
    assert(items[0].next == 0 && freeSchedulerItemHead == 0);
}

static void test_initialize(void) {
    int i;
    OffroadSchedulerItem expected;
    reset(0);
    memset(schedulerItemPool, 0x5A, sizeof(schedulerItemPool));
    D_800FDC60 = 55;
    func_80043C50();
    assert(root_saves == 1 && activeSchedulerItemHead == 0);
    assert(freeSchedulerItemHead == schedulerItemPool);
    for (i = 0; i < 135; i++) {
        memset(&expected, 0, sizeof(expected));
        if (i < 134) expected.next = &schedulerItemPool[i + 1];
        assert(memcmp(&schedulerItemPool[i], &expected, sizeof(expected)) == 0);
    }
}

static void test_callback_creation(void) {
    OffroadSchedulerItem *item;
    reset(2);
    freeSchedulerItemHead = &items[3];
    item = func_80043E28(callback_a, 0x31);
    assert(item == &items[3] && activeSchedulerItemHead == item);
    assert(item->callback == callback_a && item->entry == callback_a);
    assert(item->context.ra == (void *)func_80043DBC && item->classMask == 0x31);
    assert(func_80043E28(callback_b, 9) == 0);

    reset(3);
    freeSchedulerItemHead = &items[3];
    currentSchedulerItem = &items[0];
    assert(func_80043E6C(callback_b, 7) == &items[3]);
    assert(activeSchedulerItemHead == &items[0]);
    assert(items[0].next == &items[3] && items[3].next == &items[1]);
    assert(items[1].next == &items[2] && items[2].next == 0);
    assert(func_80043E6C(callback_a, 1) == 0);

    /* Deliberately preserve and test the other wrapper's different node store. */
    reset(3);
    freeSchedulerItemHead = &items[3];
    currentSchedulerItem = &items[0];
    assert(func_80043D68(callback_b, 7) == &items[3]);
    assert(activeSchedulerItemHead == &items[3] && items[3].next == &items[1]);
    assert(items[0].next == &items[3]);
    assert(func_80043D68(callback_a, 1) == 0);
    reset(2);
    currentSchedulerItem = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    freeSchedulerItemHead = &items[3];
    assert(func_80043D68(callback_a, 1) == &items[3]);
    assert(activeSchedulerItemHead == &items[3] && items[3].next == &items[3]);
    reset(0);
}

static void trampoline_callback(void) {
    trampoline_calls++;
    if (trampoline_mode == 0 && trampoline_calls == 3) longjmp(stop_trampoline, 1);
    currentSchedulerItem->delay = trampoline_mode == 1 ? 4 : trampoline_mode == 2 ? -1 : 0;
}

static void test_trampoline(void) {
    reset(1);
    currentSchedulerItem = &items[0];
    items[0].callback = trampoline_callback;
    if (setjmp(stop_trampoline) == 0) func_80043DBC();
    assert(trampoline_calls == 3 && switches == 0);
    trampoline_calls = 0;
    trampoline_mode = 1;
    if (setjmp(stop_trampoline) == 0) func_80043DBC();
    assert(trampoline_calls == 1 && switches == 1 && items[0].delay == 4);
    assert(switch_to == &rootSchedulerContext && switch_from == &items[0].context);
    trampoline_calls = 0;
    trampoline_mode = 2;
    if (setjmp(restore_root) == 0) func_80043DBC();
    assert(trampoline_calls == 1 && activeSchedulerItemHead == 0);
    assert(freeSchedulerItemHead == &items[0]);
}

static void test_search(void) {
    int i;
    reset(0);
    assert(func_80044158(0, 0) == 0);
    assert(func_800441A8(0, 0, predicate) == 0);
    assert(func_80044278(callback_a, predicate) == 0 && calls == 0);
    assert(func_8004424C((void *)callback_a) == 0);
    reset(4);
    for (i = 0; i < 4; i++) {
        items[i].classMask = (i << 4) | 1;
        items[i].entry = callback_a;
    }
    items[2].classMask = 2;
    items[2].entry = callback_b;
    currentSchedulerItem = &items[0];
    assert(func_8004424C((void *)callback_a) == &items[0]);
    assert(func_8004424C((void *)callback_b) == &items[2]);
    assert(func_80044158(0xF1, 15) == &items[1]);
    answers[1] = 2;
    answers[3] = 1;
    assert(func_800441A8(0xF1, 15, predicate) == &items[3]);
    assert(calls == 2 && visited[0] == &items[1] && visited[1] == &items[3]);
    calls = 0;
    answers[0] = 1;
    assert(func_80044278(callback_a, predicate) == &items[0]);
    assert(calls == 1);
    calls = 0;
    answers[0] = answers[1] = answers[3] = 2;
    assert(func_80044278(callback_a, predicate) == 0 && calls == 3);
    assert(func_80044158(0, 0) == &items[1]);
    calls = 0;
    answers[3] = 1;
    mutate_current = 1;
    assert(func_800441A8(1, 15, predicate) == 0 && calls == 1);
}

static void test_reconfigure(void) {
    reset(2);
    currentSchedulerItem = &items[0];
    func_80043EBC((void *)callback_a, 7);
    assert(items[0].callback == callback_a && items[0].delay == 7);
    items[1].entry = callback_b;
    items[1].context.gp = &items[5];
    func_80043ED0(&items[1], callback_a);
    assert(items[1].context.ra == (void *)callback_a && items[1].delay == 1);
    assert(items[1].context.sp == &items[2] && items[1].context.fp == &items[2]);
    assert(items[1].entry == callback_b && items[1].context.gp == &items[5]);
    func_80043EEC(&items[1], callback_b);
    assert(items[1].callback == callback_b && items[1].delay == 1);
    assert(items[1].context.ra == (void *)callback_a);
}

static void test_remove(void) {
    reset(3);
    currentSchedulerItem = &items[1];
    freeSchedulerItemHead = &items[4];
    func_8004407C(0);
    func_8004407C(&items[1]);
    func_8004407C(&items[5]);
    assert(activeSchedulerItemHead == &items[0] && items[0].next == &items[1]);
    func_8004407C(&items[0]);
    assert(activeSchedulerItemHead == &items[1] && freeSchedulerItemHead == &items[0]);
    assert(items[0].next == &items[4]);
    func_8004407C(&items[2]);
    assert(items[1].next == 0 && freeSchedulerItemHead == &items[2]);
    assert(items[2].next == &items[0]);

    reset(5);
    items[0].classMask = items[1].classMask = items[2].classMask = items[4].classMask = 1;
    items[3].classMask = 2;
    currentSchedulerItem = &items[2];
    freeSchedulerItemHead = &items[5];
    func_800440E8(0xF1, 15);
    assert(activeSchedulerItemHead == &items[2] && items[2].next == &items[3]);
    assert(items[3].next == 0 && freeSchedulerItemHead == &items[4]);
    assert(items[4].next == &items[1] && items[1].next == &items[0]);
    assert(items[0].next == &items[5]);
    func_800440E8(0xFFFFFFFF, 0);
    assert(activeSchedulerItemHead == &items[2] && items[2].next == 0);
    assert(freeSchedulerItemHead == &items[3]);
    reset(0);
    func_800440E8(1, 1);
    assert(freeSchedulerItemHead == 0);
}

static void test_context_operations(void) {
    reset(3);
    currentSchedulerItem = &items[1];
    func_80043FBC(123, -7);
    assert(items[1].delay == -7 && switches == 1);
    assert(switch_to == &rootSchedulerContext && switch_from == &items[1].context);
    freeSchedulerItemHead = &items[3];
    if (setjmp(restore_root) == 0) {
        func_80043FF0();
        assert(!"destroy-current did not restore root context");
    }
    assert(currentSchedulerItem == &items[0]);
    assert(items[0].next == &items[2] && freeSchedulerItemHead == &items[1]);
    assert(items[1].next == &items[3]);
    currentSchedulerItem = &items[0];
    if (setjmp(restore_root) == 0) {
        func_80043FF0();
        assert(!"destroy-head did not restore root context");
    }
    assert(currentSchedulerItem == (OffroadSchedulerItem *)&activeSchedulerItemHead);
    assert(activeSchedulerItemHead == &items[2]);
    currentSchedulerItem = &items[5];
    func_80043FF0();
    assert(currentSchedulerItem == &items[5]);
}

#ifdef TEST_SCHEDULER_TICK
static void test_tick(void) {
    int i;
    reset(4);
    tick_mode = 1;
    items[0].delay = -3;
    items[1].delay = 0;
    items[2].delay = 1;
    items[3].delay = 2;
    for (i = 0; i < 16; i++) D_800D4270[i] = 99;
    D_8012C25C = 99;
    func_80043EFC();
    assert(switches == 3 && currentSchedulerItem == 0 && items[3].delay == 1);
    reset(3);
    tick_mode = 2;
    func_80043EFC();
    assert(switches == 3 && activeSchedulerItemHead == &items[1]);
    assert(currentSchedulerItem == 0);
    reset(0);
    func_80043EFC();
    assert(currentSchedulerItem == 0 && switches == 0);
}
#endif

int main(void) {
    test_initialize();
    test_allocate();
    test_callback_creation();
    test_trampoline();
    test_search();
    test_reconfigure();
    test_remove();
    test_context_operations();
#ifdef TEST_SCHEDULER_TICK
    test_tick();
#endif
    puts("PASS: scheduler initialization, creation, trampoline, searches, removals, tick, context contracts");
    return 0;
}
