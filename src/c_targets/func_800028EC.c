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
void AiThrottle(Racer *racer)
{
    s32 mode = 0;
    s32 i;
    s32 found;
    s32 aggr;
    float speed;
    float scale;
    float turnFactor;

    if (gAiPacing != 0) {
        mode = AiPaceMode(racer);
    } else if (racer->aiState & 0x40000000) {
        if (racer->forwardSpeed > 136.888885f) {
            mode = 2;
        }
    } else if (racer->aiState & 0x80000000) {
        mode = 1;
    } else if (racer->aiState & 0x30000000) {
        if (racer->place > 0) {
            found = 0;
            for (i = racer->place - 1; i >= 0; i--) {
                if (gRacersByPlace[i]->flags & 1) {
                    found++;
                    break;
                }
            }
            if (found != 0) {
                if (racer->aiState & 0x10000000) {
                    mode = 1;
                } else if (racer->forwardSpeed > 136.888885f) {
                    mode = 2;
                }
            } else if (racer->section >= gTrackFinishSection - 2 && (racer->aiState & 0x10000000)) {
                mode = 1;
            } else if (!(racer->aiState & 0x20000000)) {
                mode = 1;
            } else if (racer->forwardSpeed > 136.888885f) {
                mode = 2;
            }
        } else if (racer->forwardSpeed > 136.888885f) {
            mode = 2;
        }
    } else if (racer->place > 0) {
        Racer *ahead = gRacersByPlace[racer->place - 1];
        if (racer->forwardSpeed < ahead->forwardSpeed * 0.98f) {
            mode = 1;
        } else if (racer->forwardSpeed > ahead->forwardSpeed * 1.02f) {
            mode = 2;
        }
    } else {
        mode = 1;
    }
    aggr = (racer->aiState >> 16) & 0xFF;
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
    } else if (racer->forwardSpeed < 136.888885f) {
        aggr++;
        if (aggr >= 0x100) {
            aggr = 0xFF;
        }
    }
    speed = racer->forwardSpeed;
    racer->brake = 0.0f;
    scale = aggr / 255.0f;
    racer->aiState = (racer->aiState & 0xFF00FFFF) | (aggr << 16);
    if (speed < racer->brake) {
        speed = -speed;
    }
    if (racer->grip[0] < 0.3f) {
        if (speed > 177.955551f) {
            turnFactor = racer->brake;
            if (racer->grip[0] < 0.2f) {
                racer->brake = 1.0f;
            }
            goto done; /* retail block order: the && if/else form is a word longer */
        }
    }
    {
        turnFactor = racer->turnAhead / 402653184.0f;
        if (turnFactor < 0.0f) {
            turnFactor = -turnFactor;
        }
        if (turnFactor > 1.0f) {
            turnFactor = 1.0f;
        }
        turnFactor = 1.0f - turnFactor;
        if (turnFactor > 0.8f) {
            turnFactor = 1.0f;
        } else if (speed > 177.955551f) {
            if (racer->grip[0] < 0.5f) {
                turnFactor *= racer->grip[0];
            }
        } else {
            turnFactor = 1.0f;
        }
    }
done:
    racer->throttle = gAiThrottleScale * scale * turnFactor;
    if (racer->throttle > 1.0f) {
        racer->throttle = 1.0f;
        if (racer->nitroTimer == 0) {
            if ((racer->nitroCount << 16) >= gFinishLinePos - racer->progress
                || (racer->nitroCount >= 3 && gRacersByPlace[0]->progress - racer->progress > 0xFFFF)) {
                RacerRequestNitro(racer);
            }
        }
    }
    if (gGameMode == 1) {
        racer->throttle = 2.0f;
    }
}
