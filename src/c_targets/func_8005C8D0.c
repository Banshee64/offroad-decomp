#include "offroad_types.h"

typedef struct AudioLink {
    struct AudioLink *next;
    struct AudioLink *prev;
} AudioLink;

typedef struct {
    u8 pad[4];
    AudioLink free_list;
    AudioLink allocated_list;
    AudioLink lame_list;
} AudioSynthVoiceLists;

extern void func_8005C32C(AudioLink *link, AudioLink *list);
extern void func_8005C34C(AudioLink *link);

/* _collectPVoices: move every lame physical voice back to the free list. */
void _collectPVoices(synth)
AudioSynthVoiceLists *synth;
{
    AudioLink *link;

    while ((link = synth->lame_list.next) != 0) {
        func_8005C34C(link);
        func_8005C32C(link, &synth->free_list);
    }
}
