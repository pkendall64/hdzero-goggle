#include "ui/ui_main_menu.h"

#include <stdio.h>
#include <stdlib.h>

#include <log/log.h>

#include "../conf/ui.h"

#include "common.hh"
#include "core/app_state.h"
#include "driver/hardware.h"
#include "driver/mcp3021.h"
#include "driver/screen.h"
#include "lang/language.h"
#include "ui/page_analog_rssi.h"
#include "ui/page_autoscan.h"
#include "ui/page_clock.h"
#include "ui/page_common.h"
#include "ui/page_elrs.h"
#include "ui/page_fans.h"
#include "ui/page_focus_chart.h"
#include "ui/page_headtracker.h"
#include "ui/page_imagesettings.h"
#include "ui/page_input.h"
#include "ui/page_modulebay.h"
#include "ui/page_osd.h"
#include "ui/page_playback.h"
#include "ui/page_power.h"
#include "ui/page_record.h"
#include "ui/page_scannow.h"
#include "ui/page_sleep.h"
#include "ui/page_source.h"
#include "ui/page_storage.h"
#include "ui/page_version.h"
#include "ui/page_wifi.h"
#include "ui/ui_image_setting.h"
#include "ui/ui_keyboard.h"
#include "ui/ui_porting.h"
#include "ui/ui_style.h"

#ifndef UI_NAV_ANIM_MS
#define UI_NAV_ANIM_MS 220
#endif

#define STATE_PAGE_OPEN  LV_STATE_USER_1 // the dial works in the page of this entry
#define STATE_GROUP_OPEN LV_STATE_USER_1 // the dial works in the pages of this group

progress_bar_t progress_bar;

static lv_obj_t *menu;

/**
 * To contain all menu pages.
 */

#define PAGE_PACK_MAX_NUM  19
#define PAGE_GROUP_MAX_NUM 6

typedef struct {
    const char *name;
    page_pack_t *pages[PAGE_GROUP_MAX_NUM];
    lv_obj_t *label;
    size_t cur; // the page last used
} page_group_t;

// The main menu in the order of the dial
static page_group_t page_groups[] = {
    {.name = "Fly", .pages = {&pp_scannow, &pp_source, &pp_autoscan}},
    {.name = "Display", .pages = {&pp_imagesettings, &pp_osd, &pp_focus_chart}},
    {.name = "Record", .pages = {&pp_record, &pp_playback, &pp_storage}},
#if defined(HDZBOXPRO) || defined(HDZGOGGLE2)
    {.name = "Connect", .pages = {&pp_elrs, &pp_wifi, &pp_headtracker, &pp_analog_rssi}},
#elif defined(HDZGOGGLE)
    {.name = "Connect", .pages = {&pp_elrs, &pp_wifi, &pp_headtracker, &pp_modulebay}},
#endif
    {.name = "Goggle", .pages = {&pp_power, &pp_fans, &pp_input, &pp_clock, &pp_version, &pp_sleep}},
};

static page_pack_t *page_packs[PAGE_PACK_MAX_NUM];
static size_t page_packs_count = 0;
static page_pack_t *post_bootup_actions[18];
static size_t post_bootup_actions_count = 0;
static bool bootup_actions_fired = false;

static page_pack_t *find_pp(lv_obj_t *page) {
    for (uint32_t i = 0; i < page_packs_count; i++) {
        if (page_packs[i]->page == page) {
            return page_packs[i];
        }
    }
    return NULL;
}

static void select_menu_tab(page_pack_t *pp) {
    lv_obj_add_state(pp->label, STATE_PAGE_OPEN);
}

static void deselect_menu_tab(page_pack_t *pp) {
    lv_obj_clear_state(pp->label, STATE_PAGE_OPEN);
}

static bool page_is_available(const page_pack_t *pp) {
    return g_setting.has_all_features || (pp != &pp_elrs && pp != &pp_wifi);
}

/**
 * The main menu has two levels. The groups come first. Opening one moves the
 * groups to the background, on the left, and its pages take their place.
 */

#define NAV_SHRUNK 256 // nav_position with the groups in the background

