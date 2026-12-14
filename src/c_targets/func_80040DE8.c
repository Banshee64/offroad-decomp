/* kmc-flags: -g */
#include "offroad_draw.h"

extern u32 AssetPaletteAddr(u32 address, u32 metadata);
extern u32 AssetImageAddr(u32 address, u32 metadata);

/* Unpack a sheet descriptor: store the image address through image and
 * return the palette address. */
u32 AssetDescUnpack(SheetDesc *descriptor, u32 *image) {
    *image = AssetImageAddr(descriptor->imageAddr,
                               descriptor->imageMeta);
    return AssetPaletteAddr(descriptor->paletteAddr,
                         descriptor->paletteMeta);
}
