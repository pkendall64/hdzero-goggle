#include "page_common.h"

#include <stdio.h>
#include <stdlib.h>

#include "../conf/ui.h"

#include "lang/language.h"
#include "ui/ui_attribute.h"

///////////////////////////////////////////////////////////////////////////////
bool g_sdcard_enable = false;
bool g_sdcard_ready = false;
bool g_sdcard_det_req = false;
bool g_autoscan_exit = true;
bool g_scanning = false;
bool g_latency_locked = false;
source_info_t g_source_info;

/////////////////////////////////////////////////////////////////////////////

lv_obj_t *create_page_title(lv_obj_t *parent, const char *name) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, _lang(name));
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_obj_set_size(label, lv_pct(100), UI_PAGE_TITLE_HEIGHT);
    lv_obj_set_style_text_font(label, UI_PAGE_TITLE_FONT, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(TEXT_COLOR_DEFAULT), 0);
    lv_obj_set_style_pad_left(label, UI_PAGE_TITLE_PAD, 0);
    return label;
}

// A line of text at the right end of the title, for the state of the page
lv_obj_t *create_page_aside(lv_obj_t *title) {
    const lv_font_t *title_font = UI_PAGE_TITLE_FONT;
    const lv_font_t *font = UI_PAGE_ASIDE_FONT;
    const lv_coord_t baseline = title_font->line_height - title_font->base_line;

    lv_obj_t *label = lv_label_create(title);
    lv_label_set_text(label, "");
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(TEXT_COLOR_DIM), 0);
    lv_obj_align(label, LV_ALIGN_TOP_RIGHT, -UI_ROW_PAD, baseline - (font->line_height - font->base_line));
    return label;
}

