/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "ti_msp_dl_config.h"
#include "app_config.h"
#include "encoder.h"
#include "gray_sensor.h"
#include "motor.h"
#include "oled.h"
#include "speed_control.h"
#include <stdbool.h>
#include <stdint.h>

/* 由 5 ms 定时器中断累加，UART 超时和编码器测速都使用同一时间基准。 */
volatile uint32_t gSystemTickMs;
/* 中断只置标志，实际控制、除法和 I2C 操作放在主循环，缩短中断占用。 */
static volatile bool gControlReady;
static volatile bool gSpeedReady;
static volatile bool gOledReady;

static int16_t clampTargetRPM(int16_t value)
{
    if (value > SPEED_MAX_TARGET_RPM) value = SPEED_MAX_TARGET_RPM;
    if (value < SPEED_MIN_TARGET_RPM) value = SPEED_MIN_TARGET_RPM;
    return value;
}

static void runLineControl(const uint8_t states[12], bool online)
{
    /* lastError 是上一次位置误差，用于计算误差变化量（D 项）。 */
    static int16_t lastError;
    uint8_t activeCount;
    int16_t error;
    int16_t correction;
    int16_t leftTarget;
    int16_t rightTarget;
    if (!APP_ENABLE_MOTOR_OUTPUT || !online) {
        SpeedControl_Stop();
        lastError = 0;
        return;
    }
    error = GraySensor_CalculateError(states, &activeCount);
    if (activeCount == 0U || activeCount == 12U) {
        /* 丢线或全亮均视为无效，避免车辆盲跑。 */
        SpeedControl_Stop();
        lastError = 0;
        return;
    }
    /* PD 差速公式：修正量 = KP×当前误差 + KD×(当前误差-上次误差)。 */
    correction = (int16_t)(TRACK_KP * error + TRACK_KD * (error - lastError));
    lastError = error;
    /* 误差为正表示黑线偏右：提高左轮、降低右轮，使车头向右修正。 */
    leftTarget = clampTargetRPM((int16_t)(SPEED_BASE_TARGET_RPM + correction));
    rightTarget = clampTargetRPM((int16_t)(SPEED_BASE_TARGET_RPM - correction));
    SpeedControl_SetTargets(leftTarget, rightTarget);
}

int main(void)
{
    uint8_t gray[12] = {0};
    uint32_t frameAge = 0U;
    bool frameSeen;
    bool oledOnline;
    /* 必须先初始化 SysConfig 生成的时钟和外设，再启动各软件模块。 */
    SYSCFG_DL_init();

    Motor_Init();
    Encoder_Init();
    SpeedControl_Init();
    GraySensor_Init();
    oledOnline = OLED_Init();

    NVIC_ClearPendingIRQ(CONTROL_TIMER_INST_INT_IRQN);
    NVIC_EnableIRQ(CONTROL_TIMER_INST_INT_IRQN);
    DL_TimerG_startCounter(CONTROL_TIMER_INST);

    while (1) {
        /* 获取一致的 12 路快照；frameAge 用于通信超时停车。 */
        frameSeen = GraySensor_Get(gray, &frameAge);
        if (gControlReady) {
            gControlReady = false;
            runLineControl(gray, frameSeen && frameAge <= GRAY_FRAME_TIMEOUT_MS);
        }
        if (gSpeedReady) {
            gSpeedReady = false;
            if (Encoder_UpdateSpeed()) SpeedControl_Update();
        }
        if (gOledReady && oledOnline) {
            gOledReady = false;
            OLED_ShowTelemetry(gray, Motor_GetLeftPWM(), Motor_GetRightPWM(),
                SpeedControl_GetLeftTargetRPM(),
                SpeedControl_GetRightTargetRPM(),
                Encoder_GetLeftRPM(), Encoder_GetRightRPM(),
                frameSeen && frameAge <= GRAY_FRAME_TIMEOUT_MS);
        }
        __WFI();
    }
}

void CONTROL_TIMER_INST_IRQHandler(void)
{
    /* 该 ISR 每 5 ms 执行，只做计时和置标志，不进行 OLED/I2C 等慢操作。 */
    static uint16_t speedElapsed;
    static uint16_t oledElapsed;
    if (DL_TimerG_getPendingInterrupt(CONTROL_TIMER_INST) == DL_TIMERG_IIDX_ZERO) {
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
