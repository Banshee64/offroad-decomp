/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_racer.h"
extern float FloatRecipSafe(float);

/* For the four RacerWheel records (0x68 bytes, read as words): add flags
   bit 0 to missCount, and recompute groundHeight at the wheel from the kept
   plane: groundPoint.y + (normal.x * (groundPoint.x - worldPos.x)
   + normal.z * (groundPoint.z - worldPos.z)) / normal.y. */
void WheelReprojectPlane(s32 *wheel)
{
    s32 i;

    for (i = 0; i < 4; i++, wheel += 26) {
        float *fields = (float *)wheel;
        float scale;
        float termSum;
        float termX;
        s32 bit = wheel[0];

        bit &= 1;
        if (bit) {
            bit = 1;
        }
        wheel[25] += bit;
        scale = FloatRecipSafe(fields[11]);
        termX = fields[13] - fields[7];
        termX *= fields[10];
        termSum = fields[15];
        termSum -= fields[9];
        termSum *= fields[12];
        termSum += termX;
        fields[16] = termSum * scale + fields[14];
    }
}
