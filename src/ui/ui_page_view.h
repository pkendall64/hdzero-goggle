#pragma once

#include <lvgl/lvgl.h>

/**
 * Shows a page smaller than it is, for the main menu. LVGL could scale the page
 * itself but redraws it for that every time, too slow for an animation.
 */
lv_obj_t *ui_page_view_create(lv_obj_t *parent, lv_obj_t *panel, lv_obj_t *page);
void ui_page_view_set_opa(lv_opa_t opa);

// Between these the page is not drawn again but shown as it was, for a slide
void ui_page_view_hold(void);
void ui_page_view_release(void);
