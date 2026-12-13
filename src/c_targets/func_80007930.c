/* kmc-flags: -g */
#include "offroad_race.h"
extern s32 gClockRunning;
extern float gClockFracStep;
extern float gClockFraction;
extern RaceTime gRaceTime;
extern s32 gCountdownActive;
extern s32 gRaceTimeLeft;

/* Advance the clock by one or two hundredths (fractional carry in
   gClockFraction), rolling over into seconds and minutes. */
void ClockTick(void)
{
    if (gClockRunning != 0) {
        float fraction = gClockFracStep + gClockFraction;
        s32 step = 1;
        s32 *hundredths;
        s32 *seconds;
        u32 total;
        u32 count;

        if (fraction >= 1.0f) {
            step = 2;
            fraction -= 1.0f;
        }
        gClockFraction = fraction;
        hundredths = &gRaceTime.hundredths;
        total = *hundredths;
        total += step;
        if (total < 100) {
            *hundredths = total;
            return;
        }
        if (gCountdownActive != 0 && gRaceTimeLeft != 0) {
            gRaceTimeLeft--;
        }
        seconds = &gRaceTime.seconds;
        count = *seconds;
        count++;
        if (count >= 60) {
            count = 0;
            gRaceTime.minutes++;
        }
        *seconds = count;
        total -= 100;
        gRaceTime.hundredths = total;
    }
}
