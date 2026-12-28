#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// Keeps track of the most recent frame so that a script can save it.
void emu_script_frame(const void *pixels, int width, int height, int stride);

// Runs the script named by the HDZ_EMU_SCRIPT environment variable, if set.
void emu_script_start(void);

#ifdef __cplusplus
}
#endif
