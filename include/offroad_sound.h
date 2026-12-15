#ifndef OFFROAD_SOUND_H
#define OFFROAD_SOUND_H

/*
 * The game's sound module (0x80046D80-0x80048310): music, sound effects and
 * engine sounds, on top of the sequencer (offroad_sequencer.h).
 *
 * A sound id is three times an index into gSoundDefs, which gives the
 * sequence to play. Ids from SOUND_STOP_SLOT up stop a slot instead.
 *
 * There are six slots, each playing one sound: slot 0 is the music, slot 1
 * is used by definitions that name it (speech among them), and slots 2-5 are
 * shared by effects (2 and 3 for player 1, 4 and 5 for player 2 in a
 * two-player game). The sequencer tag of a slot is the slot + 1; tags 7 and 8
 * are the players' engines.
 *
 * Volumes are 0-255 here and halved for the sequencer.
 *
 * The names at the end are aliases of the address-based symbols.
 */
#include "offroad_types.h"

#define SOUND_NUM_SLOTS 6
#define SOUND_MUSIC_SLOT 0
#define SOUND_SLOT_TAG(slot) ((slot) + 1)
#define SOUND_ENGINE_TAG(player) ((player) + 7)
#define SOUND_ENGINE_SEQ 12

#define SOUND_STOP_ALL 0
#define SOUND_STOP_SLOT 0x582 /* + 3 * slot */

/* SoundDef.flags */
enum {
    SOUND_KEEP = 0x1000, /* hard to replace while it plays */
    SOUND_ONCE = 0x4000  /* not started again while it plays; unused */
};

typedef struct {
    /* 0x0 */ s16 seqId; /* -1: none */
    /* 0x2 */ u16 slot;  /* for SoundStart */
    /* 0x4 */ u16 flags;
    /* 0x6 */ u16 priority;
} SoundDef; /* 0x8 */

typedef struct {
    /* 0x0 */ s16 volume;
    /* 0x2 */ s16 id; /* -1: none */
    /* 0x4 */ u16 flags;
    /* 0x6 */ u16 priority;
    /* 0x8 */ s16 unk8;
    /* 0xA */ u8 padA[2];
    /* 0xC */ float priorityScale;
} SoundSlot; /* 0x10 */

/* The approach-sound tasks (ObjApproachSound255Task, ObjApproachSound93Task,
 * ObjApproachSilentTask) fill the words after the task head and run
 * ObjAwaitApproach: once the object is active and within `range` of the
 * camera (CameraProgressDelta), it releases the object and plays `sound` at
 * `volume` (no sound when 0). The head is the scheduler's GAME_TASK_HEAD
 * (offroad_object.h), written out so this header stays standalone. */
typedef struct ObjApproachCtx {
    /* 0x00 */ struct GameTask *next;
    /* 0x04 */ u32 callback;
    /* 0x08 */ u32 entry;
    /* 0x0C */ u32 classMask;
    /* 0x10 */ s32 delay;
    /* 0x14 */ struct SceneObject *obj;
    /* 0x18 */ s32 range; /* camera track distance */
    /* 0x1C */ u32 sound; /* sound id, 0: none */
    /* 0x20 */ u32 volume; /* 0-255 */
} ObjApproachCtx; /* 0x24 bytes used */

/* RacerSurfaceSoundTask's thread, one per player (SurfaceSoundStart):
 * voice 1 plays the slide/brake/skid sound (kept 10 ticks after it stops),
 * voice 2 the rolling surface sound. voiceN is the sound slot, idN the id
 * playing there, volN its volume. Head as ObjApproachCtx. */
typedef struct SurfaceSoundCtx {
    /* 0x00 */ struct GameTask *next;
    /* 0x04 */ u32 callback;
    /* 0x08 */ u32 entry;
    /* 0x0C */ u32 classMask;
    /* 0x10 */ s32 delay;
    /* 0x14 */ s32 player;
    /* 0x18 */ s32 timer;
    /* 0x1C */ s32 voice1;
    /* 0x20 */ s32 id1;
    /* 0x24 */ s32 vol1;
    /* 0x28 */ s32 voice2;
    /* 0x2C */ s32 id2;
    /* 0x30 */ s32 vol2;
} SurfaceSoundCtx; /* 0x34 bytes */

#define MUSIC_NUM_TRACKS 6
#define RADIO_NUM_CHOICES 7 /* the tracks and "RADIO OFF" */

extern char *D_800817D0[];
extern u32 D_800817EC[];
extern s16 D_80081810[], D_80081818[], D_80081820[];
extern u32 *D_8008182C;
extern s32 D_80081834;
extern s32 D_80081838, D_8008183C, D_80081840, D_80081844;
extern SoundDef D_80081850[];
extern s32 D_80090428, D_8012C2D0, D_8015E5B8;
extern s32 D_80096A40, D_800971DC, D_800D5924;
extern s32 D_801038A4, D_80103AF4;

