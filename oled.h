#ifndef OLED_H
#define OLED_H

#include <stdbool.h>
#include <stdint.h>

bool OLED_Init(void);
void OLED_ShowTelemetry(const uint8_t gray[12], int16_t leftPWM,
    int16_t rightPWM, int16_t leftTargetRPM, int16_t rightTargetRPM,
    int16_t leftRPM, int16_t rightRPM, bool online);

#endif
