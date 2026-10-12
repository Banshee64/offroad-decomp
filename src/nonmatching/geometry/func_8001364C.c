#include "offroad_scheduler_matching.h"
#include "offroad_projection.h"

#ifdef OFFROAD_HOST_TEST
#define GROUP_REG(type, name, reg) type name
#define GROUP_HAZARD(value, before) ((void)0)
#else
#define GROUP_REG(type, name, reg) register type name __asm__(reg)
#define GROUP_HAZARD(value, before) \
    __asm__ volatile("nop" : "=f"(value) : "0"(value), "f"(before) : "memory")
#endif

typedef struct OffroadGroupRecord {
    s16 marker;
    u8 reserved02[10];
    u16 normalWordIndex;
    u8 reserved0E[4];
    u16 vertexWordIndex;
    u8 reserved14[4];
    u32 children;
} OffroadGroupRecord;
typedef char GroupRecordSizeCheck[sizeof(OffroadGroupRecord) == 28 ? 1 : -1];
typedef float (*OffroadGroupTransform)[4];

extern s32 D_800959E0[];
extern OffroadGroupRecord *D_80096420[];
extern float D_80101F20[3];
extern float *D_8007F7C8, *D_8007F7D4;
extern u8 *D_800903F8;
extern s32 D_80103AC8[4];
extern void *D_8007F814, *D_8007F818;
extern float D_80105F70[3][4], D_801021C8[3][4];
extern u8 D_800FE110[];
extern void func_80013E7C(u8 *, OffroadGroupRecord *, void *);
extern void func_80013908(float, void *, OffroadProjectedRecord *, float (*)[4], u8 *);

/* Build the complete visible-node queue before invoking any renderer. */
void func_8001364C(u8 *incomingEntity, OffroadGroupRecord *incomingGroup) {
    GROUP_REG(u8 *, entity, "$17") = incomingEntity;
    GROUP_REG(OffroadGroupRecord *, group, "$18") = incomingGroup;
    GROUP_REG(OffroadGroupRecord **, output, "$12") = D_80096420;
    GROUP_REG(s32, count, "$10") = 0;
    GROUP_REG(s32, current, "$16") = 0;
    GROUP_REG(s32, depth, "$11") = 0;
    GROUP_REG(s32 *, stack, "$8") = D_800959E0;
    GROUP_REG(float *, view, "$9") = D_80101F20;
    GROUP_REG(s32, wordsPerNode, "$13");
    GROUP_REG(s32, remaining, "$16");
    GROUP_REG(OffroadGroupRecord **, emitted, "$18");
    GROUP_REG(OffroadGroupRecord *, node, "$7") = group;
    wordsPerNode = 7;
#ifndef OFFROAD_HOST_TEST
    __asm__ volatile("" : "=r"(wordsPerNode) : "0"(wordsPerNode), "r"(node));
#endif
    goto process;

    for (;;) {
        GROUP_REG(float *, vertex, "$6");
        GROUP_REG(signed char *, normal, "$4");
        GROUP_REG(float, viewX, "$f6");
        GROUP_REG(float, viewY, "$f4");
        GROUP_REG(float, vertexX, "$f12");
        GROUP_REG(float, vertexZ, "$f8");
        GROUP_REG(float, coefficientY, "$f2");
        GROUP_REG(float, coefficient, "$f0");
        GROUP_REG(float, scale, "$f10");
        GROUP_REG(float, planeY, "$f2");
        GROUP_REG(float, planeZ, "$f4");
        GROUP_REG(float, plane, "$f6");
        GROUP_REG(float, zero, "$f0");
        GROUP_REG(s32, normalByte, "$2");
        GROUP_REG(s32, vertexIndex, "$2");
        GROUP_REG(s32, normalIndex, "$3");
        GROUP_REG(s32, normalOffset, "$2");
        GROUP_REG(s32, nodeWords, "$3");
        GROUP_REG(s32, nodeBytes, "$2");
        GROUP_REG(s32, sibling, "$3");
        GROUP_REG(s32, rejected, "$5");

next_node:
        nodeWords = wordsPerNode * current;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("nop\n\tnop" : "=r"(nodeWords) : "0"(nodeWords));
#endif
        nodeBytes = nodeWords * 4;
        node = (OffroadGroupRecord *)((u8 *)group + nodeBytes);
process:
        vertex = D_8007F7C8;
        normal = (signed char *)D_8007F7D4;
        viewX = *view++;
        vertexIndex = node->vertexWordIndex;
        viewY = *view;
        normalIndex = node->normalWordIndex;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(normalIndex), "=r"(vertexIndex)
                         : "0"(normalIndex), "1"(vertexIndex), "f"(viewY) : "memory");
#endif
        vertex += vertexIndex;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(normalIndex) : "0"(normalIndex), "r"(vertex));
