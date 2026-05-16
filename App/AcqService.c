#include "AcqService.h"
#include "AppData.h"
#include "DHT11.h"
#include "MPU6050.h"

/*
 * DHT11 更新速度比较慢，
 * 不适合像 MPU6050 一样高频读取。
 *
 * 当前策略是：
 * 采集任务每 100ms 运行一次，
 * 但 DHT11 大约每 10 次才真正读取一次，
 * 也就是约 1 秒读一次。
 */
static uint8_t gDht11Divider = 0U;

/*
 * 为了避免某次 DHT11 读取失败后，屏幕上瞬间没有温湿度，
 * 这里保留“最近一次成功读取的数据”。
 */
static DHT11_Data_t gLastDht11Data;
static uint8_t gLastDht11Valid = 0U;

/*
 * 把一条采样结果写入共享数据。
 * 这样主流程里就不用反复写相同的两行赋值代码。
 */
static void AcqService_SaveSample(AppDataModel_t *appData,
                                  uint8_t index,
                                  float value,
                                  uint32_t timestampMs)
{
    appData->samples[index].value = value;
    appData->samples[index].timestampMs = timestampMs;
}

void AcqService_Init(void)
{
    /*
     * 采集服务初始化顺序：
     * 1. DHT11
     * 2. MPU6050
     *
     * 后面如果加 ADC、光照、气体等传感器，
     * 也建议继续统一放在这里初始化。
     */
    DHT11_Init();
    MPU6050_Init();
}

void AcqService_RunOnce(void)
{
    AppDataModel_t *appData;
    DHT11_Data_t dht11Data;
    MPU6050_Data_t mpu6050Data;
    uint32_t timestampMs;

    appData = AppData_GetModel();

    /*
     * 当前先用 0 作为占位时间戳。
     * 如果后面你想做得更完整，
     * 可以换成：
     * timestampMs = xTaskGetTickCount() * portTICK_PERIOD_MS;
     */
    timestampMs = 0U;

    /*
     * 每一轮采集开始前，先把有效样本数清零。
     * 后面谁读成功了，再逐步把 sampleCount 补上去。
     */
    appData->sampleCount = 0U;

    /*
     * -------------------------
     * 先读 DHT11
     * -------------------------
     *
     * 规划：
     * samples[0] -> 温度
     * samples[1] -> 湿度
     */
    if (gDht11Divider == 0U)
    {
        /*
         * 只有分频计数到位时，才真正访问 DHT11。
         * 这样可以降低读取频率，避免时序问题。
         */
        if (DHT11_ReadData(&dht11Data) != 0U)
        {
            gLastDht11Data = dht11Data;
            gLastDht11Valid = 1U;
        }
    }

    gDht11Divider++;
    if (gDht11Divider >= 10U)
    {
        gDht11Divider = 0U;
    }

    /*
     * 如果 DHT11 曾经成功读过，
     * 就把最近一次有效值写进共享数据。
     *
     * 这样即使这一次 DHT11 暂时没读到，
     * 屏幕上仍然还能看到上一轮正常值。
     */
    if (gLastDht11Valid != 0U)
    {
        AcqService_SaveSample(appData, APP_CHANNEL_DHT11_TEMP, gLastDht11Data.temperatureC, timestampMs);
        AcqService_SaveSample(appData, APP_CHANNEL_DHT11_HUMI, gLastDht11Data.humidityRH, timestampMs);
        appData->sampleCount = 2U;
    }

    /*
     * -------------------------
     * 再读 MPU6050
     * -------------------------
     *
     * 规划：
     * samples[2] ~ samples[4] -> 加速度 XYZ
     * samples[5] ~ samples[7] -> 角速度 XYZ
     */
    if (MPU6050_ReadData(&mpu6050Data) != 0U)
    {
        AcqService_SaveSample(appData, APP_CHANNEL_MPU6050_ACCEL_X, mpu6050Data.accelX, timestampMs);
        AcqService_SaveSample(appData, APP_CHANNEL_MPU6050_ACCEL_Y, mpu6050Data.accelY, timestampMs);
        AcqService_SaveSample(appData, APP_CHANNEL_MPU6050_ACCEL_Z, mpu6050Data.accelZ, timestampMs);
        AcqService_SaveSample(appData, APP_CHANNEL_MPU6050_GYRO_X, mpu6050Data.gyroX, timestampMs);
        AcqService_SaveSample(appData, APP_CHANNEL_MPU6050_GYRO_Y, mpu6050Data.gyroY, timestampMs);
        AcqService_SaveSample(appData, APP_CHANNEL_MPU6050_GYRO_Z, mpu6050Data.gyroZ, timestampMs);

        /*
         * 如果 MPU6050 这一轮也成功读到了，
         * 说明当前 8 路通道都已经有有效数据。
         */
        appData->sampleCount = APP_SENSOR_CHANNEL_MAX;
    }
}