static lv_obj_t *nav_groups;
static lv_obj_t *nav_pages;
static page_group_t *current_group = &page_groups[0];
static bool group_is_open = false;
static int32_t nav_position = 0;

static int32_t nav_between(int32_t from, int32_t to) {
    return from + (to - from) * nav_position / NAV_SHRUNK;
}

static void nav_set_position(void *var, int32_t position) {
    static const lv_font_t *const fonts[] = {UI_NAV_SHRINK_FONTS};
    nav_position = position;

    // Text is not scaled but drawn in ever smaller fonts, to stay sharp and cheap to draw
    const lv_font_t *font = fonts[nav_between(0, ARRAY_SIZE(fonts) - 1)];
    const int32_t line_height = lv_font_get_line_height(font);
    const int32_t row_height = nav_between(UI_NAV_ROW_HEIGHT, UI_NAV_BACK_ROW_HEIGHT);
    const int32_t width = nav_between(UI_NAV_WIDTH, UI_NAV_BACK_WIDTH);

    lv_obj_set_style_translate_x(nav_groups, nav_between(0, UI_NAV_BACK_X), 0);
    lv_obj_set_style_text_opa(nav_groups, nav_between(LV_OPA_COVER, UI_NAV_BACK_OPA), 0);
    for (size_t i = 0; i < ARRAY_SIZE(page_groups); i++) {
        lv_obj_t *label = page_groups[i].label;
        lv_obj_set_size(label, width, row_height);
        lv_obj_set_style_text_font(label, font, 0);
        lv_obj_set_style_pad_top(label, (row_height - line_height) / 2, 0);
        lv_obj_align(lv_obj_get_child(label, 0), LV_ALIGN_TOP_RIGHT, 0, (line_height - UI_NAV_ALERT_SIZE) / 2);
    }

    lv_obj_set_style_translate_x(nav_pages, nav_between(UI_NAV_PREVIEW_X, 0), 0);
    lv_obj_set_style_text_opa(nav_pages, nav_between(UI_NAV_BACK_OPA, LV_OPA_COVER), 0);
}

// The page shows once its entry has arrived
static void nav_arrived(lv_anim_t *anim) {
    lv_obj_t *page_area = ((lv_menu_t *)menu)->main;
    if (group_is_open) {
        lv_obj_clear_flag(page_area, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(page_area, LV_OBJ_FLAG_HIDDEN);
    }
}

static void set_group_open(bool open, bool animate) {
    if (group_is_open != open) {
        group_is_open = open;
        if (open) {
            lv_obj_add_state(current_group->label, STATE_GROUP_OPEN);
            lv_obj_add_state(current_group->pages[current_group->cur]->label, LV_STATE_CHECKED);
        } else {
            lv_obj_clear_state(current_group->label, STATE_GROUP_OPEN);
            lv_obj_clear_state(current_group->pages[current_group->cur]->label, LV_STATE_CHECKED);
            lv_obj_add_flag(((lv_menu_t *)menu)->main, LV_OBJ_FLAG_HIDDEN);
        }
    }

    const int32_t target = open ? NAV_SHRUNK : 0;
    lv_anim_del(nav_groups, nav_set_position);
    if (!animate) {
        nav_set_position(nav_groups, target);
        nav_arrived(NULL);
        return;
    }

    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, nav_groups);
    lv_anim_set_exec_cb(&anim, nav_set_position);
    lv_anim_set_values(&anim, nav_position, target);
    lv_anim_set_time(&anim, UI_NAV_ANIM_MS);
    lv_anim_set_path_cb(&anim, lv_anim_path_ease_out);
    lv_anim_set_ready_cb(&anim, nav_arrived);
    lv_anim_start(&anim);
}

bool main_menu_open_group(void) {
    if (group_is_open) {
        return false;
    }
    set_group_open(true, true);
    return true;
}

bool main_menu_close_group(void) {
    if (!group_is_open) {
        return false;
    }
    set_group_open(false, true);
    return true;
}

static void load_page(page_pack_t *pp) {
    lv_menu_clear_history(menu);
    lv_menu_set_page(menu, pp->page);
}

