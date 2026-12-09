/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 unk4[0x24 - 0x4];
    float throttle;
    float brake;
    u8 unk2C[0x34 - 0x2C];
    s32 lap;
    u8 unk38[0x48 - 0x38];
    u32 state;
    u8 unk4C[0x54 - 0x4C];
    s32 progress;
    u8 unk58[0x60 - 0x58];
    s32 steer;
    s32 place;
    u8 unk68[0xE8 - 0x68];
    float speed;
    u8 unkEC[0xFC - 0xEC];
    float grip;
    u8 unk100[0x2BC - 0x100];
    s32 unk2BC;
    u8 unk2C0[0x2C8 - 0x2C0];
    s32 unk2C8;
} Racer;

extern s16 gAiPacing;
extern s32 gTrackLapRef;
extern s32 gGameMode;
extern s32 gFinishLinePos;
extern Racer *gRacersByPlace[];
extern float gAiThrottleScale;
extern s32 AiPaceMode(Racer *);
extern void RacerRequestNitro(Racer *);

/* CPU racer throttle. Picks a mode from the race situation (1: push
 * harder, 2: ease off), moves the aggression byte (state bits 16-23) by
 * it, then scales the throttle by aggression, steering and grip. Retail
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
    } else if (r->state & 0x40000000) {
        if (r->speed > 136.888885f) {
            mode = 2;
        }
    } else if (r->state & 0x80000000) {
        mode = 1;
    } else if (r->state & 0x30000000) {
        if (r->place > 0) {
            found = 0;
            for (i = r->place - 1; i >= 0; i--) {
                if (gRacersByPlace[i]->flags & 1) {
                    found++;
                    break;
                }
            }
            if (found != 0) {
                if (r->state & 0x10000000) {
                    mode = 1;
                } else if (r->speed > 136.888885f) {
                    mode = 2;
                }
            } else if (r->lap >= gTrackLapRef - 2 && (r->state & 0x10000000)) {
                mode = 1;
            } else if (!(r->state & 0x20000000)) {
                mode = 1;
            } else if (r->speed > 136.888885f) {
                mode = 2;
            }
        } else if (r->speed > 136.888885f) {
            mode = 2;
        }
    } else if (r->place > 0) {
        Racer *ahead = gRacersByPlace[r->place - 1];
        if (r->speed < ahead->speed * 0.98f) {
            mode = 1;
        } else if (r->speed > ahead->speed * 1.02f) {
            mode = 2;
        }
    } else {
        mode = 1;
    }
    aggr = (r->state >> 16) & 0xFF;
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
    } else if (r->speed < 136.888885f) {
        aggr++;
        if (aggr >= 0x100) {
            aggr = 0xFF;
        }
    }
    speed = r->speed;
    r->brake = 0.0f;
    scale = aggr / 255.0f;
    r->state = (r->state & 0xFF00FFFF) | (aggr << 16);
    if (speed < r->brake) {
        speed = -speed;
    }
    if (r->grip < 0.3f) {
        if (speed > 177.955551f) {
            f = r->brake;
            if (r->grip < 0.2f) {
                r->brake = 1.0f;
            }
            goto done;
        }
    }
    {
        f = r->steer / 402653184.0f;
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
            if (r->grip < 0.5f) {
                f *= r->grip;
            }
        } else {
            f = 1.0f;
        }
    }
done:
    r->throttle = gAiThrottleScale * scale * f;
    if (r->throttle > 1.0f) {
        r->throttle = 1.0f;
        if (r->unk2BC == 0) {
            if ((r->unk2C8 << 16) >= gFinishLinePos - r->progress
                || (r->unk2C8 >= 3 && gRacersByPlace[0]->progress - r->progress > 0xFFFF)) {
                RacerRequestNitro(r);
            }
        }
    }
    if (gGameMode == 1) {
        r->throttle = 2.0f;
    }
}
