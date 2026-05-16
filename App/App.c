#include "App.h"
#include "AcqService.h"
#include "AppData.h"
#include "AppTask.h"
#include "CommService.h"
#include "FlashParam.h"
#include "FreeRTOS.h"
#include "OLED.h"
#include "ProtocolFrame.h"
#include "task.h"

void App_Init(void)
{
    /*
     * 这里是应用层统一初始化入口。
     *
     * 初始化顺序的思路是：
     * 1. 先初始化共享数据区
     * 2. 再初始化显示
     * 3. 再初始化协议层
     * 4. 再初始化参数存储
     * 5. 最后初始化采集和通信服务
     *
     * 原因是：后面的服务层可能会依赖前面的基础模块。
     */
    AppData_Init();
    OLED_Init();
    ProtocolFrame_Init();
    FlashParam_Init();
    AcqService_Init();
    CommService_Init();
}

void App_Start(void)
{
    /*
     * 所有 FreeRTOS 任务统一在这里创建。
     * 这样后面你看项目结构时，一眼就能知道
     * “这个系统到底有哪些任务”。
     */
    AppTask_CreateAll();
}

/*
 * FreeRTOS 栈溢出钩子函数。
 *
 * 当 RTOS 检测到某个任务的栈空间不够用时，
 * 会自动调用这里。
 *
 * 当前采用最简单、最适合调试的处理方式：
 * 1. 关闭中断
 * 2. 卡在死循环里
 *
 * 这样你连上调试器时，能更容易定位是哪个任务出了问题。
 */
void vApplicationStackOverflowHook(TaskHandle_t task, char *taskName)
{
    (void)task;
    (void)taskName;

    taskDISABLE_INTERRUPTS();

    for (;;)
    {
    }
}
