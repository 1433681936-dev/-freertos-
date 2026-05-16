#ifndef __DHT11_H
#define __DHT11_H

#include <stdint.h>

/*
 * DHT11 接线建议：
 * DATA -> PB12
 * VCC  -> 3.3V 或 5V（按模块规格）
 * GND  -> GND
 *
 * DATA 线上通常需要一个 4.7k ~ 10k 的上拉电阻。
 */
typedef struct
{
    float temperatureC;
    float humidityRH;
} DHT11_Data_t;

void DHT11_Init(void);
uint8_t DHT11_ReadData(DHT11_Data_t *data);

#endif
