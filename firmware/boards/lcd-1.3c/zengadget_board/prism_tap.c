#include "prism_tap.h"

#include <math.h>

enum {
    TRIGGER_MG = 180,
    QUIET_MG = 130,
    QUIET_SAMPLES = 100 / PRISM_SAMPLE_MS,
    MAX_IMPACT_SAMPLES = 44 / PRISM_SAMPLE_MS,
    COOLDOWN_SAMPLES = (350 + PRISM_SAMPLE_MS - 1) / PRISM_SAMPLE_MS,
};

bool prism_tap_sample(prism_tap_t *state, float x_mg, float y_mg, float z_mg, float *peak_mg)
{
    const float sample[] = {x_mg, y_mg, z_mg};
    float energy = 0;
    for (unsigned axis = 0; axis < 3; ++axis) {
        if (!state->initialized) state->gravity[axis] = sample[axis];
        float delta = sample[axis] - state->gravity[axis];
        state->gravity[axis] += delta / 64;
        energy += delta * delta;
    }
    state->initialized = true;
    bool quiet = energy < QUIET_MG * QUIET_MG;
    if (state->cooldown) --state->cooldown;

    if (state->impact) {
        if (quiet) {
            *peak_mg = sqrtf(state->peak);
            state->impact = 0;
            state->quiet = 0;
            state->cooldown = COOLDOWN_SAMPLES;
            return true;
        }
        state->peak = fmaxf(state->peak, energy);
        if (++state->impact > MAX_IMPACT_SAMPLES) state->impact = 0;
    } else if (!state->cooldown && state->quiet >= QUIET_SAMPLES && energy >= TRIGGER_MG * TRIGGER_MG) {
        state->impact = 1;
        state->peak = energy;
    }
    if (!quiet) state->quiet = 0;
    else if (state->quiet < QUIET_SAMPLES) ++state->quiet;
    return false;
}
