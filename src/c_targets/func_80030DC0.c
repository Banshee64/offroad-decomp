/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_draw.h"
extern s32 D_801A9DC8[];
extern float gTextScale;
/* Text width: sum over the characters of (s32)(gTextScale * glyph width
 * + 1.5). D_801A9DC8 is gTextCharMap minus 0x80 bytes, indexed by the raw
 * character. */
u32 TextMeasure(unsigned char *text)
{
    u32 byte=*text;
    u32 total=0;
    s32 character;
    character=byte << 24;
    text++;
    if(character) {
        s32 *map=D_801A9DC8;
        TextGlyph *metrics=gTextGlyphs;
        float scale=gTextScale;
        float bias=1.5f;
        do {
            float width;
            s32 offset;
            offset=character >> 22;
            width=scale*(float)metrics[*(s32 *)(offset+(unsigned long)map)].width+bias;
            byte=*text++;
            character=byte << 24;
            total+=(s32)width;
        } while(character);
    }
    return total;
}
