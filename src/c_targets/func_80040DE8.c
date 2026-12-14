/* kmc-flags: -g */
#include "offroad_types.h"

/* Sheet descriptor: (metadata, address) pairs for the palette and the image. */
typedef struct {
    u32 paletteMeta;
    u32 paletteAddr;
    u32 imageMeta;
    u32 imageAddr;
} AssetDescriptor;

extern u32 AssetPaletteAddr(u32 address, u32 metadata);
extern u32 AssetImageAddr(u32 address, u32 metadata);

/* Unpack a sheet descriptor: store the image address through image and
 * return the palette address. */
u32 AssetDescUnpack(AssetDescriptor *descriptor, u32 *image) {
    *image = AssetImageAddr(descriptor->imageAddr,
                               descriptor->imageMeta);
    return AssetPaletteAddr(descriptor->paletteAddr,
                         descriptor->paletteMeta);
}
