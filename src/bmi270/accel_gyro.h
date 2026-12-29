#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

#include "bmi2_defs.h"

bool init_bmi270();

// False if the sensor does not work
bool enable_bmi270();

void disable_bmi270();

// False if there is no new data
bool get_bmi270(struct bmi2_sens_data* sensor_data);

float acc_to_mps2(int16_t acc);

float acc_to_g(int16_t val);

float gyr_to_dps(int16_t gyr);

#ifdef __cplusplus
}
#endif
