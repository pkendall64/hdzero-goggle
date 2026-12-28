#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

// Channel tuner over the video. It follows channel_osd_mode.
void ui_tuner_update(void);

// Tells for a moment which channel was chosen
void ui_tuner_confirmed(bool vtx_switched);

#ifdef __cplusplus
}
#endif