void create_select_item(panel_arr_t *arr, lv_obj_t *parent) {
    int i;
    for (i = 0; i < MAX_PANELS; ++i) {
        arr->panel[i] = lv_obj_create(parent);
        lv_obj_clear_flag(arr->panel[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(arr->panel[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(arr->panel[i], FLAG_SELECTABLE | FLAG_ROW_BAR);
        lv_obj_add_style(arr->panel[i], &style_select, LV_PART_MAIN);
        lv_obj_set_grid_cell(arr->panel[i], LV_GRID_ALIGN_STRETCH, 0, 6,
                             LV_GRID_ALIGN_STRETCH, i, 1);
    }
}

static bool row_bar_covers(lv_obj_t *bar, lv_obj_t *obj) {
    const int first = lv_obj_get_style_grid_cell_row_pos(bar, LV_PART_MAIN);
    const int count = lv_obj_get_style_grid_cell_row_span(bar, LV_PART_MAIN);
    const int row = lv_obj_get_style_grid_cell_row_pos(obj, LV_PART_MAIN);
    return row >= first && row < first + count;
}

// The visible bar behind an object, or NULL if its row is not selected.
static lv_obj_t *row_bar_find(lv_obj_t *obj) {
    lv_obj_t *parent = lv_obj_get_parent(obj);
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(parent); i++) {
        lv_obj_t *bar = lv_obj_get_child(parent, i);
        if (lv_obj_has_flag(bar, FLAG_ROW_BAR) && !lv_obj_has_flag(bar, LV_OBJ_FLAG_HIDDEN) && row_bar_covers(bar, obj)) {
            return bar;
        }
    }
    return NULL;
}

static void row_bar_reset_color(lv_obj_t *bar) {
    lv_obj_clear_flag(bar, FLAG_ROW_CONFIRM);
    lv_obj_remove_local_style_prop(bar, LV_STYLE_BG_COLOR, LV_PART_MAIN);
}

static void row_set_state(lv_obj_t *obj, bool selected) {
    if (selected) {
        lv_obj_add_state(obj, STATE_ROW);
    } else {
        lv_obj_clear_state(obj, STATE_ROW);
    }
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(obj); i++) {
        row_set_state(lv_obj_get_child(obj, i), selected);
    }
}

// Shows or hides the bar of a row, and recolors everything on it to match.
void row_bar_show(lv_obj_t *bar, bool visible) {
    if (visible != lv_obj_has_flag(bar, LV_OBJ_FLAG_HIDDEN)) {
        return;
    }

    row_bar_reset_color(bar);
    if (visible) {
        lv_obj_clear_flag(bar, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(bar, LV_OBJ_FLAG_HIDDEN);
    }

    lv_obj_t *parent = lv_obj_get_parent(bar);
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(parent); i++) {
        lv_obj_t *obj = lv_obj_get_child(parent, i);
        if (lv_obj_has_flag(obj, FLAG_ROW_BAR) || !row_bar_covers(bar, obj)) {
            continue;
        }
        if (lv_obj_check_type(obj, &lv_label_class)) {
            lv_obj_remove_style(obj, &style_row_text, STATE_ROW);
            lv_obj_add_style(obj, &style_row_text, STATE_ROW);
        }
        row_set_state(obj, visible);
    }
}

void set_select_item(const panel_arr_t *arr, int row) {
    // Hide first: a bar can cover a row that has a bar of its own.
    for (int i = 0; i < MAX_PANELS; ++i) {
        if (i != row) {
            row_bar_show(arr->panel[i], false);
        }
    }

    if (row >= 0 && row < MAX_PANELS) {
        row_bar_show(arr->panel[row], true);
    }
}

// Sets the text of a label along with the color that goes with it. On the
// selected row the color goes on the bar, to keep the text readable.
void row_set_message(lv_obj_t *label, row_tone_t tone, const char *text) {
    lv_obj_t *bar = row_bar_find(label);
    lv_color_t color = lv_color_hex(TEXT_COLOR_DEFAULT);

    if (tone == ROW_TONE_CONFIRM || tone == ROW_TONE_PENDING) {
        color = style_confirm_color();
    } else if (tone == ROW_TONE_WARN) {
        color = lv_color_hex(UI_COLOR_ERROR);
    } else if (tone == ROW_TONE_SUCCESS) {
        color = lv_color_hex(UI_COLOR_SUCCESS);
    }

    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, color, 0);
    if (bar) {
        if (tone == ROW_TONE_NONE || tone == ROW_TONE_PENDING) {
            row_bar_reset_color(bar);
        } else {
            if (tone == ROW_TONE_CONFIRM) {
                lv_obj_add_flag(bar, FLAG_ROW_CONFIRM);
            } else {
                lv_obj_clear_flag(bar, FLAG_ROW_CONFIRM);
            }
            lv_obj_set_style_bg_color(bar, color, 0);
        }
    }
}

// True while the dial adjusts a slider or moves through an open list
bool rows_are_editing(const panel_arr_t *arr) {
    lv_obj_t *parent = arr->panel[0] ? lv_obj_get_parent(arr->panel[0]) : NULL;
    for (uint32_t i = 0; parent && i < lv_obj_get_child_cnt(parent); i++) {
        lv_obj_t *obj = lv_obj_get_child(parent, i);
        if (lv_obj_has_state(obj, STATE_EDIT) ||
            (lv_obj_check_type(obj, &lv_dropdown_class) && lv_dropdown_is_open(obj))) {
            return true;
        }
    }
    return false;
}

// Marks a slider, and the row it is on, as being adjusted with the dial.
void slider_set_editing(slider_group_t *slider_group, bool editing) {
    lv_obj_t *bar = row_bar_find(slider_group->slider);

    if (editing) {
        lv_obj_add_state(slider_group->slider, STATE_EDIT);
    } else {
        lv_obj_clear_state(slider_group->slider, STATE_EDIT);
    }
    if (bar) {
        if (editing) {
            lv_obj_set_style_bg_color(bar, style_highlight_color(), 0);
        } else {
            row_bar_reset_color(bar);
        }
    }
}

lv_obj_t *create_msgbox_item(const char *title, const char *message) {
    lv_obj_t *msgbox = lv_msgbox_create(lv_scr_act(), title, message, NULL, false);
    lv_obj_set_width(msgbox, UI_PAGE_MSG_BOX_SIZE);
    lv_obj_center(msgbox);

    lv_obj_set_style_bg_color(msgbox, lv_color_hex(UI_COLOR_PANEL), 0);
    lv_obj_set_style_radius(msgbox, UI_ROW_RADIUS, 0);

    lv_obj_set_style_text_color(lv_msgbox_get_title(msgbox), lv_color_hex(TEXT_COLOR_DEFAULT), 0);
    lv_obj_set_style_text_color(lv_msgbox_get_text(msgbox), lv_color_hex(TEXT_COLOR_DIM), 0);
    lv_obj_set_style_border_width(msgbox, 0, 0);

    return msgbox;
}

lv_obj_t *create_label_item_compact(lv_obj_t *parent, const char *name, int col, int row, int cols, int height, lv_text_align_t text_align, lv_grid_align_t col_align, const lv_font_t *font) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, name);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_align(label, text_align, 0);
    lv_obj_set_style_pad_top(label, (height - lv_font_get_line_height(font)) >> 1, 0);
    lv_label_set_long_mode(label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_size(label, UI_PAGE_LABEL_COMPACT_SIZE(cols), height);

    lv_label_set_recolor(label, true);
    lv_obj_set_style_text_color(label, lv_color_hex(TEXT_COLOR_DISABLE), STATE_DISABLED);

    lv_obj_set_grid_cell(label, col_align, col, cols,
                         LV_GRID_ALIGN_CENTER, row, 1);
    return label;
}

