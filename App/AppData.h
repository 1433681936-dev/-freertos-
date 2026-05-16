#ifndef __APP_DATA_H
#define __APP_DATA_H

#include <stdint.h>
#include "AppConfig.h"

/*
 * ============================================================
 * 一、采样通道编号
 * ============================================================
 *
 * 以后无论是 OLED 显示、串口发送，还是参数记录，
 * 都建议统一使用这里定义的通道号。
 *
 * 这样大家看到 samples[2] 时，不会再去猜：
 * “第 3 路到底是温度还是加速度？”
 */
typedef enum
{
    APP_CHANNEL_DHT11_TEMP = 0,
    APP_CHANNEL_DHT11_HUMI,
    APP_CHANNEL_MPU6050_ACCEL_X,
    APP_CHANNEL_MPU6050_ACCEL_Y,
    APP_CHANNEL_MPU6050_ACCEL_Z,
    APP_CHANNEL_MPU6050_GYRO_X,
    APP_CHANNEL_MPU6050_GYRO_Y,
    APP_CHANNEL_MPU6050_GYRO_Z
} AppChannelId_t;

/*
 * 通信链路状态。
 * 后面如果你加串口状态、RS485 在线状态，
 * 可以继续沿用这个枚举。
 */
typedef enum
{
    APP_LINK_OFFLINE = 0,
    APP_LINK_ONLINE
} AppLinkState_t;

/*
 * 一条采样记录：
 * 1. channelId：这是哪一路
 * 2. value：当前值
 * 3. timestampMs：采到这条数据时的时间戳
 */
typedef struct
{
    uint16_t channelId;
    float value;
    uint32_t timestampMs;
} AppSample_t;

/*
 * 应用层共享数据模型。
 *
 * 你可以把它理解成：
 * “整个系统当前状态的一张快照”
 *
 * 采集任务负责往里面写，
 * 显示任务、通信任务负责从里面读。
 */
typedef struct
{
    AppSample_t samples[APP_SENSOR_CHANNEL_MAX];
    uint8_t sampleCount;
    AppLinkState_t linkState;
    uint8_t faultCode;
} AppDataModel_t;

void AppData_Init(void);
AppDataModel_t *AppData_GetModel(void);

#endif
