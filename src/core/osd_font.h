#pragma once

#include <stdint.h>

#include <lvgl/lvgl.h>

// Makes a text font from the glyphs of a flight controller font, so the text of the goggle
// matches it. The letters get the height of those in like and are at most as wide, so the
// text fits in the same places. glyphs holds the 256 or more cells of cell_w x cell_h pixels.
// Returns NULL if the glyphs have no usable letters and digits.
// The font of a slot (0 or 1) stays valid until the slot is used again.
const lv_font_t *osd_font_from_glyphs(uint8_t slot, const uint32_t *glyphs, int cell_w, int cell_h, const lv_font_t *like);
