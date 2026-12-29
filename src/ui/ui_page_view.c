#include "ui_page_view.h"

#include <stdlib.h>

#include <log/log.h>

#include "../conf/ui.h"

#include "common.hh"
#include "ui/ui_draw.h"

static lv_obj_t *view;
static lv_obj_t *panel; // what the view stands for
static lv_obj_t *page;  // what is drawn on it
static lv_opa_t opacity = LV_OPA_COVER;
static bool held = false;

typedef struct {
    int16_t first; // drawn pixels, the rest of a row is empty
    int16_t last;
} span_t;

static lv_color_t *picture; // of the page, in its full size
static int picture_width;
static int picture_height;
static span_t spans[UI_PANEL_HEIGHT * 2];
static uint32_t slide_start;
static int slide_frames;

static void take_picture(void) {
    static uint32_t capacity = 0;
    const uint32_t size = lv_snapshot_buf_size_needed(page, LV_IMG_CF_TRUE_COLOR);
    if (size > capacity) {
        free(picture);
        picture = malloc(size);
        capacity = picture ? size : 0;
    }
    lv_img_dsc_t dsc;
    picture_height = 0;
    if (!picture || lv_snapshot_take_to_buf(page, LV_IMG_CF_TRUE_COLOR, &dsc, picture, capacity) != LV_RES_OK) {
        LOGE("no picture of the page");
        return;
    }
    picture_width = dsc.header.w;
    picture_height = LV_MIN(dsc.header.h, ARRAY_SIZE(spans));

    // Pixels that nothing was drawn to are still zero, the others get their alpha
    lv_color_t *px = picture;
    for (int y = 0; y < picture_height; y++, px += picture_width) {
        int first = 0;
        int last = picture_width - 1;
        while (first <= last && px[first].full == 0) {
            first++;
        }
        while (last > first && px[last].full == 0) {
            last--;
        }
        for (int x = first; x <= last; x++) {
            if (px[x].full) {
                px[x].ch.alpha = 0xFF;
            }
        }
        spans[y] = (span_t){first, last};
    }
}

static inline uint32_t mix(uint32_t from, uint32_t to, uint32_t part) {
    const uint32_t mask = 0x00FF00FF;
    const uint32_t low = (((from & mask) * (256 - part) + (to & mask) * part) >> 8) & mask;
    const uint32_t high = (((from >> 8) & mask) * (256 - part) + ((to >> 8) & mask) * part) & ~mask;
    return low | high;
}

static void on_draw(lv_event_t *event) {
    lv_draw_ctx_t *draw_ctx = lv_event_get_draw_ctx(event);
    if (held) {
        slide_frames++;
    } else {
        take_picture();
    }

    // The panel is as large as the view. The page can extend beyond it.
    const int scale = lv_area_get_width(&view->coords) * 65536 / lv_area_get_width(&panel->coords);
    const int step = 65536LL * 65536 / scale;
    const int offset_x = page->coords.x1 - panel->coords.x1;
    const int offset_y = page->coords.y1 - panel->coords.y1;

    lv_area_t area;
    if (picture_height == 0 || !_lv_area_intersect(&area, &view->coords, draw_ctx->clip_area)) {
        return;
    }
    const int stride = lv_area_get_width(draw_ctx->buf_area);
    static lv_color_t row[UI_PAGE_PANEL_WIDTH + 1];

    for (int y = area.y1; y <= area.y2; y++) {
        // position in the picture, in 1/65536 pixels
        const int src_y = (y - view->coords.y1) * step + step / 2 - 32768 - offset_y * 65536;
        const int y0 = src_y >> 16;
        if (y0 < 0 || y0 >= picture_height) {
            continue;
        }
        const int y1 = LV_MIN(y0 + 1, picture_height - 1);
        const int first = LV_MIN(spans[y0].first, spans[y1].first);
        const int last = LV_MAX(spans[y0].last, spans[y1].last);
        if (first > last) {
            continue;
        }

        const int x_first = LV_MAX(area.x1, view->coords.x1 + (int)(((int64_t)(first + offset_x) * scale) >> 16) - 1);
        const int x_last = LV_MIN3(area.x2, view->coords.x1 + (int)(((int64_t)(last + offset_x + 1) * scale) >> 16) + 1,
                                   x_first + (int)ARRAY_SIZE(row) - 1);
        const lv_color_t *line0 = picture + y0 * picture_width;
        const lv_color_t *line1 = picture + y1 * picture_width;
        const uint32_t part_y = (src_y >> 8) & 0xFF;
        int src_x = (x_first - view->coords.x1) * step + step / 2 - 32768 - offset_x * 65536;

        lv_color_t *out = row;
        if (held) {
            // While it moves the nearest pixel is good enough
            const lv_color_t *line = part_y < 128 ? line0 : line1;
            src_x += 32768;
            for (int x = x_first; x <= x_last; x++, src_x += step) {
                *out++ = line[LV_CLAMP(0, src_x >> 16, picture_width - 1)];
            }
        } else {
            for (int x = x_first; x <= x_last; x++, src_x += step) {
                const int x0 = LV_CLAMP(0, src_x >> 16, picture_width - 2);
                const uint32_t part_x = (src_x >> 8) & 0xFF;
                out->full = mix(mix(line0[x0].full, line0[x0 + 1].full, part_x), mix(line1[x0].full, line1[x0 + 1].full, part_x), part_y);
                out++;
            }
        }

        lv_color_t *dst = (lv_color_t *)draw_ctx->buf + (y - draw_ctx->buf_area->y1) * stride + x_first - draw_ctx->buf_area->x1;
        ui_draw_blend_row(dst, row, x_last - x_first + 1, opacity);
    }
}

lv_obj_t *ui_page_view_create(lv_obj_t *parent, lv_obj_t *panel_obj, lv_obj_t *page_obj) {
    panel = panel_obj;
    page = page_obj;
    view = lv_obj_create(parent);
    lv_obj_remove_style_all(view);
    lv_obj_clear_flag(view, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(view, on_draw, LV_EVENT_DRAW_MAIN_END, NULL);
    return view;
}

void ui_page_view_set_opa(lv_opa_t opa) {
    opacity = opa;
}

void ui_page_view_hold(void) {
    take_picture();
    held = true;
    slide_start = lv_tick_get();
    slide_frames = 0;
}

void ui_page_view_release(void) {
    if (held && slide_frames) {
        LOGI("slide: %d frames in %d ms", slide_frames, (int)lv_tick_elaps(slide_start));
    }
    held = false;
    lv_obj_invalidate(view);
}
