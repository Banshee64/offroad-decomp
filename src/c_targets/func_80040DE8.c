/* kmc-flags: -g */
#include "offroad_draw.h"


/* Unpack a sheet descriptor: store the image address through image and
 * return the palette address. */
u32 AssetDescUnpack(SheetDesc *descriptor, u32 *image) {
    *image = AssetImageAddr(descriptor->imageAddr,
                               descriptor->imageMeta);
    return AssetPaletteAddr(descriptor->paletteAddr,
                         descriptor->paletteMeta);
}
