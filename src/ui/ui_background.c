#include "ui_background.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <log/log.h>
#include <lvgl/lvgl.h>

#include "../conf/ui.h"

#include "ui/page_common.h"
#include "ui/ui_style.h"
#include "util/filesystem.h"

#define BACKGROUND_PATH "/mnt/extsd/resource/background."
#define MAX_SOURCE_SIZE (4096 * 4096)
#define BRIGHTNESS      160 // of 256, to keep the text readable

static lv_obj_t *background;
static lv_img_dsc_t image;

// Decodes the whole picture. The caller frees the pixels.
static lv_color_t *decode(const char *path, int *width, int *height) {
    lv_img_decoder_dsc_t decoder;
    lv_img_header_t header;
    if (lv_img_decoder_get_info(path, &header) != LV_RES_OK || header.w == 0 || header.h == 0 ||
        header.w * header.h > MAX_SOURCE_SIZE || lv_img_decoder_open(&decoder, path, lv_color_white(), 0) != LV_RES_OK) {
        return NULL;
    }

    const int w = header.w;
    const int h = header.h;
    lv_color_t *pixels = malloc(w * h * sizeof(lv_color_t));
    bool ok = pixels != NULL;
    if (ok && decoder.img_data) {
        // PNG files are decoded with an alpha channel, which takes the unused byte of a pixel
        memcpy(pixels, decoder.img_data, w * h * sizeof(lv_color_t));
    } else {
        for (int y = 0; ok && y < h; y++) {
            ok = lv_img_decoder_read_line(&decoder, 0, y, w, (uint8_t *)&pixels[y * w]) == LV_RES_OK;
        }
    }
    lv_img_decoder_close(&decoder);

    if (!ok) {
        free(pixels);
        return NULL;
    }
    *width = w;
    *height = h;
    return pixels;
}

// Fills the screen with the middle of the picture, scaled and darkened
static void scale(const lv_color_t *src, int src_w, int src_h, lv_color_t *dst, int dst_w, int dst_h) {
    // the part of the picture that has the shape of the screen
    const int crop_w = LV_MIN(src_w, (int)((int64_t)src_h * dst_w / dst_h));
    const int crop_h = LV_MIN(src_h, (int)((int64_t)src_w * dst_h / dst_w));
    src += (src_h - crop_h) / 2 * src_w + (src_w - crop_w) / 2;

    for (int y = 0; y < dst_h; y++) {
        const int y0 = y * crop_h / dst_h;
        const int y1 = LV_MIN(LV_MAX(y0 + 1, (y + 1) * crop_h / dst_h), crop_h);
        for (int x = 0; x < dst_w; x++) {
            const int x0 = x * crop_w / dst_w;
            const int x1 = LV_MIN(LV_MAX(x0 + 1, (x + 1) * crop_w / dst_w), crop_w);
            uint32_t red = 0, green = 0, blue = 0;
            for (int sy = y0; sy < y1; sy++) {
                for (int sx = x0; sx < x1; sx++) {
                    const lv_color_t c = src[sy * src_w + sx];
                    red += c.ch.red;
                    green += c.ch.green;
                    blue += c.ch.blue;
                }
            }
            const uint32_t div = (y1 - y0) * (x1 - x0) * 256;
            *dst++ = lv_color_make(red * BRIGHTNESS / div, green * BRIGHTNESS / div, blue * BRIGHTNESS / div);
        }
    }
}

static bool load(const char *extension) {
    char path[64];
    snprintf(path, sizeof(path), BACKGROUND_PATH "%s", extension);
    if (!fs_file_exists(path)) {
        return false;
    }
    snprintf(path, sizeof(path), "A:" BACKGROUND_PATH "%s", extension);

    int width, height;
    lv_color_t *source = decode(path, &width, &height);
    if (!source) {
        LOGE("cannot read %s", path);
        return false;
    }

    const size_t size = DISP_HOR_RES_FHD * DISP_VER_RES_FHD * sizeof(lv_color_t);
    lv_color_t *pixels = malloc(size);
    if (pixels) {
        scale(source, width, height, pixels, DISP_HOR_RES_FHD, DISP_VER_RES_FHD);
        image.header.cf = LV_IMG_CF_TRUE_COLOR;
        image.header.w = DISP_HOR_RES_FHD;
        image.header.h = DISP_VER_RES_FHD;
        image.data_size = size;
        image.data = (const uint8_t *)pixels;
        lv_img_set_src(background, &image);
        lv_obj_clear_flag(background, LV_OBJ_FLAG_HIDDEN);
        style_set_panel_over_image();
        LOGI("background %s, %dx%d", path, width, height);
    }
    free(source);
    return pixels != NULL;
}

void ui_background_init(void) {
    background = lv_img_create(lv_scr_act());
    lv_obj_set_pos(background, 0, 0);
    lv_obj_add_flag(background, LV_OBJ_FLAG_HIDDEN);
}

// The SD card can take a while to appear. Looks for a picture once it has.
bool ui_background_update(void) {
    static bool done = false;
    if (done || !g_sdcard_enable) {
        return false;
    }
    done = true;
    return load("jpg") || load("png");
}
