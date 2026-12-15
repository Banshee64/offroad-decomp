#include "offroad_names.h"
#include "offroad_draw.h"
/* Identity: the palette address of a sheet descriptor is its palette word as
 * stored (AssetDescUnpack passes the metadata word too, unread). */
u32 AssetPaletteAddr(u32 address, u32 metadata) {
    return address;
}
