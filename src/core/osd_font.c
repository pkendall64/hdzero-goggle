#include "osd_font.h"

#include <math.h>
#include <stdbool.h>
#include <string.h>

#include "core/osd.h"

#define VIDEO_LEVEL 0x7f // the glyphs are white on this gray, with a black outline
#define INK_LEVEL   64   // coverage from which a pixel counts as part of the letter

// The first 36 have to be in the font, for others the fallback font is used
static const char letters[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.:/-";
#define LETTERS          (sizeof(letters) - 1)
#define LETTERS_REQUIRED 36
#define DIGITS           10

typedef struct {
    int x1, y1, x2, y2; // x2 and y2 are exclusive
} ink_t;

typedef struct {
    uint8_t adv_w, box_w, box_h;
    int8_t ofs_x, ofs_y;
    uint8_t bitmap[OSD_WIDTH_FHD * OSD_HEIGHT_FHD];
} glyph_t;

typedef struct {
    lv_font_t font;
    uint8_t space_w;
    glyph_t glyphs[LETTERS];
} glyph_font_t;

static glyph_font_t fonts[2];

static int brightness(uint32_t color) {
    const int r = color & 0xff, g = (color >> 8) & 0xff, b = (color >> 16) & 0xff;
    const int max = LV_MAX3(r, g, b);
    return max > VIDEO_LEVEL ? max - VIDEO_LEVEL : 0;
}

static const glyph_t *find_glyph(const lv_font_t *font, uint32_t letter) {
    const glyph_font_t *f = font->dsc;
    const char *p = letter && letter < 0x80 ? strchr(letters, letter) : NULL;
    return p && f->glyphs[p - letters].adv_w ? &f->glyphs[p - letters] : NULL;
}

static bool get_glyph_dsc(const lv_font_t *font, lv_font_glyph_dsc_t *dsc, uint32_t letter, uint32_t next) {
    memset(dsc, 0, sizeof(*dsc));
    if (letter == ' ') {
        dsc->adv_w = ((const glyph_font_t *)font->dsc)->space_w;
        return true;
    }

    const glyph_t *glyph = find_glyph(font, letter);
    if (!glyph)
        return false;

    dsc->adv_w = glyph->adv_w;
    dsc->box_w = glyph->box_w;
    dsc->box_h = glyph->box_h;
    dsc->ofs_x = glyph->ofs_x;
    dsc->ofs_y = glyph->ofs_y;
    dsc->bpp = 8;
    return true;
}

static const uint8_t *get_glyph_bitmap(const lv_font_t *font, uint32_t letter) {
    const glyph_t *glyph = find_glyph(font, letter);
    return glyph ? glyph->bitmap : NULL;
}

static bool find_ink(const uint32_t *cell, int w, int h, int peak, ink_t *ink) {
    *ink = (ink_t){w, h, 0, 0};
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (brightness(cell[y * w + x]) * 255 / peak < INK_LEVEL)
                continue;
            ink->x1 = LV_MIN(ink->x1, x);
            ink->y1 = LV_MIN(ink->y1, y);
            ink->x2 = LV_MAX(ink->x2, x + 1);
            ink->y2 = LV_MAX(ink->y2, y + 1);
        }
    }
    return ink->x2 > 0;
}

// Average coverage of a part of the cell, 0 to 255
static uint8_t coverage(const uint32_t *cell, int w, int h, int peak, float x1, float y1, float x2, float y2) {
    float sum = 0;
    for (int y = LV_MAX((int)y1, 0); y < h && y < y2; y++) {
        const float part_y = LV_MIN(y2, y + 1) - LV_MAX(y1, y);
        for (int x = LV_MAX((int)x1, 0); x < w && x < x2; x++)
            sum += brightness(cell[y * w + x]) * part_y * (LV_MIN(x2, x + 1) - LV_MAX(x1, x));
    }
    // more contrast than the plain average, small text gets blurry otherwise
    const float average = sum / peak / ((x2 - x1) * (y2 - y1));
    const int opa = LV_CLAMP(0, (average - 0.5f) * 1.5f + 0.5f, 1) * 255 + 0.5f;
    // white on the black outline would get the color that shows the video
    return LV_ABS(opa - VIDEO_LEVEL) < 4 ? VIDEO_LEVEL - 4 : opa;
}

