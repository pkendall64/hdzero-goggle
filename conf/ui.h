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
#define UI_PANEL_X                        451 // the panel in front, the others are smaller and on its sides
#define UI_PANEL_Y                        144
#define UI_PAGE_PANEL_WIDTH               1437
#define UI_PANEL_HEIGHT                   808
#define UI_PANEL_RADIUS                   18
#define UI_PANEL_BORDER                   2
#define UI_PANEL_PAD                      20
#define UI_PANEL_IMAGE_OPA                216 // over a background picture
#define UI_PANEL_PAD_TOP                  16
#define UI_PAGE_HEIGHT                    824
#define UI_PAGE_WIDTH                     1457
#define UI_NAV_WIDTH                      236
#define UI_NAV_ROW_HEIGHT                 60
#define UI_NAV_FONT                       &lv_font_montserrat_28
#define UI_NAV_PAD                        20
#define UI_NAV_GAP                        12
#define UI_NAV_BACK_OPA                   LV_OPA_70 // of a panel that is not in front
#define UI_NAV_SHRINK_FONTS               &lv_font_montserrat_28, &lv_font_montserrat_26, &lv_font_montserrat_24, &lv_font_montserrat_22, &lv_font_montserrat_20, &lv_font_montserrat_18
#define UI_NAV_ALERT_SIZE                 14
#define UI_HINT_POSITION                  32, 968
#define UI_HINT_SIZE                      1856, 64
#define UI_HINT_FONT                      &lv_font_montserrat_24
#define UI_HINT_GAP                       44
#define UI_HINT_KEY_GAP                   12
#define UI_PAGE_TITLE_HEIGHT              92
#define UI_PAGE_TITLE_PAD                 35 // in line with the names of the rows
#define UI_PAGE_TITLE_FONT                &lv_font_montserrat_48
#define UI_PAGE_ASIDE_FONT                &lv_font_montserrat_28
#define UI_PAGE_NOTE_FONT                 &lv_font_montserrat_20
#define UI_PAGE_NOTE_WIDTH                980
#define UI_PAGE_NOTE_LINE_SPACE           6
#define UI_STATUS_BAR_POSITION            32, 52
#define UI_STATUS_BAR_SIZE                1856, 72
#define UI_STATUS_BAR_GAP                 44
#define UI_STATUS_BAR_ICON_GAP            14
#define UI_STATUS_BAR_FONT                &lv_font_montserrat_24
#define UI_STATUS_BAR_SOURCE_FONT         &lv_font_montserrat_28
#define UI_STATUS_BAR_DOT_SIZE            14
#define UI_STATUS_BAR_WIFI_MAX_WIDTH      340
#define UI_BATTERY_WIDTH                  40
#define UI_BATTERY_HEIGHT                 22
#define UI_BATTERY_BORDER                 3
#define UI_MENU_PROG_BAR_SIZE             320, 20
#define UI_PAGE_TEXT_SIZE                 560, 60
#define UI_PAGE_TEXT_FONT                 &lv_font_montserrat_24
#define UI_PAGE_TEXT_PAD                  16
#define UI_PAGE_LABEL_FONT                &lv_font_montserrat_16
#define UI_PAGE_LABEL_SIZE(cols)          320 * cols, 60
#define UI_PAGE_MSG_BOX_SIZE              600
#define UI_PAGE_BUTTON_SIZE               160, 60
#define UI_PAGE_SLIDER_SIZE               560, 60
#define UI_PAGE_SLIDER_RANGE_SIZE         320, UI_SLIDER_HEIGHT
#define UI_PAGE_SLIDER_GROUP_SIZE         160, 60
#define UI_PAGE_DROPDOWN_SIZE             160, 40
#define UI_PAGE_PLAYBACK_ITEM_PREVIEW_W   320
#define UI_PAGE_PLAYBACK_ITEM_PREVIEW_H   180
#define UI_PAGE_PLAYBACK_ITEM_PAD         6
#define UI_PAGE_PLAYBACK_ITEM_GAP_W       22
#define UI_PAGE_PLAYBACK_ITEM_GAP_H       14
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
#define UI_AUTOSCAN_COLS                  24, LV_GRID_FR(1), 180, 220, 117, 113, LV_GRID_TEMPLATE_LAST
#define UI_AUTOSCAN_ROWS                  60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_SCANNOW_CHART_HEIGHT           640
#define UI_SCANNOW_CHART_GAP              8
#define UI_SCANNOW_BAR_WIDTH              36
#define UI_SCANNOW_BAR_MAX_HEIGHT         490
#define UI_SCANNOW_BAR_MIN_HEIGHT         8
#define UI_SCANNOW_BAR_RADIUS             4
#define UI_SCANNOW_PAD                    22
#define UI_SCANNOW_NAME_FONT              &lv_font_montserrat_32
#define UI_SCANNOW_FREQ_FONT              &lv_font_montserrat_20
#define UI_CLOCK_COLS                     24, LV_GRID_FR(1), 160, 160, 160, 140, LV_GRID_TEMPLATE_LAST
#define UI_CLOCK_ROWS                     60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_ELRS_COLS                      24, LV_GRID_FR(1), 160, 160, 117, 123, LV_GRID_TEMPLATE_LAST
#define UI_ELRS_ROWS                      60, 60, 60, 60, 60, 40, 40, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_FANS_COLS                      24, LV_GRID_FR(1), 160, 160, 140, 160, LV_GRID_TEMPLATE_LAST
#define UI_FANS_ROWS                      60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_HT_COLS                        24, LV_GRID_FR(1), 160, 160, 160, 140, LV_GRID_TEMPLATE_LAST
#define UI_HT_ROWS                        60, 60, 60, 60, 60, 60, 36, 56, 56, 56, LV_GRID_TEMPLATE_LAST
#define UI_HT_AXIS_LENGTH                 540
#define UI_HT_MARKER_SIZE                 8, 28
#define UI_IMAGESETTING_COLS              24, LV_GRID_FR(1), 160, 160, 140, 160, LV_GRID_TEMPLATE_LAST
#define UI_IMAGESETTING_ROWS              60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_INPUT_COLS                     24, LV_GRID_FR(1), 160, 160, 160, 100, LV_GRID_TEMPLATE_LAST
#define UI_INPUT_ROWS                     60, 60, 60, 60, 60, 60, 60, 60, 80, LV_GRID_TEMPLATE_LAST
#define UI_INPUT_OPTION_HEIGHT            300
#define UI_INPUT_DROPDOWN_WIDTH           516
#define UI_OSD_COLS                       24, LV_GRID_FR(1), 160, 160, 120, 160, LV_GRID_TEMPLATE_LAST
#define UI_OSD_ROWS                       60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_POWER_COLS                     24, LV_GRID_FR(1), 160, 160, 120, 140, LV_GRID_TEMPLATE_LAST
#define UI_POWER_ROWS                     60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_RECORD_COLS                    24, LV_GRID_FR(1), 200, 160, 120, 100, LV_GRID_TEMPLATE_LAST
#define UI_RECORD_ROWS                    60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_SOURCE_COLS                    24, LV_GRID_FR(1), 200, 160, 160, 100, LV_GRID_TEMPLATE_LAST
#define UI_SOURCE_ROWS                    60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_STORAGE_COLS                   24, LV_GRID_FR(1), 160, 160, 160, 140, LV_GRID_TEMPLATE_LAST
#define UI_STORAGE_ROWS                   60, 60, 60, 60, 60, 60, 60, 40, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_COLS                   24, LV_GRID_FR(1), 160, 160, 160, 140, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_ROWS                   60, 60, 60, 60, 60, 60, 60, 60, 60, 60, LV_GRID_TEMPLATE_LAST
#define UI_ANALOG_RSSI_COLS               24, LV_GRID_FR(1), 160, 160, 160, 140, LV_GRID_TEMPLATE_LAST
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
#define UI_VERSION_PROGRESS_BAR_SIZE      320, 20
#define UI_VERSION_PROGRESS_BAR_PAD       4
#define UI_WIFI_COLS                      24, LV_GRID_FR(1), 160, 180, 160, 120, LV_GRID_TEMPLATE_LAST
#define UI_WIFI_ROWS                      60, 60, 60, 60, 60, 60, 60, 60, 40, LV_GRID_TEMPLATE_LAST
#define UI_STYLE_SUBMENU_PAD_TOP          0
#define UI_STYLE_SUBMENU_PAD_LEFT         60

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
#define UI_COLOR_FLOAT        0x0F1115 // panels of the menu
#define UI_COLOR_FLOAT_BORDER 0x3A3F48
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

