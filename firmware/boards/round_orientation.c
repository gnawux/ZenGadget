#include "round_orientation.h"

#include <math.h>
#include <stdlib.h>

enum {
    FULL_TURN = 3600, HALF_TURN = 1800,
    CLOCK_STEP = 300,
    SWITCH_ANGLE = CLOCK_STEP / 2 + 30,
    STABLE_BAND = 30,
};

static int32_t wrap_angle(int32_t angle)
{
    if (angle >= HALF_TURN) return angle - FULL_TURN;
    if (angle < -HALF_TURN) return angle + FULL_TURN;
    return angle;
}

bool round_orientation_sample(round_orientation_t *state, float x_g, float y_g, float z_g,
                              int32_t displayed, int32_t *target)
{
    float plane = x_g * x_g + y_g * y_g;
    float magnitude = plane + z_g * z_g;
    if (magnitude < .75f * .75f || magnitude > 1.25f * 1.25f || plane < .55f * .55f) {
        state->samples = 0;
        return false;
    }

    int32_t angle = wrap_angle(lroundf(atan2f(-y_g, x_g) * (1800.0f / 3.14159265f)));
    state->angles[state->next] = angle;
    state->next = (state->next + 1) % ROUND_STABLE_SAMPLES;
    if (state->samples < ROUND_STABLE_SAMPLES) ++state->samples;
    if (state->samples < ROUND_STABLE_SAMPLES) return false;

    int32_t offset_total = 0;
    for (unsigned i = 0; i < ROUND_STABLE_SAMPLES; ++i) {
        int32_t offset = wrap_angle(state->angles[i] - angle);
        if (abs(offset) > STABLE_BAND) return false;
        offset_total += offset;
    }
    int32_t stable = wrap_angle(angle + offset_total / ROUND_STABLE_SAMPLES);
    if (abs(wrap_angle(stable - displayed)) < SWITCH_ANGLE) return false;

    int32_t half_step = stable < 0 ? -CLOCK_STEP / 2 : CLOCK_STEP / 2;
    *target = wrap_angle(((stable + half_step) / CLOCK_STEP) * CLOCK_STEP);
    return true;
}
