#include "offroad_names.h"
#include "offroad_libaudio.h"

void alFilterNew(ALFilter *f, ALCmdHandler h, ALSetParam s, int t) {
    f->source = 0;
    f->handler = h;
    f->setParam = s;
    f->inp = 0;
    f->outp = 0;
    f->type = t;
}
