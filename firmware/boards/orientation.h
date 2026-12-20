#pragma once

typedef enum {
    ORIENTATION_1_8_V2,
    ORIENTATION_2_16,
} orientation_mount_t;

enum { ORIENTATION_STABLE_SAMPLES = 5 };

typedef struct {
    int candidate;
    unsigned samples;
    unsigned turns;
} orientation_t;

unsigned orientation_sample(orientation_t *state, orientation_mount_t mount, float x_g, float y_g, float z_g);
void orientation_reset_candidate(orientation_t *state);
