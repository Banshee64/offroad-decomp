/* kmc-flags: -g */
#include "offroad_object.h"

/* Grow a task context's x and z spin rates (+0x24, +0x2C) by factor / 10. */
void ObjSpinBoost(SceneTask *ctx, float factor)
{
    float scale = factor * 0.1f;

    ctx->spin[0] = scale * ctx->spin[0] + ctx->spin[0];
    ctx->spin[2] = scale * ctx->spin[2] + ctx->spin[2];
}