#define gRadioNames D_800817D0
#define gRadioSounds D_800817EC         /* sound ids */
#define gPlayer1Slots D_80081810        /* slot lists, ended by -1 */
#define gPlayer2Slots D_80081818
#define gEffectSlots D_80081820
#define gMusicSounds D_8008182C         /* points to gRadioSounds */
#define gSoundSlotsPtr D_80081830       /* points to gSoundSlots */
#define gMusicEnabled D_80081838
#define gMusicSetting D_8008183C        /* 0-10 */
#define gEffectsEnabled D_80081840
#define gEffectsSetting D_80081844      /* 0-10 */
#define gSoundDefs D_80081850
#define gSoundReady D_800849F0          /* set when the sequences are loaded */
#define gMusicVolume D_80096A40         /* 0-255, scales SoundSetVolume */
#define gMusicStartVolume D_800D5924    /* 0-250, for starting music */
#define gEffectsVolume D_800971DC       /* 0-255 */
#define gSoundSlots D_80103380
#define gRadioTrack D_801038A4
#define gRadioNameShown D_80103AF4

/* A second volume control, adjusted by buttons and faded at the end of a
   race. It reaches only the empty func_80048408, so it has no effect. */
#define gMasterVolume D_80090428        /* 0-255 */
#define gMasterVolumeTarget D_8015E5B8
#define gMasterVolumeMin D_80081834
#define gMasterVolumeTimer D_8012C2D0   /* frames since the last change */

#define SoundInit func_80046D80
#define SoundClearSlots func_80046E3C
#define SoundSetVolume func_80046EE0

#define MasterVolumeInit func_80046EB0
#define MasterVolumeSet func_80046ED0
#define MasterVolumeInput func_80047030
#define MasterVolumeUp func_80047104
#define MasterVolumeDown func_8004714C
#define MasterVolumeRepeatDown func_8004719C
#define MasterVolumeDownTask func_800471E8
#define MasterVolumeUpTask func_80047210
#define MasterVolumeTask func_80047238
#define MasterVolumeFadeOutTask func_800472C0
#define MasterVolumeFadeStep func_80047328
#define MasterVolumeFadeInTask func_80047354

#define MusicPlayTrack func_800473C4
#define MusicForceTrack func_80047410   /* even when music is off */
#define MusicPlay func_80047458
#define MusicPlayAtMusicVolume func_80047494

#define SoundApplySettings func_800474D0
#define SoundApplyEffectsSetting func_80047594
#define SoundPlayScaled func_800475D4
#define SoundPlayScaledForPlayer func_800475FC
#define SoundPlay func_80047668
#define SoundPlayForPlayer func_80047694
#define SoundPlayInOwnSlot func_800476BC
#define SoundStartInSlots func_800476F8
#define SoundStart func_80047A08
#define SoundPickSlot func_80047CA4
#define SoundUpdateEngine func_80047E28
#define SoundFindSlot func_80047F40
#define SoundGetPlaying func_80047FCC
#define SoundStopSequence func_8004801C
#define SoundStopSlot func_80048068
#define SoundStopPlayer func_800480C0
#define SoundStopAll func_80048160

#define RadioOpenTask func_80048188
#define RadioNextTask func_800481CC

extern void SoundInit(void);
extern void SoundClearSlots(void);
extern void SoundSetVolume(s32 slot, s32 volume);
extern void MasterVolumeInit(void);
extern void MasterVolumeSet(s32 volume);
extern void MasterVolumeInput(void);
extern void MasterVolumeUp(void);
extern void MasterVolumeDown(void);
extern void MasterVolumeRepeatDown(void);
extern void MasterVolumeTask(void);
extern void MasterVolumeFadeStep(void);
extern void MusicPlayTrack(s32 track);
extern void MusicForceTrack(s32 track);
extern s32 MusicPlay(u32 id);
/* These return the slot used, or 0 if the sound was not started. */
extern s32 SoundPlayScaled(u32 id, u8 volume, float priorityScale);
extern s32 SoundPlayScaledForPlayer(u32 id, u8 volume, float priorityScale, s32 player);
extern s32 SoundPlay(u32 id);
extern s32 SoundPlayForPlayer(u32 id, s32 player);
extern s32 SoundPlayInOwnSlot(u32 id);
extern s32 SoundStartInSlots(u32 id, u8 volume, float priorityScale, s16 *slots);
extern s32 SoundStart(u32 id, u8 volume);
extern s32 SoundPickSlot(s16 *slots, u16 *state, u16 *priority);
extern void SoundUpdateEngine(u8 pitch, u8 volume, s32 unused, s32 player);
extern s32 SoundFindSlot(s32 id);
extern s32 SoundGetPlaying(s32 slot);
extern void SoundStopSlot(s32 slot);
extern void SoundStopPlayer(s32 player);
extern void SoundStopAll(void);
extern void RadioOpenTask(void);
extern void RadioNextTask(void);

/* Sound slots (0x80046E3C-0x800480C0) */
extern volatile SoundSlot gSoundSlots[]; /* volatile: retail rereads the slots after each store */
extern SoundSlot *gSoundSlotsPtr; /* ROM pointer to gSoundSlots, read without volatile */

#endif
