#include "active_task.h"
#include "task1.h"
#include "task2.h"
#include "task3.h"
#include "task_select.h"

void ActiveTask_Start(void)
{
#if ACTIVE_TASK_ID == 1U
    Task1_Start();
#elif ACTIVE_TASK_ID == 2U
    Task2_Start();
#else
    Task3_Start();
#endif
}

void ActiveTask_Loop(const uint8_t grayStates[12], bool sensorOnline,
    uint32_t nowMs)
{
#if ACTIVE_TASK_ID == 1U
    Task1_Loop(grayStates, sensorOnline, nowMs);
#elif ACTIVE_TASK_ID == 2U
    Task2_Loop(grayStates, sensorOnline, nowMs);
#else
    Task3_Loop(grayStates, sensorOnline, nowMs);
#endif
}

uint32_t ActiveTask_GetStartupDelayMs(void)
{
#if ACTIVE_TASK_ID == 1U
    return Task1_GetStartupDelayMs();
#elif ACTIVE_TASK_ID == 2U
    return Task2_GetStartupDelayMs();
#else
    return Task3_GetStartupDelayMs();
#endif
}

uint8_t ActiveTask_GetId(void)
{
    return ACTIVE_TASK_ID;
}

uint32_t ActiveTask_GetElapsedMs(void)
{
#if ACTIVE_TASK_ID == 1U
    return Task1_GetElapsedMs();
#elif ACTIVE_TASK_ID == 2U
    return Task2_GetElapsedMs();
#else
    return Task3_GetElapsedMs();
#endif
}

bool ActiveTask_IsDistanceStopped(void)
{
#if ACTIVE_TASK_ID == 1U
    return Task1_IsDistanceStopped();
#elif ACTIVE_TASK_ID == 2U
    return Task2_IsDistanceStopped();
#else
    return Task3_IsDistanceStopped();
#endif
}