lv_obj_t *create_label_item(lv_obj_t *parent, const char *name, int col, int row, int cols) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, name);
    lv_obj_set_style_text_font(label, UI_PAGE_TEXT_FONT, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_pad_top(label, UI_PAGE_TEXT_PAD, 0);
    lv_label_set_long_mode(label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_size(label, UI_PAGE_LABEL_SIZE(cols));

    lv_label_set_recolor(label, true);
    lv_obj_set_style_text_color(label, lv_color_hex(TEXT_COLOR_DEFAULT), 0);
    lv_obj_set_style_text_color(label, lv_color_hex(TEXT_COLOR_DISABLE), STATE_DISABLED);

    lv_obj_set_grid_cell(label, LV_GRID_ALIGN_START, col, cols,
                         LV_GRID_ALIGN_CENTER, row, 1);
    return label;
}

// The value or the state of a row, at its right end
lv_obj_t *create_value_item(lv_obj_t *parent, const char *text, int row) {
    lv_obj_t *label = create_label_item(parent, text, 2, row, 4);
    lv_label_set_recolor(label, false);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_pad_right(label, UI_ROW_PAD, 0);
    lv_obj_set_grid_cell(label, LV_GRID_ALIGN_STRETCH, 2, 4,
                         LV_GRID_ALIGN_CENTER, row, 1);
    return label;
}

// An explanation below the rows
lv_obj_t *create_note_item(lv_obj_t *parent, const char *text, int row) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(label, UI_PAGE_NOTE_WIDTH);
    lv_obj_set_style_text_font(label, UI_PAGE_NOTE_FONT, 0);
    lv_obj_set_style_text_line_space(label, UI_PAGE_NOTE_LINE_SPACE, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(TEXT_COLOR_DIM), 0);
    lv_obj_set_style_pad_top(label, UI_PAGE_TEXT_PAD, 0);
    lv_obj_set_grid_cell(label, LV_GRID_ALIGN_START, 1, 5,
                         LV_GRID_ALIGN_START, row, 1);
    return label;
}

static void create_slider_style(lv_obj_t *slider) {
    lv_obj_remove_style_all(slider);
    lv_obj_add_style(slider, &style_silder_main, LV_PART_MAIN);
    lv_obj_add_style(slider, &style_slider_main_row, LV_PART_MAIN | STATE_ROW);
    lv_obj_add_style(slider, &style_slider_main_edit, LV_PART_MAIN | STATE_EDIT);
    lv_obj_add_style(slider, &style_silder_indicator, LV_PART_INDICATOR);
    lv_obj_add_style(slider, &style_slider_indicator_row, LV_PART_INDICATOR | STATE_ROW);
    lv_obj_add_style(slider, &style_slider_disabled, LV_PART_INDICATOR | STATE_DISABLED);
}

