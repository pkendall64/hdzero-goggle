#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

#include <lvgl/lvgl.h>

#define OVERLAY_BOX_RADIUS 10 // of the boxes in a panel

// Panels that are drawn over the video. The screen is 1080p or 720p there,
// depending on the video, so sizes are given for 1080p and converted.

bool overlay_is_fhd(void);
lv_coord_t overlay_px(int px);
const lv_font_t *overlay_font(int size); // 24, 28 or 32

// A hidden panel of the given width, in the middle of the screen
lv_obj_t *overlay_create_panel(int width, int pad);
void overlay_show(lv_obj_t *panel, bool visible);

// Position in converted pixels, without the overscan of the draw buffer
void overlay_place(lv_obj_t *panel, lv_coord_t x, lv_coord_t bottom);
lv_coord_t overlay_width(void);
lv_coord_t overlay_height(void);

#ifdef __cplusplus
}
#endif
