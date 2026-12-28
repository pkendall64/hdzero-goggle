#include "ui/ui_overlay.h"

#include "ui/ui_porting.h"
#include "ui/ui_style.h"

#define OVERLAY_COLOR  0x010101 // as behind the texts of the OSD
#define OVERLAY_RADIUS 14

bool overlay_is_fhd(void) {
    return lv_disp_get_hor_res(NULL) >= 1920;
}

lv_coord_t overlay_px(int px) {
    return overlay_is_fhd() ? px : (px * 2 + 1) / 3;
}

const lv_font_t *overlay_font(int size) {
    const bool fhd = overlay_is_fhd();
    switch (size) {
    case 32:
        return fhd ? &lv_font_montserrat_32 : &lv_font_montserrat_22;
    case 28:
        return fhd ? &lv_font_montserrat_28 : &lv_font_montserrat_18;
    default:
        return fhd ? &lv_font_montserrat_24 : &lv_font_montserrat_16;
    }
}

lv_coord_t overlay_width(void) {
    return lv_disp_get_hor_res(NULL) - DISP_OVERSCAN;
}

lv_coord_t overlay_height(void) {
    return lv_disp_get_ver_res(NULL) - DISP_OVERSCAN;
}

lv_obj_t *overlay_create_panel(int width, int pad) {
    lv_obj_t *panel = lv_obj_create(lv_scr_act());
    lv_obj_remove_style_all(panel);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(panel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_size(panel, width ? overlay_px(width) : LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(panel, lv_color_hex(OVERLAY_COLOR), 0);
    lv_obj_set_style_text_color(panel, lv_color_hex(TEXT_COLOR_DEFAULT), 0);
    lv_obj_set_style_radius(panel, overlay_px(OVERLAY_RADIUS), 0);
    lv_obj_set_style_pad_all(panel, overlay_px(pad), 0);
    lv_obj_align(panel, LV_ALIGN_CENTER, -DISP_OVERSCAN / 2, -DISP_OVERSCAN / 2);
    return panel;
}

void overlay_show(lv_obj_t *panel, bool visible) {
    if (visible != lv_obj_has_flag(panel, LV_OBJ_FLAG_HIDDEN)) {
        return;
    }
    if (visible) {
        lv_obj_clear_flag(panel, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(panel, LV_OBJ_FLAG_HIDDEN);
    }
}

void overlay_place(lv_obj_t *panel, lv_coord_t x, lv_coord_t bottom) {
    lv_obj_align(panel, LV_ALIGN_BOTTOM_MID, x - DISP_OVERSCAN / 2, -bottom - DISP_OVERSCAN);
}
