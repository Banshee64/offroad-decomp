/* kmc-flags: -g */
#include "offroad_types.h"

/* Four-word bundle trailer: two (metadata, address) pairs. */
typedef struct {
    u32 primaryMetadata;
    u32 primaryAddress;
    u32 secondaryMetadata;
    u32 secondaryAddress;
} AssetDescriptor;

extern u32 func_80040E3C(u32 address, u32 metadata);
extern u32 func_80040E4C(u32 address, u32 metadata);

u32 AssetDescUnpack(AssetDescriptor *descriptor, u32 *secondary) {
    *secondary = func_80040E4C(descriptor->secondaryAddress,
                               descriptor->secondaryMetadata);
    return func_80040E3C(descriptor->primaryAddress,
                         descriptor->primaryMetadata);
}
