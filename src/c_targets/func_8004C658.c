#include "offroad_object_lifecycle.h"
void func_8004C658(OffroadListObject *object) {
    OffroadListObject *node, *previous, *selected;
    if (object->flags & D_8007F95C) {
        node = D_8007F848;
        /* Keep these loads outside the following jump delay slots. */
        __asm__ volatile("1:" : : "r"(node));
    }
    else node = D_8007F84C;
    if (!(object->flags & 0x5400)) {
        if (!(object->flags & 0x800)) {
            do {
                previous = node;
                node = node->next;
                if (!node) goto done;
            } while (node != object);
            if (object->flags & D_8007F970) func_80004278(object);
            if (object->flags & D_8007F96C) func_800284F0(object);
            if (object->flags & 0x300) func_8004CC7C(object);
            previous->next = object->next;
            object->next = D_8007F834;
            D_8007F834 = object;
        } else {
            func_8004C524(object, D_8007F868);
            selected = D_8007F86C;
            __asm__ volatile("1:" : : "r"(selected));
            func_8004C524(object, selected);
        }
    } else if (object->flags & 0x400) {
        selected = D_8007F864;
        __asm__ volatile("1:" : : "r"(selected));
        func_8004C524(object, selected);
    } else if (object->flags & 0x1000) {
        selected = D_8007F870;
        __asm__ volatile("1:" : : "r"(selected));
        func_8004C524(object, selected);
    }
    else func_8004C524(object, D_8007F878);
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
