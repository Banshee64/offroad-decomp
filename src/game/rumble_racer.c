/* Racer rumble pulses (0x800469E0-0x80046C60).
 * One retail object: a pad word follows it. */
/* module: 0x800469E0 0x80046C60 */
/* kmc-flags: -g */
#include "offroad_racer.h"
#include "offroad_race.h"
#include "offroad_os.h"
#include "offroad_scene.h"


/* Find the first active player slot referring to this racer record. */
s32 RacerFindPlayer(Racer *racer)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++) {
        if (racer == &gRacers[gPlayerRacers[i]]) return i;
    }
    return -1;
}

/* If racer is a player's, rumble that pad: RumbleStart priority value, duration value / 3. */
void RumbleRacerNitro(Racer *racer, s32 value)
{
    s32 port = RacerFindPlayer(racer);
    if (port != -1) {
        RumbleStart(port, (s16)value, (s16)(value / 3), 2, 1, 1, 1, 1, 1);
    }
}

/* Start a rumble pulse on the racer's controller (if it has one) once
   its airTime reaches 16, stronger the higher it is (capped at 150). */
void RacerRumblePulse(Racer *racer)
{
    s32 port = RacerFindPlayer(racer);
    s32 n;

    if (port != -1 && racer->airTime >= 16) {
        n = racer->airTime - 15;
        n = (n > 150) ? 150 : n;
        n /= 8;
        RumbleStart(port, 60, n + 2, 3, 1, 1, 1, 4, 4);
    }
}

/* If racer is a player's, give that pad a short fixed rumble (priority 10, duration 6). */
void RumbleRacerShort(Racer *racer)
{
    s32 port = RacerFindPlayer(racer);
    if (port != -1) RumbleStart(port, 10, 6, 2, 1, 1, 1, 1, 1);
}

/* If racer is a player's, rumble that pad with duration (s32)(scale * 6) + 5.
 * The duration is computed before the player check. */
void RumbleRacerCollide(Racer *racer, float scale)
{
    s32 port = RacerFindPlayer(racer);
    s32 level = (s32)(scale * 6.0f) + 5;
    if (port != -1) {
        RumbleStart(port, 70, (s16)level, 4, 1, 1, 1, 4, 4);
    }
}
