#include "orientation.h"

#include <math.h>

void orientation_reset_candidate(orientation_t *state)
{
    state->candidate = -1;
    state->samples = 0;
}

unsigned orientation_sample(orientation_t *state, orientation_mount_t mount, float x_g, float y_g, float z_g)
{
    float gravity = x_g * x_g + y_g * y_g + z_g * z_g;
    int requested = -1;
    if (gravity >= .75f * .75f && gravity <= 1.25f * 1.25f && fabsf(z_g) < .65f) {
        if (fabsf(x_g) >= .72f && fabsf(y_g) <= .42f) {
            requested = mount == ORIENTATION_2_16 ? (x_g > 0 ? 3 : 1) : (x_g > 0 ? 0 : 2);
        } else if (mount == ORIENTATION_2_16 && fabsf(y_g) >= .72f && fabsf(x_g) <= .42f) {
            requested = y_g > 0 ? 0 : 2;
        }
    }
    if (requested < 0) {
        orientation_reset_candidate(state);
        return state->turns;
    }
    if (state->candidate != requested) {
        state->candidate = requested;
        state->samples = 0;
    }
    if (state->samples < ORIENTATION_STABLE_SAMPLES && ++state->samples == ORIENTATION_STABLE_SAMPLES) {
        state->turns = requested;
    }
    return state->turns;
}
