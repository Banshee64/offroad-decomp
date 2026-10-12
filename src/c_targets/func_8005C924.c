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

/* _freePVoice: move an allocated physical voice to the lame list. */
void func_8005C924(synth, voice)
AudioSynthVoiceLists *synth;
AudioLink *voice;
{
    func_8005C34C(voice);
    func_8005C32C(voice, &synth->lame_list);
}
