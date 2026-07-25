#ifndef GRAY_SENSOR_H
#define GRAY_SENSOR_H

#include <stdbool.h>
#include <stdint.h>

void GraySensor_Init(void);
bool GraySensor_Get(uint8_t states[12], uint32_t *ageMs);
int16_t GraySensor_CalculateError(const uint8_t states[12], uint8_t *activeCount);

#endif
