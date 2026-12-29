#include "osd.h"

#include <fcntl.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

#include <log/log.h>
#include <lvgl/lvgl.h>
#include <minIni.h>

#include "core/app_state.h"
#include "core/battery.h"
#include "core/common.hh"
#include "core/dvr.h"
#include "core/elrs.h"
#include "core/msp_displayport.h"
#include "core/osd_font.h"
#include "core/settings.h"
#include "driver/dm5680.h"
#include "driver/fans.h"
#include "driver/fbtools.h"
#include "driver/hardware.h"
#include "driver/i2c.h"
#include "driver/nct75.h"
#include "driver/rtc.h"
#include "driver/rtc6715.h"
#include "ui/page_common.h"
#include "ui/page_fans.h"
#include "ui/page_scannow.h"
#include "ui/ui_image_setting.h"
#include "ui/ui_porting.h"
#include "ui/ui_style.h"

extern const lv_font_t conthrax_18;
extern const lv_font_t conthrax_26;
extern const lv_font_t robotomono_18;
extern const lv_font_t robotomono_26;

// Font of the text, chosen to match the font of the flight controller
typedef struct {
    const lv_font_t *font;
    bool from_glyphs;      // make it from the glyphs of the flight controller, like font
    volatile bool changed; // the glyphs were loaded, the labels have to be updated
} osd_text_font_t;

//////////////////////////////////////////////////////////////////
// local
static sem_t osd_semaphore;
static osd_resource_t is_fhd;
static osd_text_font_t text_fonts[OSD_RESOURCE_TOTAL];
static void osd_text_font_update(uint8_t fhd);

static uint16_t osd_buf_shadow[HD_VMAX][HD_HMAX];
static char clock_date[32] = {"2023/08/10"},
            clock_time[32] = {"12:00:00"},
            clock_format[8] = {"PM"};
static int clock_format_offsets[OSD_RESOURCE_TOTAL];

extern lv_style_t style_osd;
extern pthread_mutex_t lvgl_mutex;

// Use SDCARD for Embedded Glyph if the glyph exists otherwise use goggle FS
void osd_resource_path(char *buf, const char *fmt, osd_resource_t osd_resource_type, ...) {
    char filename[128];
    char buf2[128];

    va_list args;
    va_start(args, osd_resource_type);
    vsnprintf(filename, sizeof(filename), fmt, args);
    va_end(args);
    strcpy(buf2, buf);
    strcpy(buf, RESOURCE_PATH_SDCARD);

    if (osd_resource_type == OSD_RESOURCE_1080) {
        strcat(buf, "FHD/");
    }
    strcat(buf, filename);

    if (access(buf, F_OK) != 0) {
        strcpy(buf, buf2);
        strcpy(buf, RESOURCE_PATH);
        if (osd_resource_type == OSD_RESOURCE_1080) {
            strcat(buf, "FHD/");
        }
        strcat(buf, filename);
    }

    memmove(buf + 2, buf, strlen(buf) + 2);
    buf[0] = 'A';
    buf[1] = ':';
}

void osd_toggle() {
    g_setting.osd.is_visible = !g_setting.osd.is_visible;
    if (g_setting.osd.is_visible) {
        channel_osd_mode = CHANNEL_SHOWTIME;
    }

    settings_put_bool("osd", "is_visible", g_setting.osd.is_visible);
}

#if defined(HDZGOGGLE) || defined(HDZGOGGLE2)

void osd_show_hdmi_in_dvr(uint8_t is_show) {
    uint8_t reg;

    reg = I2C_Read(0x64, 0x8d);
    if (dvr_is_recording)
        reg |= 0x01;
    else
        reg &= 0xfe;
    I2C_Write(ADDR_FPGA, 0x8d, reg);
}

void osd_hdmi_in_dvr_update() {
    uint8_t reg;
    static uint8_t last_dvr_is_recording = 0;

    if (g_source_info.source != SOURCE_HDMI_IN) {
        if (last_dvr_is_recording != 0) {
            osd_show_hdmi_in_dvr(0);
            last_dvr_is_recording = 0;
        }
        return;
    }

    if (last_dvr_is_recording == dvr_is_recording)
        return;

    osd_show_hdmi_in_dvr(dvr_is_recording);

    last_dvr_is_recording = dvr_is_recording;
}
#endif
///////////////////////////////////////////////////////////////////////////////
// these are local for OSD controlling
static osd_hdzero_t g_osd_hdzero;
static lv_obj_t *img_arr[2][HD_VMAX][HD_HMAX];
static lv_obj_t *scr_main;
static lv_obj_t *scr_osd[2];                                                    // 0=720p,1=1080p
static uint32_t osdFont_hd[OSD_VNUM][OSD_HNUM][OSD_HEIGHT_HD][OSD_WIDTH_HD];    // 0x00bbggrr
static uint32_t osdFont_fhd[OSD_VNUM][OSD_HNUM][OSD_HEIGHT_FHD][OSD_WIDTH_FHD]; // 0x00bbggrr
static osd_font_t osd_font_hd;
static osd_font_t osd_font_fhd;
static lv_obj_t *analog_rssi_bar;

void osd_llock_show(bool bShow) {
    char buf[128];

    if (!bShow || !g_setting.osd.element[OSD_GOGGLE_LATENCY_LOCK].show) {
        lv_obj_add_flag(g_osd_hdzero.latency_lock[is_fhd], LV_OBJ_FLAG_HIDDEN);
        return;
    }

    if (g_latency_locked) {
        osd_resource_path(buf, "%s", is_fhd, LLOCK_bmp);
        lv_img_set_src(g_osd_hdzero.latency_lock[is_fhd], buf);
        lv_obj_clear_flag(g_osd_hdzero.latency_lock[is_fhd], LV_OBJ_FLAG_HIDDEN);
    } else
        lv_obj_add_flag(g_osd_hdzero.latency_lock[is_fhd], LV_OBJ_FLAG_HIDDEN);
}

void osd_rec_show(bool bShow) {
    char buf[128];

    if (!bShow || !g_setting.osd.element[OSD_GOGGLE_SD_REC].show) {
        lv_obj_add_flag(g_osd_hdzero.sd_rec[is_fhd], LV_OBJ_FLAG_HIDDEN);
        return;
    }

    if (!g_sdcard_enable || !g_sdcard_ready) {
        osd_resource_path(buf, "%s", is_fhd, noSdcard_bmp);
        lv_img_set_src(g_osd_hdzero.sd_rec[is_fhd], buf);
        lv_obj_clear_flag(g_osd_hdzero.sd_rec[is_fhd], LV_OBJ_FLAG_HIDDEN);
    } else {
        if (dvr_is_recording) {
            osd_resource_path(buf, "%s", is_fhd, recording_bmp);
            lv_img_set_src(g_osd_hdzero.sd_rec[is_fhd], buf);
            lv_obj_clear_flag(g_osd_hdzero.sd_rec[is_fhd], LV_OBJ_FLAG_HIDDEN);
        } else
            lv_obj_add_flag(g_osd_hdzero.sd_rec[is_fhd], LV_OBJ_FLAG_HIDDEN);
    }
#if defined(HDZGOGGLE) || defined(HDZGOGGLE2)
    osd_hdmi_in_dvr_update();
#endif
}

// Loads the picture only when it appears, otherwise it never gets to flash.
static void osd_warning_show(lv_obj_t *obj, const char *gif) {
    char buf[128];

    if (!lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN))
        return;

    osd_resource_path(buf, "%s", is_fhd, gif);
    lv_gif_set_src(obj, buf);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

