#include "page_scannow.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <log/log.h>
#include <minIni.h>

#include "../conf/ui.h"

#include "core/app_state.h"
#include "core/common.hh"
#include "core/defines.h"
#include "core/msp_displayport.h"
#include "core/osd.h"
#include "core/settings.h"
#include "driver/dm5680.h"
#include "driver/dm6302.h"
#include "driver/fbtools.h"
#include "driver/hardware.h"
#include "driver/i2c.h"
#include "driver/screen.h"
#include "driver/uart.h"
#include "lang/language.h"
#include "ui/page_common.h"
#include "ui/ui_main_menu.h"
#include "ui/ui_style.h"

typedef struct {
    bool is_valid;
    int gain;
    int bw;
} channel_status_t;

typedef struct {
    lv_obj_t *column;
    lv_obj_t *bar;
    lv_obj_t *name;
    lv_obj_t *freq;
} channel_t;

channel_t channel_tb[BASE_CH_NUM];
channel_status_t channel_status_tb[BASE_CH_NUM];

////////////////////////////////////////////////////////////////////////////////////////////////////
int valid_channel_tb[BASE_CH_NUM];
int user_select_index = 0;

// local
static int auto_scaned_cnt = 0;
static lv_obj_t *label;

static const char *const race_band_names[] = {"R1", "R2", "R3", "R4", "R5", "R6", "R7", "R8", "E1", "F1", "F2", "F4"};
static const uint16_t race_band_mhz[] = {5658, 5695, 5732, 5769, 5806, 5843, 5880, 5917, 5705, 5740, 5760, 5800};
static const char *const low_band_names[] = {"L1", "L2", "L3", "L4", "L5", "L6", "L7", "L8"};
static const uint16_t low_band_mhz[] = {5362, 5399, 5436, 5473, 5510, 5547, 5584, 5621};

#define SCAN_GAIN_MAX 60

static const char *channel_name(int ch) {
    return g_setting.source.hdzero_band == RACE_BAND ? race_band_names[ch] : low_band_names[ch];
}

static int channel_mhz(int ch) {
    return g_setting.source.hdzero_band == RACE_BAND ? race_band_mhz[ch] : low_band_mhz[ch];
}

static void set_selected(channel_t *channel, bool selected) {
    lv_obj_t *const parts[] = {channel->column, channel->bar, channel->name, channel->freq};
    for (int i = 0; i < 4; i++) {
        if (selected) {
            lv_obj_add_state(parts[i], STATE_ROW);
        } else {
            lv_obj_clear_state(parts[i], STATE_ROW);
        }
    }
}

static void select_signal(int ch) {
    char buf[32];

    for (int i = 0; i < BASE_CH_NUM; i++) {
        set_selected(&channel_tb[i], i == ch);
    }
    snprintf(buf, sizeof(buf), "%s, %d MHz", channel_name(ch), channel_mhz(ch));
    lv_label_set_text(label, buf);
}

// gain, 0-60
static void set_signal_bar(channel_t *channel, bool is_valid, int gain) {
    const int range = UI_SCANNOW_BAR_MAX_HEIGHT - UI_SCANNOW_BAR_MIN_HEIGHT;

    if (gain > SCAN_GAIN_MAX) {
        gain = SCAN_GAIN_MAX;
    }
    lv_obj_set_height(channel->bar, UI_SCANNOW_BAR_MIN_HEIGHT + range * gain / SCAN_GAIN_MAX);
    if (is_valid) {
        lv_obj_add_state(channel->bar, LV_STATE_CHECKED);
        lv_obj_add_state(channel->name, LV_STATE_CHECKED);
    } else {
        lv_obj_clear_state(channel->bar, LV_STATE_CHECKED);
        lv_obj_clear_state(channel->name, LV_STATE_CHECKED);
    }
}

static lv_obj_t *create_channel_label(lv_obj_t *parent, const lv_font_t *font) {
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(TEXT_COLOR_DIM), 0);
    lv_obj_add_style(obj, &style_row_text, STATE_ROW);
    return obj;
}

