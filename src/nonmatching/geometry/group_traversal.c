#include "offroad_group_traversal.h"

int offroad_collect_group_visits(const OffroadGroupTraversalNode *nodes,
                                 const float *vertices,
                                 const signed char *packedNormals,
                                 const float view[3],
                                 OffroadGroupVisit *visits,
                                 int visitCapacity) {
    int stack[512];
    int stackCount = 0;
    int current = 0;
    int count = 0;
    int processCurrent = 1;
    int wheelSeen[4] = {0, 0, 0, 0};

    for (;;) {
        const OffroadGroupTraversalNode *node;
        const float *vertex;
        const signed char *normal;
        float plane, planeY, planeZ;

        if (processCurrent) {
            node = &nodes[current];
            vertex = vertices + node->vertexWordIndex;
            normal = packedNormals + node->normalWordIndex * 4;
            plane = (view[0] - vertex[0]) * ((float)normal[3] * (1.0f / 128.0f));
            planeY = (view[1] - vertex[1]) * ((float)normal[2] * (1.0f / 128.0f));
            planeZ = (view[2] - vertex[2]) * ((float)normal[1] * (1.0f / 128.0f));
            plane += planeY + planeZ;

            if (plane < 0.0f) {
                stack[stackCount++] = -16;
                stack[stackCount++] = node->childHigh;
                current = node->childLow;
            } else {
                stack[stackCount++] = current;
                stack[stackCount++] = node->childLow;
                current = node->childHigh;
            }
            processCurrent = current != 0;
            continue;
        }
        if (stackCount == 0) break;
        current = stack[--stackCount];
        processCurrent = current != 0;
        {
            int candidate = stack[--stackCount];
            if (candidate >= 0) {
                const OffroadGroupTraversalNode *node = &nodes[candidate];
                int wheelSlot = (node->marker >= -4 && node->marker <= -1)
                    ? ~node->marker : -1;
                if (wheelSlot >= 0 && wheelSeen[wheelSlot]) continue;
                if (wheelSlot >= 0) wheelSeen[wheelSlot] = 1;
                if (count < visitCapacity) {
                    visits[count].nodeIndex = candidate;
                    visits[count].wheelSlot = wheelSlot;
                }
                count++;
            }
        }
    }
    return count;
}
