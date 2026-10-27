#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "offroad_object_lifecycle.h"

OffroadListObject *func_8004C468(OffroadListObject *);
void func_8004C4AC(OffroadListObject *);
void func_8004C658(OffroadListObject *);
void func_8004C7BC(OffroadListObject *);
OffroadListObject *D_8007F834, *D_8007F838, *D_8007F848, *D_8007F84C;
OffroadListObject *D_8007F864, *D_8007F868, *D_8007F86C;
OffroadListObject *D_8007F870, *D_8007F874, *D_8007F878;
u32 D_8007F95C, D_8007F96C, D_8007F970;
int *D_80082784, D_800D52D0;
static OffroadListObject heads[8], object, before, after, oldFree, oldSpecial;
static int counts[256], calls[3], order, mutate;

void func_80004278(OffroadListObject *o) {
    assert(o == &object); calls[0]++; order = order * 10 + 1;
    if (mutate) o->flags &= ~D_8007F96C;
}
void func_800284F0(OffroadListObject *o) {
    assert(o == &object); calls[1]++; order = order * 10 + 2;
}
void func_8004CC7C(OffroadListObject *o) {
    assert(o == &object); calls[2]++; order = order * 10 + 3;
}
static void reset(void) {
    int i;
    memset(heads, 0, sizeof(heads)); memset(&object, 0, sizeof(object));
    memset(&before, 0, sizeof(before)); memset(&after, 0, sizeof(after));
    memset(calls, 0, sizeof(calls)); order = mutate = 0;
    for (i = 0; i < 256; i++) counts[i] = 10;
    D_80082784 = counts; D_800D52D0 = 20;
    D_8007F834 = &oldFree; D_8007F838 = &oldSpecial;
    D_8007F848 = &heads[0]; D_8007F84C = &heads[1];
    D_8007F864 = &heads[2]; D_8007F868 = &heads[3]; D_8007F86C = &heads[4];
    D_8007F870 = &heads[5]; D_8007F874 = &heads[6]; D_8007F878 = &heads[7];
    /* Distinct fixture masks: the routines load these globals, not constants. */
    D_8007F95C = 1; D_8007F970 = 0x10000; D_8007F96C = 0x20000;
}
static void secondary(OffroadListObject *head) {
    head->nextSecondary = &before; before.nextSecondary = &object;
    object.nextSecondary = &after;
}
int main(void) {
    unsigned mask;
    int i;
    reset(); secondary(D_8007F86C); D_8007F868->nextSecondary = &oldSpecial;
    func_8004C468(&object);
    assert(before.nextSecondary == &after && D_8007F868->nextSecondary == &object);
    assert(object.nextSecondary == &oldSpecial && D_8007F834 == &oldFree);
    func_8004C468(&object); assert(D_8007F868->nextSecondary == &object);
    reset(); func_8004C468(&object); assert(!D_8007F868->nextSecondary);

    for (mask = 0; mask < 4; mask++) {
        reset(); object.flags = ((mask & 1) ? D_8007F970 : 0) |
                                ((mask & 2) ? D_8007F96C : 0);
        func_8004C4AC(&object);
        assert(calls[0] == !!(mask & 1) && calls[1] == !!(mask & 2));
        assert(object.next == &oldFree && D_8007F834 == &object);
    }
    reset(); object.flags = D_8007F970 | D_8007F96C; mutate = 1;
    func_8004C4AC(&object); assert(order == 1);

    /* All combinations of counter, special-pool and ordinary-counter flags. */
    for (mask = 0; mask < 8; mask++) {
        reset(); secondary(&heads[0]); object.counterIndex = 255;
        object.flags = 1 | D_8007F970 | D_8007F96C |
            ((mask & 1) ? 0x1000 : 0) | ((mask & 2) ? 0x2000 : 0) |
            ((mask & 4) ? 0x400 : 0);
        func_8004C524(&object, &heads[0]);
        assert(before.nextSecondary == &after && object.nextSecondary == &after);
        assert(counts[255] == 10 - !!(mask & 1) && counts[254] == 10);
        if (mask & 2) {
            assert(D_8007F838 == &object && object.next == &oldSpecial);
            assert(D_8007F834 == &oldFree && (object.flags & 1) && order == 0);
            assert(D_800D52D0 == 20);
        } else {
            assert(D_8007F834 == &object && object.next == &oldFree);
            assert(!(object.flags & 1) && order == 12);
            assert(D_800D52D0 == 20 - !!(mask & 4));
        }
        func_8004C524(&object, &heads[0]);
        assert(counts[255] == 10 - !!(mask & 1));
    }
    reset(); object.flags = 0x1400; func_8004C524(&object, &heads[0]);
    assert(D_800D52D0 == 20 && counts[0] == 10 && D_8007F834 == &oldFree);
    reset(); secondary(&heads[0]); object.flags = 1 | D_8007F970 | D_8007F96C;
    mutate = 1; func_8004C524(&object, &heads[0]);
    assert(order == 1 && !(object.flags & 1) && before.nextSecondary == &after);

    for (i = 0; i < 2; i++) {
        reset(); object.flags = i | 0x300 | D_8007F970 | D_8007F96C;
        heads[i ? 0 : 1].next = &before; before.next = &object; object.next = &after;
        func_8004C658(&object);
        assert(before.next == &after && object.next == &oldFree && order == 123);
        assert(D_8007F834 == &object && (object.flags & 1) == (u32)i);
    }
    reset(); func_8004C658(&object); assert(D_8007F834 == &oldFree && !order);

    /* Flag precedence is 0x400, then 0x1000, then 0x4000; 0x800 is separate. */
    for (mask = 1; mask < 16; mask++) {
        int selected;
        reset(); object.flags = ((mask & 1) ? 0x400 : 0) |
            ((mask & 2) ? 0x1000 : 0) | ((mask & 4) ? 0x4000 : 0) |
            ((mask & 8) ? 0x800 : 0);
        selected = (mask & 1) ? 2 : (mask & 2) ? 5 : (mask & 4) ? 7 : 3;
        secondary(&heads[selected]); func_8004C658(&object);
        assert(before.nextSecondary == &after && D_8007F834 == &object);
    }
    reset(); object.flags = 0x800; secondary(D_8007F86C); func_8004C658(&object);
    assert(before.nextSecondary == &after && D_8007F834 == &object);
    reset(); secondary(D_8007F874); func_8004C7BC(&object);
    assert(before.nextSecondary == &after && D_8007F834 == &object);
    reset(); D_8007F95C = 0x80000000; D_8007F970 = 0x04000000; D_8007F96C = 0x08000000;
    object.flags = 0x8C000300; D_8007F848->next = &object; object.next = &after;
    func_8004C658(&object);
    assert(D_8007F848->next == &after && object.next == &oldFree && order == 123);
    assert(object.flags == 0x8C000300);
    puts("PASS: five object lifecycle functions, routing, counters, callbacks and list invariants");
    return 0;
}
