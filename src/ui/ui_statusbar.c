#include "ui/ui_statusbar.h"

#include <stdio.h>
#include <string.h>

#include "../conf/ui.h"

#include "core/battery.h"
#include "core/common.hh"
#include "core/osd.h"
#include "driver/beep.h"
#include "lang/language.h"
#include "ui/page_common.h"
#include "ui/page_playback.h"
#include "ui/page_storage.h"
#include "ui/page_wifi.h"
#include "ui/ui_porting.h"
#include "ui/ui_style.h"
#include "util/sdcard.h"

///////////////////////////////////////////////////////////////////////////////
// local
static lv_obj_t *label_source;
static lv_obj_t *label_sdcard;
static lv_obj_t *label_elrs;
static lv_obj_t *label_wifi;
static lv_obj_t *label_battery;
static lv_obj_t *battery_body;
static lv_obj_t *battery_level;
static lv_obj_t *battery_tip;

// This runs in every pass of the main loop: only touch what has changed.
static void set_text(lv_obj_t *label, const char *text) {
    if (strcmp(lv_label_get_text(label), text) != 0) {
        lv_label_set_text(label, text);
    }
}

static void set_text_color(lv_obj_t *label, uint32_t hex) {
    const lv_color_t color = lv_color_hex(hex);
    if (lv_obj_get_style_text_color(label, 0).full != color.full) {
        lv_obj_set_style_text_color(label, color, 0);
    }
}

static lv_obj_t *create_box(lv_obj_t *parent, lv_coord_t width, lv_coord_t height) {
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, width, height);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    return box;
}

static lv_obj_t *create_row(lv_obj_t *parent, lv_coord_t gap) {
    lv_obj_t *row = create_box(parent, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, gap, 0);
    return row;
}

static lv_obj_t *create_label(lv_obj_t *parent, const lv_font_t *font, uint32_t color, const char *text) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    return label;
}