// row shapes, the columns of a page share UI_PAGE_WIDTH, with gaps of 11
#define UI_ROW_RADIUS         10
#define UI_ROW_PAD            24
#define UI_OPTION_RADIUS      8
#define UI_OPTION_PAD         16
#define UI_OPTION_GAP         4
#define UI_OPTION_HEIGHT      44
#define UI_OPTION_DOT_SIZE    16
#define UI_SLIDER_HEIGHT      10

#elif defined HDZBOXPRO
#define DISP_HOR_RES_FHD                  1280
#define DISP_VER_RES_FHD                  720
#define UI_MENU_ENTRY_FONT                &lv_font_montserrat_18
#define UI_MENU_LABEL_FONT                &lv_font_montserrat_14
#define UI_PANEL_X                        299 // the panel in front, the others are smaller and on its sides
#define UI_PANEL_Y                        96
#define UI_PAGE_PANEL_WIDTH               961
#define UI_PANEL_HEIGHT                   538
#define UI_PANEL_RADIUS                   12
#define UI_PANEL_BORDER                   2
#define UI_PANEL_PAD                      14
#define UI_PANEL_IMAGE_OPA                216 // over a background picture
#define UI_PANEL_PAD_TOP                  10
#define UI_PAGE_HEIGHT                    550
#define UI_PAGE_WIDTH                     973
#define UI_NAV_WIDTH                      156
#define UI_NAV_ROW_HEIGHT                 40
#define UI_NAV_FONT                       &lv_font_montserrat_18
#define UI_NAV_PAD                        14
#define UI_NAV_GAP                        8
#define UI_NAV_BACK_OPA                   LV_OPA_70 // of a panel that is not in front
#define UI_NAV_SHRINK_FONTS               &lv_font_montserrat_18, &lv_font_montserrat_16, &lv_font_montserrat_14, &lv_font_montserrat_12
#define UI_NAV_ALERT_SIZE                 10
#define UI_HINT_POSITION                  20, 646
#define UI_HINT_SIZE                      1240, 42
#define UI_HINT_FONT                      &lv_font_montserrat_16
#define UI_HINT_GAP                       30
#define UI_HINT_KEY_GAP                   8
#define UI_PAGE_TITLE_HEIGHT              62
#define UI_PAGE_TITLE_PAD                 22 // in line with the names of the rows
#define UI_PAGE_TITLE_FONT                &lv_font_montserrat_32
#define UI_PAGE_ASIDE_FONT                &lv_font_montserrat_18
#define UI_PAGE_NOTE_FONT                 &lv_font_montserrat_14
#define UI_PAGE_NOTE_WIDTH                650
#define UI_PAGE_NOTE_LINE_SPACE           4
#define UI_STATUS_BAR_POSITION            20, 34
#define UI_STATUS_BAR_SIZE                1240, 48
#define UI_STATUS_BAR_GAP                 30
#define UI_STATUS_BAR_ICON_GAP            10
#define UI_STATUS_BAR_FONT                &lv_font_montserrat_16
#define UI_STATUS_BAR_SOURCE_FONT         &lv_font_montserrat_18
#define UI_STATUS_BAR_DOT_SIZE            10
#define UI_STATUS_BAR_WIFI_MAX_WIDTH      226
#define UI_BATTERY_WIDTH                  27
#define UI_BATTERY_HEIGHT                 15
#define UI_BATTERY_BORDER                 2
#define UI_MENU_PROG_BAR_SIZE             210, 12
#define UI_PAGE_TEXT_SIZE                 370, 40
#define UI_PAGE_TEXT_FONT                 &lv_font_montserrat_18
#define UI_PAGE_TEXT_PAD                  10
#define UI_PAGE_LABEL_FONT                &lv_font_montserrat_14
#define UI_PAGE_LABEL_SIZE(cols)          210 * cols, 40
#define UI_PAGE_MSG_BOX_SIZE              400
#define UI_PAGE_BUTTON_SIZE               100, 40
#define UI_PAGE_SLIDER_SIZE               370, 40
#define UI_PAGE_SLIDER_RANGE_SIZE         210, UI_SLIDER_HEIGHT
#define UI_PAGE_SLIDER_GROUP_SIZE         106, 40
#define UI_PAGE_DROPDOWN_SIZE             106, 26
#define UI_PAGE_PLAYBACK_ITEM_PREVIEW_W   200
#define UI_PAGE_PLAYBACK_ITEM_PREVIEW_H   112
#define UI_PAGE_PLAYBACK_ITEM_PAD         5
#define UI_PAGE_PLAYBACK_ITEM_GAP_W       30
#define UI_PAGE_PLAYBACK_ITEM_GAP_H       8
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
#define UI_AUTOSCAN_COLS                  16, LV_GRID_FR(1), 120, 146, 78, 74, LV_GRID_TEMPLATE_LAST
#define UI_AUTOSCAN_ROWS                  40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_SCANNOW_CHART_HEIGHT           426
#define UI_SCANNOW_CHART_GAP              5
#define UI_SCANNOW_BAR_WIDTH              24
#define UI_SCANNOW_BAR_MAX_HEIGHT         326
#define UI_SCANNOW_BAR_MIN_HEIGHT         6
#define UI_SCANNOW_BAR_RADIUS             3
#define UI_SCANNOW_PAD                    14
#define UI_SCANNOW_NAME_FONT              &lv_font_montserrat_22
#define UI_SCANNOW_FREQ_FONT              &lv_font_montserrat_14
#define UI_CLOCK_COLS                     16, LV_GRID_FR(1), 106, 106, 106, 94, LV_GRID_TEMPLATE_LAST
#define UI_CLOCK_ROWS                     40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_ELRS_COLS                      16, LV_GRID_FR(1), 106, 106, 78, 88, LV_GRID_TEMPLATE_LAST
#define UI_ELRS_ROWS                      40, 40, 40, 40, 40, 26, 26, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_FANS_COLS                      16, LV_GRID_FR(1), 106, 106, 92, 108, LV_GRID_TEMPLATE_LAST
#define UI_FANS_ROWS                      40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_HT_COLS                        16, LV_GRID_FR(1), 106, 106, 106, 94, LV_GRID_TEMPLATE_LAST
#define UI_HT_ROWS                        40, 40, 40, 40, 40, 40, 20, 38, 38, 38, LV_GRID_TEMPLATE_LAST
#define UI_HT_AXIS_LENGTH                 350
#define UI_HT_MARKER_SIZE                 6, 18
#define UI_IMAGESETTING_COLS              16, LV_GRID_FR(1), 106, 106, 92, 108, LV_GRID_TEMPLATE_LAST
#define UI_IMAGESETTING_ROWS              40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_INPUT_COLS                     16, LV_GRID_FR(1), 106, 106, 106, 70, LV_GRID_TEMPLATE_LAST
#define UI_INPUT_ROWS                     40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_INPUT_OPTION_HEIGHT            200
#define UI_INPUT_DROPDOWN_WIDTH           336
#define UI_OSD_COLS                       16, LV_GRID_FR(1), 106, 106, 80, 106, LV_GRID_TEMPLATE_LAST
#define UI_OSD_ROWS                       40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_POWER_COLS                     16, LV_GRID_FR(1), 106, 106, 80, 94, LV_GRID_TEMPLATE_LAST
#define UI_POWER_ROWS                     40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_RECORD_COLS                    16, LV_GRID_FR(1), 132, 106, 80, 68, LV_GRID_TEMPLATE_LAST
#define UI_RECORD_ROWS                    40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_SOURCE_COLS                    16, LV_GRID_FR(1), 130, 106, 106, 70, LV_GRID_TEMPLATE_LAST
#define UI_SOURCE_ROWS                    40, 40, 40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_STORAGE_COLS                   16, LV_GRID_FR(1), 106, 106, 106, 94, LV_GRID_TEMPLATE_LAST
#define UI_STORAGE_ROWS                   40, 40, 40, 40, 40, 40, 40, 26, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_COLS                   16, LV_GRID_FR(1), 106, 106, 106, 94, LV_GRID_TEMPLATE_LAST
#define UI_VERSION_ROWS                   40, 40, 40, 40, 40, 40, 40, 26, LV_GRID_TEMPLATE_LAST
#define UI_ANALOG_RSSI_COLS               16, LV_GRID_FR(1), 106, 106, 106, 94, LV_GRID_TEMPLATE_LAST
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
#define UI_VERSION_PROGRESS_BAR_SIZE      210, 12
#define UI_VERSION_PROGRESS_BAR_PAD       2
#define UI_WIFI_COLS                      16, LV_GRID_FR(1), 106, 120, 106, 80, LV_GRID_TEMPLATE_LAST
#define UI_WIFI_ROWS                      40, 40, 40, 40, 40, 40, 40, 40, LV_GRID_TEMPLATE_LAST
#define UI_STYLE_SUBMENU_PAD_TOP          0
#define UI_STYLE_SUBMENU_PAD_LEFT         40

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
#define UI_COLOR_FLOAT        0x0B0D10 // panels of the menu
#define UI_COLOR_FLOAT_BORDER 0x2E3239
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

// row shapes, the columns of a page add up to 664, plus five gaps of 6
#define UI_ROW_RADIUS         7
#define UI_ROW_PAD            16
#define UI_OPTION_RADIUS      5
#define UI_OPTION_PAD         11
#define UI_OPTION_GAP         3
#define UI_OPTION_HEIGHT      30
#define UI_OPTION_DOT_SIZE    11
#define UI_SLIDER_HEIGHT      7

#else

#error "Platform not defined"

#endif

#ifdef __cplusplus
}
#endif
