#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl/lvgl.h"

enum KB_STYLE {
    KB_STYLE_MAIN = 0,
    KB_STYLE_KEY,
    KB_STYLE_TEXT,
    KB_STYLE_CURSOR,

    KB_STYLE_COUNT
};

extern lv_style_t style_panel; // floating panel of the menu
extern lv_style_t style_rootmenu;
extern lv_style_t style_submenu;
extern lv_style_t style_highlight_bg;
extern lv_style_t style_highlight_text;
extern lv_style_t style_subpage;
extern lv_style_t style_context;
extern lv_style_t style_silder_main;
extern lv_style_t style_silder_indicator;
extern lv_style_t style_silder_knob;
extern lv_style_t style_silder_pressed_color;
extern lv_style_t style_slider_main_row;
extern lv_style_t style_slider_main_edit;
extern lv_style_t style_slider_indicator_row;
extern lv_style_t style_slider_disabled;
extern lv_style_t style_row_text;
extern lv_style_t style_option;
extern lv_style_t style_option_current;
extern lv_style_t style_option_row;
extern lv_style_t style_option_row_current;
extern lv_style_t style_option_disabled;
extern lv_style_t style_scan;
extern lv_style_t style_select;
extern lv_style_t style_dropdown;
extern lv_style_t style_dropdown_base;
extern lv_style_t style_dropdown_row;
extern lv_style_t style_dropdown_list;
extern lv_style_t style_dropdown_list_current;
extern lv_style_t style_keyboard[KB_STYLE_COUNT];
extern lv_style_t style_pb, style_pb_dark;

int style_init(void);
void style_set_panel_over_image(void);

// The highlight color marks the current value, and a row that is being edited.
void style_set_highlight(int highlight);
lv_color_t style_highlight_color(void);
lv_color_t style_highlight_choice(int highlight);
lv_color_t style_confirm_color(void);

#ifdef __cplusplus
}
#endif
