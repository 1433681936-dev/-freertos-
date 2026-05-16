#include "TaskComm.h"
#include "AppConfig.h"
#include "CommService.h"
#include "FreeRTOS.h"
#include "task.h"

/* 通信任务：负责周期处理发送和接收。 */
static void TaskComm_Entry(void *argument)
{
    TickType_t lastWakeTime = xTaskGetTickCount();

    (void)argument;

    for (;;)
    {
        /* 每个周期进入一次通信服务。 */
        CommService_RunOnce();
        vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(APP_TASK_PERIOD_COMM_MS));
    }
}

void TaskComm_Create(void)
{
    BaseType_t result;

    /* 通信任务通常比监控任务更重要，但略低于采集任务。 */
    result = xTaskCreate(TaskComm_Entry,
                         "COMM",
                         APP_TASK_STACK_COMM_WORDS,
                         NULL,
                         APP_TASK_PRIORITY_COMM,
                         NULL);

    configASSERT(result == pdPASS);
}