void osd_battery_low_show() {
    if (g_setting.power.warning_type == SETTING_POWER_WARNING_TYPE_BEEP) { // Beep only
        lv_obj_add_flag(g_osd_hdzero.battery_low[is_fhd], LV_OBJ_FLAG_HIDDEN);
        return;
    }

    if (battery_is_low() && g_setting.osd.element[OSD_GOGGLE_BATTERY_LOW].show) {
        osd_warning_show(g_osd_hdzero.battery_low[is_fhd], lowBattery_gif);
    } else
        lv_obj_add_flag(g_osd_hdzero.battery_low[is_fhd], LV_OBJ_FLAG_HIDDEN);
}

void osd_battery_voltage_show(bool bShow) {
    if (!bShow || !g_setting.osd.element[OSD_GOGGLE_BATTERY_VOLTAGE].show) {
        lv_obj_add_flag(g_osd_hdzero.battery_voltage[is_fhd], LV_OBJ_FLAG_HIDDEN);
        return;
    }
    char buf[128];

    battery_get_voltage_str(buf);
    lv_label_set_text(g_osd_hdzero.battery_voltage[is_fhd], buf);

    if (battery_is_low())
        lv_obj_set_style_text_color(g_osd_hdzero.battery_voltage[is_fhd], lv_color_hex(0xFF5A4F), 0); // as the red of the icons
    else
        lv_obj_set_style_text_color(g_osd_hdzero.battery_voltage[is_fhd], lv_color_make(255, 255, 255), 0);

    lv_obj_clear_flag(g_osd_hdzero.battery_voltage[is_fhd], LV_OBJ_FLAG_HIDDEN);
}

void osd_clock_date_show(bool bShow) {
    if (!bShow || !g_setting.osd.element[OSD_GOGGLE_CLOCK_DATE].show) {
        lv_obj_add_flag(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_DATE], LV_OBJ_FLAG_HIDDEN);
        return;
    }

    lv_label_set_text(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_DATE], clock_date);
    lv_obj_set_style_text_color(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_DATE], lv_color_make(255, 255, 255), 0);
    lv_obj_clear_flag(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_DATE], LV_OBJ_FLAG_HIDDEN);
}

void osd_clock_time_show(bool bShow) {
    if (!bShow || !g_setting.osd.element[OSD_GOGGLE_CLOCK_TIME].show) {
        lv_obj_add_flag(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_TIME], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_FORMAT], LV_OBJ_FLAG_HIDDEN);
        return;
    }

    lv_label_set_text(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_TIME], clock_time);
    lv_label_set_text(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_FORMAT], clock_format);
    lv_obj_set_style_text_color(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_TIME], lv_color_make(255, 255, 255), 0);
    lv_obj_set_style_text_color(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_FORMAT], lv_color_make(255, 255, 255), 0);
    lv_obj_clear_flag(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_TIME], LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_FORMAT], LV_OBJ_FLAG_HIDDEN);
}

void osd_clock_show(bool bShow) {
    // Update clock
    rtc_get_clock_osd_str(clock_date, sizeof(clock_date),
                          clock_time, sizeof(clock_time),
                          clock_format, sizeof(clock_format));

    osd_clock_date_show(bShow);
    osd_clock_time_show(bShow);
}

void osd_topfan_show(bool bShow) {
    char buf[128];
    if (!bShow || !g_setting.osd.element[OSD_GOGGLE_TOPFAN_SPEED].show) {
        lv_obj_add_flag(g_osd_hdzero.topfan_speed[is_fhd], LV_OBJ_FLAG_HIDDEN);
        return;
    }

    if (g_setting.fans.top_speed > 5)
        return;
    osd_resource_path(buf, "fan%d.bmp", is_fhd, fan_speed.top);
    lv_img_set_src(g_osd_hdzero.topfan_speed[is_fhd], buf);
    lv_obj_clear_flag(g_osd_hdzero.topfan_speed[is_fhd], LV_OBJ_FLAG_HIDDEN);
}

void osd_vrxtemp_show() {
    if (g_temperature.is_overheat && g_setting.osd.element[OSD_GOGGLE_VRX_TEMP].show) {
        osd_warning_show(g_osd_hdzero.vrx_temp[is_fhd], VrxTemp7_gif);
    } else
        lv_obj_add_flag(g_osd_hdzero.vrx_temp[is_fhd], LV_OBJ_FLAG_HIDDEN);
}

void osd_vlq_show(bool bShow) {
    char buf[128];
    if (!bShow || !g_setting.osd.element[OSD_GOGGLE_VLQ].show) {
        lv_obj_add_flag(g_osd_hdzero.vlq[is_fhd], LV_OBJ_FLAG_HIDDEN);
        return;
    }

    if (link_quality > 8)
        return;
    if (rx_status[0].rx_valid || rx_status[1].rx_valid) {
        osd_resource_path(buf, "VLQ%d.bmp", is_fhd, link_quality + 1);
    } else {
        osd_resource_path(buf, "%s", is_fhd, "VLQ1.bmp");
    }

    lv_img_set_src(g_osd_hdzero.vlq[is_fhd], buf);
    lv_obj_clear_flag(g_osd_hdzero.vlq[is_fhd], LV_OBJ_FLAG_HIDDEN);
}

void osd_analog_rssi_update_location() {
    if (g_setting.osd.embedded_mode == EMBEDDED_4x3)
        lv_obj_set_pos(analog_rssi_bar, g_setting.osd.element[OSD_GOGGLE_ANT0].position.mode_4_3.x, g_setting.osd.element[OSD_GOGGLE_ANT0].position.mode_4_3.y + 14);
    else
        lv_obj_set_pos(analog_rssi_bar, g_setting.osd.element[OSD_GOGGLE_ANT0].position.mode_16_9.x, g_setting.osd.element[OSD_GOGGLE_ANT0].position.mode_16_9.y + 14);
}

