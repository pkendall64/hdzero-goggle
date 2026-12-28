#include "ui/ui_tuner.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <lvgl/lvgl.h>

#include "../conf/ui.h"
#include "core/app_state.h"
#include "core/osd.h"
#include "core/settings.h"
#include "driver/dm6302.h"
#include "lang/language.h"
#include "ui/page_common.h"
#include "ui/page_scannow.h"
#include "ui/ui_overlay.h"
#include "ui/ui_style.h"

#define TUNER_WIDTH      1160
#define TUNER_PAD        24
#define TUNER_BOTTOM     78
#define TUNER_HEADER     54
#define TUNER_BOX_HEIGHT 72
#define TUNER_BOX_GAP    6
#define TUNER_MESSAGE_MS 2000

#define ANALOG_BAND_CHANNELS 8

typedef struct {
    bool visible;
    bool is_hdzero;
    uint8_t band;
    uint8_t current;
    uint8_t tuned;
} tuner_view_t;

static lv_obj_t *tuner;
static lv_obj_t *title;
static lv_obj_t *boxes[BASE_CH_NUM];
static lv_obj_t *message;
static lv_obj_t *message_text;
static bool built_fhd;
static tuner_view_t shown;

static char confirmed_text[96];
static uint32_t confirmed_tick;

static void create_tuner(void) {
    if (tuner) {
        lv_obj_del(tuner);
        lv_obj_del(message);
    }
    built_fhd = overlay_is_fhd();
    memset(&shown, 0, sizeof(shown));

    tuner = overlay_create_panel(TUNER_WIDTH, TUNER_PAD);
    overlay_place(tuner, 0, overlay_px(TUNER_BOTTOM));

    title = lv_label_create(tuner);
    lv_obj_set_style_text_font(title, overlay_font(28), 0);
    lv_obj_set_pos(title, overlay_px(8), 0);

    lv_obj_t *hint = lv_label_create(tuner);
    lv_obj_set_style_text_font(hint, overlay_font(24), 0);
    lv_obj_set_style_text_color(hint, lv_color_hex(TEXT_COLOR_DIM), 0);
    lv_label_set_text(hint, _lang("Click to switch. Hold to switch the VTX too."));
    lv_obj_align(hint, LV_ALIGN_TOP_RIGHT, -overlay_px(8), overlay_px(3));

    for (int i = 0; i < BASE_CH_NUM; i++) {
        boxes[i] = lv_label_create(tuner);
        lv_obj_set_style_text_font(boxes[i], overlay_font(32), 0);
        lv_obj_set_style_text_align(boxes[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_color(boxes[i], lv_color_hex(TEXT_COLOR_DIM), 0);
        lv_obj_set_style_radius(boxes[i], overlay_px(OVERLAY_BOX_RADIUS), 0);
        lv_obj_set_style_pad_top(boxes[i], (overlay_px(TUNER_BOX_HEIGHT) - lv_font_get_line_height(overlay_font(32))) / 2, 0);
        lv_obj_add_style(boxes[i], &style_option_current, LV_STATE_CHECKED);
        lv_obj_add_style(boxes[i], &style_select, STATE_ROW);
        lv_obj_add_style(boxes[i], &style_row_text, STATE_ROW);
    }

    message = overlay_create_panel(0, 20);
    lv_obj_set_style_pad_hor(message, overlay_px(36), 0);
    overlay_place(message, 0, overlay_px(TUNER_BOTTOM + TUNER_PAD));
    message_text = lv_label_create(message);
    lv_obj_set_style_text_font(message_text, overlay_font(28), 0);
}

static void set_state(lv_obj_t *obj, lv_state_t state, bool on) {
    if (on) {
        lv_obj_add_state(obj, state);
    } else {
        lv_obj_clear_state(obj, state);
    }
}

// HDZero shows the whole band, analog the eight channels around the tuned one.
static void show_channels(const tuner_view_t *view) {
    const int count = view->is_hdzero ? HDZERO_CHANNEL_NUM : ANALOG_BAND_CHANNELS;
    const int first = view->is_hdzero ? 1 : (view->tuned - 1) / ANALOG_BAND_CHANNELS * ANALOG_BAND_CHANNELS + 1;
    const lv_coord_t gap = overlay_px(TUNER_BOX_GAP);
    const lv_coord_t total = overlay_px(TUNER_WIDTH) - 2 * overlay_px(TUNER_PAD) + gap;

    for (int i = 0; i < BASE_CH_NUM; i++) {
        if (i >= count) {
            lv_obj_add_flag(boxes[i], LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        const int channel = first + i;
        const lv_coord_t x = total * i / count;
        lv_obj_clear_flag(boxes[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_pos(boxes[i], x, overlay_px(TUNER_HEADER));
        lv_obj_set_size(boxes[i], total * (i + 1) / count - gap - x, overlay_px(TUNER_BOX_HEIGHT));
        lv_label_set_text(boxes[i], channel2str(view->is_hdzero, view->band, channel));
        set_state(boxes[i], LV_STATE_CHECKED, channel == view->current);
        set_state(boxes[i], STATE_ROW, channel == view->tuned);
    }

    lv_label_set_text_fmt(title, view->tuned == view->current ? _lang("Now on %s") : _lang("Switch to %s?"),
                          channel2str(view->is_hdzero, view->band, view->tuned));
}

void ui_tuner_update(void) {
    const bool on_video = g_app_state == APP_STATE_VIDEO;
    tuner_view_t view = {0};

    if (on_video && (channel_osd_mode & 0x80)) {
        view.visible = true;
        view.is_hdzero = g_source_info.source == SOURCE_HDZERO;
        view.band = g_setting.source.hdzero_band;
        view.current = view.is_hdzero ? g_setting.scan.channel & 0x7F : g_setting.source.analog_channel;
        view.tuned = channel_osd_mode & 0x7F;
        confirmed_text[0] = '\0';
    }
    if (!on_video || lv_tick_elaps(confirmed_tick) > TUNER_MESSAGE_MS) {
        confirmed_text[0] = '\0';
    }

    const bool has_message = confirmed_text[0] != '\0';
    if (!tuner && !view.visible && !has_message) {
        return;
    }
    if (!tuner || built_fhd != overlay_is_fhd()) {
        create_tuner();
    }

    if (view.visible && memcmp(&view, &shown, sizeof(view)) != 0) {
        show_channels(&view);
    }
    shown = view;
    overlay_show(tuner, view.visible);

    if (has_message && strcmp(lv_label_get_text(message_text), confirmed_text) != 0) {
        lv_label_set_text(message_text, confirmed_text);
    }
    overlay_show(message, has_message);
}

void ui_tuner_confirmed(bool vtx_switched) {
    const bool is_hdzero = g_source_info.source == SOURCE_HDZERO;
    const uint8_t channel = is_hdzero ? g_setting.scan.channel & 0x7F : g_setting.source.analog_channel;
    char text[64];

    snprintf(text, sizeof(text), _lang("Now on %s"), channel2str(is_hdzero, g_setting.source.hdzero_band, channel));
    if (vtx_switched) {
        snprintf(confirmed_text, sizeof(confirmed_text), "%s, %s", text, _lang("VTX switched too"));
    } else {
        snprintf(confirmed_text, sizeof(confirmed_text), "%s", text);
    }
    confirmed_tick = lv_tick_get();
}
