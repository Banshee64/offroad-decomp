#ifndef OFFROAD_SCHEDULER_MATCHING_H
#define OFFROAD_SCHEDULER_MATCHING_H

#include "offroad_types.h"

/* Only the superseded drafts in src/nonmatching use these (the matched
 * c_targets reproduce the return with -g line layout instead). Keep the ROM's
 * unscheduled return; host tests exercise only the C behavior. */
#ifdef OFFROAD_HOST_TEST
#define SCHEDULER_RESULT(type, name) type name
#define SCHEDULER_RETURN_BARRIER(value) ((void)0)
#define SCHEDULER_VOID_RETURN_BARRIER() ((void)0)
#define SCHEDULER_RETURN_TAIL()
#else
#define SCHEDULER_RESULT(type, name) register type name __asm__("$2")
#define SCHEDULER_RETURN_BARRIER(value) \
    __asm__ volatile(".set noreorder" : "=r"(value) : "0"(value))
#define SCHEDULER_VOID_RETURN_BARRIER() __asm__ volatile(".set noreorder")
#define SCHEDULER_RETURN_TAIL() __asm__(".set reorder\n\tnop")
#endif

#endif
