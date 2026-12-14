/* kmc-flags: -g */
#include "offroad_track.h"
extern s32 gCollNormalOut;
extern s32 gCollPointOut;
extern void CollItemHeightYaw(s32, s32, TrackItem *, s32, s32, s32);

/* Set the collision outputs and run CollItemHeightYaw on the track item with
 * its flags word. x and z pass through as raw float bits. */
void CollItemHeightYawEntry(s32 x, s32 z, TrackItem *item, s32 normalOut, s32 pointOut)
{
    s32 flags = item->flags;

    gCollNormalOut = normalOut;
    gCollPointOut = pointOut;
    CollItemHeightYaw(x, z, item, normalOut, pointOut, flags);
}
