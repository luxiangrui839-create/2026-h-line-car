#include "gray_sensor.h"
#include "app_config.h"
#include "ti_msp_dl_config.h"

static volatile uint8_t gStates[12];
static volatile uint8_t gSequence;
static volatile uint32_t gLastFrameTick;
static volatile bool gFrameValid;
extern volatile uint32_t gSystemTickMs;

/* UART 帧解析状态机：等待 # -> 收 12 个 0/1 -> 等待 !。 */
static uint8_t gRxBuffer[12];
static uint8_t gRxIndex;
static bool gReceiving;

static void parseByte(uint8_t data)
{
    uint8_t i;
    if (!gReceiving) {
        if (data == '#') {
            gReceiving = true;
            gRxIndex = 0U;
        }
        return;
    }
    if (data == '!') {
        if (gRxIndex == 12U) {
            for (i = 0U; i < 12U; i++) gStates[i] = gRxBuffer[i];
            gLastFrameTick = gSystemTickMs;
            gFrameValid = true;
            gSequence++;
        }
        gReceiving = false;
        return;
    }
    if ((data == '0' || data == '1') && gRxIndex < 12U) {
        gRxBuffer[gRxIndex++] = (uint8_t)(data - '0');
    } else {
        gReceiving = false;
    }
}

void GraySensor_Init(void)
{
    gRxIndex = 0U;
    gReceiving = false;
    NVIC_ClearPendingIRQ(GRAY_UART_INST_INT_IRQN);
    NVIC_EnableIRQ(GRAY_UART_INST_INT_IRQN);
}

void GRAY_UART_INST_IRQHandler(void)
{
    switch (DL_UART_Main_getPendingInterrupt(GRAY_UART_INST)) {
        case DL_UART_MAIN_IIDX_RX:
            parseByte(DL_UART_Main_receiveData(GRAY_UART_INST));
            break;
        default:
            break;
    }
}

bool GraySensor_Get(uint8_t states[12], uint32_t *ageMs)
{
    uint8_t before;
    uint8_t after;
    uint8_t i;
    /* 无锁快照：若复制期间 UART ISR 完成了新帧，序号变化后重新复制。 */
    do {
        before = gSequence;
        for (i = 0U; i < 12U; i++) states[i] = gStates[i];
        after = gSequence;
    } while (before != after);
    *ageMs = gSystemTickMs - gLastFrameTick;
    return gFrameValid;
}

int16_t GraySensor_CalculateError(const uint8_t states[12], uint8_t *activeCount)
{
    /* 从左到右等间距权重；中心位接近 0，边缘位绝对值最大。 */
    static const int8_t weights[12] = {-11,-9,-7,-5,-3,-1,1,3,5,7,9,11};
    int16_t sum = 0;
    uint8_t count = 0U;
    uint8_t i;
    for (i = 0U; i < 12U; i++) {
        uint8_t source = GRAY_REVERSE_ORDER ? (uint8_t)(11U - i) : i;
        if (states[source] == GRAY_ACTIVE_LEVEL) {
            sum += weights[i];
            count++;
        }
    }
    *activeCount = count;
    return count ? (int16_t)(sum / count) : 0;
}
