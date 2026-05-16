#include "stm32f10x.h"
#include "misc.h"

#include "FreeRTOS.h"
#include "task.h"

#include "App.h"

int main(void)
{
    /*
     * FreeRTOS 跑在 Cortex-M3 上时，
     * 中断优先级分组必须先配置好。
     *
     * Group 4 是 STM32 + FreeRTOS 项目里很常见的一种配置，
     * 后面 RTOS 内核会基于这套优先级规则来管理中断和任务切换。
     */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    /*
     * App_Init():
     * 负责完成“所有应用模块初始化”。
     *
     * 这里通常只做：
     * 1. 显示初始化
     * 2. 共享数据初始化
     * 3. 传感器初始化
     * 4. 通信初始化
     *
     * 不在这里写死循环。
     */
    App_Init();

    /*
     * App_Start():
     * 负责创建系统里的各个 FreeRTOS 任务。
     *
     * 注意：
     * 到这里任务只是“被创建出来”，
     * 还没有真正开始运行。
     */
    App_Start();

    /*
     * 真正启动 FreeRTOS 调度器。
     * 从这一句开始，CPU 控制权会逐步转交给任务调度器。
     *
     * 正常情况下，程序不会再往下执行。
     */
    vTaskStartScheduler();

    while (1)
    {
        /*
         * 如果代码跑到这里，通常说明调度器没有成功启动。
         * 最常见原因是：
         * 1. 堆不够
         * 2. 任务栈太小
         * 3. FreeRTOS 配置有误
         */
    }
}