static void create_battery_icon(lv_obj_t *parent) {
    const lv_coord_t tip = UI_BATTERY_BORDER + 1;
    const lv_coord_t inset = UI_BATTERY_BORDER * 2;

    lv_obj_t *icon = create_box(parent, UI_BATTERY_WIDTH, UI_BATTERY_HEIGHT);

    battery_body = create_box(icon, UI_BATTERY_WIDTH - tip - 1, UI_BATTERY_HEIGHT);
    lv_obj_set_style_border_width(battery_body, UI_BATTERY_BORDER, 0);
    lv_obj_set_style_radius(battery_body, UI_BATTERY_BORDER + 1, 0);

    battery_level = create_box(icon, 0, UI_BATTERY_HEIGHT - inset * 2);
    lv_obj_set_pos(battery_level, inset, inset);
    lv_obj_set_style_bg_opa(battery_level, LV_OPA_COVER, 0);

    battery_tip = create_box(icon, tip, UI_BATTERY_HEIGHT / 3);
    lv_obj_align(battery_tip, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_bg_opa(battery_tip, LV_OPA_COVER, 0);
}

static void update_battery_icon(bool low) {
    static int last_width = -1;
    static bool last_low = false;

    // Empty at the voltage of the low battery warning, full at 4.2V per cell
    const int full_mv = 4200;
    const int range = LV_MAX(full_mv - g_setting.power.voltage, 1);
    const int above = battery_get_millivolts(true) - g_setting.power.voltage;
    const int max_width = UI_BATTERY_WIDTH - UI_BATTERY_BORDER * 5 - 2;
    const int width = LV_CLAMP(UI_BATTERY_BORDER, max_width * above / range, max_width);

    if (width != last_width) {
        last_width = width;
        lv_obj_set_width(battery_level, width);
    }

    static bool colored = false;
    if (!colored || low != last_low) {
        colored = true;
        last_low = low;
        const lv_color_t color = lv_color_hex(low ? UI_COLOR_ERROR : TEXT_COLOR_DEFAULT);
        lv_obj_set_style_border_color(battery_body, color, 0);
        lv_obj_set_style_bg_color(battery_level, color, 0);
        lv_obj_set_style_bg_color(battery_tip, color, 0);
    }
}

static void get_source_text(char *buf, int size) {
    switch (g_source_info.source) {
    case SOURCE_HDZERO:
        snprintf(buf, size, "HDZero %s", channel2str(1, g_setting.source.hdzero_band, g_setting.scan.channel & 0x7F));
        break;
    case SOURCE_HDMI_IN:
        snprintf(buf, size, "HDMI %s", _lang("In"));
        break;
    case SOURCE_AV_IN:
        snprintf(buf, size, "AV %s", _lang("In"));
        break;
    case SOURCE_AV_MODULE:
#if defined(HDZGOGGLE)
        snprintf(buf, size, "%s", _lang("Analog"));
#elif defined(HDZBOXPRO) || defined(HDZGOGGLE2)
        snprintf(buf, size, "%s %s", _lang("Analog"), channel2str(0, 0, g_setting.source.analog_channel));
#endif
        break;
    default:
        buf[0] = '\0';
        break;
    }
}

int statusbar_init(void) {
    lv_obj_t *bar = create_box(lv_scr_act(), UI_STATUS_BAR_SIZE);
    lv_obj_set_pos(bar, UI_STATUS_BAR_POSITION);
    lv_obj_add_style(bar, &style_panel, 0);
    lv_obj_set_style_pad_hor(bar, UI_PANEL_PAD - UI_PANEL_BORDER, 0);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *source = create_row(bar, UI_STATUS_BAR_ICON_GAP);
    lv_obj_t *dot = create_box(source, UI_STATUS_BAR_DOT_SIZE, UI_STATUS_BAR_DOT_SIZE);
    lv_obj_add_style(dot, &style_highlight_bg, 0);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    label_source = create_label(source, UI_STATUS_BAR_SOURCE_FONT, TEXT_COLOR_DEFAULT, "");

    lv_obj_t *status = create_row(bar, UI_STATUS_BAR_GAP);
    label_sdcard = create_label(status, UI_STATUS_BAR_FONT, TEXT_COLOR_DIM, _lang("Detecting"));
    if (g_setting.has_all_features) {
        label_elrs = create_label(status, UI_STATUS_BAR_FONT, TEXT_COLOR_DIM, "");
        label_wifi = create_label(status, UI_STATUS_BAR_FONT, TEXT_COLOR_DIM, "");
        // a network name can be long
        lv_label_set_long_mode(label_wifi, LV_LABEL_LONG_DOT);
        lv_obj_set_style_max_width(label_wifi, UI_STATUS_BAR_WIFI_MAX_WIDTH, 0);
        lv_obj_set_height(label_wifi, lv_font_get_line_height(UI_STATUS_BAR_FONT));
    }

    lv_obj_t *battery = create_row(status, UI_STATUS_BAR_ICON_GAP);
    create_battery_icon(battery);
    label_battery = create_label(battery, UI_STATUS_BAR_FONT, TEXT_COLOR_DEFAULT, "");

    return 0;
}

void statubar_update(void) {
    char buf[128];
    memset(buf, 0, sizeof(buf));

    // display battery voltage
    battery_get_voltage_str(buf);
    set_text(label_battery, buf);

    {
#define BEEP_INTERVAL 20
        static uint8_t beep_gap = 0;

        const bool low = battery_is_low();
        const setting_power_warning_type_t warning = g_setting.power.warning_type;
        const bool audible = warning == SETTING_POWER_WARNING_TYPE_BEEP || warning == SETTING_POWER_WARNING_TYPE_BOTH;
        const bool visual = warning == SETTING_POWER_WARNING_TYPE_VISUAL || warning == SETTING_POWER_WARNING_TYPE_BOTH;

        update_battery_icon(low);
        set_text_color(label_battery, low && visual ? UI_COLOR_ERROR : TEXT_COLOR_DEFAULT);

        if (low && audible && beep_gap++ == BEEP_INTERVAL) {
            beep();
            beep_gap = 0;
        }
    }

    get_source_text(buf, sizeof(buf));
    set_text(label_source, buf);

    if (page_storage_is_sd_repair_active()) {
        set_text(label_sdcard, _lang("Integrity check"));
        set_text_color(label_sdcard, TEXT_COLOR_DIM);
    } else if (-1 == g_bootup_sdcard_state) {
        bool problem = false;
        if (g_sdcard_enable) {
            int cnt = get_videofile_cnt();
            float gb = sdcard_free_size() / 1024.0;
            problem = sdcard_is_full();
            if (cnt != 0) {
                if (problem)
                    snprintf(buf, sizeof(buf), "%d %s, %s %s", cnt, _lang("clip(s)"), _lang("SD Card"), _lang("full"));
                else
                    snprintf(buf, sizeof(buf), "%d %s, %.2fGB %s", cnt, _lang("clip(s)"), gb, _lang("available"));
            } else {
                if (problem)
                    snprintf(buf, sizeof(buf), "%s %s", _lang("SD Card"), _lang("full"));
                else
                    snprintf(buf, sizeof(buf), "%.2fGB %s", gb, _lang("available"));
            }
        } else {
            problem = true;
            snprintf(buf, sizeof(buf), "%s", sdcard_inserted() ? _lang("Unsupported") : _lang("No SD Card"));
        }

        set_text(label_sdcard, buf);
        set_text_color(label_sdcard, problem ? UI_COLOR_ERROR : TEXT_COLOR_DIM);
    }

    if (g_setting.has_all_features) {
        snprintf(buf, sizeof(buf), "ELRS %s", g_setting.elrs.enable ? _lang("On") : _lang("Off"));
        set_text(label_elrs, buf);

        page_wifi_get_statusbar_text(buf, sizeof(buf));
        set_text(label_wifi, buf);
    }
}
