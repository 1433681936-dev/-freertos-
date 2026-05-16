#include "TaskMonitor.h"
#include "AppConfig.h"
#include "AppData.h"
#include "FreeRTOS.h"
#include "MPU6050.h"
#include "OLED.h"
#include "task.h"

/*
 * ============================================================
 * 一、这个文件的职责
 * ============================================================
 *
 * TaskMonitor.c 不是“采集数据”的地方，
 * 而是“把当前系统状态展示出来”的地方。
 *
 * 当前它主要做两件事：
 * 1. 定时从 AppData 里拿最新数据
 * 2. 把这些数据排版后显示到 OLED 上
 *
 * 所以你可以把它理解为：
 * “系统的显示层 / 监控层”
 */

/*
 * ============================================================
 * 二、为什么温湿度要单独写一个显示函数
 * ============================================================
 *
 * 温度和湿度这一行有几个特殊点：
 * 1. 需要带 1 位小数
 * 2. 温度可能有负号
 * 3. 温度后面要加 C
 * 4. 湿度后面要加 %
 *
 * 为了不让主页面函数太长、太乱，
 * 把这一行单独拆成一个函数更容易看懂。
 */
static void TaskMonitor_ShowTempHumiLine(int32_t dhtTemp10, int32_t dhtHumi10)
{
    /*
     * 这里的 dhtTemp10 / dhtHumi10 不是原始值，
     * 而是“放大 10 倍后的整数”。
     *
     * 例如：
     * 22.6°C  -> 226
     * 72.5%RH -> 725
     *
     * 这样做的好处是：
     * 1. 显示时不需要直接处理浮点格式化
     * 2. 用整数就能自己拆出“整数部分”和“小数部分”
     */

    OLED_ShowStringSmall(6, 1, "T:");

    /*
     * 温度可能出现负数，所以先单独处理符号位。
     * 如果是负数：
     * 1. 先显示 '-'
     * 2. 再把它转成正数，方便后面拆分整数和小数
     *
     * 如果是正数：
     * 直接显示数值，不显示 '+'
     * 这样页面看起来更简洁。
     */
    if (dhtTemp10 < 0)
    {
        OLED_ShowCharSmall(6, 3, '-');
        dhtTemp10 = -dhtTemp10;

        /*
         * 以 226 为例：
         * dhtTemp10 / 10 = 22
         * dhtTemp10 % 10 = 6
         *
         * 所以最终显示就是 22.6
         */
        OLED_ShowNumSmall(6, 4, (uint32_t)(dhtTemp10 / 10), 2);
        OLED_ShowCharSmall(6, 6, '.');
        OLED_ShowNumSmall(6, 7, (uint32_t)(dhtTemp10 % 10), 1);
        OLED_ShowCharSmall(6, 8, 'C');
    }
    else
    {
        /*
         * 正温度不显示正号，
         * 所以数值整体往前挪一格，版面更紧凑。
         */
        OLED_ShowNumSmall(6, 3, (uint32_t)(dhtTemp10 / 10), 2);
        OLED_ShowCharSmall(6, 5, '.');
        OLED_ShowNumSmall(6, 6, (uint32_t)(dhtTemp10 % 10), 1);
        OLED_ShowCharSmall(6, 7, 'C');
    }

    /*
     * 湿度一般不会出现负数，
     * 所以这里比温度简单，直接拆整数位和小数位即可。
     */
    OLED_ShowStringSmall(6, 10, "H:");
    OLED_ShowNumSmall(6, 12, (uint32_t)(dhtHumi10 / 10), 2);
    OLED_ShowCharSmall(6, 14, '.');
    OLED_ShowNumSmall(6, 15, (uint32_t)(dhtHumi10 % 10), 1);
    OLED_ShowCharSmall(6, 16, '%');
}

/*
 * ============================================================
 * 三、主页面显示函数
 * ============================================================
 *
 * 这是“正常有数据时”的 OLED 页面。
 * 当前为了简洁，只保留最常用的信息：
 * 1. MPU6050 ID
 * 2. 读取状态
 * 3. 加速度三轴
 * 4. 单位说明
 * 5. 温湿度
 *
 * 把 GX/GY/GZ 暂时隐藏，是为了让页面不那么拥挤。
 */
