#pragma once

#include <stdbool.h>

enum { PRISM_SAMPLE_MS = 4 };

typedef struct {
    float gravity[3];
    float peak;
    unsigned quiet;
    unsigned impact;
    unsigned cooldown;
    bool initialized;
} prism_tap_t;

bool prism_tap_sample(prism_tap_t *state, float x_mg, float y_mg, float z_mg, float *peak_mg);
