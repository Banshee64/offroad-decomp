/* libaudio: alInit, alClose, alLink, alUnlink. One retail object (sl.o in the SDK archive). */
/* module: 0x8005C2D0 0x8005C380 */
#include "offroad_names.h"
#include "offroad_audio.h"
#include "offroad_libaudio.h"

/* alInit: publish the first synthesizer before running its constructor. */
void alInit(void *globals, void *config)
{
    if (alGlobals == 0) {
        alGlobals = globals;
        alSynNew(globals, config);
    }
}

/* alClose: delete the supplied synthesizer while the global remains visible. */
void alClose(void *globals)
{
    if (alGlobals != 0) {
        alSynDelete(globals);
        alGlobals = 0;
    }
}

/* alLink: insert node after target. */
void alLink(ALLink *node, ALLink *target) {
    node->next = target->next;
    node->prev = target;
    if (target->next != 0) target->next->prev = node;
    target->next = node;
}

/* alUnlink: take node out of its list. */
void alUnlink(ALLink *node) {
    if (node->next != 0) node->next->prev = node->prev;
    if (node->prev != 0) node->prev->next = node->next;
}
