/* Race clock and countdown (0x80007880-0x80007A20).
 * One retail object: a pad word follows it. */
/* module: 0x80007880 0x80007A20 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_race.h"
#include "offroad_scheduler_matching.h"

extern s32 gClockRunning;
extern s32 gCountdownActive;
extern void ClockClear(void);
extern float gClockFracStep;

/* Set the flag that ClockClear clears. No callers or pointers found. */
void ClockStart(void)
{
    gClockRunning = 1;
}

/* Stop the race clock. */
void ClockStop(void) {
    gClockRunning = 0;
}

/* Store timeLeft in gRaceTimeLeft, zero gCountdownActive, then clear the shared state words. */
void ClockResetTime(s32 timeLeft)
{
    gRaceTimeLeft = timeLeft;
    gCountdownActive = 0;
    ClockClear();
}

/* Clear five state words. */
void ClockClear(void)
{
    gRaceTime.minutes = 0;
    gRaceTime.seconds = 0;
    gRaceTime.hundredths = 0;
    gClockRunning = 0;
    gClockFraction = 0;
}

/* Stop the start countdown. */
void ClockStopCountdown(void) {
    gCountdownActive = 0;
}

/* Start the countdown and the race clock. */
void ClockStartCountdown(void) {
    gCountdownActive = 1;
    gClockRunning = 1;
}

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
