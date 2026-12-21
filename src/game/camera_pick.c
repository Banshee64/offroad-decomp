/* Camera view picking, full-screen sprites and the time-left HUD
 * (0x8004CDD0-0x8004D3F4).
 * One retail object: a pad word follows it. */
/* module: 0x8004CDD0 0x8004D3F4 */
/* kmc-flags: -g */
/* kmc-rodata: 0x80087A50 */
#include "offroad_object.h"
#include "offroad_camera.h"
#include "offroad_race.h"
#include "offroad_dma_matching.h"
#include "offroad_scene.h"
#include "offroad_types.h"
#include "offroad_scheduler_matching.h"
#include "offroad_draw.h"

extern void CameraMode0Task(void);
extern void TaskExit(void);
extern s32 gCameraEasing[];
extern void CameraMode0Wait(u32);
extern void CameraMode1Task(void);
extern void CameraSetMode(u32, u32);
extern void CameraMode2Task(void);
extern DrawBlit *gFullScreenSprite;
extern void TextDrawTwoDigits(float, s32, s32);
extern s32 gSpritePingPongFrame;
extern s32 gSpriteFrameTimer;
extern s32 gSpriteFrameReverse;

/* Camera-pick task, mode 0: set the cabinet lamp bits to 2, store choice 0 for
   the task's player and run CameraMode0Task. */
void CameraPickMode0Task(void)
{
    gCabinetLamps = (gCabinetLamps & 0xF1) | 2;
    gCameraModeChoice[TASK_CTX(PlayerTask)->player] = 0;
    CameraMode0Task();
    TaskExit();
}

/* Switch the task's player (word 5) to camera mode 0 with easing, then wait in
   CameraMode0Wait. */
void CameraMode0Task(void)
{
    u32 index = TASK_CTX(u32)[5];
    gCameraMode[index] = 0;
    gCameraEasing[index] = 1;
    CameraMode0Wait(index);
    TaskExit();
}

/* Wait frame by frame until player index's camera has eased in (then mark its
   camera target settled) or its mode changes; then exit the task. */
void CameraMode0Wait(u32 index)
{
    do {
        TaskWait(0, 1);
        if (gCameraMode[index]) goto done; /* skips the settle step; TaskExit is shared */
    } while (gCameraEasing[index]);
    gCameraTargets[index]->flags |= gObjFlagCameraSettled;
done:
    TaskExit();
}

/* Camera-pick task, mode 1: set the cabinet lamp bits to 4, store choice 1 for
   the task's player (word 5) and run CameraMode1Task. */
void CameraPickMode1Task(void)
{
    u32 index = TASK_CTX(u32)[5];
    gCabinetLamps = (gCabinetLamps & 0xF1) | 4;
    gCameraModeChoice[index] = 1;
    CameraMode1Task();
}

/* Switch the task's player (word 5) to camera mode 1. */
void CameraMode1Task(void)
{
    CameraSetMode(1, TASK_CTX(u32)[5]);
}

/* Set player index's camera mode (easing in unless it already is that mode),
   clear its camera target's settled flag and exit the task. */
void CameraSetMode(u32 mode, u32 index)
{
    if (gCameraMode[index] == mode) gCameraEasing[index] = 0;
    else gCameraEasing[index] = 1;
    gCameraMode[index] = mode;
    gCameraTargets[index]->flags &= ~gObjFlagCameraSettled;
    TaskExit();
}

/* Camera-pick task, mode 2: set the cabinet lamp bits to 8, store choice 2 for
   the task's player (word 5) and run CameraMode2Task. */
void CameraPickMode2Task(void)
{
    u32 index = TASK_CTX(u32)[5];
    gCabinetLamps = (gCabinetLamps & 0xF1) | 8;
    gCameraModeChoice[index] = 2;
    CameraMode2Task();
}

/* Switch the task's player (word 5) to camera mode 2. */
void CameraMode2Task(void)
{
    CameraSetMode(2, TASK_CTX(u32)[5]);
}

/* Switch the task's player (word 5) to camera mode 4 and clear the cabinet lamp bits. */
void CameraMode4Task(void)
{
    u32 player = TASK_CTX(u32)[5];
    gCabinetLamps &= 0xf1;
    CameraSetMode(4, player);
}

/* Put player slot's camera straight into mode 4 (also the stored choice), easing
   in, with the cabinet lamp bits cleared and the target's settled flag cleared. */
void CameraForceMode4(u32 slot)
{
    RacerBody *object = gCameraTargets[slot];
    gCameraMode[slot] = 4;
    gCameraModeChoice[slot] = 4;
    gCameraEasing[slot] = 1;
    gCabinetLamps &= 0xf1;
    object->flags &= ~gObjFlagCameraSettled;
}

/* Draw gFullScreenSprite over the whole 512x400 screen. */
void SpriteDrawFullScreen(void)
{
    DrawBlit *state = gFullScreenSprite;
    state->x2 = 0x1ff;
    state->x1 = 0x1ff;
    state->x0 = 0;
    state->y0 = 0;
    state->y1 = 0;
    state->x3 = 0;
    state->palette = 0;
    state->y3 = 0x18f;
    state->y2 = 0x18f;
    state->flags = 0;
    GfxDrawSprite(state);
}

/* Draw the race time left (unsigned gRaceTimeLeft) as two digits at (x, y). */
void HudDrawTimeLeft(s32 x, s32 y)
{
    TextDrawTwoDigits((float)gRaceTimeLeft, x, y);
}

/* Draw `value` as a number at (x, y): below 10 as one digit with text
   flags 5, otherwise the tens (flags 3, one unit left) and then the ones
   (flags 1). Restores the text flags. The column and row live in locals
   (`col`, `row`, each used twice); the parameters die at those copies, so
   combine folds the entry moves into them and they schedule like ordinary
   statements, which is why retail moves a1/a2 into s1/s2 just before the
   compare rather than at entry. */
void TextDrawTwoDigits(float value, s32 x, s32 y)
{
    float scaled;
    u32 saved;
    s32 tens;
    s32 ones;
    s32 n;
    s32 px;
    s32 col = x;
    s32 row = y;

    px = col;
    scaled = value * 0.1f;
    saved = gTextFlags;
    scaled += 0.01f;
    if (value < 10.0f) {
        gTextFlags = 5;
        n = value;
    } else {
        ones = scaled;
        tens = ones;
        n = value;
        ones = n - tens * 10;
        gTextFlags = 3;
        px--;
        TextDrawInt(px, row, tens);
        px = col;
        gTextFlags = 1;
        n = ones;
    }
    TextDrawInt(px, row, n);
    gTextFlags = saved;
}

/* Animate a 3-frame ping-pong sprite: frame gSpritePingPongFrame selects the
   source offsets (x 86 per odd frame, y 82 per frame pair), advancing
   every 6 ticks and reversing direction at the ends. */
void SpritePingPongStep(void)
{
    s32 frame = gSpritePingPongFrame;
    s32 next;

    gSpriteQuadOffsetS = (frame & 1) * 86;
    gSpriteSrcY = (frame >> 1) * 82;
    gSpriteFrameTimer -= gFrameTicks;
    if (gSpriteFrameTimer <= 0) {
        gSpriteFrameTimer = 6;
        if (gSpriteFrameReverse == 0) {
            next = frame + 1;
            gSpritePingPongFrame = next;
            if (next >= 3) {
                gSpriteFrameReverse = 1;
            }
        } else {
            next = frame - 1;
            gSpritePingPongFrame = next;
            if (next == 0) {
                gSpriteFrameReverse = 0;
            }
        }
    }
}
