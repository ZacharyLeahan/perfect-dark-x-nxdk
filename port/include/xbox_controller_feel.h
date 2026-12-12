#ifndef XBOX_CONTROLLER_FEEL_H
#define XBOX_CONTROLLER_FEEL_H
#include <math.h>
/* Adapted from ZacharyLeahan/goldeneye-pc-port-the-finals,
 * mods/the-finals/precision-aim.h (reference revision recorded in docs).
 * Keep this independent of SDL/game state for deterministic response tests. */
struct xboxlookstate {
    float boost;
    int direction;
};
static inline void xboxStickRadial(int rawx, int rawy, float *x, float *y)
{
    float length = sqrtf((float)rawx * rawx + (float)rawy * rawy);
    float strength = length > 4000.f ? fminf(1.f, (length - 4000.f) / 28767.f) : 0.f;
    *x = length > 0.f ? rawx / length * strength : 0.f;
    *y = length > 0.f ? rawy / length * strength : 0.f;
}
static inline void xboxLookResponse(struct xboxlookstate *state, int rawx, int rawy, float fov, float dt,
                                    int ads, float *yaw, float *pitch)
{
    float x, y;
    xboxStickRadial(rawx, rawy, &x, &y);
    float focal = tanf(fov * 0.00872664626f) / 0.57735026919f;
    float gain = focal * (ads ? .60f : 1.f);
    *yaw = x * fabsf(x) * 200.f * gain;
    *pitch = y * fabsf(y) * 170.f * gain;
    int direction = rawx > 0 ? 1 : rawx < 0 ? -1 : 0;
    if (!ads && fabsf((float)rawx) / 32767.f > .95f && dt > 0.f) {
        if (state->direction != direction)
            state->boost = 0.f;
        state->direction = direction;
        float a = state->boost, b = fminf(.5f, a + dt);
        float area = (b * b - a * a) + fmaxf(0.f, dt - (b - a));
        *yaw += direction * 220.f * area / dt * focal;
        state->boost = b;
    } else {
        state->boost = 0.f;
        state->direction = 0;
    }
}
#endif
