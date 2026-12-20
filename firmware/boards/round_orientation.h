#pragma once

#include <stdbool.h>
#include <stdint.h>

enum { ROUND_STABLE_SAMPLES = 6 };

typedef struct {
    int32_t angles[ROUND_STABLE_SAMPLES];
    unsigned samples;
    unsigned next;
} round_orientation_t;

bool round_orientation_sample(round_orientation_t *state, float x_g, float y_g, float z_g,
                              int32_t displayed, int32_t *target);