static void TaskMonitor_ShowCompactPage(AppDataModel_t *appData, uint8_t mpuId, uint8_t readOk)
{
    int32_t accelXmg;
    int32_t accelYmg;
    int32_t accelZmg;
    int32_t dhtTemp10;
    int32_t dhtHumi10;

    /*
     * MPU6050_ReadData() 返回的加速度单位是 g。
     * 这里乘 1000，是为了转换成 mg（毫 g）方便显示。
     *
     * 例如：
     * 0.935 g -> 935 mg
     */
    accelXmg = (int32_t)(appData->samples[APP_CHANNEL_MPU6050_ACCEL_X].value * 1000.0f);
    accelYmg = (int32_t)(appData->samples[APP_CHANNEL_MPU6050_ACCEL_Y].value * 1000.0f);
    accelZmg = (int32_t)(appData->samples[APP_CHANNEL_MPU6050_ACCEL_Z].value * 1000.0f);

    /*
     * DHT11 也是同样思路：
     * 先乘 10，显示时再手动补小数点。
     */
    dhtTemp10 = (int32_t)(appData->samples[APP_CHANNEL_DHT11_TEMP].value * 10.0f);
    dhtHumi10 = (int32_t)(appData->samples[APP_CHANNEL_DHT11_HUMI].value * 10.0f);

    /*
     * 第 1 行：状态信息
     * 左边放 MPU 的 ID，右边放读取状态。
     *
     * ID 正常一般应该是 68
     * RD:OK 表示当前这轮采样数据完整
     * RD:ER 表示当前数据还没准备好或读取失败
     */
    OLED_ShowStringSmall(1, 1, "MPU ID:");
    OLED_ShowHexNumSmall(1, 8, mpuId, 2);
    OLED_ShowStringSmall(1, 12, "RD:");
    OLED_ShowStringSmall(1, 15, (readOk != 0U) ? "OK" : "ER");

    /*
     * 第 2~4 行：三轴加速度
     * 这里直接显示 mg，比显示浮点数更紧凑。
     */
    OLED_ShowStringSmall(2, 1, "AX:");
    OLED_ShowSignedNumSmall(2, 4, accelXmg, 4);

    OLED_ShowStringSmall(3, 1, "AY:");
    OLED_ShowSignedNumSmall(3, 4, accelYmg, 4);

    OLED_ShowStringSmall(4, 1, "AZ:");
    OLED_ShowSignedNumSmall(4, 4, accelZmg, 4);

    /*
     * 第 5 行：说明当前三轴数值的单位是什么。
     * 这样后面你看 935 这种数值时，就知道它表示 935mg。
     */
    OLED_ShowStringSmall(5, 1, "UNIT:mg");

    /* 第 6 行：温湿度 */
    TaskMonitor_ShowTempHumiLine(dhtTemp10, dhtHumi10);
}

/*
 * ============================================================
 * 四、异常页面
 * ============================================================
 *
 * 当当前数据不完整时，先别硬显示旧值，
 * 而是直接提示“没有数据”，这样更利于调试。
 */
static void TaskMonitor_ShowNoData(uint8_t mpuId)
{
    OLED_ShowStringSmall(1, 1, "MPU6050");
    OLED_ShowStringSmall(2, 1, "NO DATA");
    OLED_ShowStringSmall(3, 1, "ID:");
    OLED_ShowHexNumSmall(3, 4, mpuId, 2);
    OLED_ShowStringSmall(4, 1, "CHECK I2C");
    OLED_ShowStringSmall(5, 1, "PB10 PB11");
}

/*
 * ============================================================
 * 五、监控任务入口
 * ============================================================
 *
 * 这是一个典型的 FreeRTOS 周期任务：
 * 1. 先拿最新数据
 * 2. 清屏
 * 3. 重新绘制
 * 4. 等待到下一个周期
 */
static void TaskMonitor_Entry(void *argument)
{
    TickType_t lastWakeTime = xTaskGetTickCount();
    AppDataModel_t *appData;
    uint8_t mpuId;
    uint8_t readOk;

    (void)argument;

    for (;;)
    {
        /*
         * AppData 是整个系统共享的数据快照，
         * 采集任务会往里面写，显示任务从里面读。
         */
        appData = AppData_GetModel();

        /*
         * 每一轮都顺便再读一次 ID。
         * 这样如果 MPU6050 中途掉线，屏幕上也能很快看出来。
         */
        mpuId = MPU6050_GetID();

        /*
         * 这里用 sampleCount 判断“当前这一轮数据是不是完整”。
         * 当采样通道都写满时，sampleCount 会达到 APP_SENSOR_CHANNEL_MAX。
         */
        readOk = (uint8_t)(appData->sampleCount >= APP_SENSOR_CHANNEL_MAX);

        OLED_Clear();

        if (readOk != 0U)
        {
            TaskMonitor_ShowCompactPage(appData, mpuId, readOk);
        }
        else
        {
            TaskMonitor_ShowNoData(mpuId);
        }

        /*
         * 用 vTaskDelayUntil() 维持固定刷新周期，
         * 比“简单 delay 一段时间”更适合做周期任务。
         */
        vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(APP_TASK_PERIOD_MONITOR_MS));
    }
}

void TaskMonitor_Create(void)
{
    BaseType_t result;

    /*
     * 创建监控任务。
     * 这个任务主要做显示和状态观察，所以优先级不需要太高。
     */
    result = xTaskCreate(TaskMonitor_Entry,
                         "MON",
                         APP_TASK_STACK_MONITOR_WORDS,
                         NULL,
                         APP_TASK_PRIORITY_MONITOR,
                         NULL);

    configASSERT(result == pdPASS);
}
