/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 unk0;
    s32 minutes;
    s32 seconds;
    s32 hundredths;
    s32 unk10;
} RecordTime; /* 20 bytes */

extern s32 D_80096370;
extern s32 D_8006DA10;
extern RecordTime D_8006DA18[][10];
extern s32 D_80092944, D_80092948, D_8009294C;

/* Rank (0-9) the current race time (D_80092944 min, D_80092948 s,
   D_8009294C hundredths) would take in track D_80096370's best-times
   table, or -1 when it does not place or with more than one player. */
s32 func_80037A10(void)
{
    s32 track = D_80096370 + 1;
    RecordTime *row = D_8006DA18[track];
    s32 rank = -1;
    s32 i;
    s32 time;

    if (D_8006DA10 != 1) {
        return -1;
    }
    time = (D_80092944 * 60 + D_80092948) * 100 + D_8009294C;
    for (i = 9; i >= 0; i--) {
        row--;
        if ((row->minutes * 60 + row->seconds) * 100 + row->hundredths < time) {
            return rank;
        }
        rank = i;
    }
    return rank;
}
