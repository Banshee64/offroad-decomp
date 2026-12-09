/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gClockRunning;
extern float gClockFracStep;
extern float gClockFraction;
extern u32 D_80096300; /* hundredths */
extern u32 D_800962FC; /* seconds */
extern u32 gRaceTime; /* minutes */
extern s32 gCountdownActive;
extern s32 gRaceTimeLeft;

/* Advance the clock by one or two hundredths (fractional carry in
   gClockFraction), rolling over into seconds and minutes. */
void ClockTick(void)
{
    if (gClockRunning != 0) {
        float fraction = gClockFracStep + gClockFraction;
        s32 step = 1;
        u32 *hundredths;
        u32 *seconds;
        u32 total;
        u32 count;

        if (fraction >= 1.0f) {
            step = 2;
            fraction -= 1.0f;
        }
        gClockFraction = fraction;
        hundredths = &D_80096300;
        total = *hundredths;
        total += step;
        if (total < 100) {
            *hundredths = total;
            return;
        }
        if (gCountdownActive != 0 && gRaceTimeLeft != 0) {
            gRaceTimeLeft--;
        }
        seconds = &D_800962FC;
        count = *seconds;
        count++;
        if (count >= 60) {
            count = 0;
            gRaceTime++;
        }
        *seconds = count;
        total -= 100;
        D_80096300 = total;
    }
}
