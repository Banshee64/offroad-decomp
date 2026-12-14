#include "offroad_names.h"
/* Identity: the palette address of a sheet descriptor is its palette word as
 * stored (AssetDescUnpack passes the metadata word too, unread). */
void *AssetPaletteAddr(void *address) {
    return address;
}
