/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 D_801A9DC8[];
extern s32 *gTextGlyphs;
extern float gTextScale;
u32 TextMeasure(unsigned char *text)
{
    u32 byte=*text;
    u32 total=0;
    s32 character;
    character=byte << 24;
    text++;
    if(character) {
        s32 *map=D_801A9DC8;
        s32 *metrics=gTextGlyphs;
        float scale=gTextScale;
        float bias=1.5f;
        do {
            float width;
            s32 offset;
            offset=character >> 22;
            width=scale*(float)metrics[*(s32 *)(offset+(unsigned long)map)*2+1]+bias;
            byte=*text++;
            character=byte << 24;
            total+=(s32)width;
        } while(character);
    }
    return total;
}
