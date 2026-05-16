#include "AppTask.h"
#include "TaskAcquire.h"
#include "TaskComm.h"
#include "TaskMonitor.h"

void AppTask_CreateAll(void)
{
    /*
     * 把所有任务创建统一收口到这里。
     * 好处是：
     * 1. 结构清晰
     * 2. 以后加新任务时容易管理
     * 3. 看工程时一眼能知道系统有哪些任务
     */
    TaskAcquire_Create();
    TaskComm_Create();
    TaskMonitor_Create();
}
