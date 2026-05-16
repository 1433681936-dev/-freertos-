#include "TaskAcquire.h"
#include "AcqService.h"
#include "AppConfig.h"
#include "FreeRTOS.h"
#include "task.h"

/*
 * 任务入口函数：
 * FreeRTOS 的每个任务本质上都是一个“不会返回的死循环函数”。
 * 创建任务时，RTOS 会从这里开始执行。
 */
static void TaskAcquire_Entry(void *argument)
{
    /* lastWakeTime 用于配合 vTaskDelayUntil() 实现严格周期任务。 */
    TickType_t lastWakeTime = xTaskGetTickCount();

    (void)argument;

    for (;;)
    {
        /* 每个周期执行一次采集服务。 */
        AcqService_RunOnce();

        /*
         * vTaskDelayUntil() 比 vTaskDelay() 更适合固定周期任务。
         * 它会尽量保持“100ms 一次”的节奏，而不是“本次执行完再等 100ms”。
         */
        vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(APP_TASK_PERIOD_ACQUIRE_MS));
    }
}

void TaskAcquire_Create(void)
{
    BaseType_t result;

    /*
     * 创建采集任务。
     * 参数依次是：
     * 1. 任务入口函数
     * 2. 任务名，调试时会看到
     * 3. 栈大小
     * 4. 传给任务的参数，这里暂时不用
     * 5. 任务优先级
     * 6. 任务句柄，这里暂时不保存
     */
    result = xTaskCreate(TaskAcquire_Entry,
                         "ACQ",
                         APP_TASK_STACK_ACQUIRE_WORDS,
                         NULL,
                         APP_TASK_PRIORITY_ACQUIRE,
                         NULL);

    /* 如果任务创建失败，说明堆或配置有问题，直接触发断言更容易定位。 */
    configASSERT(result == pdPASS);
}
