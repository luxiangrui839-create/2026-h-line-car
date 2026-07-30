/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * * Redistributions of source code must retain the above copyright
 *   notice, this list of conditions and the following disclaimer.
 *
 * * Redistributions in binary form must reproduce the above copyright
 *   notice, this list of conditions and the following disclaimer in the
 *   documentation and/or other materials provided with the distribution.
 *
 * * Neither the name of Texas Instruments Incorporated nor the names of
 *   its contributors may be used to endorse or promote products derived
 *   from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES.
 */

#include "ti_msp_dl_config.h"
#include "active_task.h"
#include "app_config.h"
#include "encoder.h"
#include "gray_sensor.h"
#include "motor.h"
#include "oled.h"
#include "speed_control.h"
#include <stdbool.h>
#include <stdint.h>

/* 由 5 ms 定时器中断累加，通信超时和编码器测速使用同一时间基准。 */
volatile uint32_t gSystemTickMs;
static volatile bool gControlReady;
static volatile bool gSpeedReady;
static volatile bool gOledReady;

int main(void)
{
    uint8_t gray[12] = {0};
    uint32_t frameAge = 0U;
    uint32_t startupElapsedMs;
    bool frameSeen;
    bool oledOnline;
    bool startupComplete;

    SYSCFG_DL_init();

    /* 蜂鸣器由 PB17 高电平导通，始终拉低保持静音。 */
    DL_GPIO_clearPins(PB17_DEFAULT_LOW_PORT,
        PB17_DEFAULT_LOW_OUTPUT_LOW_PIN);

    Motor_Init();
    Encoder_Init();
    SpeedControl_Init();
    ActiveTask_Start();
    GraySensor_Init();
    oledOnline = OLED_Init();

    NVIC_ClearPendingIRQ(CONTROL_TIMER_INST_INT_IRQN);
    NVIC_EnableIRQ(CONTROL_TIMER_INST_INT_IRQN);
    DL_TimerG_startCounter(CONTROL_TIMER_INST);

    while (1) {
        frameSeen = GraySensor_Get(gray, &frameAge);
        startupElapsedMs = gSystemTickMs;
        startupComplete =
            startupElapsedMs >= ActiveTask_GetStartupDelayMs();

        if (gControlReady) {
            gControlReady = false;
            if (startupComplete) {
                ActiveTask_Loop(gray,
                    frameSeen && frameAge <= GRAY_FRAME_TIMEOUT_MS,
                    startupElapsedMs);
            } else {
                SpeedControl_Stop();
            }
        }

        if (gSpeedReady) {
            gSpeedReady = false;
            if (!startupComplete) {
                SpeedControl_Stop();
            } else if (Encoder_UpdateSpeed()) {
                SpeedControl_Update();
            }
        }

        if (gOledReady) {
            gOledReady = false;
            if (oledOnline) {
                OLED_ShowTelemetry(Encoder_GetDistanceMm(),
                    Motor_GetLeftPWM(), Motor_GetRightPWM(),
                    Encoder_GetLeftRPM(), Encoder_GetRightRPM(),
                    frameSeen && frameAge <= GRAY_FRAME_TIMEOUT_MS,
                    startupComplete,
                    startupComplete ? ActiveTask_GetElapsedMs() :
                        startupElapsedMs,
                    ActiveTask_IsDistanceStopped(), ActiveTask_GetId());
            }
        }

        __WFI();
    }
}

void CONTROL_TIMER_INST_IRQHandler(void)
{
    static uint16_t speedElapsed;
    static uint16_t oledElapsed;

    if (DL_TimerG_getPendingInterrupt(CONTROL_TIMER_INST) ==
        DL_TIMERG_IIDX_ZERO) {
        gSystemTickMs += CONTROL_PERIOD_MS;
        gControlReady = true;
        speedElapsed += CONTROL_PERIOD_MS;
        oledElapsed += CONTROL_PERIOD_MS;

        if (speedElapsed >= ENCODER_SPEED_PERIOD_MS) {
            speedElapsed = 0U;
            gSpeedReady = true;
        }
        if (oledElapsed >= OLED_REFRESH_MS) {
            oledElapsed = 0U;
            gOledReady = true;
        }
    }
}
