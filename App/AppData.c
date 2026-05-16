#include "AppData.h"

/*
 * 全局共享数据实体。
 * 整个应用只保留这一份。
 */
static AppDataModel_t gAppDataModel;

void AppData_Init(void)
{
    /*
     * 这里先把每个采样槽位和具体传感器意义绑定起来。
     * 后面采集任务只需要“往指定槽位写值”，
     * 不需要每次都重新思考通道对应关系。
     */
    gAppDataModel.samples[0].channelId = APP_CHANNEL_DHT11_TEMP;
    gAppDataModel.samples[1].channelId = APP_CHANNEL_DHT11_HUMI;
    gAppDataModel.samples[2].channelId = APP_CHANNEL_MPU6050_ACCEL_X;
    gAppDataModel.samples[3].channelId = APP_CHANNEL_MPU6050_ACCEL_Y;
    gAppDataModel.samples[4].channelId = APP_CHANNEL_MPU6050_ACCEL_Z;
    gAppDataModel.samples[5].channelId = APP_CHANNEL_MPU6050_GYRO_X;
    gAppDataModel.samples[6].channelId = APP_CHANNEL_MPU6050_GYRO_Y;
    gAppDataModel.samples[7].channelId = APP_CHANNEL_MPU6050_GYRO_Z;

    /*
     * 初始值全部清零。
     * 这样系统刚上电时，即使还没真正采样，
     * 结构体里的内容也是“可解释”的。
     */
    gAppDataModel.samples[0].value = 0.0f;
    gAppDataModel.samples[1].value = 0.0f;
    gAppDataModel.samples[2].value = 0.0f;
    gAppDataModel.samples[3].value = 0.0f;
    gAppDataModel.samples[4].value = 0.0f;
    gAppDataModel.samples[5].value = 0.0f;
    gAppDataModel.samples[6].value = 0.0f;
    gAppDataModel.samples[7].value = 0.0f;

    gAppDataModel.samples[0].timestampMs = 0U;
    gAppDataModel.samples[1].timestampMs = 0U;
    gAppDataModel.samples[2].timestampMs = 0U;
    gAppDataModel.samples[3].timestampMs = 0U;
    gAppDataModel.samples[4].timestampMs = 0U;
    gAppDataModel.samples[5].timestampMs = 0U;
    gAppDataModel.samples[6].timestampMs = 0U;
    gAppDataModel.samples[7].timestampMs = 0U;

    /*
     * sampleCount：
     * 当前有效采样条数
     *
     * linkState：
     * 当前链路状态，默认离线
     *
     * faultCode：
     * 当前故障码，默认 0 表示正常
     */
    gAppDataModel.sampleCount = 0U;
    gAppDataModel.linkState = APP_LINK_OFFLINE;
    gAppDataModel.faultCode = 0U;
}

AppDataModel_t *AppData_GetModel(void)
{
    /*
     * 返回全局共享数据指针。
     * 以后所有任务都通过这个入口访问共享数据。
     */
    return &gAppDataModel;
}
