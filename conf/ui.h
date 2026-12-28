#pragma once

#include <lvgl/lvgl.h>

#include "core/settings.h"

#ifdef __cplusplus
extern "C" {
#endif

#if defined(HDZGOGGLE) || defined(HDZGOGGLE2)
#define DISP_HOR_RES_FHD                  1920
#define DISP_VER_RES_FHD                  1080
#define UI_MENU_ENTRY_FONT                &lv_font_montserrat_24
#define UI_MENU_LABEL_FONT                &lv_font_montserrat_16
#define UI_MENU_SIZE                      lv_disp_get_hor_res(NULL) - 500, lv_disp_get_ver_res(NULL) - 96
#define UI_MENU_POSITION                  250, 96
#define UI_MENU_ROOT_SIZE                 250, 975
#define UI_MENU_PROG_BAR_SIZE             320, 20
#define UI_PAGE_VIEW_SIZE                 1053, 900
#define UI_PAGE_TEXT_SIZE                 320, 60
#define UI_PAGE_TEXT_FONT                 &lv_font_montserrat_24
#define UI_PAGE_TEXT_PAD                  16
#define UI_PAGE_LABEL_FONT                &lv_font_montserrat_16
#define UI_PAGE_LABEL_SIZE(cols)          320 * cols, 60
#define UI_PAGE_LABEL_COMPACT_SIZE(cols)  120 * cols
#define UI_PAGE_INFO_FONT                 &lv_font_montserrat_18
#define UI_PAGE_INFO_SIZE(cols)           320 * cols, 40
#define UI_PAGE_MSG_BOX_SIZE              600
#define UI_PAGE_BUTTON_SIZE               160, 60
#define UI_PAGE_BUTTON_COMPACT_SIZE       120
#define UI_PAGE_SLIDER_SIZE               320, 60
#define UI_PAGE_SLIDER_RANGE_SIZE         320, UI_SLIDER_HEIGHT
#define UI_PAGE_SLIDER_GROUP_SIZE         160, 60
#define UI_PAGE_SLIDER_COMPACT_SIZE       200, 40
#define UI_PAGE_SLIDER_COMPACT_GROUP_SIZE 160, 40
#define UI_PAGE_DROPDOWN_SIZE             160, 40
#define UI_PAGE_PLAYBACK_ITEM_PREVIEW_W   320
#define UI_PAGE_PLAYBACK_ITEM_PREVIEW_H   180
#define UI_MPLAYER_SCR_WIDTH              1920
#define UI_MPLAYER_SCR_HEIGHT             1080
#define UI_MPLAYER_CB_WIDTH               700
#define UI_MPLAYER_CB_HEIGHT              84
#define UI_MPLAYER_BTN_WIDTH              48
#define UI_MPLAYER_BTN_HEIGHT             48
#define UI_MPLAYER_BTN_GAP                16
#define UI_MPLAYER_SLD_WIDTH              400
#define UI_MPLAYER_SLD_HEIGHT             3
#define UI_PLAYER_TEXT_FONT               &lv_font_montserrat_26
#define UI_AUTOSCAN_COLS                  24, 286, 180, 220, 117, 113, LV_GRID_TEMPLATE_LAST
#define UI_AUTOSCAN_ROWS                  60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_SCANNOW_SCANNER_COLS           500, 20, 1164 - 520, LV_GRID_TEMPLATE_LAST
#define UI_SCANNOW_SCANNER_ROWS           60, 60, 80, LV_GRID_TEMPLATE_LAST
#define UI_SCANNOW_SIGNAL_COLS            120, 80, 80, 180, 100, 80, 80, 180, LV_GRID_TEMPLATE_LAST
#define UI_SCANNOW_SIGNAL_ROWS            60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_SCANNOW_READY_FONT             &lv_font_montserrat_26
#define UI_SCANNOW_READY_PAD              12
#define UI_SCANNOW_NOTE_FONT              &lv_font_montserrat_26
#define UI_SCANNOW_NOTE_PAD               12
#define UI_SCANNOW_CHAN_FONT              &lv_font_montserrat_40
#define UI_SCANNOW_CHAN_PAD               12
#define UI_SCANNOW_PAGE_PAD               60
#define UI_SCANNOW_SCANNER_SIZE           1053, 250
#define UI_SCANNOW_PROG_BAR_SIZE          500, 50
#define UI_SCANNOW_FREQ_SIZE              1164, 500
#define UI_CLOCK_COLS                     24, 160, 160, 160, 296, 140, LV_GRID_TEMPLATE_LAST
#define UI_CLOCK_ROWS                     60, 60, 60, 60, 60, 15, 10, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_CLOCK_DATE_PAD                 8
#define UI_ELRS_COLS                      24, 356, 160, 160, 117, 123, LV_GRID_TEMPLATE_LAST
#define UI_ELRS_ROWS                      60, 60, 60, 60, 60, 40, 40, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_FANS_COLS                      24, 296, 160, 160, 140, 160, LV_GRID_TEMPLATE_LAST
#define UI_FANS_ROWS                      60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_HT_COLS                        24, 296, 160, 160, 160, 140, LV_GRID_TEMPLATE_LAST
#define UI_HT_ROWS                        55, 55, 55, 55, 55, 55, 60, 30, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_HT_CALIBRATION_SIZE            500, 25
#define UI_IMAGESETTING_COLS              24, 296, 160, 160, 140, 160, LV_GRID_TEMPLATE_LAST
#define UI_IMAGESETTING_ROWS              60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_INPUT_COLS                     24, 336, 160, 160, 160, 100, LV_GRID_TEMPLATE_LAST
#define UI_INPUT_ROWS                     60, 60, 60, 60, 60, 60, 60, 60, 80, LV_GRID_TEMPLATE_LAST
#define UI_INPUT_OPTION_HEIGHT            300
#define UI_INPUT_DROPDOWN_WIDTH           516
#define UI_OSD_COLS                       24, 316, 160, 160, 120, 160, LV_GRID_TEMPLATE_LAST
#define UI_OSD_ROWS                       60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_OSD_TEXT_FONT                  &lv_font_montserrat_20
#define UI_PLAYBACK_COLS                  320, 320, 320, LV_GRID_TEMPLATE_LAST
#define UI_PLAYBACK_ROWS                  150, 30, 150, 30, 150, 30, 30, LV_GRID_TEMPLATE_LAST
#define UI_POWER_COLS                     24, 336, 160, 160, 120, 140, LV_GRID_TEMPLATE_LAST
#define UI_POWER_ROWS                     60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_RECORD_COLS                    24, 336, 200, 160, 120, 100, LV_GRID_TEMPLATE_LAST
#define UI_RECORD_ROWS                    60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_SOURCE_COLS                    24, 296, 200, 160, 160, 100, LV_GRID_TEMPLATE_LAST
#define UI_SOURCE_ROWS                    60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_STORAGE_COLS                   24, 296, 160, 160, 160, 140, LV_GRID_TEMPLATE_LAST
#define UI_STORAGE_ROWS                   60, 60, 60, 60, 60, 60, 60, 40, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_COLS                   24, 296, 160, 160, 160, 140, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_ROWS                   60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_ANALOG_RSSI_COLS               24, 296, 160, 160, 160, 140, LV_GRID_TEMPLATE_LAST
#define UI_ANALOG_RSSI_ROWS               60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_RELEASE_NOTES_MIN_SIZE 600
#define UI_VERSION_RELEASE_NOTES_MAX_SIZE 1280
#define UI_VERSION_FIRMWARE_MIN_SIZE      UI_VERSION_RELEASE_NOTES_MIN_SIZE
#define UI_VERSION_FIRMWARE_MAX_SIZE      825
#define UI_VERSION_FIRMWARE_HEIGHT        200
#define UI_VERSION_FIRMWARE_WIDTH_OFFSET  150
#define UI_VERSION_FIRMWARE_MSGBOX_COLS   40, 160, 160, 160, 160, 160, 160, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_FIRMWARE_MSGBOX_ROWS   60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_FIRMWARE_MSGBOX_SIZE   600, 40
#define UI_VERSION_FIRMWARE_ALERT_SIZE    125
#define UI_VERSION_PROGRESS_BAR_SIZE      320, 20
#define UI_WIFI_COLS                      24, 296, 160, 180, 160, 120, LV_GRID_TEMPLATE_LAST
#define UI_WIFI_ROWS                      60, 60, 60, 60, 60, 60, 60, 60, 40, LV_GRID_TEMPLATE_LAST
#define UI_STYLE_SUBMENU_PAD_TOP          96
#define UI_STYLE_SUBMENU_PAD_LEFT         48

#define UI_KEYBOARD_TEXT_ALIGN                 0, -372
#define UI_KEYBOARD_INPUT_SIZE                 1416, 374
#define UI_KEYBOARD_TEXT_SIZE                  1416, 60
#define UI_KEYBOARD_INPUT_BG_COLOR             0xffffff
#define UI_KEYBOARD_DIAL_SCROLL_IMG_POS        520, 100
#define UI_KEYBOARD_DIAL_SCOLLER_TEXT_POS      620, 130
#define UI_KEYBOARD_DIAL_CLICK_IMG_POS         920, 100
#define UI_KEYBOARD_DIAL_CLICK_TEXT_POS        1020, 130
#define UI_KEYBOARD_DIAL_RIGHT_BUTTON_IMG_POS  1270, 100
#define UI_KEYBOARD_DIAL_RIGHT_BUTTON_IMG_TEXT 1360, 116

#define UI_STYLE_KEYBOARD_BG_COLOR   0x646464
#define UI_STYLE_KEYBOARD_TEXT_COLOR 0x000000

// palette
#define UI_COLOR_BG           0x000000
#define UI_COLOR_PANEL        0x2A2E35 // chips, slider tracks and pop-ups
#define UI_COLOR_BAR          0xF4F5F7 // bar behind the selected row
#define UI_COLOR_BAR_TEXT     0x0A0B0D
#define UI_COLOR_BAR_TEXT_DIM 0x4A4F57
#define UI_COLOR_BAR_TRACK    0xC3C8CF
#define UI_COLOR_CONFIRM      0xFFA63D
#define UI_COLOR_ERROR        0xFF6B5E
#define UI_COLOR_SUCCESS      0x5FE0B0
#define UI_HIGHLIGHT_COLORS   {0x6CB6FF, 0x5FE0B0, 0xFF6B5E, 0xFFB84D} // blue, green, red, amber
#define TEXT_COLOR_DEFAULT    0xF4F5F7
#define TEXT_COLOR_DIM        0xA3A9B3
#define TEXT_COLOR_DISABLE    0x747B86

// row shapes, the columns of a page add up to 940
#define UI_ROW_RADIUS         10
#define UI_ROW_PAD            24
#define UI_OPTION_RADIUS      8
#define UI_OPTION_PAD         16
#define UI_OPTION_GAP         4
#define UI_OPTION_HEIGHT      44
#define UI_OPTION_DOT_SIZE    16
#define UI_SLIDER_HEIGHT      10
#define UI_SLIDER_COMPACT     6

static inline lv_coord_t *UI_STATUS_BAR_COLS() {
    static lv_coord_t c[] = {264, 64, 267, 64, 267, 64, 267, 64, 267, 64, 267, LV_GRID_TEMPLATE_LAST};
    return c;
}

static inline lv_coord_t *UI_STATUS_BAR_ROWS() {
    static lv_coord_t r[] = {48, 96, LV_GRID_TEMPLATE_LAST};
    return r;
}

static inline int UI_STATUS_BAR_LABEL_WIDTH() {
    return 267;
}

#elif defined HDZBOXPRO
#define DISP_HOR_RES_FHD                  1280
#define DISP_VER_RES_FHD                  720
#define UI_MENU_ENTRY_FONT                &lv_font_montserrat_18
#define UI_MENU_LABEL_FONT                &lv_font_montserrat_14
#define UI_MENU_SIZE                      lv_disp_get_hor_res(NULL) - 300, lv_disp_get_ver_res(NULL) - 48
#define UI_MENU_POSITION                  150, 48
#define UI_MENU_ROOT_SIZE                 240, 672
#define UI_MENU_PROG_BAR_SIZE             210, 12
#define UI_PAGE_VIEW_SIZE                 780, 600
#define UI_PAGE_TEXT_SIZE                 210, 40
#define UI_PAGE_TEXT_FONT                 &lv_font_montserrat_18
#define UI_PAGE_TEXT_PAD                  10
#define UI_PAGE_LABEL_FONT                &lv_font_montserrat_14
#define UI_PAGE_LABEL_SIZE(cols)          210 * cols, 40
#define UI_PAGE_LABEL_COMPACT_SIZE(cols)  80 * cols
#define UI_PAGE_INFO_FONT                 &lv_font_montserrat_18
#define UI_PAGE_INFO_SIZE(cols)           210 * cols, 26
#define UI_PAGE_MSG_BOX_SIZE              400
#define UI_PAGE_BUTTON_SIZE               100, 40
#define UI_PAGE_BUTTON_COMPACT_SIZE       80
#define UI_PAGE_SLIDER_SIZE               210, 40
#define UI_PAGE_SLIDER_RANGE_SIZE         210, UI_SLIDER_HEIGHT
#define UI_PAGE_SLIDER_GROUP_SIZE         106, 40
#define UI_PAGE_SLIDER_COMPACT_SIZE       130, 26
#define UI_PAGE_SLIDER_COMPACT_GROUP_SIZE 100, 26
#define UI_PAGE_DROPDOWN_SIZE             106, 26
#define UI_PAGE_PLAYBACK_ITEM_PREVIEW_W   200
#define UI_PAGE_PLAYBACK_ITEM_PREVIEW_H   120
#define UI_MPLAYER_SCR_WIDTH              1280
#define UI_MPLAYER_SCR_HEIGHT             720
#define UI_MPLAYER_CB_WIDTH               460
#define UI_MPLAYER_CB_HEIGHT              56
#define UI_MPLAYER_BTN_WIDTH              32
#define UI_MPLAYER_BTN_HEIGHT             32
#define UI_MPLAYER_BTN_GAP                4
#define UI_MPLAYER_SLD_WIDTH              260
#define UI_MPLAYER_SLD_HEIGHT             2
#define UI_PLAYER_TEXT_FONT               &lv_font_montserrat_14
#define UI_AUTOSCAN_COLS                  16, 190, 120, 146, 78, 74, LV_GRID_TEMPLATE_LAST
#define UI_AUTOSCAN_ROWS                  40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_SCANNOW_SCANNER_COLS           320, 12, 420, LV_GRID_TEMPLATE_LAST
#define UI_SCANNOW_SCANNER_ROWS           40, 40, 50, LV_GRID_TEMPLATE_LAST
#define UI_SCANNOW_SIGNAL_COLS            80, 52, 52, 120, 60, 52, 52, 120, LV_GRID_TEMPLATE_LAST
#define UI_SCANNOW_SIGNAL_ROWS            40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_SCANNOW_READY_FONT             &lv_font_montserrat_18
#define UI_SCANNOW_READY_PAD              8
#define UI_SCANNOW_NOTE_FONT              &lv_font_montserrat_16
#define UI_SCANNOW_NOTE_PAD               8
#define UI_SCANNOW_CHAN_FONT              &lv_font_montserrat_26
#define UI_SCANNOW_CHAN_PAD               8
#define UI_SCANNOW_PAGE_PAD               40
#define UI_SCANNOW_SCANNER_SIZE           780, 160
#define UI_SCANNOW_PROG_BAR_SIZE          320, 32
#define UI_SCANNOW_FREQ_SIZE              788, 320
#define UI_CLOCK_COLS                     16, 106, 106, 106, 196, 94, LV_GRID_TEMPLATE_LAST
#define UI_CLOCK_ROWS                     40, 40, 40, 40, 40, 10, 6, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_CLOCK_DATE_PAD                 6
#define UI_ELRS_COLS                      16, 230, 106, 106, 78, 88, LV_GRID_TEMPLATE_LAST
#define UI_ELRS_ROWS                      40, 40, 40, 40, 40, 26, 26, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_FANS_COLS                      16, 196, 106, 106, 92, 108, LV_GRID_TEMPLATE_LAST
#define UI_FANS_ROWS                      40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_HT_COLS                        16, 196, 106, 106, 106, 94, LV_GRID_TEMPLATE_LAST
#define UI_HT_ROWS                        40, 40, 40, 40, 40, 40, 26, 26, 26, 40, LV_GRID_TEMPLATE_LAST
#define UI_HT_CALIBRATION_SIZE            320, 16
#define UI_IMAGESETTING_COLS              16, 196, 106, 106, 92, 108, LV_GRID_TEMPLATE_LAST
#define UI_IMAGESETTING_ROWS              40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_INPUT_COLS                     16, 220, 106, 106, 106, 70, LV_GRID_TEMPLATE_LAST
#define UI_INPUT_ROWS                     40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_INPUT_OPTION_HEIGHT            200
#define UI_INPUT_DROPDOWN_WIDTH           336
#define UI_OSD_COLS                       16, 210, 106, 106, 80, 106, LV_GRID_TEMPLATE_LAST
#define UI_OSD_ROWS                       40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_OSD_TEXT_FONT                  &lv_font_montserrat_14
#define UI_PLAYBACK_COLS                  210, 210, 210, LV_GRID_TEMPLATE_LAST
#define UI_PLAYBACK_ROWS                  100, 20, 100, 20, 100, 20, 20, LV_GRID_TEMPLATE_LAST
#define UI_POWER_COLS                     16, 222, 106, 106, 80, 94, LV_GRID_TEMPLATE_LAST
#define UI_POWER_ROWS                     40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_RECORD_COLS                    16, 222, 132, 106, 80, 68, LV_GRID_TEMPLATE_LAST
#define UI_RECORD_ROWS                    40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_SOURCE_COLS                    16, 196, 130, 106, 106, 70, LV_GRID_TEMPLATE_LAST
#define UI_SOURCE_ROWS                    40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_STORAGE_COLS                   16, 196, 106, 106, 106, 94, LV_GRID_TEMPLATE_LAST
#define UI_STORAGE_ROWS                   40, 40, 40, 40, 40, 40, 40, 26, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_COLS                   16, 196, 106, 106, 106, 94, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_ROWS                   40, 40, 40, 40, 40, 40, 40, 26, LV_GRID_TEMPLATE_LAST
#define UI_ANALOG_RSSI_COLS               16, 196, 106, 106, 106, 94, LV_GRID_TEMPLATE_LAST
#define UI_ANALOG_RSSI_ROWS               40, 40, 40, 40, 40, 40, 40, 26, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_RELEASE_NOTES_MIN_SIZE 600
#define UI_VERSION_RELEASE_NOTES_MAX_SIZE 1280
#define UI_VERSION_FIRMWARE_MIN_SIZE      UI_VERSION_RELEASE_NOTES_MIN_SIZE
#define UI_VERSION_FIRMWARE_MAX_SIZE      550
#define UI_VERSION_FIRMWARE_HEIGHT        160
#define UI_VERSION_FIRMWARE_WIDTH_OFFSET  100
#define UI_VERSION_FIRMWARE_MSGBOX_COLS   26, 106, 106, 106, 106, 106, 106, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_FIRMWARE_MSGBOX_ROWS   40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_FIRMWARE_MSGBOX_SIZE   400, 26
#define UI_VERSION_FIRMWARE_ALERT_SIZE    82
#define UI_VERSION_PROGRESS_BAR_SIZE      210, 12
#define UI_WIFI_COLS                      16, 196, 106, 120, 106, 80, LV_GRID_TEMPLATE_LAST
#define UI_WIFI_ROWS                      40, 40, 40, 40, 40, 40, 40, 26, LV_GRID_TEMPLATE_LAST
#define UI_STYLE_SUBMENU_PAD_TOP          110
#define UI_STYLE_SUBMENU_PAD_LEFT         32

#define UI_KEYBOARD_TEXT_ALIGN                 0, -250
#define UI_KEYBOARD_INPUT_SIZE                 980, 250
#define UI_KEYBOARD_TEXT_SIZE                  980, 40
#define UI_KEYBOARD_INPUT_BG_COLOR             0x404040
#define UI_KEYBOARD_DIAL_SCROLL_IMG_POS        346, 64
#define UI_KEYBOARD_DIAL_SCOLLER_TEXT_POS      450, 96
#define UI_KEYBOARD_DIAL_CLICK_IMG_POS         612, 64
#define UI_KEYBOARD_DIAL_CLICK_TEXT_POS        710, 96
#define UI_KEYBOARD_DIAL_RIGHT_BUTTON_IMG_POS  822, 64
#define UI_KEYBOARD_DIAL_RIGHT_BUTTON_IMG_TEXT 905, 85

#define UI_STYLE_KEYBOARD_BG_COLOR   0x606060
#define UI_STYLE_KEYBOARD_TEXT_COLOR 0x202020

// palette, a dimmer version of the one above
#define UI_COLOR_BG           0x000000
#define UI_COLOR_PANEL        0x23262C // chips, slider tracks and pop-ups
#define UI_COLOR_BAR          0xB0B2B6 // bar behind the selected row
#define UI_COLOR_BAR_TEXT     0x0A0B0D
#define UI_COLOR_BAR_TEXT_DIM 0x3A3E45
#define UI_COLOR_BAR_TRACK    0x868B93
#define UI_COLOR_CONFIRM      0xBF7D2E
#define UI_COLOR_ERROR        0xBF5047
#define UI_COLOR_SUCCESS      0x47A884
#define UI_HIGHLIGHT_COLORS   {0x5189BF, 0x47A884, 0xBF5047, 0xBF8A3A} // blue, green, red, amber
#define TEXT_COLOR_DEFAULT    0xB0B2B6
#define TEXT_COLOR_DIM        0x7D828A
#define TEXT_COLOR_DISABLE    0x4A4F57

// row shapes, the columns of a page add up to 624
#define UI_ROW_RADIUS         7
#define UI_ROW_PAD            16
#define UI_OPTION_RADIUS      5
#define UI_OPTION_PAD         11
#define UI_OPTION_GAP         3
#define UI_OPTION_HEIGHT      30
#define UI_OPTION_DOT_SIZE    11
#define UI_SLIDER_HEIGHT      7
#define UI_SLIDER_COMPACT     6

static inline lv_coord_t *UI_STATUS_BAR_COLS() {
    static lv_coord_t pro[] = {176, 42, 178, 42, 178, 42, 178, 42, 178, 42, 178, LV_GRID_TEMPLATE_LAST};
    static lv_coord_t lite[] = {176, 42, 392, 42, 392, 42, 392, LV_GRID_TEMPLATE_LAST};
    return g_setting.has_all_features ? pro : lite;
}

static inline lv_coord_t *UI_STATUS_BAR_ROWS() {
    static lv_coord_t r[] = {32, 32, LV_GRID_TEMPLATE_LAST};
    return r;
}

static inline int UI_STATUS_BAR_LABEL_WIDTH() {
    return g_setting.has_all_features ? 178 : 392;
}

#else

#error "Platform not defined"

#endif

#ifdef __cplusplus
}
#endif
