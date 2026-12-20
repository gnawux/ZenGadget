#include "orientation.h"

#include <math.h>

enum { STABLE_SAMPLES = 5 };

void orientation_reset_candidate(orientation_t *state)
{
    state->candidate = 0;
    state->samples = 0;
}

bool orientation_sample(orientation_t *state, float x_g, float y_g, float z_g)
{
    float gravity = x_g * x_g + y_g * y_g + z_g * z_g;
    int direction = 0;
    if (gravity >= .75f * .75f && gravity <= 1.25f * 1.25f && fabsf(z_g) < .65f &&
        fabsf(x_g) >= .72f && fabsf(y_g) <= .42f) {
        direction = x_g > 0 ? 1 : -1;
    }
    if (!direction) {
        orientation_reset_candidate(state);
        return state->inverted;
    }
    if (state->candidate != direction) {
        state->candidate = direction;
        state->samples = 0;
    }
    if (state->samples < STABLE_SAMPLES && ++state->samples == STABLE_SAMPLES) {
        state->inverted = direction < 0;
    }
    return state->inverted;
}