void osd_analog_rssi_create() {

    pthread_mutex_lock(&lvgl_mutex);
    analog_rssi_bar = lv_bar_create(scr_osd[0]);
    lv_obj_set_size(analog_rssi_bar, 128, 16);

    osd_analog_rssi_update_location();

    lv_bar_set_value(analog_rssi_bar, 75, LV_ANIM_OFF);
    lv_obj_set_style_border_width(analog_rssi_bar, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(analog_rssi_bar, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(analog_rssi_bar, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(analog_rssi_bar, 0, LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(analog_rssi_bar, lv_color_hex(0x404040), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(analog_rssi_bar, lv_color_hex(0x00FF00), LV_PART_INDICATOR | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(analog_rssi_bar, lv_color_hex(0x202020), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(analog_rssi_bar, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_add_flag(analog_rssi_bar, LV_OBJ_FLAG_HIDDEN);

    pthread_mutex_unlock(&lvgl_mutex);
}

void osd_analog_rssi_show(bool bShow) {
    char buf[128];
    // static uint8_t cnt = 0;

    if (!bShow) {
        lv_obj_add_flag(analog_rssi_bar, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    lv_obj_clear_flag(analog_rssi_bar, LV_OBJ_FLAG_HIDDEN);

    int rssi_volt_mv;

    if (g_setting.analog_rssi.calib_min == g_setting.analog_rssi.calib_max)
        rssi_volt_mv = 0;
    else {
        rssi_volt_mv = rtc6715.rssi;
        if (rssi_volt_mv <= g_setting.analog_rssi.calib_min)
            rssi_volt_mv = 0;
        else if (rssi_volt_mv >= g_setting.analog_rssi.calib_max)
            rssi_volt_mv = 100;
        else
            rssi_volt_mv = (rssi_volt_mv - g_setting.analog_rssi.calib_min) * 100 / (g_setting.analog_rssi.calib_max - g_setting.analog_rssi.calib_min);
    }

    lv_bar_set_value(analog_rssi_bar, rssi_volt_mv, LV_ANIM_OFF);
}

///////////////////////////////////:////////////////////////////////////////////
// OSD channel
// channel_osd_mode
//  = 0x80 | Channel, while tuning (see ui_tuner.c)
//  = 0x00 | Channel Show Time
uint8_t channel_osd_mode;

char *channel2str(uint8_t is_hdzero, uint8_t is_lowband, uint8_t channel) // channel=[1:18]
{
    static char *hdzero_channel_name[2][BASE_CH_NUM] = {
        {"R1", "R2", "R3", "R4", "R5", "R6", "R7", "R8", "E1", "F1", "F2", "F4"},
        {"L1", "L2", "L3", "L4", "L5", "L6", "L7", "L8", "  ", "  ", "  ", "  "},
    };

    static char *analog_channel_name[48] = {
        "A1", "A2", "A3", "A4", "A5", "A6", "A7", "A8",
        "B1", "B2", "B3", "B4", "B5", "B6", "B7", "B8",
        "E1", "E2", "E3", "E4", "E5", "E6", "E7", "E8",
        "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8",
        "R1", "R2", "R3", "R4", "R5", "R6", "R7", "R8",
        "L1", "L2", "L3", "L4", "L5", "L6", "L7", "L8"};

    if (is_hdzero) {
        if ((channel > 0) && (channel <= HDZERO_CHANNEL_NUM))
            return hdzero_channel_name[is_lowband][channel - 1];
        else
            return hdzero_channel_name[is_lowband][0];
    } else {
        return analog_channel_name[channel - 1];
    }
}

void osd_channel_show(bool bShow) {
    const bool is_hdzero = g_source_info.source == SOURCE_HDZERO;
    const uint8_t ch = is_hdzero ? g_setting.scan.channel & 0x7F : g_setting.source.analog_channel & 0x7F;
    char buf[32];

    if (!is_hdzero && g_source_info.source != SOURCE_AV_MODULE) {
        bShow = false;
    }

    if (bShow && channel_osd_mode && g_setting.osd.element[OSD_GOGGLE_CHANNEL].show) {
        snprintf(buf, sizeof(buf), "CH:%s", channel2str(is_hdzero, g_setting.source.hdzero_band, ch));
        lv_label_set_text(g_osd_hdzero.channel[is_fhd], buf);
        lv_obj_clear_flag(g_osd_hdzero.channel[is_fhd], LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(g_osd_hdzero.channel[is_fhd], LV_OBJ_FLAG_HIDDEN);
    }
}

static void osd_object_set_pos(uint8_t fhd, lv_obj_t *obj, setting_osd_goggle_element_positions_t *pos) {
    int x = (g_setting.osd.embedded_mode == EMBEDDED_16x9) ? pos->mode_16_9.x : pos->mode_4_3.x;
    int y = (g_setting.osd.embedded_mode == EMBEDDED_16x9) ? pos->mode_16_9.y : pos->mode_4_3.y;

    if (fhd) {
        x += x >> 1;
        y += y >> 1;
    }
    lv_obj_set_pos(obj, x, y);
}

static void osd_object_create_gif(uint8_t fhd, lv_obj_t **obj, const char *img, setting_osd_goggle_element_positions_t *pos, lv_obj_t *so) {
    *obj = lv_gif_create(so);
    lv_gif_set_src(*obj, img);
    if (fhd)
        lv_obj_set_size(*obj, 54, 54);
    else
        lv_obj_set_size(*obj, 36, 36);
    osd_object_set_pos(fhd, *obj, pos);
}

static void osd_object_create_img(uint8_t fhd, lv_obj_t **obj, const char *img, setting_osd_goggle_element_positions_t *pos, lv_obj_t *so) {
    *obj = lv_img_create(so);
    lv_img_set_src(*obj, img);
    if (fhd)
        lv_obj_set_size(*obj, 54, 54);
    else
        lv_obj_set_size(*obj, 36, 36);
    osd_object_set_pos(fhd, *obj, pos);
}

#define TEXT_OUTLINE 2
#define TEXT_MARGIN  (TEXT_OUTLINE + 2) // some letters are higher than the line

// Draws a black outline below the text. The video only shows where a pixel is exactly
// the background color, so the outline gets a hard edge: a soft one leaves a gray fringe.
static void osd_text_outline_cb(lv_event_t *e) {
    lv_obj_t *obj = lv_event_get_target(e);

    if (lv_event_get_code(e) == LV_EVENT_REFR_EXT_DRAW_SIZE) {
        lv_event_set_ext_draw_size(e, TEXT_MARGIN);
        return;
    }

    if (lv_obj_get_style_text_opa(obj, 0) < LV_OPA_COVER) // faded in the position editor
        return;

    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    const uint8_t video = lv_obj_get_style_bg_color(lv_obj_get_parent(obj), 0).ch.red;
    lv_draw_label_dsc_t dsc;
    lv_area_t content, area;

    lv_draw_label_dsc_init(&dsc);
    lv_obj_init_draw_label_dsc(obj, LV_PART_MAIN, &dsc);
    dsc.color = lv_color_black();
    lv_obj_get_content_coords(obj, &content);

    for (int y = -TEXT_OUTLINE; y <= TEXT_OUTLINE; y++) {
        for (int x = -TEXT_OUTLINE; x <= TEXT_OUTLINE; x++) {
            if (abs(x) + abs(y) > TEXT_OUTLINE + 1 || (!x && !y))
                continue;
            lv_area_copy(&area, &content);
            lv_area_move(&area, x, y);
            lv_draw_label(ctx, &dsc, &area, lv_label_get_text(obj), NULL);
        }
    }

    lv_area_copy(&area, &content);
    lv_area_increase(&area, TEXT_MARGIN, TEXT_MARGIN);
    if (!_lv_area_intersect(&area, &area, ctx->clip_area))
        return;

    const lv_coord_t stride = lv_area_get_width(ctx->buf_area);
    for (lv_coord_t y = area.y1; y <= area.y2; y++) {
        lv_color_t *px = (lv_color_t *)ctx->buf + (y - ctx->buf_area->y1) * stride + area.x1 - ctx->buf_area->x1;
        for (lv_coord_t x = area.x1; x <= area.x2; x++, px++) {
            if (px->ch.red != px->ch.green || px->ch.red != px->ch.blue || px->ch.red >= video)
                continue;
            *px = px->ch.red < video / 2 ? lv_color_black() : lv_color_make(video, video, video);
        }
    }
}

static void osd_object_create_label(uint8_t fhd, lv_obj_t **obj, char *text, setting_osd_goggle_element_positions_t *pos, lv_obj_t *so) {
    *obj = lv_label_create(so);
    lv_label_set_text(*obj, text);
    lv_obj_add_event_cb(*obj, osd_text_outline_cb, LV_EVENT_REFR_EXT_DRAW_SIZE, NULL);
    lv_obj_add_event_cb(*obj, osd_text_outline_cb, LV_EVENT_DRAW_MAIN_BEGIN, NULL);
    lv_obj_refresh_ext_draw_size(*obj);
    osd_object_set_pos(fhd, *obj, pos);

    lv_obj_set_style_text_color(*obj, lv_color_make(255, 255, 255), 0);
}

void osd_show(bool show) {
    if (show)
        lv_obj_clear_flag(scr_osd[is_fhd], LV_OBJ_FLAG_HIDDEN);
    else {
        lv_obj_add_flag(scr_osd[0], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(scr_osd[1], LV_OBJ_FLAG_HIDDEN);
    }
}

uint8_t RSSI2Ant(uint8_t rssi) {
    uint8_t ret, thr[5] = {0x10, 0x30, 0x50, 0x70, 0x90};

    if (rssi < thr[0])
        ret = 6;
    else if (rssi < thr[1])
        ret = 5;
    else if (rssi < thr[2])
        ret = 4;
    else if (rssi < thr[3])
        ret = 3;
    else if (rssi < thr[4])
        ret = 2;
    else
        ret = 1;

    return ret;
}

bool fhd_change() {
    if (fhd_req) {
        osd_show(false);

#if defined(HDZGOGGLE) || defined(HDZGOGGLE2)
        if (fhd_req == 1) {
            lvgl_switch_to_1080p();
            osd_fhd(1);
            // LOGI("fhd_change to 1080p");
        } else {
            lvgl_switch_to_720p();
            osd_fhd(0);
            // LOGI("fhd_change to 720p");
        }
#elif defined(HDZBOXPRO)
        lvgl_switch_to_720p();
        osd_fhd(0);
        // LOGI("fhd_change to 720p");
#endif

        osd_clear();
        osd_show(true);
        lv_timer_handler();
        fhd_req = 0;
        return true;
    }
    return false;
}

static int preview_selected = 0;

static lv_obj_t *osd_element_object(int element, uint8_t fhd) {
    switch (element) {
    case OSD_GOGGLE_TOPFAN_SPEED:
        return g_osd_hdzero.topfan_speed[fhd];
    case OSD_GOGGLE_LATENCY_LOCK:
        return g_osd_hdzero.latency_lock[fhd];
    case OSD_GOGGLE_VTX_TEMP:
        return g_osd_hdzero.vtx_temp[fhd];
    case OSD_GOGGLE_VRX_TEMP:
        return g_osd_hdzero.vrx_temp[fhd];
    case OSD_GOGGLE_BATTERY_LOW:
        return g_osd_hdzero.battery_low[fhd];
    case OSD_GOGGLE_BATTERY_VOLTAGE:
        return g_osd_hdzero.battery_voltage[fhd];
    case OSD_GOGGLE_CLOCK_DATE:
        return g_osd_hdzero.clock[fhd][OSD_CLOCK_DATE];
    case OSD_GOGGLE_CLOCK_TIME:
        return g_osd_hdzero.clock[fhd][OSD_CLOCK_TIME];
    case OSD_GOGGLE_CHANNEL:
        return g_osd_hdzero.channel[fhd];
    case OSD_GOGGLE_SD_REC:
        return g_osd_hdzero.sd_rec[fhd];
    case OSD_GOGGLE_VLQ:
        return g_osd_hdzero.vlq[fhd];
    case OSD_GOGGLE_ANT0:
        return g_osd_hdzero.ant0[fhd];
    case OSD_GOGGLE_ANT1:
        return g_osd_hdzero.ant1[fhd];
    case OSD_GOGGLE_ANT2:
        return g_osd_hdzero.ant2[fhd];
    case OSD_GOGGLE_ANT3:
        return g_osd_hdzero.ant3[fhd];
    case OSD_GOGGLE_TEMP_TOP:
        return g_osd_hdzero.osd_tempe[fhd][0];
    case OSD_GOGGLE_TEMP_LEFT:
        return g_osd_hdzero.osd_tempe[fhd][1];
    case OSD_GOGGLE_TEMP_RIGHT:
        return g_osd_hdzero.osd_tempe[fhd][2];
    default:
        return NULL;
    }
}

// Elements that are turned off are dimmed, the selected one gets a frame.
static void osd_preview_style(lv_obj_t *obj, bool show, bool selected) {
    const lv_opa_t opa = show ? LV_OPA_COVER : LV_OPA_50;
    const lv_coord_t width = selected ? 4 : 0;

    if (lv_obj_get_style_text_opa(obj, 0) != opa) {
        lv_obj_set_style_text_opa(obj, opa, 0);
        lv_obj_set_style_img_opa(obj, opa, 0);
    }
    if (lv_obj_get_style_outline_width(obj, 0) != width) {
        lv_obj_set_style_outline_color(obj, style_highlight_color(), 0);
        lv_obj_set_style_outline_pad(obj, 2, 0);
        lv_obj_set_style_outline_width(obj, width, 0);
    }
}

void osd_show_all_elements() {
    for (int i = 0; i < OSD_GOGGLE_NUM; i++) {
        lv_obj_t *obj = osd_element_object(i, is_fhd);
        if (!obj)
            continue;

        const bool show = g_setting.osd.element[i].show;
        osd_preview_style(obj, show, i == preview_selected);
        lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
        if (i == OSD_GOGGLE_CLOCK_TIME) {
            osd_preview_style(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_FORMAT], show, false);
            lv_obj_clear_flag(g_osd_hdzero.clock[is_fhd][OSD_CLOCK_FORMAT], LV_OBJ_FLAG_HIDDEN);
        }
    }
}

static void osd_preview_end() {
    for (int fhd = 0; fhd < 2; fhd++) {
        for (int i = 0; i < OSD_GOGGLE_NUM; i++) {
            lv_obj_t *obj = osd_element_object(i, fhd);
            if (!obj)
                continue;

            osd_preview_style(obj, true, false);
            if (!g_setting.osd.element[i].show)
                lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
        }
        osd_preview_style(g_osd_hdzero.clock[fhd][OSD_CLOCK_FORMAT], true, false);
        if (!g_setting.osd.element[OSD_GOGGLE_CLOCK_TIME].show)
            lv_obj_add_flag(g_osd_hdzero.clock[fhd][OSD_CLOCK_FORMAT], LV_OBJ_FLAG_HIDDEN);
    }
}

void osd_preview_select(int element) {
    preview_selected = element;
}

bool osd_preview_get_area(lv_area_t *area) {
    lv_obj_t *obj = osd_element_object(preview_selected, is_fhd);
    if (!obj)
        return false;
    lv_obj_get_coords(obj, area);
    return true;
}

void osd_elements_set_dummy_sources() {
    char buf[128];

    osd_resource_path(buf, "%s", is_fhd, VtxTemp1_bmp);
    lv_img_set_src(g_osd_hdzero.vtx_temp[is_fhd], buf);

    osd_resource_path(buf, "%s", is_fhd, ant2_bmp);
    lv_img_set_src(g_osd_hdzero.ant0[is_fhd], buf);

    osd_resource_path(buf, "%s", is_fhd, ant3_bmp);
    lv_img_set_src(g_osd_hdzero.ant1[is_fhd], buf);

    osd_resource_path(buf, "%s", is_fhd, ant4_bmp);
    lv_img_set_src(g_osd_hdzero.ant2[is_fhd], buf);

    osd_resource_path(buf, "%s", is_fhd, ant5_bmp);
    lv_img_set_src(g_osd_hdzero.ant3[is_fhd], buf);

    osd_resource_path(buf, "%s", is_fhd, recording_bmp);
    lv_img_set_src(g_osd_hdzero.sd_rec[is_fhd], buf);

    osd_resource_path(buf, "%s", is_fhd, VLQ9_bmp);
    lv_img_set_src(g_osd_hdzero.vlq[is_fhd], buf);

    osd_resource_path(buf, "%s", is_fhd, fan5_bmp);
    lv_img_set_src(g_osd_hdzero.topfan_speed[is_fhd], buf);
}

#define FC_OSD_CHECK_PERIOD 200 // 25ms
void osd_hdzero_update(void) {
    static bool in_preview = false;
    char buf[128], i;

    if (g_osd_update_cnt < FC_OSD_CHECK_PERIOD)
        g_osd_update_cnt++;
    else if (g_osd_update_cnt == FC_OSD_CHECK_PERIOD) {
        osd_clear();
        g_osd_update_cnt++;
    }

    if (fhd_change())
        return;

    for (int fhd = 0; fhd < OSD_RESOURCE_TOTAL; fhd++) {
        if (text_fonts[fhd].changed)
            osd_text_font_update(fhd);
    }

    // if the user is in the osd element position settings, show all elements
    if (g_app_state == APP_STATE_OSD_ELEMENT_PREV) {
        // show actual value so text length is correct, to make it easier to position
        osd_battery_voltage_show(true);

        // show actual date/time/format, to make it easier to position
        osd_clock_show(true);

        // some elements might not be visible, set dummy sources to show them
        osd_elements_set_dummy_sources();
        osd_show_all_elements();
        in_preview = true;
        return;
    }
    if (in_preview) {
        osd_preview_end();
        in_preview = false;
    }

    bool source_is_hdzero = (g_source_info.source == SOURCE_HDZERO);
    bool source_is_analog = (g_source_info.source == SOURCE_AV_MODULE);
    bool showRXOSD = false;

#if defined(HDZGOGGLE)
    if (source_is_hdzero || source_is_analog) {
        showRXOSD = g_setting.osd.is_visible;
    }
#elif defined(HDZBOXPRO) || defined(HDZGOGGLE2)
    if (source_is_hdzero || source_is_analog) {
        showRXOSD = g_setting.osd.is_visible;
    }
#endif

    osd_rec_show(g_setting.osd.is_visible);
    osd_llock_show(g_setting.osd.is_visible);
    osd_topfan_show(g_setting.osd.is_visible);
    osd_battery_voltage_show(g_setting.osd.is_visible);
    osd_clock_show(g_setting.osd.is_visible);

    osd_vrxtemp_show();

    if (showRXOSD && source_is_hdzero && g_osd_hdzero.vtx_temp[is_fhd]) {
        if (vtxTempInfo & 0x80) {
            i = vtxTempInfo & 0xF;
            if (i == 0)
                i = 1;
            else if (i > 8)
                i = 8;
            osd_resource_path(buf, "VtxTemp%d.bmp", is_fhd, i);
        } else {
            osd_resource_path(buf, "%s", is_fhd, blank_bmp);
        }
        lv_img_set_src(g_osd_hdzero.vtx_temp[is_fhd], buf);
    }

    if (showRXOSD && source_is_hdzero && g_setting.osd.element[OSD_GOGGLE_VTX_TEMP].show)
        lv_obj_clear_flag(g_osd_hdzero.vtx_temp[is_fhd], LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_add_flag(g_osd_hdzero.vtx_temp[is_fhd], LV_OBJ_FLAG_HIDDEN);

    osd_channel_show(showRXOSD);
    osd_vlq_show(showRXOSD && source_is_hdzero);

#if defined(HDZBOXPRO) || defined(HDZGOGGLE2)
    osd_analog_rssi_show(showRXOSD && source_is_analog && g_setting.source.analog_module == SETTING_SOURCES_ANALOG_MODULE_INTERNAL);
#elif defined(HDZGOGGLE)
    osd_analog_rssi_show(showRXOSD && source_is_analog);
#endif

    osd_battery_low_show();

    osd_resource_path(buf, "ant%d.bmp", is_fhd, RSSI2Ant(rx_status[0].rx_rssi[1]));
    lv_img_set_src(g_osd_hdzero.ant0[is_fhd], buf);

    osd_resource_path(buf, "ant%d.bmp", is_fhd, RSSI2Ant(rx_status[0].rx_rssi[0]));
    lv_img_set_src(g_osd_hdzero.ant1[is_fhd], buf);

    osd_resource_path(buf, "ant%d.bmp", is_fhd, RSSI2Ant(rx_status[1].rx_rssi[1]));
    lv_img_set_src(g_osd_hdzero.ant2[is_fhd], buf);

    osd_resource_path(buf, "ant%d.bmp", is_fhd, RSSI2Ant(rx_status[1].rx_rssi[0]));
    lv_img_set_src(g_osd_hdzero.ant3[is_fhd], buf);

    if (showRXOSD && source_is_hdzero && g_setting.osd.element[OSD_GOGGLE_ANT0].show)
        lv_obj_clear_flag(g_osd_hdzero.ant0[is_fhd], LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_add_flag(g_osd_hdzero.ant0[is_fhd], LV_OBJ_FLAG_HIDDEN);

    if (showRXOSD && source_is_hdzero && g_setting.osd.element[OSD_GOGGLE_ANT1].show)
        lv_obj_clear_flag(g_osd_hdzero.ant1[is_fhd], LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_add_flag(g_osd_hdzero.ant1[is_fhd], LV_OBJ_FLAG_HIDDEN);

    if (showRXOSD && source_is_hdzero && g_setting.osd.element[OSD_GOGGLE_ANT2].show)
        lv_obj_clear_flag(g_osd_hdzero.ant2[is_fhd], LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_add_flag(g_osd_hdzero.ant2[is_fhd], LV_OBJ_FLAG_HIDDEN);

    if (showRXOSD && source_is_hdzero && g_setting.osd.element[OSD_GOGGLE_ANT3].show)
        lv_obj_clear_flag(g_osd_hdzero.ant3[is_fhd], LV_OBJ_FLAG_HIDDEN);
    else
        lv_obj_add_flag(g_osd_hdzero.ant3[is_fhd], LV_OBJ_FLAG_HIDDEN);

    if (g_setting.storage.selftest) {
        snprintf(buf, sizeof(buf), "T:%d-%d", fan_speed.top, g_temperature.top / 10);
        lv_label_set_text(g_osd_hdzero.osd_tempe[is_fhd][0], buf);
#if defined(HDZGOGGLE) || defined(HDZGOGGLE2)
        snprintf(buf, sizeof(buf), "L:%d-%d", fan_speed.left, g_temperature.left / 10);
        lv_label_set_text(g_osd_hdzero.osd_tempe[is_fhd][1], buf);

        snprintf(buf, sizeof(buf), "R:%d-%d", fan_speed.right, g_temperature.right / 10);
        lv_label_set_text(g_osd_hdzero.osd_tempe[is_fhd][2], buf);
#elif defined(HDZBOXPRO)

#endif
    }
}

int osd_clear(void) {
    clear_screen();
    elrs_clear_osd();
    osd_signal_update();
    return 0;
}

static int draw_osd_on_screen(uint8_t row, uint8_t col) {
    pthread_mutex_lock(&lvgl_mutex);
    int index = osd_buf_shadow[row][col];
    if (is_fhd)
        lv_img_set_src(img_arr[is_fhd][row][col], &osd_font_fhd.data[index]);
    else
        lv_img_set_src(img_arr[is_fhd][row][col], &osd_font_hd.data[index]);
    pthread_mutex_unlock(&lvgl_mutex);

    return 0;
}

// Places AM/PM next to the time
static void osd_clock_format_set_pos(uint8_t fhd) {
    setting_osd_goggle_element_positions_t position = g_setting.osd.element[OSD_GOGGLE_CLOCK_TIME].position;
    position.mode_4_3.x += clock_format_offsets[fhd];
    position.mode_16_9.x += clock_format_offsets[fhd];
    osd_object_set_pos(fhd, g_osd_hdzero.clock[fhd][OSD_CLOCK_FORMAT], &position);
}

static void osd_text_font_update(uint8_t fhd) {
    osd_text_font_t *text = &text_fonts[fhd];
    const lv_font_t *font = NULL;
    lv_point_t size;

    text->changed = false;
    if (text->from_glyphs) {
        if (fhd)
            font = osd_font_from_glyphs(fhd, &osdFont_fhd[0][0][0][0], OSD_WIDTH_FHD, OSD_HEIGHT_FHD, text->font);
        else
            font = osd_font_from_glyphs(fhd, &osdFont_hd[0][0][0][0], OSD_WIDTH_HD, OSD_HEIGHT_HD, text->font);
    }
    if (!font)
        font = text->font;

    lv_obj_t *labels[] = {
        g_osd_hdzero.battery_voltage[fhd],
        g_osd_hdzero.clock[fhd][OSD_CLOCK_DATE],
        g_osd_hdzero.clock[fhd][OSD_CLOCK_TIME],
        g_osd_hdzero.clock[fhd][OSD_CLOCK_FORMAT],
        g_osd_hdzero.channel[fhd],
        g_osd_hdzero.osd_tempe[fhd][0],
        g_osd_hdzero.osd_tempe[fhd][1],
        g_osd_hdzero.osd_tempe[fhd][2],
    };
    for (int i = 0; i < sizeof(labels) / sizeof(labels[0]); i++) {
        if (labels[i])
            lv_obj_set_style_text_font(labels[i], font, 0);
    }

    // next to the widest time, so that it does not move; positions are those of the 720p video
    lv_txt_get_size(&size, "00:00:00", font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    size.x += fhd ? 9 : 6;
    clock_format_offsets[fhd] = fhd ? size.x * 2 / 3 : size.x;
    osd_clock_format_set_pos(fhd);
}

static void embedded_osd_init(uint8_t fhd) {
    char buf[128];
    lv_obj_t *so;

    fhd &= 1;
    so = scr_osd[fhd];

    osd_resource_path(buf, "%s", fhd, fan1_bmp);
    osd_object_create_img(fhd, &g_osd_hdzero.topfan_speed[fhd], buf, &g_setting.osd.element[OSD_GOGGLE_TOPFAN_SPEED].position, so);

    osd_resource_path(buf, "%s", fhd, VtxTemp1_bmp);
    osd_object_create_img(fhd, &g_osd_hdzero.vtx_temp[fhd], buf, &g_setting.osd.element[OSD_GOGGLE_VTX_TEMP].position, so);

    osd_resource_path(buf, "%s", fhd, lowBattery_gif);
    osd_object_create_gif(fhd, &g_osd_hdzero.battery_low[fhd], buf, &g_setting.osd.element[OSD_GOGGLE_BATTERY_LOW].position, so);

    osd_object_create_label(fhd, &g_osd_hdzero.battery_voltage[fhd], "1S 0.0V", &g_setting.osd.element[OSD_GOGGLE_BATTERY_VOLTAGE].position, so);
    lv_obj_set_style_bg_color(g_osd_hdzero.battery_voltage[fhd], lv_color_hex(0x010101), LV_PART_MAIN);

    osd_resource_path(buf, "%s", fhd, VrxTemp7_gif);
    osd_object_create_gif(fhd, &g_osd_hdzero.vrx_temp[fhd], buf, &g_setting.osd.element[OSD_GOGGLE_VRX_TEMP].position, so);

    osd_resource_path(buf, "%s", fhd, LLOCK_bmp);
    osd_object_create_img(fhd, &g_osd_hdzero.latency_lock[fhd], buf, &g_setting.osd.element[OSD_GOGGLE_LATENCY_LOCK].position, so);

    osd_object_create_label(fhd, &g_osd_hdzero.clock[fhd][OSD_CLOCK_DATE], clock_date, &g_setting.osd.element[OSD_GOGGLE_CLOCK_DATE].position, so);
    lv_obj_set_style_bg_color(g_osd_hdzero.clock[fhd][OSD_CLOCK_DATE], lv_color_hex(0x010101), LV_PART_MAIN);

    osd_object_create_label(fhd, &g_osd_hdzero.clock[fhd][OSD_CLOCK_TIME], clock_time, &g_setting.osd.element[OSD_GOGGLE_CLOCK_TIME].position, so);
    lv_obj_set_style_bg_color(g_osd_hdzero.clock[fhd][OSD_CLOCK_TIME], lv_color_hex(0x010101), LV_PART_MAIN);

    osd_object_create_label(fhd, &g_osd_hdzero.clock[fhd][OSD_CLOCK_FORMAT], clock_format, &g_setting.osd.element[OSD_GOGGLE_CLOCK_TIME].position, so);
    lv_obj_set_style_bg_color(g_osd_hdzero.clock[fhd][OSD_CLOCK_FORMAT], lv_color_hex(0x010101), LV_PART_MAIN);

    osd_object_create_label(fhd, &g_osd_hdzero.channel[fhd], "CH:-- ", &g_setting.osd.element[OSD_GOGGLE_CHANNEL].position, so);
    lv_obj_set_style_bg_color(g_osd_hdzero.channel[fhd], lv_color_hex(0x010101), LV_PART_MAIN);
    channel_osd_mode = 0;

    osd_resource_path(buf, "%s", fhd, noSdcard_bmp);
    osd_object_create_img(fhd, &g_osd_hdzero.sd_rec[fhd], buf, &g_setting.osd.element[OSD_GOGGLE_SD_REC].position, so);

    osd_resource_path(buf, "%s", fhd, VLQ1_bmp);
    osd_object_create_img(fhd, &g_osd_hdzero.vlq[fhd], buf, &g_setting.osd.element[OSD_GOGGLE_VLQ].position, so);

    osd_resource_path(buf, "%s", fhd, ant1_bmp);
    osd_object_create_img(fhd, &g_osd_hdzero.ant0[fhd], buf, &g_setting.osd.element[OSD_GOGGLE_ANT0].position, so);
    osd_object_create_img(fhd, &g_osd_hdzero.ant1[fhd], buf, &g_setting.osd.element[OSD_GOGGLE_ANT1].position, so);
    osd_object_create_img(fhd, &g_osd_hdzero.ant2[fhd], buf, &g_setting.osd.element[OSD_GOGGLE_ANT2].position, so);
    osd_object_create_img(fhd, &g_osd_hdzero.ant3[fhd], buf, &g_setting.osd.element[OSD_GOGGLE_ANT3].position, so);

    if (g_setting.storage.selftest) {
        osd_object_create_label(fhd, &g_osd_hdzero.osd_tempe[fhd][0], "TOP:-.- oC", &g_setting.osd.element[OSD_GOGGLE_TEMP_TOP].position, so);
#if defined(HDZGOGGLE) || defined(HDZGOGGLE2)
        osd_object_create_label(fhd, &g_osd_hdzero.osd_tempe[fhd][1], "LEFT:-.- oC", &g_setting.osd.element[OSD_GOGGLE_TEMP_LEFT].position, so);
        osd_object_create_label(fhd, &g_osd_hdzero.osd_tempe[fhd][2], "RIGHT:-.- oC", &g_setting.osd.element[OSD_GOGGLE_TEMP_RIGHT].position, so);
#elif defined(HDZBOXPRO)

#endif
    }

    osd_text_font_update(fhd);
}

void osd_update_element_positions() {
    osd_object_set_pos(is_fhd, g_osd_hdzero.topfan_speed[is_fhd], &g_setting.osd.element[OSD_GOGGLE_TOPFAN_SPEED].position);
    osd_object_set_pos(is_fhd, g_osd_hdzero.vtx_temp[is_fhd], &g_setting.osd.element[OSD_GOGGLE_VTX_TEMP].position);
    osd_object_set_pos(is_fhd, g_osd_hdzero.battery_low[is_fhd], &g_setting.osd.element[OSD_GOGGLE_BATTERY_LOW].position);
    osd_object_set_pos(is_fhd, g_osd_hdzero.battery_voltage[is_fhd], &g_setting.osd.element[OSD_GOGGLE_BATTERY_VOLTAGE].position);
    osd_object_set_pos(is_fhd, g_osd_hdzero.vrx_temp[is_fhd], &g_setting.osd.element[OSD_GOGGLE_VRX_TEMP].position);
    osd_object_set_pos(is_fhd, g_osd_hdzero.latency_lock[is_fhd], &g_setting.osd.element[OSD_GOGGLE_LATENCY_LOCK].position);
    osd_object_set_pos(is_fhd, g_osd_hdzero.sd_rec[is_fhd], &g_setting.osd.element[OSD_GOGGLE_SD_REC].position);
    osd_object_set_pos(is_fhd, g_osd_hdzero.vlq[is_fhd], &g_setting.osd.element[OSD_GOGGLE_VLQ].position);

    osd_object_set_pos(is_fhd, g_osd_hdzero.clock[is_fhd][OSD_CLOCK_DATE], &g_setting.osd.element[OSD_GOGGLE_CLOCK_DATE].position);
    osd_object_set_pos(is_fhd, g_osd_hdzero.clock[is_fhd][OSD_CLOCK_TIME], &g_setting.osd.element[OSD_GOGGLE_CLOCK_TIME].position);
    osd_clock_format_set_pos(is_fhd);

    osd_object_set_pos(is_fhd, g_osd_hdzero.channel[is_fhd], &g_setting.osd.element[OSD_GOGGLE_CHANNEL].position);
    osd_object_set_pos(is_fhd, g_osd_hdzero.ant0[is_fhd], &g_setting.osd.element[OSD_GOGGLE_ANT0].position);
    osd_object_set_pos(is_fhd, g_osd_hdzero.ant1[is_fhd], &g_setting.osd.element[OSD_GOGGLE_ANT1].position);
    osd_object_set_pos(is_fhd, g_osd_hdzero.ant2[is_fhd], &g_setting.osd.element[OSD_GOGGLE_ANT2].position);
    osd_object_set_pos(is_fhd, g_osd_hdzero.ant3[is_fhd], &g_setting.osd.element[OSD_GOGGLE_ANT3].position);

#if defined(HDZBOXPRO) || defined(HDZGOGGLE2)
    osd_analog_rssi_update_location();
#elif defined(HDZGOGGLE)
    osd_analog_rssi_update_location();
#endif

    if (g_setting.storage.selftest) {
        osd_object_set_pos(is_fhd, g_osd_hdzero.osd_tempe[is_fhd][0], &g_setting.osd.element[OSD_GOGGLE_TEMP_TOP].position);

#if defined(HDZGOGGLE) || defined(HDZGOGGLE2)
        osd_object_set_pos(is_fhd, g_osd_hdzero.osd_tempe[is_fhd][1], &g_setting.osd.element[OSD_GOGGLE_TEMP_LEFT].position);
        osd_object_set_pos(is_fhd, g_osd_hdzero.osd_tempe[is_fhd][2], &g_setting.osd.element[OSD_GOGGLE_TEMP_RIGHT].position);
#elif defined(HDZBOXPRO)

#endif
    }
}

static void fc_osd_init(uint8_t fhd, uint16_t OFFSET_X, uint16_t OFFSET_Y) {
    uint8_t osd_width = fhd ? OSD_WIDTH_FHD : OSD_WIDTH_HD;
    uint8_t osd_height = fhd ? OSD_HEIGHT_FHD : OSD_HEIGHT_HD;

    load_fc_osd_font(fhd);

    for (int i = 0; i < HD_VMAX; i++) {
        for (int j = 0; j < HD_HMAX; j++) {
            pthread_mutex_lock(&lvgl_mutex);
            img_arr[fhd][i][j] = lv_img_create(scr_osd[fhd]);
            lv_obj_set_size(img_arr[fhd][i][j], osd_width, osd_height);
            lv_obj_set_pos(img_arr[fhd][i][j], j * osd_width + OFFSET_X, i * osd_height + OFFSET_Y);
            pthread_mutex_unlock(&lvgl_mutex);
        }
    }

#if defined(HDZBOXPRO) || defined(HDZGOGGLE2) || defined(HDZGOGGLE)
    if (!fhd) {
        osd_analog_rssi_create();
    }
#endif
}

static void create_osd_scr(void) {
    scr_main = lv_scr_act();
    for (uint8_t i = 0; i < 2; i++) {
        scr_osd[i] = lv_obj_create(scr_main);
        lv_obj_clear_flag(scr_main, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(scr_osd[i], LV_OBJ_FLAG_SCROLLABLE);
        if (i)
            lv_obj_set_size(scr_osd[i], DRAW_HOR_RES_FHD, DRAW_VER_RES_FHD);
        else
            lv_obj_set_size(scr_osd[i], DRAW_HOR_RES_HD, DRAW_VER_RES_HD);
        lv_obj_add_flag(scr_osd[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_style(scr_osd[i], &style_osd, 0);
    }
}

int osd_init(void) {
    const uint16_t OFFSET_X = 20;
    const uint16_t OFFSET_Y = 40;

    is_fhd = 0;

    // Update clock
    rtc_get_clock_osd_str(clock_date, sizeof(clock_date),
                          clock_time, sizeof(clock_time),
                          clock_format, sizeof(clock_format));

    create_osd_scr();

    fc_osd_init(0, OFFSET_X, OFFSET_Y);
    embedded_osd_init(0);

#if defined(HDZGOGGLE) || defined(HDZGOGGLE2)
    fc_osd_init(1, OFFSET_X + (OFFSET_X >> 1), OFFSET_Y + (OFFSET_Y >> 1));
#elif defined(HDZBOXPRO)
    fc_osd_init(1, OFFSET_X, OFFSET_Y);
#endif

    embedded_osd_init(1);

    sem_init(&osd_semaphore, 0, 1);

    return 0;
}

void osd_fhd(uint8_t fhd) {
    is_fhd = fhd;
}

///////////////////////////////////////////////////////////////////////////////
// load_osd_file
// load_fc_osd_font
int load_fc_osd_font_bmp(const char *file, uint8_t fhd) {
    char *buf;
    struct stat stFile;
    int fd, size, rd;
    int boundry_width;
    int osd_width = fhd ? OSD_WIDTH_FHD : OSD_WIDTH_HD;
    int osd_height = fhd ? OSD_HEIGHT_FHD : OSD_HEIGHT_HD;
    int line_size;

    LOGI("load_fc_osd_font_bmp: %s...", file);
    fd = open(file, O_RDONLY);
    if (fd < 0)
        return -1;

    fstat(fd, &stFile);
    size = stFile.st_size;
    buf = (char *)malloc(size);
    if (!buf)
        return -2;

    rd = read(fd, buf, size);
    if (rd != size)
        return -3;

    close(fd);

    bmpFileHead *bmp = (bmpFileHead *)buf;
    char *pb = buf + sizeof(bmpFileHead) + bmp->info.biClrUsed;

    if (bmp->info.biWidth == (OSD_HNUM * osd_width)) {
        // no boundry
        boundry_width = OSD_BOUNDRY_0;
    } else {
        // have boundry
        boundry_width = OSD_BOUNDRY_1;
    }

    line_size = (((osd_width + boundry_width) * OSD_HNUM + boundry_width) * 3 + 3) & 0xFFFC; // 4bytes align

    // read OSD font
    uint8_t h, v;
    uint8_t x, y;
    uint32_t addr;
    uint8_t offset;

    for (v = 0; v < OSD_VNUM; v++) {
        for (h = 0; h < OSD_HNUM; h++) {
            // calc vertical and horizontal black boundry.
            addr = (v + 1) * boundry_width * line_size + (h + 1) * boundry_width * 3;
            // calc size that have read.
            addr += v * osd_height * line_size;
            addr += h * osd_width * 3;

            for (y = 0; y < osd_height; y++) {
                for (x = 0; x < osd_width; x++) {
                    if (fhd)
                        osdFont_fhd[OSD_VNUM - v - 1][h][osd_height - y - 1][x] = (0xff << 24) + ((pb[addr + x * 3] & 0xff)) + ((pb[addr + x * 3 + 1] & 0xff) << 8) + ((pb[addr + x * 3 + 2] & 0xff) << 16);
                    else
                        osdFont_hd[OSD_VNUM - v - 1][h][osd_height - y - 1][x] = (0xff << 24) + ((pb[addr + x * 3] & 0xff)) + ((pb[addr + x * 3 + 1] & 0xff) << 8) + ((pb[addr + x * 3 + 2] & 0xff) << 16);
                }
                addr += line_size;
            }
        }
    }

    if (fhd) {
        for (v = 0; v < OSD_VNUM; v++) {
            for (h = 0; h < OSD_HNUM; h++) {
                int index = v * OSD_HNUM + h;
                osd_font_fhd.data[index].header.cf = LV_IMG_CF_TRUE_COLOR;
                osd_font_fhd.data[index].header.always_zero = 0;
                osd_font_fhd.data[index].header.reserved = 0;
                osd_font_fhd.data[index].header.w = osd_width;
                osd_font_fhd.data[index].header.h = osd_height;
                osd_font_fhd.data[index].data_size = osd_width * osd_height * LV_COLOR_SIZE / 8;
                osd_font_fhd.data[index].data = (uint8_t *)&osdFont_fhd[v][h][0][0];
            }
        }
    } else {
        for (v = 0; v < OSD_VNUM; v++) {
            for (h = 0; h < OSD_HNUM; h++) {
                int index = v * OSD_HNUM + h;
                osd_font_hd.data[index].header.cf = LV_IMG_CF_TRUE_COLOR;
                osd_font_hd.data[index].header.always_zero = 0;
                osd_font_hd.data[index].header.reserved = 0;
                osd_font_hd.data[index].header.w = osd_width;
                osd_font_hd.data[index].header.h = osd_height;
                osd_font_hd.data[index].data_size = osd_width * osd_height * LV_COLOR_SIZE / 8;
                osd_font_hd.data[index].data = (uint8_t *)&osdFont_hd[v][h][0][0];
            }
        }
    }
    // free(buf); //FIX ME, ntant, it seems system becomes unstable if uncomment this ???
    return 0;
}

void load_fc_osd_font(uint8_t fhd) {
    char fp[3][256];
    int i;

    if (fhd) {
        snprintf(fp[0], sizeof(fp[0]), "%s%s_FHD_000.bmp", FC_OSD_SDCARD_PATH, fc_variant);
        snprintf(fp[1], sizeof(fp[1]), "%s%s_FHD_000.bmp", FC_OSD_LOCAL_PATH, fc_variant);
        snprintf(fp[2], sizeof(fp[2]), "%sBTFL_FHD_000.bmp", FC_OSD_LOCAL_PATH);
    } else {
        snprintf(fp[0], sizeof(fp[0]), "%s%s_000.bmp", FC_OSD_SDCARD_PATH, fc_variant);
        snprintf(fp[1], sizeof(fp[1]), "%s%s_000.bmp", FC_OSD_LOCAL_PATH, fc_variant);
        snprintf(fp[2], sizeof(fp[2]), "%sBTFL_000.bmp", FC_OSD_LOCAL_PATH);
    }

    for (i = 0; i < 3; i++) {
        if (!load_fc_osd_font_bmp(fp[i], fhd)) {
            LOGI(" succecss!");
            break;
        } else
            LOGE(" failed!");
    }

    // The goggle has fonts like those that come with it, for others the glyphs are used
    const bool is_quic = !strcmp(fc_variant, "QUIC");
    const bool is_conthrax = !strcmp(fc_variant, "ARDU") || !strcmp(fc_variant, "BTFL") || !strcmp(fc_variant, "INAV");
    osd_text_font_t *text = &text_fonts[fhd ? OSD_RESOURCE_1080 : OSD_RESOURCE_720];

    if (i == 1 && is_quic)
        text->font = fhd ? &robotomono_26 : &robotomono_18;
    else
        text->font = fhd ? &conthrax_26 : &conthrax_18;
    text->from_glyphs = i == 0 || (i == 1 && !is_quic && !is_conthrax);
    text->changed = true;
}

void osd_shadow_clear(void) {
    for (int i = 0; i < HD_VMAX; i++) {
        for (int j = 0; j < HD_HMAX; j++) {
            if (osd_buf_shadow[i][j] != 0x20) {
                osd_buf_shadow[i][j] = 0x20;
                draw_osd_on_screen(i, j);
            }
        }
    }
}

///////////////////////////////////////////////////////////////////////////////
// Threads for updating FC OSD

void osd_signal_update() {
    sem_post(&osd_semaphore);
}

void *thread_osd(void *ptr) {
    static uint8_t fhd_d = 0;
    for (;;) {
        // wait for signal to render
        sem_wait(&osd_semaphore);

        // clear shadow buffer when mode changes
        if (fhd_d != is_fhd) {
            osd_shadow_clear();
            fhd_d = is_fhd;
        }

        // display osd
        for (int i = 0; i < HD_VMAX; i++) {
            for (int j = 0; j < HD_HMAX; j++) {
                uint16_t ch = fc_osd[i][j];
                if (ch == 0x20)
                    ch = elrs_osd[i][j];
                if (ch != osd_buf_shadow[i][j]) {
                    osd_buf_shadow[i][j] = ch;
                    draw_osd_on_screen(i, j);
                }
            }
        }
    }
    return NULL;
}