#endif
        normalOffset = normalIndex * 4;
        normal += normalOffset;
        normalByte = normal[2];
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "r"(normalByte) : "$f10");
#endif
        scale = 1.0f / 128.0f;
        GROUP_HAZARD(scale, scale);
        vertexX = *vertex;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(normalByte) : "0"(normalByte), "f"(vertexX));
#endif
        coefficientY = (float)normalByte * scale;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(vertex) : "0"(vertex), "f"(coefficientY));
#endif
        vertex++;
        coefficient = *vertex;
        normalByte = normal[1];
        viewY = viewY - coefficient;
        coefficient = (float)normalByte * scale;
        vertexZ = vertex[1];
        GROUP_HAZARD(coefficientY, vertexZ);
        planeY = viewY * coefficientY;
        viewY = view[1];
        viewY = viewY - vertexZ;
        GROUP_HAZARD(viewY, viewY);
        planeZ = viewY * coefficient;
        normalByte = normal[3];
        coefficient = (float)normalByte * scale;
        viewX = viewX - vertexX;
        GROUP_HAZARD(viewX, viewX);
        plane = viewX * coefficient;
        planeY = planeY + planeZ;
        plane = plane + planeY;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : : "f"(plane) : "$f0");
#endif
        zero = 0.0f;
        GROUP_HAZARD(zero, plane);
        rejected = -16;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(rejected) : "0"(rejected));
        /* Match total padding; compare/depth ordering remains under study. */
        __asm__("nop" : "=r"(depth), "=r"(view)
                : "0"(depth), "1"(view), "f"(plane), "f"(zero) : "memory");
#endif
        depth++;
        view--;
        if (!(plane >= zero)) {
            *stack++ = rejected;
            current = node->children;
            sibling = (u32)current >> 16;
            current &= 0xFFFF;
        } else {
            *stack++ = current;
            sibling = node->children;
            current = (u32)sibling >> 16;
            sibling &= 0xFFFF;
        }
        *stack++ = sibling;
unwind:
        if (current != 0) goto next_node;
        {
            GROUP_REG(s32, candidate, "$3");
            GROUP_REG(s32, candidateOffset, "$2");
            if (depth == 0) goto emit;
            stack -= 2;
            candidate = stack[0];
            current = stack[1];
            candidate *= 7;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : "=r"(candidate) : "0"(candidate));
#endif
            depth--;
            if (candidate >= 0) {
                candidateOffset = candidate * 4;
                node = (OffroadGroupRecord *)((u8 *)group + candidateOffset);
                *output++ = node;
                count++;
            }
        }
        goto unwind;
    }

emit:
    count--;
    remaining = count;
    if (count < 0) goto done;
    emitted = D_80096420;
    for (; remaining >= 0; remaining--) {
        GROUP_REG(s32, marker, "$3");
        GROUP_REG(s32, slot, "$3");
        GROUP_REG(s32, slotOffset, "$4");
        GROUP_REG(s32, descriptorOffset, "$2");
        GROUP_REG(s32 *, flag, "$5");
        GROUP_REG(void *, resource, "$5");
        GROUP_REG(u8 *, descriptor, "$6");
        GROUP_REG(float, height, "$f4");
        GROUP_REG(OffroadGroupTransform, transform, "$4");
        GROUP_REG(s32 *, flags, "$7");
        GROUP_REG(s32, seenValue, "$2");
        node = *emitted++;
        marker = node->marker;
        if ((u32)(marker + 4) >= 4) {
            GROUP_REG(OffroadGroupRecord *, face, "$5") = node;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : "=r"(face) : "0"(face));
#endif
            func_80013E7C(entity, face, D_800FE110);
            continue;
        }
        slot = ~marker;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(slot) : "0"(slot));
#endif
        flags = D_80103AC8;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(flags) : "0"(flags));
#endif
        /* Retail changes the owner even when this wheel is already visited. */
        slotOffset = slot * 4;
        flag = (s32 *)(slotOffset + (unsigned long)flags);
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(flag) : "0"(flag));
#endif
        entity = D_800903F8;
        if (*flag) continue;
        seenValue = 1;
#ifndef OFFROAD_HOST_TEST
        __asm__ volatile("" : "=r"(seenValue) : "0"(seenValue));
#endif
        *flag = seenValue;
        if (slot < 2) {
            slot += slotOffset;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : "=r"(slot) : "0"(slot));
#endif
            descriptorOffset = slot * 4;
            descriptor = entity + descriptorOffset;
            resource = D_8007F814;
            height = *(float *)(entity + 0x6C);
            transform = D_80105F70;
            descriptor += 0x80;
        } else {
            slot += slotOffset;
#ifndef OFFROAD_HOST_TEST
            __asm__ volatile("" : "=r"(slot) : "0"(slot));
#endif
            descriptorOffset = slot * 4;
            descriptor = entity + descriptorOffset;
            descriptor += 0x80;
            resource = D_8007F818;
            height = *(float *)(entity + 0x78);
            transform = D_801021C8;
        }
        func_80013908(height, resource, (OffroadProjectedRecord *)descriptor, transform, entity);
    }
done:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
