#ifndef OFFROAD_GROUP_TRAVERSAL_H
#define OFFROAD_GROUP_TRAVERSAL_H

#include "offroad_types.h"

/* Semantic view of the 28-byte records consumed at 8001364C. The first
 * 24 bytes retain the renderer's face layout; only these fields determine
 * traversal. Indices are float-word indices, hence each vertex uses 3. */
typedef struct OffroadGroupTraversalNode {
    s16 marker;
    u16 normalWordIndex;
    u16 vertexWordIndex;
    u16 childHigh;
    u16 childLow;
} OffroadGroupTraversalNode;

typedef struct OffroadGroupVisit {
    s16 nodeIndex;
    s16 wheelSlot;
} OffroadGroupVisit;

/* Collect callback order for one valid tree. wheelSlot is -1 for a face and
 * 0..3 for a marker. node indices use the source group's 28-byte stride. */
int offroad_collect_group_visits(const OffroadGroupTraversalNode *nodes,
                                 const float *vertices,
                                 const signed char *packedNormals,
                                 const float view[3],
                                 OffroadGroupVisit *visits,
                                 int visitCapacity);

#endif
