#ifndef OFFROAD_MODEL_GEOMETRY_H
#define OFFROAD_MODEL_GEOMETRY_H

#include "offroad_types.h"

/* The submesh header occupies seven words before the first LOD record. */
#define OFFROAD_SUBMESH_LOD_OFFSET 0x1C
#define OFFROAD_SUBMESH_LOD_STRIDE 0x14
#define OFFROAD_SUBMESH_LOD_COUNT 3

/* Runtime layout consumed by 80013908/80013AC8 after LOD selection. */
typedef struct OffroadModelLodRecord {
    /* Inclusive last source vertex index passed to 80017370. */
    s32 vertexLast;
    u32 vertexSource;
    u32 extra;
    /* Inclusive last face index passed to 80013E7C. */
    s32 faceLast;
    u32 faceDescriptors;
} OffroadModelLodRecord;

typedef struct OffroadModelSubmesh {
    u32 bounds[7];
    OffroadModelLodRecord lods[OFFROAD_SUBMESH_LOD_COUNT];
} OffroadModelSubmesh;

/* Recovered from the exact selector tail at 80011FBC..800120D4. */
int offroad_select_model_lod(u32 flags, s32 distance);

/* Address of a selected record relative to the submesh base. */
u32 offroad_model_lod_offset(int lod);

#endif
