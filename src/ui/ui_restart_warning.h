#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Tells the user that the sensors do not work, and to restart the goggles
void ui_restart_warning_show(void);

// Returns whether the warning was shown. Call both with lvgl_mutex locked, or before the threads start.
bool ui_restart_warning_close(void);

#ifdef __cplusplus
}
#endif
