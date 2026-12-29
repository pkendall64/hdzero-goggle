#include "ui_draw.h"

#include <string.h>

#include <lvgl/src/core/lv_refr.h>
#include <lvgl/src/draw/sw/lv_draw_sw.h>

#ifdef __ARM_NEON
#include <arm_neon.h>

// Divided by 255, for up to 255 * 255 + 254
static inline uint8x8_t div255(uint16x8_t value) {
    return vaddhn_u16(value, vsraq_n_u16(vdupq_n_u16(1), value, 8));
}
#endif

void ui_draw_fill_row(lv_color_t *dst, int count, lv_color_t color, lv_opa_t opa) {
    const uint8_t inverse = 255 - opa;
    const uint16_t blue = color.ch.blue * opa;
    const uint16_t green = color.ch.green * opa;
    const uint16_t red = color.ch.red * opa;

#ifdef __ARM_NEON
    const uint16x8_t blues = vdupq_n_u16(blue);
    const uint16x8_t greens = vdupq_n_u16(green);
    const uint16x8_t reds = vdupq_n_u16(red);
    const uint8x8_t inverses = vdup_n_u8(inverse);
    for (; count >= 8; count -= 8, dst += 8) {
        __builtin_prefetch(dst + 48);
        uint8x8x4_t px = vld4_u8((const uint8_t *)dst);
        px.val[0] = div255(vmlal_u8(blues, px.val[0], inverses));
        px.val[1] = div255(vmlal_u8(greens, px.val[1], inverses));
        px.val[2] = div255(vmlal_u8(reds, px.val[2], inverses));
        px.val[3] = vdup_n_u8(0xFF);
        vst4_u8((uint8_t *)dst, px);
    }
#endif

    for (; count > 0; count--, dst++) {
        dst->ch.blue = LV_UDIV255(blue + dst->ch.blue * inverse);
        dst->ch.green = LV_UDIV255(green + dst->ch.green * inverse);
        dst->ch.red = LV_UDIV255(red + dst->ch.red * inverse);
        dst->ch.alpha = 0xFF;
    }
}

void ui_draw_blend_row(lv_color_t *dst, const lv_color_t *src, int count, lv_opa_t opa) {
#ifdef __ARM_NEON
    const uint8x8_t opas = vdup_n_u8(opa);
    for (; count >= 8; count -= 8, dst += 8, src += 8) {
        const uint8x8x4_t from = vld4_u8((const uint8_t *)src);
        uint8x8x4_t px = vld4_u8((const uint8_t *)dst);
        const uint8x8_t inverses = vmvn_u8(div255(vmull_u8(from.val[3], opas)));
        px.val[0] = div255(vmlal_u8(vmull_u8(from.val[0], opas), px.val[0], inverses));
        px.val[1] = div255(vmlal_u8(vmull_u8(from.val[1], opas), px.val[1], inverses));
        px.val[2] = div255(vmlal_u8(vmull_u8(from.val[2], opas), px.val[2], inverses));
        px.val[3] = vdup_n_u8(0xFF);
        vst4_u8((uint8_t *)dst, px);
    }
#endif

    for (; count > 0; count--, dst++, src++) {
        const uint32_t inverse = 255 - LV_UDIV255(src->ch.alpha * opa);
        dst->ch.blue = LV_UDIV255(src->ch.blue * opa + dst->ch.blue * inverse);
        dst->ch.green = LV_UDIV255(src->ch.green * opa + dst->ch.green * inverse);
        dst->ch.red = LV_UDIV255(src->ch.red * opa + dst->ch.red * inverse);
        dst->ch.alpha = 0xFF;
    }
}

// Large areas are either the background picture or a panel that it shines through
static void blend(lv_draw_ctx_t *draw_ctx, const lv_draw_sw_blend_dsc_t *dsc) {
    const lv_disp_drv_t *drv = _lv_refr_get_disp_refreshing()->driver;
    const bool masked = dsc->mask_buf && dsc->mask_res != LV_DRAW_MASK_RES_FULL_COVER;
    const bool opaque = dsc->opa >= LV_OPA_MAX;
    if (masked || drv->set_px_cb || drv->screen_transp || dsc->blend_mode != LV_BLEND_MODE_NORMAL ||
        opaque != (dsc->src_buf != NULL)) {
        lv_draw_sw_blend_basic(draw_ctx, dsc);
        return;
    }

    lv_area_t area;
    if (!_lv_area_intersect(&area, dsc->blend_area, draw_ctx->clip_area)) {
        return;
    }
    const int width = lv_area_get_width(&area);
    const int dst_stride = lv_area_get_width(draw_ctx->buf_area);
    const int src_stride = lv_area_get_width(dsc->blend_area);
    lv_color_t *dst = (lv_color_t *)draw_ctx->buf + (area.y1 - draw_ctx->buf_area->y1) * dst_stride + area.x1 - draw_ctx->buf_area->x1;
    const lv_color_t *src = dsc->src_buf;
    if (src) {
        src += (area.y1 - dsc->blend_area->y1) * src_stride + area.x1 - dsc->blend_area->x1;
    }

    for (int y = area.y1; y <= area.y2; y++, dst += dst_stride) {
        if (src) {
            memcpy(dst, src, width * sizeof(lv_color_t));
            src += src_stride;
        } else {
            ui_draw_fill_row(dst, width, dsc->color, dsc->opa);
        }
    }
}

void ui_draw_init_ctx(lv_disp_drv_t *drv, lv_draw_ctx_t *draw_ctx) {
    lv_draw_sw_init_ctx(drv, draw_ctx);
    ((lv_draw_sw_ctx_t *)draw_ctx)->blend = blend;
}
