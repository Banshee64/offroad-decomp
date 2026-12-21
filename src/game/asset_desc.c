/* Asset descriptors and palette/image addresses (0x80040DC0-0x80040E60).
 * One retail object: a pad word follows it. */
/* module: 0x80040DC0 0x80040E60 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_race.h"
#include "offroad_draw.h"
#include "offroad_names.h"


/* Unnamed pair words: this copies D4/DC into D0/D8; GameStateInit clears
   D4/DC, calls this through RaceResetState, and copies D0/D8 back into
   D4/DC. Nothing else reads them. */

void AssetSelectionSave(void) {
    u32 primary = gAssetSelection0;
    u32 secondary = gAssetSelection1;
    gAssetSelectionSaved0 = primary;
    gAssetSelectionSaved1 = secondary;
}

/* Unpack a sheet descriptor: store the image address through image and
 * return the palette address. */
u32 AssetDescUnpack(SheetDesc *descriptor, u32 *image) {
    *image = AssetImageAddr(descriptor->imageAddr,
                               descriptor->imageMeta);
    return AssetPaletteAddr(descriptor->paletteAddr,
                         descriptor->paletteMeta);
}

/* Identity: the palette address of a sheet descriptor is its palette word as
 * stored (AssetDescUnpack passes the metadata word too, unread). */
u32 AssetPaletteAddr(u32 address, u32 metadata) {
    return address;
}

/* Identity: TextFontAdd's palette address helper; returns the descriptor
 * word unchanged. */
u32 TextFontPaletteAddr(u32 address) {
    return address;
}

/* Identity: the image address of a sheet descriptor is its image word as
 * stored (callers pass the metadata word too, unread). The indexed span
 * ends with eight bytes of alignment. */
u32 AssetImageAddr(u32 address, u32 metadata)
{
    return address;
}
