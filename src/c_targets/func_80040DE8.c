#include "offroad_scheduler_matching.h"

/* Four-word bundle trailer: two (metadata, address) pairs. */
typedef struct {
    u32 primaryMetadata;
    u32 primaryAddress;
    u32 secondaryMetadata;
    u32 secondaryAddress;
} AssetDescriptor;

extern u32 func_80040E3C(u32 address, u32 metadata);
extern u32 func_80040E4C(u32 address, u32 metadata);

u32 func_80040DE8(const AssetDescriptor *descriptor, u32 *secondary) {
    SCHEDULER_RESULT(u32, result);
#ifndef OFFROAD_HOST_TEST
    /* Preserve the original empty call delay slots and v0 result lifetime. */
    __asm__ volatile(".set noreorder" : : : "memory");
#endif
    result = func_80040E4C(descriptor->secondaryAddress,
                          descriptor->secondaryMetadata);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : "=r"(result) : "0"(result));
#endif
    *secondary = result;
    /* The output may alias a descriptor word; reload after the store. */
    __asm__ volatile("" : : : "memory");
    result = func_80040E3C(descriptor->primaryAddress,
                          descriptor->primaryMetadata);
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("nop" : "=r"(result) : "0"(result));
#endif
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
