#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdint.h>

#include "core/settings.h"

#define IMS_SLIDER_COUNT 5
#define IMS_ITEM_COUNT   7 // sliders, Back and Reset All

typedef struct {
    int16_t range[2];
    int16_t value;
    uint8_t state; // 0=not selected, 1=selected, 2=slider bar selected
} ims_slider_t;

typedef struct {
    ims_slider_t items[IMS_ITEM_COUNT];
    uint8_t selection;
} ims_page_t;

extern bool g_bShowIMS;

void ims_init(void);
uint8_t ims_key(uint8_t key);
void ims_update();
void ims_save();

void change_oled_brightness(uint8_t key);

#ifdef __cplusplus
}
#endif
