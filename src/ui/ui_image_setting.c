#include "ui/ui_image_setting.h"

#include <stdio.h>

#include <log/log.h>
#include <lvgl/lvgl.h>
#include <minIni.h>

#include "../conf/ui.h"
#include "core/common.hh"
#include "core/osd.h"
#include "driver/hardware.h"
#include "driver/screen.h"
#include "lang/language.h"
#include "ui/page_common.h"
#include "ui/ui_overlay.h"
#include "ui/ui_style.h"

///////////////////////////////////////////////////////////////////////////////
// locals
#define STRIP_WIDTH       1440
#define STRIP_PAD         20
#define STRIP_BOTTOM      78
#define STRIP_GAP         8
#define STRIP_BOX_HEIGHT  98
#define STRIP_BOX_PAD     16
#define STRIP_TEXT_TOP    16
#define STRIP_SLIDER_TOP  70
#define STRIP_SLIDER_SIZE 10
#define STRIP_KEY_WIDTH   136 // Back and Reset All
#define STRIP_KEY_PAD     4

typedef struct {
    lv_obj_t *box;
    lv_obj_t *title;
    lv_obj_t *value;
    lv_obj_t *slider;
    int16_t shown_value;
    uint8_t shown_state;
} strip_box_t;

static lv_obj_t *strip;
static bool strip_fhd;
static strip_box_t strip_boxes[IMS_ITEM_COUNT];
static ims_page_t ims_page;
static uint8_t ims_state;
// global
bool g_bShowIMS = false;

///////////////////////////////////////////////////////////////////////////////
//
static void ims_page_init(uint8_t *val) {
    static const int16_t max[IMS_SLIDER_COUNT] = {12, 78, 47, 47, 4};

    for (int i = 0; i < IMS_SLIDER_COUNT; i++) {
        ims_page.items[i].range[0] = 0;
        ims_page.items[i].range[1] = max[i];
        ims_page.items[i].value = val[i];
    }
    ims_page.selection = 0;
    ims_page.items[0].state = 1;
}

static lv_obj_t *create_strip_label(lv_obj_t *box, const char *text) {
    lv_obj_t *label = lv_label_create(box);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, overlay_font(24), 0);
    lv_obj_add_style(label, &style_row_text, STATE_ROW);
    return label;
}

