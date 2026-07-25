#include "speed_control.h"
#include "app_config.h"
#include "encoder.h"
#include "motor.h"

typedef struct {
    int32_t integralAccumulator;
} SpeedPIState;

static SpeedPIState gLeftPI;
static SpeedPIState gRightPI;
static int16_t gLeftTargetRPM;
static int16_t gRightTargetRPM;

static int16_t clampTarget(int16_t target)
{
    if (target < 0) return 0;
    if (target > SPEED_MAX_TARGET_RPM) return SPEED_MAX_TARGET_RPM;
    return target;
}

static int16_t calculatePWM(int16_t targetRPM, int16_t measuredRPM,
    SpeedPIState *state)
{
    int32_t error;
    int32_t feedforward;
    int32_t proportional;
    int32_t candidateIntegralAccumulator;
    int32_t integralPercent;
    int32_t output;

    if (targetRPM <= 0) {
        state->integralAccumulator = 0;
        return 0;
    }

    error = (int32_t)targetRPM - measuredRPM;
    feedforward = ((int32_t)targetRPM * SPEED_FEEDFORWARD_PWM_PERCENT) /
        SPEED_BASE_TARGET_RPM;
    proportional = (error * SPEED_KP_NUMERATOR) / SPEED_KP_DENOMINATOR;
    candidateIntegralAccumulator = state->integralAccumulator +
        error * SPEED_KI_NUMERATOR;

    if (candidateIntegralAccumulator >
        SPEED_INTEGRAL_LIMIT_PERCENT * SPEED_KI_DENOMINATOR) {
        candidateIntegralAccumulator =
            SPEED_INTEGRAL_LIMIT_PERCENT * SPEED_KI_DENOMINATOR;
    }
    if (candidateIntegralAccumulator <
        -SPEED_INTEGRAL_LIMIT_PERCENT * SPEED_KI_DENOMINATOR) {
        candidateIntegralAccumulator =
            -SPEED_INTEGRAL_LIMIT_PERCENT * SPEED_KI_DENOMINATOR;
    }

    integralPercent = candidateIntegralAccumulator / SPEED_KI_DENOMINATOR;
    output = feedforward + proportional + integralPercent;

    /* 仅当积分不会继续把输出推向饱和方向时才接纳本次积分。 */
    if (!((output > MOTOR_MAX_PWM_PERCENT && error > 0) ||
          (output < MOTOR_MIN_RUN_PWM_PERCENT && error < 0))) {
        state->integralAccumulator = candidateIntegralAccumulator;
    }

    integralPercent = state->integralAccumulator / SPEED_KI_DENOMINATOR;
    output = feedforward + proportional + integralPercent;
    if (output > MOTOR_MAX_PWM_PERCENT) output = MOTOR_MAX_PWM_PERCENT;
    if (output < MOTOR_MIN_RUN_PWM_PERCENT)
        output = MOTOR_MIN_RUN_PWM_PERCENT;
    return (int16_t)output;
}

void SpeedControl_Init(void)
{
    gLeftPI.integralAccumulator = 0;
    gRightPI.integralAccumulator = 0;
    gLeftTargetRPM = 0;
    gRightTargetRPM = 0;
}

void SpeedControl_SetTargets(int16_t leftRPM, int16_t rightRPM)
{
    gLeftTargetRPM = clampTarget(leftRPM);
    gRightTargetRPM = clampTarget(rightRPM);
}

void SpeedControl_Update(void)
{
    int16_t leftPWM = calculatePWM(
        gLeftTargetRPM, Encoder_GetLeftRPM(), &gLeftPI);
    int16_t rightPWM = calculatePWM(
        gRightTargetRPM, Encoder_GetRightRPM(), &gRightPI);
    Motor_Set(leftPWM, rightPWM);
}

void SpeedControl_Stop(void)
{
    gLeftTargetRPM = 0;
    gRightTargetRPM = 0;
    gLeftPI.integralAccumulator = 0;
    gRightPI.integralAccumulator = 0;
    Motor_Stop();
}

int16_t SpeedControl_GetLeftTargetRPM(void) { return gLeftTargetRPM; }
int16_t SpeedControl_GetRightTargetRPM(void) { return gRightTargetRPM; }
