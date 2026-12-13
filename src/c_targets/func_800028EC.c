/* kmc-flags: -g */
#include "offroad_scene.h"

extern s16 gAiPacing;
extern s32 gTrackFinishSection;
extern s32 gGameMode;
extern s32 gFinishLinePos;
extern Racer *gRacersByPlace[];
extern float gAiThrottleScale;
extern s32 AiPaceMode(Racer *);
extern void RacerRequestNitro(Racer *);

/* CPU racer throttle. Picks a mode from the race situation (1: push
 * harder, 2: ease off), moves the aggression byte (aiState bits 16-23) by
 * it, then scales the throttle by aggression, turnAhead and grip. Retail
 * reads the freshly cleared brake field back as its 0.0 constant. */
void AiThrottle(Racer *r)
{
    s32 mode = 0;
    s32 i;
    s32 found;
    s32 aggr;
    float speed;
    float scale;
    float f;

    if (gAiPacing != 0) {
        mode = AiPaceMode(r);
    } else if (r->aiState & 0x40000000) {
        if (r->forwardSpeed > 136.888885f) {
            mode = 2;
        }
    } else if (r->aiState & 0x80000000) {
        mode = 1;
    } else if (r->aiState & 0x30000000) {
        if (r->place > 0) {
            found = 0;
            for (i = r->place - 1; i >= 0; i--) {
                if (gRacersByPlace[i]->flags & 1) {
                    found++;
                    break;
                }
            }
            if (found != 0) {
                if (r->aiState & 0x10000000) {
                    mode = 1;
                } else if (r->forwardSpeed > 136.888885f) {
                    mode = 2;
                }
            } else if (r->section >= gTrackFinishSection - 2 && (r->aiState & 0x10000000)) {
                mode = 1;
            } else if (!(r->aiState & 0x20000000)) {
                mode = 1;
            } else if (r->forwardSpeed > 136.888885f) {
                mode = 2;
            }
        } else if (r->forwardSpeed > 136.888885f) {
            mode = 2;
        }
    } else if (r->place > 0) {
        Racer *ahead = gRacersByPlace[r->place - 1];
        if (r->forwardSpeed < ahead->forwardSpeed * 0.98f) {
            mode = 1;
        } else if (r->forwardSpeed > ahead->forwardSpeed * 1.02f) {
            mode = 2;
        }
    } else {
        mode = 1;
    }
    aggr = (r->aiState >> 16) & 0xFF;
    if (mode == 1) {
        aggr += 8;
        if (aggr >= 0x100) {
            aggr = 0xFF;
        }
    } else if (mode == 2) {
        aggr--;
        if (aggr < 0) {
            aggr = 0;
        }
    } else if (r->forwardSpeed < 136.888885f) {
        aggr++;
        if (aggr >= 0x100) {
            aggr = 0xFF;
        }
    }
    speed = r->forwardSpeed;
    r->brake = 0.0f;
    scale = aggr / 255.0f;
    r->aiState = (r->aiState & 0xFF00FFFF) | (aggr << 16);
    if (speed < r->brake) {
        speed = -speed;
    }
    if (r->grip[0] < 0.3f) {
        if (speed > 177.955551f) {
            f = r->brake;
            if (r->grip[0] < 0.2f) {
                r->brake = 1.0f;
            }
            goto done;
        }
    }
    {
        f = r->turnAhead / 402653184.0f;
        if (f < 0.0f) {
            f = -f;
        }
        if (f > 1.0f) {
            f = 1.0f;
        }
        f = 1.0f - f;
        if (f > 0.8f) {
            f = 1.0f;
        } else if (speed > 177.955551f) {
            if (r->grip[0] < 0.5f) {
                f *= r->grip[0];
            }
        } else {
            f = 1.0f;
        }
    }
done:
    r->throttle = gAiThrottleScale * scale * f;
    if (r->throttle > 1.0f) {
        r->throttle = 1.0f;
        if (r->nitroTimer == 0) {
            if ((r->nitroCount << 16) >= gFinishLinePos - r->progress
                || (r->nitroCount >= 3 && gRacersByPlace[0]->progress - r->progress > 0xFFFF)) {
                RacerRequestNitro(r);
            }
        }
    }
    if (gGameMode == 1) {
        r->throttle = 2.0f;
    }
}