void create_slider_item_compact(slider_group_t *slider_group, lv_obj_t *parent, const char *name, int range, int default_value, int row, const lv_font_t *font) {
    slider_group->name = lv_label_create(parent);
    lv_label_set_text(slider_group->name, name);
    lv_obj_set_style_text_font(slider_group->name, font, 0);
    lv_obj_set_style_text_align(slider_group->name, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_pad_top(slider_group->name, lv_font_get_line_height(font) >> 1, 0);
    lv_label_set_long_mode(slider_group->name, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_size(slider_group->name, UI_PAGE_SLIDER_COMPACT_SIZE);
    lv_obj_set_grid_cell(slider_group->name, LV_GRID_ALIGN_START, 1, 1,
                         LV_GRID_ALIGN_CENTER, row, 1);
    lv_obj_set_style_text_color(slider_group->name, lv_color_hex(TEXT_COLOR_DISABLE), STATE_DISABLED);

    slider_group->slider = lv_slider_create(parent);

    create_slider_style(slider_group->slider);
    lv_obj_set_size(slider_group->slider, 0, UI_SLIDER_COMPACT);
    lv_slider_set_range(slider_group->slider, 0, range);
    lv_slider_set_value(slider_group->slider, default_value, LV_ANIM_OFF);
    lv_obj_set_grid_cell(slider_group->slider, LV_GRID_ALIGN_STRETCH, 2, 2,
                         LV_GRID_ALIGN_CENTER, row, 1);

    slider_group->label = lv_label_create(parent);
    char buf[25];
    memset(buf, 0, sizeof(buf));
    snprintf(buf, sizeof(buf), "%d", default_value);
    lv_label_set_text(slider_group->label, buf);
    lv_obj_set_style_text_font(slider_group->label, font, 0);
    lv_obj_set_style_text_align(slider_group->label, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_pad_top(slider_group->label, lv_font_get_line_height(font) >> 1, 0);
    lv_label_set_long_mode(slider_group->label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_size(slider_group->label, UI_PAGE_SLIDER_COMPACT_GROUP_SIZE);
    lv_obj_set_grid_cell(slider_group->label, LV_GRID_ALIGN_START, 4, 1,
                         LV_GRID_ALIGN_CENTER, row, 1);
    lv_obj_set_style_text_color(slider_group->label, lv_color_hex(TEXT_COLOR_DISABLE), STATE_DISABLED);
}

void create_slider_item(slider_group_t *slider_group, lv_obj_t *parent, const char *name, int range, int default_value, int row) {
    slider_group->name = lv_label_create(parent);
    lv_label_set_text(slider_group->name, name);
    lv_obj_set_style_text_font(slider_group->name, UI_PAGE_TEXT_FONT, 0);
    lv_obj_set_style_text_align(slider_group->name, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_pad_top(slider_group->name, UI_PAGE_TEXT_PAD, 0);
    lv_label_set_long_mode(slider_group->name, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_size(slider_group->name, UI_PAGE_SLIDER_SIZE);
    lv_obj_set_grid_cell(slider_group->name, LV_GRID_ALIGN_START, 1, 2,
                         LV_GRID_ALIGN_CENTER, row, 1);
    lv_obj_set_style_text_color(slider_group->name, lv_color_hex(TEXT_COLOR_DEFAULT), 0);
    lv_obj_set_style_text_color(slider_group->name, lv_color_hex(TEXT_COLOR_DISABLE), STATE_DISABLED);

    slider_group->slider = lv_slider_create(parent);

    create_slider_style(slider_group->slider);
    lv_obj_set_size(slider_group->slider, UI_PAGE_SLIDER_RANGE_SIZE);
    lv_slider_set_range(slider_group->slider, 0, range);
    lv_slider_set_value(slider_group->slider, default_value, LV_ANIM_OFF);
    lv_obj_set_grid_cell(slider_group->slider, LV_GRID_ALIGN_STRETCH, 3, 2,
                         LV_GRID_ALIGN_CENTER, row, 1);

    slider_group->label = lv_label_create(parent);
    char buf[25];
    memset(buf, 0, sizeof(buf));
    snprintf(buf, sizeof(buf), "%d", default_value);
    lv_label_set_text(slider_group->label, buf);
    lv_obj_set_style_text_font(slider_group->label, UI_PAGE_TEXT_FONT, 0);
    lv_obj_set_style_text_align(slider_group->label, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_pad_right(slider_group->label, UI_ROW_PAD, 0);
    lv_obj_set_style_pad_top(slider_group->label, UI_PAGE_TEXT_PAD, 0);
    lv_label_set_long_mode(slider_group->label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_size(slider_group->label, UI_PAGE_SLIDER_GROUP_SIZE);
    lv_obj_set_grid_cell(slider_group->label, LV_GRID_ALIGN_END, 5, 1,
                         LV_GRID_ALIGN_CENTER, row, 1);
    lv_obj_set_style_text_color(slider_group->label, lv_color_hex(TEXT_COLOR_DEFAULT), 0);
    lv_obj_set_style_text_color(slider_group->label, lv_color_hex(TEXT_COLOR_DISABLE), STATE_DISABLED);
}

// A bar for the progress of a row. It is hidden until the work starts, usually
// while its row is selected, so it needs the colors for that as well.
lv_obj_t *create_progress_bar_item(lv_obj_t *parent, int row) {
    lv_obj_t *bar = lv_bar_create(parent);
    lv_obj_add_style(bar, &style_silder_main, LV_PART_MAIN);
    // a dark track, as the highlight color is hard to see on the light row
    lv_obj_set_style_bg_color(bar, lv_color_hex(UI_COLOR_BAR_TEXT), LV_PART_MAIN | STATE_ROW);
    lv_obj_set_style_pad_all(bar, UI_VERSION_PROGRESS_BAR_PAD, LV_PART_MAIN);
    lv_obj_add_style(bar, &style_silder_indicator, LV_PART_INDICATOR);
    lv_obj_set_size(bar, UI_VERSION_PROGRESS_BAR_SIZE);
    lv_obj_set_grid_cell(bar, LV_GRID_ALIGN_CENTER, 3, 3, LV_GRID_ALIGN_CENTER, row, 1);
    lv_obj_add_flag(bar, LV_OBJ_FLAG_HIDDEN);
    return bar;
}

void update_slider_item_with_value(slider_group_t *slider_group, int value) {
    char str[20];
    snprintf(str, sizeof(str), "%d", value);
    lv_slider_set_value(slider_group->slider, value, LV_ANIM_OFF);
    lv_label_set_text(slider_group->label, str);
}

void create_btn_item(lv_obj_t *parent, const char *name, int col, int row) {

    lv_obj_t *btn = lv_btn_create(parent);

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, name);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_LEFT, 0);

    lv_obj_set_style_text_font(btn, UI_PAGE_TEXT_FONT, 0);
    lv_obj_set_style_text_align(btn, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_set_style_bg_color(btn, lv_color_hex(TEXT_COLOR_DISABLE), STATE_DISABLED);
    lv_obj_set_style_bg_opa(btn, 0x0, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_pad_top(btn, 0, 0);
    lv_obj_set_size(btn, UI_PAGE_BUTTON_SIZE);
    lv_obj_set_grid_cell(btn, LV_GRID_ALIGN_START, col, 1,
                         LV_GRID_ALIGN_CENTER, row, 1);
}

lv_obj_t *create_dropdown_item(lv_obj_t *parent, const char *options, int col, int row, int width, int height, int col_span, lv_grid_align_t column_align, const lv_font_t *font) {

    lv_obj_t *obj = lv_dropdown_create(parent);
    lv_dropdown_set_options(obj, options);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_pad_top(obj, (height - lv_font_get_line_height(font)) / 2, 0);
    lv_obj_set_style_pad_hor(obj, UI_OPTION_PAD, 0);
    lv_obj_set_size(obj, width, height);
    lv_obj_set_style_text_color(obj, lv_color_hex(TEXT_COLOR_DISABLE), STATE_DISABLED);
    lv_obj_add_style(obj, &style_dropdown_base, LV_PART_MAIN);
    lv_obj_add_style(obj, &style_dropdown_row, LV_PART_MAIN | STATE_ROW);

    lv_obj_t *list = lv_dropdown_get_list(obj);
    lv_obj_set_style_text_font(list, font, 0);
    lv_obj_add_style(list, &style_dropdown_list, LV_PART_MAIN);
    lv_obj_add_style(list, &style_dropdown_list_current, LV_PART_SELECTED | LV_STATE_CHECKED);

    lv_obj_set_grid_cell(obj, column_align, col, col_span, LV_GRID_ALIGN_CENTER, row, 1);

    return obj;
}

static lv_obj_t *create_option_box(lv_obj_t *parent, lv_flex_flow_t flow) {
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(box, flow);
    lv_obj_set_style_pad_column(box, UI_OPTION_GAP, 0);
    lv_obj_set_style_pad_row(box, UI_ROW_PAD - UI_OPTION_PAD, 0);
    return box;
}

// A container for the choices of a setting, at the right end of the row
static lv_obj_t *create_option_list(lv_obj_t *parent, int row, int row_span) {
    lv_obj_t *list = create_option_box(parent, row_span > 1 ? LV_FLEX_FLOW_COLUMN : LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(list, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_right(list, UI_ROW_PAD - UI_OPTION_PAD, 0);
    lv_obj_set_grid_cell(list, LV_GRID_ALIGN_END, 2, 4,
                         LV_GRID_ALIGN_CENTER, row, row_span);
    return list;
}

static void create_option(lv_obj_t *list, option_btn_t *option, const char *name, int height, const lv_font_t *font) {
    lv_obj_t *btn = lv_obj_create(list);
    lv_obj_remove_style_all(btn);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(btn, LV_SIZE_CONTENT, height);
    lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(btn, UI_OPTION_PAD, 0);
    lv_obj_set_style_pad_column(btn, UI_OPTION_GAP * 2, 0);
    lv_obj_set_style_text_font(btn, font, 0);
    lv_obj_add_style(btn, &style_option, 0);
    lv_obj_add_style(btn, &style_option_current, LV_STATE_CHECKED);
    lv_obj_add_style(btn, &style_option_disabled, STATE_DISABLED);
    lv_obj_add_style(btn, &style_option_row, STATE_ROW);
    lv_obj_add_style(btn, &style_option_row_current, STATE_ROW | LV_STATE_CHECKED);

    option->btn = btn;
    option->label = lv_label_create(btn);
    lv_label_set_text(option->label, name);
}

// Puts a dot of the given color in front of one of the choices.
void btn_group_set_dot(btn_group_t *btn_group, int index, lv_color_t color) {
    lv_obj_t *dot = lv_obj_create(btn_group->btn_a[index].btn);
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, UI_OPTION_DOT_SIZE, UI_OPTION_DOT_SIZE);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, color, 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_move_to_index(dot, 0);
}

void btn_group_set_sel(btn_group_t *btn_group, int sel) {
    // LOGI("set sel, valid=%d, sel=%d", btn_group->valid, sel);
    for (int i = 0; i < btn_group->valid; i++) {
        if (i == sel) {
            btn_group->current = sel;
            lv_obj_add_state(btn_group->btn_a[i].btn, LV_STATE_CHECKED);
        } else {
            lv_obj_clear_state(btn_group->btn_a[i].btn, LV_STATE_CHECKED);
        }
    }
}

int btn_group_get_sel(btn_group_t *btn_group) {
    return btn_group->current;
}

void btn_group_toggle_sel(btn_group_t *btn_group) {
    int sel = btn_group_get_sel(btn_group);
    int total = btn_group->valid;

    if (sel < total - 1) {
        sel++;
    } else {
        sel = 0;
    }
    btn_group_set_sel(btn_group, sel);
}

void create_btn_group_item_compact(btn_group_t *btn_group, lv_obj_t *parent, int count, const char *name, const char *name0, const char *name1, const char *name2, const char *name3, int row, int height, const lv_font_t *font) {
    if (count > 4)
        return;
    btn_group->valid = count;
    btn_group->current = 0;

    btn_group->label = lv_label_create(parent);
    lv_label_set_text(btn_group->label, name);
    lv_obj_set_style_text_font(btn_group->label, font, 0);
    lv_obj_set_style_text_align(btn_group->label, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_pad_top(btn_group->label, 10, 0);
    lv_label_set_long_mode(btn_group->label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_size(btn_group->label, UI_PAGE_BUTTON_COMPACT_SIZE, height);
    lv_obj_set_grid_cell(btn_group->label, LV_GRID_ALIGN_START, 1, 1,
                         LV_GRID_ALIGN_CENTER, row, 1);

    const char *names[] = {name0, name1, name2, name3};
    lv_obj_t *list = create_option_list(parent, row, 1);
    for (int i = 0; i < count; i++) {
        create_option(list, &btn_group->btn_a[i], names[i], lv_font_get_line_height(font) + 8, font);
    }

    btn_group_set_sel(btn_group, 0);
}

void create_btn_group_item(btn_group_t *btn_group, lv_obj_t *parent, int count, const char *name, const char *name0, const char *name1, const char *name2, const char *name3, int row) {
    if (count > 4)
        return;
    btn_group->valid = count;
    btn_group->current = 0;

    btn_group->label = lv_label_create(parent);
    lv_label_set_text(btn_group->label, name);
    lv_obj_set_style_text_font(btn_group->label, UI_PAGE_TEXT_FONT, 0);
    lv_obj_set_style_text_align(btn_group->label, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_pad_top(btn_group->label, UI_PAGE_TEXT_PAD, 0);
    lv_label_set_long_mode(btn_group->label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_size(btn_group->label, UI_PAGE_TEXT_SIZE);
    lv_obj_set_grid_cell(btn_group->label, LV_GRID_ALIGN_START, 1, 2,
                         LV_GRID_ALIGN_CENTER, row, 1);
    lv_obj_set_style_text_color(btn_group->label, lv_color_hex(TEXT_COLOR_DEFAULT), 0);
    lv_obj_set_style_text_color(btn_group->label, lv_color_hex(TEXT_COLOR_DISABLE), STATE_DISABLED);

    const char *names[] = {name0, name1, name2, name3};
    lv_obj_t *list = create_option_list(parent, row, 1);
    for (int i = 0; i < count; i++) {
        create_option(list, &btn_group->btn_a[i], names[i], UI_OPTION_HEIGHT, UI_PAGE_TEXT_FONT);
    }

    btn_group_set_sel(btn_group, 0);
}

void create_btn_group_item2(btn_group_t *btn_group, lv_obj_t *parent, int count, const char *name, const char *name0, const char *name1,
                            const char *name2, const char *name3, const char *name4, const char *name5, int row) {
    if (count > 6)
        return;
    btn_group->valid = count;
    btn_group->current = 0;

    btn_group->label = lv_label_create(parent);
    lv_label_set_text(btn_group->label, name);
    lv_obj_set_style_text_font(btn_group->label, UI_PAGE_TEXT_FONT, 0);
    lv_obj_set_style_text_align(btn_group->label, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_pad_top(btn_group->label, UI_PAGE_TEXT_PAD, 0);
    lv_label_set_long_mode(btn_group->label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_size(btn_group->label, UI_PAGE_TEXT_SIZE);
    lv_obj_set_grid_cell(btn_group->label, LV_GRID_ALIGN_START, 1, 2,
                         LV_GRID_ALIGN_CENTER, row, 1);
    lv_obj_set_style_text_color(btn_group->label, lv_color_hex(TEXT_COLOR_DEFAULT), 0);
    lv_obj_set_style_text_color(btn_group->label, lv_color_hex(TEXT_COLOR_DISABLE), STATE_DISABLED);

    // Up to three choices per line, over two rows
    const char *names[] = {name0, name1, name2, name3, name4, name5};
    lv_obj_t *list = create_option_list(parent, row, 2);
    lv_obj_t *line = NULL;
    for (int i = 0; i < count; i++) {
        if (i % 3 == 0) {
            line = create_option_box(list, LV_FLEX_FLOW_ROW);
        }
        create_option(line, &btn_group->btn_a[i], names[i], UI_OPTION_HEIGHT, UI_PAGE_TEXT_FONT);
    }

    btn_group_set_sel(btn_group, 0);
}

void slider_show(slider_group_t *slider_group, bool visible) {
    if (visible) {
        lv_obj_clear_flag(slider_group->slider, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(slider_group->name, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(slider_group->label, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(slider_group->slider, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(slider_group->name, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(slider_group->label, LV_OBJ_FLAG_HIDDEN);
    }
}

void slider_enable(slider_group_t *slider_group, bool enable) {
    if (enable) {
        lv_obj_clear_state(slider_group->slider, STATE_DISABLED);
        lv_obj_clear_state(slider_group->label, STATE_DISABLED);
        lv_obj_clear_state(slider_group->name, STATE_DISABLED);
    } else {
        lv_obj_add_state(slider_group->slider, STATE_DISABLED);
        lv_obj_add_state(slider_group->label, STATE_DISABLED);
        lv_obj_add_state(slider_group->name, STATE_DISABLED);
    }
}

void btn_group_show(btn_group_t *btn_group, bool visible) {
    for (int i = 0; i < btn_group->valid; ++i) {
        if (visible) {
            lv_obj_clear_flag(btn_group->btn_a[i].btn, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(btn_group->btn_a[i].btn, LV_OBJ_FLAG_HIDDEN);
        }
    }

    if (visible) {
        lv_obj_clear_flag(btn_group->label, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(btn_group->label, LV_OBJ_FLAG_HIDDEN);
    }
}

void btn_group_enable(btn_group_t *btn_group, bool enable) {
    for (int i = 0; i < btn_group->valid; ++i) {
        if (enable) {
            lv_obj_clear_state(btn_group->btn_a[i].btn, STATE_DISABLED);
        } else {
            lv_obj_add_state(btn_group->btn_a[i].btn, STATE_DISABLED);
        }
    }

    if (enable) {
        lv_obj_clear_state(btn_group->label, STATE_DISABLED);
    } else {
        lv_obj_add_state(btn_group->label, STATE_DISABLED);
    }
}
