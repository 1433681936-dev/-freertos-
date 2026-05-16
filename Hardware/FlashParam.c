#include "FlashParam.h"
#include "stm32f10x.h"

void FlashParam_Init(void)
{
    /*
     * 这里预留给“参数区检查”。
     *
     * 以后如果你想做：
     * 1. 上电先检查 Flash 里参数是否存在
     * 2. 参数版本号检查
     * 3. 参数损坏后的回退
     *
     * 都适合从这里开始扩展。
     */
}

void FlashParam_LoadDefault(FlashParam_Data_t *data)
{
    if (data == 0)
    {
        return;
    }

    /*
     * 默认参数的意义是：
     * 当 Flash 里还没有有效参数，或者参数损坏时，
     * 系统至少还能回到一个“可运行”的初始配置。
     */
    data->acquirePeriodMs = 100U;
    data->commPeriodMs = 50U;
    data->temperatureAlarmThreshold = 35.0f;
    data->humidityAlarmThreshold = 80.0f;
}

uint8_t FlashParam_Load(FlashParam_Data_t *data)
{
    (void)data;

    /*
     * 后面这里通常要做：
     * 1. 从内部 Flash 固定地址读取一块参数区
     * 2. 检查校验是否正确
     * 3. 检查各字段值是否在合理范围内
     * 4. 如果不合法，就回退到默认参数
     */
    return 0U;
}

uint8_t FlashParam_Save(const FlashParam_Data_t *data)
{
    (void)data;

    /*
     * 后面这里通常要做：
     * 1. 解锁 Flash
     * 2. 擦除参数页
     * 3. 按字/半字写入参数
     * 4. 重新上锁 Flash
     *
     * 注意：
     * 内部 Flash 不能像 RAM 一样随便改，
     * 写之前通常要先擦除。
     */
    return 0U;
}
