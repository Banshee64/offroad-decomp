#ifndef OFFROAD_SCENE_H
#define OFFROAD_SCENE_H

#include "offroad_racer.h"

/*
 * Scene objects and cameras. Member names follow tools/ngcc/fields.tsv;
 * pointer members point to incomplete structs that a source file may
 * complete locally (struct SceneModel { ... };).
 */

struct SceneModel;
struct SceneTask;

/* A scene object (trucks' parts, props, markers, particles). Every object
 * starts with this 0x60-byte layout; truck objects (0xEC) extend it. Objects
 * sit on lists through next/listNext; the angles are pitch, yaw, roll. */
typedef struct SceneObject {
    /* 0x00 */ struct SceneObject *next;
    /* 0x04 */ struct SceneObject *listNext;
    /* 0x08 */ s32 slot; /* index from ObjFindTagged (<0: none); owner pointer in some kinds */
    /* 0x0C */ struct SceneObject *link;
    /* 0x10 */ s32 prevSlot;
    /* 0x14 */ u32 flags;
    /* 0x18 */ u32 tag;
    /* 0x1C */ s32 kind;
    /* 0x20 */ s32 progress;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 unk28[2];
    /* 0x30 */ RacerVec3 pos;
    /* 0x3C */ s32 angle[3];
    /* 0x48 */ s32 sheet;
    /* 0x4C */ s32 image;
    /* 0x50 */ s32 palette;
    /* 0x54 */ struct SceneModel *model;
    /* 0x58 */ struct SceneTask *task;
    /* 0x5C */ u32 alpha;
} SceneObject; /* 0x60 bytes */

/* One view's camera (gCameras holds two). The angles are pitch, yaw, roll
 * (MtxEuler: angle[0] rotates about x, angle[1] about the vertical y). */
typedef struct Camera {
    /* 0x00 */ s32 angle[3];
    /* 0x0C */ float mtx[4][3];
    /* 0x3C */ RacerVec3 eye;
} Camera; /* 0x48 bytes */

#endif
