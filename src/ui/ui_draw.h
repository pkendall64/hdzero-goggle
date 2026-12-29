#pragma once

#include <lvgl/lvgl.h>

// Drawing in software, like LVGL, but with the common cases in NEON code
void ui_draw_init_ctx(lv_disp_drv_t *drv, lv_draw_ctx_t *draw_ctx);

// Mixes the color into the pixels
void ui_draw_fill_row(lv_color_t *dst, int count, lv_color_t color, lv_opa_t opa);

// Mixes in the pixels of src. Their unused byte is the alpha they are premultiplied with.
void ui_draw_blend_row(lv_color_t *dst, const lv_color_t *src, int count, lv_opa_t opa);
