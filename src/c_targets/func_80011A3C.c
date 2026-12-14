/* OFFROAD_TRAILING_ZERO_PADDING */
/* kmc-flags: -g */
#include "offroad_sound.h"

extern u32 gPadButtons[], gComboPrevButtons;
extern int gComboEnabled;
extern int gArcadeValue32, gArcadeValue40, gArcadeValue30, gArcadeValue31;
extern int PadComboPressed(u32, u32, u32);

/* Ordered rising-combination controls; counter gameplay roles are unconfirmed. */
void PadComboCounters(void) {
    u32 changed;
    if (!gComboEnabled) return;
    changed = gPadButtons[0] ^ gComboPrevButtons;
    if (PadComboPressed(changed, gPadButtons[0], 0xA) == 1 && gArcadeValue32 < 20) {
        gArcadeValue32 += 5;
        SoundPlayInOwnSlot(0x447);
    } else if (PadComboPressed(changed, gPadButtons[0], 0x2008) == 1 && gArcadeValue40 < 10) {
        gArcadeValue40 += 2;
        SoundPlayInOwnSlot(0x447);
    } else if (PadComboPressed(changed, gPadButtons[0], 0x108) == 1 && gArcadeValue30 < 9) {
        gArcadeValue30++;
        SoundPlayInOwnSlot(0x447);
    } else if (PadComboPressed(changed, gPadButtons[0], 0x8002) == 1 && gArcadeValue31 < 20) {
        gArcadeValue31 += 5;
        SoundPlayInOwnSlot(0x447);
    } else if (PadComboPressed(changed, gPadButtons[0], 0x102) == 1) {
        gComboEnabled = 0;
        SoundPlayInOwnSlot(0x447);
    }
    gComboPrevButtons = gPadButtons[0];
}
