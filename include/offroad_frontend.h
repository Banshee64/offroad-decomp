#ifndef OFFROAD_FRONTEND_H
#define OFFROAD_FRONTEND_H

/*
 * Types shared by the front-end overlay's objects (asset 0x05, run at
 * 0x8030CA40; src/frontend). Each object is its own translation unit, so
 * types used by more than one of them live here.
 */

#include "offroad_types.h"

/* A sprite-sheet rectangle (FeBlitRect): screen position, texel position
 * (the blit record's st words), size. */
typedef struct FeRect {
    s32 x;
    s32 y;
    s32 s;
    s32 t;
    s32 w;
    s32 h;
} FeRect;

/* A best-times row as the overlay reads it (gBestTimeTables, 10 per track,
 * 90 rows): three letter codes (0-36, 39 blank) and a pad byte, the time,
 * the truck. The game code reads the same rows as RaceRecordTime. */
typedef struct FeRecord {
    /* 0x00 */ s8 initials[4];
    /* 0x04 */ u32 minutes;
    /* 0x08 */ u32 seconds;
    /* 0x0C */ u32 hundredths;
    /* 0x10 */ s32 truck;
} FeRecord; /* 0x14 bytes */

/* A menu line: text at (x, y); the cursor arrows sit at +-cursorX. func
 * is called with -1/+1 for left/right when it is in the adjuster list
 * gFeAdjusters, else with no argument on A; (void *)-2 means "back". */
typedef struct FeMenuItem {
    /* 0x00 */ s32 x; /* -1: the cursor cannot move off this line (a list drawn by update) */
    /* 0x04 */ s32 y;
    /* 0x08 */ s32 cursorX;
    /* 0x0C */ s32 cursorY;
    /* 0x10 */ char *text;
    /* 0x14 */ void (*func)();
} FeMenuItem; /* 0x18 bytes */

/* A front-end menu (overlay data): a header, then `count` items. */
typedef struct FeMenu {
    /* 0x00 */ s32 x;
    /* 0x04 */ s32 y;
    /* 0x08 */ char *title;
    /* 0x0C */ s32 players; /* 4 bits per item: 0 any pad, else pad + 1 */
    /* 0x10 */ struct FeMenu *parent;
    /* 0x14 */ s32 parentItem;
    /* 0x18 */ s32 (*update)(void); /* nonzero: run it again before drawing */
    /* 0x1C */ s32 count;
    /* 0x20 */ FeMenuItem items[0]; /* count items follow */
} FeMenu;

#endif