static lv_coord_t text_width(const char *text) {
    lv_point_t size;
    lv_txt_get_size(&size, text, overlay_font(24), 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return size.x;
}

static lv_coord_t longest_word_width(const char *text) {
    char words[64];
    snprintf(words, sizeof(words), "%s", text);
    for (char *c = words; *c; c++) {
        if (*c == ' ')
            *c = '\n';
    }
    return text_width(words);
}

// All sliders are equally wide, unless the language has a name that needs more.
// Returns the sum of the widths.
static lv_coord_t strip_widths(const char *const *titles, lv_coord_t *widths) {
    lv_coord_t left = overlay_px(STRIP_WIDTH) - 2 * overlay_px(STRIP_PAD) - (IMS_ITEM_COUNT - 1) * overlay_px(STRIP_GAP);
    lv_coord_t total = 0;
    lv_coord_t needed = 0;
    lv_coord_t widest = 0;
    char minutes[32];

    for (int i = IMS_SLIDER_COUNT; i < IMS_ITEM_COUNT; i++) {
        widths[i] = LV_MAX(overlay_px(STRIP_KEY_WIDTH), longest_word_width(titles[i]) + 4 * overlay_px(STRIP_KEY_PAD));
        left -= widths[i];
        total += widths[i];
    }

    snprintf(minutes, sizeof(minutes), "7 %s", _lang("min"));
    for (int i = 0; i < IMS_SLIDER_COUNT; i++) {
        const lv_coord_t value = i < IMS_SLIDER_COUNT - 1 ? text_width("88") : LV_MAX(text_width(minutes), text_width(_lang("Never")));
        widths[i] = text_width(titles[i]) + value + overlay_px(2 * STRIP_BOX_PAD + STRIP_GAP) + 4;
        needed += widths[i];
        widest = LV_MAX(widest, widths[i]);
    }

    const lv_coord_t equal = left / IMS_SLIDER_COUNT;
    const lv_coord_t spare = LV_MAX(left - needed, 0) / IMS_SLIDER_COUNT;
    for (int i = 0; i < IMS_SLIDER_COUNT; i++) {
        widths[i] = widest <= equal ? equal : widths[i] + spare;
        total += widths[i];
    }
    return total;
}

static void create_strip(void) {
    const char *titles[IMS_ITEM_COUNT] = {
        _lang("Panel"),
        _lang("Brightness"),
        _lang("Saturation"),
        _lang("Contrast"),
        _lang("Auto Off"),
        _lang("Back"),
        _lang("Reset All"),
    };
    const lv_coord_t gap = overlay_px(STRIP_GAP);
    const lv_coord_t pad = overlay_px(STRIP_PAD);
    lv_coord_t widths[IMS_ITEM_COUNT];
    const lv_coord_t inner_width = strip_widths(titles, widths) + (IMS_ITEM_COUNT - 1) * gap;
    lv_coord_t x = 0;

    if (strip) {
        lv_obj_del(strip);
    }
    strip_fhd = overlay_is_fhd();
    strip = overlay_create_panel(STRIP_WIDTH, STRIP_PAD);
    lv_obj_set_width(strip, inner_width + 2 * pad);
    overlay_place(strip, 0, overlay_px(STRIP_BOTTOM));

    for (int i = 0; i < IMS_ITEM_COUNT; i++) {
        strip_box_t *item = &strip_boxes[i];
        const bool is_slider = i < IMS_SLIDER_COUNT;
        const lv_coord_t width = widths[i];

        item->shown_value = -1;
        item->shown_state = 0;

        item->box = lv_obj_create(strip);
        lv_obj_remove_style_all(item->box);
        lv_obj_clear_flag(item->box, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_pos(item->box, x, 0);
        lv_obj_set_size(item->box, width, overlay_px(STRIP_BOX_HEIGHT));
        lv_obj_add_style(item->box, &style_select, STATE_ROW);
        lv_obj_add_style(item->box, &style_highlight_bg, STATE_EDIT);
        lv_obj_set_style_radius(item->box, overlay_px(OVERLAY_BOX_RADIUS), 0);
        lv_obj_set_style_radius(item->box, overlay_px(OVERLAY_BOX_RADIUS), STATE_ROW);
        lv_obj_set_style_pad_hor(item->box, overlay_px(is_slider ? STRIP_BOX_PAD : STRIP_KEY_PAD), 0);
        x += width + gap;

        item->title = create_strip_label(item->box, titles[i]);
        if (is_slider) {
            lv_obj_set_pos(item->title, 0, overlay_px(STRIP_TEXT_TOP));
            lv_label_set_long_mode(item->title, LV_LABEL_LONG_DOT);

            item->value = create_strip_label(item->box, "");
            lv_obj_align(item->value, LV_ALIGN_TOP_RIGHT, 0, overlay_px(STRIP_TEXT_TOP));

            item->slider = lv_slider_create(item->box);
            create_slider_style(item->slider);
            lv_slider_set_range(item->slider, ims_page.items[i].range[0], ims_page.items[i].range[1]);
            lv_obj_set_size(item->slider, lv_pct(100), overlay_px(STRIP_SLIDER_SIZE));
            lv_obj_set_pos(item->slider, 0, overlay_px(STRIP_SLIDER_TOP));
        } else {
            lv_obj_set_width(item->title, lv_pct(100));
            lv_obj_set_style_text_align(item->title, LV_TEXT_ALIGN_CENTER, 0);
            lv_obj_center(item->title);
        }
    }
}

static void update_strip_box(int index) {
    strip_box_t *item = &strip_boxes[index];
    const ims_slider_t *setting = &ims_page.items[index];

    if (index < IMS_SLIDER_COUNT && item->shown_value != setting->value) {
        item->shown_value = setting->value;
        if (index < IMS_SLIDER_COUNT - 1) {
            lv_label_set_text_fmt(item->value, "%d", setting->value);
        } else if (setting->value == setting->range[1]) {
            lv_label_set_text(item->value, _lang("Never"));
        } else {
            lv_label_set_text_fmt(item->value, "%d %s", setting->value * 2 + 1, _lang("min"));
        }
        lv_slider_set_value(item->slider, setting->value, LV_ANIM_OFF);

        // The value comes first, the name gets what is left
        lv_obj_update_layout(item->box);
        lv_obj_set_size(item->title, lv_obj_get_content_width(item->box) - lv_obj_get_width(item->value) - overlay_px(STRIP_GAP),
                        lv_font_get_line_height(overlay_font(24)));
    }

    // 0=not selected, 1=selected, 2=being adjusted
    if (item->shown_state != setting->state) {
        item->shown_state = setting->state;
        row_set_state(item->box, setting->state != 0);
        if (setting->state == 2) {
            lv_obj_add_state(item->box, STATE_EDIT);
            lv_obj_add_state(item->slider, STATE_EDIT);
        } else {
            lv_obj_clear_state(item->box, STATE_EDIT);
            if (item->slider) {
                lv_obj_clear_state(item->slider, STATE_EDIT);
            }
        }
    }
}

void ims_update() {
    if (!g_bShowIMS) {
        if (strip) {
            overlay_show(strip, false);
        }
        return;
    }

    if (!strip || strip_fhd != overlay_is_fhd()) {
        create_strip();
    }
    for (int i = 0; i < IMS_ITEM_COUNT; i++) {
        update_strip_box(i);
    }
    overlay_show(strip, true);
}

void ims_init(void) {
    uint8_t defs[5];

    defs[0] = g_setting.image.oled;
    defs[1] = g_setting.image.brightness;
    defs[2] = g_setting.image.saturation;
    defs[3] = g_setting.image.contrast;
    defs[4] = g_setting.image.auto_off;

    ims_page_init(defs);
    g_bShowIMS = false;

    screen.brightness(defs[0]);
    Set_Brightness(defs[1]);
    Set_Saturation(defs[2]);
    Set_Contrast(defs[3]);
}

void ims_save() {
    g_setting.image.oled = ims_page.items[0].value;
    ini_putl("image", "oled", g_setting.image.oled, SETTING_INI);
    screen.brightness(g_setting.image.oled);

    g_setting.image.brightness = ims_page.items[1].value;
    ini_putl("image", "brightness", g_setting.image.brightness, SETTING_INI);
    Set_Brightness(g_setting.image.brightness);

    g_setting.image.saturation = ims_page.items[2].value;
    ini_putl("image", "saturation", g_setting.image.saturation, SETTING_INI);
    Set_Saturation(g_setting.image.saturation);

    g_setting.image.contrast = ims_page.items[3].value;
    ini_putl("image", "contrast", g_setting.image.contrast, SETTING_INI);
    Set_Contrast(g_setting.image.contrast);

    g_setting.image.auto_off = ims_page.items[4].value;
    ini_putl("image", "auto_off", g_setting.image.auto_off, SETTING_INI);

    osd_update_element_positions();
}

void change_oled_brightness(uint8_t key) {
    if (key == DIAL_KEY_UP) {
        if (g_setting.image.oled != MAX_SCREEN_BRIGHTNESS) {
            g_setting.image.oled += 1;
        } else {
            return;
        }
    } else if (key == DIAL_KEY_DOWN) {
        if (g_setting.image.oled != MIN_SCREEN_BRIGHTNESS) {
            g_setting.image.oled -= 1;
        } else {
            return;
        }
    }

    ini_putl("image", "oled", g_setting.image.oled, SETTING_INI);
    screen.brightness(g_setting.image.oled);
}

///////////////////////////////////////////////////////////////////////////////
// key:
//   1 = dial up
//   2 = dial down
//   3 = click
// return
//   1 = ims done
//   0 = ongoing
uint8_t ims_key(uint8_t key) {
    int16_t value;
    uint8_t ret = 0;
    LOGI("ims_key key: %d state: %d selection: %d", key, ims_state, ims_page.selection);

    if (ims_state == 0) {
        ims_state = 1;
    }

    if (ims_state == 1) { // select between items
        g_bShowIMS = true;

        switch (key) {
        case DIAL_KEY_UP:
            ims_page.items[ims_page.selection].state = 0;
            ims_page.selection++;
            if (ims_page.selection == IMS_ITEM_COUNT)
                ims_page.selection = 0;
            ims_page.items[ims_page.selection].state = 1;
            break;

        case DIAL_KEY_DOWN:
            ims_page.items[ims_page.selection].state = 0;
            if (ims_page.selection == 0)
                ims_page.selection = IMS_ITEM_COUNT - 1;
            else
                ims_page.selection--;
            ims_page.items[ims_page.selection].state = 1;
            break;

        case DIAL_KEY_CLICK:
            if (ims_page.selection == 5) { //"<Back"
                ims_state = 0;
                g_bShowIMS = false;
                ims_save();
                ret = 1;
            } else if (ims_page.selection == 6) { //"Reset All"
                ims_page.items[0].value = g_setting_defaults.image.oled;
                ims_page.items[1].value = g_setting_defaults.image.brightness;
                ims_page.items[2].value = g_setting_defaults.image.saturation;
                ims_page.items[3].value = g_setting_defaults.image.contrast;
                ims_page.items[4].value = g_setting_defaults.image.auto_off;
                ims_save();
            } else {
                ims_page.items[ims_page.selection].state = 2;
                ims_state = 2;
            }
            break;

        default:
            LOGE("ims_key unhandled key %d", key);
            ims_state = 0;
            break;
        }
    } else if (ims_state == 2) { // tune up/down values
        g_bShowIMS = true;
        value = 0;

        switch (key) {
        case DIAL_KEY_DOWN:
            value = ims_page.items[ims_page.selection].value;
            if (value != ims_page.items[ims_page.selection].range[1]) {
                value++;
                ims_page.items[ims_page.selection].value = value;
            }
            break;

        case DIAL_KEY_UP:
            value = ims_page.items[ims_page.selection].value;
            if (value != ims_page.items[ims_page.selection].range[0]) {
                value--;
                ims_page.items[ims_page.selection].value = value;
            }
            break;

        case DIAL_KEY_CLICK:
            value = ims_page.items[ims_page.selection].value;
            ims_page.items[ims_page.selection].state = 1;
            ims_state = 1;
            break;

        default:
            break;
        }

        switch (ims_page.selection) {
        case 0:
            screen.brightness(value);
            break;

        case 1:
            Set_Brightness(value);
            break;

        case 2:
            Set_Saturation(value);
            break;

        case 3:
            Set_Contrast(value);
            break;

        case 4:
            g_setting.image.auto_off = ims_page.items[4].value;
            ini_putl("image", "auto_off", g_setting.image.auto_off, SETTING_INI);
            break;

        default:
            LOGE("ims_key unhandled selection %d", ims_page.selection);
            ims_state = 0;
            g_bShowIMS = false;
            break;
        }
    }
    return ret;
}
