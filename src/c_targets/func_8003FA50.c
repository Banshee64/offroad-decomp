/* kmc-flags: -g */
#include "offroad_track.h"
#include "offroad_collision.h"

/* Set the collision outputs and run CollItemHeightYaw on the track item with
 * its flags word. x and z pass through as raw float bits. */
float CollItemHeightYawEntry(float x, float z, TrackItem *item, float *normalOut, float *pointOut)
{
    s32 flags = item->flags;

    gCollNormalOut = normalOut;
    gCollPointOut = pointOut;
    return CollItemHeightYaw(x, z, item, normalOut, pointOut, flags);
}
