/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
#include "offroad_draw.h"

/* Identity: the image address of a sheet descriptor is its image word as
 * stored (callers pass the metadata word too, unread). The indexed span
 * ends with eight bytes of alignment. */
u32 AssetImageAddr(u32 address, u32 metadata)
{
    return address;
}
