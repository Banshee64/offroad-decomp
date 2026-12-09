/* OFFROAD_TRAILING_ZERO_PADDING */
/* kmc-flags: -g */
#include "offroad_sound.h"

extern u32 gPadButtons[], D_8006D080;
extern int D_8006D084;
extern int gArcadeValue32, gArcadeValue40, gArcadeValue30, gArcadeValue31;
extern int PadComboPressed(u32, u32, u32);

/* Ordered rising-combination controls; counter gameplay roles are unconfirmed. */
void PadComboCounters(void) {
    u32 changed;
    if (!D_8006D084) goto done;
    changed = gPadButtons[0] ^ D_8006D080;
    if (PadComboPressed(changed, gPadButtons[0], 0xA) == 1 && gArcadeValue32 < 20) {
        gArcadeValue32 += 5;
        goto notify;
    }
    if (PadComboPressed(changed, gPadButtons[0], 0x2008) == 1 && gArcadeValue40 < 10) {
        gArcadeValue40 += 2;
        goto notify;
    }
    if (PadComboPressed(changed, gPadButtons[0], 0x108) == 1 && gArcadeValue30 < 9) {
        gArcadeValue30++;
        goto notify;
    }
    if (PadComboPressed(changed, gPadButtons[0], 0x8002) == 1 && gArcadeValue31 < 20) {
        gArcadeValue31 += 5;
        goto notify;
    }
    if (PadComboPressed(changed, gPadButtons[0], 0x102) != 1) goto history;
    D_8006D084 = 0;
notify:
    SoundPlayInOwnSlot(0x447);
history:
    D_8006D080 = gPadButtons[0];
done:
}