static void create_channel(lv_obj_t *parent, channel_t *channel) {
    channel->column = lv_obj_create(parent);
    lv_obj_remove_style_all(channel->column);
    lv_obj_clear_flag(channel->column, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_height(channel->column, lv_pct(100));
    lv_obj_set_flex_grow(channel->column, 1);
    lv_obj_set_flex_flow(channel->column, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(channel->column, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_bottom(channel->column, UI_SCANNOW_PAD, 0);
    lv_obj_add_style(channel->column, &style_select, STATE_ROW);

    channel->bar = lv_obj_create(channel->column);
    lv_obj_remove_style_all(channel->bar);
    lv_obj_set_width(channel->bar, UI_SCANNOW_BAR_WIDTH);
    lv_obj_set_style_radius(channel->bar, UI_SCANNOW_BAR_RADIUS, 0);
    lv_obj_set_style_bg_opa(channel->bar, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(channel->bar, lv_color_hex(UI_COLOR_BAR_TEXT_DIM), 0);
    lv_obj_add_style(channel->bar, &style_highlight_bg, LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(channel->bar, lv_color_hex(UI_COLOR_BAR_TEXT), STATE_ROW);

    channel->name = create_channel_label(channel->column, UI_SCANNOW_NAME_FONT);
    lv_obj_set_style_text_color(channel->name, lv_color_hex(TEXT_COLOR_DEFAULT), LV_STATE_CHECKED);
    lv_obj_set_style_pad_top(channel->name, UI_SCANNOW_PAD, 0);
    channel->freq = create_channel_label(channel->column, UI_SCANNOW_FREQ_FONT);

    set_signal_bar(channel, false, 0);
}

void page_scannow_set_channel_label(void) {
    const int count = HDZERO_CHANNEL_NUM;

    for (int i = 0; i < BASE_CH_NUM; i++) {
        if (i < count) {
            lv_label_set_text(channel_tb[i].name, channel_name(i));
            lv_label_set_text_fmt(channel_tb[i].freq, "%d", channel_mhz(i));
            lv_obj_clear_flag(channel_tb[i].column, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(channel_tb[i].column, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

static lv_obj_t *page_scannow_create(lv_obj_t *parent, panel_arr_t *arr) {
    lv_obj_t *page = lv_menu_page_create(parent, NULL);
    lv_obj_clear_flag(page, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(page, UI_PAGE_WIDTH, UI_PAGE_HEIGHT);
    lv_obj_add_style(page, &style_subpage, LV_PART_MAIN);

    lv_obj_t *section = lv_menu_section_create(page);
    lv_obj_add_style(section, &style_submenu, LV_PART_MAIN);
    lv_obj_set_size(section, lv_pct(100), UI_PAGE_HEIGHT);

    label = create_page_aside(create_page_title(section, "Scan Now"));
    lv_label_set_text(label, _lang("Scan Ready"));

    lv_obj_t *chart = lv_obj_create(section);
    lv_obj_remove_style_all(chart);
    lv_obj_clear_flag(chart, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(chart, lv_pct(100), UI_SCANNOW_CHART_HEIGHT);
    lv_obj_set_flex_flow(chart, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(chart, UI_SCANNOW_CHART_GAP, 0);

    for (int i = 0; i < BASE_CH_NUM; i++) {
        create_channel(chart, &channel_tb[i]);
    }
    page_scannow_set_channel_label();

    return page;
}

static void user_select_signal(void) {
    if (valid_channel_tb[0] == -1)
        return;

    user_select_index = 0;
    select_signal(valid_channel_tb[0] & 0x7F);
}

static void user_clear_signal(void) {
    user_select_index = 0;
    for (int i = 0; i < BASE_CH_NUM; i++) {
        set_selected(&channel_tb[i], false);
        set_signal_bar(&channel_tb[i], false, 0);
    }
}

static void show_scan_progress(int scanned) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%s... %d/%d", _lang("Scanning"), scanned, HDZERO_CHANNEL_NUM);
    lv_label_set_text(label, buf);
    lv_timer_handler();
}

uint8_t max4(uint8_t a1, uint8_t a2, uint8_t a3, uint8_t a4) {
    uint8_t b1 = (a1 > a2) ? a1 : a2;
    uint8_t b2 = (a3 > a4) ? a3 : a4;
    return (b1 > b2) ? b1 : b2;
}

void scan_channel(band_t band, uint8_t channel, uint8_t *gain_ret, bool *valid) {
    uint8_t vld0, vld1;
    uint8_t gain[4];

    DM6302_SetChannel(band, channel);

    usleep(100000);
    DM5680_clear_vldflg();
    DM5680_req_vldflg();

    DM6302_get_gain(gain);
    *gain_ret = max4(gain[0], gain[1], gain[2], gain[3]);

    vld0 = rx_status[0].rx_valid;
    vld1 = rx_status[1].rx_valid;
    *valid = vld0 | vld1;

    LOGI("Scan band:%d, channel%d: valid:%d, gain:%d", band, channel, *valid, *gain_ret);
}

int8_t scan_now(void) {
    uint8_t ch, gain;
    bool valid;
    uint8_t valid_index;

    user_clear_signal();
    show_scan_progress(0);

    // clear
    for (ch = 0; ch < BASE_CH_NUM; ch++) {
        valid_channel_tb[ch] = -1;
        channel_status_tb[ch].is_valid = 0;
    }

    HDZero_open(g_setting.source.hdzero_bw);

    for (ch = 0; ch < HDZERO_CHANNEL_NUM; ch++) {
        scan_channel(g_setting.source.hdzero_band, ch, &gain, &valid);
        if (valid) {
            channel_status_tb[ch].is_valid = 1;
            channel_status_tb[ch].gain = gain;
        }
        set_signal_bar(&channel_tb[ch], valid, valid ? gain : 0);
        show_scan_progress(ch + 1);
    }

    valid_index = 0;
    for (ch = 0; ch < HDZERO_CHANNEL_NUM; ch++) {
        if (channel_status_tb[ch].is_valid) {
            valid_channel_tb[valid_index++] = ch;
        }

        lv_timer_handler();
    }

    lv_label_set_text(label, valid_index ? _lang("Scanning done") : _lang("No signal"));
    user_select_signal();
    if (!valid_index)
        return -1;
    else
        return valid_index;
}

int scan_reinit(void) {
    lv_label_set_text(label, _lang("Scan Ready"));
    user_clear_signal();
    lv_timer_handler();
    return 0;
}

int scan(void) {
    g_scanning = true;
    g_source_info.source = SOURCE_HDZERO;
    int8_t ret = scan_now();
    g_scanning = false;
    return ret;
}

void autoscan_exit(void) {
    if (!g_autoscan_exit) {
        LOGI("autoscan_exit, lelve=1");
        g_autoscan_exit = true;
        if (auto_scaned_cnt > 1)
            app_state_push(APP_STATE_SUBMENU);
        else
            app_state_push(APP_STATE_MAINMENU);
    }
}

static void page_scannow_enter() {
    auto_scaned_cnt = scan();
    LOGI("scan return :%d", auto_scaned_cnt);

    if (auto_scaned_cnt == 1) {
        if (!g_autoscan_exit)
            g_autoscan_exit = true;

        app_state_push(APP_STATE_VIDEO);
        app_switch_to_hdzero(false);
    }

    if (auto_scaned_cnt == -1)
        submenu_exit();
}

static void page_scannow_exit() {
    HDZero_Close();
}

static void page_scannow_on_roller(uint8_t key) {
    if (valid_channel_tb[0] == -1)
        return;

    if (key == DIAL_KEY_UP) {
        if (user_select_index + 1 < BASE_CH_NUM && valid_channel_tb[user_select_index + 1] != -1)
            user_select_index++;
    } else if (key == DIAL_KEY_DOWN) {
        if (user_select_index > 0)
            user_select_index--;
    }
    select_signal(valid_channel_tb[user_select_index] & 0x07F);
}

static void page_scannow_on_click(uint8_t key, int sel) {
    app_state_push(APP_STATE_VIDEO);
    app_switch_to_hdzero(false);
}

page_pack_t pp_scannow = {
    .name = "Scan Now",
    .create = page_scannow_create,
    .enter = page_scannow_enter,
    .exit = page_scannow_exit,
    .on_created = NULL,
    .on_update = NULL,
    .on_roller = page_scannow_on_roller,
    .on_click = page_scannow_on_click,
    .on_right_button = NULL,
};