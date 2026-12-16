/* OFFROAD_TRAILING_ZERO_PADDING */
/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_race.h"

extern u32 gPadButtons[], gComboPrevButtons;
extern int gComboEnabled;
extern int PadComboPressed(u32, u32, u32);

/* Button combos that raise the four arcade operator settings; one more combo
 * turns the combos off. Nothing calls this. */
void PadComboCounters(void) {
    u32 changed;
    if (!gComboEnabled) return;
    changed = gPadButtons[0] ^ gComboPrevButtons;
    if (PadComboPressed(changed, gPadButtons[0], 0xA) == 1 && gArcadeCheckpointBonusTime < 20) {
        gArcadeCheckpointBonusTime += 5;
        SoundPlayInOwnSlot(0x447);
    } else if (PadComboPressed(changed, gPadButtons[0], 0x2008) == 1 && gArcadeContinueCash < 10) {
        gArcadeContinueCash += 2;
        SoundPlayInOwnSlot(0x447);
    } else if (PadComboPressed(changed, gPadButtons[0], 0x108) == 1 && gArcadeDifficulty < 9) {
        gArcadeDifficulty++;
        SoundPlayInOwnSlot(0x447);
    } else if (PadComboPressed(changed, gPadButtons[0], 0x8002) == 1 && gArcadeStartBonusTime < 20) {
        gArcadeStartBonusTime += 5;
        SoundPlayInOwnSlot(0x447);
    } else if (PadComboPressed(changed, gPadButtons[0], 0x102) == 1) {
        gComboEnabled = 0;
        SoundPlayInOwnSlot(0x447);
    }
    gComboPrevButtons = gPadButtons[0];
}
