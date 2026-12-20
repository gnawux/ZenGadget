#pragma once

#include <stdbool.h>

typedef struct {
    int candidate;
    unsigned samples;
    bool inverted;
} orientation_t;

bool orientation_sample(orientation_t *state, float x_g, float y_g, float z_g);
void orientation_reset_candidate(orientation_t *state);
