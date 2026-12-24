/* libaudio: alFilterNew. One retail object (filter.o in the SDK archive). */
/* module: 0x80064F50 0x80064F70 */
#include "offroad_names.h"
#include "offroad_libaudio.h"

/*
 * alFilterNew: initialises a filter header (no source, no buffers) with its pull
 * handler h, parameter handler s and type t.
 */
void alFilterNew(ALFilter *f, ALCmdHandler h, ALSetParam s, int t) {
    f->source = 0;
    f->handler = h;
    f->setParam = s;
    f->inp = 0;
    f->outp = 0;
    f->type = t;
}
