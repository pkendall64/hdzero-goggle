#include "ui/ui_style.h"
#include "../conf/ui.h"
#include "core/settings.h"

const lv_style_prop_t props[] = {LV_STYLE_BG_COLOR, 0};
lv_style_transition_dsc_t transition_dsc;

lv_style_t style_panel;
lv_style_t style_rootmenu;
lv_style_t style_submenu;
lv_style_t style_highlight_bg;
lv_style_t style_highlight_text;
lv_style_t style_subpage;
lv_style_t style_context;
lv_style_t style_silder_main;
lv_style_t style_silder_indicator;
lv_style_t style_silder_knob;
lv_style_t style_silder_pressed_color;
lv_style_t style_slider_main_row;
lv_style_t style_slider_main_edit;
lv_style_t style_slider_indicator_row;
lv_style_t style_slider_disabled;
lv_style_t style_row_text;
lv_style_t style_option;
lv_style_t style_option_current;
lv_style_t style_option_row;
lv_style_t style_option_row_current;
lv_style_t style_option_disabled;
lv_style_t style_scan;
lv_style_t style_select;
lv_style_t style_osd;
lv_style_t style_dropdown;
lv_style_t style_dropdown_base;
lv_style_t style_dropdown_row;
lv_style_t style_dropdown_list;
lv_style_t style_dropdown_list_current;
lv_style_t style_keyboard[KB_STYLE_COUNT];
lv_style_t style_pb, style_pb_dark;

static const uint32_t highlight_colors[SETTING_HIGHLIGHT_COUNT] = UI_HIGHLIGHT_COLORS;
static int current_highlight = SETTING_HIGHLIGHT_BLUE;

lv_color_t style_highlight_choice(int highlight) {
    return lv_color_hex(highlight_colors[highlight]);
}

lv_color_t style_highlight_color(void) {
    return style_highlight_choice(current_highlight);
}

lv_color_t style_confirm_color(void) {
    // A row waiting for confirmation has to differ from a row being edited.
    return lv_color_hex(current_highlight == SETTING_HIGHLIGHT_AMBER ? UI_COLOR_ERROR : UI_COLOR_CONFIRM);
}

void style_set_highlight(int highlight) {
    if (highlight < 0 || highlight >= SETTING_HIGHLIGHT_COUNT) {
        highlight = SETTING_HIGHLIGHT_BLUE;
    }
    current_highlight = highlight;

    const lv_color_t color = style_highlight_color();
    lv_style_set_bg_color(&style_highlight_bg, color);
    lv_style_set_text_color(&style_highlight_text, color);
    lv_style_set_bg_color(&style_silder_indicator, color);
    lv_style_set_text_color(&style_option_current, color);
    lv_style_set_bg_color(&style_dropdown_list_current, color);
    lv_style_set_border_color(&style_pb, color);
    lv_style_set_border_color(&style_keyboard[KB_STYLE_KEY], color);
    lv_obj_report_style_change(NULL);
}

// Lets a picture behind the panels shine through
void style_set_panel_over_image(void) {
    lv_style_set_bg_opa(&style_panel, UI_PANEL_IMAGE_OPA);
    lv_style_set_border_color(&style_panel, lv_color_hex(TEXT_COLOR_DISABLE));
    lv_obj_report_style_change(&style_panel);
}

