#include "offroad_types.h"

typedef struct AudioLink {
    struct AudioLink *next;
    struct AudioLink *prev;
} AudioLink;

typedef struct {
    u8 pad[0x16];
    s16 priority;
} AudioVoicePriority;

typedef struct {
    AudioLink link;
    AudioVoicePriority *virtual_voice;
    u8 pad[0xCC];
    s32 offset;
} AudioPhysicalVoice;

typedef struct {
    u8 pad[4];
    AudioLink free_list;
    AudioLink allocated_list;
    AudioLink lame_list;
} AudioSynthVoiceLists;

extern void func_8005C32C(AudioLink *link, AudioLink *list);
extern void func_8005C34C(AudioLink *link);

/* _allocatePVoice: take a lame/free voice, or choose a steal candidate. */
s32 _allocatePVoice(synth, physical_voice, priority)
AudioSynthVoiceLists *synth;
AudioPhysicalVoice **physical_voice;
s16 priority;
{
    AudioLink *link;
    AudioPhysicalVoice *voice;
    s32 stolen = 0;

    if ((link = synth->lame_list.next) != 0) {
        *physical_voice = (AudioPhysicalVoice *) link;
        func_8005C34C(link);
        func_8005C32C(link, &synth->allocated_list);
    } else if ((link = synth->free_list.next) != 0) {
        *physical_voice = (AudioPhysicalVoice *) link;
        func_8005C34C(link);
        func_8005C32C(link, &synth->allocated_list);
    } else {
        for (link = synth->allocated_list.next; link != 0; link = link->next) {
            voice = (AudioPhysicalVoice *) link;
            if ((voice->virtual_voice->priority <= priority) && (voice->offset == 0)) {
                *physical_voice = voice;
                priority = voice->virtual_voice->priority;
                stolen = 1;
            }
        }
    }
    return stolen;
}
