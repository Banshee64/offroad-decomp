#include "offroad_scheduler_matching.h"
#include "offroad_projection.h"
void func_80013260(float height, float *position, float matrix[][4], int a, int b) {
    func_8001328C(height, position, matrix, a, b, 1);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
