#pragma once

#include <stdbool.h>

void board_start_prism_controls(void (*tap)(void), void (*button_action)(bool held));
