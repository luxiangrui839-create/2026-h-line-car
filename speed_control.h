#ifndef SPEED_CONTROL_H
#define SPEED_CONTROL_H

#include <stdint.h>

void SpeedControl_Init(void);
void SpeedControl_SetTargets(int16_t leftRPM, int16_t rightRPM);
void SpeedControl_Update(void);
void SpeedControl_Stop(void);
int16_t SpeedControl_GetLeftTargetRPM(void);
int16_t SpeedControl_GetRightTargetRPM(void);

#endif
