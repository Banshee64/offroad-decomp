/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
/* Set bit g in *flags for each of the four three-truck groups that holds
   truck key. Retail reads gAiTruckChances from its base address, i.e. the
   first track's table, whatever the current track. */
#include "offroad_race.h"
extern RaceTruckChance gAiTruckChances[][4][3];
void AiTruckGroupMark(u32 *flags,s32 key)
{
    s32 group=0;
    u32 one;
    key&=255;
    one=1;
    do {
        s32 i=0;
        u32 bit=one<<group;
        do {
            if(gAiTruckChances[0][group][i].truck==key)*flags|=bit;
            i++;
        }while(i<3);
        group++;
    }while(group<4);
}
