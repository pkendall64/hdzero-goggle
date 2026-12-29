#include "ui/ui_restart_warning.h"

#include <stdio.h>

#include <lvgl/lvgl.h>

#include "../conf/ui.h"

#include "lang/language.h"
#include "ui/page_common.h"

static lv_obj_t *warning = NULL;

void ui_restart_warning_show(void) {
    char buf[512];

    if (warning)
        return;

    snprintf(buf, sizeof(buf), "%s\n\n%s\n\n%s",
             _lang("Battery voltage, head tracking and HDMI output may not work"),
             _lang("Please repower goggle now"),
             _lang("Press any button to close"));
    warning = create_msgbox_item(_lang("Sensor error"), buf);

    lv_obj_set_style_text_color(lv_msgbox_get_title(warning), lv_color_hex(UI_COLOR_ERROR), 0);

    // Above the menu and the video
    lv_obj_set_parent(warning, lv_layer_top());
    lv_obj_center(warning);
}

bool ui_restart_warning_close(void) {
    if (!warning)
        return false;

    lv_msgbox_close(warning);
    warning = NULL;
    return true;
}