int style_init(void) {
    lv_style_init(&style_panel);
    lv_style_set_bg_color(&style_panel, lv_color_hex(UI_COLOR_FLOAT));
    lv_style_set_bg_opa(&style_panel, LV_OPA_COVER);
    lv_style_set_border_color(&style_panel, lv_color_hex(UI_COLOR_FLOAT_BORDER));
    lv_style_set_border_width(&style_panel, UI_PANEL_BORDER);
    lv_style_set_radius(&style_panel, UI_PANEL_RADIUS);

    lv_style_reset(&style_rootmenu);
    lv_style_init(&style_rootmenu);
    lv_style_set_bg_color(&style_rootmenu, lv_color_hex(UI_COLOR_BG));
    lv_style_set_text_color(&style_rootmenu, lv_color_hex(TEXT_COLOR_DEFAULT));
    lv_style_set_pad_top(&style_rootmenu, 0);
    lv_style_set_pad_bottom(&style_rootmenu, 0);
    lv_style_set_pad_left(&style_rootmenu, 0);
    lv_style_set_pad_right(&style_rootmenu, 0);
    lv_style_set_radius(&style_rootmenu, 0);
    lv_style_set_border_width(&style_rootmenu, 0);
    lv_style_set_border_color(&style_rootmenu, lv_palette_main(LV_PALETTE_RED));

    lv_style_reset(&style_submenu);
    lv_style_init(&style_submenu);
    lv_style_set_bg_opa(&style_submenu, LV_OPA_TRANSP);
    lv_style_set_border_width(&style_submenu, 0);
    lv_style_set_text_color(&style_submenu, lv_color_hex(TEXT_COLOR_DEFAULT));
    lv_style_set_pad_top(&style_submenu, UI_STYLE_SUBMENU_PAD_TOP);
    lv_style_set_pad_bottom(&style_submenu, 0);
    lv_style_set_pad_left(&style_submenu, UI_STYLE_SUBMENU_PAD_LEFT);
    lv_style_set_pad_right(&style_submenu, 0);
    lv_style_set_radius(&style_submenu, 0);
    lv_style_set_align(&style_submenu, LV_ALIGN_TOP_LEFT);

    lv_style_reset(&style_pb);
    lv_style_init(&style_pb);
    lv_style_set_border_width(&style_pb, 3);
    lv_style_set_radius(&style_pb, 0);

    lv_style_reset(&style_pb_dark);
    lv_style_init(&style_pb_dark);
    lv_style_set_border_width(&style_pb_dark, 3);
    lv_style_set_border_color(&style_pb_dark, lv_color_hex(UI_COLOR_BG));
    lv_style_set_radius(&style_pb_dark, 0);

    lv_style_reset(&style_context);
    lv_style_init(&style_context);
    //    lv_style_set_border_color(&style_context, lv_palette_main(LV_PALETTE_GREEN));
    lv_style_set_border_width(&style_context, 0);
    lv_style_set_bg_opa(&style_context, LV_OPA_TRANSP);
    lv_style_set_text_color(&style_context, lv_color_hex(TEXT_COLOR_DEFAULT));
    lv_style_set_pad_top(&style_context, 0);
    lv_style_set_pad_bottom(&style_context, 0);
    lv_style_set_pad_left(&style_context, 0);
    lv_style_set_pad_right(&style_context, 0);
    lv_style_set_radius(&style_context, 0);

    lv_style_reset(&style_subpage);
    lv_style_init(&style_subpage);
    lv_style_set_bg_opa(&style_subpage, LV_OPA_TRANSP);
    lv_style_set_border_color(&style_subpage, lv_palette_main(LV_PALETTE_GREEN));
    lv_style_set_pad_top(&style_subpage, 0);
    lv_style_set_pad_bottom(&style_subpage, 0);
    lv_style_set_pad_left(&style_subpage, 0);
    lv_style_set_pad_right(&style_subpage, 0);
    lv_style_set_radius(&style_subpage, 0);

    lv_style_init(&style_highlight_bg);
    lv_style_set_bg_opa(&style_highlight_bg, LV_OPA_COVER);

    lv_style_init(&style_highlight_text);

    lv_style_reset(&style_silder_main);
    lv_style_init(&style_silder_main);
    lv_style_set_bg_opa(&style_silder_main, LV_OPA_COVER);
    lv_style_set_bg_color(&style_silder_main, lv_color_hex(UI_COLOR_PANEL));
    lv_style_set_radius(&style_silder_main, LV_RADIUS_CIRCLE);

    lv_style_reset(&style_silder_indicator);
    lv_style_init(&style_silder_indicator);
    lv_style_set_bg_opa(&style_silder_indicator, LV_OPA_COVER);
    lv_style_set_radius(&style_silder_indicator, LV_RADIUS_CIRCLE);

    lv_style_reset(&style_silder_knob);
    lv_style_init(&style_silder_knob);
    lv_style_set_bg_opa(&style_silder_knob, LV_OPA_COVER);
    lv_style_set_bg_color(&style_silder_knob, lv_color_hex(TEXT_COLOR_DEFAULT));
    lv_style_set_radius(&style_silder_knob, 0);
    lv_style_set_pad_top(&style_silder_knob, 20);    /*Makes the knob larger*/
    lv_style_set_pad_bottom(&style_silder_knob, 20); /*Makes the knob larger*/
    lv_style_set_pad_left(&style_silder_knob, 2);    /*Makes the knob larger*/
    lv_style_set_pad_right(&style_silder_knob, 2);   /*Makes the knob larger*/

    lv_style_reset(&style_silder_pressed_color);
    lv_style_init(&style_silder_pressed_color);
    lv_style_set_bg_color(&style_silder_pressed_color, lv_palette_darken(LV_PALETTE_CYAN, 2));

    lv_style_init(&style_slider_main_row);
    lv_style_set_bg_color(&style_slider_main_row, lv_color_hex(UI_COLOR_BAR_TRACK));

    lv_style_init(&style_slider_main_edit);
    lv_style_set_bg_color(&style_slider_main_edit, lv_color_hex(UI_COLOR_BAR_TEXT));
    lv_style_set_bg_opa(&style_slider_main_edit, LV_OPA_30);

    lv_style_init(&style_slider_indicator_row);
    lv_style_set_bg_color(&style_slider_indicator_row, lv_color_hex(UI_COLOR_BAR_TEXT));

    lv_style_init(&style_slider_disabled);
    lv_style_set_bg_color(&style_slider_disabled, lv_color_hex(TEXT_COLOR_DISABLE));

    lv_style_init(&style_row_text);
    lv_style_set_text_color(&style_row_text, lv_color_hex(UI_COLOR_BAR_TEXT));

    // The choices of a setting: plain text, with a chip behind the current one
    lv_style_init(&style_option);
    lv_style_set_text_color(&style_option, lv_color_hex(TEXT_COLOR_DIM));
    lv_style_set_radius(&style_option, UI_OPTION_RADIUS);

    lv_style_init(&style_option_current);
    lv_style_set_bg_opa(&style_option_current, LV_OPA_COVER);
    lv_style_set_bg_color(&style_option_current, lv_color_hex(UI_COLOR_PANEL));

    lv_style_init(&style_option_row);
    lv_style_set_text_color(&style_option_row, lv_color_hex(UI_COLOR_BAR_TEXT_DIM));

    lv_style_init(&style_option_row_current);
    lv_style_set_bg_color(&style_option_row_current, lv_color_hex(UI_COLOR_BAR_TEXT));
    lv_style_set_text_color(&style_option_row_current, lv_color_hex(TEXT_COLOR_DEFAULT));

    lv_style_init(&style_option_disabled);
    lv_style_set_bg_opa(&style_option_disabled, LV_OPA_TRANSP);
    lv_style_set_text_color(&style_option_disabled, lv_color_hex(TEXT_COLOR_DISABLE));

    lv_style_reset(&style_scan);
    lv_style_init(&style_scan);
    lv_style_set_bg_color(&style_scan, lv_color_make(255, 0, 0));
    lv_style_set_border_width(&style_scan, 0);

    lv_style_reset(&style_select);
    lv_style_init(&style_select);
    lv_style_set_bg_color(&style_select, lv_color_hex(UI_COLOR_BAR));
    lv_style_set_bg_opa(&style_select, LV_OPA_COVER);
    lv_style_set_border_width(&style_select, 0);
    lv_style_set_radius(&style_select, UI_ROW_RADIUS);

    lv_style_reset(&style_osd);
    lv_style_init(&style_osd);
    lv_style_set_bg_color(&style_osd, lv_color_hex(0x7f7f7f));
    lv_style_set_border_width(&style_osd, 0);
    lv_style_set_radius(&style_osd, 0);

    // Added by pages to the drop-down that has the focus
    lv_style_reset(&style_dropdown);
    lv_style_init(&style_dropdown);
    lv_style_set_bg_color(&style_dropdown, lv_color_hex(UI_COLOR_BAR));
    lv_style_set_text_color(&style_dropdown, lv_color_hex(UI_COLOR_BAR_TEXT));

    lv_style_init(&style_dropdown_base);
    lv_style_set_bg_opa(&style_dropdown_base, LV_OPA_COVER);
    lv_style_set_bg_color(&style_dropdown_base, lv_color_hex(UI_COLOR_PANEL));
    lv_style_set_text_color(&style_dropdown_base, lv_color_hex(TEXT_COLOR_DEFAULT));
    lv_style_set_border_width(&style_dropdown_base, 0);
    lv_style_set_shadow_width(&style_dropdown_base, 0);
    lv_style_set_radius(&style_dropdown_base, UI_OPTION_RADIUS);

    lv_style_init(&style_dropdown_row);
    lv_style_set_bg_color(&style_dropdown_row, lv_color_hex(UI_COLOR_BAR_TEXT));
    lv_style_set_text_color(&style_dropdown_row, lv_color_hex(TEXT_COLOR_DEFAULT));

    lv_style_init(&style_dropdown_list);
    lv_style_set_bg_color(&style_dropdown_list, lv_color_hex(UI_COLOR_PANEL));
    lv_style_set_text_color(&style_dropdown_list, lv_color_hex(TEXT_COLOR_DEFAULT));
    lv_style_set_border_width(&style_dropdown_list, 0);
    lv_style_set_radius(&style_dropdown_list, UI_OPTION_RADIUS);
    // a gap to what is behind the list
    lv_style_set_outline_width(&style_dropdown_list, UI_OPTION_RADIUS);
    lv_style_set_outline_color(&style_dropdown_list, lv_color_black());

    lv_style_init(&style_dropdown_list_current);
    lv_style_set_bg_opa(&style_dropdown_list_current, LV_OPA_COVER);
    lv_style_set_text_color(&style_dropdown_list_current, lv_color_hex(UI_COLOR_BAR_TEXT));

    lv_style_reset(&style_keyboard[KB_STYLE_MAIN]);
    lv_style_init(&style_keyboard[KB_STYLE_MAIN]);
    lv_style_set_bg_color(&style_keyboard[KB_STYLE_MAIN], lv_color_hex(UI_STYLE_KEYBOARD_BG_COLOR));
    lv_style_set_text_color(&style_keyboard[KB_STYLE_MAIN], lv_color_hex(UI_STYLE_KEYBOARD_TEXT_COLOR));
    lv_style_set_border_width(&style_keyboard[KB_STYLE_MAIN], 0);
    lv_style_set_border_color(&style_keyboard[KB_STYLE_MAIN], lv_palette_main(LV_PALETTE_RED));

    lv_style_reset(&style_keyboard[KB_STYLE_KEY]);
    lv_style_init(&style_keyboard[KB_STYLE_KEY]);
    lv_style_set_bg_color(&style_keyboard[KB_STYLE_KEY], lv_color_hex(0x404040));
    lv_style_set_text_color(&style_keyboard[KB_STYLE_KEY], lv_color_hex(TEXT_COLOR_DEFAULT));
    lv_style_set_border_width(&style_keyboard[KB_STYLE_KEY], 2);

    lv_style_reset(&style_keyboard[KB_STYLE_TEXT]);
    lv_style_init(&style_keyboard[KB_STYLE_TEXT]);
    lv_style_set_bg_color(&style_keyboard[KB_STYLE_TEXT], lv_color_hex(0x404040));
    lv_style_set_text_align(&style_keyboard[KB_STYLE_TEXT], LV_TEXT_ALIGN_CENTER);
    lv_style_set_text_color(&style_keyboard[KB_STYLE_TEXT], lv_color_hex(TEXT_COLOR_DEFAULT));
    lv_style_set_border_width(&style_keyboard[KB_STYLE_TEXT], 0);
    lv_style_set_border_color(&style_keyboard[KB_STYLE_TEXT], lv_palette_main(LV_PALETTE_RED));
    lv_style_set_bg_opa(&style_keyboard[KB_STYLE_TEXT], LV_OPA_COVER);
    lv_style_set_radius(&style_keyboard[KB_STYLE_TEXT], 0);

    lv_style_reset(&style_keyboard[KB_STYLE_CURSOR]);
    lv_style_init(&style_keyboard[KB_STYLE_CURSOR]);
    lv_style_set_border_color(&style_keyboard[KB_STYLE_CURSOR], lv_color_hex(TEXT_COLOR_DEFAULT));

    style_set_highlight(g_setting.osd.highlight);

    return 0;
}
