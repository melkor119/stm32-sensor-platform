#pragma once

#include <stdbool.h>

typedef enum { MODE_COMPASS, MODE_LEVEL, MODE_MANUAL } tilt_mode;

extern tilt_mode g_mode;
extern bool      g_stream;