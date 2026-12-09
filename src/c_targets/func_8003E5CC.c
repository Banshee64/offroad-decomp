/* kmc-flags: -g */
#include "offroad_types.h"
extern float gCollProbeZ, D_800D5414, D_801001B4, gCollProbeX;
extern float AngleSinCosLerp(s32, float *);
extern void CollShapeHeightLocal(float, float, s32, s32, u32 *, s32);

/* Look up obj[+0x20] with AngleSinCosLerp (returns one value, stores a companion in
 * D_800D5414), combine both with the offsets (gCollProbeX - obj[+0x14],
 * gCollProbeZ - obj[+0x1C]) in a rotation-like 2x2 form, and pass the pair on. */
void CollShapeHeightRot(s32 a0, s32 a1, s32 a2, s32 arg3, u32 *object)
{
    s32 parameter = object[0x20 / 4];
    s32 word4 = object[0x04 / 4];
    float primary = AngleSinCosLerp(parameter, &D_800D5414);
    float dz = gCollProbeZ - ((float *)object)[0x1C / 4];
    float dx = gCollProbeX - ((float *)object)[0x14 / 4];
    D_801001B4 = primary;
    CollShapeHeightLocal(primary * dz - dx * D_800D5414,
                  0.0f - (dz * D_800D5414 + primary * dx),
                  parameter, arg3, object, word4);
}
