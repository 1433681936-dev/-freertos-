#include "CommService.h"
#include "AppData.h"

void CommService_Init(void)
{
    /*
     * 这里是通信服务初始化入口。
     *
     * 后面如果你要接：
     * 1. USART1 串口
     * 2. RS485
     * 3. DMA 接收
     * 4. 协议收发缓存
     *
     * 都适合放在这里统一初始化。
     */
    /* TODO: initialize communication interface */
}

void CommService_RunOnce(void)
{
    AppDataModel_t *appData;

    /*
     * 通信层通常不是自己产生数据，
     * 而是从共享数据区里读取最新采样结果，
     * 再决定怎么发送出去。
     */
    appData = AppData_GetModel();
    (void)appData;

    /*
     * 后面这里通常会拆成两部分：
     *
     * 1. 发送流程
     *    把当前采样值打包成协议帧，通过串口发出去
     *
     * 2. 接收流程
     *    接收上位机下发命令，再去修改本地参数或状态
     */
    /* TODO: package app data and process RX/TX */
}