const lv_font_t *osd_font_from_glyphs(uint8_t slot, const uint32_t *glyphs, int cell_w, int cell_h, const lv_font_t *like) {
    glyph_font_t *f = &fonts[slot];
    const int cell_size = cell_w * cell_h;
    lv_font_glyph_dsc_t like_h, like_0;
    ink_t ink[LETTERS];
    bool found[LETTERS];
    int peak = 0, digit_w = 0;

    if (!lv_font_get_glyph_dsc(like, &like_h, 'H', 0) || !lv_font_get_glyph_dsc(like, &like_0, '0', 0))
        return NULL;

    for (int i = 0; i < LETTERS_REQUIRED; i++) {
        for (int p = 0; p < cell_size; p++)
            peak = LV_MAX(peak, brightness(glyphs[letters[i] * cell_size + p]));
    }
    if (!peak)
        return NULL;

    for (int i = 0; i < LETTERS; i++) {
        found[i] = find_ink(&glyphs[letters[i] * cell_size], cell_w, cell_h, peak, &ink[i]);
        if (!found[i] && i < LETTERS_REQUIRED)
            return NULL;
        if (i < DIGITS)
            digit_w = LV_MAX(digit_w, ink[i].x2 - ink[i].x1);
    }

    // The H stands on the base line and gets the height of the other font
    const ink_t *cap = &ink[strchr(letters, 'H') - letters];
    const int gap = (like_h.box_h + 4) / 7;
    const float scale_y = LV_MIN((float)like_h.box_h / (cap->y2 - cap->y1), 1.0f);
    const float scale_x = LV_MIN(scale_y, (float)(like_0.adv_w - gap) / digit_w);

    for (int i = 0; i < LETTERS; i++) {
        glyph_t *glyph = &f->glyphs[i];
        const uint32_t *cell = &glyphs[letters[i] * cell_size];
        const ink_t *k = &ink[i];

        glyph->adv_w = 0;
        if (!found[i])
            continue;

        // rows relative to the base line, so that all letters are sampled alike
        const int top = lroundf((k->y1 - cap->y2) * scale_y - 0.49f);
        const int bottom = lroundf((k->y2 - cap->y2) * scale_y + 0.49f);

        glyph->box_w = LV_CLAMP(1, (int)((k->x2 - k->x1) * scale_x + 0.5f), cell_w);
        glyph->box_h = LV_CLAMP(1, bottom - top, cell_h);
        glyph->ofs_y = -(top + glyph->box_h);
        glyph->ofs_x = gap / 2;
        glyph->adv_w = glyph->box_w + gap;

        const float step_x = (float)(k->x2 - k->x1) / glyph->box_w;
        for (int y = 0; y < glyph->box_h; y++) {
            const float y1 = cap->y2 + (top + y) / scale_y;
            for (int x = 0; x < glyph->box_w; x++) {
                const float x1 = k->x1 + x * step_x;
                glyph->bitmap[y * glyph->box_w + x] = coverage(cell, cell_w, cell_h, peak, x1, y1, x1 + step_x, y1 + 1 / scale_y);
            }
        }
    }

    f->space_w = digit_w * scale_x / 2 + gap;
    f->font = (lv_font_t){
        .get_glyph_dsc = get_glyph_dsc,
        .get_glyph_bitmap = get_glyph_bitmap,
        .line_height = like->line_height,
        .base_line = like->base_line,
        .subpx = LV_FONT_SUBPX_NONE,
        .dsc = f,
        .fallback = like,
    };
    return &f->font;
}
