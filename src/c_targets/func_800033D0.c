/* kmc-flags: -g */
#include "offroad_scene.h"

/* Damp racer->steer by 0.8 while controlTimer is clear; once its magnitude
   drops below 0.1, zero it and clear controlFunc. */
void RacerStopControlStep(Racer *racer)
{
    if (racer->controlTimer == 0) {
        float v = racer->steer * 0.8f;

        racer->steer = v;
        if ((v < 0.0f ? -v : v) < 0.1f) {
            racer->steer = 0.0f;
            racer->controlFunc = 0;
        }
    }
}