static void select_group(page_group_t *group) {
    lv_obj_clear_state(current_group->label, LV_STATE_CHECKED);
    lv_obj_add_state(group->label, LV_STATE_CHECKED);
    current_group = group;

    for (size_t i = 0; i < ARRAY_SIZE(page_groups); i++) {
        for (size_t k = 0; k < PAGE_GROUP_MAX_NUM && page_groups[i].pages[k]; k++) {
            page_pack_t *pp = page_groups[i].pages[k];
            if (!page_is_available(pp)) {
                continue;
            }
            if (&page_groups[i] == group) {
                lv_obj_clear_flag(pp->label, LV_OBJ_FLAG_HIDDEN);
            } else {
                lv_obj_add_flag(pp->label, LV_OBJ_FLAG_HIDDEN);
            }
        }
    }

    while (!page_is_available(group->pages[group->cur])) {
        group->cur++; // every group has pages that are always there
    }
    load_page(group->pages[group->cur]);
}

static void select_page_of_group(int step) {
    page_group_t *group = current_group;
    size_t count = 0;
    while (count < PAGE_GROUP_MAX_NUM && group->pages[count]) {
        count++;
    }

    lv_obj_clear_state(group->pages[group->cur]->label, LV_STATE_CHECKED);
    do {
        group->cur = (group->cur + count + step) % count;
    } while (!page_is_available(group->pages[group->cur]));
    lv_obj_add_state(group->pages[group->cur]->label, LV_STATE_CHECKED);
    load_page(group->pages[group->cur]);
}

/**
 * What the dial and buttons do right now, along the bottom of the menu.
 */

#define HINT_MAX_NUM 4

typedef enum {
    HINTS_NONE = 0,
    HINTS_MENU,
    HINTS_GROUP,
    HINTS_PAGE,
    HINTS_EDIT,
    HINTS_CONFIRM,
    HINTS_SCAN,
    HINTS_PLAYBACK,
    HINTS_TOTAL
} hints_t;

typedef struct {
    const char *key;
    const char *action;
} hint_t;

static const hint_t hint_texts[HINTS_TOTAL][HINT_MAX_NUM] = {
    [HINTS_MENU] = {{"Scroll", "move"}, {"Click", "open"}, {"Hold", "return to video"}},
    [HINTS_GROUP] = {{"Scroll", "move"}, {"Click", "open"}, {"Hold", "back to menu"}},
    [HINTS_PAGE] = {{"Scroll", "move"}, {"Click", "select"}, {"Hold", "back to menu"}},
    [HINTS_EDIT] = {{"Scroll", "adjust"}, {"Click", "set"}, {"Hold", "back to menu"}},
    [HINTS_CONFIRM] = {{"Click", "confirm"}, {"Scroll", "cancel"}},
    [HINTS_SCAN] = {{"Scroll", "pick a channel"}, {"Click", "watch it"}, {"Hold", "back to menu"}},
    [HINTS_PLAYBACK] = {{"Click", "play"}, {"Right button", "star"}, {"Hold right button", "delete"}, {"Hold", "back to menu"}},
};

static lv_obj_t *hint_bar;
static lv_obj_t *hint_labels[HINT_MAX_NUM][2];

