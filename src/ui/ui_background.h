#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// A picture from the SD card behind the menu. Without one it stays black.
void ui_background_init(void);
bool ui_background_update(void); // true when a picture has been loaded

#ifdef __cplusplus
}
#endif
