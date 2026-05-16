#ifndef __FLASH_PARAM_H
#define __FLASH_PARAM_H

#include <stdint.h>

/*
 * 这份结构体用于保存“参数”，不是保存实时采样值。
 * 比如采样周期、串口波特率、告警阈值、校准值等，
 * 都适合放到这里，掉电后再从内部 Flash 读回来。
 */
typedef struct
{
    uint32_t acquirePeriodMs;
    uint32_t commPeriodMs;
    float temperatureAlarmThreshold;
    float humidityAlarmThreshold;
} FlashParam_Data_t;

void FlashParam_Init(void);
void FlashParam_LoadDefault(FlashParam_Data_t *data);
uint8_t FlashParam_Load(FlashParam_Data_t *data);
uint8_t FlashParam_Save(const FlashParam_Data_t *data);

#endif