static void hints_create(void) {
    hint_bar = lv_obj_create(lv_scr_act());
    lv_obj_remove_style_all(hint_bar);
    lv_obj_set_size(hint_bar, UI_HINT_SIZE);
    lv_obj_set_pos(hint_bar, UI_HINT_POSITION);
    lv_obj_clear_flag(hint_bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(hint_bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(hint_bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_text_font(hint_bar, UI_HINT_FONT, 0);

    for (int i = 0; i < HINT_MAX_NUM; i++) {
        for (int k = 0; k < 2; k++) {
            hint_labels[i][k] = lv_label_create(hint_bar);
            lv_label_set_text(hint_labels[i][k], "");
            lv_obj_set_style_text_color(hint_labels[i][k], lv_color_hex(k ? TEXT_COLOR_DIM : TEXT_COLOR_DEFAULT), 0);
            lv_obj_set_style_pad_right(hint_labels[i][k], k ? UI_HINT_GAP : UI_HINT_KEY_GAP, 0);
        }
    }
}

static void hints_show(hints_t hints) {
    static hints_t current = HINTS_NONE;
    if (hints == current) {
        return;
    }
    current = hints;

    for (int i = 0; i < HINT_MAX_NUM; i++) {
        const hint_t *hint = &hint_texts[hints][i];
        lv_label_set_text(hint_labels[i][0], hint->key ? _lang(hint->key) : "");
        lv_label_set_text(hint_labels[i][1], hint->action ? _lang(hint->action) : "");
    }
}

// For work that keeps the UI busy. main_menu_update() brings the hints back.
void main_menu_hide_hints(void) {
    hints_show(HINTS_NONE);
}

static hints_t hints_for_state(void) {
    const page_pack_t *pp = find_pp(lv_menu_get_cur_main_page(menu));

    switch (g_app_state) {
    case APP_STATE_MAINMENU:
        return group_is_open ? HINTS_GROUP : HINTS_MENU;
    case APP_STATE_SUBMENU_ITEM_FOCUSED:
        return HINTS_EDIT;
    case APP_STATE_SUBMENU:
    case APP_STATE_WIFI:
        if (pp == &pp_scannow) {
            return g_scanning ? HINTS_NONE : HINTS_SCAN;
        }
        if (pp == &pp_playback) {
            return HINTS_PLAYBACK;
        }
        if (pp && rows_are_editing(&pp->p_arr)) {
            return HINTS_EDIT;
        }
        if (pp && pp->p_arr.max && lv_obj_has_flag(pp->p_arr.panel[pp->p_arr.cur], FLAG_ROW_CONFIRM)) {
            return HINTS_CONFIRM;
        }
        return HINTS_PAGE;
    default:
        return HINTS_NONE;
    }
}

void submenu_enter(void) {
    page_pack_t *pp = find_pp(lv_menu_get_cur_main_page(menu));
    if (!pp) {
        return;
    }

    // some pages keep the UI busy from here on, so do not wait for the animation
    set_group_open(true, false);
    select_menu_tab(pp);

    if (pp->p_arr.max) {
        // if we have selectable entries, select the first selectable one
        for (pp->p_arr.cur = 0; !lv_obj_has_flag(pp->p_arr.panel[pp->p_arr.cur], FLAG_SELECTABLE); ++pp->p_arr.cur)
            ;
        set_select_item(&pp->p_arr, pp->p_arr.cur);
    }

    if (pp == &pp_scannow) {
        // the scan runs until it is done, without going through main_menu_update()
        hints_show(HINTS_NONE);
    }

    if (pp->enter) {
        // if your page as a enter event handler, call it
        pp->enter();
    }
}

void submenu_right_button(bool is_short) {
    page_pack_t *pp = find_pp(lv_menu_get_cur_main_page(menu));
    if (!pp) {
        return;
    }

    if (pp->on_right_button) {
        // if your page has a right_button event handler, call it
        pp->on_right_button(is_short);
    }
}

void submenu_roller(uint8_t key) {
    page_pack_t *pp = find_pp(lv_menu_get_cur_main_page(menu));
    if (!pp) {
        return;
    }

    if (pp->p_arr.max) {
        // if we have selectable entries, move selection
        if (key == DIAL_KEY_UP) {
            do {
                if (pp->p_arr.cur < pp->p_arr.max - 1)
                    pp->p_arr.cur++;
                else
                    pp->p_arr.cur = 0;
            } while (!lv_obj_has_flag(pp->p_arr.panel[pp->p_arr.cur], FLAG_SELECTABLE));
        } else if (key == DIAL_KEY_DOWN) {
            do {
                if (pp->p_arr.cur > 0)
                    pp->p_arr.cur--;
                else
                    pp->p_arr.cur = pp->p_arr.max - 1;
            } while (!lv_obj_has_flag(pp->p_arr.panel[pp->p_arr.cur], FLAG_SELECTABLE));
        }
        LOGI("submenu_roller %d, %d", pp->p_arr.cur, pp->p_arr.max - 1);
        set_select_item(&pp->p_arr, pp->p_arr.cur);
    }

    // Allow roller to have latest item selected
    if (pp->on_roller) {
        // if your page as a roller event handler, call it
        pp->on_roller(key);
    }
}

// the submenu pages called on_roller event handler has to update
// the selection by setting pp->p_arr.cur if a selection change is needed
void submenu_roller_no_selection_change(uint8_t key) {
    page_pack_t *pp = find_pp(lv_menu_get_cur_main_page(menu));
    if (!pp) {
        return;
    }

    if (pp->on_roller) {
        // if your page as a roller event handler, call it
        pp->on_roller(key);
    }

    set_select_item(&pp->p_arr, pp->p_arr.cur);
}

void submenu_exit() {
    LOGI("submenu_exit");
    app_state_push(APP_STATE_MAINMENU);

    page_pack_t *pp = find_pp(lv_menu_get_cur_main_page(menu));
    if (!pp) {
        return;
    }

    deselect_menu_tab(pp);

    if (pp->exit) {
        // if your page as a exit event handler, call it
        pp->exit();
    }

    if (pp->p_arr.max) {
        // if we have selectable icons, reset the selector
        pp->p_arr.cur = 0;
        set_select_item(&pp->p_arr, -1);
    }
}

void submenu_click(void) {
    page_pack_t *pp = find_pp(lv_menu_get_cur_main_page(menu));
    if (!pp) {
        return;
    }

    if (pp->on_click) {
        // if your page as a click event handler, call it
        pp->on_click(DIAL_KEY_CLICK, pp->p_arr.cur);
    }

    if (pp->p_arr.max && g_app_state != APP_STATE_WIFI) {
        // if we have selectable icons, check if we hit the back button
        if (pp->p_arr.cur == pp->p_arr.max - 1) {
            submenu_exit();
        }
    }
}

void menu_nav(uint8_t key) {
    const int step = key == DIAL_KEY_UP ? 1 : (key == DIAL_KEY_DOWN ? -1 : 0);
    LOGI("menu_nav: key = %d, step = %d", key, step);

    if (group_is_open) {
        select_page_of_group(step);
    } else {
        const size_t count = ARRAY_SIZE(page_groups);
        select_group(&page_groups[((current_group - page_groups) + count + step) % count]);
    }
}

static void menu_reinit(void) {
    LOGI("menu_reinit");

    page_pack_t *pp = find_pp(lv_menu_get_cur_main_page(menu));
    if (!pp) {
        return;
    }

    if ((pp == &pp_scannow)) {
        scan_reinit();
    }

    deselect_menu_tab(pp);

    if (pp->p_arr.max) {
        // if we have selectable icons, reset the selector
        pp->p_arr.cur = 0;
        set_select_item(&pp->p_arr, -1);
    }
}

bool main_menu_is_shown(void) {
    return !lv_obj_has_flag(menu, LV_OBJ_FLAG_HIDDEN);
}

static void set_menu_visible(bool visible) {
    if (visible) {
        lv_obj_clear_flag(menu, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(nav_groups, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(nav_pages, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(hint_bar, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(menu, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(nav_groups, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(nav_pages, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(hint_bar, LV_OBJ_FLAG_HIDDEN);
    }
}

void main_menu_show(bool is_show) {
    if (is_show) {
        menu_reinit();
    }
    set_menu_visible(is_show);
}

static lv_obj_t *create_nav_list(void) {
    lv_obj_t *list = lv_obj_create(lv_scr_act());
    lv_obj_remove_style_all(list);
    lv_obj_set_size(list, UI_MENU_ROOT_SIZE);
    lv_obj_set_pos(list, UI_MENU_POSITION);
    lv_obj_clear_flag(list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    return list;
}

static lv_obj_t *create_nav_label(lv_obj_t *parent, const char *name) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, _lang(name));
    lv_obj_set_size(label, UI_NAV_WIDTH, UI_NAV_ROW_HEIGHT);
    lv_obj_set_style_text_font(label, UI_NAV_FONT, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(TEXT_COLOR_DEFAULT), 0);
    lv_obj_set_style_pad_left(label, UI_NAV_PAD, 0);
    lv_obj_set_style_pad_top(label, (UI_NAV_ROW_HEIGHT - lv_font_get_line_height(UI_NAV_FONT)) / 2, 0);
    lv_obj_add_style(label, &style_select, LV_STATE_CHECKED);
    lv_obj_set_style_text_color(label, lv_color_hex(UI_COLOR_BAR_TEXT), LV_STATE_CHECKED);
    lv_obj_set_style_text_opa(label, LV_OPA_COVER, LV_STATE_CHECKED);

    // shown by main_menu_set_alert()
    lv_obj_t *alert = lv_obj_create(label);
    lv_obj_remove_style_all(alert);
    lv_obj_set_size(alert, UI_NAV_ALERT_SIZE, UI_NAV_ALERT_SIZE);
    lv_obj_set_style_radius(alert, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(alert, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(alert, lv_color_hex(UI_COLOR_ERROR), 0);
    lv_obj_add_flag(alert, LV_OBJ_FLAG_HIDDEN);
    lv_obj_align(alert, LV_ALIGN_TOP_RIGHT, 0, (lv_font_get_line_height(UI_NAV_FONT) - UI_NAV_ALERT_SIZE) / 2);

    return label;
}

static void main_menu_create_group(page_group_t *group) {
    group->label = create_nav_label(nav_groups, group->name);
    lv_label_set_long_mode(group->label, LV_LABEL_LONG_DOT);
    lv_obj_set_style_bg_opa(group->label, LV_OPA_TRANSP, LV_STATE_CHECKED | STATE_GROUP_OPEN);
    lv_obj_add_style(group->label, &style_highlight_text, LV_STATE_CHECKED | STATE_GROUP_OPEN);
}

static void main_menu_create_entry(page_pack_t *pp) {
    LOGD("creating main menu entry %s", pp->name);

    pp->page = pp->create(menu, &pp->p_arr);

    pp->label = create_nav_label(nav_pages, pp->name);
    lv_label_set_long_mode(pp->label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_pad_right(pp->label, UI_NAV_PAD, 0);
    lv_obj_set_style_bg_color(pp->label, lv_color_hex(UI_COLOR_PANEL), LV_STATE_CHECKED | STATE_PAGE_OPEN);
    lv_obj_set_style_text_color(pp->label, lv_color_hex(TEXT_COLOR_DEFAULT), LV_STATE_CHECKED | STATE_PAGE_OPEN);

    if (pp->on_created) {
        pp->on_created();
    }
    LOGD("Done");
}

static void set_alert_visible(lv_obj_t *label, bool visible) {
    lv_obj_t *alert = lv_obj_get_child(label, 0);
    if (visible) {
        lv_obj_clear_flag(alert, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(alert, LV_OBJ_FLAG_HIDDEN);
    }
}

void main_menu_set_alert(const page_pack_t *pp, bool visible) {
    set_alert_visible(pp->label, visible);

    // also on the group, whose pages can be hidden
    for (size_t i = 0; i < ARRAY_SIZE(page_groups); i++) {
        for (size_t k = 0; k < PAGE_GROUP_MAX_NUM && page_groups[i].pages[k]; k++) {
            if (page_groups[i].pages[k] == pp) {
                set_alert_visible(page_groups[i].label, visible);
            }
        }
    }
}

static int post_bootup_actions_cmp(const void *lhs, const void *rhs) {
    page_pack_t *lpp = *(page_pack_t **)lhs;
    page_pack_t *rpp = *(page_pack_t **)rhs;
    const int32_t lpri = lpp->post_bootup_run_priority;
    const int32_t rpri = rpp->post_bootup_run_priority;

    if (lpri < rpri) {
        return -1;
    } else if (lpri > rpri) {
        return 1;
    }

    return 0;
}

void main_menu_init(void) {
    menu = lv_menu_create(lv_scr_act());
    lv_obj_clear_flag(menu, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_set_style_bg_color(menu, lv_color_hex(UI_COLOR_BG), 0);
    lv_obj_set_style_border_width(menu, 0, 0);
    lv_obj_set_size(menu, UI_MENU_SIZE);
    lv_obj_set_pos(menu, UI_MENU_POSITION);

    nav_groups = create_nav_list();
    nav_pages = create_nav_list();

    for (size_t i = 0; i < ARRAY_SIZE(page_groups); i++) {
        main_menu_create_group(&page_groups[i]);
        for (size_t k = 0; k < PAGE_GROUP_MAX_NUM && page_groups[i].pages[k]; k++) {
            page_pack_t *pp = page_groups[i].pages[k];
            if (!page_is_available(pp)) {
                continue;
            }
            page_packs[page_packs_count++] = pp;
            main_menu_create_entry(pp);
            if (pp->post_bootup_run_priority > 0 && pp->post_bootup_run_function != NULL) {
                post_bootup_actions[post_bootup_actions_count++] = pp;
            }
        }
    }

    // Resort based on priority
    qsort(post_bootup_actions, post_bootup_actions_count, sizeof(post_bootup_actions[0]), post_bootup_actions_cmp);

    // The sidebar of the menu stays empty. It keeps the space for the lists above.
    lv_menu_set_sidebar_page(menu, lv_menu_page_create(menu, NULL));
    lv_obj_t *sidebar = ((lv_menu_t *)menu)->sidebar;
    lv_obj_set_width(sidebar, UI_NAV_WIDTH);
    lv_obj_set_style_border_width(sidebar, 0, 0);
    lv_obj_add_flag(lv_menu_get_sidebar_header(menu), LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(lv_menu_get_cur_sidebar_page(menu), LV_OBJ_FLAG_SCROLLABLE);

    select_group(&page_groups[0]);
    set_group_open(false, false);

    hints_create();

    progress_bar.bar = lv_bar_create(lv_scr_act());
    lv_obj_set_size(progress_bar.bar, UI_MENU_PROG_BAR_SIZE);
    lv_obj_align(progress_bar.bar, LV_ALIGN_CENTER, 0, 0);
    lv_obj_add_flag(progress_bar.bar, LV_OBJ_FLAG_HIDDEN);
    progress_bar.start = 0;
    progress_bar.val = 0;

    // Create Keyboard Object
    keyboard_init();
}

static void bootup_action_completed() {
    bootup_actions_fired = false;
}

static void handle_bootup_action() {
    static page_pack_t **next_bootup_action = &post_bootup_actions[0];
    if (next_bootup_action - &post_bootup_actions[0] >= post_bootup_actions_count) {
        return;
    }

    (*next_bootup_action++)->post_bootup_run_function(bootup_action_completed);
}

void main_menu_update() {
    static uint32_t delta_ms = 0;
    uint32_t now_ms = time_ms();
    delta_ms = now_ms - delta_ms;

    for (uint32_t i = 0; i < page_packs_count; i++) {
        if (page_packs[i]->on_update) {
            page_packs[i]->on_update(delta_ms);
        }
    }

    hints_show(hints_for_state());

    if (!bootup_actions_fired) {
        bootup_actions_fired = true;
        handle_bootup_action();
    }
    delta_ms = now_ms;
}

void progress_bar_update() {
    static uint8_t state = 0; // 0=idle, 1= in process

    switch (state) {
    case 0:
        if (progress_bar.start) { // to start the progress bar
            state = 1;
            set_menu_visible(false);
            lv_obj_clear_flag(progress_bar.bar, LV_OBJ_FLAG_HIDDEN);
            progress_bar.val = 0;
            // LOGI("Progress bar start");
        }
        break;

    case 1:
        if (progress_bar.start == 0) { // to end end progress bar
            state = 0;
            set_menu_visible(true);
            lv_obj_add_flag(progress_bar.bar, LV_OBJ_FLAG_HIDDEN);
            progress_bar.val = 0;
            // LOGI("Progress bar end");
        }
        break;
    }

    if (state == 1) {
        if (progress_bar.val < 100)
            progress_bar.val += 4;
        lv_bar_set_value(progress_bar.bar, progress_bar.val, LV_ANIM_OFF);
        lv_timer_handler();
    }
}
